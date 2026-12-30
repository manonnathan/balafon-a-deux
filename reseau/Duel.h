// =============================================================================
// reseau/Duel.h — S3 : le déroulé d'une partie à deux, en question-réponse.
//
// DUEL_MANCHES manches. À chaque manche, l'un POSE (il joue librement une phrase
// de PHRASE_NOTES frappes), l'autre RÉPOND (il rejoue la phrase, jugée par sa
// propre Partie, sur sa propre horloge). L'hôte pose aux manches paires.
//
//   celui qui pose  : Composer -> (PHRASE envoyée) -> AttendreScore -> (SCORE reçu) -> manche suivante
//   celui qui répond: AttendrePhrase -> (PHRASE reçue) -> Ecouter -> Repondre -> (SCORE envoyé) -> manche suivante
//
// S5 : Ecouter = la phrase de l'autre est REJOUÉE ici, à son rythme, avant la réponse. Elle arrive
// entière, avec ses temps relatifs : chaque note est jouée selon l'horloge locale, donc le retard
// du réseau et ses variations décalent le début de la phrase, jamais les écarts entre les notes.
//
// Le Duel ne connaît ni le réseau ni l'horloge : il reçoit des frappes horodatées
// et des Messages, et rend les Messages à envoyer. Deux Duel reliés à la main
// jouent donc une partie complète en console (tests/test_duel.cpp).
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "Messages.h"
#include "regles/Morceau.h"

namespace balafon {
	namespace reseau {

		constexpr int32 DUEL_MANCHES = 4;    ///< 2 questions chacun
		constexpr int32 PHRASE_NOTES = 6;    ///< frappes par phrase
		constexpr int64 PHRASE_DEBUT_MS = 2000; ///< avance avant la 1re note de la réponse (le temps de la voir venir)
		constexpr int64 ECOUTE_DEBUT_MS = 1000; ///< silence avant la phrase rejouée (2 temps à 120 bpm)
		constexpr int64 ECOUTE_FIN_MS = 700;    ///< après la dernière note : on la laisse sonner

		enum class RoleDuel : uint8 { Hote, Invite };

		enum class PhaseDuel : uint8 {
			Connexion,      ///< pas encore relié à l'autre
			Composer,       ///< je pose : je joue ma phrase
			AttendreScore,  ///< ma phrase est partie : l'autre la rejoue
			AttendrePhrase, ///< l'autre compose
			Ecouter,        ///< la phrase de l'autre est rejouée, à son rythme
			Repondre,       ///< je rejoue la phrase de l'autre
			Fini
		};

		const char *NomPhase(PhaseDuel p) noexcept;

		class Duel {
			public:
				explicit Duel(RoleDuel role) : mRole(role) {}

				/// La liaison est établie : la première manche commence.
				void Commencer() noexcept;

				/// Je pose : une frappe à l'instant `tempsMs` (n'importe quelle horloge croissante).
				/// Rend vrai quand la phrase est complète : `aEnvoyer` contient alors le message PHRASE.
				bool NoterFrappe(int32 lame, int64 tempsMs, Message &aEnvoyer) noexcept;

				/// Un message de l'autre. Faux s'il n'est pas attendu maintenant (il est ignoré).
				bool Recevoir(const Message &m);

				/// Je réponds : la phrase à rejouer, en morceau (première note à PHRASE_DEBUT_MS).
				const Morceau &PhraseARejouer() const noexcept { return mPhraseRecue; }

				/// J'écoute : rend la prochaine note due à `tempsMs` (ms depuis le début de l'écoute), une par
				/// appel ; faux s'il n'y en a pas encore. `retardMs` : de combien on la joue trop tard (une image au plus).
				bool NoteAEntendre(int64 tempsMs, int32 &lame, int64 &retardMs) noexcept;
				/// J'écoute : vrai (une fois) quand la phrase a fini de sonner ; c'est alors à moi de répondre.
				bool TerminerEcoute(int64 tempsMs) noexcept;

				/// Je réponds : ma Partie est finie ; `aEnvoyer` contient le message SCORE.
				void TerminerReponse(int32 score, int32 reussies, int32 total, Message &aEnvoyer) noexcept;

				RoleDuel Role() const noexcept { return mRole; }
				PhaseDuel Phase() const noexcept { return mPhase; }
				int32 Manche() const noexcept { return mManche; }
				int32 FrappesComposees() const noexcept { return mNbFrappes; }
				bool JePose(int32 manche) const noexcept;

				int32 MonTotal() const noexcept { return mMonTotal; }     ///< mes points en répondant
				int32 TotalAutre() const noexcept { return mTotalAutre; } ///< ses points en répondant
				int32 DernierScoreAutre() const noexcept { return mDernierScoreAutre; }

			private:
				void MancheSuivante() noexcept;

				RoleDuel mRole;
				PhaseDuel mPhase = PhaseDuel::Connexion;
				int32 mManche = 0;

				// Composition en cours.
				FrappePhrase mFrappes[PHRASE_MAX_NOTES];
				int32 mNbFrappes = 0;
				int64 mDebutPhraseMs = 0;

				Morceau mPhraseRecue;
				usize mEntendues = 0; ///< notes de mPhraseRecue déjà rejouées pendant l'écoute
				int32 mMonTotal = 0;
				int32 mTotalAutre = 0;
				int32 mDernierScoreAutre = 0;
		};

	} // namespace reseau
} // namespace balafon
