#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "ihm.h"

static int couleurs_actives; /* Indique si le terminal prend en charge les couleurs. */

/* Lit un champ a la position (x, y) ; capacite inclut le caractere final '\0'. */
static int lireChamp(WINDOW *fenetre, int y, int x, char *tampon, int capacite)
{
    if (fenetre == NULL || tampon == NULL || capacite <= 0) {
        return 0;
    }
    tampon[0] = '\0';
    return mvwgetnstr(fenetre, y, x, tampon, capacite - 1) != ERR;
}

/* Convertit un entier >= 0. Renvoie 0 si la saisie est invalide ou trop grande. */
static int convertirEntier(const char *texte, int *valeur)
{
    char *fin;     /* Premier caractere qui n'appartient pas au nombre lu. */
    long resultat; /* Type temporaire pour verifier INT_MAX avant conversion. */

    /* strtol permet de verifier le texte et de detecter les grands nombres. */
    errno = 0;
    resultat = strtol(texte, &fin, 10);
    while (*fin == ' ' || *fin == '\t') {
        ++fin;
    }
    if (texte == fin || *fin != '\0' || errno == ERANGE ||
        resultat < 0 || resultat > INT_MAX) {
        return 0;
    }
    *valeur = (int)resultat;
    return 1;
}

/* Convertit un prix positif ou nul et refuse les caracteres supplementaires. */
static int convertirPrix(const char *texte, float *valeur)
{
    char *fin;      /* Position ou la conversion du texte s'est arretee. */
    float resultat; /* Valeur temporaire avant validation et copie au demandeur. */

    /* Le prix doit etre un nombre complet et positif ou nul. */
    errno = 0;
    resultat = strtof(texte, &fin);
    while (*fin == ' ' || *fin == '\t') {
        ++fin;
    }
    if (texte == fin || *fin != '\0' || errno == ERANGE ||
        resultat < 0.0f || resultat != resultat) {
        return 0;
    }
    *valeur = resultat;
    return 1;
}

/* Demarre ncurses et prepare les reglages clavier, curseur et couleurs. */
void ihm_initialiser(void)
{
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    couleurs_actives = has_colors();
    if (couleurs_actives) {
        start_color();
        init_pair(1, COLOR_WHITE, COLOR_BLUE);
        init_pair(2, COLOR_RED, COLOR_BLUE);
        init_pair(3, COLOR_BLACK, COLOR_CYAN);
        init_pair(4, COLOR_GREEN, COLOR_BLUE);
        init_pair(5, COLOR_YELLOW, COLOR_BLUE);
        bkgd(COLOR_PAIR(1));
    }
}

/* Ferme ncurses et restaure l'affichage normal du terminal. */
void ihm_terminer(void)
{
    endwin();
}

