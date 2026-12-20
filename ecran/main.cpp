// =============================================================================
// ecran/main.cpp — S2 : la fenêtre du jeu « Le balafon, à deux ».
//
// Ce qu'elle fait au S2 :
//   - affiche le balafon et les notes qui arrivent vers la ligne de frappe ;
//   - branche une touche sur chaque lame (Q S D F J K L M en AZERTY) ;
//   - anime la lame frappée (elle s'enfonce, blanchit et s'entoure de la
//     couleur du jugement) et fait grossir puis s'effacer le mot du jugement ;
//   - écrit le score et la série en police NKFont (DroidSans embarquée) ;
//   - mesure le temps d'image (voir MESURES.md).
//
// Le temps du morceau vient de l'HORLOGE DU SON (S3 : son/SonBalafon.h), lue à chaque image et à
// chaque frappe : jamais un pas fixe. Sans carte son, un chronomètre prend le relais
// (voir TempsMorceauMs()).
//
// Arguments : --morceau <chemin>   (défaut : ressources/morceaux/premier.txt)
//             --images N           s'arrête seul après N images et écrit la mesure.
// Touches   : Échap quitte, Espace recommence.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKContainers/String/NkFormat.h"
#include "NKCore/Text/NkSortie.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKTime/NkChrono.h"
#include "NKWindow/NKMain.h"

#include "ecran/Balafon2D.h"
#include "regles/Juge.h"
#include "regles/Partie.h"
#include "son/SonBalafon.h"
#include "regles/LecteurMorceau.h"

using namespace nkentseu;
using namespace balafon;

namespace {

	uint64 gImagesMax = 0;
	NkString gCheminMorceau = "ressources/morceaux/premier.txt";

	/// Les notes commencent 2 s après l'ouverture : le temps de les voir descendre.
	constexpr int64 AVANCE_MS = 2000;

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
			JeuBalafon() {
				Config().title = "Le balafon, a deux";
				Config().width = 1024;
				Config().height = 640;
			}

		protected:
			bool OnGuiInit() override {
				const ResultatLecture r = ChargerMorceau(gCheminMorceau.CStr(), mMorceau);
				if (!r.Ok()) {
					logger.Error("[balafon] morceau {0} : {1} (ligne {2})", gCheminMorceau.CStr(), NomErreur(r.erreur), r.ligne);
					NkPrintfSortie("[balafon] morceau %s illisible : %s (ligne %d)\n", gCheminMorceau.CStr(),
								   NomErreur(r.erreur), r.ligne);
				}
				// S3 (Nathan) : la logique complète (Partie) et le son ; la musique donne l'heure.
				mPartie.Charger(mMorceau);
				mSon.Demarrer();
				mSon.LancerMusique(DureeMusiqueMs());
				(void)mDerniereImage.Reset();
				return true;
			}

			/// L'instant du morceau, en ms (négatif pendant l'avance), lu sur l'horloge
			/// du son (son/HorlogeSon.h) ; sans carte son, sur un chronomètre.
			int64 TempsMorceauMs() noexcept {
				return static_cast<int64>(mSon.TempsMs()) - AVANCE_MS;
			}

			/// La musique couvre l'avance, tout le morceau et 3 s de plus.
			int64 DureeMusiqueMs() const noexcept {
				return AVANCE_MS + mMorceau.DureeMs() + 3000;
			}

			bool OnKeyPress(const NkKeyPressEvent &e) override {
				const NkKey k = e.GetKey();
				if (k == NkKey::NK_ESCAPE) {
					Quit();
					return true;
				}
				if (k == NkKey::NK_SPACE) {
					mPartie.Recommencer();
					mSon.LancerMusique(DureeMusiqueMs());
					mFinAnnoncee = false;
					mMotAge = 99.f;
					return true;
				}
				const int32 lame = LamePourTouche(k);
				if (lame < 0) {
					return false;
				}
				// L'instant est lu au moment de la frappe, pas à l'image suivante.
				const ResultatFrappe r = mPartie.Frapper(lame, TempsMorceauMs());
				mSon.JouerLame(lame);
				mAnim.Frapper(lame, r.jugement);
				if (r.AToucheUneNote()) {
					MontrerMot(r.jugement, r.ecartMs);
					mSon.JouerBruitage(r.jugement == EtatNote::Parfaite ? son::Bruitage::Parfaite : son::Bruitage::Juste);
				}
				return true;
			}

