// =============================================================================
// tests/test_calibrage.cpp — S3 : le calcul du décalage son/image.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "Verif.h"
#include "../regles/Calibrage.h"

using namespace nkentseu;
using namespace balafon;
using verif::Egal;

int main() {
	NkPrintfSortie("== test_calibrage ==\n");

	// Un joueur qui entend le son 45 ms après qu'il est joué, avec ±10 ms d'irrégularité.
	{
		Calibrage c;
		const int64 bruit[CALIBRAGE_FRAPPES] = { 0, 8, -6, 10, -10, 3, -2, 5 };
		for (int32 i = 0; i < CALIBRAGE_FRAPPES; ++i) {
			const bool fini = c.Frapper((i + 2) * CALIBRAGE_PERIODE_MS + 45 + bruit[i]);
			Egal("fini a la 8e frappe seulement", fini, i == CALIBRAGE_FRAPPES - 1);
		}
		Egal("decalage 46 ms (mediane)", c.DecalageMs(), 46); // écarts 35..55, médiane (45 + 48) / 2 = 46
		Egal("etendue 20 ms", c.EtendueMs(), 20);
		Egal("8 frappes gardees", c.FrappesGardees(), 8);
		Egal("fini : les frappes suivantes ne comptent plus", c.Frapper(99999), 1);
		Egal("toujours 8", c.FrappesGardees(), 8);
	}

	// Un joueur EN AVANCE (il anticipe le clic) : décalage négatif.
	{
		Calibrage c;
		for (int32 i = 1; i <= CALIBRAGE_FRAPPES; ++i) {
			c.Frapper(i * CALIBRAGE_PERIODE_MS - 30);
		}
		Egal("en avance : -30 ms", c.DecalageMs(), -30);
	}

	// Les frappes hors rythme (entre deux clics) sont rejetées ; une frappe folle ne fausse pas la médiane.
	{
		Calibrage c;
		c.Frapper(250);                       // pile entre deux clics : rejetée
		c.Frapper(1000 + 210);                // 210 ms : rejetée
		Egal("2 frappes rejetees", c.FrappesRejetees(), 2);
		const int64 ecarts[CALIBRAGE_FRAPPES] = { 20, 22, 18, 21, 190, 19, 20, 23 }; // 190 : une frappe très en retard
		for (int32 i = 0; i < CALIBRAGE_FRAPPES; ++i) {
			c.Frapper((i + 3) * CALIBRAGE_PERIODE_MS + ecarts[i]);
		}
		Egal("une frappe folle : la mediane reste 20", c.DecalageMs(), 20); // tri : 18 19 20 20 21 22 23 190 -> (20+21)/2 = 20
	}

	// Rien frappé.
	{
		Calibrage c;
		Egal("sans frappe : decalage 0", c.DecalageMs(), 0);
		Egal("sans frappe : pas fini", c.Fini(), 0);
		c.Frapper(-20); // le clic 0, un peu en avance
		Egal("temps negatif : garde", c.FrappesGardees(), 1);
		Egal("temps negatif : -20", c.DernierEcartMs(), -20);
		c.Recommencer();
		Egal("recommencer : 0", c.FrappesGardees(), 0);
	}

	return verif::Bilan("test_calibrage");
}
