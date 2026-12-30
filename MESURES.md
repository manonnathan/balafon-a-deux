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

## S3 — le son et l'horloge du son (20/12/2026)
**Méthode.** `balafon.exe --images 600` (Debug, DirectX 11), journal du moteur ; `tests/test_son.exe` pour la simulation.

| Mesure | Valeur |
|---|---|
| Sortie audio | WASAPI, 48 000 Hz, 2 canaux, Float32 |
| Paquet réel de la carte son | 1 056 images par appel (≈ 22 ms) |
| Latence annoncée par NKAudio | 22 ms |
| Temps d'image avec le son | 16,77 ms en moyenne (min 14,15, max 30,26), 0 au-delà de 33,3 ms |
| Travail (mise à jour + dessin) | 0,72 ms en moyenne, 2,30 ms au plus |
| Horloge du son, 1 h simulée (paquets de 256) | jamais en arrière ; écart max 4,67 ms avec le temps réel (≤ 1 paquet) |

**Lecture.** La carte son ne donne sa position que toutes les ~22 ms : sans lissage, les notes avanceraient
par sauts de 22 ms. L'horloge extrapole entre deux paquets, avec au plus 25 ms d'avance (au-delà, elle attend le son).
Les 22 ms de latence sont le point de départ du calibrage son/image (S3, Igor).

## S3 — le jeu à deux en réseau local (21/12/2026)
**Méthode.** Deux `balafon.exe --auto` sur la machine M1, reliés par 127.0.0.1:7777 (`--accueillir 7777` et
`--rejoindre 127.0.0.1 7777`) ; un automate joue (hôte : +15 ms sur chaque note, invité : +70 ms). Journal du moteur.

