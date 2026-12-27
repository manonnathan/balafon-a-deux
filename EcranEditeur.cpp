// ecran/EcranEditeur.cpp — AUTEUR : TENDA FOPA IGOR LOIC (B) — préparé avec l'aide de Claude (voir CREDITS.md)
#include "EcranEditeur.h"

#include "NKCanvas/App/NkCanvasTexte.h"
#include "NKContainers/String/NkFormat.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkPointerEvent.h"
#include "NKGui/Widgets/NkGuiWidgets.h"
#include "ecran/Balafon2D.h"
#include "regles/EcrivainMorceau.h"
#include "regles/LecteurMorceau.h"

namespace balafon {
	namespace ecran {

		namespace {
			constexpr float32 PIXELS_PAR_S = 110.f;
			constexpr float32 MARGE = 12.f;
			constexpr float32 LARGEUR_NOMS = 44.f; ///< colonne des touches, à gauche de la grille

			template <usize N> void Copier(char (&dest)[N], const char *src) {
				usize i = 0;
				for (; src[i] != '\0' && i + 1 < N; ++i) {
					dest[i] = src[i];
				}
				// Ne pas couper un caractère UTF-8 en deux.
				if (src[i] != '\0') {
					while (i > 0 && (static_cast<uint8>(src[i]) & 0xC0) == 0x80) {
						--i;
					}
				}
				dest[i] = '\0';
			}

			bool ToucheGui(NkKey k, nkgui::NkGuiKey &sortie) noexcept {
				switch (k) {
					case NkKey::NK_LEFT:   sortie = nkgui::NkGuiKey::Left; return true;
					case NkKey::NK_RIGHT:  sortie = nkgui::NkGuiKey::Right; return true;
					case NkKey::NK_HOME:   sortie = nkgui::NkGuiKey::Home; return true;
					case NkKey::NK_END:    sortie = nkgui::NkGuiKey::End; return true;
					case NkKey::NK_BACK:   sortie = nkgui::NkGuiKey::Backspace; return true;
					case NkKey::NK_DELETE: sortie = nkgui::NkGuiKey::Delete; return true;
					case NkKey::NK_ENTER:  sortie = nkgui::NkGuiKey::Enter; return true;
					default:               return false;
				}
			}
		} // namespace

		void EcranEditeur::Transmettre(const NkEvent &e, nkgui::NkGuiInput &entree, float32 echelle) {
			NkPointer p;
			if (NkReadPointer(e, p)) {
				entree.mousePos = nkgui::NkVec2(p.x / echelle, p.y / echelle);
				if (p.phase == NkPointerPhase::NK_POINTER_DOWN) {
					entree.AddMouseButtonEvent(0, true);
				} else if (p.phase == NkPointerPhase::NK_POINTER_UP || p.phase == NkPointerPhase::NK_POINTER_CANCEL) {
					entree.AddMouseButtonEvent(0, false);
				}
				return;
			}
			if (const auto *w = e.As<NkMouseWheelVerticalEvent>()) {
				entree.wheel += static_cast<float32>(w->GetDeltaY());
			} else if (const auto *t = e.As<NkTextInputEvent>()) {
				if (t->GetCodepoint() >= 32 && t->GetCodepoint() != 127) {
					entree.PushChar(t->GetCodepoint());
				}
			} else {
				nkgui::NkGuiKey k;
				if (const auto *a = e.As<NkKeyPressEvent>()) {
					if (ToucheGui(a->GetKey(), k)) {
						entree.SetKey(k, true);
					}
				} else if (const auto *r = e.As<NkKeyReleaseEvent>()) {
					if (ToucheGui(r->GetKey(), k)) {
						entree.SetKey(k, false);
					}
				}
			}
		}

		void EcranEditeur::Ouvrir(const char *chemin, const Morceau &m) {
			mLogique.Ouvrir(m);
			Copier(mTitre, m.Titre().CStr());
			Copier(mChemin, chemin);
			mVueS = 0.f;
			mAbandonDemande = false;
			mMessage = "Clic sur la grille : poser ou retirer une note";
		}

		void EcranEditeur::OuvrirFichier() {
			Morceau m;
			const ResultatLecture r = ChargerMorceau(mChemin, m);
			if (!r.Ok()) {
				mMessage = NkPrintf("Impossible d'ouvrir : %s (ligne %d)", NomErreur(r.erreur), r.ligne);
				return;
			}
			const NkString chemin(mChemin);
			Ouvrir(chemin.CStr(), m);
			mMessage = NkPrintf("Ouvert : %d notes", r.notesLues);
		}

		bool EcranEditeur::Enregistrer() {
			mLogique.ChangerTitre(mTitre);
			if (!EnregistrerMorceau(mChemin, mLogique.LeMorceau())) {
				mMessage = mLogique.LeMorceau().NombreDeNotes() == 0 ? "Pas enregistre : le morceau est vide"
																	  : "Pas enregistre : verifie le chemin du fichier";
				return false;
			}
			mLogique.MarquerEnregistre();
			mAbandonDemande = false;
			mMessage = NkPrintf("Enregistre : %d notes", static_cast<int32>(mLogique.LeMorceau().NombreDeNotes()));
			return true;
		}

