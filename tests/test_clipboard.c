/**
 * @file test_clipboard.c
 * @brief Tests unitaires pour le module presse-papiers (clipboard.c)
 * @details Couvre la copie vers le presse-papiers système
 */
#include "support/test_framework.h"
#include "clipboard.h"
#include "app.h"

static void test_reset(void)
{
  test_reset_app();
}

static void test_copy_selection_code_no_crash(void)
{
  // Given
  test_reset();
  app.ncode = 1;
  strcpy(app.code_lines[0], "test");

  // When/Then - ne doit pas planter même sans presse-papiers
  copy_selection_to_clipboard(FOCUS_CODE, &app, 0, 0);
}

static void test_copy_selection_vars_no_crash(void)
{
  // Given
  test_reset();
  app.nvars = 1;
  strcpy(app.vars[0].name, "x");
  app.vars[0].type = V_INT;
  app.vars[0].val.i = 42;
  app.vars[0].defined = 1;

  // When/Then
  copy_selection_to_clipboard(FOCUS_VARS, &app, 0, 0);
}

static void test_copy_selection_results_no_crash(void)
{
  // Given
  test_reset();
  strcpy(app.results, "output");

  // When/Then
  copy_selection_to_clipboard(FOCUS_RESULTS, &app, 0, 0);
}

static void test_handle_clipboard_invalid_key_no_crash(void)
{
  // Given
  test_reset();

  // When/Then - touche non gérée (ex: 'x')
  handle_clipboard(&app, 'x');
}

TEST_SUITE(clipboard_tests)
{
  TEST_CASE(test_copy_selection_code_no_crash);
  TEST_CASE(test_copy_selection_vars_no_crash);
  TEST_CASE(test_copy_selection_results_no_crash);
  TEST_CASE(test_handle_clipboard_invalid_key_no_crash);
}