// =============================================================================
// son/SonBalafon.h — S3 : joue les sons du jeu avec NKAudio.
//
//   SonBalafon son;
//   son.Demarrer();                   // ouvre la sortie NKAudio (fil principal)
//   son.Fabriquer(dureeMs);           // fabrique les sons (son/Synthese.h) : sur le fil de travail, S4
//   son.LancerMusique(dureeMs);       // l'accompagnement : SON HORLOGE est celle du jeu
//   son.TempsMs();                    // le temps du jeu, lu sur la musique (son/HorlogeSon.h)
//   son.JouerLame(3);                 // une lame frappée
//   son.JouerBruitage(Bruitage::Parfaite);
//
// Si aucune sortie audio n'est disponible, Demarrer() rend faux et tout le
// reste devient muet sans planter ; TempsMs() suit alors un chronomètre.
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKAudio/NkAudio.h"
#include "NKTime/NkChrono.h"
#include "HorlogeSon.h"
#include "Synthese.h"
#include "regles/Lame.h"

namespace balafon {
	namespace son {

		class SonBalafon {
			public:
				SonBalafon() = default;
				~SonBalafon();
				SonBalafon(const SonBalafon &) = delete;
				SonBalafon &operator=(const SonBalafon &) = delete;

				/// Ouvre la sortie audio (rapide). Faux si pas de son (le jeu continue, muet).
				bool Demarrer();
				void Arreter();

				/// Fabrique ce qui manque : lames, bruitages, métronome, et une musique d'au moins `dureeMusiqueMs`.
				/// Long (des centaines de ms) : fait pour le fil de travail. Tant qu'il n'est pas fini, le fil
				/// principal n'appelle AUCUNE autre méthode, et il a arrêté la musique avant (ArreterMusique).
				void Fabriquer(int64 dureeMusiqueMs);
				/// Vrai s'il faut rappeler Fabriquer() avant de lancer une musique de cette durée.
				bool AFabriquer(int64 dureeMusiqueMs) const noexcept;
				bool Actif() const noexcept { return mActif; }

				/// (Re)lance la musique depuis le début ; elle dure au moins `dureeMs`.
				void LancerMusique(int64 dureeMs);
				void ArreterMusique();

				/// Lance le métronome du calibrage À LA PLACE de la musique : même horloge, clic au temps 0,
				/// puis tous les CALIBRAGE_PERIODE_MS (regles/Calibrage.h).
				void LancerMetronome();

				/// Le temps du jeu en ms depuis le début de la musique (horloge du son, lissée).
				float64 TempsMs() noexcept;

				void JouerLame(int32 lame);
				void JouerBruitage(Bruitage b);

				/// Volumes [0, 1] et coupure (enregistrés dans la sauvegarde au S4).
				void ChangerVolumeMusique(float32 v) noexcept; ///< s'applique aussi à la musique en cours
				void ChangerVolumeEffets(float32 v) noexcept { mVolumeEffets = v; }
				void Couper(bool coupe) noexcept;
				bool EstCoupe() const noexcept { return mCoupe; }

				/// Ce que le moteur annonce (pour MESURES.md).
				float32 LatenceMs() const noexcept;

			private:
				bool Remplir(const NkVector<float32> &tampon, audio::AudioSample &sortie);
				void LancerPiste(audio::AudioSample &piste, float32 volume);
				void Liberer(audio::AudioSample &s);

				bool mActif = false;
				bool mCoupe = false;
				float32 mVolumeMusique = 0.6f;
				float32 mVolumeEffets = 0.9f;

				audio::AudioSample mLames[NB_LAMES];
				audio::AudioSample mBruitages[static_cast<int32>(Bruitage::Nombre)];
				audio::AudioSample mMusique;
				audio::AudioSample mMetronome;
				audio::AudioSample *mPiste = nullptr; ///< la piste en cours : mMusique ou mMetronome
				int64 mDureeMusiqueMs = 0;            ///< durée fabriquée (0 : rien encore)
				audio::AudioHandle mVoixMusique = audio::AUDIO_HANDLE_INVALID;

				HorlogeSon mHorloge;
				NkChrono mChrono;        ///< chronomètre local (lissage, et secours sans son)
				bool mMusiqueLancee = false;
		};

	} // namespace son
} // namespace balafon
