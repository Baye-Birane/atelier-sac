#ifndef FICHIER_H
#define FICHIER_H

#include "stock.h"

/* Lecture et ecriture des donnees conservees entre deux lancements. */
int chargerStock(Stock *stock);
int sauvegarderCatalogue(const Stock *stock);
/* Ajoute une ligne a l'historique des mouvements. */
int enregistrerTransaction(const char *type,
                          const char *reference,
                          int quantite,
                          int avant,
                          int apres);

#endif
