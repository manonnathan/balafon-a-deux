// reseau/Liaison.cpp — AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "Liaison.h"
#include "NKLogger/NkLog.h"
#include "NKNetwork/Transport/NkSocket.h"

namespace balafon {
	namespace reseau {

		using namespace nkentseu::net;

		namespace {
			bool PlateformePrete() {
				static bool pret = NkSocket::PlatformInit() == NkNetResult::NK_NET_OK;
				return pret;
			}
		} // namespace

		void Liaison::BrancherRappels() {
			mPairAutre.Store(0);
			// Appelés depuis le fil de travail de NKNetwork : on n'y fait qu'écrire un entier atomique.
			mReseau.onPeerConnected = [this](NkPeerId p) { mPairAutre.Store(p.value); };
			mReseau.onPeerDisconnected = [this](NkPeerId, const char *) { mPairAutre.Store(0); };
		}

		Liaison::~Liaison() {
			Fermer();
		}

		bool Liaison::Accueillir(uint16 port) {
			Fermer();
			if (!PlateformePrete()) {
				logger.Error("[reseau] initialisation des sockets impossible");
				return false;
			}
			BrancherRappels();
			const NkNetResult r = mReseau.StartServer(port, 1);
			if (r != NkNetResult::NK_NET_OK) {
				logger.Error("[reseau] impossible d'accueillir sur le port {0} : {1}", port, NkNetResultStr(r));
				return false;
			}
			mOuverte = true;
			mHote = true;
			logger.Info("[reseau] j'accueille la partie sur le port {0}", port);
			return true;
		}

		bool Liaison::Rejoindre(const char *hote, uint16 port) {
			Fermer();
			if (!PlateformePrete()) {
				logger.Error("[reseau] initialisation des sockets impossible");
				return false;
			}
			const NkAddress adresse(hote, port);
			if (!adresse.IsValid()) {
				logger.Error("[reseau] adresse invalide : {0}:{1}", hote, port);
				return false;
			}
			BrancherRappels();
			const NkNetResult r = mReseau.Connect(adresse);
			if (r != NkNetResult::NK_NET_OK) {
				logger.Error("[reseau] impossible de rejoindre {0}:{1} : {2}", hote, port, NkNetResultStr(r));
				return false;
			}
			mOuverte = true;
			mHote = false;
			logger.Info("[reseau] je rejoins {0}:{1}", hote, port);
			return true;
		}

		void Liaison::Fermer() {
			if (mOuverte) {
				mReseau.DisconnectAll("fin de partie");
				mReseau.Shutdown();
				logger.Info("[reseau] ferme : {0} messages ({1} octets) envoyes, {2} messages ({3} octets) recus, {4} rejetes",
							mMessagesEnvoyes, mOctetsEnvoyes, mMessagesRecus, mOctetsRecus, mRejetes);
			}
			mOuverte = false;
		}

		bool Liaison::EstReliee() const noexcept {
			return mOuverte && mReseau.ConnectedPeerCount() > 0;
		}

		bool Liaison::Envoyer(const Message &m) {
			if (!EstReliee()) {
				return false;
			}
			uint8 octets[MESSAGE_TAILLE_MAX];
			const uint32 n = Encoder(m, octets, sizeof(octets));
			if (n == 0) {
				return false;
			}
			// Un seul autre joueur : Broadcast l'atteint, qu'on soit hôte ou invité.
			const NkNetResult r = mReseau.Broadcast(octets, n, NkNetChannel::NK_NET_CHANNEL_RELIABLE_ORDERED);
			if (r != NkNetResult::NK_NET_OK) {
				logger.Warn("[reseau] envoi impossible : {0}", NkNetResultStr(r));
				return false;
			}
			++mMessagesEnvoyes;
			mOctetsEnvoyes += n;
			return true;
		}

		void Liaison::Relever(NkVector<Message> &sortie) {
			if (!mOuverte) {
				return;
			}
			mTampon.Clear();
			mReseau.DrainAll(mTampon);
			for (usize i = 0; i < mTampon.Size(); ++i) {
				Message m;
				if (Decoder(mTampon[i].data, mTampon[i].size, m)) {
					++mMessagesRecus;
					mOctetsRecus += mTampon[i].size;
					sortie.PushBack(m);
				} else {
					++mRejetes;
				}
			}
		}

		float32 Liaison::AllerRetourMs() const noexcept {
			if (!mOuverte) {
				return 0.f;
			}
			NkPeerId p;
			p.value = mPairAutre.Load();
			NkConnectionStats st;
			if (p.IsValid() && mReseau.GetConnectionStats(p, st)) {
				return st.rttMs;
			}
			return 0.f;
		}

	} // namespace reseau
} // namespace balafon
