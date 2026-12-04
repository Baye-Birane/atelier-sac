#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "ihm.h"
#include "statistiques.h"
#include "stock.h"

/* Lit une quantite strictement positive ; renvoie 0 si le texte n'est pas valide. */
static int lireQuantite(const char *invite, int *quantite)
{
    char saisie[32] = ""; /* Tampon texte avant conversion numerique. */
    char *fin;             /* Permet de verifier qu'aucun caractere ne reste. */
    long valeur;           /* Type large pour verifier INT_MAX sans debordement. */

    ihm_saisie_texte(invite, saisie, (int)sizeof(saisie));
    /* strtol permet de detecter une saisie non numerique et un depassement. */
    errno = 0;
    valeur = strtol(saisie, &fin, 10);
    if (saisie[0] == '\0' || fin == saisie || *fin != '\0' ||
        errno == ERANGE || valeur <= 0 || valeur > INT_MAX) {
        return 0;
    }
    *quantite = (int)valeur;
    return 1;
}

/* Demande les indicateurs au module statistiques puis les presente a l'ecran. */
static void afficherStatistiques(const Stock *stock)
{
    StatistiquesStock stats = calculerStatistiquesStock(stock);
    char message[96];

    (void)snprintf(message, sizeof(message),
                   "%zu references | %lld unites | %zu alertes",
                   stats.nombre_references, stats.quantite_totale,
                   stats.references_en_alerte);
    ihm_afficher_message("Statistiques", message, 0);
    (void)snprintf(message, sizeof(message), "Valeur totale : %.2f EUR",
                   stats.valeur_totale);
    ihm_afficher_message("Valeur du stock", message, 0);
}

/* Demande une reference et une quantite, puis enregistre une entree ou sortie. */
static void gererMouvementStock(Stock *stock, int entree)
{
    char reference[LEN_REF] = "";
    int quantite;
    int resultat; /* Code de retour du module stock, traduit en message IHM. */

    ihm_saisie_texte("Reference du sac", reference, LEN_REF);
    /* Demander la reference avant le nombre d'unites a ajouter ou retirer. */
    if (trouverSac(stock, reference) < 0) {
        ihm_afficher_message("Erreur", "Reference de sac introuvable.", 1);
        return;
    }
    if (!lireQuantite(entree ? "Quantite a ajouter" : "Quantite a retirer",
                      &quantite)) {
        ihm_afficher_message("Erreur", "Saisissez une quantite positive.", 1);
        return;
    }

    /* Le module stock gere la sauvegarde et l'historique du mouvement. */
    resultat = entree ? entreeStock(stock, reference, quantite)
                      : sortieStock(stock, reference, quantite);
    if (resultat == STOCK_OK) {
        ihm_afficher_message("Succes", "Stock mis a jour et sauvegarde.", 0);
    } else if (resultat == STOCK_HISTORIQUE_ECHEC) {
        ihm_afficher_message("Attention",
                             "Stock sauvegarde, mais historique indisponible.", 1);
    } else {
        ihm_afficher_message("Erreur",
                             entree ? "Entree stock impossible."
                                    : "Sortie impossible (quantite indisponible).",
                             1);
    }
}

