# Fiche du jeu — « Le balafon, à deux »

RIHEN Academy · ANI-2053 · classe AN2 · projet de décembre, piste jeu · sujet **AN2-J09**
Équipe : ASSAKO MANON KARIM NATHAN (A) · TENDA FOPA IGOR LOIC (B)

## En une phrase
Un jeu de rythme sur un balafon dessiné : les notes descendent vers les lames, le joueur frappe la bonne
lame au bon moment, et chaque frappe est jugée à la milliseconde.

## Le joueur
| Question | Réponse |
|---|---|
| Qui joue ? | Un joueur seul, ou deux joueurs sur deux machines du même réseau local |
| Que fait-il ? | Il frappe les lames (une touche par lame) quand une note arrive sur la ligne de frappe |
| Que voit-il ? | Le balafon de face, les notes qui arrivent, le jugement de chaque frappe, le score |
| Qu'entend-il ? | Le son de chaque lame frappée (NKAudio), une musique, des bruitages |

## Les objets du jeu
| Objet | Rôle |
|---|---|
| **Lame** | Une touche du balafon : un indice (0 = la plus grave), un nom, une touche du clavier |
| **Note** | Une lame à frapper à un instant précis du morceau (en millisecondes) ; son état : à venir, parfaite, juste, ratée |
| **Morceau** | Un titre et la liste des notes, rangée par temps ; lu depuis un fichier texte (`temps lame` par ligne, voir FORMAT.md) |

## Le jugement d'une frappe
Écart entre l'instant de la frappe et l'instant de la note, mesuré sur l'horloge du son :

| Jugement | Écart (valeurs de départ, à régler au calibrage) |
|---|---|
| Parfaite | ≤ 40 ms |
| Juste | ≤ 100 ms |
| Ratée | au-delà, ou note passée sans frappe |

## À deux, en question-réponse
1. Le premier joueur joue une phrase (quelques notes).
2. La phrase est envoyée à l'autre machine (NKNetwork).
3. Le second joueur la rejoue à son rythme ; la machine compare.
4. On inverse les rôles. Le retard du réseau n'entre pas dans le jugement : chaque phrase est rejouée
   avec ses propres temps.

## Règles techniques du cadre
- Le temps du jeu suit **l'horloge du son**, pas un pas de temps fixe.
- La logique (`regles/`) n'utilise ni NKWindow, ni NKCanvas, ni NKAudio, ni NKNetwork : elle se teste en console.
- Un écran de calibrage règle le décalage entre le son et l'image.
- Un éditeur de morceaux (NKGui) écrit les fichiers texte.

## Fin de partie
- **Victoire** : le morceau est fini avec un taux de notes réussies (parfaites + justes) suffisant
  (60 %). Les frappes dans le vide en trop comptent comme des ratées (D15).
- **Défaite** : trop de notes ratées d'affilée.
- Les seuils exacts seront fixés au S3 (logique complète) et notés dans DECISIONS.md.
