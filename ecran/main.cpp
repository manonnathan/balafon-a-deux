// =============================================================================
// ecran/main.cpp — la fenêtre du jeu « Le balafon, à deux ».
//
// S2 : le balafon, les notes qui arrivent, une touche par lame (Q S D F J K L M
//      en AZERTY), l'animation de la lame et du mot du jugement, le score en
//      NKFont, la mesure du temps d'image.
// S3 : trois modes
//   - SOLO      : le morceau, jugé par la Partie (regles/Partie.h) ;
//   - CALIBRAGE : un clic tous les 500 ms sur l'horloge du son ; le joueur frappe
//                 Espace avec le clic qu'il ENTEND ; le décalage (regles/Calibrage.h)
//                 est retiré de chaque frappe avant de la juger ;
//   - À DEUX    : en réseau local (reseau/Liaison.h), en question-réponse
//                 (reseau/Duel.h) : l'un joue une phrase de 6 frappes, l'autre la
//                 rejoue sur sa propre horloge ; 4 manches, 2 questions chacun.
//
// Le temps vient de l'HORLOGE DU SON (son/SonBalafon.h), lue à chaque image et à
// chaque frappe : jamais un pas fixe. Sans carte son, un chronomètre prend le relais.
//
// Arguments : --morceau <chemin>    (défaut : ressources/morceaux/premier.txt)
//             --calibrer            commence par le calibrage
//             --decalage <ms>       décalage son/image déjà connu
//             --accueillir [port]   à deux : j'accueille (port 7777 par défaut)
//             --rejoindre <ip> [port]  à deux : je rejoins
//             --auto                un automate joue (essais et mesures)
//             --images N            s'arrête seul après N images et écrit la mesure
// Touches   : lames Q S D F J K L M ; Espace recommence (solo) ou frappe (calibrage) ;
//             C calibrage (solo) ; Échap quitte.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKContainers/String/NkFormat.h"
#include "NKCore/Text/NkSortie.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKTime/NkChrono.h"
#include "NKWindow/NKMain.h"

#include "ecran/Balafon2D.h"
#include "regles/Calibrage.h"
#include "regles/LecteurMorceau.h"
#include "regles/Partie.h"
#include "reseau/Duel.h"
#include "reseau/Liaison.h"
#include "son/SonBalafon.h"

using namespace nkentseu;
using namespace balafon;

namespace {

	enum class Mode : uint8 { Solo, Duo };
	enum class Ecran : uint8 { Jeu, Calibrage };

	uint64 gImagesMax = 0;
	NkString gCheminMorceau = "ressources/morceaux/premier.txt";
	Mode gMode = Mode::Solo;
	reseau::RoleDuel gRole = reseau::RoleDuel::Hote;
	NkString gHote = "127.0.0.1";
	uint16 gPort = reseau::PORT_PAR_DEFAUT;
	bool gCalibrer = false;
	bool gAuto = false;
	int64 gDecalage = 0;

	/// Solo : les notes commencent 2 s après le lancement, le temps de les voir descendre.
	constexpr int64 AVANCE_SOLO_MS = 2000;

	/// Les touches des lames, par POSITION sur le clavier (NkKey suit le QWERTY) :
	/// en AZERTY, ce sont Q S D F J K L M.
	int32 LamePourTouche(NkKey k) noexcept {
		switch (k) {
			case NkKey::NK_A:         return 0;
			case NkKey::NK_S:         return 1;
			case NkKey::NK_D:         return 2;
			case NkKey::NK_F:         return 3;
			case NkKey::NK_J:         return 4;
			case NkKey::NK_K:         return 5;
			case NkKey::NK_L:         return 6;
			case NkKey::NK_SEMICOLON: return 7;
			default:                  return -1;
		}
	}

	/// Le temps d'image : intervalle entre deux images et temps de travail (mise à jour + dessin).
	struct MesureImages {
		uint64 n = 0;
		float64 somme = 0.0, mini = 1e9, maxi = 0.0;
		uint64 auDela33 = 0; ///< images de plus de 33,3 ms (sous 30 i/s)
		float64 sommeTravail = 0.0, maxiTravail = 0.0;

