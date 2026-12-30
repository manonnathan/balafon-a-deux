# Le balafon, à deux

Jeu de rythme sur un balafon dessiné : les notes descendent vers les lames, on frappe la bonne lame au bon
moment, et chaque frappe est jugée à la milliseconde (**parfaite**, **juste**, **ratée**). À deux, en réseau
local, en question-réponse : l'un joue une phrase, l'autre la rejoue.

RIHEN Academy · ANI-2053 · classe AN2 · projet de décembre, piste jeu · sujet **AN2-J09**
Équipe : ASSAKO MANON KARIM NATHAN (A) · TENDA FOPA IGOR LOIC (B) — voir [EQUIPE.md](EQUIPE.md)

## Où en est le jeu
| Jalon | Fait |
|---|---|
| S1 | Fiche du jeu, objets de la logique (lame, note, morceau), test console de 10 étapes, espace Jenga |
| S2 | Lecteur de morceaux, jugement parfaite/juste/ratée et ses tests, fenêtre avec le balafon et les notes, touches, animations, score en NKFont, première mesure du temps d'image |
| S3 | Logique complète (victoire, défaite), deux copies identiques, son des lames, musique, 5 bruitages, temps du jeu sur l'horloge du son ; écran de calibrage, réseau local, partie à deux en question-réponse |
| S4 | Sauvegarde versionnée, reprise d'une partie après une fermeture brutale, volume et coupure du son enregistrés ; fil de travail (sons et sauvegarde), éditeur de morceaux |
| S5 (en cours) | À deux, la phrase de l'autre est rejouée avant la réponse, quelle que soit la latence ; on peut réfléchir longtemps avant de composer ; marteler toutes les lames ne fait plus gagner ; protocole des essais avec 3 testeurs ([docs/TESTS.md](docs/TESTS.md)) |
| S6 | Voir [EQUIPE.md](EQUIPE.md) |

## Ce qu'il faut
- **NKCode 1.7.1** (Jenga et le compilateur clang-mingw).
- **Kit NKCanvasReseau 1.1.0**, à copier dans `Kits\NKCanvasReseau\` à la racine du dépôt (ou dans
  `%LOCALAPPDATA%\Jenga\kits\`). Le kit n'est pas dans le dépôt (83 Mo).
- Windows 64 bits.

## Construire
À la racine du dépôt :

```powershell
<NKCode>\tools\jenga.cmd build --config Debug
```

Les programmes sont dans `Build\Bin\Debug-Windows\<projet>\`.

## Jouer
À lancer **depuis la racine du dépôt** (le morceau est cherché à partir de là) :

```powershell
.\Build\Bin\Debug-Windows\balafon\balafon.exe
```

| Touche (AZERTY) | Action |
|---|---|
| Q S D F J K L M | Frapper les lames 0 (grave) à 7 (aiguë) |
| Espace | Recommencer le morceau |
| Échap | Quitter |
| R | Reprendre la partie interrompue (après une fermeture du jeu) |
| E | Ouvrir l'éditeur de morceaux (en solo) |
| X | Couper ou remettre le son (gardé dans la sauvegarde) |
| Flèches haut/bas | Volume de la musique, par 10 % |

| Option | Effet |
|---|---|
| `--calibrer` | Commence par le calibrage son/image (aussi touche **C** en solo) |
| `--editer` | Commence par l'éditeur de morceaux |
| `--decalage <ms>` | Redonne un décalage déjà mesuré |
| `--accueillir [port]` | À deux : j'accueille la partie (port 7777 par défaut) |
| `--rejoindre <ip> [port]` | À deux : je rejoins la partie de l'autre (son adresse : `ipconfig` chez lui) |
| `--auto` | Un automate joue (essais et mesures) ; les touches des lames sont ignorées |
| `--attente <ms>` | Avec `--auto`, à deux : attend avant de composer sa première phrase |
| `--sauvegarde <chemin>` | Fichier de sauvegarde (défaut : `sauvegarde.txt`) |
| `--reprendre` | Reprend tout de suite la partie interrompue |
| `--morceau <chemin>` | Joue un autre morceau (par défaut `ressources/morceaux/premier.txt`) |
| `--images N` | S'arrête seul après N images et écrit la mesure du temps d'image dans le journal |

Le dorsal graphique se choisit avec la variable `NK_GFX_BACKEND` (`dx11`, `opengl`, `vulkan`, `software`…).

## Tester
Les tests console de la logique (`regles/`), sans fenêtre :

```powershell
tests\lancer_tests.bat <NKCode>\tools\jenga.cmd
```

Le script construit le projet, lance les 11 tests, puis rend **0 si tout passe**.

## Écrire un morceau
**Avec l'éditeur** : touche **E** (ou `--editer`).
- Un clic sur la grille pose ou retire une note ; la molette ou « Position » déplace la vue.
- « Ecouter » joue depuis la mesure affichée, « Jouer » lance une partie sur le morceau enregistré.
- Pour un nouveau morceau, change le nom dans « Fichier » avant « Enregistrer ».
- Ctrl+S enregistre, Ctrl+Z annule, Ctrl+Y rétablit, Échap revient au jeu.

**À la main** : Un fichier texte, une note par ligne : `temps_en_ms lame`. Le format complet est dans [FORMAT.md](FORMAT.md).

```text
titre Mon morceau
0     0
500   2
500   4      # un accord
```

## Le dépôt
| Dossier ou fichier | Contenu | Qui |
|---|---|---|
| `regles/` | La logique : lames, notes, morceau, lecteur, juge. Sans fenêtre, son ni réseau | A |
| `tests/` | Les tests console et leur script | A |
| `son/` | Le son des lames, la musique, les bruitages (S3) | A |
| `ecran/` | La fenêtre, le dessin du balafon et des notes | B |
| `reseau/` | Le jeu à deux en réseau local (S3) | B |
| `ressources/` | Les morceaux, puis les sons et images | B |
| `docs/` | [FICHE.md](docs/FICHE.md), [TESTS.md](docs/TESTS.md) | A |
| `balafon.jenga` | L'espace Jenga | B |

## Documents
[EQUIPE.md](EQUIPE.md) · [DECISIONS.md](DECISIONS.md) · [FORMAT.md](FORMAT.md) · [MESURES.md](MESURES.md) ·
[CREDITS.md](CREDITS.md) · [docs/FICHE.md](docs/FICHE.md)

## Règles du cadre
- Le moteur NK seulement : ni SDL, SFML, raylib, Dear ImGui, Qt, ni bibliothèque de son ou de réseau extérieure,
  et pas de bibliothèque standard du C++ là où le moteur a l'équivalent.
- Le temps du jeu suit une horloge, jamais un pas fixe (l'horloge du son à partir du S3).
- Tout ce qu'un outil a produit, Claude compris, est déclaré dans [CREDITS.md](CREDITS.md).
