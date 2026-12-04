# Atelier SAC

Atelier SAC est une application en C qui permet de gérer un catalogue de sacs, les quantités disponibles et l'historique des mouvements. L'application utilise une interface en terminal avec ncurses.

## Fonctionnalités

- Ajouter, afficher, rechercher, modifier et supprimer un sac.
- Enregistrer une quantité pour chaque référence et calculer le total des unités.
- Ajouter ou retirer des unités, avec contrôle du stock disponible.
- Sauvegarder le catalogue et conserver les mouvements dans un historique.
- Afficher le nombre de références, le nombre total d'unités, les alertes de stock faible et la valeur totale.

Le catalogue accepte au maximum dix références (`MAX_SACS`). Un sac contient une référence, un nom, une marque, une couleur, un prix et une quantité.

## Organisation du code

| Fichier | Responsabilité | Fonctions principales |
|---|---|---|
| `backend/include/sac.h`, `backend/src/sac.c` | Modèle `Sac` et opérations en mémoire | `sacEstValide`, `ajouterSac`, `trouverSac`, `modifierSac`, `supprimerSac` |
| `backend/include/stock.h`, `backend/src/stock.c` | Stock, quantités et sauvegarde des opérations | `initialiserStock`, `ajouterSacAuStock`, `entreeStock`, `sortieStock` |
| `backend/include/fichier.h`, `backend/src/fichier.c` | Lecture et écriture des données | `chargerStock`, `sauvegarderCatalogue`, `enregistrerTransaction` |
| `backend/include/ihm.h`, `backend/src/ihm.c` | Affichage ncurses et formulaires | `ihm_afficher_tableau_stock`, formulaires d'ajout et de modification |
| `backend/include/statistiques.h`, `backend/src/statistiques.c` | Calcul des indicateurs | `calculerStatistiquesStock` |
| `backend/src/main.c` | Boucle principale et lien entre l'écran et les modules | Traitement des touches, opérations et messages |

Les fonctions de `sac.c` modifient le catalogue en mémoire. Les fonctions de `stock.c` coordonnent ensuite la sauvegarde et l'historique. `main.c` reçoit les actions de l'utilisateur et appelle les bons modules.

## Données enregistrées

`data/stock.txt` contient une ligne par sac, au format :

```text
reference;nom;marque;couleur;prix;quantite
```

`data/transactions.txt` conserve les créations, suppressions et mouvements de quantité avec leur date. Ces fichiers sont créés par l'application lors des sauvegardes. Ils ne sont pas inclus dans Git.

## Compilation et lancement

Pré-requis : GCC, GNU Make et la bibliothèque ncurses (ncursesw sur les systèmes qui la séparent).

```sh
make
./atelier-sac
```

Sous Windows, lancer `atelier-sac.exe` depuis le terminal du projet après compilation avec un environnement GCC/Make compatible et ncurses.

L'interface a besoin d'un terminal d'au moins 73 colonnes sur 15 lignes. Si le panneau est plus petit, agrandissez-le ; l'écran se redessine après un redimensionnement.

Pour supprimer les fichiers produits par la compilation :

```sh
make clean
```

## Commandes dans l'application

| Touche | Action |
|---|---|
| Flèches haut/bas | Choisir un sac |
| `A` | Ajouter un sac |
| `M` | Modifier les informations d'un sac |
| `S` | Supprimer le sac sélectionné |
| `R` | Rechercher une référence |
| `+` / `-` | Ajouter / retirer des unités |
| `T` | Afficher les statistiques |
| `?` | Afficher l'aide |
| `Q` | Quitter |

## Répartition du travail

| Étudiant | Partie réalisée |
|---|---|
| Souleymane | Interface utilisateur ncurses (`ihm.h`, `ihm.c`) |
| Gaëlle | Catalogue des sacs (`sac.h`, `sac.c`) |
| Saliou | Gestion du stock et persistance (`stock.h`, `stock.c`, `fichier.h`, `fichier.c`) |
| Birane | Intégration générale et statistiques (`main.c`, `statistiques.h`, `statistiques.c`) |