		void Intervalle(float64 ms) noexcept {
			++n;
			somme += ms;
			mini = ms < mini ? ms : mini;
			maxi = ms > maxi ? ms : maxi;
			if (ms > 33.3) {
				++auDela33;
			}
		}
		void Travail(float64 ms) noexcept {
			sommeTravail += ms;
			maxiTravail = ms > maxiTravail ? ms : maxiTravail;
		}
		float64 Moyenne() const noexcept { return n ? somme / static_cast<float64>(n) : 0.0; }
		float64 MoyenneTravail() const noexcept { return n ? sommeTravail / static_cast<float64>(n) : 0.0; }
	};

	class JeuBalafon : public renderer::NkCanvasGuiApp {
		public:
			JeuBalafon() : mDuel(gRole) {
				Config().title = "Le balafon, a deux";
				Config().width = 1024;
				Config().height = 640;
			}

		protected:
			bool OnGuiInit() override {
				const ResultatLecture r = ChargerMorceau(gCheminMorceau.CStr(), mMorceau);
				if (!r.Ok()) {
					logger.Error("[balafon] morceau {0} : {1} (ligne {2})", gCheminMorceau.CStr(), NomErreur(r.erreur), r.ligne);
				}
				mDecalageMs = gDecalage;
				mSon.Demarrer();
				if (gMode == Mode::Duo) {
					const bool ok = gRole == reseau::RoleDuel::Hote ? mLiaison.Accueillir(gPort)
																	: mLiaison.Rejoindre(gHote.CStr(), gPort);
					if (!ok) {
						mMessageErreur = "Reseau indisponible (voir le journal)";
					}
					mAvanceMs = 0;
				}
				if (gCalibrer) {
					OuvrirCalibrage();
				} else if (gMode == Mode::Solo) {
					LancerSolo();
				}
				(void)mDerniereImage.Reset();
				return true;
			}

			bool OnKeyPress(const NkKeyPressEvent &e) override {
				const NkKey k = e.GetKey();
				if (k == NkKey::NK_ESCAPE) {
					if (mEcran == Ecran::Calibrage) {
						FermerCalibrage();
					} else {
						Quit();
					}
					return true;
				}
				if (mEcran == Ecran::Calibrage) {
					if (k == NkKey::NK_SPACE) {
						FrapperCalibrage();
					}
					return true;
				}
				if (gMode == Mode::Solo && k == NkKey::NK_SPACE) {
					LancerSolo();
					return true;
				}
				if (gMode == Mode::Solo && k == NkKey::NK_C) {
					OuvrirCalibrage();
					return true;
				}
				const int32 lame = LamePourTouche(k);
				if (lame < 0) {
					return false;
				}
				Frapper(lame);
				return true;
			}

			void OnTick(float32 deltaTime) override {
				const float64 intervalle = mDerniereImage.Reset().milliseconds;
				(void)mDebutTravail.Reset();
				if (mImages > 0) {
					mMesure.Intervalle(intervalle);
				}
				++mImages;

				if (mEcran == Ecran::Calibrage) {
					TickCalibrage();
				} else if (mJeuEnCours) {
					TickPartie();
				}
				if (gMode == Mode::Duo) {
					TickDuo(); // après la partie : une fin de réponse change de phase dans la même image
				}
				mAnim.Avancer(deltaTime);
				mMotAge += deltaTime;

				// L'automate quitte 1,5 s après la fin : le temps que le dernier score parte.
				const bool finAuto = gAuto && gMode == Mode::Duo && mPhaseVue == reseau::PhaseDuel::Fini &&
									 mChronoFin.Elapsed().milliseconds > 1500.0;
				if ((gImagesMax != 0 && mImages >= gImagesMax) || finAuto) {
					EcrireMesure();
					Quit();
				}
			}

			void OnDraw(nkgui::NkGuiDrawList &dl) override {
				const ecran::Disposition d = ecran::Disposition::Pour(LargeurLogique(), HauteurLogique());
				ecran::DessinerFond(dl, d);
				if (mEcran == Ecran::Calibrage) {
					DessinerCalibrage(dl, d);
				} else {
					const int64 t = TempsJugeMs();
					if (mJeuEnCours && !mPartie.EstFinie()) {
						ecran::DessinerNotes(dl, d, mPartie.LeMorceau(), t);
					}
					ecran::DessinerBalafon(dl, FontSmall(), d, mAnim);
					DessinerTexte(dl, d, t);
				}
				if (mImages > 1) {
					mMesure.Travail(mDebutTravail.Elapsed().milliseconds);
				}
			}

