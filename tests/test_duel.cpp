// =============================================================================
// tests/test_duel.cpp — S3 : les messages et une partie à deux complète, sans réseau.
// Deux Duel (hôte, invité) sont reliés « à la main » : chaque message est encodé
// en octets, puis décodé de l'autre côté, comme s'il passait par le réseau.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "Verif.h"
#include "../regles/Partie.h"
#include "../reseau/Duel.h"

using namespace nkentseu;
using namespace balafon;
using namespace balafon::reseau;
using verif::Egal;

namespace {

	/// Fait passer un message par des octets, comme sur le réseau.
	bool Transmettre(const Message &m, Message &recu) {
		uint8 octets[MESSAGE_TAILLE_MAX];
		const uint32 n = Encoder(m, octets, sizeof(octets));
		return n > 0 && Decoder(octets, n, recu);
	}

	/// Le joueur qui pose : 6 frappes, à partir de `debutMs` (son horloge à lui).
	Message Composer(Duel &d, int64 debutMs, int32 graine) {
		Message aEnvoyer;
		for (int32 i = 0; i < PHRASE_NOTES; ++i) {
			const bool complete = d.NoterFrappe((graine + i * 3) % NB_LAMES, debutMs + 350LL * i + (i % 2) * 40, aEnvoyer);
			Egal("phrase complete a la 6e frappe seulement", complete, i == PHRASE_NOTES - 1);
		}
		return aEnvoyer;
	}

	/// L'écoute, à une cadence d'image irrégulière : note l'instant de chaque note. Rend le nombre de notes.
	int32 Ecouter(Duel &d, int64 *instants, int64 &retardMax) {
		int32 n = 0;
		int64 t = 0;
		retardMax = 0;
		for (int32 image = 0; image < 20000; ++image) {
			int32 lame = 0;
			int64 retard = 0;
			while (d.NoteAEntendre(t, lame, retard)) {
				Egal("ecoute : la bonne lame", lame, d.PhraseARejouer().NoteA(static_cast<usize>(n)).lame);
				instants[n++] = t - retard;
				retardMax = retard > retardMax ? retard : retardMax;
			}
			if (d.TerminerEcoute(t)) {
				return n;
			}
			t += 14 + (image * 7) % 6; // 14 à 19 ms
		}
		return -1;
	}

	/// Le joueur qui répond rejoue la phrase avec une erreur `retardMs` sur chaque note.
	Message Repondre(Duel &d, int64 retardMs) {
		Partie p;
		p.Charger(d.PhraseARejouer());
		const Morceau &m = d.PhraseARejouer();
		for (usize i = 0; i < m.NombreDeNotes(); ++i) {
			p.Frapper(m.NoteA(i).lame, m.NoteA(i).tempsMs + retardMs);
		}
		p.Avancer(m.DureeMs() + 1000);
		const int32 reussies = static_cast<int32>(p.LeMorceau().Compter(EtatNote::Parfaite) +
												   p.LeMorceau().Compter(EtatNote::Juste));
		Message aEnvoyer;
		d.TerminerReponse(p.Score(), reussies, static_cast<int32>(m.NombreDeNotes()), aEnvoyer);
		return aEnvoyer;
	}

} // namespace

