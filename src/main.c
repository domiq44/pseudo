#include "../include/app.h"
#include "../include/config.h"
#include "../include/log.h"
#include "../include/expr.h"
#include "../include/parser.h"
#include "../include/vm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/wait.h>
#include <unistd.h>

typedef enum
{
  FOCUS_CODE = 0,
  FOCUS_VARS = 1,
  FOCUS_RESULTS = 2,
} FocusPanel;

static App app;

static char filebuf[MAX_FILE_SIZE];

/* ---------- CLI ---------- */

static void load_file(App* app, const char* path)
{
  FILE* file = fopen(path, "r");
  if (!file)
  {
    perror("fopen");
    exit(1);
  }
  size_t bytes_read = fread(filebuf, 1, sizeof filebuf - 1, file);
  filebuf[bytes_read] = 0;
  int truncated = bytes_read == sizeof filebuf - 1 && !feof(file);
  fclose(file);
  if (truncated)
  {
    fprintf(stderr, "%s: file too large (truncated at %zu bytes)\n", path, sizeof filebuf - 1);
    exit(1);
  }
  parse_program(app, filebuf);
}

/* ---------- UI ---------- */

static void draw_vars(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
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

static void draw_results(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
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

static void draw_code(WINDOW* win, App* app, int scroll_offset, bool focused, int sel_start,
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

static void draw_status(WINDOW* win, App* app, int speed_ms,
                        int cols, // NOLINT(bugprone-easily-swappable-parameters)
                        FocusPanel focus)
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

static void draw_help(WINDOW* parent, int cols,
                      int rows, // NOLINT(bugprone-easily-swappable-parameters)
                      const Config* cfg)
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

static void copy_selection_to_clipboard(FocusPanel focus, App* app, int sel_start, int sel_end)
{
  FILE* clip = NULL;
  if (access("/usr/bin/xclip", X_OK) == 0)
  {
    /* popen is used for clipboard integration; these are trusted commands */
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    clip = popen("xclip -selection clipboard", "w");
  }
  else if (access("/usr/bin/pbcopy", X_OK) == 0)
  {
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    clip = popen("pbcopy", "w");
  }
  if (!clip)
  {
    return;
  }
  if (sel_start < 0 || sel_end < 0)
  {
    pclose(clip);
    return;
  }
  int start = sel_start < sel_end ? sel_start : sel_end;
  int end = sel_start < sel_end ? sel_end : sel_start;
  if (focus == FOCUS_CODE) /* Code */
  {
    for (int i = start; i <= end && i < app->nstmts; i++)
    {
      fprintf(clip, "%s\n", app->stmts[i].raw);
    }
  }
  else if (focus == FOCUS_VARS) /* Variables */
  {
    for (int i = start; i <= end && i < app->nvars; i++)
    {
      Var* var_ptr = &app->vars[i];
      if (var_ptr->val.type == V_INT)
      {
        fprintf(clip, "%s=%d\n", var_ptr->name, var_ptr->val.i);
      }
      else if (var_ptr->val.type == V_DOUBLE)
      {
        fprintf(clip, "%s=%g\n", var_ptr->name, var_ptr->val.d);
      }
      else if (var_ptr->val.type == V_STR)
      {
        fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.s);
      }
      else
      {
        fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.b ? "Vrai" : "Faux");
      }
    }
  }
  else if (focus == FOCUS_RESULTS) /* Results */
  {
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
    for (int i = start; i <= end && i < num_lines; i++)
    {
      fprintf(clip, "%s\n", lines[i]);
    }
  }
  pclose(clip);
}

static void handle_clipboard(App* app, int key)
{
  FILE* clip = NULL;
  if (access("/usr/bin/xclip", X_OK) == 0)
  {
    /* popen is used for clipboard integration; these are trusted commands */
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    clip = popen("xclip -selection clipboard", "w");
  }
  else if (access("/usr/bin/pbcopy", X_OK) == 0)
  {
    /* NOLINTNEXTLINE(bugprone-command-processor) */
    clip = popen("pbcopy", "w");
  }
  if (clip)
  {
    if (key == '1')
    {
      for (int stmt_idx = 0; stmt_idx < app->nstmts; stmt_idx++)
      {
        fprintf(clip, "%s\n", app->stmts[stmt_idx].raw);
      }
    }
    else if (key == '2')
    {
      for (int var_idx = 0; var_idx < app->nvars; var_idx++)
      {
        Var* var_ptr = &app->vars[var_idx];
        if (var_ptr->val.type == V_INT)
        {
          fprintf(clip, "%s=%d\n", var_ptr->name, var_ptr->val.i);
        }
        else if (var_ptr->val.type == V_DOUBLE)
        {
          fprintf(clip, "%s=%g\n", var_ptr->name, var_ptr->val.d);
        }
        else if (var_ptr->val.type == V_STR)
        {
          fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.s);
        }
        else
        {
          fprintf(clip, "%s=%s\n", var_ptr->name, var_ptr->val.b ? "Vrai" : "Faux");
        }
      }
    }
    else
    {
      fprintf(clip, "%s\n", app->results);
    }
    pclose(clip);
  }
}