			void OnShutdown() override {
				if (gImagesMax == 0 && !gAuto) {
					EcrireMesure();
				}
				if (gMode == Mode::Duo) {
					EcrireMesureReseau();
				}
				mLiaison.Fermer();
				mSon.Arreter();
			}

		private:
			// ── Le temps ─────────────────────────────────────────────────────────

			/// L'horloge du son, brute (ms depuis le lancement de la piste en cours).
			int64 TempsSonMs() noexcept { return static_cast<int64>(mSon.TempsMs()); }

			/// L'instant du morceau tel que le joueur l'entend : avance retirée, décalage du calibrage retiré.
			int64 TempsJugeMs() noexcept { return TempsSonMs() - mAvanceMs - mDecalageMs; }

			// ── Jouer (solo, ou répondre à deux) ─────────────────────────────────

			void LancerSolo() {
				mAvanceMs = AVANCE_SOLO_MS;
				mPartie.Charger(mMorceau);
				mSon.LancerMusique(AVANCE_SOLO_MS + mMorceau.DureeMs() + 3000);
				mJeuEnCours = true;
				mFinAnnoncee = false;
				mMotAge = 99.f;
			}

			void Frapper(int32 lame) {
				mSon.JouerLame(lame);
				if (gMode == Mode::Duo && mDuel.Phase() == reseau::PhaseDuel::Composer) {
					mAnim.Frapper(lame, EtatNote::AVenir);
					reseau::Message m;
					if (mDuel.NoterFrappe(lame, TempsSonMs() - mDecalageMs, m)) {
						mLiaison.Envoyer(m);
					}
					return;
				}
				if (!mJeuEnCours) {
					mAnim.Frapper(lame, EtatNote::AVenir);
					return;
				}
				// L'instant est lu au moment de la frappe, pas à l'image suivante.
				const ResultatFrappe r = mPartie.Frapper(lame, TempsJugeMs());
				mAnim.Frapper(lame, r.jugement);
				if (r.AToucheUneNote()) {
					MontrerMot(r.jugement, r.ecartMs);
					mSon.JouerBruitage(r.jugement == EtatNote::Parfaite ? son::Bruitage::Parfaite : son::Bruitage::Juste);
				}
			}

			void TickPartie() {
				const int64 t = TempsJugeMs();
				if (gAuto && gMode == Mode::Duo) {
					// L'automate frappe chaque note à son instant, avec un petit retard (hôte 15 ms, invité 70 ms).
					const int64 retard = gRole == reseau::RoleDuel::Hote ? 15 : 70;
					const Morceau &m = mPartie.LeMorceau();
					for (usize i = m.PremiereAVenir(); i < m.NombreDeNotes(); ++i) {
						if (!m.NoteA(i).EstJouee() && m.NoteA(i).tempsMs + retard <= t) {
							Frapper(m.NoteA(i).lame);
						}
					}
				}
				const int32 ratees = mPartie.Avancer(t);
				if (ratees > 0) {
					MontrerMot(EtatNote::Ratee, 0);
					mSon.JouerBruitage(son::Bruitage::Ratee);
				}
				if (mPartie.EstFinie() && !mFinAnnoncee) {
					mFinAnnoncee = true;
					if (gMode == Mode::Solo) {
						mSon.JouerBruitage(mPartie.Etat() == EtatPartie::Victoire ? son::Bruitage::Victoire
																				   : son::Bruitage::Defaite);
					} else {
						// À deux : la réponse est finie, on envoie le score.
						const Morceau &m = mPartie.LeMorceau();
						const int32 reussies = static_cast<int32>(m.Compter(EtatNote::Parfaite) + m.Compter(EtatNote::Juste));
						reseau::Message s;
						mDuel.TerminerReponse(mPartie.Score(), reussies, static_cast<int32>(m.NombreDeNotes()), s);
						mLiaison.Envoyer(s);
						mJeuEnCours = false;
					}
				}
			}

			// ── À deux ──────────────────────────────────────────────────────────

