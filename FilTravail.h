// =============================================================================
// ecran/FilTravail.h — S4 : le fil de travail (NKThreading).
//
// Un seul fil, une file de tâches exécutées DANS L'ORDRE. Le fil principal (la
// fenêtre) y dépose ce qui prendrait trop de temps dans une image : fabriquer les
// sons et la musique, écrire la sauvegarde.
//
//   FilTravail fil;
//   fil.Demarrer();
//   fil.Ajouter([copie] { Ecrire(copie); });   // la tâche emporte une COPIE de ses données
//   fil.Arreter();                             // finit toutes les tâches, puis rejoint le fil
//
// Règle : une tâche ne touche jamais à ce que le fil principal utilise en même temps.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKContainers/Functional/NkFunction.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"
#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkThread.h"

namespace balafon {
	namespace ecran {

		using namespace nkentseu;

		class FilTravail {
			public:
				using Tache = NkFunction<void()>;

				FilTravail() = default;
				~FilTravail() { Arreter(); }
				FilTravail(const FilTravail &) = delete;
				FilTravail &operator=(const FilTravail &) = delete;

				void Demarrer();

				/// Dépose une tâche. Si le fil n'est pas démarré, elle est exécutée tout de suite, sur place.
				void Ajouter(const Tache &tache);

				/// Tâches pas encore finies (en file ou en cours).
				usize EnAttente();

				/// Bloque jusqu'à ce que toutes les tâches déposées soient finies.
				void Attendre();

				/// Exécute les tâches restantes, puis arrête le fil. Sans effet s'il est déjà arrêté.
				void Arreter();

			private:
				void Boucle();

				threading::NkMutex mVerrou;            ///< protège tout ce qui suit
				threading::NkConditionVariable mReveil; ///< une tâche est arrivée, ou il faut s'arrêter
				threading::NkConditionVariable mVide;   ///< plus rien en file ni en cours
				NkVector<Tache> mFile;
				bool mOccupe = false;
				bool mFinDemandee = false;

				threading::NkThread mFil;
				bool mDemarre = false; ///< lu et écrit par le fil principal seulement
		};

	} // namespace ecran
} // namespace balafon
