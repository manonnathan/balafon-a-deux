// ecran/FilTravail.cpp — AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "FilTravail.h"

namespace balafon {
	namespace ecran {

		using threading::NkScopedLockMutex;

		void FilTravail::Demarrer() {
			if (mDemarre) {
				return;
			}
			mFinDemandee = false;
			mDemarre = true;
			mFil = threading::NkThread([this](void *) { Boucle(); });
			mFil.SetName("balafon-travail");
		}

		void FilTravail::Ajouter(const Tache &tache) {
			if (!mDemarre) {
				tache();
				return;
			}
			NkScopedLockMutex verrou(mVerrou);
			mFile.PushBack(tache);
			mReveil.NotifyOne();
		}

		usize FilTravail::EnAttente() {
			NkScopedLockMutex verrou(mVerrou);
			return mFile.Size() + (mOccupe ? 1 : 0);
		}

		void FilTravail::Attendre() {
			NkScopedLockMutex verrou(mVerrou);
			while (mOccupe || mFile.Size() != 0) {
				mVide.Wait(verrou);
			}
		}

		void FilTravail::Arreter() {
			if (!mDemarre) {
				return;
			}
			{
				NkScopedLockMutex verrou(mVerrou);
				mFinDemandee = true;
				mReveil.NotifyOne();
			}
			mFil.Join();
			mDemarre = false;
		}

		void FilTravail::Boucle() {
			for (;;) {
				Tache tache;
				{
					NkScopedLockMutex verrou(mVerrou);
					while (mFile.Size() == 0 && !mFinDemandee) {
						mReveil.Wait(verrou);
					}
					if (mFile.Size() == 0) {
						return; // fin demandée, et plus rien à faire
					}
					tache = mFile[0];
					mFile.Erase(mFile.Begin());
					mOccupe = true;
				}
				tache(); // hors du verrou : le fil principal peut déposer d'autres tâches pendant ce temps
				{
					NkScopedLockMutex verrou(mVerrou);
					mOccupe = false;
					if (mFile.Size() == 0) {
						mVide.NotifyAll();
					}
				}
			}
		}

	} // namespace ecran
} // namespace balafon