			void TickDuo() {
				if (mLiaison.EstReliee()) {
					mAEteRelie = true;
					if (mDuel.Phase() == reseau::PhaseDuel::Connexion) {
						mDuel.Commencer();
						logger.Info("[duo] relie a l'autre joueur : la partie commence");
					}
				}
				// Les messages arrivés. Un message qui arrive trop tôt (l'autre a déjà fini sa phrase et
				// nous n'avons pas encore fini de répondre) attend son tour.
				mLiaison.Relever(mEnAttente);
				for (usize i = 0; i < mEnAttente.Size();) {
					if (mDuel.Recevoir(mEnAttente[i]) || mEnAttente[i].manche < mDuel.Manche()) {
						mEnAttente.Erase(mEnAttente.Begin() + i);
					} else {
						++i;
					}
				}

				const reseau::PhaseDuel phase = mDuel.Phase();
				if (phase != mPhaseVue) {
					EntrerPhase(phase);
					mPhaseVue = phase;
				}

				if (gAuto && phase == reseau::PhaseDuel::Composer) {
					// L'automate compose : une frappe toutes les 350 ou 450 ms.
					const int64 t = TempsSonMs();
					if (t >= mProchaineFrappeAuto) {
						const int32 k = mDuel.FrappesComposees();
						Frapper((k * 3 + mDuel.Manche() * 2) % NB_LAMES);
						mProchaineFrappeAuto = t + 350 + (k % 2) * 100;
					}
				}
			}

			void EntrerPhase(reseau::PhaseDuel phase) {
				logger.Info("[duo] manche {0} : {1}", mDuel.Manche() + 1, reseau::NomPhase(phase));
				switch (phase) {
					case reseau::PhaseDuel::Composer:
						mJeuEnCours = false;
						mSon.LancerMusique(30000); // l'accompagnement aide à poser un rythme
						mProchaineFrappeAuto = 1000;
						break;
					case reseau::PhaseDuel::Repondre:
						mPartie.Charger(mDuel.PhraseARejouer());
						mSon.LancerMusique(mPartie.LeMorceau().DureeMs() + 3000);
						mJeuEnCours = true;
						mFinAnnoncee = false;
						break;
					case reseau::PhaseDuel::Fini:
						mJeuEnCours = false;
						mSon.JouerBruitage(mDuel.MonTotal() >= mDuel.TotalAutre() ? son::Bruitage::Victoire
																				   : son::Bruitage::Defaite);
						(void)mChronoFin.Reset();
						logger.Info("[duo] fini : moi {0}, l'autre {1}", mDuel.MonTotal(), mDuel.TotalAutre());
						break;
					default:
						mJeuEnCours = false;
						break;
				}
			}

			// ── Calibrage ───────────────────────────────────────────────────────

			void OuvrirCalibrage() {
				mEcran = Ecran::Calibrage;
				mCalibrage.Recommencer();
				mSon.LancerMetronome(30000, CALIBRAGE_PERIODE_MS);
			}

			void FrapperCalibrage() {
				// Le clic k est joué à k x 500 ms de l'horloge du son : on compare l'instant brut.
				if (mCalibrage.Frapper(TempsSonMs())) {
					mDecalageMs = mCalibrage.DecalageMs();
					logger.Info("[calibrage] decalage {0} ms (etendue {1} ms, {2} frappes rejetees)", mDecalageMs,
								mCalibrage.EtendueMs(), mCalibrage.FrappesRejetees());
					(void)mChronoFin.Reset();
				}
			}

			void TickCalibrage() {
				if (gAuto && !mCalibrage.Fini()) {
					// L'automate frappe 30 ms après chaque clic.
					const int64 t = TempsSonMs();
					if (t >= mProchaineFrappeAuto) {
						FrapperCalibrage();
						mProchaineFrappeAuto = ((t / CALIBRAGE_PERIODE_MS) + 1) * CALIBRAGE_PERIODE_MS + 30;
					}
				}
				// Fini : le résultat reste affiché 2 s, puis on revient au jeu.
				if (mCalibrage.Fini() && mChronoFin.Elapsed().milliseconds > 2000.0) {
					FermerCalibrage();
				}
			}

