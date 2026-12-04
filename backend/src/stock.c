#include <limits.h>

#include "fichier.h"
#include "stock.h"

/* Ce module relie le catalogue en memoire aux fichiers de persistance. */
/* Remplit le stock depuis le fichier. Un fichier absent donne un stock vide. */
int initialiserStock(Stock *stock)
{
    return chargerStock(stock);
}

/* Ecrit la version courante du catalogue dans le fichier de stock. */
int sauvegarderStock(const Stock *stock)
{
    return sauvegarderCatalogue(stock);
}

/* Ajoute, sauvegarde puis journalise la creation du sac. */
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
    /* Historiser la quantite initiale uniquement si elle est non nulle. */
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
    int index = trouverSac(stock, reference); /* Position de l'element a modifier. */
    Sac ancienne_version; /* Copie utile si l'ecriture du catalogue echoue. */
    int ecart_quantite;   /* Variation utilisee pour tracer l'ajustement. */

    if (index < 0 || modifications == NULL) {
        return STOCK_ECHEC;
    }
    ancienne_version = stock->sacs[index];
    if (!modifierSac(stock, reference, modifications)) {
        return STOCK_ECHEC;
    }
    /* Garder une copie pour restaurer l'ancien sac en cas d'echec disque. */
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

/* Supprime du catalogue, puis sauvegarde et journalise la suppression. */
int supprimerSacDuStock(Stock *stock, const char *reference)
{
    int index = trouverSac(stock, reference); /* Position avant le decalage. */
    Sac supprime; /* Copie gardee pour annuler la suppression en cas d'erreur. */

    if (index < 0) {
        return STOCK_ECHEC;
    }
    supprime = stock->sacs[index];
    if (!supprimerSac(stock, reference)) {
        return STOCK_ECHEC;
    }
    /* La suppression est reversible en memoire si le fichier ne s'ecrit pas. */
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
    int index;                    /* Position du sac dans le tableau. */
    int ancienne_quantite;        /* Valeur a restaurer si la sauvegarde echoue. */
    int nouvelle_quantite;        /* Valeur apres entree ou sortie. */
    const char *type;             /* Libelle ajoute a l'historique. */

    if (stock == NULL || quantite <= 0) {
        return STOCK_ECHEC;
    }
    index = trouverSac(stock, reference);
    if (index < 0) {
        return STOCK_ECHEC;
    }

    /* Verifier les bornes avant le calcul pour eviter une quantite negative
       ou un depassement de la capacite d'un int. */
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

/* Ajoute une quantite positive au sac identifie par sa reference. */
int entreeStock(Stock *stock, const char *reference, int quantite)
{
    /* entree=1 indique que les unites arrivent dans le stock. */
    return modifierQuantite(stock, reference, quantite, 1);
}

/* Retire une quantite sans permettre au stock de devenir negatif. */
int sortieStock(Stock *stock, const char *reference, int quantite)
{
    /* entree=0 indique que les unites sont retirees du stock. */
    return modifierQuantite(stock, reference, quantite, 0);
}

/* Renvoie vrai si la quantite est au seuil d'alerte ou en dessous. */
int stockFaible(const Stock *stock, const char *reference)
{
    int index = trouverSac(stock, reference);
    return index >= 0 && stock->sacs[index].quantite <= SEUIL_STOCK_FAIBLE;
}

/* Renvoie la quantite du sac, ou -1 si sa reference n'existe pas. */
int obtenirQuantiteSac(const Stock *stock, const char *reference)
{
    int index = trouverSac(stock, reference);
    return index >= 0 ? stock->sacs[index].quantite : -1;
}

/* Additionne les quantites de tous les sacs ; -1 indique un stock invalide. */
long long obtenirQuantiteStock(const Stock *stock)
{
    long long total = 0;

    if (stock == NULL || stock->nombre > MAX_SACS) {
        return -1;
    }
    /* Le total global est calcule a partir des quantites par reference. */
    for (size_t i = 0; i < stock->nombre; ++i) {
        total += stock->sacs[i].quantite;
    }
    return total;
}