/* Affiche le catalogue ; ligne_selectionnee et premier_affiche sont des indices. */
void ihm_afficher_tableau_stock(const Stock *stock,
                                int ligne_selectionnee,
                                int premier_affiche)
{
    size_t fin;             /* Indice de fin, exclu, des sacs a dessiner. */
    size_t lignes_visibles; /* Nombre de lignes disponibles pour le catalogue. */

    /* Redessiner tout l'ecran a chaque tour evite les restes d'affichage. */
    erase();
    /* Les colonnes et les formulaires ont une largeur fixe. Ne pas les dessiner
       hors de l'ecran : ncurses renverrait les champs a la ligne suivante. */
    if (COLS < 73 || LINES < 15) {
        if (LINES > 1 && COLS > 4) {
            mvaddnstr(1, 2, "Terminal trop petit. Agrandissez le panneau.", COLS - 4);
        }
        if (LINES > 3 && COLS > 4) {
            mvaddnstr(3, 2, "Minimum requis : 73 colonnes x 15 lignes.", COLS - 4);
        }
        if (LINES > 1 && COLS > 4) {
            mvaddnstr(LINES - 1, 2, "Q : quitter", COLS - 4);
        }
        refresh();
        return;
    }

    if (couleurs_actives) {
        attron(COLOR_PAIR(1));
        attron(COLOR_PAIR(5) | A_BOLD);
    } else {
        attron(A_BOLD);
    }
    mvprintw(1, 2, "==================== CATALOGUE DES SACS ====================");
    if (couleurs_actives) {
        attroff(COLOR_PAIR(5) | A_BOLD);
        attron(COLOR_PAIR(5) | A_BOLD);
    } else {
        attroff(A_BOLD);
        attron(A_BOLD);
    }
    mvprintw(3, 2, "%-12s %-16s %-12s %-12s %9s %5s",
             "REFERENCE", "NOM", "MARQUE", "COULEUR", "PRIX", "QTE");
    if (couleurs_actives) {
        attroff(COLOR_PAIR(5) | A_BOLD);
    } else {
        attroff(A_BOLD);
    }
    mvprintw(4, 2, "-----------------------------------------------------------------------");

    if (stock == NULL || stock->nombre == 0) {
        if (couleurs_actives) attron(COLOR_PAIR(4) | A_BOLD);
        mvprintw(6, 4, "Aucun sac enregistre.");
        if (couleurs_actives) attroff(COLOR_PAIR(4) | A_BOLD);
    } else if (stock->nombre > MAX_SACS) {
        mvprintw(6, 4, "Erreur : catalogue invalide.");
    } else {
        /* Laisser les dernieres lignes libres pour les raccourcis clavier. */
        lignes_visibles = LINES > 9 ? (size_t)(LINES - 9) : 1;
        if (premier_affiche < 0) {
            premier_affiche = 0;
        }
        if ((size_t)premier_affiche >= stock->nombre) {
            premier_affiche = (int)stock->nombre - 1;
        }
        fin = (size_t)premier_affiche + lignes_visibles;
        if (fin > stock->nombre) {
            fin = stock->nombre;
        }

        for (size_t i = (size_t)premier_affiche; i < fin; ++i) {
            if (couleurs_actives) {
                attron(COLOR_PAIR(1));
            }
            if ((int)i == ligne_selectionnee) {
                attron(couleurs_actives ? COLOR_PAIR(3) | A_BOLD : A_REVERSE);
            } else if (couleurs_actives &&
                       stock->sacs[i].quantite <= SEUIL_STOCK_FAIBLE) {
                attron(COLOR_PAIR(2) | A_BOLD);
            }
            mvprintw(5 + (int)(i - (size_t)premier_affiche), 2,
                     "%-12.12s %-16.16s %-12.12s %-12.12s %9.2f %5d",
                     stock->sacs[i].reference, stock->sacs[i].nom,
                     stock->sacs[i].marque, stock->sacs[i].couleur,
                     stock->sacs[i].prix, stock->sacs[i].quantite);
            if ((int)i == ligne_selectionnee) {
                attroff(couleurs_actives ? COLOR_PAIR(3) | A_BOLD : A_REVERSE);
            } else if (couleurs_actives &&
                       stock->sacs[i].quantite <= SEUIL_STOCK_FAIBLE) {
                attroff(COLOR_PAIR(2) | A_BOLD);
            }
            if (couleurs_actives) {
                attroff(COLOR_PAIR(1));
            }
        }
        if (couleurs_actives) attron(COLOR_PAIR(5));
        mvprintw(LINES - 4, 2, "Sac %d sur %d",
                 ligne_selectionnee + 1, (int)stock->nombre);
        if (couleurs_actives) attroff(COLOR_PAIR(5));
    }

    if (stock == NULL || stock->nombre == 0) {
        if (couleurs_actives) attron(COLOR_PAIR(4) | A_BOLD);
        mvprintw(LINES - 4, 2, "Catalogue vide : appuyez sur A pour ajouter le premier sac.");
        if (couleurs_actives) attroff(COLOR_PAIR(4) | A_BOLD);
    }
    if (couleurs_actives) attron(COLOR_PAIR(5) | A_BOLD);
    mvprintw(LINES - 2, 2,
             "[A] Ajouter [M] Modifier [S] Supprimer [R] Chercher [T] Stats [Q] Quitter");
    if (couleurs_actives) attroff(COLOR_PAIR(5) | A_BOLD);
    mvprintw(LINES - 1, 2, "Fleches : selection | +/- : entree/sortie de quantite | ? : aide");
    refresh();
}

