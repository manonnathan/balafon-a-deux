// son/SonBalafon.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#include "SonBalafon.h"
#include "NKLogger/NkLog.h"
#include "regles/Calibrage.h"

namespace balafon {
	namespace son {

		using namespace nkentseu::audio;

		SonBalafon::~SonBalafon() {
			Arreter();
		}

		bool SonBalafon::Remplir(const NkVector<float32> &tampon, AudioSample &sortie) {
			if (tampon.Size() == 0) {
				return false;
			}
			// Le générateur du moteur alloue le tampon avec le bon allocateur ; amplitude 0 = silence,
			// qu'on remplit ensuite avec notre son (copié sur chaque canal).
			const float32 duree = static_cast<float32>(tampon.Size()) / static_cast<float32>(FREQUENCE_ECHANTILLONNAGE);
			sortie = AudioGenerator::GenerateTone(440.f, duree, WaveformType::SINE, FREQUENCE_ECHANTILLONNAGE, 0.f);
			if (!sortie.IsValid()) {
				return false;
			}
			const usize n = sortie.frameCount < tampon.Size() ? sortie.frameCount : tampon.Size();
			const usize canaux = static_cast<usize>(sortie.channels);
			for (usize f = 0; f < sortie.frameCount; ++f) {
				const float32 v = f < n ? tampon[f] : 0.f;
				for (usize c = 0; c < canaux; ++c) {
					sortie.data[f * canaux + c] = v;
				}
			}
			return true;
		}

		void SonBalafon::Liberer(AudioSample &s) {
			if (s.IsValid()) {
				AudioLoader::Free(s);
			}
			s = AudioSample{};
		}

		bool SonBalafon::Demarrer() {
			if (mActif) {
				return true;
			}
			(void)mChrono.Reset();
			AudioEngine &moteur = AudioEngine::Instance();
			if (!moteur.IsInitialized() && !moteur.Initialize(AudioEngineConfig{})) {
				logger.Warn("[son] pas de sortie audio : le jeu continue sans son");
				return false;
			}
			mActif = true;
			logger.Info("[son] {0} : {1} Hz, tampon {2}, latence annoncee {3} ms", moteur.GetBackendName(),
						moteur.GetSampleRate(), moteur.GetBufferSize(), moteur.GetLatencyMs());
			return true;
		}

		bool SonBalafon::AFabriquer(int64 dureeMusiqueMs) const noexcept {
			return mActif && (mDureeMusiqueMs == 0 || dureeMusiqueMs > mDureeMusiqueMs);
		}

		void SonBalafon::Fabriquer(int64 dureeMusiqueMs) {
			if (!AFabriquer(dureeMusiqueMs)) {
				return;
			}
			NkVector<float32> tampon;
			if (mDureeMusiqueMs == 0) { // la première fois : tout sauf la musique
				for (int32 i = 0; i < NB_LAMES; ++i) {
					SynthetiserLame(i, tampon);
					Remplir(tampon, mLames[i]);
				}
				for (int32 i = 0; i < static_cast<int32>(Bruitage::Nombre); ++i) {
					SynthetiserBruitage(static_cast<Bruitage>(i), tampon);
					Remplir(tampon, mBruitages[i]);
				}
				SynthetiserMetronome(30000, CALIBRAGE_PERIODE_MS, tampon);
				Remplir(tampon, mMetronome);
			}
			const int64 duree = dureeMusiqueMs > 40000 ? dureeMusiqueMs : 40000;
			SynthetiserMusique(duree, tampon);
			Liberer(mMusique);
			Remplir(tampon, mMusique);
			mDureeMusiqueMs = duree;
		}

		void SonBalafon::Arreter() {
			if (!mActif) {
				return;
			}
			ArreterMusique();
			AudioEngine::Instance().StopAll();
			for (int32 i = 0; i < NB_LAMES; ++i) {
				Liberer(mLames[i]);
			}
			for (int32 i = 0; i < static_cast<int32>(Bruitage::Nombre); ++i) {
				Liberer(mBruitages[i]);
			}
			Liberer(mMusique);
			Liberer(mMetronome);
			mPiste = nullptr;
			mDureeMusiqueMs = 0;
			AudioEngine::Instance().Shutdown();
			mActif = false;
		}

