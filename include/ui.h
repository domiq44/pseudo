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

void draw_code(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end);
void draw_vars(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end);
void draw_results(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                  int sel_end);
void draw_status(WINDOW* win, App* app, int speed_ms, int cols, FocusPanel focus);
void draw_help(WINDOW* parent, int cols, int rows, const Config* cfg);

#endif