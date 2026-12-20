// regles/Sauvegarde.cpp — AUTEUR : ASSAKO MANON KARIM NATHAN (A) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "Sauvegarde.h"
#include "NKContainers/String/NkFormat.h"
#include "NKFileSystem/NkFile.h"

namespace balafon {

	// ── Petits outils de lecture ─────────────────────────────────────────────

	namespace {

		bool EstBlanc(char c) noexcept { return c == ' ' || c == '\t' || c == '\r'; }

		void SauterBlancs(const char *&p, const char *fin) noexcept {
			while (p < fin && EstBlanc(*p)) {
				++p;
			}
		}

		/// Un mot (jusqu'au prochain blanc).
		bool LireMot(const char *&p, const char *fin, const char *&mot, usize &taille) noexcept {
			SauterBlancs(p, fin);
			mot = p;
			while (p < fin && !EstBlanc(*p)) {
				++p;
			}
			taille = static_cast<usize>(p - mot);
			return taille > 0;
		}

		bool MotEgal(const char *mot, usize taille, const char *attendu) noexcept {
			usize i = 0;
			for (; i < taille; ++i) {
				if (attendu[i] == '\0' || attendu[i] != mot[i]) {
					return false;
				}
			}
			return attendu[i] == '\0';
		}

		bool LireEntier(const char *&p, const char *fin, int64 &v) noexcept {
			SauterBlancs(p, fin);
			bool negatif = false;
			if (p < fin && (*p == '-' || *p == '+')) {
				negatif = *p == '-';
				++p;
			}
			if (p >= fin || *p < '0' || *p > '9') {
				return false;
			}
			int64 n = 0;
			while (p < fin && *p >= '0' && *p <= '9') {
				if (n > 100000000000LL) {
					return false; // bien trop grand pour ce fichier
				}
				n = n * 10 + (*p - '0');
				++p;
			}
			v = negatif ? -n : n;
			return p >= fin || EstBlanc(*p);
		}

		bool LireHexa(const char *&p, const char *fin, uint64 &v, int32 chiffresMax) noexcept {
			SauterBlancs(p, fin);
			uint64 n = 0;
			int32 chiffres = 0;
			while (p < fin && !EstBlanc(*p)) {
				const char c = *p;
				uint64 d;
				if (c >= '0' && c <= '9') {
					d = static_cast<uint64>(c - '0');
				} else if (c >= 'a' && c <= 'f') {
					d = static_cast<uint64>(c - 'a' + 10);
				} else if (c >= 'A' && c <= 'F') {
					d = static_cast<uint64>(c - 'A' + 10);
				} else {
					return false;
				}
				if (++chiffres > chiffresMax) {
					return false;
				}
				n = (n << 4) | d;
				++p;
			}
			v = n;
			return chiffres > 0;
		}

		/// Le reste de la ligne, sans les blancs de fin (un chemin peut contenir des espaces).
		bool LireReste(const char *&p, const char *fin, NkString &sortie) {
			SauterBlancs(p, fin);
			const char *f = fin;
			while (f > p && EstBlanc(f[-1])) {
				--f;
			}
			if (f == p) {
				return false;
			}
			sortie = NkString(p, static_cast<usize>(f - p));
			p = fin;
			return true;
		}

		bool FinDeLigne(const char *&p, const char *fin) noexcept {
			SauterBlancs(p, fin);
			return p >= fin;
		}

		NkString Hexa8(uint32 v) {
			return NkPrintf("%08x", static_cast<unsigned int>(v));
		}

		NkString Hexa16(uint64 v) {
			return NkPrintf("%08x%08x", static_cast<unsigned int>(v >> 32), static_cast<unsigned int>(v & 0xffffffffu));
		}

	} // namespace

	// ── Somme de contrôle ───────────────────────────────────────────────────

	uint32 SommeControle(const char *debut, usize taille) noexcept {
		uint32 h = 2166136261u;
		for (usize i = 0; i < taille; ++i) {
			h ^= static_cast<uint8>(debut[i]);
			h *= 16777619u;
		}
		return h;
	}

