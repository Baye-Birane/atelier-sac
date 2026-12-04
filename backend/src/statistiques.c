#include "statistiques.h"

/* Les statistiques sont calculees a la demande et ne sont pas sauvegardees. */
StatistiquesStock calculerStatistiquesStock(const Stock *stock)
{
    StatistiquesStock resultats = {0};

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
