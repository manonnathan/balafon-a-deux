# Crédits

Tout ce que l'équipe n'a pas fait elle-même, y compris ce qu'un outil a produit.

## Moteur et outils
| Quoi | Origine |
|---|---|
| NKCode 1.7.1 (Jenga, compilateur clang-mingw) | Rihen |
| Kit NKCanvasReseau 1.1.0 (construit le 2026-12-11 22:56) : NKCanvas, NKGui, NKFont, NKAudio, NKTime… | Rihen (TEUGUIA TADJUIDJE Rodolf Séderis) |
| Police DroidSans (embarquée dans NKFont) | Fournie par le kit |

## Sons
Tous les sons du jeu (8 lames, musique, 5 bruitages) sont **calculés par le code** de `son/Synthese.cpp` :
aucun fichier son extérieur.

## Assistant de code : Claude (Anthropic), via Claude Code
| Date | Fichiers | Ce que Claude a fait | Relu par |
|---|---|---|---|
| 13/12/2026 | `docs/FICHE.md`, `regles/Lame.*`, `regles/Note.*`, `regles/Morceau.*`, `tests/test_etapes.cpp`, `tests/lancer_tests.bat` | Premier jet du S1 de Nathan, à partir de la répartition des jalons | Nathan |
| 13/12/2026 | `EQUIPE.md`, `DECISIONS.md`, `balafon.jenga`, `.gitignore` | Premier jet du S1 d'Igor, à la demande de Nathan pendant l'absence d'Igor | Igor (à faire) |
| 13/12/2026 | `regles/LecteurMorceau.*`, `regles/Juge.*`, `tests/Verif.h`, `tests/test_lecteur.cpp`, `tests/test_juge.cpp`, `tests/donnees/`, `FORMAT.md` | Premier jet du S2 de Nathan : lecteur de morceaux, jugement parfaite/juste/ratée et leurs tests | Nathan |
| 13/12/2026 | `ecran/main.cpp`, `ecran/Balafon2D.*`, `ressources/morceaux/premier.txt`, projet `balafon` de `balafon.jenga` | Premier jet du S2 d'Igor : fenêtre, balafon dessiné, notes, touches, animations, score en NKFont | Igor (à faire) |
| 13/12/2026 | `README.md` | Rédaction du premier jet | Nathan et Igor |
| 13/12/2026 | `MESURES.md` | Lancement des mesures et rédaction du tableau (chiffres relevés sur la machine de Nathan) | Nathan |
| 20/12/2026 | `regles/Partie.*`, `tests/test_partie.cpp`, `tests/test_deux_copies.cpp` | Premier jet du S3 de Nathan : logique complète (score, victoire, défaite), deux copies identiques et leurs tests | Nathan |
| 20/12/2026 | `son/` (`Synthese.*`, `HorlogeSon.*`, `SonBalafon.*`), `tests/test_son.cpp` | Premier jet du S3 de Nathan : synthèse des sons des lames, de la musique et des 5 bruitages ; horloge du jeu calée sur le son | Nathan |
| 20/12/2026 | `ecran/main.cpp` (branchement), `balafon.jenga`, `tests/lancer_tests.bat` | Branchement de la Partie et du son dans la fenêtre ; ajout des nouveaux tests | Nathan, Igor (à faire) |
| 21/12/2026 | `reseau/` (`Messages.*`, `Duel.*`, `Liaison.*`), `regles/Calibrage.*`, `ecran/main.cpp` (modes calibrage et à deux), `son/` (métronome, piste gardée en mémoire), `tests/test_duel.cpp`, `tests/test_calibrage.cpp` | Premier jet du S3 d'Igor : écran de calibrage son/image, réseau local (accueillir, rejoindre), partie à deux en question-réponse. **Commité par Nathan**, à sa demande, pendant l'absence d'Igor | Nathan, Igor (à faire) |
| 21/12/2026 | `regles/Sauvegarde.*`, `tests/test_sauvegarde.cpp`, section 2 de `FORMAT.md` | Premier jet du S4 de Nathan : sauvegarde versionnée avec somme de contrôle, écriture sûre (.tmp, .bak), reprise par journal rejoué, essais de fermeture brutale | Nathan |
| 21/12/2026 | `ecran/main.cpp` (branchement de la sauvegarde, touches R, X, haut/bas, automate solo), `son/SonBalafon.*` (volume appliqué en direct) | Branchement de la sauvegarde, du volume et de la coupure du son dans le jeu | Nathan, Igor (à faire) |
| 23/12/2026 | `ecran/FilTravail.*`, `ecran/EcranEditeur.*`, `regles/EditeurMorceau.*`, `regles/EcrivainMorceau.*`, `Morceau::Retirer`, `son/SonBalafon.*` (fabrication séparée), `ecran/main.cpp` (branchement), `tests/test_fil.cpp`, `tests/test_editeur.cpp`, D13 et D14 | Premier jet du S4 d'Igor : fil de travail NKThreading, éditeur de morceaux NKGui, décisions, tests et mesures. **Commité par Nathan**, à sa demande, pendant l'absence d'Igor | Nathan (à faire), Igor (à faire) |
| 30/12/2026 | `regles/Partie.*`, `tests/test_partie.cpp`, D15, `docs/TESTS.md` | Premier jet du S5 de Nathan : frappes dans le vide comptées dans la réussite, et ses tests ; protocole et fiches vides pour les 3 testeurs (les essais sont faits par l'équipe) | Nathan (à faire) |
| 30/12/2026 | `reseau/Duel.*`, `ecran/main.cpp` (écoute, chronomètre, `--attente`), `tests/test_duel.cpp`, D16 et D17, mesures S5 | Premier jet du S5 d'Igor : phrase de l'autre rejouée malgré la latence, correction du temps figé après 40 s. **Commité par Nathan**, à sa demande | Nathan (à faire), Igor (à faire) |
