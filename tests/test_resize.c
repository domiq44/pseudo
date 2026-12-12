/**
 * @file test_resize.c
 * @brief Tests unitaires pour le module de redimensionnement (resize.c)
 * @details Couvre la gestion du signal SIGWINCH et recalcul géométrie
 */
#include "support/test_framework.h"
#include "resize.h"
#include "app.h"

static void test_reset(void)
{
  test_reset_app();
  app.ncode = 5;
  for (int i = 0; i < 5; i++)
  {
    snprintf(app.code_lines[i], sizeof(app.code_lines[i]), "Ligne %d", i + 1);
  }
  app.nstmts = 3;
  app.nvars = 2;
  strcpy(app.results, "Resultats\nLigne 1\nLigne 2");
}

static void test_handle_resize_no_crash(void)
{
  // Given
  test_reset();
  WINDOW* wcode = newwin(10, 40, 0, 0);
  WINDOW* wvar = newwin(10, 30, 0, 40);
  WINDOW* wres = newwin(10, 30, 10, 40);
  WINDOW* wstatus = newwin(1, 80, 23, 0);
  ResizeWindows wins = {&wcode, &wvar, &wres, &wstatus};
  int leftw = 40, rtoph = 10, rows = 24, cols = 80;

  // When/Then - ne doit pas planter
  handle_resize(&wins, &leftw, &rtoph, &rows, &cols);

  delwin(wcode);
  delwin(wvar);
  delwin(wres);
  delwin(wstatus);
}

static void test_handle_resize_multiple_calls(void)
{
  // Given
  test_reset();
  WINDOW* wcode = newwin(10, 40, 0, 0);
  WINDOW* wvar = newwin(10, 30, 0, 40);
  WINDOW* wres = newwin(10, 30, 10, 40);
  WINDOW* wstatus = newwin(1, 80, 23, 0);
  ResizeWindows wins = {&wcode, &wvar, &wres, &wstatus};
  int leftw = 40, rtoph = 10, rows = 24, cols = 80;

  // When - appels multiples
  handle_resize(&wins, &leftw, &rtoph, &rows, &cols);
  handle_resize(&wins, &leftw, &rtoph, &rows, &cols);
  handle_resize(&wins, &leftw, &rtoph, &rows, &cols);

  // Then - pas de crash
  delwin(wcode);
  delwin(wvar);
  delwin(wres);
  delwin(wstatus);
}

TEST_SUITE(resize_tests)
{
  TEST_CASE(test_handle_resize_no_crash);
  TEST_CASE(test_handle_resize_multiple_calls);
}