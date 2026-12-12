/**
 * @file config.c
 * @brief Gestion du fichier de configuration utilisateur
 */
#include "../include/config.h"
#include "../include/utils.h"
#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static void config_path_buf(char* buf, size_t size)
{
  const char* xdg = getenv("XDG_CONFIG_HOME");
  if (xdg && xdg[0])
  {
    snprintf(buf, size, "%s/pseudo/config.ini", xdg);
  }
  else
  {
    const char* home = getenv("HOME");
    if (!home)
    {
      home = ".";
    }
    snprintf(buf, size, "%s/.config/pseudo/config.ini", home);
  }
}

const char* config_get_path(void)
{
  static char buf[512];
  config_path_buf(buf, sizeof(buf));
  return buf;
}

void config_defaults(Config* cfg)
{
  /* UI colors */
  cfg->code_fg = COLOR_BLUE;
  cfg->code_bg = COLOR_BLACK;
  cfg->var_fg = COLOR_GREEN;
  cfg->var_bg = COLOR_BLACK;
  cfg->result_fg = COLOR_YELLOW;
  cfg->result_bg = COLOR_BLACK;
  cfg->status_fg = COLOR_WHITE;
  cfg->status_bg = COLOR_BLACK;

  /* Syntax highlighting colors */
  cfg->kw_fg = COLOR_CYAN;
  cfg->kw_bg = COLOR_BLACK;
  cfg->type_fg = COLOR_MAGENTA;
  cfg->type_bg = COLOR_BLACK;
  cfg->str_fg = COLOR_GREEN;
  cfg->str_bg = COLOR_BLACK;
  cfg->num_fg = COLOR_YELLOW;
  cfg->num_bg = COLOR_BLACK;
  cfg->op_fg = COLOR_RED;
  cfg->op_bg = COLOR_BLACK;
  cfg->var_fg2 = COLOR_WHITE;
  cfg->var_bg2 = COLOR_BLACK;
  cfg->bool_fg = COLOR_CYAN;
  cfg->bool_bg = COLOR_BLACK;
  cfg->builtin_fg = COLOR_MAGENTA;
  cfg->builtin_bg = COLOR_BLACK;
  cfg->comment_fg = COLOR_BLUE;
  cfg->comment_bg = COLOR_BLACK;

  /* Shortcuts */
  cfg->key_step = ' ';
  cfg->key_run = 'a';
  cfg->key_pause = 'p';
  cfg->key_reset = 'r';
  cfg->key_quit = 'q';
}

int config_color_from_name(const char* name)
{
  if (!name)
  {
    return COLOR_WHITE;
  }
  if (strcmp(name, "black") == 0)
  {
    return COLOR_BLACK;
  }
  if (strcmp(name, "red") == 0)
  {
    return COLOR_RED;
  }
  if (strcmp(name, "green") == 0)
  {
    return COLOR_GREEN;
  }
  if (strcmp(name, "yellow") == 0)
  {
    return COLOR_YELLOW;
  }
  if (strcmp(name, "blue") == 0)
  {
    return COLOR_BLUE;
  }
  if (strcmp(name, "magenta") == 0)
  {
    return COLOR_MAGENTA;
  }
  if (strcmp(name, "cyan") == 0)
  {
    return COLOR_CYAN;
  }
  if (strcmp(name, "white") == 0)
  {
    return COLOR_WHITE;
  }
  return COLOR_WHITE;
}

const char* config_color_name(int color)
{
  switch (color)
  {
  case COLOR_BLACK:
    return "black";
  case COLOR_RED:
    return "red";
  case COLOR_GREEN:
    return "green";
  case COLOR_YELLOW:
    return "yellow";
  case COLOR_BLUE:
    return "blue";
  case COLOR_MAGENTA:
    return "magenta";
  case COLOR_CYAN:
    return "cyan";
  default:
    return "white";
  }
  return "white";
}

static int parse_color_value(const char* val)
{
  return config_color_from_name(val);
}

static char parse_key_value(const char* val)
{
  if (!val || !val[0])
  {
    return 0;
  }
  if (strcmp(val, "space") == 0)
  {
    return ' ';
  }
  return val[0];
}

