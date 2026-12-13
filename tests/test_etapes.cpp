// =============================================================================
// tests/test_etapes.cpp — S1 : le test console qui rejoue 10 étapes.
//
// Un morceau de 10 notes est rempli dans le désordre (le morceau doit les
// ranger), puis le temps avance en 10 étapes de durées DIFFÉRENTES, comme des
// images qui n'arrivent pas à intervalle fixe. À chaque étape, on compte les
// notes passées sous la ligne de frappe et on les marque (ici sans joueur :
// elles sont ratées). Chaque résultat est comparé à la valeur attendue.
//
// Code de sortie : 0 si tout passe, 1 sinon. Lancé par tests/lancer_tests.bat.
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "NKCore/Text/NkSortie.h"
#include "../regles/Lame.h"
#include "../regles/Morceau.h"
#include "../regles/Note.h"

using namespace nkentseu;
using namespace balafon;

namespace {

	int32 gVerifs = 0;
	int32 gEchecs = 0;

	void Verifier(bool ok, const char *quoi, long long obtenu, long long attendu) {
		++gVerifs;
		if (!ok) {
			++gEchecs;
			NkPrintfSortie("  ECHEC  %s : obtenu %lld, attendu %lld\n", quoi, obtenu, attendu);
		}
	}

	void VerifierEgal(const char *quoi, long long obtenu, long long attendu) {
		Verifier(obtenu == attendu, quoi, obtenu, attendu);
	}

} // namespace

int main() {
	NkPrintfSortie("== test_etapes : le morceau rejoue en 10 etapes ==\n");

	// --- Les lames ---------------------------------------------------------
	VerifierEgal("lame 0 valide", LameDuBalafon(0).EstValide(), 1);
	VerifierEgal("lame NB_LAMES-1 valide", LameDuBalafon(NB_LAMES - 1).EstValide(), 1);
	VerifierEgal("lame -1 refusee", LameDuBalafon(-1).EstValide(), 0);
	VerifierEgal("lame NB_LAMES refusee", LameDuBalafon(NB_LAMES).EstValide(), 0);

	// --- Le morceau, rempli dans le désordre --------------------------------
	Morceau morceau("Essai S1");
	const int64 temps[10] = { 1000, 0, 500, 250, 2000, 750, 500, 1500, 1250, 1750 };
	const int32 lames[10] = { 5, 0, 2, 1, 2, 3, 4, 7, 6, 0 };
	for (int32 i = 0; i < 10; ++i) {
		VerifierEgal("ajout accepte", morceau.Ajouter(temps[i], lames[i]), 1);
	}
	VerifierEgal("ajout lame hors balafon refuse", morceau.Ajouter(100, NB_LAMES), 0);
	VerifierEgal("ajout temps negatif refuse", morceau.Ajouter(-5, 0), 0);
	VerifierEgal("nombre de notes", (long long)morceau.NombreDeNotes(), 10);
	VerifierEgal("duree du morceau (ms)", morceau.DureeMs(), 2000);

	bool range = true;
	for (usize i = 1; i < morceau.NombreDeNotes(); ++i) {
		range = range && morceau.NoteA(i - 1).tempsMs <= morceau.NoteA(i).tempsMs;
	}
	VerifierEgal("notes rangees par temps", range, 1);
	// À temps égal (500 ms), l'ordre d'arrivée est gardé : lame 2 puis lame 4.
	VerifierEgal("500 ms : lame 2 d'abord", morceau.NoteA(2).lame, 2);
	VerifierEgal("500 ms : lame 4 ensuite", morceau.NoteA(3).lame, 4);

	// --- Les 10 étapes, de durées variables ---------------------------------
	const int64 pasMs[10] = { 100, 150, 250, 40, 460, 200, 300, 90, 410, 500 };
	const long long notesVues[10] = { 1, 0, 1, 2, 1, 1, 1, 1, 1, 1 };

	int64 maintenantMs = 0;
	usize totalVues = 0;
	for (int32 e = 0; e < 10; ++e) {
		const int64 avantMs = maintenantMs;
		maintenantMs += pasMs[e];
		const usize vues = morceau.NotesEntre(avantMs, maintenantMs);

		// Sans joueur, chaque note passée est ratée.
		for (usize i = 0; i < morceau.NombreDeNotes(); ++i) {
			Note &n = morceau.NoteA(i);
			if (!n.EstJouee() && n.tempsMs < maintenantMs) {
				n.etat = EtatNote::Ratee;
			}
		}
		totalVues += vues;

		NkPrintfSortie("  etape %2d : [%5lld, %5lld[ ms  -> %llu note(s) ; prochaine a venir : %llu\n", e + 1,
					   (long long)avantMs, (long long)maintenantMs, (unsigned long long)vues,
					   (unsigned long long)morceau.PremiereAVenir());

		VerifierEgal("notes vues a l'etape", (long long)vues, notesVues[e]);
		VerifierEgal("premiere note a venir", (long long)morceau.PremiereAVenir(), (long long)totalVues);
	}

	VerifierEgal("toutes les notes vues", (long long)totalVues, 10);
	VerifierEgal("plus aucune note a venir", (long long)morceau.Compter(EtatNote::AVenir), 0);
	VerifierEgal("10 notes ratees", (long long)morceau.Compter(EtatNote::Ratee), 10);
	VerifierEgal("aucune parfaite", (long long)morceau.Compter(EtatNote::Parfaite), 0);

	NkPrintfSortie("== %d verification(s), %d echec(s) : %s ==\n", gVerifs, gEchecs, gEchecs == 0 ? "OK" : "ECHEC");
	NkFflushTout();
	return gEchecs == 0 ? 0 : 1;
}
