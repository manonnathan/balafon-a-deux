// =============================================================================
// ecran/Balafon2D.h — dessine le balafon, les notes qui arrivent et les jugements.
// Fonctions libres : elles ne connaissent pas l'application, seulement ce
// qu'elles dessinent (la logique vient de regles/, en lecture seule).
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKGui/Core/NkGuiDrawList.h"
#include "NKGui/Core/NkGuiFont.h"
#include "regles/Lame.h"
#include "regles/Morceau.h"

namespace balafon {
	namespace ecran {

		using namespace nkentseu;

		/// Où tout se place, recalculé à chaque image depuis la taille de la fenêtre.
		struct Disposition {
			float32 largeur = 0.f;
			float32 hauteur = 0.f;
			float32 xLames = 0.f;      ///< bord gauche de la première lame
			float32 pasLame = 0.f;     ///< largeur d'une colonne (lame + espace)
			float32 ligneFrappeY = 0.f;///< haut des lames : là où les notes doivent arriver
			float32 pixelsParMs = 0.f; ///< vitesse de chute des notes

			static Disposition Pour(float32 largeur, float32 hauteur) noexcept;
			float32 CentreColonne(int32 lame) const noexcept { return xLames + pasLame * (static_cast<float32>(lame) + 0.5f); }
		};

		/// L'animation d'une lame : 1 juste après la frappe, décroît jusqu'à 0.
		struct AnimLames {
			float32 eclat[NB_LAMES] = {};
			EtatNote dernierJugement[NB_LAMES] = {};
			void Frapper(int32 lame, EtatNote jugement) noexcept;
			void Avancer(float32 dtSecondes) noexcept;
		};

		/// Le fond, les colonnes et la ligne de frappe.
		void DessinerFond(nkgui::NkGuiDrawList &dl, const Disposition &d);

		/// Le balafon : cadre en bois, lames de longueurs décroissantes, calebasses dessous.
		/// `anim` fait s'enfoncer et briller la lame frappée.
		void DessinerBalafon(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *petite, const Disposition &d,
							 const AnimLames &anim);

		/// Les notes à venir qui sont dans l'écran, à l'instant `tempsMs` du morceau.
		void DessinerNotes(nkgui::NkGuiDrawList &dl, const Disposition &d, const Morceau &morceau, int64 tempsMs);

		/// La couleur d'un jugement (parfaite, juste, ratée).
		nkgui::NkColor CouleurJugement(EtatNote etat, uint8 alpha = 255) noexcept;

		/// Le nom de la touche de chaque lame, tel qu'écrit sous la lame (clavier AZERTY).
		const char *NomToucheAzerty(int32 lame) noexcept;

	} // namespace ecran
} // namespace balafon