int main() {
	NkPrintfSortie("== test_duel ==\n");

	// --- Les messages, aller-retour ---
	{
		Message m;
		m.type = TypeMessage::Phrase;
		m.manche = 3;
		m.nbFrappes = 3;
		m.frappes[0] = { 0, 0 };
		m.frappes[1] = { 7, 400 };
		m.frappes[2] = { 4, 65535 };
		Message r;
		Egal("phrase : aller-retour", Transmettre(m, r), 1);
		Egal("phrase : manche", r.manche, 3);
		Egal("phrase : 3 frappes", r.nbFrappes, 3);
		Egal("phrase : lame 7", r.frappes[1].lame, 7);
		Egal("phrase : temps 65535", r.frappes[2].tempsMs, 65535);

		uint8 o[MESSAGE_TAILLE_MAX];
		m.frappes[1].lame = 8;
		Egal("phrase : lame hors balafon refusee", (long long)Encoder(m, o, sizeof(o)), 0);
		m.frappes[1].lame = 7;
		m.nbFrappes = 0;
		Egal("phrase vide refusee", (long long)Encoder(m, o, sizeof(o)), 0);

		Message s;
		s.type = TypeMessage::Score;
		s.manche = 1;
		s.score = 450;
		s.reussies = 5;
		s.total = 6;
		Egal("score : aller-retour", Transmettre(s, r), 1);
		Egal("score : 450", r.score, 450);
		Egal("score : 5 / 6", r.reussies * 10 + r.total, 56);

		const uint32 n = Encoder(s, o, sizeof(o));
		o[0] = 'X';
		Egal("mauvaise magie refusee", Decoder(o, n, r), 0);
		o[0] = MESSAGE_MAGIE;
		Egal("message tronque refuse", Decoder(o, n - 1, r), 0);
		o[9] = 4; // total < reussies
		Egal("score incoherent refuse", Decoder(o, n, r), 0);
		Egal("octets nuls refuses", Decoder(nullptr, 10, r), 0);
		Egal("message 10 octets en tout", (long long)n, 10);
	}

	// --- Une partie à deux complète : 4 manches ---
	Duel hote(RoleDuel::Hote);
	Duel invite(RoleDuel::Invite);
	Egal("avant connexion", (long long)hote.Phase(), (long long)PhaseDuel::Connexion);
	hote.Commencer();
	invite.Commencer();
	Egal("manche 0 : l'hote pose", (long long)hote.Phase(), (long long)PhaseDuel::Composer);
	Egal("manche 0 : l'invite attend", (long long)invite.Phase(), (long long)PhaseDuel::AttendrePhrase);

	// Les deux horloges n'ont rien à voir (l'invité a lancé son jeu 7,3 s plus tard).
	const int64 horlogeHote = 5000;
	const int64 horlogeInvite = 12300;

	for (int32 manche = 0; manche < DUEL_MANCHES; ++manche) {
		Duel &pose = (manche % 2 == 0) ? hote : invite;
		Duel &repond = (manche % 2 == 0) ? invite : hote;
		Egal("celui qui pose compose", (long long)pose.Phase(), (long long)PhaseDuel::Composer);
		Egal("celui qui repond attend", (long long)repond.Phase(), (long long)PhaseDuel::AttendrePhrase);

		const Message phrase = Composer(pose, (manche % 2 == 0 ? horlogeHote : horlogeInvite) + 3000LL * manche, manche);
		Egal("pose : attend le score", (long long)pose.Phase(), (long long)PhaseDuel::AttendreScore);
		Message recu;
		Egal("phrase transmise", Transmettre(phrase, recu), 1);
		Egal("phrase acceptee", repond.Recevoir(recu), 1);
		Egal("repond : ecoute d'abord", (long long)repond.Phase(), (long long)PhaseDuel::Ecouter);
		int64 instants[PHRASE_MAX_NOTES];
		int64 retardMax = 0;
		Egal("ecoute : 6 notes", Ecouter(repond, instants, retardMax), PHRASE_NOTES);
		Egal("ecoute : la 1re apres le silence", instants[0], ECOUTE_DEBUT_MS);
		Egal("ecoute : la 6e a son rythme", instants[5] - instants[0], 350 * 5 + 40);
		Egal("ecoute : jamais plus d'une image de retard", retardMax <= 19, 1);
		Egal("repond : rejoue", (long long)repond.Phase(), (long long)PhaseDuel::Repondre);

		// La phrase reçue commence à PHRASE_DEBUT_MS et garde les écarts d'origine, quelle que soit l'horloge.
		const Morceau &m = repond.PhraseARejouer();
		Egal("6 notes a rejouer", (long long)m.NombreDeNotes(), PHRASE_NOTES);
		Egal("1re note a PHRASE_DEBUT_MS", m.NoteA(0).tempsMs, PHRASE_DEBUT_MS);
		Egal("2e note : +390 ms", m.NoteA(1).tempsMs - m.NoteA(0).tempsMs, 390);

		// Un message en double (le réseau le renvoie) est ignoré.
		Egal("phrase en double ignoree", repond.Recevoir(recu), 0);

		// L'hôte rejoue à la perfection ; l'invité, 60 ms en retard sur chaque note (que des « justes »).
		const Message score = Repondre(repond, &repond == &hote ? 0 : 60);
		Egal("score transmis", Transmettre(score, recu), 1);
		Egal("score accepte", pose.Recevoir(recu), 1);
		Egal("meme manche des deux cotes", pose.Manche(), repond.Manche());
	}

	Egal("hote : fini", (long long)hote.Phase(), (long long)PhaseDuel::Fini);
	Egal("invite : fini", (long long)invite.Phase(), (long long)PhaseDuel::Fini);
	Egal("hote : 2 reponses parfaites = 1200", hote.MonTotal(), 1200);
	Egal("invite : 2 reponses justes = 600", invite.MonTotal(), 600);
	Egal("les totaux se croisent (hote)", hote.TotalAutre(), invite.MonTotal());
	Egal("les totaux se croisent (invite)", invite.TotalAutre(), hote.MonTotal());

	// --- Fini : plus rien n'est accepté ---
	Message rien;
	Egal("apres la fin : frappe ignoree", hote.NoterFrappe(0, 0, rien), 0);
	Message m0;
	int32 lame0 = 0;
	int64 retard0 = 0;
	Egal("apres la fin : rien a entendre", hote.NoteAEntendre(99999, lame0, retard0), 0);
	Egal("apres la fin : pas d'ecoute a finir", hote.TerminerEcoute(99999), 0);

	// --- La latence : une phrase livrée après 0, 80, 400 ou 3000 ms se rejoue exactement au même rythme ---
	{
		int64 reference[PHRASE_MAX_NOTES];
		const int64 latences[4] = { 0, 80, 400, 3000 };
		for (int32 k = 0; k < 4; ++k) {
			Duel pose(RoleDuel::Hote), repond(RoleDuel::Invite);
			pose.Commencer();
			repond.Commencer();
			const Message phrase = Composer(pose, 60000, 2); // composée après une minute de réflexion
			// Tant que la phrase n'est pas livrée, celui qui répond attend et n'entend rien.
			for (int64 t = 0; t < latences[k]; t += 16) {
				Egal("en route : rien a entendre", repond.NoteAEntendre(t, lame0, retard0), 0);
			}
			Egal("en route : attend", (long long)repond.Phase(), (long long)PhaseDuel::AttendrePhrase);
			Egal("livree", Transmettre(phrase, m0) && repond.Recevoir(m0), 1);
			int64 instants[PHRASE_MAX_NOTES];
			int64 retardMax = 0;
			Egal("latence : 6 notes", Ecouter(repond, instants, retardMax), PHRASE_NOTES);
			for (int32 i = 0; i < PHRASE_NOTES; ++i) {
				if (k == 0) {
					reference[i] = instants[i];
				}
				Egal("latence : meme rythme que sans retard", instants[i], reference[i]);
			}
		}
	}

	NkPrintfSortie("  duel : hote %d, invite %d\n", hote.MonTotal(), invite.MonTotal());

	return verif::Bilan("test_duel");
}