			void FermerCalibrage() {
				mEcran = Ecran::Jeu;
				if (gMode == Mode::Solo) {
					LancerSolo();
				} else {
					mPhaseVue = reseau::PhaseDuel::Connexion; // refait l'entrée dans la phase en cours
				}
			}

			void DessinerCalibrage(nkgui::NkGuiDrawList &dl, const ecran::Disposition &d) {
				const nkgui::NkColor creme(240, 228, 200);
				const int64 t = TempsSonMs();
				// Le rond clignote sur le clic (ce qu'on VOIT) ; le joueur frappe sur ce qu'il ENTEND.
				const int64 phase = ((t % CALIBRAGE_PERIODE_MS) + CALIBRAGE_PERIODE_MS) % CALIBRAGE_PERIODE_MS;
				const float32 eclat = phase < 120 ? 1.f - static_cast<float32>(phase) / 120.f : 0.f;
				const nkgui::NkVec2 centre(d.largeur * 0.5f, d.hauteur * 0.45f);
				dl.AddCircleFilled(centre, 60.f + 14.f * eclat, nkgui::NkColor(255, 214, 64, static_cast<uint8>(60 + 195 * eclat)));

				renderer::NkTexteCentre(dl, FontTitle(), d.largeur * 0.5f, 30.f, "Calibrage", creme);
				renderer::NkTexteCentre(dl, FontBody(), d.largeur * 0.5f, 100.f,
										"Frappe Espace en meme temps que le clic que tu ENTENDS", creme);
				const char *ligne = mCalibrage.Fini() ? "C'est regle !" : "Echap : annuler";
				renderer::NkTexteCentre(dl, FontSmall(), d.largeur * 0.5f, d.hauteur * 0.45f + 100.f,
										NkPrintf("%d / %d frappes   dernier ecart %+lld ms   %s", mCalibrage.FrappesGardees(),
												 CALIBRAGE_FRAPPES, static_cast<long long>(mCalibrage.DernierEcartMs()),
												 ligne).CStr(),
										creme);
				if (mCalibrage.Fini()) {
					renderer::NkTexteCentreTaille(dl, FontTitle(), d.largeur * 0.5f, d.hauteur * 0.45f + 140.f,
												  NkPrintf("Decalage : %+lld ms", static_cast<long long>(mDecalageMs)).CStr(),
												  nkgui::NkColor(255, 214, 64), 44.f);
				}
			}

			// ── Texte du jeu ────────────────────────────────────────────────────

			void MontrerMot(EtatNote jugement, int64 ecartMs) noexcept {
				mMot = jugement;
				mMotEcart = ecartMs;
				mMotAge = 0.f;
			}

			const char *TexteDuo() const noexcept {
				switch (mDuel.Phase()) {
					case reseau::PhaseDuel::Connexion:
						return gRole == reseau::RoleDuel::Hote ? "J'accueille : en attente de l'autre joueur..."
																: "Je rejoins l'autre joueur...";
					case reseau::PhaseDuel::Composer:       return "A toi de poser la question : joue 6 notes !";
					case reseau::PhaseDuel::AttendreScore:  return "L'autre rejoue ta phrase...";
					case reseau::PhaseDuel::AttendrePhrase: return "L'autre compose sa phrase...";
					case reseau::PhaseDuel::Repondre:       return "Rejoue sa phrase !";
					case reseau::PhaseDuel::Fini:
						return mDuel.MonTotal() > mDuel.TotalAutre()   ? "Fini : tu gagnes !"
							   : mDuel.MonTotal() < mDuel.TotalAutre() ? "Fini : l'autre gagne"
																	   : "Fini : egalite";
				}
				return "";
			}