		bool EcranEditeur::DemanderAbandon() {
			mLogique.ChangerTitre(mTitre);
			if (!mLogique.EstModifie() || mAbandonDemande) {
				return true;
			}
			mAbandonDemande = true;
			mMessage = "Modifications pas enregistrees ! Recommence pour les abandonner";
			return false;
		}

		ActionEditeur EcranEditeur::Dessiner(nkgui::NkGuiContext &ctx, nkgui::NkGuiDrawList &dl, nkgui::NkGuiFont *petite,
											 float32 largeur, float32 hauteur, int64 lectureMs) {
			using Type = ActionEditeur::Type;
			ActionEditeur action;
			const float32 finMs = static_cast<float32>(LeMorceau().DureeMs()) / 1000.f + 8.f;
			const float32 vueMax = finMs > 30.f ? finMs : 30.f;

			if (nkgui::BeginPanel(ctx, "Editeur de morceaux", { MARGE, MARGE, largeur - 2.f * MARGE, 176.f })) {
				nkgui::InputText(ctx, "Titre", mTitre, static_cast<int32>(sizeof(mTitre)));
				nkgui::InputText(ctx, "Fichier", mChemin, static_cast<int32>(sizeof(mChemin)));
				nkgui::SliderFloat(ctx, "Position (s)", mVueS, 0.f, vueMax);
				nkgui::EndPanel(ctx);
			}
			mLogique.ChangerTitre(mTitre);

			// Les boutons, sur une ligne.
			const char *noms[] = { lectureMs >= 0 ? "Stop##ecoute" : "Ecouter##ecoute", "Annuler", "Retablir", "Effacer",
								   "Ouvrir", "Enregistrer", "Jouer", "Retour" };
			constexpr int32 NB = 8;
			const float32 y = MARGE + 176.f + 8.f;
			const float32 pas = (largeur - 2.f * MARGE) / static_cast<float32>(NB);
			int32 clique = -1;
			for (int32 i = 0; i < NB; ++i) {
				if (nkgui::Button(ctx, noms[i], { MARGE + pas * static_cast<float32>(i), y, pas - 6.f, 34.f })) {
					clique = i;
				}
			}
			if (clique >= 0 && clique != 4 && clique != 7) {
				mAbandonDemande = false; // l'abandon ne vaut que si on insiste tout de suite
			}
			switch (clique) {
				case 0: action.type = lectureMs >= 0 ? Type::Arreter : Type::Ecouter; break;
				case 1: mLogique.Annuler(); break;
				case 2: mLogique.Retablir(); break;
				case 3: mLogique.ToutEffacer(); break;
				case 4:
					if (DemanderAbandon()) {
						OuvrirFichier();
					}
					break;
				case 5:
					if (Enregistrer()) {
						action.type = Type::Enregistre;
					}
					break;
				case 6:
					if (mLogique.EstModifie() || LeMorceau().NombreDeNotes() == 0) {
						mMessage = "Enregistre d'abord le morceau pour y jouer";
					} else {
						action.type = Type::Jouer;
					}
					break;
				case 7:
					if (DemanderAbandon()) {
						action.type = Type::Fermer;
					}
					break;
				default: break;
			}

			// Le pas de la grille.
			const float32 y2 = y + 42.f;
			const int64 lesPas[] = { 500, 250, 125 };
			const char *nomsPas[] = { "Pas 500 ms", "Pas 250 ms", "Pas 125 ms" };
			for (int32 i = 0; i < 3; ++i) {
				const nkgui::NkRect r = { MARGE + 134.f * static_cast<float32>(i), y2, 128.f, 28.f };
				if (nkgui::Button(ctx, nomsPas[i], r)) {
					mLogique.ChangerPas(lesPas[i]);
				}
				if (mLogique.PasMs() == lesPas[i]) {
					dl.AddRect(r, nkgui::NkColor(255, 214, 64), 2.f);
				}
			}
			renderer::NkTexte(dl, petite, MARGE + 416.f, y2 + 5.f, mMessage.CStr(), nkgui::NkColor(255, 214, 64));
			renderer::NkTexteADroite(dl, petite, largeur - MARGE, hauteur - 22.f,
									 NkPrintf("%d notes, %.1f s%s", static_cast<int32>(LeMorceau().NombreDeNotes()),
											  static_cast<float64>(LeMorceau().DureeMs()) / 1000.0,
											  mLogique.EstModifie() ? "  (modifie)" : "").CStr(),
									 nkgui::NkColor(240, 228, 200));

			// La grille prend le reste. La molette la fait défiler, et elle suit l'écoute.
			const float32 haut = y2 + 36.f;
			const nkgui::NkRect zone = { MARGE + LARGEUR_NOMS, haut, largeur - 2.f * MARGE - LARGEUR_NOMS, hauteur - haut - 46.f };
			const float32 visibleS = zone.w / PIXELS_PAR_S;
			if (ctx.input.wheel != 0.f && nkgui::NkGuiRectContains(zone, ctx.input.mousePos)) {
				mVueS -= ctx.input.wheel;
			}
			if (lectureMs >= 0 && static_cast<float32>(lectureMs) / 1000.f > mVueS + visibleS * 0.85f) {
				mVueS = static_cast<float32>(lectureMs) / 1000.f - visibleS * 0.15f;
			}
			mVueS = mVueS < 0.f ? 0.f : (mVueS > vueMax ? vueMax : mVueS);
			const ActionEditeur a = DessinerGrille(ctx, dl, petite, zone, lectureMs);
			return action.type != Type::Rien ? action : a;
		}

