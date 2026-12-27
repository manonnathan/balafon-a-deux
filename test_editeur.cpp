// =============================================================================
// tests/test_editeur.cpp — S4 : l'éditeur de morceaux sans écran, et l'écriture
// des morceaux (ce qui est écrit doit être relu à l'identique).
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "NKFileSystem/NkFile.h"
#include "Verif.h"
#include "regles/EcrivainMorceau.h"
#include "regles/EditeurMorceau.h"
#include "regles/LecteurMorceau.h"

using namespace nkentseu;
using namespace balafon;
using verif::Egal;

namespace {
	bool Memes(const Morceau &a, const Morceau &b) {
		if (a.NombreDeNotes() != b.NombreDeNotes() || !(a.Titre() == b.Titre())) {
			return false;
		}
		for (usize i = 0; i < a.NombreDeNotes(); ++i) {
			if (a.NoteA(i).tempsMs != b.NoteA(i).tempsMs || a.NoteA(i).lame != b.NoteA(i).lame) {
				return false;
			}
		}
		return true;
	}
} // namespace

int main() {
	// La grille et le clic.
	{
		EditeurMorceau e;
		Egal("pas de 250 ms", e.PasMs(), 250);
		Egal("caler 124", e.Caler(124), 0);
		Egal("caler 125", e.Caler(125), 250);
		Egal("caler -40", e.Caler(-40), 0);
		Egal("clic a 510 : ajoutee", static_cast<int>(e.Basculer(510, 3)), static_cast<int>(EffetClic::Ajoutee));
		Egal("... sur la grille", e.LeMorceau().NoteA(0).tempsMs, 500);
		Egal("autre lame, meme temps : ajoutee", static_cast<int>(e.Basculer(490, 4)), static_cast<int>(EffetClic::Ajoutee));
		Egal("meme case : retiree", static_cast<int>(e.Basculer(600, 3)), static_cast<int>(EffetClic::Retiree));
		Egal("il reste 1 note", e.LeMorceau().NombreDeNotes(), 1);
		Egal("... la lame 4", e.LeMorceau().NoteA(0).lame, 4);
		Egal("lame 8 : rien", static_cast<int>(e.Basculer(0, 8)), static_cast<int>(EffetClic::Rien));
		Egal("lame -1 : rien", static_cast<int>(e.Basculer(0, -1)), static_cast<int>(EffetClic::Rien));
		Egal("apres 3 min : rien", static_cast<int>(e.Basculer(EDITEUR_DUREE_MAX_MS + 250, 0)), static_cast<int>(EffetClic::Rien));
		Egal("toujours 1 note", e.LeMorceau().NombreDeNotes(), 1);
	}

	// Une note hors de la grille se retire aussi ; la plus proche d'abord.
	{
		Morceau m;
		m.Ajouter(130, 2);
		m.Ajouter(210, 2);
		EditeurMorceau e;
		e.Ouvrir(m);
		Egal("ouvrir : pas modifie", e.EstModifie(), 0);
		Egal("clic a 200 : retiree", static_cast<int>(e.Basculer(200, 2)), static_cast<int>(EffetClic::Retiree));
		Egal("... 210 est partie, 130 reste", e.LeMorceau().NoteA(0).tempsMs, 130);
		Egal("modifie", e.EstModifie(), 1);
		e.MarquerEnregistre();
		Egal("enregistre : plus modifie", e.EstModifie(), 0);
		e.ChangerTitre("");
		Egal("meme titre : pas modifie", e.EstModifie(), 0);
		e.ChangerTitre("Essai");
		Egal("autre titre : modifie", e.EstModifie(), 1);
	}

	// Annuler et rétablir.
	{
		EditeurMorceau e;
		Egal("rien a annuler", e.Annuler(), 0);
		e.Basculer(0, 0);
		e.Basculer(250, 1);
		e.Basculer(500, 2);
		e.ChangerTitre("T");
		e.ToutEffacer();
		Egal("tout efface", e.LeMorceau().NombreDeNotes(), 0);
		e.Annuler();
		Egal("annuler : 3 notes", e.LeMorceau().NombreDeNotes(), 3);
		Egal("... le titre reste", e.LeMorceau().Titre() == NkString("T"), 1);
		e.Annuler();
		Egal("annuler : 2 notes", e.LeMorceau().NombreDeNotes(), 2);
		e.Retablir();
		Egal("retablir : 3 notes", e.LeMorceau().NombreDeNotes(), 3);
		e.Annuler();
		e.Basculer(750, 5);
		Egal("une modification oublie les retablir", e.PeutRetablir(), 0);
		for (int32 i = 0; i < 100; ++i) {
			e.Basculer(1000 + i * 250, i % 8);
		}
		int32 n = 0;
		while (e.Annuler()) {
			++n;
		}
		Egal("au plus 64 annulations", n, static_cast<long long>(EDITEUR_ANNULATIONS_MAX));
	}

	// Écrire puis relire redonne le même morceau.
	{
		Morceau m("  Un titre # avec un diese");
		m.Ajouter(500, 7);
		m.Ajouter(0, 0);
		m.Ajouter(500, 2);
		m.Ajouter(179999, 4);
		Morceau relu;
		const ResultatLecture r = LireMorceau(EcrireMorceau(m).CStr(), relu);
		Egal("relu sans erreur", r.Ok(), 1);
		Egal("4 notes relues", r.notesLues, 4);
		m.ChangerTitre("Un titre # avec un diese"); // le lecteur retire les blancs autour
		Egal("identique", Memes(m, relu), 1);
		m.ChangerTitre("a\n9999 1");
		LireMorceau(EcrireMorceau(m).CStr(), relu);
		Egal("un saut de ligne dans le titre n'ajoute pas de note", relu.NombreDeNotes(), 4);
	}

	// Le fichier : l'ancien devient .bak ; un morceau vide ne remplace rien.
	{
		const char *f = "Build/test_editeur.txt";
		const char *bak = "Build/test_editeur.txt.bak";
		NkFile::Delete(f);
		NkFile::Delete(bak);
		Morceau a("A");
		a.Ajouter(0, 1);
		Morceau b("B");
		b.Ajouter(250, 2);
		b.Ajouter(500, 3);
		Egal("premier enregistrement", EnregistrerMorceau(f, a), 1);
		Egal("... pas de .bak", NkFile::Exists(bak), 0);
		Egal("second enregistrement", EnregistrerMorceau(f, b), 1);
		Morceau lu;
		ChargerMorceau(f, lu);
		Egal("le fichier est B", Memes(lu, b), 1);
		ChargerMorceau(bak, lu);
		Egal("le .bak est A", Memes(lu, a), 1);
		Egal("morceau vide : refuse", EnregistrerMorceau(f, Morceau("vide")), 0);
		Egal("dossier absent : refuse", EnregistrerMorceau("Build/absent/x.txt", a), 0);
		Egal("chemin vide : refuse", EnregistrerMorceau("", a), 0);
		ChargerMorceau(f, lu);
		Egal("le fichier est toujours B", Memes(lu, b), 1);
		NkFile::Delete(f);
		NkFile::Delete(bak);
	}
	return verif::Bilan("test_editeur");
}