int config_load(Config* cfg)
{
  config_defaults(cfg);
  char path[512];
  config_path_buf(path, sizeof(path));

  FILE* file = fopen(path, "r");
  if (!file)
  {
    /* Premier lancement : créer le fichier avec les défauts */
    config_save(cfg);
    return 1;
  }

  char line[256];
  char section[64] = "";
  while (fgets(line, sizeof(line), file))
  {
    char* parse_ptr = line;
    while (*parse_ptr == ' ' || *parse_ptr == '\t')
    {
      parse_ptr++;
    }
    if (*parse_ptr == '#' || *parse_ptr == ';' || *parse_ptr == '\n' || *parse_ptr == '\0')
    {
      continue;
    }
    if (*parse_ptr == '[')
    {
      char* end_ptr = strchr(parse_ptr, ']');
      if (end_ptr)
      {
        size_t len = end_ptr - parse_ptr - 1;
        if (len < sizeof(section))
        {
          memcpy(section, parse_ptr + 1, len);
          section[len] = '\0';
        }
      }
      continue;
    }
    char* eq_pos = strchr(parse_ptr, '=');
    if (!eq_pos)
    {
      continue;
    }
    *eq_pos = '\0';
    char* key = parse_ptr;
    char* val = eq_pos + 1;
    /* trim trailing whitespace on key */
    char* key_end = key + strlen(key) - 1;
    while (key_end > key &&
           (*key_end == ' ' || *key_end == '\t' || *key_end == '\n' || *key_end == '\r'))
    {
      *key_end-- = '\0';
    }
    while (*val == ' ' || *val == '\t')
    {
      val++;
    }
    char* val_end = val + strlen(val) - 1;
    while (val_end > val &&
           (*val_end == ' ' || *val_end == '\t' || *val_end == '\n' || *val_end == '\r'))
    {
      *val_end-- = '\0';
    }

    if (strcmp(section, "colors") == 0)
    {
      if (strcmp(key, "code_fg") == 0)
      {
        cfg->code_fg = parse_color_value(val);
      }
      else if (strcmp(key, "code_bg") == 0)
      {
        cfg->code_bg = parse_color_value(val);
      }
      else if (strcmp(key, "var_fg") == 0)
      {
        cfg->var_fg = parse_color_value(val);
      }
      else if (strcmp(key, "var_bg") == 0)
      {
        cfg->var_bg = parse_color_value(val);
      }
      else if (strcmp(key, "result_fg") == 0)
      {
        cfg->result_fg = parse_color_value(val);
      }
      else if (strcmp(key, "result_bg") == 0)
      {
        cfg->result_bg = parse_color_value(val);
      }
      else if (strcmp(key, "status_fg") == 0)
      {
        cfg->status_fg = parse_color_value(val);
      }
      else if (strcmp(key, "status_bg") == 0)
      {
        cfg->status_bg = parse_color_value(val);
      }
      else if (strcmp(key, "kw_fg") == 0)
      {
        cfg->kw_fg = parse_color_value(val);
      }
      else if (strcmp(key, "kw_bg") == 0)
      {
        cfg->kw_bg = parse_color_value(val);
      }
      else if (strcmp(key, "type_fg") == 0)
      {
        cfg->type_fg = parse_color_value(val);
      }
      else if (strcmp(key, "type_bg") == 0)
      {
        cfg->type_bg = parse_color_value(val);
      }
      else if (strcmp(key, "str_fg") == 0)
      {
        cfg->str_fg = parse_color_value(val);
      }
      else if (strcmp(key, "str_bg") == 0)
      {
        cfg->str_bg = parse_color_value(val);
      }
      else if (strcmp(key, "num_fg") == 0)
      {
        cfg->num_fg = parse_color_value(val);
      }
      else if (strcmp(key, "num_bg") == 0)
      {
        cfg->num_bg = parse_color_value(val);
      }
      else if (strcmp(key, "op_fg") == 0)
      {
        cfg->op_fg = parse_color_value(val);
      }
      else if (strcmp(key, "op_bg") == 0)
      {
        cfg->op_bg = parse_color_value(val);
      }
      else if (strcmp(key, "var_fg2") == 0)
      {
        cfg->var_fg2 = parse_color_value(val);
      }
      else if (strcmp(key, "var_bg2") == 0)
      {
        cfg->var_bg2 = parse_color_value(val);
      }
      else if (strcmp(key, "bool_fg") == 0)
      {
        cfg->bool_fg = parse_color_value(val);
      }
      else if (strcmp(key, "bool_bg") == 0)
      {
        cfg->bool_bg = parse_color_value(val);
      }
      else if (strcmp(key, "builtin_fg") == 0)
      {
        cfg->builtin_fg = parse_color_value(val);
      }
      else if (strcmp(key, "builtin_bg") == 0)
      {
        cfg->builtin_bg = parse_color_value(val);
      }
      else if (strcmp(key, "comment_fg") == 0)
      {
        cfg->comment_fg = parse_color_value(val);
      }
      else if (strcmp(key, "comment_bg") == 0)
      {
        cfg->comment_bg = parse_color_value(val);
      }
    }
    else if (strcmp(section, "shortcuts") == 0)
    {
      if (strcmp(key, "step") == 0)
      {
        cfg->key_step = parse_key_value(val);
      }
      else if (strcmp(key, "run") == 0)
      {
        cfg->key_run = parse_key_value(val);
      }
      else if (strcmp(key, "pause") == 0)
      {
        cfg->key_pause = parse_key_value(val);
      }
      else if (strcmp(key, "reset") == 0)
      {
        cfg->key_reset = parse_key_value(val);
      }
      else if (strcmp(key, "quit") == 0)
      {
        cfg->key_quit = parse_key_value(val);
      }
    }
  }
  fclose(file);
  return 0;
}