		void SonBalafon::LancerPiste(AudioSample &piste, float32 volume) {
			mHorloge.Remettre();
			(void)mChrono.Reset();
			mMusiqueLancee = true;
			if (!mActif) {
				return;
			}
			if (mVoixMusique.IsValid()) {
				AudioEngine::Instance().Stop(mVoixMusique);
			}
			mVoixMusique = AUDIO_HANDLE_INVALID;
			if (!piste.IsValid()) {
				return; // pas fabriquée : le chronomètre prend le relais
			}
			mPiste = &piste;
			VoiceParams p;
			p.volume = mCoupe ? 0.f : volume;
			p.bus = "Music";
			mVoixMusique = AudioEngine::Instance().Play(piste, p);
		}

		void SonBalafon::LancerMusique(int64 dureeMs) {
			if (AFabriquer(dureeMs)) { // ne devrait pas arriver : le jeu passe par l'écran de chargement
				logger.Warn("[son] musique de {0} ms fabriquee sur le fil principal", dureeMs);
				ArreterMusique();
				Fabriquer(dureeMs);
			}
			LancerPiste(mMusique, mVolumeMusique);
		}

		void SonBalafon::LancerMetronome() {
			LancerPiste(mMetronome, 1.f);
		}

		void SonBalafon::ArreterMusique() {
			if (mActif && mVoixMusique.IsValid()) {
				AudioEngine::Instance().Stop(mVoixMusique);
			}
			mVoixMusique = AUDIO_HANDLE_INVALID;
			mMusiqueLancee = false;
		}

		float64 SonBalafon::TempsMs() noexcept {
			const float64 chrono = mChrono.Elapsed().milliseconds;
			if (!mMusiqueLancee) {
				return 0.0;
			}
			if (!mActif || !mVoixMusique.IsValid()) {
				return chrono; // sans son : le chronomètre
			}
			AudioEngine &moteur = AudioEngine::Instance();
			if (!moteur.IsPlaying(mVoixMusique)) {
				// La musique est finie (elle dure plus que le morceau) : le temps reste à sa fin.
				return mHorloge.Lire(static_cast<float64>(mPiste->GetDuration()) * 1000.0, chrono);
			}
			const float64 position = static_cast<float64>(moteur.GetPlaybackPosition(mVoixMusique)) * 1000.0;
			return mHorloge.Lire(position, chrono);
		}

		void SonBalafon::JouerLame(int32 lame) {
			if (!mActif || mCoupe || !IndiceLameValide(lame)) {
				return;
			}
			VoiceParams p;
			p.volume = mVolumeEffets;
			p.pan = (static_cast<float32>(lame) / static_cast<float32>(NB_LAMES - 1)) * 0.8f - 0.4f; // grave à gauche
			p.priority = 200;
			AudioEngine::Instance().Play(mLames[lame], p);
		}

		void SonBalafon::JouerBruitage(Bruitage b) {
			const int32 i = static_cast<int32>(b);
			if (!mActif || mCoupe || i < 0 || i >= static_cast<int32>(Bruitage::Nombre)) {
				return;
			}
			VoiceParams p;
			p.volume = mVolumeEffets * 0.7f;
			p.bus = "UI";
			AudioEngine::Instance().Play(mBruitages[i], p);
		}

		void SonBalafon::ChangerVolumeMusique(float32 v) noexcept {
			mVolumeMusique = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
			if (mActif && !mCoupe && mVoixMusique.IsValid()) {
				AudioEngine::Instance().SetVolume(mVoixMusique, mVolumeMusique);
			}
		}

		void SonBalafon::Couper(bool coupe) noexcept {
			mCoupe = coupe;
			if (mActif && mVoixMusique.IsValid()) {
				AudioEngine::Instance().SetVolume(mVoixMusique, coupe ? 0.f : mVolumeMusique);
			}
		}

		float32 SonBalafon::LatenceMs() const noexcept {
			return mActif ? AudioEngine::Instance().GetLatencyMs() : 0.f;
		}

	} // namespace son
} // namespace balafon
