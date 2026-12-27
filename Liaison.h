// =============================================================================
// reseau/Liaison.h — S3 : le réseau local, avec NKNetwork.
//
//   Liaison l;
//   l.Accueillir(7777);                 // l'un accueille la partie...
//   l.Rejoindre("192.168.1.20", 7777);  // ...l'autre la rejoint
//   if (l.EstReliee()) l.Envoyer(message);
//   NkVector<Message> recus; l.Relever(recus);
//
// UDP fiable et ordonné (NkConnectionManager, qui a son propre fil de travail).
// Les octets passent par reseau/Messages.h ; un paquet invalide est compté et jeté.
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "Messages.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKCore/NkAtomic.h"
#include "NKNetwork/Protocol/NkConnection.h"

namespace balafon {
	namespace reseau {

		constexpr uint16 PORT_PAR_DEFAUT = 7777;

		class Liaison {
			public:
				Liaison() = default;
				~Liaison();
				Liaison(const Liaison &) = delete;
				Liaison &operator=(const Liaison &) = delete;

				bool Accueillir(uint16 port);
				bool Rejoindre(const char *hote, uint16 port);
				void Fermer();

				bool EstHote() const noexcept { return mHote; }
				bool EstOuverte() const noexcept { return mOuverte; }
				/// L'autre joueur est là.
				bool EstReliee() const noexcept;

				bool Envoyer(const Message &m);
				/// Ajoute à `sortie` les messages arrivés depuis le dernier appel.
				void Relever(NkVector<Message> &sortie);

				// Pour MESURES.md.
				uint64 OctetsEnvoyes() const noexcept { return mOctetsEnvoyes; }
				uint64 OctetsRecus() const noexcept { return mOctetsRecus; }
				uint32 MessagesEnvoyes() const noexcept { return mMessagesEnvoyes; }
				uint32 MessagesRecus() const noexcept { return mMessagesRecus; }
				uint32 PaquetsRejetes() const noexcept { return mRejetes; }
				/// Aller-retour mesuré par NKNetwork (ms), 0 si inconnu.
				float32 AllerRetourMs() const noexcept;

			private:
				void BrancherRappels();

				net::NkConnectionManager mReseau;
				NkAtomic<uint64> mPairAutre; ///< identifiant de l'autre (écrit par le fil réseau)
				bool mOuverte = false;
				bool mHote = false;
				uint64 mOctetsEnvoyes = 0;
				uint64 mOctetsRecus = 0;
				uint32 mMessagesEnvoyes = 0;
				uint32 mMessagesRecus = 0;
				uint32 mRejetes = 0;
				NkVector<net::NkReceiveMsg> mTampon;
		};

	} // namespace reseau
} // namespace balafon
