// =============================================================================
// son/HorlogeSon.h — S3 : le temps du jeu suit l'horloge du son.
//
// La position de lecture de la musique (NKAudio) n'avance que par paquets
// (un tampon audio, environ 5 ms à 256 images / 48 kHz) : la lire telle quelle
// donnerait des notes qui avancent par saccades. L'horloge garde donc :
//   - la DERNIÈRE position annoncée par le son,
//   - l'instant (chronomètre local) où elle a changé,
// et extrapole entre deux annonces. Elle ne recule jamais, et ne dépasse pas
// la position du son de plus d'un paquet : c'est le son qui commande.
//
// Classe pure (aucun appel à NKAudio ni à une horloge) : on lui DONNE les deux
// temps, ce qui la rend testable en console (tests/test_horloge_son.cpp).
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"

namespace balafon {
	namespace son {

		using namespace nkentseu;

		class HorlogeSon {
			public:
				/// Avance maximale sur la dernière position annoncée (ms) : au-delà, on attend le son.
				static constexpr float64 AVANCE_MAX_MS = 25.0;

				/// `positionSonMs` : position de lecture annoncée par le son ;
				/// `chronoMs` : un chronomètre local qui ne recule jamais.
				/// Rend le temps du jeu, en ms.
				float64 Lire(float64 positionSonMs, float64 chronoMs) noexcept;

				/// Repart de zéro (nouvelle musique).
				void Remettre() noexcept;

				/// Combien de fois le son a avancé (pour la mesure de la granularité).
				uint64 Annonces() const noexcept { return mAnnonces; }

			private:
				bool mPret = false;
				float64 mDernierSon = 0.0;   ///< dernière position annoncée
				float64 mChronoAnnonce = 0.0;///< chrono au moment de cette annonce
				float64 mDernierRendu = 0.0; ///< pour ne jamais reculer
				uint64 mAnnonces = 0;
		};

	} // namespace son
} // namespace balafon
