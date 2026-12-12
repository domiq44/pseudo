/**
 * @file resize.c
 * @brief Gestion du redimensionnement terminal ncurses
 * @details Recrée les fenêtres aux nouvelles dimensions.
 */
#include "../include/resize.h"
#include <ncurses.h>

void handle_resize(ResizeWindows* wins, int* leftw, int* rtoph, int* rows, int* cols)
{
  getmaxyx(stdscr, *rows, *cols);
  delwin(*wins->wcode);
  delwin(*wins->wvar);
  delwin(*wins->wres);
  delwin(*wins->wstatus);
  *leftw = *cols * 2 / 3;
  *rtoph = *rows / 2;
  *wins->wcode = newwin(*rows - 1, *leftw, 0, 0);
  *wins->wvar = newwin(*rtoph, *cols - *leftw, 0, *leftw);
  *wins->wres = newwin(*rows - 1 - *rtoph, *cols - *leftw, *rtoph, *leftw);
  *wins->wstatus = newwin(1, *cols, *rows - 1, 0);
}