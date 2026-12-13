// =============================================================================
// regles/LecteurMorceau.h — lit un morceau écrit en texte (voir FORMAT.md).
//
//     # un commentaire
//     titre Le premier morceau
//     0     0
//     500   2
//
// Une note par ligne : « temps lame », le temps en millisecondes depuis le
// début du morceau, la lame de 0 à NB_LAMES - 1. Les lignes vides et les
// commentaires (#) sont ignorés. La première ligne fausse arrête la lecture
// et dit pourquoi.
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"
#include "Morceau.h"

namespace balafon {

	using namespace nkentseu;

	enum class ErreurLecture : uint8 {
		Aucune,
		FichierIntrouvable, ///< le fichier n'existe pas ou est vide
		ChampManquant,      ///< il manque le temps ou la lame
		NombreInvalide,     ///< un champ n'est pas un entier positif
		LameHorsBalafon,    ///< lame < 0 ou >= NB_LAMES
		TropDeChamps,       ///< quelque chose après la lame
		MorceauVide         ///< aucune note dans tout le texte
	};

	const char *NomErreur(ErreurLecture e) noexcept;

	struct ResultatLecture {
		ErreurLecture erreur = ErreurLecture::Aucune;
		int32 ligne = 0;       ///< numéro (à partir de 1) de la ligne fautive, 0 sinon
		int32 notesLues = 0;

		bool Ok() const noexcept { return erreur == ErreurLecture::Aucune; }
	};

	/// Lit le texte d'un morceau. `morceau` est vidé d'abord ; en cas d'erreur,
	/// il garde les notes lues avant la ligne fautive.
	ResultatLecture LireMorceau(const char *texte, Morceau &morceau);

	/// Lit le fichier puis appelle LireMorceau (NKFileSystem, pas de libc).
	ResultatLecture ChargerMorceau(const char *chemin, Morceau &morceau);

} // namespace balafon
