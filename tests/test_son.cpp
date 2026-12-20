// =============================================================================
// tests/test_son.cpp — S3 : les sons fabriqués et l'horloge du son, sans carte son.
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#include "Verif.h"
#include "../son/HorlogeSon.h"
#include "../son/Synthese.h"
#include "../regles/Lame.h"

using namespace nkentseu;
using namespace balafon;
using namespace balafon::son;
using verif::Egal;

int main() {
	NkPrintfSortie("== test_son ==\n");
	NkVector<float32> t;

	// --- Les 8 lames : un son chacune, plus aigu de lame en lame, sans saturation ---
	for (int32 i = 0; i < NB_LAMES; ++i) {
		SynthetiserLame(i, t);
		Egal("lame : 0,9 s", DureeMs(t), 900);
		Egal("lame : pas de saturation", Crete(t) <= 1.f, 1);
		Egal("lame : pas muette", Crete(t) > 0.5f, 1);
		if (i > 0) {
			Egal("lame : plus aigue que la precedente", FrequenceLame(i) > FrequenceLame(i - 1), 1);
		}
	}
	Egal("lame hors balafon : muette", (SynthetiserLame(NB_LAMES, t), Crete(t) == 0.f), 1);

	// --- Les 5 bruitages ---
	Egal("5 bruitages", (long long)Bruitage::Nombre, 5);
	for (int32 i = 0; i < static_cast<int32>(Bruitage::Nombre); ++i) {
		SynthetiserBruitage(static_cast<Bruitage>(i), t);
		NkPrintfSortie("  bruitage %-8s : %4lld ms, crete %.2f\n", NomBruitage(static_cast<Bruitage>(i)), DureeMs(t),
					   static_cast<float64>(Crete(t)));
		Egal("bruitage : dure entre 100 ms et 1 s", DureeMs(t) >= 100 && DureeMs(t) <= 1000, 1);
		Egal("bruitage : pas de saturation", Crete(t) <= 1.f, 1);
		Egal("bruitage : pas muet", Crete(t) > 0.3f, 1);
	}

	// --- La musique : au moins la durée demandée, arrondie à la mesure (2 s à 120 bpm) ---
	SynthetiserMusique(12500, t);
	Egal("musique : >= 12,5 s", DureeMs(t) >= 12500, 1);
	Egal("musique : 7 mesures (14 s) + 0,5 s de queue", DureeMs(t), 14500);
	Egal("musique : pas de saturation", Crete(t) <= 1.f, 1);
	NkVector<float32> t2;
	SynthetiserMusique(12500, t2);
	bool pareil = t.Size() == t2.Size();
	for (usize i = 0; pareil && i < t.Size(); ++i) {
		pareil = t[i] == t2[i];
	}
	Egal("musique : la meme a chaque fois (deux machines, meme son)", pareil, 1);

	// --- L'horloge du son ---
	HorlogeSon h;
	Egal("horloge : suit la premiere position", (long long)h.Lire(0.0, 1000.0), 0);
	// Le son n'annonce sa position que tous les ~5,3 ms ; entre deux, l'horloge extrapole.
	Egal("horloge : extrapole entre deux annonces", (long long)h.Lire(0.0, 1003.0), 3);
	Egal("horloge : annonce suivante", (long long)h.Lire(5.3, 1005.3), 5);
	Egal("horloge : extrapole encore", (long long)h.Lire(5.3, 1008.3), 8);
	// Le son prend du retard (annonce en retard sur l'extrapolation) : l'horloge ne recule pas.
	const float64 avant = h.Lire(5.3, 1010.0);
	const float64 apres = h.Lire(9.0, 1010.0);
	Egal("horloge : ne recule jamais", apres >= avant, 1);
	// Le son cale : l'horloge l'attend (au plus 25 ms d'avance).
	Egal("horloge : attend un son qui cale", (long long)h.Lire(9.0, 2000.0), 34);
	// La musique repart du début : l'horloge suit.
	Egal("horloge : relance de la musique", (long long)h.Lire(0.0, 3000.0), 0);
	Egal("horloge : 4 annonces vues", (long long)h.Annonces(), 4);

	// --- Une heure de jeu à 60 images/s, son en paquets de 256 images : jamais en arrière, jamais loin ---
	HorlogeSon g;
	float64 precedent = -1.0;
	bool monotone = true;
	float64 ecartMax = 0.0;
	for (int32 i = 0; i < 60 * 3600; ++i) {
		const float64 chrono = i * (1000.0 / 60.0);
		const float64 paquet = 256.0 * 1000.0 / 48000.0;
		const float64 son = static_cast<float64>(static_cast<int64>(chrono / paquet)) * paquet; // le son avance par paquets
		const float64 jeu = g.Lire(son, chrono);
		monotone = monotone && jeu >= precedent;
		const float64 ecart = jeu > chrono ? jeu - chrono : chrono - jeu;
		ecartMax = ecart > ecartMax ? ecart : ecartMax;
		precedent = jeu;
	}
	NkPrintfSortie("  1 h simulee : ecart max entre horloge du jeu et temps reel %.3f ms\n", ecartMax);
	Egal("1 h : jamais en arriere", monotone, 1);
	// Le son ne dit sa position qu'une fois par paquet : l'horloge peut avoir au plus un paquet de retard.
	Egal("1 h : ecart <= un paquet audio (5,33 ms)", ecartMax <= 256.0 * 1000.0 / 48000.0 + 0.001, 1);

	return verif::Bilan("test_son");
}
