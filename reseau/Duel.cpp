// reseau/Duel.cpp — AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "Duel.h"
#include "regles/Lame.h"

namespace balafon {
	namespace reseau {

		const char *NomPhase(PhaseDuel p) noexcept {
			switch (p) {
				case PhaseDuel::Connexion:      return "connexion";
				case PhaseDuel::Composer:       return "composer";
				case PhaseDuel::AttendreScore:  return "attendre le score";
				case PhaseDuel::AttendrePhrase: return "attendre la phrase";
				case PhaseDuel::Ecouter:        return "ecouter";
				case PhaseDuel::Repondre:       return "repondre";
				case PhaseDuel::Fini:           return "fini";
			}
			return "?";
		}

		bool Duel::JePose(int32 manche) const noexcept {
			const bool hotePose = (manche % 2) == 0;
			return (mRole == RoleDuel::Hote) == hotePose;
		}

		void Duel::Commencer() noexcept {
			if (mPhase != PhaseDuel::Connexion) {
				return;
			}
			mManche = 0;
			mNbFrappes = 0;
			mPhase = JePose(0) ? PhaseDuel::Composer : PhaseDuel::AttendrePhrase;
		}

		bool Duel::NoterFrappe(int32 lame, int64 tempsMs, Message &aEnvoyer) noexcept {
			if (mPhase != PhaseDuel::Composer || !IndiceLameValide(lame)) {
				return false;
			}
			if (mNbFrappes == 0) {
				mDebutPhraseMs = tempsMs;
			}
			int64 rel = tempsMs - mDebutPhraseMs;
			rel = rel < 0 ? 0 : (rel > 65535 ? 65535 : rel);
			mFrappes[mNbFrappes].lame = lame;
			mFrappes[mNbFrappes].tempsMs = static_cast<int32>(rel);
			++mNbFrappes;
			if (mNbFrappes < PHRASE_NOTES) {
				return false;
			}
			aEnvoyer = Message{};
			aEnvoyer.type = TypeMessage::Phrase;
			aEnvoyer.manche = mManche;
			aEnvoyer.nbFrappes = mNbFrappes;
			for (int32 i = 0; i < mNbFrappes; ++i) {
				aEnvoyer.frappes[i] = mFrappes[i];
			}
			mPhase = PhaseDuel::AttendreScore;
			return true;
		}

		bool Duel::Recevoir(const Message &m) {
			if (m.manche != mManche) {
				return false; // message d'une autre manche : on l'ignore
			}
			if (m.type == TypeMessage::Phrase && mPhase == PhaseDuel::AttendrePhrase) {
				mPhraseRecue = Morceau("Phrase de l'autre");
				for (int32 i = 0; i < m.nbFrappes; ++i) {
					mPhraseRecue.Ajouter(PHRASE_DEBUT_MS + m.frappes[i].tempsMs, m.frappes[i].lame);
				}
				mEntendues = 0;
				mPhase = PhaseDuel::Ecouter;
				return true;
			}
			if (m.type == TypeMessage::Score && mPhase == PhaseDuel::AttendreScore) {
				mDernierScoreAutre = m.score;
				mTotalAutre += m.score;
				MancheSuivante();
				return true;
			}
			return false;
		}

		bool Duel::NoteAEntendre(int64 tempsMs, int32 &lame, int64 &retardMs) noexcept {
			if (mPhase != PhaseDuel::Ecouter || mEntendues >= mPhraseRecue.NombreDeNotes()) {
				return false;
			}
			const Note &n = mPhraseRecue.NoteA(mEntendues);
			const int64 due = n.tempsMs - PHRASE_DEBUT_MS + ECOUTE_DEBUT_MS;
			if (tempsMs < due) {
				return false;
			}
			lame = n.lame;
			retardMs = tempsMs - due;
			++mEntendues;
			return true;
		}

		bool Duel::TerminerEcoute(int64 tempsMs) noexcept {
			if (mPhase != PhaseDuel::Ecouter || mEntendues < mPhraseRecue.NombreDeNotes()) {
				return false;
			}
			if (tempsMs < mPhraseRecue.DureeMs() - PHRASE_DEBUT_MS + ECOUTE_DEBUT_MS + ECOUTE_FIN_MS) {
				return false;
			}
			mPhase = PhaseDuel::Repondre;
			return true;
		}

		void Duel::TerminerReponse(int32 score, int32 reussies, int32 total, Message &aEnvoyer) noexcept {
			aEnvoyer = Message{};
			if (mPhase != PhaseDuel::Repondre) {
				return;
			}
			aEnvoyer.type = TypeMessage::Score;
			aEnvoyer.manche = mManche;
			aEnvoyer.score = score;
			aEnvoyer.reussies = reussies;
			aEnvoyer.total = total;
			mMonTotal += score;
			MancheSuivante();
		}

		void Duel::MancheSuivante() noexcept {
			++mManche;
			mNbFrappes = 0;
			if (mManche >= DUEL_MANCHES) {
				mPhase = PhaseDuel::Fini;
				return;
			}
			mPhase = JePose(mManche) ? PhaseDuel::Composer : PhaseDuel::AttendrePhrase;
		}

	} // namespace reseau
} // namespace balafon
