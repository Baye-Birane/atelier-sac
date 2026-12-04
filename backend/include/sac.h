#ifndef SAC_H
#define SAC_H

#define MAX_SACS 10
#define LEN_REF 20
#define LEN_TEXTE 50

/* Donnees descriptives d'un modele de sac et quantite disponible. */
typedef struct {
    char reference[LEN_REF];
    char nom[LEN_TEXTE];
    char marque[LEN_TEXTE];
    char couleur[LEN_TEXTE];
    float prix;
    int quantite;
} Sac;

typedef struct Stock Stock;

/* Les fonctions modifient le catalogue en mémoire. La persistance est gérée
 * par le module stock/fichier. Elles renvoient 1 en cas de succès, 0 sinon. */
int sacEstValide(const Sac *sac);
/* Operations du catalogue en memoire : 1 en cas de succes, 0 sinon. */
int ajouterSac(Stock *stock, const Sac *sac);
/* Renvoie l'indice du sac trouve, ou -1 si la reference est absente. */
int trouverSac(const Stock *stock, const char *reference);
int modifierSac(Stock *stock, const char *reference, const Sac *modifications);
int supprimerSac(Stock *stock, const char *reference);

#endif
