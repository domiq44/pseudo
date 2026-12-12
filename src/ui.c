/**
 * @file ui.c
 * @brief Implémentation de l'interface de dessin ncurses
 * @details Centralise toutes les fonctions d'affichage : code, variables, résultats,
 * barre de statut, écran d'aide.
 */
#include "../include/ui.h"
#include "../include/app.h"
#include "../include/config.h"
#include "../include/log.h"
#include <ctype.h>
#include <string.h>

static void ui_draw_code(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                         int sel_end)
{
  werase(win);
  if (focused)
  {
    wattron(win, A_BOLD);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Code ^v ");
    wattroff(win, A_BOLD);
  }
  else
  {
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Code ");
  }
  int height = getmaxy(win) - 2;
  int start = scroll_offset;
  if (start < 0)
  {
    start = 0;
  }
  if (start + height > app->nstmts)
  {
    start = app->nstmts - height;
  }
  if (start < 0)
  {
    start = 0;
  }

  /* Keyword lists for classification */
  const char* kw_control[] = {
      "Algorithm", "Algorithme", "Begin",     "Debut",   "End",      "Fin",        "If",
      "Si",        "Then",       "Alors",     "Else",    "Sinon",    "EndIf",      "FinSi",
      "While",     "TantQue",    "Do",        "Faire",   "EndWhile", "FinTantQue", "For",
      "Pour",      "To",         "A",         "From",    "De",       "Step",       "Pas",
      "EndFor",    "FinPour",    "Next",      "Repeat",  "Repeter",  "Until",      "Jusqu",
      "Jusqu'a",   "Variable",   "Variables", "Declare", "Afficher", "Output",     "Ecrire",
      "Lire",      "Read",       NULL,
  };
  const char* kw_types[] = {
      "Integer", "Entier", "Real",    "Reel",    "Reel",    "String",
      "Chaine",  "Chaine", "Boolean", "Booleen", "Booleen", NULL,
  };
  const char* kw_bool[] = {
      "Vrai", "Faux", "True", "False", NULL,
  };
  const char* kw_builtin[] = {
      "Et", "Ou", "Non", "And", "Or", "Not", "Mod", NULL,
  };

  for (int i = 0; i < height && start + i < app->nstmts; i++)
  {
    int idx = start + i;
    int line_selected = 0;
    if (focused && sel_start >= 0 && sel_end >= 0)
    {
      int start_sel = sel_start < sel_end ? sel_start : sel_end;
      int end_sel = sel_start < sel_end ? sel_end : sel_start;
      if (idx >= start_sel && idx <= end_sel)
      {
        line_selected = 1;
      }
    }
    if (idx == app->pc)
    {
      wattron(win, A_REVERSE);
    }
    mvwprintw(win, i + 1, 2, "%4d ", idx + 1);
    if (line_selected && idx != app->pc)
    {
      wattron(win, A_REVERSE);
    }
    const char* raw_line = app->stmts[idx].raw;
    int col = 7;
    wmove(win, i + 1, col);

    int in_str = 0;
    int in_comment = 0;
    char ident[128];
    int ident_idx = 0;

    for (int char_idx = 0;; char_idx++)
    {
      char current_char = raw_line[char_idx];
      char next_char = raw_line[char_idx + 1];
      int isident =
          isalnum((unsigned char) current_char) || current_char == '_' || current_char == '\'';

      /* Handle comments */
      if (!in_str && !in_comment && current_char == '#')
      {
        in_comment = 1;
      }
      if (!in_str && !in_comment && current_char == '/' && next_char == '/')
      {
        in_comment = 1;
        char_idx++; /* consume second / */
      }

      if (in_comment)
      {
        wattron(win, COLOR_PAIR(13));
        waddch(win, current_char);
        if (current_char == '\0')
        {
          wattroff(win, COLOR_PAIR(13));
          break;
        }
        continue;
      }

      if (in_str)
      {
        wattron(win, COLOR_PAIR(7));
        if (current_char == '"')
        {
          waddch(win, current_char);
          wattroff(win, COLOR_PAIR(7));
          in_str = 0;
        }
        else if (current_char == '\0')
        {
          wattroff(win, COLOR_PAIR(7));
          break;
        }
        else
        {
          waddch(win, current_char);
        }
        if (current_char == '\0')
        {
          break;
        }
        continue;
      }

      if (isident)
      {
        if (ident_idx < 127)
        {
          ident[ident_idx++] = current_char;
        }
      }
      else
      {
        if (ident_idx > 0)
        {
          ident[ident_idx] = 0;
          int token_type = 0; /* 0=variable, 1=keyword, 2=type, 3=boolean, 4=builtin */

          /* Check keyword categories (case-insensitive) */
          for (int k = 0; kw_control[k]; k++)
          {
            if (!strcasecmp(ident, kw_control[k]))
            {
              token_type = 1;
              break;
            }
          }
          if (!token_type)
          {
            for (int k = 0; kw_types[k]; k++)
            {
              if (!strcasecmp(ident, kw_types[k]))
              {
                token_type = 2;
                break;
              }
            }
          }
          if (!token_type)
          {
            for (int k = 0; kw_bool[k]; k++)
            {
              if (!strcasecmp(ident, kw_bool[k]))
              {
                token_type = 3;
                break;
              }
            }
          }
          if (!token_type)
          {
            for (int k = 0; kw_builtin[k]; k++)
            {
              if (!strcasecmp(ident, kw_builtin[k]))
              {
                token_type = 4;
                break;
              }
            }
          }

          static const struct
          {
            int pair;
            int attr;
          } token_colors[] = {
              {10, 0},      /* 0: variable */
              {5, A_BOLD},  /* 1: keyword */
              {6, 0},       /* 2: type */
              {11, A_BOLD}, /* 3: boolean */
              {12, 0},      /* 4: builtin */
          };
          int pair = token_colors[token_type].pair;
          int attr = token_colors[token_type].attr;
          wattron(win, (int) (COLOR_PAIR(pair) | (unsigned) attr));
          wprintw(win, "%s", ident);
          wattroff(win, (int) (COLOR_PAIR(pair) | (unsigned) attr));
          ident_idx = 0;
        }

        /* Handle operators and punctuation */
        if (current_char == '"')
        {
          in_str = 1;
          wattron(win, COLOR_PAIR(7));
          waddch(win, current_char);
        }
        else if (current_char == '<' && next_char == '-')
        {
          wattron(win, COLOR_PAIR(9) | A_BOLD);
          wprintw(win, "<-");
          wattroff(win, COLOR_PAIR(9) | A_BOLD);
          char_idx++; /* consume - */
        }
        else if ((current_char == '<' && (next_char == '>' || next_char == '=')) ||
                 (current_char == '>' && next_char == '='))
        {
          wattron(win, COLOR_PAIR(9));
          waddch(win, current_char);
          waddch(win, next_char);
          wattroff(win, COLOR_PAIR(9));
          char_idx++; /* consume second char */
        }
        else if (current_char == '+' || current_char == '-' || current_char == '*' ||
                 current_char == '/' || current_char == '%' || current_char == '=' ||
                 current_char == '<' || current_char == '>' || current_char == '(' ||
                 current_char == ')' || current_char == ',' || current_char == ':' ||
                 current_char == ';')
        {
          int is_operator = (current_char == '+' || current_char == '-' || current_char == '*' ||
                             current_char == '/' || current_char == '%' || current_char == '=' ||
                             current_char == '<' || current_char == '>');
          if (is_operator)
          {
            wattron(win, COLOR_PAIR(9));
          }
          waddch(win, current_char);
          if (is_operator)
          {
            wattroff(win, COLOR_PAIR(9));
          }
        }
        else if (current_char == '\0')
        {
        }
        else if (isdigit((unsigned char) current_char) ||
                 (current_char == '.' && isdigit((unsigned char) next_char)))
        {
          /* Number literal - collect full number */
          wattron(win, COLOR_PAIR(8));
          waddch(win, current_char);
          int num_idx = char_idx + 1;
          while (raw_line[num_idx] &&
                 (isdigit((unsigned char) raw_line[num_idx]) || raw_line[num_idx] == '.' ||
                  (raw_line[num_idx] == 'e' || raw_line[num_idx] == 'E')))
          {
            waddch(win, raw_line[num_idx]);
            num_idx++;
          }
          wattroff(win, COLOR_PAIR(8));
          char_idx = num_idx - 1;
        }
        else
        {
          waddch(win, current_char);
        }
        if (current_char == '\0')
        {
          break;
        }
      }
      if (current_char == '\0')
      {
        break;
      }
    }
    wattroff(win, COLOR_PAIR(7));
    wattroff(win, COLOR_PAIR(13));
    if (idx == app->pc)
    {
      wattroff(win, A_REVERSE);
    }
    if (line_selected && idx != app->pc)
    {
      wattroff(win, A_REVERSE);
    }
  }
  wrefresh(win);
}