	// ── Meilleurs scores ────────────────────────────────────────────────────

	int32 Sauvegarde::MeilleurPour(const char *morceau) const noexcept {
		for (usize i = 0; i < meilleurs.Size(); ++i) {
			if (meilleurs[i].morceau == morceau) {
				return meilleurs[i].score;
			}
		}
		return 0;
	}

	bool Sauvegarde::NoterScore(const char *morceau, int32 score) {
		for (usize i = 0; i < meilleurs.Size(); ++i) {
			if (meilleurs[i].morceau == morceau) {
				if (score > meilleurs[i].score) {
					meilleurs[i].score = score;
					return true;
				}
				return false;
			}
		}
		if (score <= 0) {
			return false;
		}
		MeilleurScore m;
		m.morceau = morceau;
		m.score = score;
		meilleurs.PushBack(m);
		return true;
	}

	// ── Écriture ────────────────────────────────────────────────────────────

	NkString EcrireSauvegarde(const Sauvegarde &s) {
		NkString t;
		t += "# Le balafon, a deux : sauvegarde (format decrit dans FORMAT.md). Ne pas modifier a la main :\n";
		t += "# la derniere ligne est une somme de controle, un fichier change est refuse.\n";
		t += NkPrintf("balafon-sauvegarde %d\n", SAUVEGARDE_VERSION);
		t += NkPrintf("volume_musique %d\n", s.reglages.volumeMusiquePct);
		t += NkPrintf("volume_effets %d\n", s.reglages.volumeEffetsPct);
		t += NkPrintf("coupe %d\n", s.reglages.coupe ? 1 : 0);
		t += NkPrintf("calibre %d\n", s.reglages.calibre ? 1 : 0);
		t += NkPrintf("decalage %lld\n", static_cast<long long>(s.reglages.decalageMs));
		for (usize i = 0; i < s.meilleurs.Size(); ++i) {
			t += NkPrintf("meilleur %d %s\n", s.meilleurs[i].score, s.meilleurs[i].morceau.CStr());
		}
		if (s.partie.presente) {
			t += NkPrintf("partie %lld %s %s\n", static_cast<long long>(s.partie.tempsMs), Hexa16(s.partie.empreinte).CStr(),
						  s.partie.morceau.CStr());
			for (usize i = 0; i < s.partie.evenements.Size(); ++i) {
				const EvenementPartie &e = s.partie.evenements[i];
				if (e.type == EvenementPartie::Type::Frappe) {
					t += NkPrintf("f %d %lld\n", e.lame, static_cast<long long>(e.tempsMs));
				} else {
					t += NkPrintf("a %lld\n", static_cast<long long>(e.tempsMs));
				}
			}
		}
		t += NkPrintf("fin %s\n", Hexa8(SommeControle(t.CStr(), t.Size())).CStr());
		return t;
	}

	// ── Lecture ─────────────────────────────────────────────────────────────

	const char *NomErreurSauvegarde(ErreurSauvegarde e) noexcept {
		switch (e) {
			case ErreurSauvegarde::Aucune:             return "aucune";
			case ErreurSauvegarde::Vide:               return "fichier vide";
			case ErreurSauvegarde::Tronquee:           return "fichier tronque (ecriture interrompue)";
			case ErreurSauvegarde::SommeFausse:        return "somme de controle fausse (fichier modifie ou abime)";
			case ErreurSauvegarde::EnTeteAbsente:      return "ce n'est pas une sauvegarde du balafon";
			case ErreurSauvegarde::VersionTropRecente: return "version plus recente que ce jeu";
			case ErreurSauvegarde::LigneInvalide:      return "ligne invalide";
		}
		return "?";
	}

	namespace {