| Mesure | Hôte | Invité |
|---|---|---|
| Messages envoyés / reçus | 4 / 4 | 4 / 4 |
| Octets envoyés (charge utile) | 66 | 66 |
| Paquets rejetés | 0 | 0 |
| Aller-retour mesuré par NKNetwork | 18,24 ms | 21,44 ms |
| Score final (moi / l'autre) | 1200 / 600 | 600 / 1200 |
| Temps d'image moyen | 16,86 ms | 17,08 ms |
| Image la plus longue | 289 ms | 333 ms |

**Lecture.**
- Une partie entière ne fait passer que **132 octets** de jeu (plus l'en-tête et les battements de cœur de NKNetwork).
- L'aller-retour de ~20 ms en local vient surtout de la cadence de NKNetwork, pas du réseau : à remesurer entre
  deux machines (S6).
- La longue image (~300 ms) est la **fabrication de la musique** (40 s d'échantillons) au premier lancement, sur le fil
  principal. Elle n'a lieu qu'une fois (la piste est gardée), mais elle doit passer sur un fil de travail NKThreading (S4).
- Calibrage automatique (l'automate frappe à l'image qui suit chaque clic) : décalage 40 ms, étendue 50 ms, 0 rejet :
  c'est la lecture de la frappe à l'image suivante, que le calibrage d'un vrai joueur absorbe aussi.

## S4 — la sauvegarde et la fermeture brutale (21/12/2026)
**Méthode.** Machine M1, Debug. `balafon.exe --auto` (un automate frappe chaque note 15 ms après son instant),
sauvegarde dans `Build/`. Pour la fermeture brutale : le jeu est **tué** (`Stop-Process -Force`, comme une coupure
de courant pour le programme) après 7, 8, 9, 10 ou 11 s, puis relancé avec `--reprendre`.

| Mesure | Valeur |
|---|---|
| Taille du fichier en pleine partie | ~420 octets |
| Écritures pendant une partie de 12,5 s | 16 (au plus 1 par seconde, si quelque chose a changé) |
| Durée d'une écriture sûre, avec copie du `.bak` | 15,2 ms en moyenne, 34,8 ms au plus |
| Durée d'une écriture sûre, avec **renommage** du `.bak` | 12,3 ms en moyenne, 23,4 ms au plus |
| Fermetures brutales essayées | 8 (dont 5 après le passage au renommage) |
| Reprises réussies, même empreinte que l'état enregistré | 8 sur 8 |
| Score final après reprise | 2700 ou 2800, comme sans coupure (2700 ou 2800 selon l'à-coup de départ, voir plus bas) |
| Partie perdue par la coupure | au plus 1 s de jeu, rejouée : le jeu repart 2 s avant l'instant enregistré |

**Lecture.**
- Après chaque coupure, `sauvegarde.txt` et son `.bak` sont là, valides ; le jeu reprend tout seul la partie.
- Une écriture coûte ~12 ms **sur le fil principal**, une fois par seconde : l'image reste sous 16,7 ms (travail moyen
  0,36 ms), mais il n'y a pas beaucoup de marge. À passer sur le fil de travail NKThreading du S4 d'Igor.
- L'automate rate parfois une note au tout début du morceau à cause d'une image de ~237 ms (`[auto] 1 note(s) ratee(s)
  a 220 ms (image de 237.0 ms)`), avec ou sans coupure : c'est l'à-coup du premier affichage du mot du jugement, pas la
  sauvegarde. À chercher dans `ecran/` (S5).

## S4 — le fil de travail (23/12/2026)
**Méthode.** Machine M1, Debug, DirectX 11. `balafon.exe --auto --images 950`, trois fois, seul sur la machine.
« Avant » : les mesures du S3 et du S4 ci-dessus, tout sur le fil principal.

| Mesure | Avant | Avec le fil de travail |
|---|---|---|
| Image la plus longue | ~237 à 300 ms | 61 à 71 ms |
| Images de plus de 33,3 ms | | 1 sur 949, à chaque essai |
| Intervalle moyen | | 16,77 à 16,83 ms |
| Sauvegarde, vue du fil principal | 12,3 ms en moyenne, 23,4 au plus | 0,5 ms au plus (le dépôt de la copie) |
| Fabrication des sons | musique seule : ~240 à 300 ms, image arrêtée | tous les sons : 950 à 1330 ms, l'image continue |
| Notes ratées par l'automate | parfois 1 au début | 0 (2800 points, trois fois) |

**Lecture.**
- L'à-coup du début, attribué plus haut au premier affichage du mot du jugement, a disparu avec ce changement :
  il venait donc sans doute de la fabrication de la musique, pas de l'affichage.
- L'écriture sur le disque a été bien plus lente ce jour-là (53 à 245 ms en moyenne, une à **2,4 s**), sans doute à cause
  d'autres programmes. L'image n'en a rien vu. Mais une coupure à ce moment-là perdrait plus que la seconde annoncée.
- Le chargement dure plus longtemps qu'avant car il fabrique tout d'un coup, métronome compris. À remesurer en Release (S6).

## S5 — le jeu à deux : la phrase rejouée et la longue réflexion (30/12/2026)
**Méthode.** Machine M1, Debug, DirectX 11. Deux `balafon.exe --auto` sur la même machine, reliés par 127.0.0.1 ; l'hôte
attend 42 s de plus avant sa première phrase (`--attente 42000`). Un essai avant la correction, un après.

| Mesure | Avant | Après |
|---|---|---|
| Durée de la phrase posée après 43 s d'attente | **0 ms** (6 notes ensemble) | **1965 ms** |

| Mesure, après | Hôte | Invité |
|---|---|---|
| Notes rejouées pendant l'écoute | 12 | 12 |
| Retard d'une note sur le rythme de l'autre, moyen / max | 6,8 / 15 ms | 11,8 / 28 ms |
| Octets envoyés | 66 | 66 |
| Aller-retour | 21,01 ms | 19,87 ms |
| Intervalle moyen entre images | 16,80 ms | 19,63 ms |
| Images de plus de 33,3 ms | 2 sur 5262 | 149 sur 4458 |
| Score final | 1200 | 600 |

**Lecture.**
- Une note est jouée à l'image qui suit son instant : le retard ne dépasse pas la durée d'une image, et ne s'ajoute pas
  d'une note à l'autre.
- L'invité a eu plus d'images lentes : les deux jeux partageaient la même machine. À remesurer entre deux machines (S6).