static void ui_draw_vars(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                         int sel_end)
{
  werase(win);
  if (focused)
  {
    wattron(win, A_BOLD);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Variables ^v ");
    wattroff(win, A_BOLD);
  }
  else
  {
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Variables ");
  }
  int height = getmaxy(win) - 2;
  int max_vars = app->nvars;
  int row = 1;
  for (int var_idx = scroll_offset; var_idx < max_vars && row < height + 1; var_idx++)
  {
    int line_selected = 0;
    if (focused && sel_start >= 0 && sel_end >= 0)
    {
      int start_sel = sel_start < sel_end ? sel_start : sel_end;
      int end_sel = sel_start < sel_end ? sel_end : sel_start;
      if (var_idx >= start_sel && var_idx <= end_sel)
      {
        line_selected = 1;
      }
    }
    char buf[1024];
    if (app->vars[var_idx].val.type == V_INT)
    {
      snprintf(buf, sizeof(buf), "%s = %d", app->vars[var_idx].name, app->vars[var_idx].val.i);
    }
    else if (app->vars[var_idx].val.type == V_DOUBLE)
    {
      snprintf(buf, sizeof(buf), "%s = %g", app->vars[var_idx].name, app->vars[var_idx].val.d);
    }
    else if (app->vars[var_idx].val.type == V_STR)
    {
      snprintf(buf, sizeof(buf), "%s = %s", app->vars[var_idx].name, app->vars[var_idx].val.s);
    }
    else
    {
      snprintf(buf, sizeof(buf), "%s = %s", app->vars[var_idx].name,
               app->vars[var_idx].val.b ? "Vrai" : "Faux");
    }
    if ((focused && var_idx == scroll_offset + row - 1) || line_selected)
    {
      wattron(win, A_REVERSE);
    }
    mvwprintw(win, row++, 1, "%s", buf);
    if ((focused && var_idx == scroll_offset + row - 2) || line_selected)
    {
      wattroff(win, A_REVERSE);
    }
  }
  wrefresh(win);
}

