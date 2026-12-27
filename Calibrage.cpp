// regles/Calibrage.cpp — AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "Calibrage.h"

namespace balafon {

	bool Calibrage::Frapper(int64 tempsMs) noexcept {
		if (Fini() || tempsMs < -CALIBRAGE_ECART_MAX_MS) {
			return Fini();
		}
		// Le clic le plus proche : arrondi de tempsMs / période (aussi pour les temps un peu négatifs).
		const int64 p = CALIBRAGE_PERIODE_MS;
		const int64 k = (tempsMs >= 0 ? tempsMs + p / 2 : tempsMs - p / 2) / p;
		const int64 ecart = tempsMs - k * p;
		if (ecart > CALIBRAGE_ECART_MAX_MS || ecart < -CALIBRAGE_ECART_MAX_MS) {
			++mRejetees;
			return false;
		}
		mEcarts[mNb++] = ecart;
		return Fini();
	}

	int64 Calibrage::DecalageMs() const noexcept {
		if (mNb == 0) {
			return 0;
		}
		// Médiane : tri par insertion d'une copie (8 valeurs au plus).
		int64 t[CALIBRAGE_FRAPPES];
		for (int32 i = 0; i < mNb; ++i) {
			int64 v = mEcarts[i];
			int32 j = i;
			while (j > 0 && t[j - 1] > v) {
				t[j] = t[j - 1];
				--j;
			}
			t[j] = v;
		}
		return (mNb % 2 == 1) ? t[mNb / 2] : (t[mNb / 2 - 1] + t[mNb / 2]) / 2;
	}

	int64 Calibrage::EtendueMs() const noexcept {
		if (mNb == 0) {
			return 0;
		}
		int64 mini = mEcarts[0];
		int64 maxi = mEcarts[0];
		for (int32 i = 1; i < mNb; ++i) {
			mini = mEcarts[i] < mini ? mEcarts[i] : mini;
			maxi = mEcarts[i] > maxi ? mEcarts[i] : maxi;
		}
		return maxi - mini;
	}

} // namespace balafon
