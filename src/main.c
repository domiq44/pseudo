#include "../include/app.h"
#include "../include/config.h"
#include "../include/log.h"
#include "../include/expr.h"
#include "../include/parser.h"
#include "../include/vm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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

/* ---------- UI ---------- */

static void draw_vars(WINDOW* win, App* app)
{
  werase(win);
  box(win, 0, 0);
  mvwprintw(win, 0, 2, " Variables ");
  int row = 1;
  for (int var_idx = 0; var_idx < app->nvars && row < getmaxy(win) - 1; var_idx++)
  {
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
    mvwprintw(win, row++, 1, "%s", buf);
  }
  wrefresh(win);
}

static void draw_results(WINDOW* win, App* app)
{
  werase(win);
  box(win, 0, 0);
  mvwprintw(win, 0, 2, " Resultats ");
  int row = 1;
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
  int start = num_lines > height ? num_lines - height : 0;
  wattron(win, COLOR_PAIR(3));
  for (int i = start; i < num_lines && row < height + 1; i++)
  {
    mvwprintw(win, row++, 1, "%s", lines[i]);
  }
  wattroff(win, COLOR_PAIR(3));
  wrefresh(win);
}

static void draw_code(WINDOW* win, App* app)
{
  werase(win);
  box(win, 0, 0);
  mvwprintw(win, 0, 2, " Code ");
  int height = getmaxy(win) - 2;
  int start = 0;
  if (app->pc > (height / 2))
  {
    start = app->pc - (height / 2);
  }
  if (start + height > app->nstmts)
  {
    start = app->nstmts - height;
  }
  if (start < 0)
  {
    start = 0;
  }
  for (int i = 0; i < height && start + i < app->nstmts; i++)
  {
    int idx = start + i;
    if (idx == app->pc)
    {
      wattron(win, A_REVERSE);
    }
    mvwprintw(win, i + 1, 2, "%4d ", idx + 1);
    const char* raw_line = app->stmts[idx].raw;
    int col = 7;
    wmove(win, i + 1, col);
    const char* keywords[] = {
        "Algorithm", "Variable", "Begin",      "End",     "For",     "To",         "From",
        "Output",    "If",       "Then",       "Else",    "While",   "Do",         "Repeat",
        "Until",     "Declare",  "Algorithme", "Debut",   "Fin",     "Si",         "Alors",
        "Sinon",     "FinSi",    "Pour",       "FinPour", "TantQue", "FinTantQue", "Repeter",
        "Jusqu",     "Afficher", "Lire",       "Pas",     "Vrai",    "Faux",       NULL,
    };
    int in_str = 0;
    char ident[64];
    int ident_idx = 0;
    for (int char_idx = 0;; char_idx++)
    {
      char current_char = raw_line[char_idx];
      int isident = isalnum((unsigned char) current_char) || current_char == '_';
      if (in_str)
      {
        wattron(win, COLOR_PAIR(2));
        if (current_char == '"')
        {
          waddch(win, current_char);
          wattroff(win, COLOR_PAIR(2));
          in_str = 0;
        }
        else if (current_char == '\0')
        {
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
        if (ident_idx < 63)
        {
          ident[ident_idx++] = current_char;
        }
      }
      else
      {
        if (ident_idx > 0)
        {
          ident[ident_idx] = 0;
          int iskw = 0;
          for (int k = 0; keywords[k]; k++)
          {
            if (!strcasecmp(ident, keywords[k]))
            {
              iskw = 1;
              break;
            }
          }
          if (iskw)
          {
            wattron(win, COLOR_PAIR(1) | A_BOLD);
          }
          wprintw(win, "%s", ident);
          if (iskw)
          {
            wattroff(win, COLOR_PAIR(1) | A_BOLD);
          }
          ident_idx = 0;
        }
        if (current_char == '"')
        {
          in_str = 1;
          wattron(win, COLOR_PAIR(2));
          waddch(win, current_char);
        }
        else if (current_char == '\0')
        {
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
    wattroff(win, COLOR_PAIR(2));
    if (idx == app->pc)
    {
      wattroff(win, A_REVERSE);
    }
  }
  wrefresh(win);
}

static void draw_status(WINDOW* win, App* app, int speed_ms, int cols, int rows)
{
  wattron(win, COLOR_PAIR(4));
  mvwprintw(win, 0, 0,
            "[space]step [a]auto [p]pause [r]replay [+/-]speed [1/2/3]copy "
            "[q]quit  speed=%dms pc=%d/%d  cols=%d rows=%d nstmts=%d%s",
            speed_ms, app->pc + 1, app->nstmts, cols, rows, app->nstmts,
            app->strict_vars ? " [STRICT]" : "");
  wattroff(win, COLOR_PAIR(4));
  wrefresh(win);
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
    init_pair(1, (short) cfg.code_fg, (short) cfg.code_bg);
    init_pair(2, (short) cfg.var_fg, (short) cfg.var_bg);
    init_pair(3, (short) cfg.result_fg, (short) cfg.result_bg);
    init_pair(4, (short) cfg.status_fg, (short) cfg.status_bg);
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
  while (1)
  {
    draw_code(wcode, app);
    draw_vars(wvar, app);
    draw_results(wres, app);
    draw_status(wstatus, app, app->speed_ms, cols, rows);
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
    if (key == '1' || key == '2' || key == '3')
    {
      handle_clipboard(app, key);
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