/* Affiche un message modal jusqu'a ce que l'utilisateur appuie sur une touche. */
void ihm_afficher_message(const char *titre, const char *message, int erreur)
{
    const int hauteur = 7;
    const int largeur = 58;
    WINDOW *fenetre = newwin(hauteur, largeur,
                             (LINES - hauteur) / 2,
                             (COLS - largeur) / 2);
    if (fenetre == NULL) {
        return;
    }
    /* La fenetre temporaire est detruite apres la confirmation clavier. */
    box(fenetre, 0, 0);
    wattron(fenetre, A_BOLD | (erreur ? COLOR_PAIR(2) : COLOR_PAIR(4)));
    mvwprintw(fenetre, 1, 2, "%s", titre != NULL ? titre : "Information");
    wattroff(fenetre, A_BOLD | COLOR_PAIR(2) | COLOR_PAIR(4));
    mvwprintw(fenetre, 3, 2, "%s", message != NULL ? message : "");
    mvwprintw(fenetre, 5, 2, "Appuyez sur une touche pour continuer.");
    wrefresh(fenetre);
    wgetch(fenetre);
    delwin(fenetre);
}

/* Demande une confirmation ; seul O renvoie 1, N ou Echap renvoie 0. */
int ihm_boite_confirmation(const char *question)
{
    const int hauteur = 7;
    const int largeur = 58;
    WINDOW *fenetre = newwin(hauteur, largeur,
                             (LINES - hauteur) / 2,
                             (COLS - largeur) / 2);
    int touche; /* Derniere touche lue dans la boite. */

    if (fenetre == NULL) {
        return 0;
    }
    box(fenetre, 0, 0);
    mvwprintw(fenetre, 2, 2, "%s", question != NULL ? question : "Confirmer ?");
    mvwprintw(fenetre, 4, 2, "[O] Oui    [N] Non");
    wrefresh(fenetre);
    /* Ignorer toute touche autre que oui, non ou Echap. */
    do {
        touche = wgetch(fenetre);
    } while (touche != 'o' && touche != 'O' && touche != 'n' &&
             touche != 'N' && touche != 27 && touche != ERR);
    delwin(fenetre);
    return touche == 'o' || touche == 'O';
}

/* Recueille une ligne de texte limitee a taille_max - 1 caracteres. */
void ihm_saisie_texte(const char *invite, char *tampon, int taille_max)
{
    if (tampon == NULL || taille_max <= 0) {
        return;
    }
    tampon[0] = '\0';
    mvprintw(LINES - 1, 2, "%s : ", invite != NULL ? invite : "Recherche");
    /* Activer l'affichage du texte seulement pendant la saisie. */
    echo();
    curs_set(1);
    if (wgetnstr(stdscr, tampon, taille_max - 1) == ERR) {
        tampon[0] = '\0';
    }
    noecho();
    curs_set(0);
}

