#include <limits.h>

#include "fichier.h"
#include "stock.h"

int initialiserStock(Stock *stock)
{
    return chargerStock(stock);
}

int sauvegarderStock(const Stock *stock)
{
    return sauvegarderCatalogue(stock);
}

int ajouterSacAuStock(Stock *stock, const Sac *sac)
{
    if (!ajouterSac(stock, sac)) {
        return STOCK_ECHEC;
    }
    /* Si le fichier n'est pas ecrit, annuler l'ajout en memoire. */
    if (!sauvegarderStock(stock)) {
        --stock->nombre;
        return STOCK_ECHEC;
    }
    if (sac->quantite > 0 &&
        !enregistrerTransaction("CREATION", sac->reference,
                                sac->quantite, 0, sac->quantite)) {
        return STOCK_HISTORIQUE_ECHEC;
    }
    return STOCK_OK;
}

int modifierSacDansStock(Stock *stock,
                         const char *reference,
                         const Sac *modifications)
{
    int index = trouverSac(stock, reference);
    Sac ancienne_version;
    int ecart_quantite;

    if (index < 0 || modifications == NULL) {
        return STOCK_ECHEC;
    }
    ancienne_version = stock->sacs[index];
    if (!modifierSac(stock, reference, modifications)) {
        return STOCK_ECHEC;
    }
    if (!sauvegarderStock(stock)) {
        stock->sacs[index] = ancienne_version;
        return STOCK_ECHEC;
    }
    ecart_quantite = stock->sacs[index].quantite - ancienne_version.quantite;
    if (ecart_quantite != 0 &&
        !enregistrerTransaction("AJUSTEMENT", reference,
                                ecart_quantite < 0 ? -ecart_quantite : ecart_quantite,
                                ancienne_version.quantite,
                                stock->sacs[index].quantite)) {
        return STOCK_HISTORIQUE_ECHEC;
    }
    return STOCK_OK;
}

int supprimerSacDuStock(Stock *stock, const char *reference)
{
    int index = trouverSac(stock, reference);
    Sac supprime;

    if (index < 0) {
        return STOCK_ECHEC;
    }
    supprime = stock->sacs[index];
    if (!supprimerSac(stock, reference)) {
        return STOCK_ECHEC;
    }
    if (!sauvegarderStock(stock)) {
        for (size_t i = stock->nombre; i > (size_t)index; --i) {
            stock->sacs[i] = stock->sacs[i - 1];
        }
        stock->sacs[index] = supprime;
        ++stock->nombre;
        return STOCK_ECHEC;
    }
    if (supprime.quantite > 0 &&
        !enregistrerTransaction("SUPPRESSION", reference,
                                supprime.quantite, supprime.quantite, 0)) {
        return STOCK_HISTORIQUE_ECHEC;
    }
    return STOCK_OK;
}

static int modifierQuantite(Stock *stock,
                            const char *reference,
                            int quantite,
                            int entree)
{
    int index;
    int ancienne_quantite;
    int nouvelle_quantite;
    const char *type;

    if (stock == NULL || quantite <= 0) {
        return STOCK_ECHEC;
    }
    index = trouverSac(stock, reference);
    if (index < 0) {
        return STOCK_ECHEC;
    }

    ancienne_quantite = stock->sacs[index].quantite;
    if (entree) {
        if (quantite > INT_MAX - ancienne_quantite) {
            return STOCK_ECHEC;
        }
        nouvelle_quantite = ancienne_quantite + quantite;
        type = "ENTREE";
    } else {
        if (quantite > ancienne_quantite) {
            return STOCK_ECHEC;
        }
        nouvelle_quantite = ancienne_quantite - quantite;
        type = "SORTIE";
    }

    /* La quantite est retablie si la sauvegarde echoue. */
    stock->sacs[index].quantite = nouvelle_quantite;
    if (!sauvegarderStock(stock)) {
        stock->sacs[index].quantite = ancienne_quantite;
        return STOCK_ECHEC;
    }
    if (!enregistrerTransaction(type, reference, quantite,
                                ancienne_quantite, nouvelle_quantite)) {
        return STOCK_HISTORIQUE_ECHEC;
    }
    return STOCK_OK;
}

int entreeStock(Stock *stock, const char *reference, int quantite)
{
    return modifierQuantite(stock, reference, quantite, 1);
}

int sortieStock(Stock *stock, const char *reference, int quantite)
{
    return modifierQuantite(stock, reference, quantite, 0);
}

int stockFaible(const Stock *stock, const char *reference)
{
    int index = trouverSac(stock, reference);
    return index >= 0 && stock->sacs[index].quantite <= SEUIL_STOCK_FAIBLE;
}

int obtenirQuantiteSac(const Stock *stock, const char *reference)
{
    int index = trouverSac(stock, reference);
    return index >= 0 ? stock->sacs[index].quantite : -1;
}

long long obtenirQuantiteStock(const Stock *stock)
{
    long long total = 0;

    if (stock == NULL || stock->nombre > MAX_SACS) {
        return -1;
    }
    for (size_t i = 0; i < stock->nombre; ++i) {
        total += stock->sacs[i].quantite;
    }
    return total;
}
