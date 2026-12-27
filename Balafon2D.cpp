// ecran/Balafon2D.cpp — AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "Balafon2D.h"
#include "NKCanvas/App/NkCanvasTexte.h"

namespace balafon {
	namespace ecran {

		namespace {

			using nkgui::NkColor;
			using nkgui::NkRect;
			using nkgui::NkVec2;

			const NkColor kFondHaut(28, 20, 16);
			const NkColor kFondBas(58, 34, 20);
			const NkColor kBoisCadre(92, 54, 28);
			const NkColor kBoisCadreClair(128, 80, 42);
			const NkColor kCalebasse(196, 150, 78);
			const NkColor kCalebasseOmbre(150, 108, 52);

			// Le bois des lames, du plus sombre (grave) au plus clair (aigu).
			NkColor CouleurLame(int32 lame) noexcept {
				const int32 k = lame * 10;
				return NkColor(static_cast<uint8>(150 + k / 2), static_cast<uint8>(92 + k / 2), static_cast<uint8>(44 + k / 3));
			}

			uint8 Melange(uint8 a, uint8 b, float32 t) noexcept {
				return static_cast<uint8>(static_cast<float32>(a) + (static_cast<float32>(b) - static_cast<float32>(a)) * t);
			}

			NkColor VersBlanc(const NkColor &c, float32 t) noexcept {
				return NkColor(Melange(c.r, 255, t), Melange(c.g, 240, t), Melange(c.b, 200, t), c.a);
			}

		} // namespace

		Disposition Disposition::Pour(float32 largeur, float32 hauteur) noexcept {
			Disposition d;
			d.largeur = largeur;
			d.hauteur = hauteur;
			const float32 marge = largeur * 0.08f;
			d.xLames = marge;
			d.pasLame = (largeur - 2.f * marge) / static_cast<float32>(NB_LAMES);
			d.ligneFrappeY = hauteur * 0.66f;
			d.pixelsParMs = d.ligneFrappeY / 1600.f; // une note met 1,6 s à descendre du haut
			return d;
		}

		void AnimLames::Frapper(int32 lame, EtatNote jugement) noexcept {
			if (IndiceLameValide(lame)) {
				eclat[lame] = 1.f;
				dernierJugement[lame] = jugement;
			}
		}

		void AnimLames::Avancer(float32 dtSecondes) noexcept {
			// Décroissance en 0,18 s : assez long pour se voir, assez court pour les notes rapides.
			const float32 baisse = dtSecondes / 0.18f;
			for (int32 i = 0; i < NB_LAMES; ++i) {
				eclat[i] = eclat[i] > baisse ? eclat[i] - baisse : 0.f;
			}
		}

		NkColor CouleurJugement(EtatNote etat, uint8 alpha) noexcept {
			switch (etat) {
				case EtatNote::Parfaite: return NkColor(255, 214, 64, alpha);
				case EtatNote::Juste:    return NkColor(120, 210, 120, alpha);
				case EtatNote::Ratee:    return NkColor(220, 80, 64, alpha);
				default:                 return NkColor(240, 232, 214, alpha);
			}
		}

		const char *NomToucheAzerty(int32 lame) noexcept {
			static const char *const kNoms[NB_LAMES] = { "Q", "S", "D", "F", "J", "K", "L", "M" };
			return IndiceLameValide(lame) ? kNoms[lame] : "?";
		}

		void DessinerFond(nkgui::NkGuiDrawList &dl, const Disposition &d) {
			dl.AddRectFilledMultiColor(NkRect(0.f, 0.f, d.largeur, d.hauteur), kFondHaut, kFondHaut, kFondBas, kFondBas);
			// Les couloirs où tombent les notes, un sur deux à peine plus clair.
			for (int32 i = 0; i < NB_LAMES; ++i) {
				if (i % 2 == 0) {
					dl.AddRectFilled(NkRect(d.xLames + d.pasLame * static_cast<float32>(i), 0.f, d.pasLame, d.ligneFrappeY),
									 NkColor(255, 255, 255, 8));
				}
			}
			// La ligne de frappe.
			dl.AddLine(NkVec2(d.xLames, d.ligneFrappeY), NkVec2(d.xLames + d.pasLame * NB_LAMES, d.ligneFrappeY),
					   NkColor(255, 230, 170, 150), 2.f);
		}

