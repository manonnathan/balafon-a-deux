# Mesures

Chaque chiffre : la machine, la méthode, la date.

## Machine M1 (machine de Nathan)
| | |
|---|---|
| Processeur | Intel Core i5-8350U, 1,70 GHz |
| Carte graphique | Intel UHD Graphics 620 (écran à 60 Hz) |
| Mémoire | 7,8 Go |
| Système | Windows 11 Professionnel |
| Outils | NKCode 1.7.1, kit NKCanvasReseau 1.1.0 (construit le 2026-12-11 22:56), configuration **Debug** |

## S2 — première mesure du temps d'image (13/12/2026)
**Méthode.** `balafon.exe --images 600` (le jeu s'arrête seul après 600 images, environ 10 s, sans frappe :
les notes passent et sont ratées). Deux chronomètres NkChrono dans `ecran/main.cpp` :
- **intervalle** : temps entre deux appels de `OnTick` (ce que voit le joueur) ;
- **travail** : de l'entrée dans `OnTick` à la fin de `OnDraw` (mise à jour de la logique + dessin, sans l'attente de la cadence).

La première image n'est pas comptée (création de la fenêtre et des polices). La ligne `[mesure]` est écrite dans le journal du moteur.

| Dorsal graphique | Images | Intervalle moyen | Min | Max | Au-delà de 33,3 ms | Travail moyen | Travail max |
|---|---|---|---|---|---|---|---|
| DirectX 11 (choix par défaut) | 599 | **16,87 ms** | 7,77 ms | 65,79 ms | 1 | **0,87 ms** | 2,12 ms |
| Logiciel (`NK_GFX_BACKEND=software`) | 399 | 31,53 ms | — | 63,7 ms | — | 7,30 ms | — |

**Lecture.**
- Sous DirectX 11, l'image suit la cadence de 60 i/s (16,7 ms) ; le jeu lui-même n'en prend que 0,9 ms en moyenne.
- Une seule image a dépassé 33,3 ms sur 599 (65,8 ms, au démarrage du morceau). À surveiller : un trou de 66 ms
  au moment d'une note fausse le jugement visuel, pas le jugement lui-même (il lit l'horloge à la frappe).
- La ligne du dorsal logiciel vient de l'affichage en bas de l'écran à l'image 330 (moyenne glissante, pas de min ni de compte).
- À refaire en **Release** et sur la machine d'Igor (S6 : mesures finales).
