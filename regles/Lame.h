// =============================================================================
// regles/Lame.h — une lame du balafon.
// Logique pure : aucune fenêtre, aucun son, aucun réseau ici.
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"

namespace balafon {

	using namespace nkentseu;

	/// Nombre de lames du balafon dessiné (de la plus grave, 0, à la plus aiguë).
	constexpr int32 NB_LAMES = 8;

	/// Une lame : son indice et son nom de note. La touche du clavier et le son
	/// sont branchés ailleurs (ecran/ et son/), pas ici.
	struct Lame {
		int32 indice = -1;
		const char *nom = "";

		/// Vrai si l'indice désigne une lame du balafon.
		bool EstValide() const noexcept { return indice >= 0 && indice < NB_LAMES; }
	};

	/// Indice valide ? (utile au lecteur de morceaux pour refuser une ligne).
	inline bool IndiceLameValide(int32 indice) noexcept { return indice >= 0 && indice < NB_LAMES; }

	/// Les lames du balafon, de 0 à NB_LAMES - 1. Une lame hors bornes rend une
	/// lame non valide (indice -1).
	Lame LameDuBalafon(int32 indice) noexcept;

} // namespace balafon
