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

## D7 — Victoire et défaite (S3, 20/12/2026)
**Choix.** Défaite dès **8 notes ratées d'affilée** ; sinon, à la fin du morceau, victoire si au moins **60 %**
des notes sont réussies (parfaites + justes), défaite en dessous. Une partie finie n'accepte plus rien.
**Pourquoi.** 8 d'affilée laisse rater un passage difficile sans perdre ; 60 % demande de jouer plus de la
moitié du morceau. Valeurs à revoir avec les 3 testeurs (S5).

## D8 — Deux copies identiques de la logique (S3, 20/12/2026)
**Choix.** La `Partie` n'avance que par deux événements horodatés (frapper, avancer) et ne lit aucune horloge.
Une empreinte FNV-1a de tout l'état permet aux deux machines de vérifier qu'elles sont d'accord.
**Pourquoi.** Au jeu à deux, chaque machine a sa copie ; il suffit d'échanger les événements, pas l'état.

## D9 — Des sons calculés, et l'horloge du son (S3, 20/12/2026)
**Choix.** Les 8 lames, la musique (120 bpm) et les 5 bruitages sont synthétisés par `son/Synthese.cpp`.
Le temps du jeu est la position de lecture de la musique, lissée entre deux paquets audio (`son/HorlogeSon.h`).
**Pourquoi.** Aucun fichier son à trouver ni à créditer, le même son sur les deux machines ; et la règle du sujet :
le temps du jeu suit l'horloge du son. Sans carte son, un chronomètre prend le relais.

## D10 — La partie à deux (S3, 21/12/2026)
**Choix.** 4 manches ; à chaque manche, l'un pose une phrase de **6 frappes** jouée librement, l'autre la rejoue.
L'hôte pose aux manches 1 et 3, l'invité aux manches 2 et 4. Le gagnant a le plus de points en répondant.
Deux messages seulement : PHRASE (lames + temps relatifs) et SCORE ; UDP fiable et ordonné (NkConnectionManager).
**Pourquoi.** Les temps sont relatifs à la première frappe : la phrase est rejouée sur l'horloge de celui qui répond,
le retard du réseau ne change ni la phrase ni le jugement (il ne fait qu'attendre un peu plus).
Un message arrivé trop tôt est gardé jusqu'à son tour ; un message en double est ignoré.

## D11 — Le calibrage son/image (S3, 21/12/2026)
**Choix.** Un clic tous les 500 ms, joué comme une piste sur l'horloge du son ; le joueur frappe Espace sur ce qu'il
ENTEND ; on garde la **médiane** des 8 premiers écarts plausibles (±200 ms). Ce décalage est retiré de chaque
frappe et du dessin des notes. Touche C en solo, ou `--calibrer` ; `--decalage <ms>` le redonne (sauvegarde au S4).
**Pourquoi.** La médiane résiste à une frappe ratée. Le décalage absorbe tout ce qui retarde le joueur : la carte son
(22 ms mesurés), les enceintes, et la lecture de la frappe à l'image suivante (jusqu'à une image, ~17 ms).

