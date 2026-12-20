// =============================================================================
// tests/test_deux_copies.cpp — S3 : deux copies de la logique restent identiques.
//
// Au jeu à deux, chaque machine a SA copie de la partie. Si elles reçoivent les
// mêmes événements (frappes, temps) dans le même ordre, elles doivent rester
// identiques : même empreinte après CHAQUE événement. Le test :
//   1. rejoue 400 événements pseudo-aléatoires (graine fixe) sur deux copies ;
//   2. copie une partie en cours de route : la copie continue comme l'original ;
//   3. une frappe perdue sur une seule copie : les empreintes divergent (le test voit bien les écarts).
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "Verif.h"
#include "../regles/LecteurMorceau.h"
#include "../regles/Partie.h"

using namespace nkentseu;
using namespace balafon;
using verif::Egal;

namespace {

	/// Générateur congruentiel à graine fixe : la même suite sur toutes les machines.
	struct Hasard {
		uint64 etat;
		explicit Hasard(uint64 graine) : etat(graine) {}
		uint32 Suivant() noexcept {
			etat = etat * 6364136223846793005ULL + 1442695040888963407ULL;
			return static_cast<uint32>(etat >> 33);
		}
	};

	struct Evenement {
		bool frappe;   ///< vrai : Frapper(lame, t) ; faux : Avancer(t)
		int32 lame;
		int64 tempsMs;
	};

	/// 400 événements dans l'ordre du temps : surtout des frappes près des notes, parfois loin.
	void Fabriquer(const Morceau &m, Evenement *ev, int32 n, uint64 graine) {
		Hasard h(graine);
		int64 t = 0;
		for (int32 i = 0; i < n; ++i) {
			t += 10 + static_cast<int64>(h.Suivant() % 60);
			Evenement e;
			e.frappe = (h.Suivant() % 3) != 0;
			e.tempsMs = t;
			// Une frappe vise souvent la lame de la note la plus proche, sinon une lame au hasard.
			e.lame = static_cast<int32>(h.Suivant() % NB_LAMES);
			if (e.frappe && (h.Suivant() % 2) == 0) {
				for (usize k = 0; k < m.NombreDeNotes(); ++k) {
					if (m.NoteA(k).tempsMs + 100 >= t) {
						e.lame = m.NoteA(k).lame;
						break;
					}
				}
			}
			ev[i] = e;
		}
	}

	void Appliquer(Partie &p, const Evenement &e) {
		if (e.frappe) {
			p.Frapper(e.lame, e.tempsMs);
		} else {
			p.Avancer(e.tempsMs);
		}
	}

} // namespace

int main() {
	NkPrintfSortie("== test_deux_copies ==\n");

	Morceau morceau;
	const ResultatLecture lu = ChargerMorceau("tests/donnees/morceau_test.txt", morceau);
	Egal("morceau de test lu", lu.Ok(), 1);
	// Assez de notes pour que la partie dure : on ajoute une note toutes les 150 ms.
	for (int32 k = 0; k < 120; ++k) {
		morceau.Ajouter(2500 + 150LL * k, (k * 3) % NB_LAMES);
	}

	constexpr int32 N = 400;
	static Evenement ev[N];
	Fabriquer(morceau, ev, N, 2026);

	// --- 1. Deux copies, mêmes événements ---
	Partie a;
	Partie b;
	a.Charger(morceau);
	b.Charger(morceau);
	Egal("au depart : memes empreintes", a.Empreinte() == b.Empreinte(), 1);
	int32 ecarts = 0;
	for (int32 i = 0; i < N; ++i) {
		Appliquer(a, ev[i]);
		Appliquer(b, ev[i]);
		if (a.Empreinte() != b.Empreinte()) {
			++ecarts;
		}
	}
	Egal("400 evenements : aucun ecart", ecarts, 0);
	Egal("meme score", a.Score(), b.Score());
	Egal("meme etat", (long long)a.Etat(), (long long)b.Etat());
	NkPrintfSortie("  apres %d evenements : score %d, taux %d %%, etat %s, empreinte %016llx\n", N, a.Score(),
				   a.TauxReussitePct(), NomEtatPartie(a.Etat()), (unsigned long long)a.Empreinte());
	Egal("la partie a vraiment joue (score > 0)", a.Score() > 0, 1);

	// --- 2. Une copie prise en cours de route continue comme l'original ---
	Partie c;
	c.Charger(morceau);
	for (int32 i = 0; i < N / 2; ++i) {
		Appliquer(c, ev[i]);
	}
	Partie d(c); // copie à mi-partie
	Egal("copie a mi-partie : meme empreinte", c.Empreinte() == d.Empreinte(), 1);
	ecarts = 0;
	for (int32 i = N / 2; i < N; ++i) {
		Appliquer(c, ev[i]);
		Appliquer(d, ev[i]);
		if (c.Empreinte() != d.Empreinte()) {
			++ecarts;
		}
	}
	Egal("copie a mi-partie : aucun ecart ensuite", ecarts, 0);
	Egal("copie a mi-partie : meme fin que la partie a", c.Empreinte() == a.Empreinte(), 1);

	// --- 3. Un seul événement différent se voit ---
	Partie e;
	Partie f;
	e.Charger(morceau);
	f.Charger(morceau);
	// La première frappe qui touche une note dans e est remplacée, dans f, par un simple Avancer
	// au même instant (comme si le message de cette frappe n'était pas arrivé).
	bool divergent = false;
	bool remplace = false;
	for (int32 i = 0; i < N; ++i) {
		const uint64 avant = e.Empreinte();
		Appliquer(e, ev[i]);
		if (!remplace && ev[i].frappe && e.Empreinte() != avant) {
			remplace = true;
			f.Avancer(ev[i].tempsMs);
		} else {
			Appliquer(f, ev[i]);
		}
		divergent = divergent || e.Empreinte() != f.Empreinte();
	}
	Egal("une frappe utile a ete remplacee", remplace, 1);
	Egal("un evenement different : les empreintes divergent", divergent, 1);

	return verif::Bilan("test_deux_copies");
}
