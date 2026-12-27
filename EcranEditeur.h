// =============================================================================
// ecran/EcranEditeur.h — S4 : l'éditeur de morceaux, avec NKGui.
//
// Une ligne par lame (la grave en bas), le temps de gauche à droite. Un clic pose
// ou retire une note ; molette ou glissière « Position » pour se déplacer. La
// logique (grille, annuler) est dans regles/EditeurMorceau.h.
//
// L'écran ne joue aucun son et ne lance aucune partie : il rend une ActionEditeur,
// et c'est l'application (ecran/main.cpp) qui la fait.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKEvent/NkEvent.h"
#include "NKGui/Core/NkGuiContext.h"
#include "regles/EditeurMorceau.h"

namespace balafon {
	namespace ecran {

		using namespace nkentseu;

		struct ActionEditeur {
			enum class Type : uint8 {
				Rien,
				Entendre,   ///< une note vient d'être posée : jouer la lame
				Ecouter,    ///< jouer le morceau depuis DepartEcouteMs()
				Arreter,    ///< arrêter l'écoute
				Enregistre, ///< le fichier Chemin() vient d'être écrit
				Jouer,      ///< lancer une partie avec ce morceau
				Fermer
			};
			Type type = Type::Rien;
			int32 lame = -1;
		};

		class EcranEditeur {
			public:
				void Ouvrir(const char *chemin, const Morceau &m);

				/// Donne à NKGui la souris, la molette et le clavier : l'enveloppe du kit ne le fait pas.
				static void Transmettre(const NkEvent &e, nkgui::NkGuiInput &entree, float32 echelle);

				/// Dessine l'éditeur et traite les clics. `lectureMs` < 0 : pas d'écoute en cours.
				ActionEditeur Dessiner(nkgui::NkGuiContext &ctx, nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *petite,
									   float32 largeur, float32 hauteur, int64 lectureMs);

				/// Vrai si on peut quitter : rien à enregistrer, ou l'abandon vient d'être demandé une 2e fois.
				bool DemanderAbandon();

				bool Enregistrer();
				void Annuler() { mLogique.Annuler(); }
				void Retablir() { mLogique.Retablir(); }

				const Morceau &LeMorceau() const noexcept { return mLogique.LeMorceau(); }
				const char *Chemin() const noexcept { return mChemin; }

				/// L'écoute part du début de la mesure affichée à gauche (l'accompagnement a des mesures de 2 s).
				int64 DepartEcouteMs() const noexcept { return static_cast<int64>(mVueS) / 2 * 2000; }

			private:
				void OuvrirFichier();
				ActionEditeur DessinerGrille(nkgui::NkGuiContext &ctx, nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *petite,
											 const nkgui::NkRect &zone, int64 lectureMs);

				EditeurMorceau mLogique;
				char mTitre[96] = {};
				char mChemin[260] = {};
				float32 mVueS = 0.f; ///< le temps affiché au bord gauche, en secondes
				NkString mMessage;
				bool mAbandonDemande = false;
		};

	} // namespace ecran
} // namespace balafon
