#include <math.h>
#include <string.h>

#include "stock.h"

static int texteValide(const char *texte, size_t capacite, int obligatoire)
{
    const char *fin;

    if (texte == NULL) {
        return 0;
    }
    fin = (const char *)memchr(texte, '\0', capacite);
    if (fin == NULL || (obligatoire && fin == texte)) {
        return 0;
    }
    for (const char *p = texte; p < fin; ++p) {
        if (*p == ';' || *p == '\n' || *p == '\r') {
            return 0;
        }
    }
    return 1;
}

int sacEstValide(const Sac *sac)
{
    return sac != NULL &&
           texteValide(sac->reference, sizeof(sac->reference), 1) &&
           texteValide(sac->nom, sizeof(sac->nom), 1) &&
           texteValide(sac->marque, sizeof(sac->marque), 0) &&
           texteValide(sac->couleur, sizeof(sac->couleur), 0) &&
           isfinite(sac->prix) && sac->prix >= 0.0f &&
           sac->quantite >= 0;
}

int trouverSac(const Stock *stock, const char *reference)
{
    if (stock == NULL || reference == NULL || stock->nombre > MAX_SACS) {
        return -1;
    }
    for (size_t i = 0; i < stock->nombre; ++i) {
        if (strcmp(stock->sacs[i].reference, reference) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int ajouterSac(Stock *stock, const Sac *sac)
{
    if (stock == NULL || !sacEstValide(sac) || stock->nombre >= MAX_SACS ||
        trouverSac(stock, sac->reference) >= 0) {
        return 0;
    }
    stock->sacs[stock->nombre++] = *sac;
    return 1;
}

int modifierSac(Stock *stock, const char *reference, const Sac *modifications)
{
    int index = trouverSac(stock, reference);

    if (index < 0 || !sacEstValide(modifications) ||
        strcmp(reference, modifications->reference) != 0) {
        return 0;
    }
    stock->sacs[index] = *modifications;
    return 1;
}

int supprimerSac(Stock *stock, const char *reference)
{
    int index = trouverSac(stock, reference);

    if (index < 0) {
        return 0;
    }
    for (size_t i = (size_t)index; i + 1 < stock->nombre; ++i) {
        stock->sacs[i] = stock->sacs[i + 1];
    }
    --stock->nombre;
    return 1;
}
