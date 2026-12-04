# Préparation de la soutenance — Atelier SAC

## Présentation en une phrase

Atelier SAC est une application en C avec une interface ncurses qui gère un catalogue de sacs, les quantités par référence, leur persistance dans des fichiers et quelques statistiques.

## Déroulé proposé

1. Présenter le besoin : consulter et gérer les sacs et leur disponibilité.
2. Montrer le modèle `Sac`, puis `Stock`, qui contient un tableau de dix sacs et son nombre d'éléments.
3. Expliquer le rôle des modules : catalogue (`sac`), stock et fichiers (`stock`, `fichier`), écran (`ihm`), statistiques, puis `main` qui relie le tout.
4. Faire une démonstration : ajouter un sac, le modifier, rechercher sa référence, ajouter/retirer une quantité, afficher les statistiques, quitter puis relancer pour montrer la sauvegarde.
5. Présenter les choix et limites : tableau de taille fixe, fichiers texte séparés par des points-virgules, seuil d'alerte de dix unités, interface clavier ncurses.

## Répartition de l'équipe

- **Souleymane** : interface ncurses (`backend/src/ihm.c`, `backend/include/ihm.h`).
- **Gaëlle** : structure et opérations du catalogue (`backend/src/sac.c`, `backend/include/sac.h`).
- **Saliou** : gestion du stock, sauvegarde et historique (`backend/src/stock.c`, `backend/src/fichier.c` et leurs en-têtes).
- **Birane** : intégration générale, programme principal et statistiques (`backend/src/main.c`, `backend/src/statistiques.c` et leurs en-têtes).

## Parcours d'une action

Quand l'utilisateur ajoute un sac, `main.c` demande les informations avec le formulaire ncurses. `ajouterSacAuStock` vérifie le catalogue en mémoire, puis appelle la sauvegarde. Un mouvement de quantité suit le même principe et ajoute une entrée à `data/transactions.txt`.

Au démarrage, `initialiserStock` charge `data/stock.txt`. Les statistiques sont calculées depuis le stock présent en mémoire ; elles ne sont pas stockées séparément.

## Questions à préparer

- Pourquoi la quantité appartient-elle à chaque référence ? Pour connaître la disponibilité de chaque modèle ; le total global se calcule en additionnant les quantités.
- Pourquoi `Stock` contient-il un tableau et un compteur ? Le tableau réserve la capacité maximale ; le compteur indique combien de cases sont utilisées.
- Pourquoi séparer `sac.c` et `stock.c` ? Le catalogue gère les données en mémoire ; le stock coordonne les changements avec les fichiers et l'historique.
- Que fait le programme si le fichier de stock n'existe pas ? Il démarre avec un catalogue vide.
- Que signifie une erreur d'historique après une sauvegarde ? Le stock a été enregistré, mais la trace du mouvement n'a pas pu être ajoutée.
- Quelles sont les limites actuelles ? Dix références au maximum, stockage texte local et interface dépendante de ncurses.

## Vérification avant la démonstration

- Compiler avec `make` et vérifier qu'aucune erreur n'est affichée.
- Lancer `./atelier-sac` depuis le dossier du projet.
- Vérifier les touches affichées à l'écran et préparer quelques données de démonstration.
- Vérifier que le terminal est assez grand et que ncurses est installé.
