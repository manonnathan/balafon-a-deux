// regles/Partie.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#include "Partie.h"

namespace balafon {

	namespace {

		constexpr uint64 kFnvBase = 14695981039346656037ULL;
		constexpr uint64 kFnvPremier = 1099511628211ULL;

		void Melanger(uint64 &h, uint64 valeur) noexcept {
			for (int32 i = 0; i < 8; ++i) {
				h ^= (valeur >> (i * 8)) & 0xFFu;
				h *= kFnvPremier;
			}
		}

	} // namespace

	const char *NomEtatPartie(EtatPartie e) noexcept {
		switch (e) {
			case EtatPartie::EnCours:  return "en cours";
			case EtatPartie::Victoire: return "victoire";
			case EtatPartie::Defaite:  return "defaite";
		}
		return "?";
	}

	Partie::Partie(const Partie &autre)
		: mMorceau(autre.mMorceau), mJuge(mMorceau), mEtat(autre.mEtat), mRateesAffilee(autre.mRateesAffilee) {
		// Le juge neuf pointe sur NOTRE morceau (déjà copié, états des notes compris) ;
		// on lui redonne le score et les séries de l'original.
		mJuge.Reprendre(autre.mJuge);
	}

	void Partie::Charger(const Morceau &morceau) {
		mMorceau = morceau;
		Recommencer();
	}

	ResultatFrappe Partie::Frapper(int32 lame, int64 tempsMs) {
		if (EstFinie()) {
			return ResultatFrappe{};
		}
		const ResultatFrappe r = mJuge.Frapper(lame, tempsMs);
		if (r.AToucheUneNote()) {
			NoterJugement(r.jugement);
		}
		DeciderFin();
		return r;
	}

	int32 Partie::Avancer(int64 tempsMs) {
		if (EstFinie()) {
			return 0;
		}
		const int32 ratees = mJuge.Avancer(tempsMs);
		for (int32 i = 0; i < ratees; ++i) {
			NoterJugement(EtatNote::Ratee);
		}
		DeciderFin();
		return ratees;
	}

	void Partie::Recommencer() noexcept {
		mJuge.Recommencer();
		mEtat = EtatPartie::EnCours;
		mRateesAffilee = 0;
	}

	int32 Partie::TauxReussitePct() const noexcept {
		const usize reussies = mMorceau.Compter(EtatNote::Parfaite) + mMorceau.Compter(EtatNote::Juste);
		const usize jouees = reussies + mMorceau.Compter(EtatNote::Ratee);
		return jouees == 0 ? 0 : static_cast<int32>((reussies * 100) / jouees);
	}

	void Partie::NoterJugement(EtatNote jugement) noexcept {
		mRateesAffilee = (jugement == EtatNote::Ratee) ? mRateesAffilee + 1 : 0;
	}

	void Partie::DeciderFin() noexcept {
		if (mRateesAffilee >= DEFAITE_RATEES_AFFILEE) {
			mEtat = EtatPartie::Defaite;
		} else if (mJuge.Fini() && mMorceau.NombreDeNotes() > 0) {
			mEtat = TauxReussitePct() >= VICTOIRE_TAUX_PCT ? EtatPartie::Victoire : EtatPartie::Defaite;
		}
	}

	uint64 Partie::Empreinte() const noexcept {
		uint64 h = kFnvBase;
		Melanger(h, mMorceau.NombreDeNotes());
		for (usize i = 0; i < mMorceau.NombreDeNotes(); ++i) {
			const Note &n = mMorceau.NoteA(i);
			Melanger(h, static_cast<uint64>(n.tempsMs));
			Melanger(h, static_cast<uint64>(n.lame));
			Melanger(h, static_cast<uint64>(n.etat));
		}
		Melanger(h, static_cast<uint64>(mJuge.Score()));
		Melanger(h, static_cast<uint64>(mJuge.Serie()));
		Melanger(h, static_cast<uint64>(mJuge.MeilleureSerie()));
		Melanger(h, static_cast<uint64>(mRateesAffilee));
		Melanger(h, static_cast<uint64>(mEtat));
		return h;
	}

} // namespace balafon