		void DessinerBalafon(nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *petite, const Disposition &d,
							 const AnimLames &anim) {
			const float32 largeurLame = d.pasLame * 0.82f;
			const float32 hauteurMax = (d.hauteur - d.ligneFrappeY) * 0.62f;

			// Le cadre : deux traverses de bois sous les lames.
			const float32 xG = d.xLames - d.pasLame * 0.25f;
			const float32 xD = d.xLames + d.pasLame * (NB_LAMES + 0.25f);
			const float32 yTraverse = d.ligneFrappeY + hauteurMax * 0.25f;
			dl.AddRectFilled(NkRect(xG, yTraverse, xD - xG, 10.f), kBoisCadre, 4.f);
			dl.AddRectFilled(NkRect(xG, yTraverse + hauteurMax * 0.55f, xD - xG, 10.f), kBoisCadre, 4.f);

			for (int32 i = 0; i < NB_LAMES; ++i) {
				const float32 cx = d.CentreColonne(i);
				// Les graves sont plus longues : de 100 % à 70 % de la hauteur.
				const float32 h = hauteurMax * (1.f - 0.3f * static_cast<float32>(i) / static_cast<float32>(NB_LAMES - 1));
				const float32 e = anim.eclat[i];

				// La calebasse sous la lame : plus grosse pour les graves.
				const float32 rCal = largeurLame * (0.42f - 0.12f * static_cast<float32>(i) / static_cast<float32>(NB_LAMES - 1));
				const float32 yCal = d.ligneFrappeY + h + rCal * 0.9f;
				dl.AddCircleFilled(NkVec2(cx, yCal), rCal, kCalebasseOmbre);
				dl.AddCircleFilled(NkVec2(cx - rCal * 0.12f, yCal - rCal * 0.12f), rCal * 0.85f, kCalebasse);

				// La lame : elle s'enfonce de 6 px et blanchit quand on la frappe.
				const float32 enfonce = 6.f * e;
				const NkRect r(cx - largeurLame * 0.5f, d.ligneFrappeY + enfonce, largeurLame, h);
				dl.AddRectFilled(NkRect(r.position.x + 3.f, r.position.y + 4.f, r.size.x, r.size.y), NkColor(0, 0, 0, 90), 6.f);
				dl.AddRectFilled(r, VersBlanc(CouleurLame(i), e * 0.6f), 6.f);
				dl.AddRect(r, kBoisCadreClair, 1.5f, 6.f);
				if (e > 0.f) {
					// Le halo de la couleur du jugement.
					dl.AddRect(NkRect(r.position.x - 3.f, r.position.y - 3.f, r.size.x + 6.f, r.size.y + 6.f),
							   CouleurJugement(anim.dernierJugement[i], static_cast<uint8>(255.f * e)), 3.f, 8.f);
				}

				renderer::NkTexteCentre(dl, petite, cx, r.position.y + h - 26.f, NomToucheAzerty(i), NkColor(40, 24, 12));
			}
		}

		void DessinerNotes(nkgui::NkGuiDrawList &dl, const Disposition &d, const Morceau &morceau, int64 tempsMs) {
			const float32 rayon = d.pasLame * 0.28f;
			for (usize i = morceau.PremiereAVenir(); i < morceau.NombreDeNotes(); ++i) {
				const Note &n = morceau.NoteA(i);
				const float32 y = d.ligneFrappeY - static_cast<float32>(n.tempsMs - tempsMs) * d.pixelsParMs;
				if (y < -rayon) {
					break; // les suivantes sont encore plus haut
				}
				if (n.EstJouee()) {
					continue;
				}
				const float32 cx = d.CentreColonne(n.lame);
				dl.AddCircleFilled(NkVec2(cx, y), rayon, NkColor(250, 236, 200));
				dl.AddCircle(NkVec2(cx, y), rayon, NkColor(120, 70, 30), 2.f);
			}
		}

	} // namespace ecran
} // namespace balafon
