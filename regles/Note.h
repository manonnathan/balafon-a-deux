// =============================================================================
// regles/Note.h — une note du morceau : quelle lame, à quel instant.
// Les temps sont en millisecondes depuis le début du morceau, sur l'horloge du
// son (jamais un pas de temps fixe).
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"

namespace balafon {

	using namespace nkentseu;

	/// Où en est une note. Le jugement (parfaite, juste, ratée) arrive au S2.
	enum class EtatNote : uint8 {
		AVenir,   ///< pas encore jouée
		Parfaite, ///< frappée très près de son instant
		Juste,    ///< frappée assez près
		Ratee     ///< frappée trop loin, ou passée sans frappe
	};

	/// Nom lisible d'un état (pour la console et les tests).
	const char *NomEtat(EtatNote etat) noexcept;

	struct Note {
		int64 tempsMs = 0;            ///< instant prévu, en ms depuis le début du morceau
		int32 lame = 0;               ///< indice de la lame à frapper (voir Lame.h)
		EtatNote etat = EtatNote::AVenir;

		bool EstJouee() const noexcept { return etat != EtatNote::AVenir; }
	};

} // namespace balafon
