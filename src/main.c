/**
 * @file main.c
 * @brief Point d'entrée et contrôleur d'exécution de l'interpréteur
 * @details CLI, chargement fichier, orchestration batch/UI.
 */
#include "../include/app.h"
#include "../include/config.h"
#include "../include/log.h"
#include "../include/expr.h"
#include "../include/parser.h"
#include "../include/vm.h"
#include "../include/ui.h"
#include "../include/clipboard.h"
#include "../include/resize.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/wait.h>
#include <unistd.h>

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
    draw_code(wcode, app, code_scroll, focus == FOCUS_CODE, code_sel_start, code_sel_end);
    draw_vars(wvar, app, vars_scroll, focus == FOCUS_VARS, vars_sel_start, vars_sel_end);
    draw_results(wres, app, results_scroll, focus == FOCUS_RESULTS, res_sel_start, res_sel_end);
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
      if (focus == FOCUS_CODE && code_scroll > 0)
      {
        code_scroll--;
      }
      else if (focus == FOCUS_VARS && vars_scroll > 0)
      {
        vars_scroll--;
      }
      else if (focus == FOCUS_RESULTS && results_scroll > 0)
      {
        results_scroll--;
      }
    }
    /* Selection with Shift+Up/Down */
    if (key == 560) /* KEY_SUP - Shift+Up */
    {
      if (focus == FOCUS_CODE)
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
      else if (focus == FOCUS_VARS)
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
      else if (focus == FOCUS_RESULTS)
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
      if (focus == FOCUS_CODE)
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
      else if (focus == FOCUS_VARS)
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
      else if (focus == FOCUS_RESULTS)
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
      if (focus == FOCUS_CODE && code_scroll + code_height < app->nstmts)
      {
        code_scroll++;
      }
      else if (focus == FOCUS_VARS && vars_scroll + vars_height < app->nvars)
      {
        vars_scroll++;
      }
      else if (focus == FOCUS_RESULTS)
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
      if (focus == FOCUS_CODE)
      {
        code_scroll = code_scroll > code_height ? code_scroll - code_height : 0;
      }
      else if (focus == FOCUS_VARS)
      {
        vars_scroll = vars_scroll > vars_height ? vars_scroll - vars_height : 0;
      }
      else if (focus == FOCUS_RESULTS)
      {
        results_scroll = results_scroll > res_height ? results_scroll - res_height : 0;
      }
    }
    if (key == KEY_NPAGE) /* Page Down */
    {
      int code_height = getmaxy(wcode) - 2;
      int vars_height = getmaxy(wvar) - 2;
      int res_height = getmaxy(wres) - 2;
      if (focus == FOCUS_CODE && code_scroll + code_height < app->nstmts)
      {
        code_scroll += code_height;
      }
      else if (focus == FOCUS_VARS && vars_scroll + vars_height < app->nvars)
      {
        vars_scroll += vars_height;
      }
      else if (focus == FOCUS_RESULTS)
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
      if (focus == FOCUS_CODE)
      {
        code_scroll = 0;
      }
      else if (focus == FOCUS_VARS)
      {
        vars_scroll = 0;
      }
      else if (focus == FOCUS_RESULTS)
      {
        results_scroll = 0;
      }
    }
    if (key == KEY_END)
    {
      int code_height = getmaxy(wcode) - 2;
      int vars_height = getmaxy(wvar) - 2;
      int res_height = getmaxy(wres) - 2;
      if (focus == FOCUS_CODE)
      {
        code_scroll = app->nstmts > code_height ? app->nstmts - code_height : 0;
      }
      else if (focus == FOCUS_VARS)
      {
        vars_scroll = app->nvars > vars_height ? app->nvars - vars_height : 0;
      }
      else if (focus == FOCUS_RESULTS)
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
      if (focus == FOCUS_CODE)
      {
        copy_selection_to_clipboard(focus, app, code_sel_start, code_sel_end);
      }
      else if (focus == FOCUS_VARS)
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