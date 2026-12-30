// =============================================================================
// regles/Partie.h — S3 : la logique complète d'une partie.
//
// Une Partie possède son morceau et son juge, et décide de la fin :
//   - DÉFAITE  : DEFAITE_RATEES_AFFILEE notes ratées d'affilée ;
//   - VICTOIRE : le morceau est fini avec au moins VICTOIRE_TAUX_PCT % de notes
//                réussies (parfaites + justes), frappes en trop comprises (voir TauxReussitePct) ;
//   - sinon, morceau fini sous le seuil : défaite aussi.
//
// Elle n'avance QUE par deux événements, horodatés par l'appelant :
//   Frapper(lame, tempsMs) et Avancer(tempsMs).
// Deux copies qui reçoivent les mêmes événements dans le même ordre sont donc
// identiques, octet pour octet : Empreinte() le vérifie (mode à deux, S3).
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"
#include "Juge.h"
#include "Lame.h"
#include "Morceau.h"

namespace balafon {

	using namespace nkentseu;

	constexpr int32 DEFAITE_RATEES_AFFILEE = 8;
	constexpr int32 VICTOIRE_TAUX_PCT = 60;

	enum class EtatPartie : uint8 {
		EnCours,
		Victoire,
		Defaite
	};

	const char *NomEtatPartie(EtatPartie e) noexcept;

	class Partie {
		public:
			Partie() : mJuge(mMorceau) {}
			/// Copie : un morceau et un juge NEUFS sur la copie du morceau (le juge garde une référence).
			Partie(const Partie &autre);
			Partie &operator=(const Partie &) = delete;

			/// Remplace le morceau (copie) et remet tout à zéro.
			void Charger(const Morceau &morceau);

			/// Une frappe. Sans effet si la partie est finie.
			ResultatFrappe Frapper(int32 lame, int64 tempsMs);

			/// Le temps passe : notes ratées, puis fin de partie éventuelle. Rend les notes ratées à cet appel.
			int32 Avancer(int64 tempsMs);

			/// Tout reprendre au début (même morceau).
			void Recommencer() noexcept;

			EtatPartie Etat() const noexcept { return mEtat; }
			bool EstFinie() const noexcept { return mEtat != EtatPartie::EnCours; }

			int32 Score() const noexcept { return mJuge.Score(); }
			int32 Serie() const noexcept { return mJuge.Serie(); }
			int32 MeilleureSerie() const noexcept { return mJuge.MeilleureSerie(); }
			int32 RateesAffilee() const noexcept { return mRateesAffilee; }

			/// Frappes dans le vide depuis la première note (avant : le joueur essaie ses touches, on ne compte pas).
			int32 FrappesVides() const noexcept { return mFrappesVides; }

			/// Réussites (parfaites + justes) en pourcentage des notes déjà jouées (0 si aucune).
			/// S5 : une frappe dans le vide est tolérée par note jouée ; au-delà, chacune compte comme une
			/// note ratée. Sans cela, marteler les 8 lames sans écouter faisait gagner.
			int32 TauxReussitePct() const noexcept;

			const Morceau &LeMorceau() const noexcept { return mMorceau; }

			/// Résumé de tout l'état (états des notes, score, séries, fin) :
			/// deux parties identiques ont la même empreinte (FNV-1a 64 bits).
			uint64 Empreinte() const noexcept;

		private:
			void NoterJugement(EtatNote jugement) noexcept;
			void DeciderFin() noexcept;

			Morceau mMorceau;
			Juge mJuge;
			EtatPartie mEtat = EtatPartie::EnCours;
			int32 mRateesAffilee = 0;
			int32 mFrappesVides = 0;
	};

} // namespace balafon