		/// Trouve la ligne « fin XXXXXXXX » qui termine le fichier et vérifie la somme.
		ErreurSauvegarde VerifierSomme(const char *texte, usize taille, usize &tailleUtile) {
			// La dernière ligne non vide.
			usize f = taille;
			while (f > 0 && (texte[f - 1] == '\n' || EstBlanc(texte[f - 1]))) {
				--f;
			}
			usize d = f;
			while (d > 0 && texte[d - 1] != '\n') {
				--d;
			}
			const char *p = texte + d;
			const char *fin = texte + f;
			const char *mot = nullptr;
			usize n = 0;
			if (!LireMot(p, fin, mot, n) || !MotEgal(mot, n, "fin")) {
				return ErreurSauvegarde::Tronquee;
			}
			uint64 somme = 0;
			if (!LireHexa(p, fin, somme, 8) || !FinDeLigne(p, fin)) {
				return ErreurSauvegarde::Tronquee;
			}
			if (static_cast<uint32>(somme) != SommeControle(texte, d)) {
				return ErreurSauvegarde::SommeFausse;
			}
			tailleUtile = d;
			return ErreurSauvegarde::Aucune;
		}

		ErreurSauvegarde LireLigne(const char *p, const char *fin, Sauvegarde &s, bool &enTeteVue, int32 &version) {
			const char *mot = nullptr;
			usize n = 0;
			if (!LireMot(p, fin, mot, n) || mot[0] == '#') {
				return ErreurSauvegarde::Aucune; // ligne vide ou commentaire
			}
			if (!enTeteVue) {
				int64 v = 0;
				if (!MotEgal(mot, n, "balafon-sauvegarde") || !LireEntier(p, fin, v) || !FinDeLigne(p, fin) || v < 1) {
					return ErreurSauvegarde::EnTeteAbsente;
				}
				version = static_cast<int32>(v);
				if (v > SAUVEGARDE_VERSION) {
					return ErreurSauvegarde::VersionTropRecente;
				}
				enTeteVue = true;
				return ErreurSauvegarde::Aucune;
			}

			int64 a = 0, b = 0;
			if (MotEgal(mot, n, "volume_musique") || MotEgal(mot, n, "volume_effets")) {
				if (!LireEntier(p, fin, a) || !FinDeLigne(p, fin) || a < 0 || a > 100) {
					return ErreurSauvegarde::LigneInvalide;
				}
				(MotEgal(mot, n, "volume_musique") ? s.reglages.volumeMusiquePct : s.reglages.volumeEffetsPct) =
					static_cast<int32>(a);
			} else if (MotEgal(mot, n, "coupe") || MotEgal(mot, n, "calibre")) {
				if (!LireEntier(p, fin, a) || !FinDeLigne(p, fin) || (a != 0 && a != 1)) {
					return ErreurSauvegarde::LigneInvalide;
				}
				(MotEgal(mot, n, "coupe") ? s.reglages.coupe : s.reglages.calibre) = a == 1;
			} else if (MotEgal(mot, n, "decalage")) {
				if (!LireEntier(p, fin, a) || !FinDeLigne(p, fin) || a < -DECALAGE_MAX_MS || a > DECALAGE_MAX_MS) {
					return ErreurSauvegarde::LigneInvalide;
				}
				s.reglages.decalageMs = a;
			} else if (MotEgal(mot, n, "meilleur")) {
				MeilleurScore m;
				if (!LireEntier(p, fin, a) || a < 0 || a > 100000000 || !LireReste(p, fin, m.morceau)) {
					return ErreurSauvegarde::LigneInvalide;
				}
				m.score = static_cast<int32>(a);
				s.meilleurs.PushBack(m);
			} else if (MotEgal(mot, n, "partie")) {
				uint64 empreinte = 0;
				if (s.partie.presente || !LireEntier(p, fin, a) || a < -60000 || !LireHexa(p, fin, empreinte, 16) ||
					!LireReste(p, fin, s.partie.morceau)) {
					return ErreurSauvegarde::LigneInvalide;
				}
				s.partie.presente = true;
				s.partie.tempsMs = a;
				s.partie.empreinte = empreinte;
			} else if (MotEgal(mot, n, "f") || MotEgal(mot, n, "a")) {
				// Un événement n'a de sens qu'après la ligne « partie ».
				if (!s.partie.presente || s.partie.evenements.Size() >= JOURNAL_MAX_EVENEMENTS) {
					return ErreurSauvegarde::LigneInvalide;
				}
				EvenementPartie e;
				if (MotEgal(mot, n, "f")) {
					if (!LireEntier(p, fin, a) || !IndiceLameValide(static_cast<int32>(a)) || !LireEntier(p, fin, b) ||
						!FinDeLigne(p, fin)) {
						return ErreurSauvegarde::LigneInvalide;
					}
					e.type = EvenementPartie::Type::Frappe;
					e.lame = static_cast<int32>(a);
					e.tempsMs = b;
				} else {
					if (!LireEntier(p, fin, b) || !FinDeLigne(p, fin)) {
						return ErreurSauvegarde::LigneInvalide;
					}
					e.type = EvenementPartie::Type::Avancer;
					e.tempsMs = b;
				}
				s.partie.evenements.PushBack(e);
			}
			// Mot-clé inconnu : ignoré (ajouté par une version plus récente du même format).
			return ErreurSauvegarde::Aucune;
		}

	} // namespace

