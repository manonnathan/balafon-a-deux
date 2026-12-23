// =============================================================================
// regles/Morceau.h — un morceau : un titre et ses notes, rangées par temps.
// Rempli par le lecteur (regles/LecteurMorceau.h) ou à la main (tests).
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "Note.h"

namespace balafon {

	class Morceau {
		public:
			Morceau() = default;
			explicit Morceau(const char *titre) : mTitre(titre) {}

			/// Ajoute une note en gardant la liste rangée par temps (à temps égal,
			/// l'ordre d'arrivée est gardé). Refuse une lame hors du balafon ou un
			/// temps négatif : rend faux.
			bool Ajouter(int64 tempsMs, int32 lame);

			/// Retire la note d'indice i (S4, éditeur) ; les autres gardent leur ordre. Faux si i est hors du morceau.
			bool Retirer(usize i);

			usize NombreDeNotes() const noexcept { return mNotes.Size(); }
			const Note &NoteA(usize i) const { return mNotes[i]; }
			Note &NoteA(usize i) { return mNotes[i]; }

			/// Instant de la dernière note (0 si le morceau est vide).
			int64 DureeMs() const noexcept;

			/// Nombre de notes dont l'instant tombe dans [debutMs, finMs[ :
			/// ce qu'une étape de jeu « voit passer » entre deux images.
			usize NotesEntre(int64 debutMs, int64 finMs) const noexcept;

			/// Indice de la première note encore à venir, ou NombreDeNotes() s'il n'y en a plus.
			usize PremiereAVenir() const noexcept;

			/// Nombre de notes dans un état donné.
			usize Compter(EtatNote etat) const noexcept;

			const NkString &Titre() const noexcept { return mTitre; }
			void ChangerTitre(const char *titre) { mTitre = titre; }

			/// Remet toutes les notes à « à venir » (rejouer le morceau).
			void Rembobiner() noexcept;

			/// Retire toutes les notes (le titre reste).
			void Vider() { mNotes.Clear(); }

		private:
			NkString mTitre;
			NkVector<Note> mNotes;
	};

} // namespace balafon