/* Recueille les champs d'un nouveau sac ; 1 signifie que tout est valide. */
int ihm_formulaire_ajouter_sac(Sac *sac)
{
    WINDOW *fenetre;
    char prix[32] = "";
    char quantite[32] = "";
    Sac nouveau = {0}; /* Rempli champ par champ puis valide avant retour. */

    if (sac == NULL) {
        return 0;
    }
    fenetre = newwin(15, 70, (LINES - 15) / 2, (COLS - 70) / 2);
    if (fenetre == NULL) {
        return 0;
    }
    box(fenetre, 0, 0);
    mvwprintw(fenetre, 1, 2, "Ajouter un sac");
    mvwprintw(fenetre, 3, 2, "Reference :");
    mvwprintw(fenetre, 5, 2, "Nom       :");
    mvwprintw(fenetre, 7, 2, "Marque    :");
    mvwprintw(fenetre, 9, 2, "Couleur   :");
    mvwprintw(fenetre, 11, 2, "Prix      :");
    mvwprintw(fenetre, 12, 2, "Quantite  :");
    echo();
    curs_set(1);
    wrefresh(fenetre);
    /* Remplir un Sac temporaire : le resultat ne sort que si tout est valide. */
    if (!lireChamp(fenetre, 3, 16, nouveau.reference, LEN_REF) ||
        !lireChamp(fenetre, 5, 16, nouveau.nom, LEN_TEXTE) ||
        !lireChamp(fenetre, 7, 16, nouveau.marque, LEN_TEXTE) ||
        !lireChamp(fenetre, 9, 16, nouveau.couleur, LEN_TEXTE) ||
        !lireChamp(fenetre, 11, 16, prix, sizeof(prix)) ||
        !lireChamp(fenetre, 12, 16, quantite, sizeof(quantite)) ||
        !convertirPrix(prix, &nouveau.prix) ||
        !convertirEntier(quantite, &nouveau.quantite) ||
        !sacEstValide(&nouveau)) {
        noecho();
        curs_set(0);
        delwin(fenetre);
        return 0;
    }
    noecho();
    curs_set(0);
    delwin(fenetre);
    *sac = nouveau;
    return 1;
}

/* Modifie les champs descriptifs ; une saisie vide conserve la valeur actuelle. */
int ihm_formulaire_modifier_sac(Sac *sac)
{
    WINDOW *fenetre;
    Sac modifie;                 /* Copie de travail, publiee seulement si valide. */
    char saisie[LEN_TEXTE] = ""; /* Tampon reutilise pour nom, marque et couleur. */
    char prix[32] = "";          /* Prix saisi en texte avant conversion numerique. */

    if (sac == NULL) {
        return 0;
    }
    /* Partir d'une copie : une entree vide conserve la valeur existante. */
    modifie = *sac;
    fenetre = newwin(15, 70, (LINES - 15) / 2, (COLS - 70) / 2);
    if (fenetre == NULL) {
        return 0;
    }
    box(fenetre, 0, 0);
    mvwprintw(fenetre, 1, 2, "Modifier le sac %s (Entrée garde la valeur)", sac->reference);
    mvwprintw(fenetre, 3, 2, "Nom [%s] :", sac->nom);
    mvwprintw(fenetre, 5, 2, "Marque [%s] :", sac->marque);
    mvwprintw(fenetre, 7, 2, "Couleur [%s] :", sac->couleur);
    mvwprintw(fenetre, 9, 2, "Prix [%.2f] :", sac->prix);
    echo();
    curs_set(1);
    wrefresh(fenetre);
    if (!lireChamp(fenetre, 3, 18, saisie, sizeof(saisie))) goto erreur;
    if (saisie[0] != '\0') strcpy(modifie.nom, saisie);
    if (!lireChamp(fenetre, 5, 18, saisie, sizeof(saisie))) goto erreur;
    if (saisie[0] != '\0') strcpy(modifie.marque, saisie);
    if (!lireChamp(fenetre, 7, 18, saisie, sizeof(saisie))) goto erreur;
    if (saisie[0] != '\0') strcpy(modifie.couleur, saisie);
    if (!lireChamp(fenetre, 9, 18, prix, sizeof(prix))) goto erreur;
    if (prix[0] != '\0' && !convertirPrix(prix, &modifie.prix)) goto erreur;
    if (!sacEstValide(&modifie)) goto erreur;

    noecho();
    curs_set(0);
    delwin(fenetre);
    *sac = modifie;
    return 1;

erreur:
    noecho();
    curs_set(0);
    delwin(fenetre);
    return 0;
}
