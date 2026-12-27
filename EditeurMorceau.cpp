// regles/EditeurMorceau.cpp — AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "EditeurMorceau.h"
#include "Lame.h"

namespace balafon {

	void EditeurMorceau::Ouvrir(const Morceau &m) {
		mMorceau = m;
		mMorceau.Rembobiner();
		mAvant.Clear();
		mApres.Clear();
		mModifie = false;
	}

	int64 EditeurMorceau::Caler(int64 tempsMs) const noexcept {
		return tempsMs <= 0 ? 0 : (tempsMs + mPasMs / 2) / mPasMs * mPasMs;
	}

	usize EditeurMorceau::NoteSous(int64 tempsMs, int32 lame) const noexcept {
		usize meilleure = mMorceau.NombreDeNotes();
		int64 ecartMin = mPasMs; // un demi-pas, compté en double pour rester en entiers
		for (usize i = 0; i < mMorceau.NombreDeNotes(); ++i) {
			const Note &n = mMorceau.NoteA(i);
			const int64 ecart = 2 * (n.tempsMs > tempsMs ? n.tempsMs - tempsMs : tempsMs - n.tempsMs);
			if (n.lame == lame && ecart <= ecartMin) {
				ecartMin = ecart;
				meilleure = i;
			}
		}
		return meilleure;
	}

	EffetClic EditeurMorceau::Basculer(int64 tempsMs, int32 lame) {
		const usize sous = NoteSous(tempsMs, lame);
		if (sous < mMorceau.NombreDeNotes()) {
			Retenir();
			mMorceau.Retirer(sous);
			return EffetClic::Retiree;
		}
		const int64 t = Caler(tempsMs);
		if (!IndiceLameValide(lame) || t > EDITEUR_DUREE_MAX_MS) {
			return EffetClic::Rien;
		}
		Retenir();
		mMorceau.Ajouter(t, lame);
		return EffetClic::Ajoutee;
	}

	void EditeurMorceau::ToutEffacer() {
		if (mMorceau.NombreDeNotes() != 0) {
			Retenir();
			mMorceau.Vider();
		}
	}

	void EditeurMorceau::ChangerTitre(const char *titre) {
		if (!(mMorceau.Titre() == NkString(titre))) {
			mMorceau.ChangerTitre(titre);
			mModifie = true;
		}
	}

	void EditeurMorceau::Retenir() {
		if (mAvant.Size() >= EDITEUR_ANNULATIONS_MAX) {
			mAvant.Erase(mAvant.Begin());
		}
		mAvant.PushBack(mMorceau);
		mApres.Clear();
		mModifie = true;
	}

	bool EditeurMorceau::Annuler() {
		if (!PeutAnnuler()) {
			return false;
		}
		const NkString titre = mMorceau.Titre(); // le titre se tape dans son champ : on n'annule que les notes
		mApres.PushBack(mMorceau);
		mMorceau = mAvant[mAvant.Size() - 1];
		mAvant.PopBack();
		mMorceau.ChangerTitre(titre.CStr());
		mModifie = true;
		return true;
	}

	bool EditeurMorceau::Retablir() {
		if (!PeutRetablir()) {
			return false;
		}
		const NkString titre = mMorceau.Titre();
		mAvant.PushBack(mMorceau);
		mMorceau = mApres[mApres.Size() - 1];
		mApres.PopBack();
		mMorceau.ChangerTitre(titre.CStr());
		mModifie = true;
		return true;
	}

} // namespace balafon
