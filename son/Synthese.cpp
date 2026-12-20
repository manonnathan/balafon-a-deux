// son/Synthese.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#include "Synthese.h"
#include "NKMath/NkFunctions.h"
#include "regles/Lame.h"

namespace balafon {
	namespace son {

		namespace {

			using math::NkExp;
			using math::NkSin;

			constexpr float32 kDeuxPi = 2.f * math::constants::kPiF;
			constexpr float32 kSr = static_cast<float32>(FREQUENCE_ECHANTILLONNAGE);

			usize Echantillons(float32 secondes) noexcept {
				return static_cast<usize>(secondes * kSr);
			}

			void Preparer(NkVector<float32> &b, float32 secondes) {
				b.Clear();
				b.Resize(Echantillons(secondes), 0.f);
			}

			/// Bruit pseudo-aléatoire déterministe dans [-1, 1] (même son à chaque lancement).
			struct Bruit {
				uint32 etat = 0x12345678u;
				float32 Suivant() noexcept {
					etat = etat * 1664525u + 1013904223u;
					return static_cast<float32>(static_cast<int32>(etat >> 8) - (1 << 23)) / static_cast<float32>(1 << 23);
				}
			};

			/// Ajoute un son sinusoïdal amorti : attaque linéaire, puis exp(-t / tau).
			void AjouterTon(NkVector<float32> &b, usize debut, float32 freq, float32 amp, float32 attaque, float32 tau,
							float32 duree) {
				const usize n = Echantillons(duree);
				for (usize i = 0; i < n && debut + i < b.Size(); ++i) {
					const float32 t = static_cast<float32>(i) / kSr;
					const float32 env = (t < attaque ? t / attaque : 1.f) * NkExp(-t / tau);
					b[debut + i] += amp * env * NkSin(kDeuxPi * freq * t);
				}
			}

			/// Ajoute un glissando exponentiel de f0 à f1 (phase intégrée : pas de clic).
			void AjouterGlissando(NkVector<float32> &b, usize debut, float32 f0, float32 f1, float32 amp, float32 tau,
								  float32 duree, bool harmonique3) {
				const usize n = Echantillons(duree);
				float32 phase = 0.f;
				for (usize i = 0; i < n && debut + i < b.Size(); ++i) {
					const float32 t = static_cast<float32>(i) / kSr;
					const float32 k = t / duree;
					const float32 f = f0 * NkExp(k * (math::NkLog(f1 / f0)));
					phase += kDeuxPi * f / kSr;
					if (phase > kDeuxPi) {
						phase -= kDeuxPi;
					}
					float32 v = NkSin(phase);
					if (harmonique3) {
						v += 0.33f * NkSin(3.f * phase);
					}
					const float32 env = (t < 0.003f ? t / 0.003f : 1.f) * NkExp(-t / tau);
					b[debut + i] += amp * env * v;
				}
			}

			/// Ajoute un bruit amorti (passe-haut grossier : différence de deux tirages).
			void AjouterBruit(NkVector<float32> &b, usize debut, float32 amp, float32 tau, float32 duree, Bruit &bruit,
							  bool aigu) {
				const usize n = Echantillons(duree);
				float32 precedent = 0.f;
				for (usize i = 0; i < n && debut + i < b.Size(); ++i) {
					const float32 t = static_cast<float32>(i) / kSr;
					const float32 x = bruit.Suivant();
					const float32 v = aigu ? (x - precedent) * 0.5f : x;
					precedent = x;
					b[debut + i] += amp * NkExp(-t / tau) * v;
				}
			}

			/// Ramène la crête à `cible` (si elle la dépasse, ou pour égaliser les niveaux).
			void Normaliser(NkVector<float32> &b, float32 cible) noexcept {
				const float32 c = Crete(b);
				if (c <= 0.f) {
					return;
				}
				const float32 g = cible / c;
				for (usize i = 0; i < b.Size(); ++i) {
					b[i] *= g;
				}
			}

		} // namespace

		const char *NomBruitage(Bruitage b) noexcept {
			switch (b) {
				case Bruitage::Parfaite: return "parfaite";
				case Bruitage::Juste:    return "juste";
				case Bruitage::Ratee:    return "ratee";
				case Bruitage::Victoire: return "victoire";
				case Bruitage::Defaite:  return "defaite";
				default:                 return "?";
			}
		}

		float32 FrequenceLame(int32 lame) noexcept {
			static const float32 kFreq[NB_LAMES] = { 261.63f, 293.66f, 329.63f, 392.00f,
													 440.00f, 523.25f, 587.33f, 659.25f };
			return IndiceLameValide(lame) ? kFreq[lame] : 0.f;
		}

		void SynthetiserLame(int32 lame, NkVector<float32> &sortie) {
			const float32 f = FrequenceLame(lame);
			Preparer(sortie, 0.9f);
			if (f <= 0.f) {
				return;
			}
			// Les partiels d'une lame de bois accordée : plus aigus, plus vite éteints.
			AjouterTon(sortie, 0, f, 1.00f, 0.002f, 0.30f, 0.9f);
			AjouterTon(sortie, 0, f * 3.93f, 0.35f, 0.001f, 0.09f, 0.5f);
			AjouterTon(sortie, 0, f * 9.24f, 0.12f, 0.001f, 0.035f, 0.2f);
			// Le « toc » de la baguette.
			Bruit bruit;
			bruit.etat += static_cast<uint32>(lame) * 7919u;
			AjouterBruit(sortie, 0, 0.25f, 0.0015f, 0.004f, bruit, true);
			Normaliser(sortie, 0.8f);
		}

