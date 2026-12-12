/**
 * @file test_ui.c
 * @brief Tests unitaires pour le module d'interface utilisateur (ui.c)
 * @details Couvre les fonctions de dessin, coloration syntaxique, gestion des panneaux
 */
#include "support/test_framework.h"
#include "ui.h"
#include "app.h"
#include "config.h"

static Config cfg;

static void test_reset(void) {
    test_reset_app();
    memset(&cfg, 0, sizeof(Config));
    config_defaults(&cfg);
}

static void test_draw_code_no_crash(void) {
    // Given
    test_reset();
    app.ncode = 2;
    strcpy(app.code_lines[0], "Variable x <- 10");
    strcpy(app.code_lines[1], "Afficher x");
    app.nstmts = 1;
    app.pc = 0;

    WINDOW* win = newwin(10, 40, 0, 0);
    // If ncurses not initialized, win will be NULL - that's OK, function shouldn't crash
    if (win) {
        draw_code(win, &app, 0, true, -1, -1);
        delwin(win);
    } else {
        // Test with NULL window - function should handle gracefully
        draw_code(NULL, &app, 0, true, -1, -1);
    }
}

static void test_draw_vars_no_crash(void) {
    // Given
    test_reset();
    app.nvars = 2;
    strcpy(app.vars[0].name, "x");
    app.vars[0].type = V_INT;
    app.vars[0].val.i = 42;
    app.vars[0].defined = 1;
    strcpy(app.vars[1].name, "y");
    app.vars[1].type = V_STR;
    strcpy(app.vars[1].val.s, "hello");
    app.vars[1].defined = 1;

    WINDOW* win = newwin(10, 30, 0, 0);
    if (win) {
        draw_vars(win, &app, 0, true, -1, -1);
        delwin(win);
    } else {
        draw_vars(NULL, &app, 0, true, -1, -1);
    }
}

static void test_draw_results_no_crash(void) {
    // Given
    test_reset();
    strcpy(app.results, "Resultat: 42\nFin");

    WINDOW* win = newwin(5, 40, 0, 0);
    if (win) {
        draw_results(win, &app, 0, true, -1, -1);
        delwin(win);
    } else {
        draw_results(NULL, &app, 0, true, -1, -1);
    }
}

static void test_draw_status_no_crash(void) {
    // Given
    test_reset();
    app.speed_ms = 100;
    app.pc = 0;
    app.nstmts = 5;
    app.strict_vars = 0;

    WINDOW* win = newwin(1, 80, 0, 0);
    if (win) {
        draw_status(win, &app, 100, 80, FOCUS_CODE);
        delwin(win);
    } else {
        draw_status(NULL, &app, 100, 80, FOCUS_CODE);
    }
}

static void test_draw_help_no_crash(void) {
    // Given
    test_reset();
    config_defaults(&cfg);

    WINDOW* parent = newwin(24, 80, 0, 0);
    if (parent) {
        draw_help(parent, 80, 24, &cfg);
        delwin(parent);
    } else {
        draw_help(NULL, 80, 24, &cfg);
    }
}

TEST_SUITE(ui_tests) {
    TEST_CASE(test_draw_code_no_crash);
    TEST_CASE(test_draw_vars_no_crash);
    TEST_CASE(test_draw_results_no_crash);
    TEST_CASE(test_draw_status_no_crash);
    TEST_CASE(test_draw_help_no_crash);
}