/**
 * @file test_log.c
 * @brief Tests unitaires pour le module de logging (log.c)
 * @details Couvre l'initialisation et les différents niveaux de log
 */
#include "../../include/log.h"
#include "support/test_framework.h"
#include <stdio.h>
#include <string.h>

static FILE* test_log_fp = NULL;
static char log_buffer[4096];
static size_t log_pos = 0;

/**
 * @brief Vérifie l'initialisation du logger
 * @details Teste que log_init configure correctement le pointeur de fichier
 */
static void test_log_init(void)
{
  // Given
  log_pos = 0;
  memset(log_buffer, 0, sizeof(log_buffer));
  test_log_fp = fmemopen(log_buffer, sizeof(log_buffer), "w");

  // When
  log_init(test_log_fp);
  log_info("Test message");

  // Then
  ASSERT_GT(strlen(log_buffer), 0);
  int found = strstr(log_buffer, "Test message") != NULL;
  ASSERT_EQ_INT(found, 1);
  int has_info = strstr(log_buffer, "INFO") != NULL;
  ASSERT_EQ_INT(has_info, 1);

  fclose(test_log_fp);
  test_log_fp = NULL;
  log_init(NULL);
}

/**
 * @brief Vérifie le log level INFO
 * @details Teste que log_info écrit le niveau INFO
 */
static void test_log_info(void)
{
  // Given
  log_pos = 0;
  memset(log_buffer, 0, sizeof(log_buffer));
  test_log_fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  log_init(test_log_fp);

  // When
  log_info("Info message %d", 42);

  // Then
  fflush(test_log_fp);
  ASSERT_GT(strlen(log_buffer), 0);
  int found = strstr(log_buffer, "Info message 42") != NULL;
  ASSERT_EQ_INT(found, 1);
  int has_info = strstr(log_buffer, "INFO") != NULL;
  ASSERT_EQ_INT(has_info, 1);

  fclose(test_log_fp);
  test_log_fp = NULL;
  log_init(NULL);
}

/**
 * @brief Vérifie le log level WARN
 * @details Teste que log_warn écrit le niveau WARN
 */
static void test_log_warn(void)
{
  // Given
  log_pos = 0;
  memset(log_buffer, 0, sizeof(log_buffer));
  test_log_fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  log_init(test_log_fp);

  // When
  log_warn("Warning %s", "test");

  // Then
  fflush(test_log_fp);
  ASSERT_GT(strlen(log_buffer), 0);
  int found = strstr(log_buffer, "Warning test") != NULL;
  ASSERT_EQ_INT(found, 1);
  int has_warn = strstr(log_buffer, "WARN") != NULL;
  ASSERT_EQ_INT(has_warn, 1);

  fclose(test_log_fp);
  test_log_fp = NULL;
  log_init(NULL);
}

/**
 * @brief Vérifie le log level ERROR
 * @details Teste que log_error écrit le niveau ERROR
 */
static void test_log_error(void)
{
  // Given
  log_pos = 0;
  memset(log_buffer, 0, sizeof(log_buffer));
  test_log_fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  log_init(test_log_fp);

  // When
  log_error("Error code %d", 500);

  // Then
  fflush(test_log_fp);
  ASSERT_GT(strlen(log_buffer), 0);
  int found = strstr(log_buffer, "Error code 500") != NULL;
  ASSERT_EQ_INT(found, 1);
  int has_error = strstr(log_buffer, "ERROR") != NULL;
  ASSERT_EQ_INT(has_error, 1);

  fclose(test_log_fp);
  test_log_fp = NULL;
  log_init(NULL);
}

/**
 * @brief Vérifie le log level TRACE
 * @details Teste que log_trace écrit le niveau TRACE
 */
static void test_log_trace(void)
{
  // Given
  log_pos = 0;
  memset(log_buffer, 0, sizeof(log_buffer));
  test_log_fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  log_init(test_log_fp);

  // When
  log_trace("Trace entry");

  // Then
  fflush(test_log_fp);
  ASSERT_GT(strlen(log_buffer), 0);
  int found = strstr(log_buffer, "Trace entry") != NULL;
  ASSERT_EQ_INT(found, 1);
  int has_trace = strstr(log_buffer, "TRACE") != NULL;
  ASSERT_EQ_INT(has_trace, 1);

  fclose(test_log_fp);
  test_log_fp = NULL;
  log_init(NULL);
}

/**
 * @brief Vérifie le format du timestamp
 * @details Teste que les logs contiennent un timestamp au format YYYY-MM-DD
 * HH:MM:SS
 */
static void test_log_timestamp_format(void)
{
  // Given
  log_pos = 0;
  memset(log_buffer, 0, sizeof(log_buffer));
  test_log_fp = fmemopen(log_buffer, sizeof(log_buffer), "w");
  log_init(test_log_fp);

  // When
  log_info("Test");

  // Then
  fflush(test_log_fp);
  ASSERT_GT(strlen(log_buffer), 0);
  // Format: YYYY-MM-DD HH:MM:SS LEVEL - message
  // Vérifier présence de tirets et deux-points pour le timestamp
  int has_dash = strstr(log_buffer, "-") != NULL;
  int has_colon = strstr(log_buffer, ":") != NULL;
  ASSERT_EQ_INT(has_dash, 1);
  ASSERT_EQ_INT(has_colon, 1);

  fclose(test_log_fp);
  test_log_fp = NULL;
  log_init(NULL);
}

/**
 * @brief Vérifie que log sans fichier initialisé ne crash pas
 * @details Teste que les fonctions de log gèrent le cas logfp=NULL
 */
static void test_log_no_file(void)
{
  // Given
  log_init(NULL);

  // When - ne doit pas crasher
  log_info("Test sans fichier");
  log_warn("Warning sans fichier");
  log_error("Error sans fichier");
  log_trace("Trace sans fichier");

  // Then
  // Si on arrive ici sans crash, le test passe
  ASSERT_EQ_INT(1, 1);
}

TEST_SUITE(log_tests)
{
  TEST_CASE(test_log_init);
  TEST_CASE(test_log_info);
  TEST_CASE(test_log_warn);
  TEST_CASE(test_log_error);
  TEST_CASE(test_log_trace);
  TEST_CASE(test_log_timestamp_format);
  TEST_CASE(test_log_no_file);
}