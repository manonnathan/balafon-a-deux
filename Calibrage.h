// =============================================================================
// regles/Calibrage.h — S3 : le calcul du décalage son/image.
//
// L'écran de calibrage (ecran/) fait entendre un clic tous les
// CALIBRAGE_PERIODE_MS, calé sur l'horloge du son, et le joueur frappe Espace
// en rythme avec ce qu'il ENTEND. Chaque frappe est comparée au clic le plus
// proche : l'écart (frappe - clic) mesure le retard entre le son joué et le son
// entendu (carte son, enceintes, réflexe). On garde la MÉDIANE des
// CALIBRAGE_FRAPPES premières frappes plausibles (|écart| <= 200 ms) : une
// frappe ratée ne fausse pas tout.
//
// Le jeu retire ensuite ce décalage de l'instant de chaque frappe avant de la juger.
// Pur : on lui donne les instants (ms, horloge du son).
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"

namespace balafon {

	using namespace nkentseu;

	constexpr int64 CALIBRAGE_PERIODE_MS = 500;   ///< 120 battements par minute
	constexpr int32 CALIBRAGE_FRAPPES = 8;
	constexpr int64 CALIBRAGE_ECART_MAX_MS = 200;

	class Calibrage {
		public:
			/// Une frappe à `tempsMs` (horloge du son, 0 = premier clic). Rend vrai quand le calibrage est fini.
			bool Frapper(int64 tempsMs) noexcept;

			bool Fini() const noexcept { return mNb >= CALIBRAGE_FRAPPES; }
			int32 FrappesGardees() const noexcept { return mNb; }
			int32 FrappesRejetees() const noexcept { return mRejetees; }

			/// Écart (ms) de la dernière frappe gardée (pour l'afficher).
			int64 DernierEcartMs() const noexcept { return mNb > 0 ? mEcarts[mNb - 1] : 0; }

			/// Le décalage : médiane des écarts gardés (0 s'il n'y en a pas).
			int64 DecalageMs() const noexcept;

			/// Étendue (max - min) des écarts gardés : une grande étendue = calibrage peu fiable.
			int64 EtendueMs() const noexcept;

			void Recommencer() noexcept { mNb = 0; mRejetees = 0; }

		private:
			int64 mEcarts[CALIBRAGE_FRAPPES] = {};
			int32 mNb = 0;
			int32 mRejetees = 0;
	};

} // namespace balafon
