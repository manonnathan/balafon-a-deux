// =============================================================================
// son/Synthese.h — S3 : tous les sons du jeu, fabriqués par le code.
//
// Aucun fichier son extérieur : chaque son est calculé échantillon par
// échantillon (mono, 48 kHz, float32) avec les fonctions de NKMath.
//   - LAME : une lame de bois frappée = un fondamental + les partiels d'une
//     lame de balafon (environ 3,9 et 9,2 fois le fondamental), une attaque
//     très courte, une décroissance exponentielle, et un petit « toc » de
//     baguette (bruit filtré de 4 ms).
//   - MUSIQUE : un accompagnement à 120 battements par minute (la grille des
//     morceaux : une note toutes les 250 ou 500 ms) : grosse caisse sur les
//     temps, charleston sur les demi-temps, basse pentatonique.
//   - 5 BRUITAGES : parfaite, juste, ratée, victoire, défaite.
//
// Ces fonctions remplissent un tampon : elles ne jouent rien (voir SonBalafon.h).
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkTypes.h"

namespace balafon {
	namespace son {

		using namespace nkentseu;

		constexpr int32 FREQUENCE_ECHANTILLONNAGE = 48000;
		constexpr int32 MUSIQUE_BPM = 120;

		enum class Bruitage : uint8 {
			Parfaite,
			Juste,
			Ratee,
			Victoire,
			Defaite,
			Nombre ///< le nombre de bruitages (5)
		};

		const char *NomBruitage(Bruitage b) noexcept;

		/// Fréquence (Hz) du fondamental de chaque lame : do ré mi sol la do' ré' mi' (pentatonique, do = 261,63 Hz).
		float32 FrequenceLame(int32 lame) noexcept;

		/// Le son d'une lame (environ 0,9 s).
		void SynthetiserLame(int32 lame, NkVector<float32> &sortie);

		/// Un bruitage.
		void SynthetiserBruitage(Bruitage b, NkVector<float32> &sortie);

		/// L'accompagnement, d'au moins `dureeMs` (arrondi à la mesure suivante).
		void SynthetiserMusique(int64 dureeMs, NkVector<float32> &sortie);

		/// Le métronome du calibrage : un clic tous les `periodeMs` (le premier à 0), plus fort tous les 4.
		void SynthetiserMetronome(int64 dureeMs, int64 periodeMs, NkVector<float32> &sortie);

		/// Plus grande valeur absolue du tampon (doit rester <= 1 : pas de saturation).
		float32 Crete(const NkVector<float32> &tampon) noexcept;

		/// Durée du tampon, en ms.
		inline int64 DureeMs(const NkVector<float32> &tampon) noexcept {
			return static_cast<int64>(tampon.Size()) * 1000 / FREQUENCE_ECHANTILLONNAGE;
		}

	} // namespace son
} // namespace balafon
