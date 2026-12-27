# Équipe — « Le balafon, à deux » (AN2-J09)

RIHEN Academy · ANI-2053 · classe AN2 · projet de décembre, piste jeu
Projet du 30/11/2026 au 10/01/2027 à 23 h 59 (heure de Douala) · dépôt : `manonnathan/balafon-a-deux`

## Les rôles
| | Nathan (A) — logique, son, sauvegarde | Igor (B) — écran, éditeur, réseau |
|---|---|---|
| Membre | ASSAKO MANON KARIM NATHAN | TENDA FOPA IGOR LOIC |
| Modules | `regles/`, `son/`, `tests/`, `FORMAT.md` | `ecran/`, `reseau/`, `ressources/`, éditeur NKGui |
| Point difficile | Le temps du jeu calé sur l'horloge du son ; le jugement des notes à la milliseconde (parfaite, juste, ratée) | Le calibrage du décalage son/image ; la phrase de l'autre joueur rejouée à son rythme malgré le retard du réseau |

## Le travail par jalon
| Jalon | Nathan (A) | Igor (B) |
|---|---|---|
| S1 · 30/11 – 06/12 | FICHE.md ; les objets de la logique (note, lame, morceau) ; le test console qui rejoue 10 étapes | EQUIPE.md ; DECISIONS.md ; l'espace Jenga qui construit chez les deux membres |
| S2 · 07/12 – 13/12 | Le lecteur de morceaux (temps, lame) ; le jugement parfaite/juste/ratée et ses tests ; première mesure du temps d'image | La fenêtre, le balafon et les notes qui arrivent ; les touches sur les lames ; 1 animation ; le score en NKFont ; première mesure du temps d'image |
| S3 · 14/12 – 20/12 | La logique complète (score, victoire, défaite) ; le son de chaque lame, une musique, 5 bruitages ; deux copies de la logique identiques | L'écran de calibrage ; le réseau local (l'un accueille, l'autre rejoint) ; une première partie à deux en question-réponse |
| S4 · 21/12 – 27/12 | La sauvegarde versionnée (FORMAT.md), la reprise, l'essai de la fermeture brutale ; volume et coupure du son enregistrés | Le fil de travail NKThreading (chargements, réseau) ; l'éditeur de morceaux NKGui ; une décision dans DECISIONS.md |
| S5 · 28/12 – 03/01 | Les 3 testeurs hors de la classe et docs/TESTS.md ; une correction logique ou son | La phrase de l'autre rejouée malgré la latence ; une correction écran ou réseau |
| S6 · 04/01 – 10/01 | Les mesures finales (temps d'image, chargement, mémoire) ; RAPPORT.md (sa part) | Le zip Release testé sur une autre machine ; latence et volume réseau mesurés ; la vidéo ; l'étiquette v1.0 |

## Nos règles de travail
- Chacun pousse au moins un commit utile (10 lignes ou plus) par semaine, au plus tard le samedi soir.
- Chacun relit le travail de l'autre avant chaque fusion.
- Chacun tient son journal : `journal/<matricule>.md`, une entrée par semaine.
- Les adresses e-mail de commit sont déclarées sur le portail.