typedef struct
{
  WINDOW** wcode;
  WINDOW** wvar;
  WINDOW** wres;
  WINDOW** wstatus;
} ResizeWindows;

static void handle_resize(ResizeWindows* wins, int* leftw, int* rtoph, int* rows, int* cols)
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

/* ---------- execution controller ---------- */

/* Runs the whole program without UI, prints results on stdout and returns
 * a process status: 0 when no error was recorded (parse or execution),
 * 1 otherwise, so batch mode can gate CI/pipeline runs. */
static int run_batch(App* app)
{
  reset_exec(app);
  while (app->running)
  {
    step_one(app);
  }
  fputs(app->results, stdout);
  return app->error_count > 0 ? 1 : 0;
}

static void run_ui(App* app)
{
  initscr();
  cbreak();
  noecho();
  keypad(stdscr, TRUE);
  curs_set(0);
  Config cfg;
  config_load(&cfg);
  if (has_colors())
  {
    start_color();
    /* UI colors */
    init_pair(1, (short) cfg.code_fg, (short) cfg.code_bg);
    init_pair(2, (short) cfg.var_fg, (short) cfg.var_bg);
    init_pair(3, (short) cfg.result_fg, (short) cfg.result_bg);
    init_pair(4, (short) cfg.status_fg, (short) cfg.status_bg);
    /* Syntax highlighting colors */
    init_pair(5, (short) cfg.kw_fg, (short) cfg.kw_bg);            /* Keywords */
    init_pair(6, (short) cfg.type_fg, (short) cfg.type_bg);        /* Types */
    init_pair(7, (short) cfg.str_fg, (short) cfg.str_bg);          /* Strings */
    init_pair(8, (short) cfg.num_fg, (short) cfg.num_bg);          /* Numbers */
    init_pair(9, (short) cfg.op_fg, (short) cfg.op_bg);            /* Operators */
    init_pair(10, (short) cfg.var_fg2, (short) cfg.var_bg2);       /* Variables */
    init_pair(11, (short) cfg.bool_fg, (short) cfg.bool_bg);       /* Booleans */
    init_pair(12, (short) cfg.builtin_fg, (short) cfg.builtin_bg); /* Builtins */
    init_pair(13, (short) cfg.comment_fg, (short) cfg.comment_bg); /* Comments */
  }
  int rows;
  int cols;
  getmaxyx(stdscr, rows, cols);
  int leftw = cols * 2 / 3;
  int rtoph = rows / 2;
  WINDOW* wcode = newwin(rows - 1, leftw, 0, 0);
  WINDOW* wvar = newwin(rtoph, cols - leftw, 0, leftw);
  WINDOW* wres = newwin(rows - 1 - rtoph, cols - leftw, rtoph, leftw);
  WINDOW* wstatus = newwin(1, cols, rows - 1, 0);
  app->speed_ms = 300;
  reset_exec(app);
  int key;
  int auto_run = 0;
  FocusPanel focus = FOCUS_CODE;
  int code_scroll = 0;
  int vars_scroll = 0;
  int results_scroll = 0;
  /* Selection state */
  int code_sel_start = -1;
  int code_sel_end = -1;
  int vars_sel_start = -1;
  int vars_sel_end = -1;
  int res_sel_start = -1;
  int res_sel_end = -1;
  bool selecting = false;
  while (1)
  {
    draw_code(wcode, app, code_scroll, focus == 0, code_sel_start, code_sel_end);
    draw_vars(wvar, app, vars_scroll, focus == 1, vars_sel_start, vars_sel_end);
    draw_results(wres, app, results_scroll, focus == 2, res_sel_start, res_sel_end);
    draw_status(wstatus, app, app->speed_ms, cols, focus);
    wrefresh(wstatus);
    if (auto_run && app->running && !app->paused)
    {
      step_one(app);
      if (!app->running)
      {
        auto_run = 0;
      }
      napms(app->speed_ms);
    }
    nodelay(stdscr, TRUE);
    key = getch();
    nodelay(stdscr, FALSE);
    if (key == ERR)
    {
      continue;
    }
    /* Focus switching: Tab/Shift-Tab or Ctrl+Tab */
    if (key == '\t' || key == KEY_BTAB || key == 9 || key == 353)
    {
      if (key == KEY_BTAB || key == 353) /* Shift-Tab */
      {
        focus = (focus + 2) % 3;
      }
      else
      {
        focus = (focus + 1) % 3;
      }
      /* Clear selection on focus change */
      code_sel_start = code_sel_end = -1;
      vars_sel_start = vars_sel_end = -1;
      res_sel_start = res_sel_end = -1;
      selecting = false;
    }
    /* Scrolling */
    if (key == KEY_UP)
    {
      if (focus == 0 && code_scroll > 0)
      {
        code_scroll--;
      }
      else if (focus == 1 && vars_scroll > 0)
      {
        vars_scroll--;
      }
      else if (focus == 2 && results_scroll > 0)
      {
        results_scroll--;
      }
    }
    /* Selection with Shift+Up/Down */
    if (key == 560) /* KEY_SUP - Shift+Up */
    {
      if (focus == 0)
      {
        if (!selecting)
        {
          code_sel_start = code_scroll + ((getmaxy(wcode) - 2) / 2);
          code_sel_end = code_sel_start;
          selecting = true;
        }
        if (code_sel_end > 0)
        {
          code_sel_end--;
        }
        if (code_sel_end < code_scroll)
        {
          code_scroll = code_sel_end;
        }
      }
      else if (focus == 1)
      {
        if (!selecting)
        {
          vars_sel_start = vars_scroll + ((getmaxy(wvar) - 2) / 2);
          vars_sel_end = vars_sel_start;
          selecting = true;
        }
        if (vars_sel_end > 0)
        {
          vars_sel_end--;
        }
        if (vars_sel_end < vars_scroll)
        {
          vars_scroll = vars_sel_end;
        }
      }
      else if (focus == 2)
      {
        if (!selecting)
        {
          res_sel_start = results_scroll + ((getmaxy(wres) - 2) / 2);
          res_sel_end = res_sel_start;
          selecting = true;
        }
        if (res_sel_end > 0)
        {
          res_sel_end--;
        }
        if (res_sel_end < results_scroll)
        {
          results_scroll = res_sel_end;
        }
      }
    }
    if (key == 525) /* KEY_SDOWN - Shift+Down */
    {
      if (focus == 0)
      {
        if (!selecting)
        {
          code_sel_start = code_scroll + ((getmaxy(wcode) - 2) / 2);
          code_sel_end = code_sel_start;
          selecting = true;
        }
        if (code_sel_end + 1 < app->nstmts)
        {
          code_sel_end++;
        }
        if (code_sel_end >= code_scroll + getmaxy(wcode) - 2)
        {
          code_scroll = code_sel_end - (getmaxy(wcode) - 2) + 1;
        }
      }
      else if (focus == 1)
      {
        if (!selecting)
        {
          vars_sel_start = vars_scroll + ((getmaxy(wvar) - 2) / 2);
          vars_sel_end = vars_sel_start;
          selecting = true;
        }
        if (vars_sel_end + 1 < app->nvars)
        {
          vars_sel_end++;
        }
        if (vars_sel_end >= vars_scroll + getmaxy(wvar) - 2)
        {
          vars_scroll = vars_sel_end - (getmaxy(wvar) - 2) + 1;
        }
      }
      else if (focus == 2)
      {
        if (!selecting)
        {
          res_sel_start = results_scroll + ((getmaxy(wres) - 2) / 2);
          res_sel_end = res_sel_start;
          selecting = true;
        }
        /* Count result lines */
        char copy[4096];
        snprintf(copy, sizeof(copy), "%s", app->results);
        char* save = NULL;
        int num_lines = 0;
        strtok_r(copy, "\n", &save);
        while (strtok_r(NULL, "\n", &save))
        {
          num_lines++;
        }
        if (res_sel_end + 1 < num_lines)
        {
          res_sel_end++;
        }
        if (res_sel_end >= results_scroll + getmaxy(wres) - 2)
        {
          results_scroll = res_sel_end - (getmaxy(wres) - 2) + 1;
        }
      }
    }
    if (key == KEY_DOWN)
    {
      int code_height = getmaxy(wcode) - 2;
      int vars_height = getmaxy(wvar) - 2;
      int res_height = getmaxy(wres) - 2;
      if (focus == 0 && code_scroll + code_height < app->nstmts)
      {
        code_scroll++;
      }
      else if (focus == 1 && vars_scroll + vars_height < app->nvars)
      {
        vars_scroll++;
      }
      else if (focus == 2)
      {
        /* Count result lines */
        char copy[4096];
        snprintf(copy, sizeof(copy), "%s", app->results);
        char* save = NULL;
        int num_lines = 0;
        strtok_r(copy, "\n", &save);
        while (strtok_r(NULL, "\n", &save))
        {
          num_lines++;
        }
        if (results_scroll + res_height < num_lines)
        {
          results_scroll++;
        }
      }
    }
    if (key == KEY_PPAGE) /* Page Up */
    {
      int code_height = getmaxy(wcode) - 2;
      int vars_height = getmaxy(wvar) - 2;
      int res_height = getmaxy(wres) - 2;
      if (focus == 0)
      {
        code_scroll = code_scroll > code_height ? code_scroll - code_height : 0;
      }
      else if (focus == 1)
      {
        vars_scroll = vars_scroll > vars_height ? vars_scroll - vars_height : 0;
      }
      else if (focus == 2)
      {
        results_scroll = results_scroll > res_height ? results_scroll - res_height : 0;
      }
    }
    if (key == KEY_NPAGE) /* Page Down */
    {
      int code_height = getmaxy(wcode) - 2;
      int vars_height = getmaxy(wvar) - 2;
      int res_height = getmaxy(wres) - 2;
      if (focus == 0 && code_scroll + code_height < app->nstmts)
      {
        code_scroll += code_height;
      }
      else if (focus == 1 && vars_scroll + vars_height < app->nvars)
      {
        vars_scroll += vars_height;
      }
      else if (focus == 2)
      {
        char copy[4096];
        snprintf(copy, sizeof(copy), "%s", app->results);
        char* save = NULL;
        int num_lines = 0;
        strtok_r(copy, "\n", &save);
        while (strtok_r(NULL, "\n", &save))
        {
          num_lines++;
        }
        if (results_scroll + res_height < num_lines)
        {
          results_scroll += res_height;
        }
      }
    }
    if (key == KEY_HOME)
    {
      if (focus == 0)
      {
        code_scroll = 0;
      }
      else if (focus == 1)
      {
        vars_scroll = 0;
      }
      else if (focus == 2)
      {
        results_scroll = 0;
      }
    }
    if (key == KEY_END)
    {
      int code_height = getmaxy(wcode) - 2;
      int vars_height = getmaxy(wvar) - 2;
      int res_height = getmaxy(wres) - 2;
      if (focus == 0)
      {
        code_scroll = app->nstmts > code_height ? app->nstmts - code_height : 0;
      }
      else if (focus == 1)
      {
        vars_scroll = app->nvars > vars_height ? app->nvars - vars_height : 0;
      }
      else if (focus == 2)
      {
        char copy[4096];
        snprintf(copy, sizeof(copy), "%s", app->results);
        char* save = NULL;
        int num_lines = 0;
        strtok_r(copy, "\n", &save);
        while (strtok_r(NULL, "\n", &save))
        {
          num_lines++;
        }
        results_scroll = num_lines > res_height ? num_lines - res_height : 0;
      }
    }
    if (key == '1' || key == '2' || key == '3')
    {
      handle_clipboard(app, key);
    }
    /* Copy selection with Ctrl+C (ASCII 3) */
    if (key == 3) /* Ctrl+C */
    {
      if (focus == 0)
      {
        copy_selection_to_clipboard(focus, app, code_sel_start, code_sel_end);
      }
      else if (focus == 1)
      {
        copy_selection_to_clipboard(focus, app, vars_sel_start, vars_sel_end);
      }
      else
      {
        copy_selection_to_clipboard(focus, app, res_sel_start, res_sel_end);
      }
    }
    /* Clear selection on Escape */
    if (key == 27) /* Escape */
    {
      code_sel_start = code_sel_end = -1;
      vars_sel_start = vars_sel_end = -1;
      res_sel_start = res_sel_end = -1;
      selecting = false;
    }
    /* Help screen with h or ? */
    if (key == 'h' || key == '?')
    {
      draw_help(stdscr, cols, rows, &cfg);
    }
    if (key == KEY_RESIZE)
    {
      ResizeWindows wins = {&wcode, &wvar, &wres, &wstatus};
      handle_resize(&wins, &leftw, &rtoph, &rows, &cols);
    }
    if (key == cfg.key_quit)
    {
      break;
    }
    if (key == cfg.key_step)
    {
      step_one(app);
    }
    if (key == cfg.key_run)
    {
      auto_run = 1;
      app->paused = 0;
    }
    if (key == cfg.key_pause)
    {
      app->paused = !app->paused;
    }
    if (key == cfg.key_reset)
    {
      reset_exec(app);
      auto_run = 0;
      code_scroll = 0;
      vars_scroll = 0;
      results_scroll = 0;
      code_sel_start = code_sel_end = -1;
      vars_sel_start = vars_sel_end = -1;
      res_sel_start = res_sel_end = -1;
      selecting = false;
    }
    if (key == '+')
    {
      app->speed_ms -= 50;
      if (app->speed_ms < 10)
      {
        app->speed_ms = 10;
      }
    }
    if (key == '-')
    {
      app->speed_ms += 50;
    }
  }
  endwin();
}

