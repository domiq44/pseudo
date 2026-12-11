/**
 * @file test_config.c
 * @brief Tests unitaires pour le module de configuration (config.c)
 */
#include "support/test_framework.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static void test_config_defaults(void)
{
  // Given
  Config cfg;

  // When
  config_defaults(&cfg);

  // Then
  ASSERT_EQ_INT(cfg.code_fg, COLOR_BLUE);
  ASSERT_EQ_INT(cfg.key_step, ' ');
  ASSERT_EQ_INT(cfg.key_quit, 'q');
}

static void test_config_color_roundtrip(void)
{
  // Given
  const char* name = "green";

  // When
  int c = config_color_from_name(name);
  const char* back = config_color_name(c);

  // Then
  ASSERT_EQ_STR(back, "green");
}

static void test_config_save_load(void)
{
  // Given
  char path[256];
  snprintf(path, sizeof(path), "/tmp/kilo/test_config_%d.ini", (int) getpid());
  setenv("XDG_CONFIG_HOME", "/tmp/kilo", 1);
  mkdir("/tmp/kilo", 0755);
  mkdir("/tmp/kilo/pseudo", 0755);

  Config cfg;
  config_defaults(&cfg);
  cfg.code_fg = COLOR_RED;
  cfg.key_run = 'x';

  // When
  config_save(&cfg);
  Config loaded;
  config_load(&loaded);

  // Then
  ASSERT_EQ_INT(loaded.code_fg, COLOR_RED);
  ASSERT_EQ_INT(loaded.key_run, 'x');

  unlink(path);
}

/**
 * @brief Vérifie le repli des couleurs inconnues sur blanc
 * @details Teste que config_color_from_name() retourne COLOR_WHITE pour
 * un nom inconnu et pour NULL
 */
static void test_config_color_unknown_fallback(void)
{
  // Given
  const char* unknown_name = "notacolor";

  // When
  int unknown_color = config_color_from_name(unknown_name);
  int null_color = config_color_from_name(NULL);

  // Then
  ASSERT_EQ_INT(unknown_color, COLOR_WHITE);
  ASSERT_EQ_INT(null_color, COLOR_WHITE);
}

/**
 * @brief Vérifie l'aller-retour de toutes les couleurs nommées
 * @details Teste que chaque nom (black..white) survit à
 * config_color_from_name + config_color_name
 */
static void test_config_color_all_roundtrip(void)
{
  // Given
  const char* names[] = {"black", "red", "green", "yellow", "blue", "magenta", "cyan", "white"};

  // When / Then
  for (int name_idx = 0; name_idx < 8; name_idx++)
  {
    ASSERT_EQ_STR(config_color_name(config_color_from_name(names[name_idx])), names[name_idx]);
  }
}

/**
 * @brief Vérifie la lecture d'un fichier INI personnalisé
 * @details Teste que config_load() applique les couleurs et raccourcis
 * écrits à la main dans le fichier, y compris le mot-clé "space"
 */
static void test_config_load_custom_values(void)
{
  // Given
  char base_dir[256];
  snprintf(base_dir, sizeof(base_dir), "/tmp/kilo_cfg_%d", (int) getpid());
  char pseudo_dir[512];
  snprintf(pseudo_dir, sizeof(pseudo_dir), "%s/pseudo", base_dir);
  char path[1024];
  snprintf(path, sizeof(path), "%s/config.ini", pseudo_dir);
  setenv("XDG_CONFIG_HOME", base_dir, 1);
  mkdir(base_dir, 0755);
  mkdir(pseudo_dir, 0755);
  FILE* file = fopen(path, "w");
  fprintf(file, "[colors]\ncode_fg=red\nresult_fg=cyan\nbogus_color=green\n");
  fprintf(file, "[shortcuts]\nstep=space\nrun=z\nquit=x\n");
  fclose(file);

  // When
  Config cfg;
  config_load(&cfg);

  // Then
  ASSERT_EQ_INT(cfg.code_fg, COLOR_RED);
  ASSERT_EQ_INT(cfg.result_fg, COLOR_CYAN);
  ASSERT_EQ_INT(cfg.key_step, ' ');
  ASSERT_EQ_INT(cfg.key_run, 'z');
  ASSERT_EQ_INT(cfg.key_quit, 'x');
  unlink(path);
}

/**
 * @brief Vérifie la création du fichier par défaut au premier lancement
 * @details Teste que config_load() sans fichier existant retourne 1,
 * applique les défauts et crée le fichier de configuration
 */
static void test_config_load_missing_creates_defaults(void)
{
  // Given
  char base_dir[256];
  snprintf(base_dir, sizeof(base_dir), "/tmp/kilo_cfg_missing_%d", (int) getpid());
  char path[512];
  snprintf(path, sizeof(path), "%s/pseudo/config.ini", base_dir);
  setenv("XDG_CONFIG_HOME", base_dir, 1);

  // When
  Config cfg;
  int created = config_load(&cfg);

  // Then
  ASSERT_EQ_INT(created, 1);
  ASSERT_EQ_INT(cfg.code_fg, COLOR_BLUE);
  ASSERT_EQ_INT(cfg.key_quit, 'q');
  ASSERT_EQ_INT(access(path, F_OK), 0);
  unlink(path);
}

TEST_SUITE(config_tests)
{
  TEST_CASE(test_config_defaults);
  TEST_CASE(test_config_color_roundtrip);
  TEST_CASE(test_config_save_load);
  TEST_CASE(test_config_color_unknown_fallback);
  TEST_CASE(test_config_color_all_roundtrip);
  TEST_CASE(test_config_load_custom_values);
  TEST_CASE(test_config_load_missing_creates_defaults);
}
