// reseau/Messages.cpp — AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "Messages.h"
#include "regles/Lame.h"

namespace balafon {
	namespace reseau {

		uint32 Encoder(const Message &m, uint8 *o, uint32 capacite) noexcept {
			if (o == nullptr || capacite < static_cast<uint32>(MESSAGE_TAILLE_MAX) || m.manche < 0 || m.manche > 255) {
				return 0;
			}
			o[0] = MESSAGE_MAGIE;
			o[1] = MESSAGE_VERSION;
			o[2] = static_cast<uint8>(m.type);
			o[3] = static_cast<uint8>(m.manche);
			if (m.type == TypeMessage::Phrase) {
				if (m.nbFrappes < 1 || m.nbFrappes > PHRASE_MAX_NOTES) {
					return 0;
				}
				o[4] = static_cast<uint8>(m.nbFrappes);
				uint32 i = 5;
				for (int32 k = 0; k < m.nbFrappes; ++k) {
					const FrappePhrase &f = m.frappes[k];
					if (!IndiceLameValide(f.lame) || f.tempsMs < 0 || f.tempsMs > 65535) {
						return 0;
					}
					o[i++] = static_cast<uint8>(f.lame);
					o[i++] = static_cast<uint8>(f.tempsMs & 0xFF);
					o[i++] = static_cast<uint8>((f.tempsMs >> 8) & 0xFF);
				}
				return i;
			}
			if (m.type == TypeMessage::Score) {
				if (m.reussies < 0 || m.reussies > 255 || m.total < 0 || m.total > 255) {
					return 0;
				}
				const uint32 s = static_cast<uint32>(m.score);
				o[4] = static_cast<uint8>(s & 0xFF);
				o[5] = static_cast<uint8>((s >> 8) & 0xFF);
				o[6] = static_cast<uint8>((s >> 16) & 0xFF);
				o[7] = static_cast<uint8>((s >> 24) & 0xFF);
				o[8] = static_cast<uint8>(m.reussies);
				o[9] = static_cast<uint8>(m.total);
				return 10;
			}
			return 0;
		}

		bool Decoder(const uint8 *o, uint32 taille, Message &m) noexcept {
			m = Message{};
			if (o == nullptr || taille < 4 || o[0] != MESSAGE_MAGIE || o[1] != MESSAGE_VERSION) {
				return false;
			}
			m.manche = o[3];
			if (o[2] == static_cast<uint8>(TypeMessage::Phrase)) {
				if (taille < 5) {
					return false;
				}
				const int32 n = o[4];
				if (n < 1 || n > PHRASE_MAX_NOTES || taille != static_cast<uint32>(5 + n * 3)) {
					return false;
				}
				m.type = TypeMessage::Phrase;
				m.nbFrappes = n;
				for (int32 k = 0; k < n; ++k) {
					const uint8 *p = o + 5 + k * 3;
					m.frappes[k].lame = p[0];
					m.frappes[k].tempsMs = static_cast<int32>(p[1]) | (static_cast<int32>(p[2]) << 8);
					if (!IndiceLameValide(m.frappes[k].lame)) {
						m = Message{};
						return false;
					}
				}
				return true;
			}
			if (o[2] == static_cast<uint8>(TypeMessage::Score)) {
				if (taille != 10) {
					return false;
				}
				m.type = TypeMessage::Score;
				const uint32 s = static_cast<uint32>(o[4]) | (static_cast<uint32>(o[5]) << 8) |
								 (static_cast<uint32>(o[6]) << 16) | (static_cast<uint32>(o[7]) << 24);
				m.score = static_cast<int32>(s);
				m.reussies = o[8];
				m.total = o[9];
				return m.reussies <= m.total;
			}
			return false;
		}

	} // namespace reseau
} // namespace balafon
