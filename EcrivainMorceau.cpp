// regles/EcrivainMorceau.cpp — AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "EcrivainMorceau.h"

#include "NKContainers/String/NkFormat.h"
#include "NKFileSystem/NkFile.h"

namespace balafon {

	NkString EcrireMorceau(const Morceau &morceau) {
		NkString texte("# Ecrit par l'editeur de morceaux (format : FORMAT.md)\n");
		if (!morceau.Titre().Empty()) {
			texte += "titre ";
			for (const char *c = morceau.Titre().CStr(); *c != '\0'; ++c) {
				texte += (*c == '\n' || *c == '\r') ? ' ' : *c;
			}
			texte += "\n";
		}
		for (usize i = 0; i < morceau.NombreDeNotes(); ++i) {
			const Note &n = morceau.NoteA(i);
			texte += NkPrintf("%lld %d\n", static_cast<long long>(n.tempsMs), n.lame).CStr();
		}
		return texte;
	}

	bool EnregistrerMorceau(const char *chemin, const Morceau &morceau) {
		if (chemin == nullptr || *chemin == '\0' || morceau.NombreDeNotes() == 0) {
			return false; // le lecteur refuse un morceau vide : on ne remplace pas un bon fichier par lui
		}
		const NkString texte = EcrireMorceau(morceau);
		NkString tmp(chemin);
		tmp += ".tmp";
		NkString bak(chemin);
		bak += ".bak";
		if (!NkFile::WriteAllText(tmp.CStr(), texte.CStr()) || !(NkFile::ReadAllText(tmp.CStr()) == texte)) {
			NkFile::Delete(tmp.CStr());
			return false;
		}
		const bool existait = NkFile::Exists(chemin);
		if (existait) {
			if (NkFile::Exists(bak.CStr())) {
				NkFile::Delete(bak.CStr());
			}
			if (!NkFile::Move(chemin, bak.CStr())) {
				NkFile::Delete(tmp.CStr());
				return false;
			}
		}
		if (!NkFile::Move(tmp.CStr(), chemin)) {
			if (existait) {
				(void)NkFile::Move(bak.CStr(), chemin); // on remet l'ancien
			}
			return false;
		}
		return true;
	}

} // namespace balafon
