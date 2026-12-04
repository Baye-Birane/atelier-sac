#ifndef STATISTIQUES_H
#define STATISTIQUES_H

#include <stddef.h>
#include "stock.h"

typedef struct {
    size_t nombre_references;
    long long quantite_totale;
    size_t references_en_alerte;
    double valeur_totale;
} StatistiquesStock;

/* Calcule le bilan a partir du catalogue present en memoire. */
StatistiquesStock calculerStatistiquesStock(const Stock *stock);

#endif
