// regles/Note.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#include "Note.h"

namespace balafon {

	const char *NomEtat(EtatNote etat) noexcept {
		switch (etat) {
			case EtatNote::AVenir:   return "a venir";
			case EtatNote::Parfaite: return "parfaite";
			case EtatNote::Juste:    return "juste";
			case EtatNote::Ratee:    return "ratee";
		}
		return "?";
	}

} // namespace balafon