			void DessinerTexte(nkgui::NkGuiDrawList &dl, const ecran::Disposition &d, int64 t) {
				const nkgui::NkColor creme(240, 228, 200);
				const float32 hTitre = renderer::NkTexteHauteurLigne(FontTitle(), 40.f);
				const float32 hCorps = renderer::NkTexteHauteurLigne(FontBody(), 24.f);

				if (gMode == Mode::Solo) {
					renderer::NkTexteADroite(dl, FontTitle(), d.largeur - 24.f, 16.f, NkPrintf("%d", mPartie.Score()).CStr(), creme);
					renderer::NkTexteADroite(dl, FontSmall(), d.largeur - 24.f, 16.f + hTitre,
											 NkPrintf("serie %d  (meilleure %d)", mPartie.Serie(), mPartie.MeilleureSerie()).CStr(),
											 creme);
					renderer::NkTexte(dl, FontBody(), 24.f, 16.f, mMorceau.Titre().CStr(), creme);
					const char *etat = t < 0 ? "Pret ?   (C : calibrage)"
									   : mPartie.Etat() == EtatPartie::Victoire ? "Victoire ! Espace pour rejouer"
									   : mPartie.Etat() == EtatPartie::Defaite  ? "Defaite... Espace pour rejouer"
																				: "";
					renderer::NkTexte(dl, FontSmall(), 24.f, 16.f + hCorps, etat, creme);
				} else {
					renderer::NkTexteADroite(dl, FontTitle(), d.largeur - 24.f, 16.f,
											 NkPrintf("%d - %d", mDuel.MonTotal(), mDuel.TotalAutre()).CStr(), creme);
					renderer::NkTexteADroite(dl, FontSmall(), d.largeur - 24.f, 16.f + hTitre, "moi - l'autre", creme);
					renderer::NkTexte(dl, FontBody(), 24.f, 16.f,
									  NkPrintf("A deux - manche %d / %d", mDuel.Manche() < reseau::DUEL_MANCHES
																			   ? mDuel.Manche() + 1 : reseau::DUEL_MANCHES,
											   reseau::DUEL_MANCHES).CStr(),
									  creme);
					const char *texte = !mMessageErreur.Empty() ? mMessageErreur.CStr()
										: (mAEteRelie && !mLiaison.EstReliee() && mDuel.Phase() != reseau::PhaseDuel::Fini)
											? "L'autre joueur est parti."
											: TexteDuo();
					renderer::NkTexte(dl, FontSmall(), 24.f, 16.f + hCorps, texte, creme);
					if (mDuel.Phase() == reseau::PhaseDuel::Composer) {
						renderer::NkTexteCentre(dl, FontTitle(), d.largeur * 0.5f, d.ligneFrappeY * 0.3f,
												NkPrintf("%d / %d", mDuel.FrappesComposees(), reseau::PHRASE_NOTES).CStr(), creme);
					}
				}

				// Le mot du jugement : il grossit vite puis s'efface en 0,6 s (l'animation du texte).
				if (mMotAge < 0.6f) {
					const float32 k = mMotAge / 0.6f;
					const float32 pop = mMotAge < 0.08f ? 0.7f + 0.3f * (mMotAge / 0.08f) * 1.25f : 1.f;
					const uint8 alpha = static_cast<uint8>(255.f * (1.f - k * k));
					const float32 taille = 54.f * pop;
					renderer::NkTexteCentreTaille(dl, FontTitle(), d.largeur * 0.5f, d.ligneFrappeY * 0.38f - taille * 0.5f,
												  NomMot(), ecran::CouleurJugement(mMot, alpha), taille);
					if (mMot != EtatNote::Ratee) {
						renderer::NkTexteCentre(dl, FontSmall(), d.largeur * 0.5f, d.ligneFrappeY * 0.38f + 30.f,
												NkPrintf("%+lld ms", static_cast<long long>(mMotEcart)).CStr(),
												ecran::CouleurJugement(mMot, alpha));
					}
				}

				// La mesure du temps d'image et le décalage, en bas à gauche.
				renderer::NkTexte(dl, FontSmall(), 12.f, d.hauteur - 22.f,
								  NkPrintf("image %.2f ms (max %.1f)  travail %.2f ms  decalage %+lld ms", mMesure.Moyenne(),
										   mMesure.maxi, mMesure.MoyenneTravail(), static_cast<long long>(mDecalageMs)).CStr(),
								  nkgui::NkColor(200, 180, 150, 160));
			}

			const char *NomMot() const noexcept {
				switch (mMot) {
					case EtatNote::Parfaite: return "Parfaite !";
					case EtatNote::Juste:    return "Juste";
					case EtatNote::Ratee:    return "Ratee";
					default:                 return "";
				}
			}

			// ── Mesures ─────────────────────────────────────────────────────────