## D12 — La sauvegarde : un texte versionné, un journal rejoué, une somme de contrôle (S4, 21/12/2026)
**Choix.** Un fichier texte (`sauvegarde.txt`, voir FORMAT.md) : version en tête, réglages, meilleurs scores, et la
partie en cours sous forme de **journal** (frappes et avancées qui ont changé l'état) avec l'**empreinte** de l'état.
Une somme FNV-1a en dernière ligne. Écriture par `.tmp` relu, puis rotation par renommage (`.bak`).
**Pourquoi.**
- Le texte se lit et se corrige à l'œil, comme les morceaux.
- Le journal profite du déterminisme déjà testé (test_deux_copies) : pas de copie de chaque note à maintenir quand la
  logique change. L'empreinte refuse une reprise qui ne redonnerait pas exactement le même état.
- La somme distingue un fichier coupé ou modifié d'un fichier juste. La rotation par renommage laisse toujours un
  fichier valide, quelle que soit la seconde où le jeu est tué (6 cas testés, voir FORMAT.md).
- Renommer plutôt que copier : une écriture disque de moins à chaque sauvegarde (voir MESURES.md, S4).
**Écarté.** Sauvegarder l'état complet de chaque note (plus gros, à changer à chaque évolution de Partie) ; écrire
directement sur l'ancien fichier (une coupure en plein milieu perd tout).

## D13 — Un seul fil de travail, avec une file dans l'ordre (S4, 23/12/2026)
**Choix.** `ecran/FilTravail.h` : un `NkThread`, une file protégée par `NkMutex`, un réveil par `NkConditionVariable`.
Il fabrique les sons et la musique (écran « Préparation des sons... ») et écrit la sauvegarde. Chaque tâche emporte une
**copie** de ses données ; pendant la fabrication des sons, le fil principal ne touche pas à `SonBalafon`.
**Pourquoi.**
- Fabriquer la musique arrêtait l'image environ 300 ms, écrire la sauvegarde ~12 ms par seconde (voir MESURES.md).
- Un seul fil garde l'ordre : deux sauvegardes ne s'écrivent jamais en même temps, la dernière déposée gagne.
- À la fermeture, le fil finit sa file avant de s'arrêter : la dernière sauvegarde n'est pas perdue.
**Le réseau.** NKNetwork a déjà son propre fil (`NkConnectionManager`) : on ne le double pas, le jeu relève les messages
reçus à chaque image. **Les images.** Le jeu n'en charge aucune (tout est dessiné) ; s'il en vient, elles passeront par là.
**Écarté.** `NkThreadPool` (plusieurs fils : l'ordre des sauvegardes ne serait plus garanti).

## D14 — L'éditeur de morceaux : une grille, et la logique hors de l'écran (S4, 23/12/2026)
**Choix.** Un clic sur la grille pose ou retire une note, calée sur 125, 250 ou 500 ms. La logique (grille, annuler,
rétablir) est dans `regles/EditeurMorceau.h`, testée sans fenêtre ; `ecran/EcranEditeur.h` ne fait que dessiner avec NKGui.
On ne joue que sur un morceau **enregistré**, pour que les records aillent avec le fichier.
**Pourquoi.** Les pas tombent sur l'accompagnement à 120 bpm (500 ms = un temps). L'ancien fichier est gardé en `.bak`.
**À savoir.** L'enveloppe `NkCanvasGuiApp` du kit ne transmet pas la souris ni le clavier à NKGui : `EcranEditeur::Transmettre` le fait.

## D15 — Les frappes dans le vide comptent dans la réussite (S5, 30/12/2026)
**Le défaut.** Une frappe dans le vide ne coûtait rien : frapper les 8 lames 10 fois par seconde, sans écouter, touchait
toutes les notes et donnait la victoire. Vérifié par un test avant la correction (`tests/test_partie.cpp`, « marteler »).
**Choix.** Une frappe vide est tolérée par note jouée ; au-delà, chacune pèse comme une note ratée dans le taux de
réussite (seuil de victoire inchangé : 60 %). Les frappes d'avant la première note ne comptent pas.
**Pourquoi.** Un débutant qui double ses frappes ou se trompe de lame n'est pas puni ; marteler fait perdre.
**Sauvegarde.** Le format ne change pas : le journal notait déjà toutes les frappes. Une partie en cours enregistrée
avant ce changement se reprend si elle n'a pas de frappe vide ; sinon la reprise est refusée, sans perdre les réglages.
**Limite.** Le score et la série ne changent pas : marteler rapporte encore des points, donc un record possible, et le
mode à deux compare des scores. À revoir avec les retours des testeurs.
**Écarté.** Casser la série à chaque frappe vide (trop dur), retirer des points (changerait les records enregistrés).

## D16 — La phrase de l'autre est rejouée avant la réponse (S5, 30/12/2026)
**Choix.** Nouvelle phase « écouter » entre la réception et la réponse : un silence de 1 s, puis le jeu rejoue la phrase
(son et lames animées), sans montrer les notes qui tombent ; elles tombent ensuite, pendant la réponse.
**Pourquoi.** C'est le principe question-réponse : on entend, puis on rejoue. La phrase arrive entière, avec ses temps
relatifs, et chaque note est jouée quand l'horloge locale atteint son temps : la latence décale le début, jamais le
rythme. Testé avec 0, 80, 400 et 3000 ms de retard (`tests/test_duel.cpp`). Le format des messages ne change pas.
**Écarté.** Envoyer chaque note dès qu'elle est frappée : les variations du réseau s'entendraient dans le rythme.

## D17 — Les frappes d'une phrase sont datées par un chronomètre (S5, 30/12/2026)
**Le défaut.** Elles l'étaient par l'horloge du son, qui s'arrête à la fin de la musique (40,5 s). Après une longue
réflexion, les 6 notes tombaient au même instant : phrase de 0 ms, impossible à rejouer (mesuré, voir MESURES.md).
**Choix.** Un `NkChrono` date les frappes ; la musique repart toutes les 20 mesures pendant la composition. Le jugement
des réponses reste sur l'horloge du son : là, la musique dure toujours plus que la phrase.
