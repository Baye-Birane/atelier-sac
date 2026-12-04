#ifndef IHM_H
#define IHM_H

#if defined(__has_include)
#if __has_include(<ncurses.h>)
#include <ncurses.h>
#elif __has_include(<ncurses/ncurses.h>)
#include <ncurses/ncurses.h>
#else
#error "En-tetes ncurses introuvables"
#endif
#else
#include <ncurses.h>
#endif

#include "stock.h"

/* Fonctions d'affichage et de saisie ncurses. */
void ihm_initialiser(void);
void ihm_terminer(void);
void ihm_afficher_tableau_stock(const Stock *stock,
                                int ligne_selectionnee,
                                int premier_affiche);
void ihm_afficher_message(const char *titre, const char *message, int erreur);
int ihm_boite_confirmation(const char *question);
void ihm_saisie_texte(const char *invite, char *tampon, int taille_max);
int ihm_formulaire_ajouter_sac(Sac *sac);
int ihm_formulaire_modifier_sac(Sac *sac);

#endif
