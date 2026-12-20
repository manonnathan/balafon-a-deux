// =============================================================================
// tests/test_sauvegarde.cpp — S4 : la sauvegarde versionnée, la reprise, la fermeture brutale.
//
// Les fermetures brutales sont rejouées ici FICHIER PAR FICHIER : on fabrique sur le disque
// l'état exact que laisse une coupure à chaque étape de EcrireSauvegardeSure, puis on vérifie
// que ChargerSauvegarde retrouve toujours une sauvegarde valide. (L'essai sur le vrai jeu,
// tué pendant une partie, est décrit et mesuré dans MESURES.md.)
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "Verif.h"
#include "NKContainers/String/NkFormat.h"
#include "NKFileSystem/NkFile.h"
#include "../regles/LecteurMorceau.h"
#include "../regles/Sauvegarde.h"

using namespace nkentseu;
using namespace balafon;
using verif::Egal;

namespace {

	const char *const CHEMIN = "Build/essai_sauvegarde.txt";
	const char *const CHEMIN_TMP = "Build/essai_sauvegarde.txt.tmp";
	const char *const CHEMIN_BAK = "Build/essai_sauvegarde.txt.bak";

	void ToutEffacer() {
		NkFile::Delete(CHEMIN);
		NkFile::Delete(CHEMIN_TMP);
		NkFile::Delete(CHEMIN_BAK);
	}

	/// Une sauvegarde avec un peu de tout.
	Sauvegarde Exemple(int32 volume) {
		Sauvegarde s;
		s.reglages.volumeMusiquePct = volume;
		s.reglages.volumeEffetsPct = 75;
		s.reglages.coupe = true;
		s.reglages.calibre = true;
		s.reglages.decalageMs = -37;
		s.NoterScore("ressources/morceaux/premier.txt", 1850);
		s.NoterScore("ressources/morceaux/avec des espaces.txt", 400);
		return s;
	}

	/// Joue le morceau de test avec un journal : frappes justes, une ratée, une frappe dans le vide.
	void Jouer(const Morceau &m, Partie &p, JournalPartie &j, int64 jusquA) {
		const int64 frappes[][2] = { { 0, 5 }, { 1, 430 }, { 3, 1000 }, { 3, 1215 }, { 4, 1580 } }; // la lame 2 (800) est ratée
		usize k = 0;
		for (int64 t = -500; t <= jusquA; t += 16) { // une image toutes les 16 ms
			while (k < 5 && frappes[k][1] <= t) {
				(void)j.Frapper(p, static_cast<int32>(frappes[k][0]), frappes[k][1]);
				++k;
			}
			(void)j.Avancer(p, t);
		}
		(void)m;
	}

} // namespace

