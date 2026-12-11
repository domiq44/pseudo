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
  int code_fg, code_bg;
  int var_fg, var_bg;
  int result_fg, result_bg;
  int status_fg, status_bg;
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