	ResultatSauvegarde LireSauvegarde(const char *texte, Sauvegarde &s) {
		s = Sauvegarde();
		ResultatSauvegarde r;
		if (texte == nullptr || texte[0] == '\0') {
			r.erreur = ErreurSauvegarde::Vide;
			return r;
		}
		usize taille = 0;
		while (texte[taille] != '\0') {
			++taille;
		}
		usize utile = 0;
		r.erreur = VerifierSomme(texte, taille, utile);
		if (!r.Ok()) {
			return r;
		}

		bool enTeteVue = false;
		const char *p = texte;
		const char *fin = texte + utile;
		int32 numero = 0;
		while (p < fin) {
			const char *f = p;
			while (f < fin && *f != '\n') {
				++f;
			}
			++numero;
			const ErreurSauvegarde e = LireLigne(p, f, s, enTeteVue, r.version);
			if (e != ErreurSauvegarde::Aucune) {
				r.erreur = e;
				r.ligne = numero;
				s = Sauvegarde();
				return r;
			}
			p = f < fin ? f + 1 : f;
		}
		if (!enTeteVue) {
			r.erreur = ErreurSauvegarde::EnTeteAbsente;
			s = Sauvegarde();
		}
		return r;
	}

	// ── Fichiers ────────────────────────────────────────────────────────────

	const char *NomSourceSauvegarde(SourceSauvegarde s) noexcept {
		switch (s) {
			case SourceSauvegarde::Aucune:     return "aucune (premier lancement)";
			case SourceSauvegarde::Principale: return "fichier principal";
			case SourceSauvegarde::Temporaire: return "fichier .tmp (ecriture interrompue juste avant la fin)";
			case SourceSauvegarde::Secours:    return "fichier .bak (le principal etait abime)";
			case SourceSauvegarde::Illisible:  return "aucune valide (reglages par defaut)";
		}
		return "?";
	}

	namespace {
		bool FichierValide(const char *chemin, Sauvegarde *sortie) {
			if (!NkFile::Exists(chemin)) {
				return false;
			}
			const NkString texte = NkFile::ReadAllText(chemin);
			Sauvegarde s;
			if (!LireSauvegarde(texte.CStr(), s).Ok()) {
				return false;
			}
			if (sortie != nullptr) {
				*sortie = s;
			}
			return true;
		}
	} // namespace

