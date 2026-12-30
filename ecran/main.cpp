// =============================================================================
// ecran/main.cpp — la fenêtre du jeu « Le balafon, à deux ».
//
// S2 : le balafon, les notes qui arrivent, une touche par lame (Q S D F J K L M
//      en AZERTY), l'animation de la lame et du mot du jugement, le score en
//      NKFont, la mesure du temps d'image.
// S4 (Nathan) : la sauvegarde (regles/Sauvegarde.h) — réglages, meilleurs scores et partie
//      en cours, écrite toutes les secondes pendant la partie : après une fermeture brutale,
//      R reprend la partie là où elle était ; X coupe le son, flèches haut/bas : volume.
// S4 (Igor) : le fil de travail (ecran/FilTravail.h) fabrique les sons et écrit la sauvegarde
//      sans arrêter l'image ; l'éditeur de morceaux NKGui (ecran/EcranEditeur.h).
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
//             --editer              commence par l'éditeur de morceaux
//             --auto                un automate joue (essais et mesures)
//             --attente <ms>        à deux, l'automate attend avant de composer sa première phrase
//             --images N            s'arrête seul après N images et écrit la mesure
//             --sauvegarde <chemin> (défaut : sauvegarde.txt)
//             --reprendre           reprend tout de suite la partie interrompue
// Touches   : lames Q S D F J K L M ; Espace recommence (solo) ou frappe (calibrage) ;
//             C calibrage (solo) ; E éditeur (solo ; Ctrl+S, Ctrl+Z, Ctrl+Y) ; R reprendre ; X couper le son ; haut/bas volume ; Échap quitte.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKContainers/String/NkFormat.h"
#include "NKCore/Text/NkSortie.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKThreading/NkMutex.h"
#include "NKTime/NkChrono.h"
#include "NKWindow/NKMain.h"

#include "ecran/Balafon2D.h"
#include "ecran/EcranEditeur.h"
#include "ecran/FilTravail.h"
#include "regles/Calibrage.h"
#include "regles/LecteurMorceau.h"
#include "regles/Partie.h"
#include "regles/Sauvegarde.h"
#include "reseau/Duel.h"
#include "reseau/Liaison.h"
#include "son/SonBalafon.h"

using namespace nkentseu;
using namespace balafon;

namespace {

	enum class Mode : uint8 { Solo, Duo };
	enum class Ecran : uint8 { Jeu, Calibrage, Chargement, Editeur };
	/// Ce qu'on fait quand les sons sont prêts.
	enum class Suite : uint8 { Solo, Reprendre, Proposer, Calibrage, Duo, Editeur, Ecoute };

	uint64 gImagesMax = 0;
	NkString gCheminMorceau = "ressources/morceaux/premier.txt";
	Mode gMode = Mode::Solo;
	reseau::RoleDuel gRole = reseau::RoleDuel::Hote;
	NkString gHote = "127.0.0.1";
	uint16 gPort = reseau::PORT_PAR_DEFAUT;
	bool gCalibrer = false;
	bool gEditer = false;
	bool gAuto = false;
	int64 gAttenteAuto = 0;
	int64 gDecalage = 0;
	bool gDecalageDonne = false;
	bool gReprendre = false;
	NkString gCheminSauvegarde = "sauvegarde.txt";

	/// Pendant une partie, la sauvegarde est réécrite au plus une fois par seconde (si quelque chose a changé).
	constexpr float64 SAUVEGARDE_PERIODE_MS = 1000.0;

	/// Solo : les notes commencent 2 s après le lancement, le temps de les voir descendre.
	constexpr int64 AVANCE_SOLO_MS = 2000;

