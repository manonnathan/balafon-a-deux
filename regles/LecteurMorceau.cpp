// regles/LecteurMorceau.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — avec l'aide de Claude (voir CREDITS.md)
#include "LecteurMorceau.h"
#include "Lame.h"
#include "NKFileSystem/NkFile.h"

namespace balafon {

	namespace {

		bool EstBlanc(char c) noexcept { return c == ' ' || c == '\t' || c == '\r'; }

		/// Saute les blancs ; rend la position du premier caractère non blanc.
		const char *SauterBlancs(const char *p, const char *fin) noexcept {
			while (p < fin && EstBlanc(*p)) {
				++p;
			}
			return p;
		}

		/// Lit un entier positif ; rend faux si le champ n'est pas fait que de chiffres.
		bool LireEntier(const char *&p, const char *fin, int64 &valeur) noexcept {
			const char *debut = p;
			valeur = 0;
			while (p < fin && *p >= '0' && *p <= '9') {
				valeur = valeur * 10 + (*p - '0');
				if (valeur > 1000000000000LL) { // garde-fou : plus de 30 ans de morceau
					return false;
				}
				++p;
			}
			// Le champ doit finir sur un blanc ou la fin de ligne (« 12a » est refusé).
			return p != debut && (p == fin || EstBlanc(*p));
		}

		bool CommencePar(const char *p, const char *fin, const char *mot) noexcept {
			while (*mot != '\0') {
				if (p >= fin || *p != *mot) {
					return false;
				}
				++p;
				++mot;
			}
			return p == fin || EstBlanc(*p);
		}

		/// Lit une ligne [p, fin[. Rend Aucune si c'est une note, un titre, un commentaire ou une ligne vide.
		ErreurLecture LireLigne(const char *p, const char *fin, Morceau &morceau, bool &noteAjoutee) {
			noteAjoutee = false;
			p = SauterBlancs(p, fin);
			if (p == fin || *p == '#') {
				return ErreurLecture::Aucune;
			}
			if (CommencePar(p, fin, "titre")) {
				p = SauterBlancs(p + 5, fin);
				const char *f = fin;
				while (f > p && EstBlanc(f[-1])) {
					--f;
				}
				NkString titre;
				for (const char *c = p; c < f; ++c) {
					titre += *c;
				}
				morceau.ChangerTitre(titre.CStr());
				return ErreurLecture::Aucune;
			}

			int64 temps = 0;
			int64 lame = 0;
			if (*p < '0' || *p > '9') {
				return ErreurLecture::NombreInvalide;
			}
			if (!LireEntier(p, fin, temps)) {
				return ErreurLecture::NombreInvalide;
			}
			p = SauterBlancs(p, fin);
			if (p == fin || *p == '#') {
				return ErreurLecture::ChampManquant;
			}
			if (!LireEntier(p, fin, lame)) {
				return ErreurLecture::NombreInvalide;
			}
			if (!IndiceLameValide(static_cast<int32>(lame)) || lame >= NB_LAMES) {
				return ErreurLecture::LameHorsBalafon;
			}
			p = SauterBlancs(p, fin);
			if (p != fin && *p != '#') {
				return ErreurLecture::TropDeChamps;
			}
			morceau.Ajouter(temps, static_cast<int32>(lame));
			noteAjoutee = true;
			return ErreurLecture::Aucune;
		}

	} // namespace

	const char *NomErreur(ErreurLecture e) noexcept {
		switch (e) {
			case ErreurLecture::Aucune:             return "aucune";
			case ErreurLecture::FichierIntrouvable: return "fichier introuvable ou vide";
			case ErreurLecture::ChampManquant:      return "il manque la lame";
			case ErreurLecture::NombreInvalide:     return "nombre invalide";
			case ErreurLecture::LameHorsBalafon:    return "lame hors du balafon";
			case ErreurLecture::TropDeChamps:       return "trop de champs sur la ligne";
			case ErreurLecture::MorceauVide:        return "aucune note";
		}
		return "?";
	}

	ResultatLecture LireMorceau(const char *texte, Morceau &morceau) {
		ResultatLecture r;
		morceau.Vider();
		if (texte == nullptr) {
			r.erreur = ErreurLecture::MorceauVide;
			return r;
		}
		const char *p = texte;
		int32 numero = 0;
		while (*p != '\0') {
			const char *fin = p;
			while (*fin != '\0' && *fin != '\n') {
				++fin;
			}
			++numero;
			bool ajoutee = false;
			const ErreurLecture e = LireLigne(p, fin, morceau, ajoutee);
			if (e != ErreurLecture::Aucune) {
				r.erreur = e;
				r.ligne = numero;
				return r;
			}
			if (ajoutee) {
				++r.notesLues;
			}
			p = (*fin == '\n') ? fin + 1 : fin;
		}
		if (r.notesLues == 0) {
			r.erreur = ErreurLecture::MorceauVide;
		}
		return r;
	}

	ResultatLecture ChargerMorceau(const char *chemin, Morceau &morceau) {
		const NkString texte = NkFile::ReadAllText(chemin);
		if (texte.Empty()) {
			morceau.Vider();
			ResultatLecture r;
			r.erreur = ErreurLecture::FichierIntrouvable;
			return r;
		}
		return LireMorceau(texte.CStr(), morceau);
	}

} // namespace balafon