/* ---------- entry point ---------- */

int main(int argc, char** argv)
{
  app.max_steps = DEFAULT_MAX_STEPS;
  int arg_idx = 1;
  const char* file_path = NULL;
  while (arg_idx < argc)
  {
    if (!strcmp(argv[arg_idx], "--help") || !strcmp(argv[arg_idx], "-h"))
    {
      printf("Usage: %s [--log file] [--strict] [--batch] [--max-steps n] pseudo.txt\n", argv[0]);
      printf("\n");
      printf("Options:\n");
      printf("  --log file    Activer la journalisation dans le fichier spécifié\n");
      printf("  --strict      Activer le mode strict (erreurs sur variables non déclarées)\n");
      printf("  --batch       Exécution sans interface ncurses (résultat sur stdout)\n");
      printf("  --max-steps n Plafond d'étapes d'exécution (0 = illimité, défaut %d)\n",
             DEFAULT_MAX_STEPS);
      printf("  --help, -h    Afficher cette aide\n");
      printf("\n");
      printf("Exécute un fichier de pseudo-code avec interface ncurses.\n");
      printf("Appuyez sur [espace] pour pas à pas, [a] pour auto, [q] pour quitter.\n");
      return 0;
    }
    if (!strcmp(argv[arg_idx], "--log") && arg_idx + 1 < argc)
    {
      app.logfp = fopen(argv[arg_idx + 1], "w");
      log_init(app.logfp);
      arg_idx += 2;
    }
    else if (!strcmp(argv[arg_idx], "--strict"))
    {
      app.strict_vars = 1;
      arg_idx++;
    }
    else if (!strcmp(argv[arg_idx], "--batch"))
    {
      app.batch = 1;
      arg_idx++;
    }
    else if (!strcmp(argv[arg_idx], "--max-steps") && arg_idx + 1 < argc)
    {
      char* endptr = NULL;
      long parsed_steps = strtol(argv[arg_idx + 1], &endptr, 10);
      if (endptr == argv[arg_idx + 1] || *endptr != '\0' || parsed_steps < 0)
      {
        fprintf(stderr, "%s: --max-steps requires a non-negative integer\n", argv[0]);
        return 1;
      }
      app.max_steps = parsed_steps;
      arg_idx += 2;
    }
    else
    {
      file_path = argv[arg_idx];
      arg_idx++;
    }
  }
  if (!file_path)
  {
    fprintf(stderr, "usage: %s [--log file] [--strict] [--batch] [--max-steps n] pseudo.txt\n",
            argv[0]);
    return 1;
  }
  load_file(&app, file_path);
  if (app.batch)
  {
    int status = run_batch(&app);
    if (status != 0)
    {
      fprintf(stderr, "%s: %d error(s) during execution\n", argv[0], app.error_count);
    }
    return status;
  }
  run_ui(&app);
  return 0;
}