	/// À deux : pendant la composition, la musique repart après 20 mesures (la plus courte piste fabriquée dure 40,5 s).
	constexpr int64 MUSIQUE_COMPOSER_MS = 40000;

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
				// S4 : la sauvegarde d'abord (réglages, meilleurs scores, partie interrompue).
				const SourceSauvegarde src = ChargerSauvegarde(gCheminSauvegarde.CStr(), mSauvegarde);
				logger.Info("[sauvegarde] {0} : {1}", gCheminSauvegarde.CStr(), NomSourceSauvegarde(src));
				const Reglages &rg = mSauvegarde.reglages;
				mDecalageMs = gDecalageDonne ? gDecalage : rg.decalageMs;
				mSon.ChangerVolumeMusique(static_cast<float32>(rg.volumeMusiquePct) / 100.f);
				mSon.ChangerVolumeEffets(static_cast<float32>(rg.volumeEffetsPct) / 100.f);
				mSon.Demarrer();
				mSon.Couper(rg.coupe);
				if (gMode == Mode::Duo) {
					const bool ok = gRole == reseau::RoleDuel::Hote ? mLiaison.Accueillir(gPort)
																	: mLiaison.Rejoindre(gHote.CStr(), gPort);
					if (!ok) {
						mMessageErreur = "Reseau indisponible (voir le journal)";
					}
					mAvanceMs = 0;
				}
				mFil.Demarrer();
				const bool interrompue = gMode == Mode::Solo && mSauvegarde.partie.presente &&
										 mSauvegarde.partie.morceau == gCheminMorceau;
				mRepriseProposee = interrompue; // vrai dès maintenant : quitter pendant le chargement ne perd pas la partie
				const Suite suite = gMode == Mode::Duo ? (gCalibrer ? Suite::Calibrage : Suite::Duo)
									: gCalibrer ? Suite::Calibrage
									: gEditer ? Suite::Editeur
									: interrompue && gReprendre ? Suite::Reprendre
									: interrompue && !gAuto ? Suite::Proposer // le joueur choisit : R ou Espace
															: Suite::Solo;
				Charger(DureeMusiqueSolo(), suite);
				(void)mDerniereImage.Reset();
				return true;
			}

			bool OnEvent(const NkEvent &e) override {
				if (mEcran == Ecran::Editeur) {
					ecran::EcranEditeur::Transmettre(e, Gui().input, EchelleRendu());
				}
				return false; // la suite (OnKeyPress...) se fait comme d'habitude
			}

			bool OnCloseRequested() override {
				return mEcran != Ecran::Editeur || mEditeur.DemanderAbandon();
			}

			bool OnKeyPress(const NkKeyPressEvent &e) override {
				const NkKey k = e.GetKey();
				if (k == NkKey::NK_ESCAPE) {
					if (mEcran == Ecran::Calibrage) {
						FermerCalibrage();
					} else if (mEcran == Ecran::Editeur) {
						if (mEditeur.DemanderAbandon()) {
							FermerEditeur();
						}
					} else {
						Quit();
					}
					return true;
				}
				if (mEcran == Ecran::Chargement) {
					return true;
				}
				if (mEcran == Ecran::Editeur) {
					// Seulement avec Ctrl : les lettres seules vont dans les champs de texte. NkKey suit le QWERTY :
					// en AZERTY, la touche marquée Z est NK_W.
					if (e.HasCtrl()) {
						if (k == NkKey::NK_S && mEditeur.Enregistrer()) {
							MorceauEnregistre();
						} else if (k == NkKey::NK_W) {
							mEditeur.Annuler();
						} else if (k == NkKey::NK_Y) {
							mEditeur.Retablir();
						}
					}
					return true;
				}
				if (mEcran == Ecran::Calibrage) {
					if (k == NkKey::NK_SPACE) {
						FrapperCalibrage();
					}
					return true;
				}
				if (k == NkKey::NK_X) {
					mSauvegarde.reglages.coupe = !mSauvegarde.reglages.coupe;
					mSon.Couper(mSauvegarde.reglages.coupe);
					Enregistrer();
					return true;
				}
				if (k == NkKey::NK_UP || k == NkKey::NK_DOWN) {
					int32 &v = mSauvegarde.reglages.volumeMusiquePct;
					v += k == NkKey::NK_UP ? 10 : -10;
					v = v < 0 ? 0 : (v > 100 ? 100 : v);
					mSon.ChangerVolumeMusique(static_cast<float32>(v) / 100.f);
					Enregistrer();
					return true;
				}
				if (gMode == Mode::Solo && k == NkKey::NK_R && mRepriseProposee) {
					Reprendre();
					return true;
				}
				if (gMode == Mode::Solo && k == NkKey::NK_SPACE) {
					Charger(DureeMusiqueSolo(), Suite::Solo);
					return true;
				}
				if (gMode == Mode::Solo && k == NkKey::NK_C) {
					OuvrirCalibrage();
					return true;
				}
				if (gMode == Mode::Solo && k == NkKey::NK_E) {
					OuvrirEditeur();
					return true;
				}
				const int32 lame = LamePourTouche(k);
				if (lame < 0) {
					return false;
				}
				if (gAuto) { // un essai ne doit pas dépendre de ce qui est tapé pendant qu'il tourne
					logger.Info("[auto] touche de lame ignoree");
					return true;
				}
				Frapper(lame);
				return true;
			}

			void OnTick(float32 deltaTime) override {
				const float64 intervalle = mDerniereImage.Reset().milliseconds;
				mDerniereIntervalleMs = intervalle;
				(void)mDebutTravail.Reset();
				if (mImages > 0) {
					mMesure.Intervalle(intervalle);
				}
				++mImages;

				if (mEcran == Ecran::Chargement) {
					TickChargement();
				} else if (mEcran == Ecran::Calibrage) {
					TickCalibrage();
				} else if (mEcran == Ecran::Editeur) {
					TickEcoute();
				} else if (mJeuEnCours) {
					TickPartie();
				}
				if (gMode == Mode::Duo && mEcran != Ecran::Chargement) {
					TickDuo(); // après la partie : une fin de réponse change de phase dans la même image
				}
				if (mJournal.Actif() && mJournal.Change() && mChronoSauvegarde.Elapsed().milliseconds >= SAUVEGARDE_PERIODE_MS) {
					Enregistrer();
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
				if (mEcran == Ecran::Chargement) {
					DessinerChargement(dl, d);
				} else if (mEcran == Ecran::Editeur) {
					DessinerEditeur(dl, d);
				} else if (mEcran == Ecran::Calibrage) {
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
				mFil.Attendre(); // un chargement en cours finit d'abord : il se sert de mSon
				// Une sortie normale garde aussi la partie en cours : elle pourra être reprise.
				Enregistrer();
				mFil.Arreter(); // finit la dernière sauvegarde ; après, plus rien n'est partagé
				SignalerEcrituresRatees();
				if (mEcritures > 0) {
					logger.Info("[mesure sauvegarde] {0} ecritures sur le fil de travail ; duree moyenne {1} ms, max {2} ms ; {3} evenements dans le journal ; depot sur le fil principal : max {4} ms",
								mEcritures, NkPrintf("%.3f", mSommeEcritureMs / mEcritures).CStr(),
								NkPrintf("%.3f", mMaxEcritureMs).CStr(), (unsigned long long)mSauvegarde.partie.evenements.Size(),
								NkPrintf("%.3f", mMaxDepotMs).CStr());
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

			// ── Charger les sons sur le fil de travail (S4) ──────────────────────

			int64 DureeMusiqueSolo() const noexcept { return AVANCE_SOLO_MS + mMorceau.DureeMs() + 3000; }

			/// Fabrique ce qui manque pour une musique de cette durée, puis fait la suite. Tout de suite si tout est prêt.
			void Charger(int64 dureeMusiqueMs, Suite suite) {
				if (!mSon.AFabriquer(dureeMusiqueMs)) {
					Continuer(suite);
					return;
				}
				mSon.ArreterMusique();
				mEcran = Ecran::Chargement;
				mSuite = suite;
				mSonPret.Store(false);
				(void)mChronoChargement.Reset();
				// Jusqu'à mSonPret, seul le fil de travail touche à mSon.
				mFil.Ajouter([this, dureeMusiqueMs] {
					mSon.Fabriquer(dureeMusiqueMs);
					mSonPret.Store(true);
				});
			}

			void TickChargement() {
				if (mSonPret.Load()) {
					logger.Info("[mesure chargement] sons prets en {0} ms, sur le fil de travail",
								NkPrintf("%.1f", mChronoChargement.Elapsed().milliseconds).CStr());
					Continuer(mSuite);
				}
			}

			void Continuer(Suite suite) {
				mEcran = Ecran::Jeu;
				switch (suite) {
					case Suite::Solo:      LancerSolo(); break;
					case Suite::Reprendre: Reprendre(); break;
					case Suite::Proposer:  mSon.LancerMusique(30000); break;
					case Suite::Calibrage: OuvrirCalibrage(); break;
					case Suite::Duo:       break; // TickDuo prend la main
					case Suite::Editeur:   OuvrirEditeur(); break;
					case Suite::Ecoute:
						mEcran = Ecran::Editeur;
						mSon.LancerMusique(DureeEcoute());
						mEcoute = true;
						mEcouteVueMs = mEditeur.DepartEcouteMs() - 1;
						mEcouteDepartMs = mEditeur.DepartEcouteMs();
						break;
				}
			}

			void DessinerChargement(nkgui::NkGuiDrawList &dl, const ecran::Disposition &d) {
				// Trois ronds qui s'allument à tour de rôle : l'image vit pendant que le fil travaille.
				const int32 allume = static_cast<int32>(mChronoChargement.Elapsed().milliseconds / 150.0) % 3;
				for (int32 i = 0; i < 3; ++i) {
					dl.AddCircleFilled(nkgui::NkVec2(d.largeur * 0.5f + static_cast<float32>(i - 1) * 34.f, d.hauteur * 0.55f), 10.f,
									   nkgui::NkColor(255, 214, 64, i == allume ? 255 : 70));
				}
				renderer::NkTexteCentre(dl, FontTitle(), d.largeur * 0.5f, d.hauteur * 0.4f, "Preparation des sons...",
										nkgui::NkColor(240, 228, 200));
			}

			// ── L'éditeur de morceaux (S4) ───────────────────────────────────────

			void OuvrirEditeur() {
				if (mJournal.Actif()) { // la partie en cours est gardée : R la reprendra en sortant
					Enregistrer();
					mJournal.Arreter();
					mRepriseProposee = true;
				}
				mJeuEnCours = false;
				mSon.ArreterMusique();
				mEditeur.Ouvrir(gCheminMorceau.CStr(), mMorceau);
				mEcoute = false;
				mEcran = Ecran::Editeur;
			}

			void FermerEditeur() {
				mEcoute = false;
				mMotAge = 99.f;
				Charger(DureeMusiqueSolo(), mRepriseProposee ? Suite::Proposer : Suite::Solo);
			}

			/// Le fichier du jeu vient de changer : une partie interrompue sur l'ancienne version ne se reprend plus.
			void MorceauEnregistre() {
				if (gCheminMorceau == mEditeur.Chemin()) {
					mMorceau = mEditeur.LeMorceau();
					mRepriseProposee = false;
				}
			}

			int64 DureeEcoute() const noexcept {
				const int64 reste = mEditeur.LeMorceau().DureeMs() - mEditeur.DepartEcouteMs();
				return (reste > 0 ? reste : 0) + 3000;
			}

			int64 TempsEcouteMs() noexcept { return mEcoute ? mEcouteDepartMs + TempsSonMs() : -1; }

			void TickEcoute() {
				if (!mEcoute) {
					return;
				}
				// Les notes passées depuis la dernière image (on peut modifier le morceau pendant l'écoute).
				const int64 t = TempsEcouteMs();
				const Morceau &m = mEditeur.LeMorceau();
				for (usize i = 0; i < m.NombreDeNotes(); ++i) {
					if (m.NoteA(i).tempsMs > mEcouteVueMs && m.NoteA(i).tempsMs <= t) {
						mSon.JouerLame(m.NoteA(i).lame);
					}
				}
				mEcouteVueMs = t > mEcouteVueMs ? t : mEcouteVueMs;
				if (t > m.DureeMs() + 1000 && t > mEcouteDepartMs + 1000) {
					ArreterEcoute();
				}
			}

			void ArreterEcoute() {
				mEcoute = false;
				mSon.ArreterMusique();
			}

			void DessinerEditeur(nkgui::NkGuiDrawList &dl, const ecran::Disposition &d) {
				const ecran::ActionEditeur a = mEditeur.Dessiner(Gui(), dl, FontSmall(), d.largeur, d.hauteur, TempsEcouteMs());
				switch (a.type) {
					case ecran::ActionEditeur::Type::Rien:       break;
					case ecran::ActionEditeur::Type::Entendre:   mSon.JouerLame(a.lame); break;
					case ecran::ActionEditeur::Type::Ecouter:    Charger(DureeEcoute(), Suite::Ecoute); break;
					case ecran::ActionEditeur::Type::Arreter:    ArreterEcoute(); break;
					case ecran::ActionEditeur::Type::Enregistre: MorceauEnregistre(); break;
					case ecran::ActionEditeur::Type::Fermer:     FermerEditeur(); break;
					case ecran::ActionEditeur::Type::Jouer:
						mEcoute = false;
						gCheminMorceau = mEditeur.Chemin();
						mMorceau = mEditeur.LeMorceau();
						Charger(DureeMusiqueSolo(), Suite::Solo);
						break;
				}
			}

			// ── Jouer (solo, ou répondre à deux) ─────────────────────────────────

			void LancerSolo() {
				mAvanceMs = AVANCE_SOLO_MS;
				mPartie.Charger(mMorceau);
				mJournal.Commencer(gCheminMorceau.CStr());
				mRepriseProposee = false;
				mSon.LancerMusique(DureeMusiqueSolo());
				mJeuEnCours = true;
				mFinAnnoncee = false;
				mMotAge = 99.f;
			}

			/// S4 : rejoue le journal enregistré et repart 2 s avant l'instant où la partie s'était arrêtée.
			void Reprendre() {
				const PartieEnCours &enCours = mSauvegarde.partie;
				mRepriseProposee = false;
				if (!RejouerPartie(enCours, mMorceau, mPartie)) {
					logger.Warn("[sauvegarde] reprise refusee : le journal ne redonne pas le meme etat ; nouvelle partie");
					LancerSolo();
					return;
				}
				mJournal.Reprendre(enCours);
				// TempsJuge = TempsSon - avance - décalage : au début de la musique, on est à T - 2 s.
				mAvanceMs = AVANCE_SOLO_MS - enCours.tempsMs;
				const int64 reste = mMorceau.DureeMs() - enCours.tempsMs;
				mSon.LancerMusique(AVANCE_SOLO_MS + (reste > 0 ? reste : 0) + 3000);
				mJeuEnCours = true;
				mFinAnnoncee = mPartie.EstFinie();
				mMotAge = 99.f;
				logger.Info("[sauvegarde] partie reprise a {0} ms : {1} evenements rejoues, score {2}, serie {3}",
							enCours.tempsMs, (unsigned long long)enCours.evenements.Size(), mPartie.Score(), mPartie.Serie());
			}

			/// Écrit la sauvegarde (réglages + partie en cours, s'il y en a une).
			void Enregistrer() {
				(void)mChronoSauvegarde.Reset();
				mSauvegarde.reglages.decalageMs = mDecalageMs;
				if (mJournal.Actif()) {
					mSauvegarde.partie = mJournal.Etat(mPartie, TempsJugeMs());
				} else if (gMode == Mode::Solo && !mRepriseProposee) {
					mSauvegarde.partie.Effacer();
				}
				// S4 : l'écriture (~12 ms) se fait sur le fil de travail, avec une copie. Une seule file : dans l'ordre.
				NkChrono c;
				const Sauvegarde copie = mSauvegarde;
				mFil.Ajouter([this, copie] {
					NkChrono duree;
					const bool ok = EcrireSauvegardeSure(gCheminSauvegarde.CStr(), copie);
					const float64 ms = duree.Elapsed().milliseconds;
					threading::NkScopedLockMutex verrou(mVerrouMesure);
					++mEcritures;
					mEcrituresRatees += ok ? 0 : 1;
					mSommeEcritureMs += ms;
					mMaxEcritureMs = ms > mMaxEcritureMs ? ms : mMaxEcritureMs;
				});
				const float64 depot = c.Elapsed().milliseconds;
				mMaxDepotMs = depot > mMaxDepotMs ? depot : mMaxDepotMs;
				SignalerEcrituresRatees();
			}

			/// Le journal du moteur n'est écrit que par le fil principal.
			void SignalerEcrituresRatees() {
				uint32 ratees = 0;
				{
					threading::NkScopedLockMutex verrou(mVerrouMesure);
					ratees = mEcrituresRatees;
					mEcrituresRatees = 0;
				}
				if (ratees > 0) {
					logger.Warn("[sauvegarde] {0} ecriture(s) impossible(s) : {1}", ratees, gCheminSauvegarde.CStr());
				}
			}

			void Frapper(int32 lame) {
				mSon.JouerLame(lame);
				if (gMode == Mode::Duo && mDuel.Phase() == reseau::PhaseDuel::Composer) {
					mAnim.Frapper(lame, EtatNote::AVenir);
					reseau::Message m;
					// S5 : un chronomètre, pas l'horloge du son. Celle-ci s'arrête à la fin de la musique (40 s) :
					// après une longue réflexion, les 6 notes tombaient au même instant.
					if (mDuel.NoterFrappe(lame, static_cast<int64>(mChronoPhrase.Elapsed().milliseconds), m)) {
						mLiaison.Envoyer(m);
					}
					return;
				}
				if (!mJeuEnCours) {
					mAnim.Frapper(lame, EtatNote::AVenir);
					return;
				}
				// L'instant est lu au moment de la frappe, pas à l'image suivante.
				const ResultatFrappe r = mJournal.Frapper(mPartie, lame, TempsJugeMs());
				mAnim.Frapper(lame, r.jugement);
				if (r.AToucheUneNote()) {
					MontrerMot(r.jugement, r.ecartMs);
					mSon.JouerBruitage(r.jugement == EtatNote::Parfaite ? son::Bruitage::Parfaite : son::Bruitage::Juste);
				}
			}

			void TickPartie() {
				const int64 t = TempsJugeMs();
				if (gAuto) {
					// L'automate frappe chaque note à son instant, avec un petit retard (solo et hôte 15 ms, invité 70 ms).
					const int64 retard = gMode == Mode::Duo && gRole == reseau::RoleDuel::Invite ? 70 : 15;
					const Morceau &m = mPartie.LeMorceau();
					for (usize i = m.PremiereAVenir(); i < m.NombreDeNotes(); ++i) {
						if (!m.NoteA(i).EstJouee() && m.NoteA(i).tempsMs + retard <= t) {
							Frapper(m.NoteA(i).lame);
						}
					}
				}
				const int32 ratees = mJournal.Avancer(mPartie, t);
				if (ratees > 0 && gAuto) {
					logger.Info("[auto] {0} note(s) ratee(s) a {1} ms (image de {2} ms)", ratees, t,
								NkPrintf("%.1f", mMesure.n ? mDerniereIntervalleMs : 0.0).CStr());
				}
				if (ratees > 0) {
					MontrerMot(EtatNote::Ratee, 0);
					mSon.JouerBruitage(son::Bruitage::Ratee);
				}
				if (mPartie.EstFinie() && !mFinAnnoncee) {
					mFinAnnoncee = true;
					if (gMode == Mode::Solo) {
						mSon.JouerBruitage(mPartie.Etat() == EtatPartie::Victoire ? son::Bruitage::Victoire
																				   : son::Bruitage::Defaite);
						// S4 : la partie est finie, elle n'est plus à reprendre ; le score entre dans les records.
						mRecord = mSauvegarde.NoterScore(gCheminMorceau.CStr(), mPartie.Score());
						mJournal.Arreter();
						Enregistrer();
						logger.Info("[partie] finie : {0}, score {1}{2}", NomEtatPartie(mPartie.Etat()), mPartie.Score(),
									mRecord ? " (record)" : "");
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

				if (mPhaseVue == reseau::PhaseDuel::Ecouter) {
					TickEcoutePhrase();
				}
				const reseau::PhaseDuel phase = mDuel.Phase();
				if (phase != mPhaseVue) {
					EntrerPhase(phase);
					mPhaseVue = phase;
				}

				if (phase == reseau::PhaseDuel::Composer && TempsSonMs() >= MUSIQUE_COMPOSER_MS) {
					mSon.LancerMusique(30000); // il réfléchit longtemps : la musique reprend, sur la mesure
				}
				if (gAuto && phase == reseau::PhaseDuel::Composer) {
					// L'automate compose : une frappe toutes les 350 ou 450 ms.
					const int64 t = static_cast<int64>(mChronoPhrase.Elapsed().milliseconds);
					if (t >= mProchaineFrappeAuto) {
						const int32 k = mDuel.FrappesComposees();
						Frapper((k * 3 + mDuel.Manche() * 2) % NB_LAMES);
						mProchaineFrappeAuto = t + 350 + (k % 2) * 100;
					}
				}
			}

			/// S5 : la phrase de l'autre, rejouée à son rythme sur l'horloge d'ici.
			void TickEcoutePhrase() {
				const int64 t = TempsSonMs();
				int32 lame = 0;
				int64 retard = 0;
				while (mDuel.NoteAEntendre(t, lame, retard)) {
					mSon.JouerLame(lame);
					mAnim.Frapper(lame, EtatNote::AVenir);
					++mNotesEntendues;
					mSommeRetardEcoute += retard;
					mMaxRetardEcoute = retard > mMaxRetardEcoute ? retard : mMaxRetardEcoute;
				}
				(void)mDuel.TerminerEcoute(t);
			}

			void EntrerPhase(reseau::PhaseDuel phase) {
				logger.Info("[duo] manche {0} : {1}", mDuel.Manche() + 1, reseau::NomPhase(phase));
				switch (phase) {
					case reseau::PhaseDuel::Composer:
						mJeuEnCours = false;
						mSon.LancerMusique(30000); // l'accompagnement aide à poser un rythme
						(void)mChronoPhrase.Reset();
						mProchaineFrappeAuto = 1000 + (mDuel.Manche() < 2 ? gAttenteAuto : 0);
						break;
					case reseau::PhaseDuel::Ecouter:
						mJeuEnCours = false;
						logger.Info("[duo] phrase recue : {0} notes sur {1} ms", mDuel.PhraseARejouer().NombreDeNotes(),
									mDuel.PhraseARejouer().DureeMs() - reseau::PHRASE_DEBUT_MS);
						mSon.LancerMusique(mDuel.PhraseARejouer().DureeMs() + 3000);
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
				mSon.LancerMetronome();
			}

			void FrapperCalibrage() {
				// Le clic k est joué à k x 500 ms de l'horloge du son : on compare l'instant brut.
				if (mCalibrage.Frapper(TempsSonMs())) {
					mDecalageMs = mCalibrage.DecalageMs();
					logger.Info("[calibrage] decalage {0} ms (etendue {1} ms, {2} frappes rejetees)", mDecalageMs,
								mCalibrage.EtendueMs(), mCalibrage.FrappesRejetees());
					mSauvegarde.reglages.calibre = true;
					Enregistrer(); // S4 : le décalage est gardé pour les prochaines parties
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
					Charger(DureeMusiqueSolo(), Suite::Solo);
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
					case reseau::PhaseDuel::AttendreScore:  return "L'autre ecoute puis rejoue ta phrase...";
					case reseau::PhaseDuel::AttendrePhrase: return "L'autre compose sa phrase...";
					case reseau::PhaseDuel::Ecouter:        return "Ecoute sa phrase...";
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
					const NkString interrompue =
						NkPrintf("Partie interrompue a %.1f s : R pour la reprendre, Espace pour une nouvelle",
								 static_cast<float64>(mSauvegarde.partie.tempsMs) / 1000.0);
					const char *etat = mRepriseProposee ? interrompue.CStr()
									   : t < 0 ? "Pret ?   (C : calibrage, E : editeur)"
									   : mPartie.Etat() == EtatPartie::Victoire ? (mRecord ? "Victoire, et record ! Espace pour rejouer"
																						   : "Victoire ! Espace pour rejouer")
									   : mPartie.Etat() == EtatPartie::Defaite  ? "Defaite... Espace pour rejouer"
																				: "";
					renderer::NkTexte(dl, FontSmall(), 24.f, 16.f + hCorps, etat, creme);
					renderer::NkTexteADroite(dl, FontSmall(), d.largeur - 24.f, 16.f + hTitre + 20.f,
											 NkPrintf("record %d", mSauvegarde.MeilleurPour(gCheminMorceau.CStr())).CStr(), creme);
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
								  NkPrintf("image %.2f ms (max %.1f)  travail %.2f ms  decalage %+lld ms  %s", mMesure.Moyenne(),
										   mMesure.maxi, mMesure.MoyenneTravail(), static_cast<long long>(mDecalageMs),
										   mSauvegarde.reglages.coupe ? "son coupe (X)"
																	  : NkPrintf("musique %d %% (haut/bas, X coupe)",
																				 mSauvegarde.reglages.volumeMusiquePct).CStr()).CStr(),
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
				if (mNotesEntendues > 0) {
					logger.Info("[mesure ecoute] {0} notes rejouees ; retard sur le rythme de l'autre : moyen {1} ms, max {2} ms",
								mNotesEntendues,
								NkPrintf("%.1f", static_cast<float64>(mSommeRetardEcoute) / mNotesEntendues).CStr(), mMaxRetardEcoute);
				}
			}

			// ── État ────────────────────────────────────────────────────────────

			Morceau mMorceau;
			Partie mPartie;
			Sauvegarde mSauvegarde;     ///< S4 : réglages, records, partie en cours
			JournalPartie mJournal;     ///< S4 : le journal de la partie solo, pour la reprise
			NkChrono mChronoSauvegarde;
			bool mRepriseProposee = false;
			bool mRecord = false;
			ecran::FilTravail mFil;     ///< S4 : fabrique les sons, écrit la sauvegarde
			NkAtomic<bool> mSonPret{false};
			Suite mSuite = Suite::Solo;
			NkChrono mChronoChargement;
			ecran::EcranEditeur mEditeur;
			bool mEcoute = false;
			int64 mEcouteDepartMs = 0;
			int64 mEcouteVueMs = 0;     ///< les notes jusqu'ici ont été jouées
			float64 mMaxDepotMs = 0.0;
			threading::NkMutex mVerrouMesure; ///< protège les 4 mesures qui suivent
			uint32 mEcrituresRatees = 0;
			uint32 mEcritures = 0;
			float64 mSommeEcritureMs = 0.0;
			float64 mMaxEcritureMs = 0.0;
			son::SonBalafon mSon;
			Calibrage mCalibrage;
			reseau::Liaison mLiaison;
			reseau::Duel mDuel;
			NkVector<reseau::Message> mEnAttente;
			reseau::PhaseDuel mPhaseVue = reseau::PhaseDuel::Connexion;
			bool mAEteRelie = false;
			int32 mNotesEntendues = 0;  ///< S5 : mesure de l'écoute
			int64 mSommeRetardEcoute = 0;
			int64 mMaxRetardEcoute = 0;
			NkString mMessageErreur;

			Ecran mEcran = Ecran::Jeu;
			bool mJeuEnCours = false;
			bool mFinAnnoncee = false;
			int64 mAvanceMs = AVANCE_SOLO_MS;
			int64 mDecalageMs = 0;
			int64 mProchaineFrappeAuto = 0;
			NkChrono mChronoFin;
			NkChrono mChronoPhrase;     ///< S5 : date les frappes de la phrase que je compose

			ecran::AnimLames mAnim;
			NkChrono mDerniereImage;
			NkChrono mDebutTravail;
			MesureImages mMesure;
			uint64 mImages = 0;
			float64 mDerniereIntervalleMs = 0.0;

			EtatNote mMot = EtatNote::AVenir;
			int64 mMotEcart = 0;
			float32 mMotAge = 99.f;
	};

} // namespace

NKENTSEU_DEFINE_APP_DATA(([]() {
	nkentseu::NkAppData d{};
	d.appName = "Balafon";
	d.appVersion = "0.5.0";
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
		} else if (a == "--editer") {
			gEditer = true;
		} else if (a == "--auto") {
			gAuto = true;
		} else if (a == "--attente" && suivant && state.args[i + 1].ToInt64(s)) {
			gAttenteAuto = s;
		} else if (a == "--decalage" && suivant && state.args[i + 1].ToInt64(s)) {
			gDecalage = s;
			gDecalageDonne = true;
		} else if (a == "--sauvegarde" && suivant) {
			gCheminSauvegarde = state.args[i + 1];
		} else if (a == "--reprendre") {
			gReprendre = true;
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