int main() {
	NkPrintfSortie("== test_sauvegarde ==\n");

	// --- 1. Aller-retour texte ---
	{
		const Sauvegarde s = Exemple(42);
		const NkString texte = EcrireSauvegarde(s);
		Sauvegarde l;
		const ResultatSauvegarde r = LireSauvegarde(texte.CStr(), l);
		Egal("aller-retour : lu", r.Ok(), 1);
		Egal("version 1", r.version, 1);
		Egal("volume musique", l.reglages.volumeMusiquePct, 42);
		Egal("volume effets", l.reglages.volumeEffetsPct, 75);
		Egal("coupe", l.reglages.coupe, 1);
		Egal("calibre", l.reglages.calibre, 1);
		Egal("decalage negatif", l.reglages.decalageMs, -37);
		Egal("2 meilleurs scores", (long long)l.meilleurs.Size(), 2);
		Egal("chemin avec espaces", l.MeilleurPour("ressources/morceaux/avec des espaces.txt"), 400);
		Egal("pas de partie en cours", l.partie.presente, 0);
		Egal("reecrit a l'identique", EcrireSauvegarde(l) == texte, 1);
	}

	// --- 2. Meilleurs scores ---
	{
		Sauvegarde s;
		Egal("premier score : record", s.NoterScore("a.txt", 500), 1);
		Egal("moins bien : pas record", s.NoterScore("a.txt", 300), 0);
		Egal("mieux : record", s.NoterScore("a.txt", 900), 1);
		Egal("garde le meilleur", s.MeilleurPour("a.txt"), 900);
		Egal("score nul : rien", s.NoterScore("b.txt", 0), 0);
		Egal("inconnu : 0", s.MeilleurPour("b.txt"), 0);
	}

	// --- 3. Fichiers abîmés, versions ---
	{
		const NkString bon = EcrireSauvegarde(Exemple(60));
		Sauvegarde l;
		Egal("vide refuse", (long long)LireSauvegarde("", l).erreur, (long long)ErreurSauvegarde::Vide);

		// Tronqué : la moitié du fichier (coupure pendant l'écriture).
		const NkString moitie(bon.CStr(), bon.Size() / 2);
		Egal("tronque refuse", (long long)LireSauvegarde(moitie.CStr(), l).erreur, (long long)ErreurSauvegarde::Tronquee);

		// Un chiffre changé à la main.
		NkString change = bon;
		for (usize i = 0; i < change.Size(); ++i) {
			if (change[i] == '6') { // volume_musique 60 -> 90
				change[i] = '9';
				break;
			}
		}
		Egal("modifie refuse", (long long)LireSauvegarde(change.CStr(), l).erreur, (long long)ErreurSauvegarde::SommeFausse);
		Egal("modifie : reglages par defaut", l.reglages.volumeMusiquePct, 60);

		// Un fichier à la somme juste mais d'une version plus récente, ou d'un autre jeu.
		auto signer = [](const char *corps) {
			NkString t(corps);
			t += NkPrintf("fin %08x\n", static_cast<unsigned int>(SommeControle(t.CStr(), t.Size())));
			return t;
		};
		Egal("version 2 refusee", (long long)LireSauvegarde(signer("balafon-sauvegarde 2\nvolume_musique 10\n").CStr(), l).erreur,
			 (long long)ErreurSauvegarde::VersionTropRecente);
		Egal("autre fichier refuse", (long long)LireSauvegarde(signer("mon-jeu 1\n").CStr(), l).erreur,
			 (long long)ErreurSauvegarde::EnTeteAbsente);
		Egal("volume 150 refuse", (long long)LireSauvegarde(signer("balafon-sauvegarde 1\nvolume_musique 150\n").CStr(), l).erreur,
			 (long long)ErreurSauvegarde::LigneInvalide);
		Egal("decalage 900 refuse", (long long)LireSauvegarde(signer("balafon-sauvegarde 1\ndecalage 900\n").CStr(), l).erreur,
			 (long long)ErreurSauvegarde::LigneInvalide);
		Egal("frappe sans partie refusee", (long long)LireSauvegarde(signer("balafon-sauvegarde 1\nf 2 100\n").CStr(), l).erreur,
			 (long long)ErreurSauvegarde::LigneInvalide);
		Egal("lame 9 refusee", (long long)LireSauvegarde(signer("balafon-sauvegarde 1\npartie 0 0 m.txt\nf 9 100\n").CStr(), l).erreur,
			 (long long)ErreurSauvegarde::LigneInvalide);
		const ResultatSauvegarde ri = LireSauvegarde(signer("balafon-sauvegarde 1\ncouleur bleu\nvolume_effets 33\n").CStr(), l);
		Egal("mot-cle inconnu ignore", ri.Ok(), 1);
		Egal("... la suite est lue", l.reglages.volumeEffetsPct, 33);
		Egal("ligne de l'erreur", LireSauvegarde(signer("balafon-sauvegarde 1\n\ncoupe 3\n").CStr(), l).ligne, 3);
	}

	// --- 4. Reprise d'une partie ---
	Morceau morceau;
	Egal("morceau de test charge", ChargerMorceau("tests/donnees/morceau_test.txt", morceau).Ok(), 1);
	{
		// On joue jusqu'à 1300 ms, on enregistre, on « ferme » ; une autre partie reprend le fichier.
		Partie a;
		a.Charger(morceau);
		JournalPartie ja;
		ja.Commencer("tests/donnees/morceau_test.txt");
		Jouer(morceau, a, ja, 1300);
		Sauvegarde s;
		s.partie = ja.Etat(a, 1300);
		Egal("journal court (avancees inutiles non notees)", s.partie.evenements.Size() < 12, 1);
		NkPrintfSortie("  journal : %d evenements pour 113 images\n", (int)s.partie.evenements.Size());

		Sauvegarde l;
		Egal("partie relue", LireSauvegarde(EcrireSauvegarde(s).CStr(), l).Ok(), 1);
		Egal("partie presente", l.partie.presente, 1);
		Egal("temps 1300", l.partie.tempsMs, 1300);

		Partie b;
		Egal("rejouee : meme empreinte", RejouerPartie(l.partie, morceau, b), 1);
		Egal("meme score", b.Score(), a.Score());
		Egal("meme serie", b.Serie(), a.Serie());
		Egal("meme etat de chaque note", b.Empreinte(), a.Empreinte());

		// Les deux continuent pareil après la reprise.
		JournalPartie jb;
		jb.Reprendre(l.partie);
		for (int64 t = 1300; t <= 3000; t += 16) {
			if (t == 1588) {
				(void)ja.Frapper(a, 4, 1600);
				(void)jb.Frapper(b, 4, 1600);
			}
			(void)ja.Avancer(a, t);
			(void)jb.Avancer(b, t);
		}
		Egal("apres reprise : identiques", b.Empreinte(), a.Empreinte());
		Egal("apres reprise : finies pareil", (long long)b.Etat(), (long long)a.Etat());

		// Un journal trafiqué (une frappe en moins) ne donne plus la même empreinte : reprise refusée.
		PartieEnCours trafique = l.partie;
		trafique.evenements.Erase(trafique.evenements.Begin());
		Partie c;
		Egal("journal trafique refuse", RejouerPartie(trafique, morceau, c), 0);
		Egal("... et la partie repart de zero", c.Score(), 0);
	}

	// --- 5. Fichiers : écriture sûre et fermetures brutales ---
	{
		ToutEffacer();
		Sauvegarde l;
		Egal("aucun fichier : premier lancement", (long long)ChargerSauvegarde(CHEMIN, l), (long long)SourceSauvegarde::Aucune);
		Egal("... reglages par defaut", l.reglages.volumeMusiquePct, 60);

		Egal("ecriture 1", EcrireSauvegardeSure(CHEMIN, Exemple(11)), 1);
		Egal("ecriture 2", EcrireSauvegardeSure(CHEMIN, Exemple(22)), 1);
		Egal("pas de .tmp qui traine", NkFile::Exists(CHEMIN_TMP), 0);
		Egal("principal lu", (long long)ChargerSauvegarde(CHEMIN, l), (long long)SourceSauvegarde::Principale);
		Egal("la derniere ecriture", l.reglages.volumeMusiquePct, 22);
		Egal(".bak = l'avant-derniere", NkFile::Exists(CHEMIN_BAK), 1);

		const NkString v22 = EcrireSauvegarde(Exemple(22));
		const NkString v33 = EcrireSauvegarde(Exemple(33));

		// Coupure PENDANT l'écriture du .tmp : un .tmp à moitié écrit, le principal intact.
		NkFile::WriteAllText(CHEMIN_TMP, NkString(v33.CStr(), v33.Size() / 3).CStr());
		Egal("coupure pendant le .tmp : principal", (long long)ChargerSauvegarde(CHEMIN, l), (long long)SourceSauvegarde::Principale);
		Egal("... valeur d'avant", l.reglages.volumeMusiquePct, 22);

		// Coupure APRÈS le .tmp, avant le remplacement : le .tmp complet est le plus récent.
		NkFile::WriteAllText(CHEMIN_TMP, v33.CStr());
		Egal("coupure apres le .tmp : .tmp", (long long)ChargerSauvegarde(CHEMIN, l), (long long)SourceSauvegarde::Temporaire);
		Egal("... la nouvelle valeur", l.reglages.volumeMusiquePct, 33);

		// Coupure entre la suppression du principal et le renommage : il ne reste que .tmp et .bak.
		NkFile::Delete(CHEMIN);
		Egal("sans principal : .tmp", (long long)ChargerSauvegarde(CHEMIN, l), (long long)SourceSauvegarde::Temporaire);
		Egal("l'ecriture suivante remet tout en ordre", EcrireSauvegardeSure(CHEMIN, Exemple(44)), 1);
		Egal("... plus de .tmp", NkFile::Exists(CHEMIN_TMP), 0);
		Egal("... principal = 44", (long long)ChargerSauvegarde(CHEMIN, l) * 100 + l.reglages.volumeMusiquePct,
			 (long long)SourceSauvegarde::Principale * 100 + 44);

		// Principal abîmé (disque, copie ratée) : la copie de secours prend le relais.
		NkFile::WriteAllText(CHEMIN, "balafon-sauvegarde 1\nvolume_mus");
		Egal("principal abime : .bak", (long long)ChargerSauvegarde(CHEMIN, l), (long long)SourceSauvegarde::Secours);
		Egal("... valeur du .bak (11 : le principal avait disparu a l ecriture de 44)", l.reglages.volumeMusiquePct, 11);
		Egal("ecrire par-dessus un principal abime", EcrireSauvegardeSure(CHEMIN, Exemple(55)), 1);
		Sauvegarde bak;
		Egal("... le .bak valide n'est pas ecrase par le fichier abime",
			 LireSauvegarde(NkFile::ReadAllText(CHEMIN_BAK).CStr(), bak).Ok() && bak.reglages.volumeMusiquePct == 11, 1);

		// Tout est abîmé : réglages par défaut, mais on le dit.
		NkFile::WriteAllText(CHEMIN, "n'importe quoi");
		NkFile::WriteAllText(CHEMIN_BAK, "n'importe quoi");
		Egal("tout abime : illisible", (long long)ChargerSauvegarde(CHEMIN, l), (long long)SourceSauvegarde::Illisible);
		Egal("... reglages par defaut", l.reglages.volumeMusiquePct, 60);
		(void)v22;
		ToutEffacer();
	}

	return verif::Bilan("test_sauvegarde");
}
