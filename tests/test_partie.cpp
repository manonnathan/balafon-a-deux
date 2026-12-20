// =============================================================================
// tests/test_partie.cpp — S3 : la logique complète (score, victoire, défaite).
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "Verif.h"
#include "../regles/Partie.h"

using namespace nkentseu;
using namespace balafon;
using verif::Egal;

namespace {

	/// 10 notes, une par seconde (1000 à 10000 ms), lames 1, 2, … 7, 0, 1, 2.
	Morceau DixNotes() {
		Morceau m("Dix notes");
		for (int32 k = 1; k <= 10; ++k) {
			m.Ajouter(1000LL * k, k % NB_LAMES);
		}
		return m;
	}

	long long E(EtatPartie e) { return (long long)e; }

} // namespace

int main() {
	NkPrintfSortie("== test_partie ==\n");

	// --- Victoire : 7 réussites sur 10 (70 % >= 60 %) ---
	{
		Partie p;
		p.Charger(DixNotes());
		for (int32 k = 1; k <= 10; ++k) {
			const int64 t = 1000LL * k;
			if (k == 3 || k == 6 || k == 9) {
				p.Avancer(t + 101); // laissée passer : ratée
			} else {
				p.Frapper(k % NB_LAMES, t + (k % 2 == 0 ? 10 : 60)); // paires parfaites, impaires justes
			}
			if (k < 10) {
				Egal("victoire : en cours avant la fin", E(p.Etat()), E(EtatPartie::EnCours));
			}
		}
		Egal("victoire : etat", E(p.Etat()), E(EtatPartie::Victoire));
		Egal("victoire : taux 70 %", p.TauxReussitePct(), 70);
		// paires réussies : 2,4,8,10 (parfaites, 4 x 100) ; impaires réussies : 1,5,7 (justes, 3 x 50)
		Egal("victoire : score 550", p.Score(), 550);
		Egal("victoire : meilleure serie 2", p.MeilleureSerie(), 2);

		// Après la fin, plus rien ne bouge.
		const uint64 avant = p.Empreinte();
		const ResultatFrappe r = p.Frapper(0, 10000);
		Egal("partie finie : frappe ignoree", r.AToucheUneNote(), 0);
		Egal("partie finie : avancer ignore", p.Avancer(99999), 0);
		Egal("partie finie : rien n'a change", p.Empreinte() == avant, 1);
	}

	// --- Défaite : 8 ratées d'affilée ---
	{
		Partie p;
		p.Charger(DixNotes());
		p.Frapper(1, 1000); // la première est parfaite
		for (int32 k = 2; k <= 8; ++k) {
			p.Avancer(1000LL * k + 101);
			Egal("defaite : en cours tant que < 8 d'affilee", E(p.Etat()), E(EtatPartie::EnCours));
		}
		Egal("7 ratees d'affilee", p.RateesAffilee(), 7);
		p.Avancer(9101);
		Egal("8e ratee : defaite", E(p.Etat()), E(EtatPartie::Defaite));
		Egal("defaite avant la fin du morceau", (long long)p.LeMorceau().Compter(EtatNote::AVenir), 1);

		p.Recommencer();
		Egal("recommencer : en cours", E(p.Etat()), E(EtatPartie::EnCours));
		Egal("recommencer : 0 ratee d'affilee", p.RateesAffilee(), 0);
		Egal("recommencer : score 0", p.Score(), 0);
	}

	// --- Une réussite remet le compte des ratées à zéro ---
	{
		Partie p;
		p.Charger(DixNotes());
		for (int32 k = 1; k <= 10; ++k) {
			if (k == 5) {
				p.Frapper(5, 5000);
			} else {
				p.Avancer(1000LL * k + 101);
			}
		}
		Egal("4 + 5 ratees separees : pas de defaite par serie", p.RateesAffilee(), 5);
		Egal("mais 10 % : defaite a la fin", E(p.Etat()), E(EtatPartie::Defaite));
		Egal("taux 10 %", p.TauxReussitePct(), 10);
	}

	// --- Juste sous le seuil : 5 sur 10 = 50 % ---
	{
		Partie p;
		p.Charger(DixNotes());
		for (int32 k = 1; k <= 10; ++k) {
			if (k % 2 == 0) {
				p.Frapper(k % NB_LAMES, 1000LL * k);
			} else {
				p.Avancer(1000LL * k + 101);
			}
		}
		// La 10e est frappée : la dernière note jouée, le morceau est fini.
		Egal("50 % : defaite", E(p.Etat()), E(EtatPartie::Defaite));
		Egal("50 % : score 500", p.Score(), 500);
	}

	// --- Pile au seuil : 6 sur 10 = 60 % ---
	{
		Partie p;
		p.Charger(DixNotes());
		for (int32 k = 1; k <= 10; ++k) {
			if (k <= 6) {
				p.Frapper(k % NB_LAMES, 1000LL * k);
			} else {
				p.Avancer(1000LL * k + 101);
			}
		}
		Egal("60 % : victoire", E(p.Etat()), E(EtatPartie::Victoire));
	}

	// --- Morceau vide : jamais fini ---
	{
		Partie p;
		p.Avancer(5000);
		Egal("morceau vide : en cours", E(p.Etat()), E(EtatPartie::EnCours));
		Egal("morceau vide : taux 0", p.TauxReussitePct(), 0);
	}

	Egal("noms : victoire", NomEtatPartie(EtatPartie::Victoire)[0] == 'v', 1);
	return verif::Bilan("test_partie");
}
