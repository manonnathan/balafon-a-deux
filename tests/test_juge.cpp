// =============================================================================
// tests/test_juge.cpp — S2 : le jugement parfaite / juste / ratée.
// Chaque frontière des fenêtres est essayée des deux côtés (40/41, 100/101 ms),
// en avance comme en retard.
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "Verif.h"
#include "../regles/Juge.h"

using namespace nkentseu;
using namespace balafon;
using verif::Egal;

namespace {
	long long E(EtatNote e) { return (long long)e; }
}

int main() {
	NkPrintfSortie("== test_juge ==\n");

	// --- L'écart seul, aux frontières ---
	Egal("ecart 0 -> parfaite", E(JugerEcart(0)), E(EtatNote::Parfaite));
	Egal("ecart +40 -> parfaite", E(JugerEcart(40)), E(EtatNote::Parfaite));
	Egal("ecart -40 -> parfaite", E(JugerEcart(-40)), E(EtatNote::Parfaite));
	Egal("ecart +41 -> juste", E(JugerEcart(41)), E(EtatNote::Juste));
	Egal("ecart -41 -> juste", E(JugerEcart(-41)), E(EtatNote::Juste));
	Egal("ecart +100 -> juste", E(JugerEcart(100)), E(EtatNote::Juste));
	Egal("ecart -100 -> juste", E(JugerEcart(-100)), E(EtatNote::Juste));
	Egal("ecart +101 -> ratee", E(JugerEcart(101)), E(EtatNote::Ratee));
	Egal("ecart -101 -> ratee", E(JugerEcart(-101)), E(EtatNote::Ratee));

	// --- Une partie jouée frappe par frappe ---
	Morceau m("Juge");
	m.Ajouter(1000, 0);
	m.Ajouter(1500, 1);
	m.Ajouter(2000, 2);
	m.Ajouter(2000, 3); // accord : deux lames au même instant
	m.Ajouter(3000, 0);
	m.Ajouter(4000, 4);
	Juge juge(m);

	ResultatFrappe r = juge.Frapper(0, 500);
	Egal("frappe trop tot : dans le vide", r.AToucheUneNote(), 0);
	Egal("frappe dans le vide : score 0", juge.Score(), 0);

	r = juge.Frapper(0, 1012);
	Egal("note 1 : parfaite", E(r.jugement), E(EtatNote::Parfaite));
	Egal("note 1 : ecart +12", r.ecartMs, 12);
	Egal("score 100", juge.Score(), 100);

	r = juge.Frapper(1, 1430);
	Egal("note 2 en avance de 70 : juste", E(r.jugement), E(EtatNote::Juste));
	Egal("note 2 : ecart -70", r.ecartMs, -70);
	Egal("score 150", juge.Score(), 150);
	Egal("serie 2", juge.Serie(), 2);

	r = juge.Frapper(5, 2000);
	Egal("mauvaise lame : dans le vide", r.AToucheUneNote(), 0);

	r = juge.Frapper(3, 2005);
	Egal("accord, lame 3 : parfaite", E(r.jugement), E(EtatNote::Parfaite));
	Egal("accord, lame 3 : note 4", r.indiceNote, 3);
	r = juge.Frapper(3, 2010);
	Egal("lame 3 frappee deux fois : la 2e dans le vide", r.AToucheUneNote(), 0);

	// La lame 2 de l'accord n'est pas frappée : ratée quand le temps passe.
	Egal("a 2100 ms, rien n'est encore rate", juge.Avancer(2100), 0);
	Egal("a 2101 ms, la lame 2 est ratee", juge.Avancer(2101), 1);
	Egal("note 3 ratee", E(m.NoteA(2).etat), E(EtatNote::Ratee));
	Egal("serie cassee", juge.Serie(), 0);
	Egal("meilleure serie 3", juge.MeilleureSerie(), 3);

	// Frappe très en retard sur la note de 3000 ms : hors fenêtre, dans le vide ;
	// la note sera ratée en avançant.
	r = juge.Frapper(0, 3150);
	Egal("150 ms de retard : dans le vide", r.AToucheUneNote(), 0);
	Egal("avancer a 3150 : 1 ratee", juge.Avancer(3150), 1);

	r = juge.Frapper(4, 4100);
	Egal("derniere note a +100 : juste", E(r.jugement), E(EtatNote::Juste));
	Egal("morceau fini", juge.Fini(), 1);
	Egal("score final 100+50+100+50", juge.Score(), 300);
	Egal("2 parfaites", (long long)m.Compter(EtatNote::Parfaite), 2);
	Egal("2 justes", (long long)m.Compter(EtatNote::Juste), 2);
	Egal("2 ratees", (long long)m.Compter(EtatNote::Ratee), 2);

	juge.Recommencer();
	Egal("recommencer : score 0", juge.Score(), 0);
	Egal("recommencer : 6 notes a venir", (long long)m.Compter(EtatNote::AVenir), 6);
	Egal("recommencer : pas fini", juge.Fini(), 0);

	return verif::Bilan("test_juge");
}
