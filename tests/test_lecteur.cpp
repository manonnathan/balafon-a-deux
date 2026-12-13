// =============================================================================
// tests/test_lecteur.cpp — S2 : le lecteur de morceaux (fichier texte : temps, lame).
// Lancé depuis la racine du dépôt par tests/lancer_tests.bat (le chemin du
// fichier d'essai en dépend).
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "Verif.h"
#include "../regles/LecteurMorceau.h"

using namespace nkentseu;
using namespace balafon;
using verif::Egal;

namespace {

	void Erreur(const char *quoi, const char *texte, ErreurLecture attendue, int32 ligne) {
		Morceau m;
		const ResultatLecture r = LireMorceau(texte, m);
		Egal(quoi, (long long)r.erreur, (long long)attendue);
		Egal(quoi, r.ligne, ligne);
	}

} // namespace

int main() {
	NkPrintfSortie("== test_lecteur ==\n");

	// --- Un morceau correct, avec commentaires, blancs, titre et désordre ---
	{
		const char *texte =
			"# morceau d'essai\n"
			"titre   Essai du lecteur  \n"
			"\n"
			"0 0\n"
			"  500\t2   # tabulation et commentaire en fin de ligne\n"
			"250 1\r\n"
			"500 4\n"
			"1000 7";            // dernière ligne sans fin de ligne
		Morceau m;
		const ResultatLecture r = LireMorceau(texte, m);
		Egal("morceau correct : ok", r.Ok(), 1);
		Egal("notes lues", r.notesLues, 5);
		Egal("notes dans le morceau", (long long)m.NombreDeNotes(), 5);
		Egal("titre lu (sans blancs autour)", m.Titre() == "Essai du lecteur", 1);
		Egal("rangees : 2e note a 250 ms", m.NoteA(1).tempsMs, 250);
		Egal("rangees : 3e note lame 2", m.NoteA(2).lame, 2);
		Egal("rangees : 4e note lame 4", m.NoteA(3).lame, 4);
		Egal("duree", m.DureeMs(), 1000);
	}

	// --- Les erreurs, chacune avec le bon numéro de ligne ---
	Erreur("lame manquante", "0 0\n100\n", ErreurLecture::ChampManquant, 2);
	Erreur("temps negatif", "-5 1\n", ErreurLecture::NombreInvalide, 1);
	Erreur("lettre dans le temps", "0 0\n12a 1\n", ErreurLecture::NombreInvalide, 2);
	Erreur("lame hors balafon", "# c\n0 8\n", ErreurLecture::LameHorsBalafon, 2);
	Erreur("trop de champs", "0 1 2\n", ErreurLecture::TropDeChamps, 1);
	Erreur("mot inconnu", "tempo 120\n", ErreurLecture::NombreInvalide, 1);
	Erreur("que des commentaires", "# rien\n\n", ErreurLecture::MorceauVide, 0);
	Erreur("texte vide", "", ErreurLecture::MorceauVide, 0);

	// --- Une erreur garde les notes lues avant ---
	{
		Morceau m;
		const ResultatLecture r = LireMorceau("0 0\n100 1\nx\n", m);
		Egal("erreur ligne 3 : 2 notes gardees", (long long)m.NombreDeNotes(), 2);
		Egal("erreur ligne 3 : notesLues", r.notesLues, 2);
	}

	// --- Relire vide le morceau d'avant ---
	{
		Morceau m;
		LireMorceau("0 0\n100 1\n200 2\n", m);
		LireMorceau("0 5\n", m);
		Egal("relecture : une seule note", (long long)m.NombreDeNotes(), 1);
	}

	// --- Depuis un fichier (NKFileSystem) ---
	{
		Morceau m;
		const ResultatLecture r = ChargerMorceau("tests/donnees/morceau_test.txt", m);
		Egal("fichier : ok", r.Ok(), 1);
		Egal("fichier : 6 notes", (long long)m.NombreDeNotes(), 6);
		Egal("fichier : titre", m.Titre() == "Morceau de test", 1);
		const ResultatLecture absent = ChargerMorceau("tests/donnees/n_existe_pas.txt", m);
		Egal("fichier absent", (long long)absent.erreur, (long long)ErreurLecture::FichierIntrouvable);
	}

	return verif::Bilan("test_lecteur");
}
