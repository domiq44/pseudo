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
  Config cfg;
  config_load(&cfg);
  if (ui_init(&cfg) != 0)
  {
    fprintf(stderr, "%s: impossible d'initialiser l'interface ncurses\n", argv[0]);
    return 1;
  }
  ui_run(&app, &cfg);
  ui_cleanup();
  return 0;
}