# Atelier SAC

Application en C de gestion de stock de sacs, avec une interface terminal basée sur ncurses.

## Fonctionnalités prévues

- Interface utilisateur en mode texte avec ncurses.
- Gestion des sacs et du stock.
- Sauvegarde et chargement des données dans des fichiers.
- Calcul de statistiques.

Les modules sont actuellement des fichiers squelettes. Les structures `Sac` et `Stock`, les fonctions métier et le point d'entrée seront définis par l'équipe. Le Makefile compile les fichiers objets ; l'édition de liens vers un exécutable attend l'implémentation de `main.c`.

## Organisation

- `backend/include/` : interfaces des modules (`.h`).
- `backend/src/` : implémentations (`.c`).
- `data/` : fichiers de données utilisés à l'exécution.
- `tests/` : tests du projet.

## Répartition des responsabilités

| Membre | Fichiers | Responsabilité |
|---|---|---|
| Étudiant 1 | `backend/include/ihm.h`, `backend/src/ihm.c` | Interface ncurses |
| Étudiant 2 | `backend/include/sac.h`, `backend/src/sac.c` | Gestion des sacs |
| Étudiant 3 | `backend/include/stock.h`, `backend/src/stock.c`, `backend/include/fichier.h`, `backend/src/fichier.c` | Gestion du stock et des fichiers |
| Chef de projet | `backend/include/statistiques.h`, `backend/src/statistiques.c`, `backend/src/main.c` | Statistiques, point d'entrée et intégration |

## Outils

- GCC et GNU Make.
- Bibliothèque ncurses.

Compiler les fichiers objets avec `make` et les supprimer avec `make clean`. L'édition de liens finale sera activée lorsque les modules et le point d'entrée seront implémentés.
