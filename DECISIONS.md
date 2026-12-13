# Décisions

Chaque décision : la date, ce qui a été choisi, les autres options, et pourquoi.

## D1 — Le mode à deux : en réseau local, en question-réponse (S1, 13/12/2026)
**Choix.** Deux machines sur le même réseau local (NKNetwork). L'une accueille la partie, l'autre la rejoint.
Les joueurs jouent chacun leur tour : l'un joue une phrase, l'autre la rejoue.

**Options écartées.**
| Option | Pourquoi non |
|---|---|
| À deux sur le même clavier | Le sujet AN2-J09 demande le réseau ; deux mains sur un clavier gênent la frappe à la milliseconde |
| À deux en même temps, sur le même morceau | Le retard du réseau (plusieurs ms à plusieurs dizaines) fausserait le jugement des frappes de l'autre |

**Pourquoi la question-réponse.**
- Le jugement d'une frappe se fait toujours **sur la machine du joueur**, avec l'horloge de son propre son :
  le retard du réseau n'entre jamais dans l'écart mesuré.
- Ce qui passe par le réseau est une **phrase** (liste de notes avec leurs temps relatifs) et un score,
  pas chaque frappe en direct : peu de messages, faciles à mesurer (latence et volume, S6).
- L'autre joueur rejoue la phrase **à son rythme** : on la recale sur son horloge à l'arrivée (S5).

## D2 — L'espace Jenga (S1, 13/12/2026)
**Choix.** Un seul `balafon.jenga` à la racine ; tous les chemins partent de `%{wks.location}`.
Le kit NKCanvasReseau 1.1.0 n'est pas versionné (83 Mo) : chacun le copie dans `Kits/` à la racine.
Les tests de `regles/` sont des projets console à part (`test_etapes`, `test_lecteur`, `test_juge`) qui ne dépendent d'aucune fenêtre ; le jeu est le projet `balafon`.

## D3 — Les temps en millisecondes entières (S1, 13/12/2026)
**Choix.** Les instants des notes sont des `int64` en millisecondes depuis le début du morceau.
Le jugement est demandé à la milliseconde ; un entier évite les erreurs d'arrondi des flottants
sur un long morceau, et se compare tel quel entre les deux machines.

## D4 — L'horloge du jeu avant le son (S2, 13/12/2026)
**Choix.** Au S2, le temps du morceau vient d'un NkChrono lancé à l'ouverture, lu à chaque image **et à chaque
frappe** (`TempsMorceauMs()` dans `ecran/main.cpp`). Au S3, cette seule fonction lira l'horloge du son (NKAudio).
**Pourquoi.** Le juge (`regles/Juge.h`) ne lit aucune horloge : il reçoit l'instant. Changer de source de temps
ne touche donc ni la logique ni ses tests.

## D5 — Les fenêtres de jugement (S2, 13/12/2026)
**Choix.** Parfaite à ±40 ms, juste à ±100 ms, ratée au-delà ; une frappe loin de toute note de la lame ne compte
pas (ni point, ni série cassée). Points : 100 et 50.
**Pourquoi.** Valeurs courantes des jeux de rythme ; elles seront revues au S3 après le calibrage son/image.

## D6 — Les touches des lames (S2, 13/12/2026)
**Choix.** Q S D F J K L M sur un clavier AZERTY (les positions A S D F J K L ; en QWERTY) : quatre doigts par main,
posés sur la rangée du milieu, comme les deux mains sur le balafon.
