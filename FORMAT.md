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

## 2. La sauvegarde — S4
À écrire au S4 : sauvegarde versionnée (numéro de version en tête), reprise, essai de la fermeture brutale,
volume et coupure du son.