static void ui_draw_results(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                            int sel_end)
{
  werase(win);
  if (focused)
  {
    wattron(win, A_BOLD);
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Resultats ^v ");
    wattroff(win, A_BOLD);
  }
  else
  {
    box(win, 0, 0);
    mvwprintw(win, 0, 2, " Resultats ");
  }
  int height = getmaxy(win) - 2;
  char copy[4096];
  snprintf(copy, sizeof(copy), "%s", app->results);
  char* lines[256];
  int num_lines = 0;
  char* save = NULL;
  char* token = strtok_r(copy, "\n", &save);
  while (token && num_lines < 256)
  {
    lines[num_lines++] = token;
    token = strtok_r(NULL, "\n", &save);
  }
  if (scroll_offset > num_lines - height)
  {
    scroll_offset = num_lines > height ? num_lines - height : 0;
  }
  if (scroll_offset < 0)
  {
    scroll_offset = 0;
  }
  int row = 1;
  wattron(win, COLOR_PAIR(3));
  for (int i = scroll_offset; i < num_lines && row < height + 1; i++)
  {
    int line_selected = 0;
    if (focused && sel_start >= 0 && sel_end >= 0)
    {
      int start_sel = sel_start < sel_end ? sel_start : sel_end;
      int end_sel = sel_start < sel_end ? sel_end : sel_start;
      if (i >= start_sel && i <= end_sel)
      {
        line_selected = 1;
      }
    }
    if ((focused && i == scroll_offset + row - 1) || line_selected)
    {
      wattroff(win, COLOR_PAIR(3));
      wattron(win, A_REVERSE | COLOR_PAIR(3));
    }
    mvwprintw(win, row++, 1, "%s", lines[i]);
    if ((focused && i == scroll_offset + row - 2) || line_selected)
    {
      wattroff(win, A_REVERSE | COLOR_PAIR(3));
      wattron(win, COLOR_PAIR(3));
    }
  }
  wattroff(win, COLOR_PAIR(3));
  wrefresh(win);
}

