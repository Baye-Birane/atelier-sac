#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "fichier.h"

#define FICHIER_STOCK "data/stock.txt"
#define FICHIER_HISTORIQUE "data/transactions.txt"
#define TAILLE_LIGNE 256

/* Convertit une ligne du fichier en Sac. Renvoie 0 si le format est invalide. */
static int lireSac(const char *ligne, Sac *sac)
{
    char copie[TAILLE_LIGNE];
    char *champs[6]; /* Adresses des six colonnes apres decoupage de la ligne. */
    char *debut;      /* Debut de la colonne en cours de lecture. */
    char *fin;        /* Separateur ou fin de chaine trouve par les fonctions C. */
    float prix;       /* Valeur temporaire avant conversion en Sac. */
    long quantite;    /* long permet de verifier le depassement avant le cast. */

    if (strlen(ligne) >= sizeof(copie)) {
        return 0;
    }
    /* Le format stocke un sac par ligne, avec six champs separes par ';'. */
    strcpy(copie, ligne);
    debut = copie;
    /* Separer les cinq premiers champs ; le sixieme contient la quantite. */
    for (size_t i = 0; i < 5; ++i) {
        champs[i] = debut;
        fin = strchr(debut, ';');
        if (fin == NULL) {
            return 0;
        }
        *fin = '\0';
        debut = fin + 1;
    }
    champs[5] = debut;
    champs[5][strcspn(champs[5], "\r\n")] = '\0';
    if (strchr(champs[5], ';') != NULL ||
        strlen(champs[0]) >= sizeof(sac->reference) ||
        strlen(champs[1]) >= sizeof(sac->nom) ||
        strlen(champs[2]) >= sizeof(sac->marque) ||
        strlen(champs[3]) >= sizeof(sac->couleur)) {
        return 0;
    }

    errno = 0;
    /* Les conversions verifient que toute la chaine est un nombre valide. */
    prix = strtof(champs[4], &fin);
    if (fin == champs[4] || *fin != '\0' || errno == ERANGE) {
        return 0;
    }
    errno = 0;
    quantite = strtol(champs[5], &fin, 10);
    if (fin == champs[5] || *fin != '\0' || errno == ERANGE ||
        quantite < 0 || quantite > INT_MAX) {
        return 0;
    }

    strcpy(sac->reference, champs[0]);
    strcpy(sac->nom, champs[1]);
    strcpy(sac->marque, champs[2]);
    strcpy(sac->couleur, champs[3]);
    sac->prix = prix;
    sac->quantite = (int)quantite;
    return sacEstValide(sac);
}

/* Lit toutes les lignes et ne remplace le stock fourni qu'apres succes complet. */
int chargerStock(Stock *stock)
{
    FILE *fichier;
    Stock charge = {0}; /* Stock temporaire pour eviter un chargement partiel. */
    char ligne[TAILLE_LIGNE];
    int erreur_lecture;   /* ferror signale un probleme pendant la lecture. */
    int erreur_fermeture; /* fclose peut aussi signaler une erreur d'entree-sortie. */

    if (stock == NULL) {
        return 0;
    }
    /* Le chemin est relatif au dossier depuis lequel on lance l'application. */
    fichier = fopen(FICHIER_STOCK, "r");
    if (fichier == NULL) {
        if (errno == ENOENT) {
            *stock = charge;
            return 1;
        }
        return 0;
    }

    /* Charger dans une variable temporaire evite un catalogue partiel si une
       ligne est invalide : le stock fourni n'est remplace qu'a la fin. */
    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {
        Sac sac = {0};

        if (strchr(ligne, '\n') == NULL && !feof(fichier)) {
            fclose(fichier);
            return 0;
        }
        if (!lireSac(ligne, &sac) || !ajouterSac(&charge, &sac)) {
            fclose(fichier);
            return 0;
        }
    }

    erreur_lecture = ferror(fichier);
    erreur_fermeture = fclose(fichier);
    if (erreur_lecture || erreur_fermeture != 0) {
        return 0;
    }
    *stock = charge;
    return 1;
}

/* Reecrit le fichier complet a partir des sacs actuellement en memoire. */
int sauvegarderCatalogue(const Stock *stock)
{
    FILE *fichier;

    if (stock == NULL || stock->nombre > MAX_SACS) {
        return 0;
    }
    /* Le mode w reecrit le catalogue complet selon son etat actuel. */
    fichier = fopen(FICHIER_STOCK, "w");
    if (fichier == NULL) {
        return 0;
    }

    for (size_t i = 0; i < stock->nombre; ++i) {
        const Sac *sac = &stock->sacs[i];
        if (!sacEstValide(sac) ||
            fprintf(fichier, "%s;%s;%s;%s;%.2f;%d\n",
                    sac->reference, sac->nom, sac->marque, sac->couleur,
                    sac->prix, sac->quantite) < 0) {
            fclose(fichier);
            return 0;
        }
    }
    return fclose(fichier) == 0;
}

/* Ajoute une ligne datee a l'historique, sans effacer les anciennes lignes. */
int enregistrerTransaction(const char *type,
                           const char *reference,
                           int quantite,
                           int avant,
                           int apres)
{
    FILE *fichier;
    time_t maintenant;
    struct tm *date_locale; /* Date locale decoupee pour strftime. */
    char date_texte[20];    /* Date formatee YYYY-MM-DD HH:MM:SS. */

    if (type == NULL || reference == NULL || quantite <= 0 ||
        avant < 0 || apres < 0) {
        return 0;
    }
    /* Chaque operation est ajoutee a la fin avec la date locale. */
    maintenant = time(NULL);
    date_locale = localtime(&maintenant);
    if (date_locale == NULL ||
        strftime(date_texte, sizeof(date_texte), "%Y-%m-%d %H:%M:%S",
                 date_locale) == 0) {
        return 0;
    }

    fichier = fopen(FICHIER_HISTORIQUE, "a");
    if (fichier == NULL) {
        return 0;
    }
    if (fprintf(fichier,
                "%s | %s | %s | Quantite : %d | Avant : %d | Apres : %d\n",
                date_texte, type, reference, quantite, avant, apres) < 0) {
        fclose(fichier);
        return 0;
    }
    return fclose(fichier) == 0;
}
