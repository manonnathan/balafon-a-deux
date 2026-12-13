// regles/Lame.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#include "Lame.h"

namespace balafon {

	namespace {
		// Gamme pentatonique sur deux octaves partielles : courante sur les balafons.
		const char *const kNoms[NB_LAMES] = { "do", "re", "mi", "sol", "la", "do'", "re'", "mi'" };
	}

	Lame LameDuBalafon(int32 indice) noexcept {
		Lame lame;
		if (!IndiceLameValide(indice)) {
			return lame;
		}
		lame.indice = indice;
		lame.nom = kNoms[indice];
		return lame;
	}

} // namespace balafon
