// tests/Verif.h — la petite mécanique commune aux tests console.
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#pragma once

#include "NKCore/NkTypes.h"
#include "NKCore/Text/NkSortie.h"

namespace verif {

	inline nkentseu::int32 &Verifs() { static nkentseu::int32 n = 0; return n; }
	inline nkentseu::int32 &Echecs() { static nkentseu::int32 n = 0; return n; }

	inline void Egal(const char *quoi, long long obtenu, long long attendu) {
		++Verifs();
		if (obtenu != attendu) {
			++Echecs();
			nkentseu::NkPrintfSortie("  ECHEC  %s : obtenu %lld, attendu %lld\n", quoi, obtenu, attendu);
		}
	}

	/// Dernière ligne du test ; rend le code de sortie (0 = tout passe).
	inline int Bilan(const char *nom) {
		nkentseu::NkPrintfSortie("== %s : %d verification(s), %d echec(s) : %s ==\n", nom, Verifs(), Echecs(),
								 Echecs() == 0 ? "OK" : "ECHEC");
		nkentseu::NkFflushTout();
		return Echecs() == 0 ? 0 : 1;
	}

} // namespace verif
