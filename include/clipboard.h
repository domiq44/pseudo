/**
 * @file clipboard.h
 * @brief Gestion du presse-papier système (xclip/pbcopy)
 * @details Copie du code, variables, résultats ou sélection courante.
 */
#ifndef CLIPBOARD_H
#define CLIPBOARD_H

#include "../include/app.h"

void copy_selection_to_clipboard(FocusPanel focus, App* app, int sel_start, int sel_end);
void handle_clipboard(App* app, int key);

#endif