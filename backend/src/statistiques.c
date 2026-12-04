#include "statistiques.h"

/* Calcule le bilan a partir du stock. Un pointeur invalide donne des zeros. */
StatistiquesStock calculerStatistiquesStock(const Stock *stock)
{
    StatistiquesStock resultats = {0}; /* Valeurs initiales du bilan retourne. */

    if (stock == NULL || stock->nombre > MAX_SACS) {
        return resultats;
    }

    resultats.nombre_references = stock->nombre;
    /* La quantite totale compte les unites, pas les references distinctes. */
    for (size_t i = 0; i < stock->nombre; ++i) {
        const Sac *sac = &stock->sacs[i];
        resultats.quantite_totale += sac->quantite;
        /* Valeur estimee = prix unitaire multiplie par les unites en stock. */
        resultats.valeur_totale += (double)sac->prix * sac->quantite;
        if (sac->quantite <= SEUIL_STOCK_FAIBLE) {
            ++resultats.references_en_alerte;
        }
    }
    return resultats;
}
