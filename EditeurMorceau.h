// =============================================================================
// regles/EditeurMorceau.h — S4 : la logique de l'éditeur de morceaux, sans écran.
// Une grille (temps calés sur un pas, 8 lames) : un clic ajoute une note ou la
// retire. Annuler / rétablir. L'écran NKGui est dans ecran/EcranEditeur.h.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "Morceau.h"

namespace balafon {

	constexpr int64 EDITEUR_DUREE_MAX_MS = 180000; ///< on ne pose pas de note après 3 minutes
	constexpr usize EDITEUR_ANNULATIONS_MAX = 64;

	enum class EffetClic : uint8 { Rien, Ajoutee, Retiree };

	class EditeurMorceau {
		public:
			/// Commence à modifier une copie de ce morceau (l'historique est oublié).
			void Ouvrir(const Morceau &m);
			const Morceau &LeMorceau() const noexcept { return mMorceau; }

			int64 PasMs() const noexcept { return mPasMs; }
			void ChangerPas(int64 pasMs) noexcept { mPasMs = pasMs < 1 ? 1 : pasMs; }

			/// Le trait de la grille le plus proche (jamais avant 0).
			int64 Caler(int64 tempsMs) const noexcept;

			/// L'indice de la note de cette lame la plus proche de tempsMs, à moins d'un demi-pas ;
			/// NombreDeNotes() s'il n'y en a pas. Trouve aussi les notes hors de la grille.
			usize NoteSous(int64 tempsMs, int32 lame) const noexcept;

			/// Un clic : retire la note qui est dessous, sinon en ajoute une sur la grille.
			EffetClic Basculer(int64 tempsMs, int32 lame);

			/// Retire toutes les notes (peut être annulé).
			void ToutEffacer();
			void ChangerTitre(const char *titre);

			bool PeutAnnuler() const noexcept { return mAvant.Size() != 0; }
			bool PeutRetablir() const noexcept { return mApres.Size() != 0; }
			bool Annuler();
			bool Retablir();

			bool EstModifie() const noexcept { return mModifie; }
			void MarquerEnregistre() noexcept { mModifie = false; }

		private:
			void Retenir(); ///< à appeler juste avant de changer les notes

			Morceau mMorceau;
			NkVector<Morceau> mAvant;
			NkVector<Morceau> mApres;
			int64 mPasMs = 250; ///< une croche à 120 bpm (le tempo de l'accompagnement)
			bool mModifie = false;
	};

} // namespace balafon