static void ui_draw_status(WINDOW* win, App* app,
                           int speed_ms, // NOLINT(bugprone-easily-swappable-parameters)
                           int cols, FocusPanel focus)
{
  wattron(win, COLOR_PAIR(4));
  const char* focus_names[3] = {"Code", "Variables", "Resultats"};
  /* Minimal status: focus, speed, PC, strict mode */
  char buf[256];
  snprintf(buf, sizeof(buf), "[%s] speed=%dms pc=%d/%d%s  [h]help", focus_names[focus], speed_ms,
           app->pc + 1, app->nstmts, app->strict_vars ? " [STRICT]" : "");
  if ((int) strlen(buf) >= cols)
  {
    buf[cols - 1] = '\0';
  }
  mvwprintw(win, 0, 0, "%s", buf);
  wattroff(win, COLOR_PAIR(4));
  wrefresh(win);
}

static void ui_draw_help(WINDOW* parent, int cols, // NOLINT(bugprone-easily-swappable-parameters)
                         int rows, const Config* cfg)
{
  int help_h = 22;
  int help_w = 68;
  int help_y = (rows - help_h) / 2;
  int help_x = (cols - help_w) / 2;
  if (help_y < 0)
  {
    help_y = 0;
  }
  if (help_x < 0)
  {
    help_x = 0;
  }
  WINDOW* help = newwin(help_h, help_w, help_y, help_x);
  wbkgd(help, COLOR_PAIR(4));
  box(help, 0, 0);
  mvwprintw(help, 0, (help_w - 10) / 2, " AIDE ");
  char line[256];
  int row = 1;
  mvwprintw(help, row++, 2, "Navigation:");
  snprintf(line, sizeof(line), "  Tab / Shift+Tab   Changer panneau (Code/Variables/Resultats)");
  mvwprintw(help, row++, 2, "%s", line);
  mvwprintw(help, row++, 2, "  Haut / Bas        Defiler le panneau actif");
  mvwprintw(help, row++, 2, "  Shift+Haut/Bas    Selectionner du texte");
  mvwprintw(help, row++, 2, "  PageHaut/PageBas  Defiler par page");
  mvwprintw(help, row++, 2, "  Origine / Fin     Debut / fin du panneau");
  row++;
  mvwprintw(help, row++, 2, "Execution:");
  snprintf(line, sizeof(line), "  %c                 Etape par etape",
           cfg->key_step == ' ' ? 'E' : cfg->key_step);
  mvwprintw(help, row++, 2, "%s", line);
  snprintf(line, sizeof(line), "  %c                 Auto-execution", cfg->key_run);
  mvwprintw(help, row++, 2, "%s", line);
  snprintf(line, sizeof(line), "  %c                 Pause / Reprise", cfg->key_pause);
  mvwprintw(help, row++, 2, "%s", line);
  snprintf(line, sizeof(line), "  %c                 Replay (reset)", cfg->key_reset);
  mvwprintw(help, row++, 2, "%s", line);
  mvwprintw(help, row++, 2, "  + / -             Accelerer / Ralentir");
  row++;
  mvwprintw(help, row++, 2, "Presse-papier:");
  mvwprintw(help, row++, 2, "  1 / 2 / 3         Copier tout le panneau (code/vars/resultats)");
  mvwprintw(help, row++, 2, "  Ctrl+C            Copier la selection");
  mvwprintw(help, row++, 2, "  Echap             Effacer la selection");
  row++;
  snprintf(line, sizeof(line), "  %c                 Quitter  |  h / ?  Afficher cette aide",
           cfg->key_quit);
  mvwprintw(help, row++, 2, "%s", line);
  wrefresh(help);
  wgetch(help); /* Wait for key press */
  delwin(help);
  touchwin(parent);
  wrefresh(parent);
}

/* Public API */
void draw_code(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end)
{
  ui_draw_code(win, app, scroll_offset, focused, sel_start, sel_end);
}

void draw_vars(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start, int sel_end)
{
  ui_draw_vars(win, app, scroll_offset, focused, sel_start, sel_end);
}

void draw_results(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
                  int sel_end)
{
  ui_draw_results(win, app, scroll_offset, focused, sel_start, sel_end);
}

void draw_status(WINDOW* win, App* app, int speed_ms, int cols, FocusPanel focus)
{
  ui_draw_status(win, app, speed_ms, cols, focus);
}

void draw_help(WINDOW* parent, int cols, int rows, const Config* cfg)
{
  ui_draw_help(parent, cols, rows, cfg);
}