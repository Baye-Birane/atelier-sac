#ifndef STOCK_H
#define STOCK_H

#include <stddef.h>
#include "sac.h"

#define SEUIL_STOCK_FAIBLE 10

struct Stock {
    /* Tableau fixe : le projet peut contenir au maximum MAX_SACS modeles. */
    Sac sacs[MAX_SACS];
    size_t nombre;
};

enum {
    STOCK_ECHEC = 0,
    STOCK_OK = 1,
    STOCK_HISTORIQUE_ECHEC = -1
};

/* Charge le catalogue depuis data/stock.txt. Un fichier absent donne un stock
 * vide. Retourne 1 si le chargement est valide, 0 en cas d'erreur. */
int initialiserStock(Stock *stock);
int sauvegarderStock(const Stock *stock);
/* Ces operations du catalogue mettent aussi a jour le fichier de stock. */
int ajouterSacAuStock(Stock *stock, const Sac *sac);
int modifierSacDansStock(Stock *stock,
                         const char *reference,
                         const Sac *modifications);
int supprimerSacDuStock(Stock *stock, const char *reference);

/* Modifie la quantité d'un sac existant et persiste l'opération. */
int entreeStock(Stock *stock, const char *reference, int quantite);
int sortieStock(Stock *stock, const char *reference, int quantite);
int stockFaible(const Stock *stock, const char *reference);
int obtenirQuantiteSac(const Stock *stock, const char *reference);
long long obtenirQuantiteStock(const Stock *stock);

#endif