		void SynthetiserBruitage(Bruitage b, NkVector<float32> &sortie) {
			Bruit bruit;
			switch (b) {
				case Bruitage::Parfaite: // deux tintements vers l'aigu
					Preparer(sortie, 0.22f);
					AjouterTon(sortie, 0, 1318.5f, 0.6f, 0.001f, 0.04f, 0.12f);
					AjouterTon(sortie, Echantillons(0.06f), 1760.f, 0.7f, 0.001f, 0.06f, 0.16f);
					Normaliser(sortie, 0.6f);
					break;
				case Bruitage::Juste: // un seul tintement, plus doux
					Preparer(sortie, 0.15f);
					AjouterTon(sortie, 0, 880.f, 0.6f, 0.002f, 0.04f, 0.15f);
					Normaliser(sortie, 0.45f);
					break;
				case Bruitage::Ratee: // un bourdon grave et un souffle
					Preparer(sortie, 0.2f);
					AjouterGlissando(sortie, 0, 130.f, 90.f, 0.7f, 0.08f, 0.2f, true);
					AjouterBruit(sortie, 0, 0.2f, 0.03f, 0.1f, bruit, false);
					Normaliser(sortie, 0.55f);
					break;
				case Bruitage::Victoire: { // arpège do mi sol do
					Preparer(sortie, 1.0f);
					const float32 notes[4] = { 523.25f, 659.25f, 783.99f, 1046.5f };
					for (int32 i = 0; i < 4; ++i) {
						const float32 duree = i == 3 ? 0.65f : 0.4f;
						AjouterTon(sortie, Echantillons(0.11f * static_cast<float32>(i)), notes[i], 0.6f, 0.003f,
								   i == 3 ? 0.25f : 0.12f, duree);
					}
					Normaliser(sortie, 0.7f);
					break;
				}
				case Bruitage::Defaite: // une descente lente
					Preparer(sortie, 0.8f);
					AjouterGlissando(sortie, 0, 440.f, 110.f, 0.7f, 0.45f, 0.8f, true);
					Normaliser(sortie, 0.6f);
					break;
				default:
					sortie.Clear();
					break;
			}
		}

		void SynthetiserMusique(int64 dureeMs, NkVector<float32> &sortie) {
			const float32 temps = 60.f / static_cast<float32>(MUSIQUE_BPM); // 0,5 s
			const int64 mesureMs = static_cast<int64>(temps * 4.f * 1000.f);
			const int64 mesures = dureeMs <= 0 ? 1 : (dureeMs + mesureMs - 1) / mesureMs;
			const int32 nTemps = static_cast<int32>(mesures * 4);
			Preparer(sortie, static_cast<float32>(nTemps) * temps + 0.5f);

			// Basse : do sol la mi, une par mesure (pentatonique, comme les lames).
			const float32 basses[4] = { 65.41f, 98.00f, 110.00f, 82.41f };
			Bruit bruit;
			for (int32 i = 0; i < nTemps; ++i) {
				const usize debut = Echantillons(temps * static_cast<float32>(i));
				const bool fort = (i % 4) == 0 || (i % 4) == 2;
				// Grosse caisse : un glissando 120 -> 45 Hz très court, plus forte sur les temps 1 et 3.
				AjouterGlissando(sortie, debut, 120.f, 45.f, fort ? 0.75f : 0.45f, 0.09f, 0.25f, false);
				// Charleston au demi-temps.
				AjouterBruit(sortie, debut + Echantillons(temps * 0.5f), 0.18f, 0.012f, 0.05f, bruit, true);
				// Basse au premier temps de chaque mesure, et un rappel au troisième.
				if (fort) {
					const float32 fb = basses[(i / 4) % 4];
					AjouterTon(sortie, debut, fb, 0.35f, 0.005f, 0.35f, 0.9f);
					AjouterTon(sortie, debut, fb * 2.f, 0.12f, 0.005f, 0.2f, 0.6f);
				}
			}
			Normaliser(sortie, 0.6f);
		}

		void SynthetiserMetronome(int64 dureeMs, int64 periodeMs, NkVector<float32> &sortie) {
			Preparer(sortie, static_cast<float32>(dureeMs) / 1000.f + 0.2f);
			if (periodeMs <= 0) {
				return;
			}
			// Un clic très court (attaque 0,5 ms) : son début est l'instant exact du battement.
			for (int64 t = 0, k = 0; t <= dureeMs; t += periodeMs, ++k) {
				const usize debut = static_cast<usize>(t * FREQUENCE_ECHANTILLONNAGE / 1000);
				const bool fort = (k % 4) == 0;
				AjouterTon(sortie, debut, fort ? 1760.f : 1320.f, fort ? 0.9f : 0.6f, 0.0005f, 0.015f, 0.06f);
			}
			Normaliser(sortie, 0.7f);
		}

		float32 Crete(const NkVector<float32> &tampon) noexcept {
			float32 c = 0.f;
			for (usize i = 0; i < tampon.Size(); ++i) {
				const float32 a = tampon[i] < 0.f ? -tampon[i] : tampon[i];
				c = a > c ? a : c;
			}
			return c;
		}

	} // namespace son
} // namespace balafon
