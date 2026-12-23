// regles/Morceau.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#include "Morceau.h"
#include "Lame.h"

namespace balafon {

	bool Morceau::Ajouter(int64 tempsMs, int32 lame) {
		if (tempsMs < 0 || !IndiceLameValide(lame)) {
			return false;
		}
		Note note;
		note.tempsMs = tempsMs;
		note.lame = lame;
		mNotes.PushBack(note);
		// Insertion rangée : on recule la nouvelle note tant que la précédente est plus tardive.
		usize i = mNotes.Size() - 1;
		while (i > 0 && mNotes[i - 1].tempsMs > mNotes[i].tempsMs) {
			const Note tmp = mNotes[i - 1];
			mNotes[i - 1] = mNotes[i];
			mNotes[i] = tmp;
			--i;
		}
		return true;
	}

	bool Morceau::Retirer(usize i) {
		if (i >= mNotes.Size()) {
			return false;
		}
		mNotes.Erase(mNotes.Begin() + i);
		return true;
	}

	int64 Morceau::DureeMs() const noexcept {
		return mNotes.Size() == 0 ? 0 : mNotes[mNotes.Size() - 1].tempsMs;
	}

	usize Morceau::NotesEntre(int64 debutMs, int64 finMs) const noexcept {
		usize n = 0;
		for (usize i = 0; i < mNotes.Size(); ++i) {
			if (mNotes[i].tempsMs >= debutMs && mNotes[i].tempsMs < finMs) {
				++n;
			}
		}
		return n;
	}

	usize Morceau::PremiereAVenir() const noexcept {
		for (usize i = 0; i < mNotes.Size(); ++i) {
			if (!mNotes[i].EstJouee()) {
				return i;
			}
		}
		return mNotes.Size();
	}

	void Morceau::Rembobiner() noexcept {
		for (usize i = 0; i < mNotes.Size(); ++i) {
			mNotes[i].etat = EtatNote::AVenir;
		}
	}

	usize Morceau::Compter(EtatNote etat) const noexcept {
		usize n = 0;
		for (usize i = 0; i < mNotes.Size(); ++i) {
			if (mNotes[i].etat == etat) {
				++n;
			}
		}
		return n;
	}

} // namespace balafon
