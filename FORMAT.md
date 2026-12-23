# Formats de fichiers

## 1. Le morceau (`.txt`) — S2
Lu par `regles/LecteurMorceau.h` ; écrit à la main ou par l'éditeur NKGui (S4).

```text
# Une ligne qui commence par # est un commentaire.
titre Le premier morceau
0     0
500   2
500   4      # deux notes au même instant : un accord
1000  7
```

| Ligne | Règle |
|---|---|
| `# ...` | Commentaire, ignoré (aussi en fin de ligne, après une note) |
| vide | Ignorée |
| `titre <texte>` | Le titre du morceau (blancs autour retirés) ; facultatif |
| `<temps> <lame>` | Une note : temps en **millisecondes entières** depuis le début du morceau, lame de `0` (la plus grave) à `7` |

- Séparateurs : espaces ou tabulations ; fins de ligne `\n` ou `\r\n`.
- Les notes peuvent être dans le désordre : le morceau les range par temps (à temps égal, l'ordre du fichier est gardé).
- La **première ligne fausse arrête la lecture**, et le lecteur donne son numéro et la raison :

| Erreur | Exemple |
|---|---|
| `ChampManquant` | `500` (pas de lame) |
| `NombreInvalide` | `-5 1`, `12a 1`, `tempo 120` |
| `LameHorsBalafon` | `0 8` |
| `TropDeChamps` | `0 1 2` |
| `MorceauVide` | aucune note dans le fichier |
| `FichierIntrouvable` | chemin faux ou fichier vide |

**Écrit par l'éditeur** (`regles/EcrivainMorceau.h`) : une ligne de commentaire, le titre, puis les notes dans l'ordre du temps.
Les commentaires d'un fichier écrit à la main ne sont **pas** gardés ; l'ancienne version reste à côté, en `.bak`.

## 2. La sauvegarde (`sauvegarde.txt`) — S4
Code : `regles/Sauvegarde.h`. Tests : `tests/test_sauvegarde.cpp`. Le chemin se change avec `--sauvegarde <chemin>`.

```text
# Le balafon, a deux : sauvegarde (format decrit dans FORMAT.md). Ne pas modifier a la main :
# la derniere ligne est une somme de controle, un fichier change est refuse.
balafon-sauvegarde 1
volume_musique 60
volume_effets 90
coupe 0
calibre 1
decalage 45
meilleur 2800 ressources/morceaux/premier.txt
partie 4050 fc6dbbc2fc83bf40 ressources/morceaux/premier.txt
f 0 15
f 1 515
a 1110
f 3 1515
fin 4cb1979f
```

| Ligne | Sens | Valeurs |
|---|---|---|
| `balafon-sauvegarde N` | **Version du format**, toujours la 1re ligne utile | `N` = 1 aujourd'hui |
| `volume_musique`, `volume_effets` | Volumes en % | 0 à 100 |
| `coupe` | Son coupé (touche X) | 0 ou 1 |
| `calibre`, `decalage` | Un calibrage a été fait ; décalage son/image retiré des frappes | 0/1 ; −500 à 500 ms |
| `meilleur S chemin` | Meilleur score d'un morceau (le chemin est la fin de la ligne : il peut contenir des espaces) | une ligne par morceau |
| `partie T empreinte chemin` | Une partie solo **en cours** : instant du morceau `T` (ms) et empreinte de l'état (16 chiffres hexadécimaux) | au plus une |
| `f lame t` | Journal : une frappe, dans l'ordre | lame 0–7, temps en ms |
| `a t` | Journal : une avancée du temps qui a changé l'état (une note ratée, la fin) | temps en ms |
| `fin XXXXXXXX` | **Somme de contrôle** FNV-1a 32 bits de tous les octets qui la précèdent | dernière ligne |

**Lecture.**
- Lignes vides et commentaires `#` ignorés.
- Une **version plus récente** que le jeu est refusée (`VersionTropRecente`) ; un mot-clé inconnu est ignoré, pour qu'un
  ajout de la même version reste lisible.
- Une valeur hors bornes, une lame hors balafon ou une ligne `f`/`a` avant `partie` donnent `LigneInvalide` (avec le
  numéro de ligne).
- Une somme fausse (fichier modifié, fins de ligne changées) donne `SommeFausse`.
- Pas de ligne `fin` (écriture coupée) : `Tronquee`.
- Dans tous ces cas, rien n'est gardé du fichier.

**Reprise.** La partie n'est pas recopiée : son journal est **rejoué** sur le morceau (la logique est déterministe), et
l'état obtenu doit avoir l'empreinte enregistrée, sinon la reprise est refusée. Le jeu repart 2 s avant `T`, le temps
de voir les notes arriver.

**Écriture sûre**, à chaque seconde de jeu où quelque chose a changé, et à la sortie :
1. le nouveau texte est écrit dans `sauvegarde.txt.tmp`, puis relu et comparé ;
2. l'ancien `sauvegarde.txt`, s'il est valide, est renommé en `sauvegarde.txt.bak` ;
3. le `.tmp` est renommé en `sauvegarde.txt`.

Au chargement, le jeu prend le premier fichier **valide** parmi `.tmp`, le principal et `.bak`. Un `.tmp` complet
n'existe que si l'écriture a été coupée entre les étapes 1 et 3 : c'est alors le plus récent.

| Coupure pendant… | Fichiers restants | Chargé |
|---|---|---|
| l'étape 1 | `.tmp` incomplet, principal, `.bak` | principal (le `.tmp` a une somme fausse ou pas de `fin`) |
| entre 1 et 2 | `.tmp` complet, principal, `.bak` | `.tmp` |
| entre 2 et 3 | `.tmp` complet, `.bak` | `.tmp` |
| après 3 | principal, `.bak` | principal |
| principal abîmé | principal abîmé, `.bak` | `.bak` |
| rien de valide | — | réglages par défaut, et le journal le dit |