			void OnTick(float32 deltaTime) override {
				const float64 intervalle = mDerniereImage.Reset().milliseconds;
				(void)mDebutTravail.Reset();
				if (mImages > 0) {
					mMesure.Intervalle(intervalle);
				}
				++mImages;

				const int32 ratees = mPartie.Avancer(TempsMorceauMs());
				if (ratees > 0) {
					MontrerMot(EtatNote::Ratee, 0);
					mSon.JouerBruitage(son::Bruitage::Ratee);
				}
				if (mPartie.EstFinie() && !mFinAnnoncee) {
					mFinAnnoncee = true;
					mSon.JouerBruitage(mPartie.Etat() == EtatPartie::Victoire ? son::Bruitage::Victoire
																			   : son::Bruitage::Defaite);
				}
				mAnim.Avancer(deltaTime);
				mMotAge += deltaTime;

				if (gImagesMax != 0 && mImages >= gImagesMax) {
					EcrireMesure();
					Quit();
				}
			}

			void OnDraw(nkgui::NkGuiDrawList &dl) override {
				const ecran::Disposition d = ecran::Disposition::Pour(LargeurLogique(), HauteurLogique());
				const int64 t = TempsMorceauMs();

				ecran::DessinerFond(dl, d);
				if (!mPartie.EstFinie()) { // partie finie : les notes restantes ne tombent plus
					ecran::DessinerNotes(dl, d, mPartie.LeMorceau(), t);
				}
				ecran::DessinerBalafon(dl, FontSmall(), d, mAnim);
				DessinerTexte(dl, d, t);

				if (mImages > 1) {
					mMesure.Travail(mDebutTravail.Elapsed().milliseconds);
				}
			}

			void OnShutdown() override {
				if (gImagesMax == 0) {
					EcrireMesure();
				}
				mSon.Arreter();
			}

		private:
			void MontrerMot(EtatNote jugement, int64 ecartMs) noexcept {
				mMot = jugement;
				mMotEcart = ecartMs;
				mMotAge = 0.f;
			}

			void DessinerTexte(nkgui::NkGuiDrawList &dl, const ecran::Disposition &d, int64 t) {
				const nkgui::NkColor creme(240, 228, 200);

				// Le score, en grand (NKFont, DroidSans embarquée).
				renderer::NkTexteADroite(dl, FontTitle(), d.largeur - 24.f, 16.f,
										 NkPrintf("%d", mPartie.Score()).CStr(), creme);
				renderer::NkTexteADroite(dl, FontSmall(), d.largeur - 24.f, 16.f + renderer::NkTexteHauteurLigne(FontTitle(), 40.f),
										 NkPrintf("serie %d  (meilleure %d)", mPartie.Serie(), mPartie.MeilleureSerie()).CStr(),
										 creme);

				renderer::NkTexte(dl, FontBody(), 24.f, 16.f, mMorceau.Titre().CStr(), creme);
				const char *etat = t < 0 ? "Pret ?"
						: mPartie.Etat() == EtatPartie::Victoire ? "Victoire ! Espace pour rejouer"
						: mPartie.Etat() == EtatPartie::Defaite  ? "Defaite... Espace pour rejouer"
																 : "";
				renderer::NkTexte(dl, FontSmall(), 24.f, 16.f + renderer::NkTexteHauteurLigne(FontBody(), 24.f), etat, creme);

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

				// La mesure du temps d'image, en bas à gauche.
				renderer::NkTexte(dl, FontSmall(), 12.f, d.hauteur - 22.f,
								  NkPrintf("image %.2f ms (max %.1f)  travail %.2f ms", mMesure.Moyenne(), mMesure.maxi,
										   mMesure.MoyenneTravail()).CStr(),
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

			Morceau mMorceau;
			Partie mPartie;          ///< S3 : la logique complète (copie du morceau)
			son::SonBalafon mSon;    ///< S3 : sons des lames, musique, bruitages ; horloge du jeu
			bool mFinAnnoncee = false;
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
	d.appVersion = "0.2.0";
	return d;
})());

int nkmain(const nkentseu::NkEntryState &state) {
	for (usize i = 0; i + 1 < state.args.Size(); ++i) {
		uint64 n = 0;
		if (state.args[i] == "--images" && state.args[i + 1].ToUInt64(n)) {
			gImagesMax = n;
		}
		if (state.args[i] == "--morceau") {
			gCheminMorceau = state.args[i + 1];
		}
	}
	return nkentseu::renderer::NkCanvasApp::Run<JeuBalafon>(state);
}
