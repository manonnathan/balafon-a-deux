// regles/Juge.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#include "Juge.h"

namespace balafon {

	namespace {
		int64 Abs(int64 v) noexcept { return v < 0 ? -v : v; }
	}

	EtatNote JugerEcart(int64 ecartMs) noexcept {
		const int64 a = Abs(ecartMs);
		if (a <= FENETRE_PARFAITE_MS) {
			return EtatNote::Parfaite;
		}
		if (a <= FENETRE_JUSTE_MS) {
			return EtatNote::Juste;
		}
		return EtatNote::Ratee;
	}

	ResultatFrappe Juge::Frapper(int32 lame, int64 tempsMs) {
		ResultatFrappe r;
		int64 meilleur = FENETRE_JUSTE_MS + 1;
		for (usize i = mMorceau.PremiereAVenir(); i < mMorceau.NombreDeNotes(); ++i) {
			const Note &n = mMorceau.NoteA(i);
			if (n.tempsMs > tempsMs + FENETRE_JUSTE_MS) {
				break; // notes rangées : les suivantes sont encore plus loin
			}
			if (n.EstJouee() || n.lame != lame) {
				continue;
			}
			const int64 ecart = tempsMs - n.tempsMs;
			if (Abs(ecart) < meilleur) {
				meilleur = Abs(ecart);
				r.ecartMs = ecart;
				r.indiceNote = static_cast<int32>(i);
			}
		}
		if (r.indiceNote < 0) {
			return r; // frappe dans le vide : ni point, ni série cassée (Partie la compte, S5)
		}
		r.jugement = JugerEcart(r.ecartMs);
		mMorceau.NoteA(static_cast<usize>(r.indiceNote)).etat = r.jugement;
		Compter(r.jugement);
		return r;
	}

	int32 Juge::Avancer(int64 tempsMs) {
		int32 ratees = 0;
		for (usize i = mMorceau.PremiereAVenir(); i < mMorceau.NombreDeNotes(); ++i) {
			Note &n = mMorceau.NoteA(i);
			if (n.tempsMs + FENETRE_JUSTE_MS >= tempsMs) {
				break;
			}
			if (!n.EstJouee()) {
				n.etat = EtatNote::Ratee;
				Compter(EtatNote::Ratee);
				++ratees;
			}
		}
		return ratees;
	}

	void Juge::Compter(EtatNote jugement) noexcept {
		if (jugement == EtatNote::Parfaite) {
			mScore += POINTS_PARFAITE;
			++mSerie;
		} else if (jugement == EtatNote::Juste) {
			mScore += POINTS_JUSTE;
			++mSerie;
		} else {
			mSerie = 0;
		}
		if (mSerie > mMeilleureSerie) {
			mMeilleureSerie = mSerie;
		}
	}

	void Juge::Recommencer() noexcept {
		mMorceau.Rembobiner();
		mScore = 0;
		mSerie = 0;
		mMeilleureSerie = 0;
	}

} // namespace balafon
