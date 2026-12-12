/**
 * @file config.h
 * @brief Gestion du fichier de configuration utilisateur
 * @details Génère un fichier de config par défaut au premier lancement
 * et le relit à chaque démarrage pour appliquer les personnalisations.
 */
#ifndef CONFIG_H
#define CONFIG_H

typedef struct
{
  /* UI colors */
  int code_fg, code_bg;
  int var_fg, var_bg;
  int result_fg, result_bg;
  int status_fg, status_bg;

  /* Syntax highlighting colors */
  int kw_fg, kw_bg;           /* Keywords (control flow, declarations, I/O) */
  int type_fg, type_bg;       /* Type names (entier, reel, chaine, etc.) */
  int str_fg, str_bg;         /* String literals */
  int num_fg, num_bg;         /* Numbers (integers, floats) */
  int op_fg, op_bg;           /* Operators (+, -, *, /, %, =, <>, <=, >=, <, >, <-) */
  int var_fg2, var_bg2;       /* Variable identifiers */
  int bool_fg, bool_bg;       /* Boolean literals (Vrai, Faux, True, False) */
  int builtin_fg, builtin_bg; /* Built-in functions/constants */
  int comment_fg, comment_bg; /* Comments */

  /* Shortcuts */
  char key_step;
  char key_run;
  char key_pause;
  char key_reset;
  char key_quit;
} Config;

void config_defaults(Config* cfg);
int config_color_from_name(const char* name);
const char* config_color_name(int color);
int config_load(Config* cfg);
int config_save(const Config* cfg);
const char* config_get_path(void);

#endif
