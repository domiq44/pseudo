/**
 * @file ui.h
 * @brief Interface de dessin ncurses pour l'interpréteur de pseudo-code
 * @details Centralise toutes les fonctions d'affichage : code, variables, résultats,
 * barre de statut, écran d'aide.
 */
#ifndef UI_H
#define UI_H

#include "../include/app.h"
#include "../include/config.h"

/* Initialise ncurses et les couleurs depuis la configuration. Retourne 0 en
 * cas de succès, -1 si ncurses ne peut pas être initialisé. */
int ui_init(const Config* cfg);

/* Boucle d'événements de l'interface interactive (touches, dessin, exécution
 * pas à pas / auto). Bloque jusqu'à ce que l'utilisateur quitte. */
void ui_run(App* app, const Config* cfg);

/* Nettoie ncurses (endwin). À appeler après ui_run. */
void ui_cleanup(void);

void draw_code(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end);
void draw_vars(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end);
void draw_results(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                  int sel_end);
void draw_status(WINDOW* win, App* app, int speed_ms, int cols, FocusPanel focus);
void draw_help(WINDOW* parent, int cols, int rows, const Config* cfg);

#endif