int config_save(const Config* cfg)
{
  char path[512];
  config_path_buf(path, sizeof(path));

  /* créer le répertoire parent (et ses ancêtres manquants) */
  char dir[512];
  safe_strcpy(dir, path, sizeof(dir));
  char* slash = strrchr(dir, '/');
  if (slash)
  {
    *slash = '\0';
    for (char* dir_ptr = dir + 1; *dir_ptr; dir_ptr++)
    {
      if (*dir_ptr == '/')
      {
        *dir_ptr = '\0';
        mkdir(dir, 0755);
        *dir_ptr = '/';
      }
    }
    mkdir(dir, 0755);
  }

  FILE* file = fopen(path, "w");
  if (!file)
  {
    return -1;
  }

  fprintf(file, "[colors]\n");
  fprintf(file, "code_fg=%s\n", config_color_name(cfg->code_fg));
  fprintf(file, "code_bg=%s\n", config_color_name(cfg->code_bg));
  fprintf(file, "var_fg=%s\n", config_color_name(cfg->var_fg));
  fprintf(file, "var_bg=%s\n", config_color_name(cfg->var_bg));
  fprintf(file, "result_fg=%s\n", config_color_name(cfg->result_fg));
  fprintf(file, "result_bg=%s\n", config_color_name(cfg->result_bg));
  fprintf(file, "status_fg=%s\n", config_color_name(cfg->status_fg));
  fprintf(file, "status_bg=%s\n", config_color_name(cfg->status_bg));
  fprintf(file, "kw_fg=%s\n", config_color_name(cfg->kw_fg));
  fprintf(file, "kw_bg=%s\n", config_color_name(cfg->kw_bg));
  fprintf(file, "type_fg=%s\n", config_color_name(cfg->type_fg));
  fprintf(file, "type_bg=%s\n", config_color_name(cfg->type_bg));
  fprintf(file, "str_fg=%s\n", config_color_name(cfg->str_fg));
  fprintf(file, "str_bg=%s\n", config_color_name(cfg->str_bg));
  fprintf(file, "num_fg=%s\n", config_color_name(cfg->num_fg));
  fprintf(file, "num_bg=%s\n", config_color_name(cfg->num_bg));
  fprintf(file, "op_fg=%s\n", config_color_name(cfg->op_fg));
  fprintf(file, "op_bg=%s\n", config_color_name(cfg->op_bg));
  fprintf(file, "var_fg2=%s\n", config_color_name(cfg->var_fg2));
  fprintf(file, "var_bg2=%s\n", config_color_name(cfg->var_bg2));
  fprintf(file, "bool_fg=%s\n", config_color_name(cfg->bool_fg));
  fprintf(file, "bool_bg=%s\n", config_color_name(cfg->bool_bg));
  fprintf(file, "builtin_fg=%s\n", config_color_name(cfg->builtin_fg));
  fprintf(file, "builtin_bg=%s\n", config_color_name(cfg->builtin_bg));
  fprintf(file, "comment_fg=%s\n", config_color_name(cfg->comment_fg));
  fprintf(file, "comment_bg=%s\n", config_color_name(cfg->comment_bg));
  fprintf(file, "\n[shortcuts]\n");
  char keybuf[2] = {cfg->key_step, '\0'};
  fprintf(file, "step=%s\n", cfg->key_step == ' ' ? "space" : keybuf);
  fprintf(file, "run=%c\n", cfg->key_run);
  fprintf(file, "pause=%c\n", cfg->key_pause);
  fprintf(file, "reset=%c\n", cfg->key_reset);
  fprintf(file, "quit=%c\n", cfg->key_quit);
  fclose(file);
  return 0;
}