int main(void)
{
    Stock stock = {0};       /* Catalogue en memoire pendant l'execution. */
    int selection = 0;       /* Indice du sac actuellement choisi. */
    int premier_affiche = 0; /* Premier indice visible quand la liste defile. */

    /* Charger les donnees avant d'ouvrir l'interface graphique en terminal. */
    if (!initialiserStock(&stock)) {
        fprintf(stderr, "Impossible de charger data/stock.txt.\n");
        return 1;
    }

    ihm_initialiser();
    /* Boucle principale : afficher l'ecran, lire une touche, traiter l'action. */
    for (;;) {
        int lignes_visibles = LINES > 9 ? LINES - 9 : 1; /* Place du catalogue. */
        int touche; /* Code de la touche clavier lu par ncurses. */

        if (stock.nombre == 0) {
            selection = 0;
            premier_affiche = 0;
        } else {
            if ((size_t)selection >= stock.nombre) {
                selection = (int)stock.nombre - 1;
            }
            if (selection < premier_affiche) {
                premier_affiche = selection;
            } else if (selection >= premier_affiche + lignes_visibles) {
                premier_affiche = selection - lignes_visibles + 1;
            }
        }

        ihm_afficher_tableau_stock(&stock, selection, premier_affiche);
        touche = getch();
        /* En terminal trop petit, seules la fermeture et la detection d'un
           redimensionnement sont acceptees ; les formulaires ne tiendraient pas. */
        if ((COLS < 73 || LINES < 15) && touche != 'q' && touche != 'Q' &&
            touche != KEY_RESIZE) {
            continue;
        }
        /* Chaque touche delegue le travail metier au module correspondant. */
        switch (touche) {
        case KEY_RESIZE:
            /* Le terminal a change de taille : effacer les anciennes cases
               pour que le tableau soit redessine aux nouvelles dimensions. */
            clearok(stdscr, TRUE);
            break;
        case 'q':
        case 'Q':
            ihm_terminer();
            return 0;
        case KEY_UP:
            if (selection > 0) --selection;
            break;
        case KEY_DOWN:
            if (stock.nombre > 0 && (size_t)(selection + 1) < stock.nombre) {
                ++selection;
            }
            break;
        case 'a':
        case 'A': {
            Sac nouveau;
            /* Le formulaire collecte les champs ; le stock valide et persiste. */
            if (ihm_formulaire_ajouter_sac(&nouveau)) {
                int resultat = ajouterSacAuStock(&stock, &nouveau);
                if (resultat == STOCK_OK) {
                    selection = (int)stock.nombre - 1;
                    ihm_afficher_message("Succes", "Sac ajoute et sauvegarde.", 0);
                } else if (resultat == STOCK_HISTORIQUE_ECHEC) {
                    ihm_afficher_message("Attention",
                                         "Sac sauvegarde, historique indisponible.", 1);
                } else {
                    ihm_afficher_message("Erreur",
                                         "Sac invalide, reference en double ou sauvegarde impossible.", 1);
                }
            } else {
                ihm_afficher_message("Saisie incomplete",
                                     "Verifiez les champs puis recommencez.", 1);
            }
            break;
        }
        case 'm':
        case 'M':
            if (stock.nombre > 0) {
                /* Copier l'element evite d'ecraser le catalogue avant validation. */
                Sac modifie = stock.sacs[selection];
                if (ihm_formulaire_modifier_sac(&modifie)) {
                    int resultat = modifierSacDansStock(
                        &stock, stock.sacs[selection].reference, &modifie);
                    if (resultat == STOCK_OK) {
                        ihm_afficher_message("Succes", "Sac modifie et sauvegarde.", 0);
                    } else if (resultat == STOCK_HISTORIQUE_ECHEC) {
                        ihm_afficher_message("Attention",
                                             "Sac sauvegarde, historique indisponible.", 1);
                    } else {
                        ihm_afficher_message("Erreur", "Modification impossible.", 1);
                    }
                } else {
                    ihm_afficher_message("Saisie incomplete",
                                         "Modification annulee ou prix invalide.", 1);
                }
            } else {
                ihm_afficher_message("Catalogue vide",
                                     "Appuyez d'abord sur A pour ajouter un sac.", 1);
            }
            break;
        case 's':
        case 'S':
            /* Demander confirmation avant une suppression definitive. */
            if (stock.nombre == 0) {
                ihm_afficher_message("Catalogue vide",
                                     "Appuyez d'abord sur A pour ajouter un sac.", 1);
            } else if (ihm_boite_confirmation("Supprimer ce sac du catalogue ?")) {
                int resultat = supprimerSacDuStock(
                    &stock, stock.sacs[selection].reference);
                if (resultat == STOCK_OK) {
                    ihm_afficher_message("Succes", "Sac supprime et sauvegarde.", 0);
                } else if (resultat == STOCK_HISTORIQUE_ECHEC) {
                    ihm_afficher_message("Attention",
                                         "Suppression sauvegardee, historique indisponible.", 1);
                } else {
                    ihm_afficher_message("Erreur", "Suppression impossible.", 1);
                }
            }
            break;
        case 'r':
        case 'R': {
            char reference[LEN_REF] = "";
            int trouve;
            ihm_saisie_texte("Reference a rechercher", reference, LEN_REF);
            /* La recherche renvoie un indice utilise pour deplacer la selection. */
            trouve = trouverSac(&stock, reference);
            if (trouve >= 0) {
                selection = trouve;
            } else {
                ihm_afficher_message("Recherche", "Aucun sac avec cette reference.", 1);
            }
            break;
        }
        case '+':
            gererMouvementStock(&stock, 1);
            break;
        case '-':
            gererMouvementStock(&stock, 0);
            break;
        case 't':
        case 'T':
            afficherStatistiques(&stock);
            break;
        case '?':
            ihm_afficher_message("Aide - catalogue",
                                 "A ajoute; M modifie; S supprime; R recherche.", 0);
            ihm_afficher_message("Aide - stock",
                                 "+ ajoute une quantite; - retire; T statistiques; Q quitte.", 0);
            break;
        default:
            break;
        }
    }
}
