// =============================================================================
// reseau/Messages.h — S3 : les messages du jeu à deux, en octets.
//
// Deux messages seulement, en question-réponse :
//   PHRASE : « voici ma phrase » — les frappes du joueur qui pose la question,
//            avec leurs temps RELATIFS (ms depuis la première frappe) ;
//   SCORE  : « voici comment j'ai rejoué ta phrase ».
// Les temps sont relatifs : le retard du réseau ne change rien à la phrase,
// l'autre la rejoue à son rythme, sur sa propre horloge.
//
// Format (petit-boutiste, sans libc) :
//   octet 0 : 'B'   octet 1 : version (1)   octet 2 : type   octet 3 : manche
//   PHRASE : octet 4 : n (1..PHRASE_MAX_NOTES), puis n x (lame u8, temps u16)
//   SCORE  : score i32, réussies u8, total u8
// Pur : aucun appel à NKNetwork (testé en console par tests/test_duel.cpp).
// AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"

namespace balafon {
	namespace reseau {

		using namespace nkentseu;

		constexpr uint8 MESSAGE_MAGIE = 'B';
		constexpr uint8 MESSAGE_VERSION = 1;
		constexpr int32 PHRASE_MAX_NOTES = 16;
		constexpr int32 MESSAGE_TAILLE_MAX = 5 + PHRASE_MAX_NOTES * 3;

		enum class TypeMessage : uint8 {
			Aucun = 0,
			Phrase = 1,
			Score = 2
		};

		struct FrappePhrase {
			int32 lame = 0;
			int32 tempsMs = 0; ///< depuis la première frappe de la phrase (0 à 65 535)
		};

		struct Message {
			TypeMessage type = TypeMessage::Aucun;
			int32 manche = 0;
			// PHRASE
			int32 nbFrappes = 0;
			FrappePhrase frappes[PHRASE_MAX_NOTES];
			// SCORE
			int32 score = 0;
			int32 reussies = 0;
			int32 total = 0;
		};

		/// Écrit le message dans `octets` (MESSAGE_TAILLE_MAX au moins). Rend la taille, 0 si le message est invalide.
		uint32 Encoder(const Message &m, uint8 *octets, uint32 capacite) noexcept;

		/// Lit un message. Faux si les octets ne forment pas un message valide (magie, version, tailles, bornes).
		bool Decoder(const uint8 *octets, uint32 taille, Message &m) noexcept;

	} // namespace reseau
} // namespace balafon