	bool EcrireSauvegardeSure(const char *chemin, const Sauvegarde &s) {
		const NkString texte = EcrireSauvegarde(s);
		NkString tmp(chemin);
		tmp += ".tmp";
		NkString bak(chemin);
		bak += ".bak";

		// 1. Le nouveau contenu dans le .tmp, relu pour être sûr qu'il est entier.
		if (!NkFile::WriteAllText(tmp.CStr(), texte.CStr()) || !(NkFile::ReadAllText(tmp.CStr()) == texte)) {
			NkFile::Delete(tmp.CStr());
			return false;
		}
		// 2. L'ancien fichier, s'il est valide, devient la copie de secours : un RENOMMAGE, pas une copie
		//    (une écriture de moins : voir MESURES.md). S'il est abîmé, on garde l'ancien .bak.
		if (FichierValide(chemin, nullptr)) {
			if (NkFile::Exists(bak.CStr())) {
				NkFile::Delete(bak.CStr());
			}
			if (!NkFile::Move(chemin, bak.CStr())) {
				return false;
			}
		} else if (NkFile::Exists(chemin) && !NkFile::Delete(chemin)) {
			return false;
		}
		// 3. Le .tmp prend la place du principal. Une coupure juste avant laisse le .tmp (valide) et le .bak.
		return NkFile::Move(tmp.CStr(), chemin);
	}

	SourceSauvegarde ChargerSauvegarde(const char *chemin, Sauvegarde &s) {
		NkString tmp(chemin);
		tmp += ".tmp";
		NkString bak(chemin);
		bak += ".bak";
		s = Sauvegarde();
		// Un .tmp n'existe qu'au milieu d'une écriture : s'il est complet, c'est le plus récent.
		if (FichierValide(tmp.CStr(), &s)) {
			return SourceSauvegarde::Temporaire;
		}
		if (FichierValide(chemin, &s)) {
			return SourceSauvegarde::Principale;
		}
		if (FichierValide(bak.CStr(), &s)) {
			return SourceSauvegarde::Secours;
		}
		s = Sauvegarde();
		const bool unFichier = NkFile::Exists(chemin) || NkFile::Exists(tmp.CStr()) || NkFile::Exists(bak.CStr());
		return unFichier ? SourceSauvegarde::Illisible : SourceSauvegarde::Aucune;
	}

	// ── Reprise ─────────────────────────────────────────────────────────────

	bool RejouerPartie(const PartieEnCours &enCours, const Morceau &morceau, Partie &partie) {
		partie.Charger(morceau);
		if (!enCours.presente) {
			return false;
		}
		for (usize i = 0; i < enCours.evenements.Size(); ++i) {
			const EvenementPartie &e = enCours.evenements[i];
			if (e.type == EvenementPartie::Type::Frappe) {
				(void)partie.Frapper(e.lame, e.tempsMs);
			} else {
				(void)partie.Avancer(e.tempsMs);
			}
		}
		if (partie.Empreinte() != enCours.empreinte) {
			partie.Charger(morceau);
			return false;
		}
		return true;
	}

	void JournalPartie::Commencer(const char *morceau) {
		mEnCours.Effacer();
		mEnCours.presente = true;
		mEnCours.morceau = morceau;
		mChange = true;
	}

	ResultatFrappe JournalPartie::Frapper(Partie &p, int32 lame, int64 tempsMs) {
		const ResultatFrappe r = p.Frapper(lame, tempsMs);
		if (mEnCours.presente && mEnCours.evenements.Size() < JOURNAL_MAX_EVENEMENTS) {
			EvenementPartie e;
			e.type = EvenementPartie::Type::Frappe;
			e.lame = lame;
			e.tempsMs = tempsMs;
			mEnCours.evenements.PushBack(e);
			mChange = true;
		}
		return r;
	}

	int32 JournalPartie::Avancer(Partie &p, int64 tempsMs) {
		const uint64 avant = p.Empreinte();
		const int32 ratees = p.Avancer(tempsMs);
		if (mEnCours.presente && p.Empreinte() != avant && mEnCours.evenements.Size() < JOURNAL_MAX_EVENEMENTS) {
			EvenementPartie e;
			e.type = EvenementPartie::Type::Avancer;
			e.tempsMs = tempsMs;
			mEnCours.evenements.PushBack(e);
			mChange = true;
		}
		return ratees;
	}

	const PartieEnCours &JournalPartie::Etat(const Partie &p, int64 tempsMs) {
		mEnCours.tempsMs = tempsMs;
		mEnCours.empreinte = p.Empreinte();
		mChange = false;
		return mEnCours;
	}

} // namespace balafon
