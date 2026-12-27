// =============================================================================
// tests/test_fil.cpp — S4 : le fil de travail (ecran/FilTravail.h). L'ordre des
// tâches, l'attente, et l'arrêt qui finit ce qui reste en file.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "NKTime/NkChrono.h"
#include "Verif.h"
#include "ecran/FilTravail.h"

using namespace nkentseu;
using balafon::ecran::FilTravail;
using verif::Egal;

namespace {
	/// Un travail long, qui alloue (comme la fabrication d'un son).
	int64 Travailler(int32 n) {
		NkVector<int64> v;
		int64 somme = 0;
		for (int32 i = 0; i < n; ++i) {
			v.PushBack(i);
			somme += v[static_cast<usize>(i)];
		}
		return somme;
	}
} // namespace

int main() {
	const uint64 moi = threading::NkThread::GetCurrentThreadId();

	// Pas démarré : la tâche est exécutée sur place.
	{
		FilTravail fil;
		uint64 id = 0;
		fil.Ajouter([&id] { id = threading::NkThread::GetCurrentThreadId(); });
		Egal("sans fil : sur place", id == moi, 1);
	}

	// Démarré : sur un autre fil, dans l'ordre.
	{
		FilTravail fil;
		fil.Demarrer();
		uint64 id = 0;
		NkVector<int32> ordre;
		fil.Ajouter([&id] { id = threading::NkThread::GetCurrentThreadId(); });
		for (int32 i = 0; i < 500; ++i) {
			fil.Ajouter([&ordre, i] { ordre.PushBack(i); });
		}
		fil.Attendre();
		Egal("sur un autre fil", id != 0 && id != moi, 1);
		Egal("500 taches faites", ordre.Size(), 500);
		int32 malPlacees = 0;
		for (usize i = 0; i < ordre.Size(); ++i) {
			malPlacees += ordre[i] != static_cast<int32>(i) ? 1 : 0;
		}
		Egal("... dans l'ordre", malPlacees, 0);
		Egal("plus rien en attente", fil.EnAttente(), 0);
		fil.Attendre(); // rien à attendre : ne bloque pas
	}

	// Déposer ne bloque pas le fil principal, qui alloue en même temps que le fil de travail.
	{
		FilTravail fil;
		fil.Demarrer();
		int64 la = 0;
		NkChrono c;
		fil.Ajouter([&la] {
			for (int32 k = 0; k < 40; ++k) {
				la += Travailler(50000);
			}
		});
		const float64 depot = c.Elapsed().milliseconds;
		int64 ici = 0;
		for (int32 k = 0; k < 40; ++k) {
			ici += Travailler(50000);
		}
		fil.Attendre();
		Egal("deposer prend moins de 5 ms", depot < 5.0, 1);
		Egal("les deux fils trouvent la meme somme", la, ici);
	}

	// L'arrêt finit les tâches restantes (la dernière sauvegarde n'est pas perdue) ; on peut redémarrer.
	{
		FilTravail fil;
		int32 faites = 0;
		for (int32 tour = 0; tour < 50; ++tour) {
			fil.Demarrer();
			for (int32 i = 0; i < 20; ++i) {
				fil.Ajouter([&faites] { ++faites; });
			}
			fil.Arreter();
		}
		Egal("50 arrets x 20 taches : aucune perdue", faites, 1000);
		fil.Arreter(); // deux fois : sans effet
	}

	// La tâche emporte une copie : changer l'original après le dépôt ne change rien.
	{
		FilTravail fil;
		fil.Demarrer();
		NkString texte("avant");
		NkString vu;
		fil.Ajouter([] { Travailler(200000); }); // occupe le fil
		fil.Ajouter([texte, &vu] { vu = texte; });
		texte = "apres";
		fil.Arreter();
		Egal("la copie du depot", vu == NkString("avant"), 1);
	}
	return verif::Bilan("test_fil");
}
