// =============================================================================
// regles/Juge.h — juge les frappes : parfaite, juste ou ratée, à la milliseconde.
//
// Le juge ne lit aucune horloge : on lui DONNE l'instant (en ms depuis le
// début du morceau), mesuré par l'écran sur l'horloge du jeu (celle du son au
// S3). Il se teste donc en console, avec des instants choisis.
//
//   |écart| <= FENETRE_PARFAITE_MS  -> parfaite
//   |écart| <= FENETRE_JUSTE_MS     -> juste
//   note dépassée de plus de FENETRE_JUSTE_MS sans frappe -> ratée
//   frappe loin de toute note de cette lame -> « frappe dans le vide » (aucune note touchée)
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"
#include "Morceau.h"

namespace balafon {

	using namespace nkentseu;

	constexpr int64 FENETRE_PARFAITE_MS = 40;
	constexpr int64 FENETRE_JUSTE_MS = 100;
	constexpr int32 POINTS_PARFAITE = 100;
	constexpr int32 POINTS_JUSTE = 50;

	/// Le jugement d'un écart seul (frappe - note), sans morceau.
	EtatNote JugerEcart(int64 ecartMs) noexcept;

	/// Ce qu'une frappe a donné.
	struct ResultatFrappe {
		EtatNote jugement = EtatNote::AVenir; ///< AVenir = frappe dans le vide
		int64 ecartMs = 0;                    ///< frappe - note (négatif : en avance)
		int32 indiceNote = -1;                ///< note touchée, -1 si aucune

		bool AToucheUneNote() const noexcept { return indiceNote >= 0; }
	};

	class Juge {
		public:
			explicit Juge(Morceau &morceau) : mMorceau(morceau) {}

			/// Le joueur frappe `lame` à l'instant `tempsMs`. La note à venir la plus
			/// proche de cette lame, dans la fenêtre « juste », est jugée.
			ResultatFrappe Frapper(int32 lame, int64 tempsMs);

			/// Le temps passe : les notes dépassées de plus de FENETRE_JUSTE_MS
			/// deviennent ratées. Rend le nombre de notes ratées à cet appel.
			int32 Avancer(int64 tempsMs);

			int32 Score() const noexcept { return mScore; }
			int32 Serie() const noexcept { return mSerie; }        ///< réussites d'affilée
			int32 MeilleureSerie() const noexcept { return mMeilleureSerie; }
			bool Fini() const noexcept { return mMorceau.PremiereAVenir() >= mMorceau.NombreDeNotes(); }

			/// Tout reprendre au début.
			void Recommencer() noexcept;

			/// Reprend le score et les séries d'un autre juge (copie d'une Partie).
			void Reprendre(const Juge &autre) noexcept {
				mScore = autre.mScore;
				mSerie = autre.mSerie;
				mMeilleureSerie = autre.mMeilleureSerie;
			}

		private:
			void Compter(EtatNote jugement) noexcept;

			Morceau &mMorceau;
			int32 mScore = 0;
			int32 mSerie = 0;
			int32 mMeilleureSerie = 0;
	};

} // namespace balafon
