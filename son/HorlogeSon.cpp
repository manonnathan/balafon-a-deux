// son/HorlogeSon.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#include "HorlogeSon.h"

namespace balafon {
	namespace son {

		float64 HorlogeSon::Lire(float64 positionSonMs, float64 chronoMs) noexcept {
			if (!mPret || positionSonMs < mDernierSon) {
				// Premier appel, ou la musique a été relancée / rembobinée : on suit le son.
				mPret = true;
				mDernierSon = positionSonMs;
				mChronoAnnonce = chronoMs;
				mDernierRendu = positionSonMs;
				++mAnnonces;
				return positionSonMs;
			}
			if (positionSonMs > mDernierSon) {
				mDernierSon = positionSonMs;
				mChronoAnnonce = chronoMs;
				++mAnnonces;
			}
			float64 extrapole = chronoMs - mChronoAnnonce;
			if (extrapole < 0.0) {
				extrapole = 0.0;
			}
			if (extrapole > AVANCE_MAX_MS) {
				extrapole = AVANCE_MAX_MS; // le son s'est arrêté ou a calé : on l'attend
			}
			float64 t = mDernierSon + extrapole;
			if (t < mDernierRendu) {
				t = mDernierRendu; // jamais en arrière
			}
			mDernierRendu = t;
			return t;
		}

		void HorlogeSon::Remettre() noexcept {
			mPret = false;
			mDernierSon = 0.0;
			mChronoAnnonce = 0.0;
			mDernierRendu = 0.0;
			mAnnonces = 0;
		}

	} // namespace son
} // namespace balafon