		ActionEditeur EcranEditeur::DessinerGrille(nkgui::NkGuiContext &ctx, nkgui::NkGuiDrawList &dl,
												   nkgui::NkGuiFont *petite, const nkgui::NkRect &zone, int64 lectureMs) {
			ActionEditeur action;
			if (zone.h < 80.f || zone.w < 80.f) {
				return action; // fenêtre trop petite
			}
			const nkgui::NkColor creme(240, 228, 200);
			const float32 hLigne = zone.h / static_cast<float32>(NB_LAMES);
			const float32 pxMs = PIXELS_PAR_S / 1000.f;
			const float32 vueMs = mVueS * 1000.f;
			const auto X = [&](int64 ms) { return zone.x + (static_cast<float32>(ms) - vueMs) * pxMs; };

			// Les lignes : une par lame, la grave (0) en bas.
			for (int32 i = 0; i < NB_LAMES; ++i) {
				const int32 lame = NB_LAMES - 1 - i;
				const float32 yL = zone.y + hLigne * static_cast<float32>(i);
				dl.AddRectFilled({ zone.x, yL, zone.w, hLigne - 1.f }, i % 2 == 0 ? nkgui::NkColor(70, 46, 30) : nkgui::NkColor(60, 39, 25));
				renderer::NkTexteADroite(dl, petite, zone.x - 8.f, yL + hLigne * 0.5f - 9.f,
										 NkPrintf("%d %s", lame, NomToucheAzerty(lame)).CStr(), creme);
			}
			// Les traits : le pas, plus marqués à chaque temps (500 ms), la seconde écrite dessous.
			const int64 pas = mLogique.PasMs();
			const int64 finMs = static_cast<int64>(vueMs + zone.w / pxMs);
			for (int64 t = (static_cast<int64>(vueMs) + pas - 1) / pas * pas; t <= finMs; t += pas) {
				const bool temps = t % 500 == 0;
				dl.AddLine({ X(t), zone.y }, { X(t), zone.y + zone.h }, nkgui::NkColor(240, 228, 200, temps ? 90 : 35), 1.f);
				if (t % 1000 == 0) {
					renderer::NkTexteCentre(dl, petite, X(t), zone.y + zone.h + 2.f,
											NkPrintf("%lld", static_cast<long long>(t / 1000)).CStr(), creme);
				}
			}
			// Les notes.
			const Morceau &m = LeMorceau();
			for (usize i = 0; i < m.NombreDeNotes(); ++i) {
				const float32 x = X(m.NoteA(i).tempsMs);
				if (x < zone.x - 1.f || x > zone.x + zone.w) {
					continue;
				}
				const float32 yL = zone.y + hLigne * static_cast<float32>(NB_LAMES - 1 - m.NoteA(i).lame);
				const bool jouee = lectureMs >= 0 && m.NoteA(i).tempsMs <= lectureMs && lectureMs - m.NoteA(i).tempsMs < 200;
				dl.AddRectFilled({ x - 5.f, yL + 3.f, 10.f, hLigne - 7.f },
								 jouee ? nkgui::NkColor(255, 255, 255) : nkgui::NkColor(255, 170, 60), 3.f);
			}
			if (lectureMs >= 0 && X(lectureMs) >= zone.x) {
				dl.AddLine({ X(lectureMs), zone.y }, { X(lectureMs), zone.y + zone.h }, nkgui::NkColor(110, 220, 130), 2.f);
			}

			// Un clic pose ou retire une note.
			const bool survol = ctx.InputHits(zone);
			const bool clic = ctx.ClickIn(zone);
			const int64 t = static_cast<int64>(vueMs + (ctx.input.mousePos.x - zone.x) / pxMs);
			const int32 lame = NB_LAMES - 1 - static_cast<int32>((ctx.input.mousePos.y - zone.y) / hLigne);
			if (survol && IndiceLameValide(lame)) {
				const usize sous = mLogique.NoteSous(t, lame);
				const int64 cible = sous < m.NombreDeNotes() ? m.NoteA(sous).tempsMs : mLogique.Caler(t);
				dl.AddRect({ X(cible) - 7.f, zone.y + hLigne * static_cast<float32>(NB_LAMES - 1 - lame) + 1.f, 14.f, hLigne - 3.f },
						   creme, 1.f, 3.f);
			}
			if (clic) {
				mAbandonDemande = false;
				if (mLogique.Basculer(t, lame) == EffetClic::Ajoutee) {
					action.type = ActionEditeur::Type::Entendre;
					action.lame = lame;
				}
			}
			return action;
		}

	} // namespace ecran
} // namespace balafon