			void EcrireMesure() {
				// Par le logger du moteur : la sortie standard d'une application fenêtrée n'est pas toujours visible.
				const NkString ligne = NkPrintf(
					"[mesure] %llu images ; intervalle moyen %.3f ms (min %.3f, max %.3f), %llu au-dela de 33,3 ms ; "
					"travail (mise a jour + dessin) moyen %.3f ms, max %.3f ms",
					static_cast<unsigned long long>(mMesure.n), mMesure.Moyenne(), mMesure.n ? mMesure.mini : 0.0,
					mMesure.maxi, static_cast<unsigned long long>(mMesure.auDela33), mMesure.MoyenneTravail(),
					mMesure.maxiTravail);
				logger.Info("{0}", ligne.CStr());
			}

			void EcrireMesureReseau() {
				const NkString ligne = NkPrintf(
					"[mesure reseau] %s ; %u messages envoyes (%llu octets), %u recus (%llu octets), %u rejetes ; "
					"aller-retour %.2f ms ; score moi %d, l'autre %d",
					gRole == reseau::RoleDuel::Hote ? "hote" : "invite", mLiaison.MessagesEnvoyes(),
					static_cast<unsigned long long>(mLiaison.OctetsEnvoyes()), mLiaison.MessagesRecus(),
					static_cast<unsigned long long>(mLiaison.OctetsRecus()), mLiaison.PaquetsRejetes(),
					static_cast<float64>(mLiaison.AllerRetourMs()), mDuel.MonTotal(), mDuel.TotalAutre());
				logger.Info("{0}", ligne.CStr());
			}

			// ── État ────────────────────────────────────────────────────────────

			Morceau mMorceau;
			Partie mPartie;
			son::SonBalafon mSon;
			Calibrage mCalibrage;
			reseau::Liaison mLiaison;
			reseau::Duel mDuel;
			NkVector<reseau::Message> mEnAttente;
			reseau::PhaseDuel mPhaseVue = reseau::PhaseDuel::Connexion;
			bool mAEteRelie = false;
			NkString mMessageErreur;

			Ecran mEcran = Ecran::Jeu;
			bool mJeuEnCours = false;
			bool mFinAnnoncee = false;
			int64 mAvanceMs = AVANCE_SOLO_MS;
			int64 mDecalageMs = 0;
			int64 mProchaineFrappeAuto = 0;
			NkChrono mChronoFin;

			ecran::AnimLames mAnim;
			NkChrono mDerniereImage;
			NkChrono mDebutTravail;
			MesureImages mMesure;
			uint64 mImages = 0;

			EtatNote mMot = EtatNote::AVenir;
			int64 mMotEcart = 0;
			float32 mMotAge = 99.f;
	};

} // namespace

NKENTSEU_DEFINE_APP_DATA(([]() {
	nkentseu::NkAppData d{};
	d.appName = "Balafon";
	d.appVersion = "0.3.0";
	return d;
})());

int nkmain(const nkentseu::NkEntryState &state) {
	const usize n = state.args.Size();
	for (usize i = 0; i < n; ++i) {
		const NkString &a = state.args[i];
		const bool suivant = i + 1 < n;
		uint64 u = 0;
		int64 s = 0;
		if (a == "--images" && suivant && state.args[i + 1].ToUInt64(u)) {
			gImagesMax = u;
		} else if (a == "--morceau" && suivant) {
			gCheminMorceau = state.args[i + 1];
		} else if (a == "--calibrer") {
			gCalibrer = true;
		} else if (a == "--auto") {
			gAuto = true;
		} else if (a == "--decalage" && suivant && state.args[i + 1].ToInt64(s)) {
			gDecalage = s;
		} else if (a == "--accueillir") {
			gMode = Mode::Duo;
			gRole = reseau::RoleDuel::Hote;
			if (suivant && state.args[i + 1].ToUInt64(u) && u > 0 && u < 65536) {
				gPort = static_cast<uint16>(u);
			}
		} else if (a == "--rejoindre" && suivant) {
			gMode = Mode::Duo;
			gRole = reseau::RoleDuel::Invite;
			gHote = state.args[i + 1];
			if (i + 2 < n && state.args[i + 2].ToUInt64(u) && u > 0 && u < 65536) {
				gPort = static_cast<uint16>(u);
			}
		}
	}
	return nkentseu::renderer::NkCanvasApp::Run<JeuBalafon>(state);
}
