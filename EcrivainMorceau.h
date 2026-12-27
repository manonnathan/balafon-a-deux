// =============================================================================
// regles/EcrivainMorceau.h — S4 : écrit un morceau au format de FORMAT.md.
// L'inverse de LecteurMorceau : relire ce qui est écrit redonne le même morceau.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "Morceau.h"

namespace balafon {

	/// Le texte du morceau (titre, puis une note par ligne). Un saut de ligne dans le titre devient un espace.
	NkString EcrireMorceau(const Morceau &morceau);

	/// Écrit le fichier par un .tmp relu, puis garde l'ancien en .bak. Faux (et l'ancien fichier reste)
	/// si le morceau est vide ou si l'écriture échoue.
	bool EnregistrerMorceau(const char *chemin, const Morceau &morceau);

} // namespace balafon
