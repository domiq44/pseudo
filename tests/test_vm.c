/**
 * @file test_vm.c
 * @brief Tests unitaires pour la machine virtuelle (vm.c)
 * @details Couvre l'exécution des statements, boucles, variables
 */
#include "../../include/app.h"
#include "../../include/parser.h"
#include "../../include/vm.h"
#include "support/test_framework.h"
#include <unistd.h>

static void run_program(const char* src)
{
  parse_program(&app, src);
  reset_exec(&app);
  while (app.running)
    step_one(&app);
}

/**
 * @brief Vérifie l'exécution d'une assignation simple
 * @details Teste que "x <- 42" définit la variable x à 42
 */
static void test_vm_assign_simple(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nx <- 42\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* v = find_var(&app, "x");
  ASSERT_GT((int) (v != NULL), 0);
  ASSERT_EQ_INT(v->val.type, V_INT);
  ASSERT_EQ_INT(v->val.i, 42);
  ASSERT_EQ_INT(v->defined, 1);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour simple
 * @details Teste que "Pour i de 1 a 3" avec "s <- s + i" calcule 1+2+3=6
 */
static void test_vm_for_simple(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour "
                    "i de 1 a 3\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.type, V_INT);
  ASSERT_EQ_INT(s->val.i, 6);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour avec step
 * @details Teste que "Pour i de 1 a 10 pas 3" calcule 1+4+7+10=22
 */
static void test_vm_for_with_step(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour "
                    "i de 1 a 10 pas 3\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.type, V_INT);
  ASSERT_EQ_INT(s->val.i, 22);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour avec step négatif
 * @details Teste que "Pour i de 10 a 1 pas -2" calcule 10+8+6+4+2=30
 */
static void test_vm_for_negative_step(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour "
                    "i de 10 a 1 pas -2\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.type, V_INT);
  ASSERT_EQ_INT(s->val.i, 30);
}

/**
 * @brief Vérifie une boucle Pour sur une variable réelle déclarée
 * @details Teste que "Pour x de 1 a 3" avec x déclaré reel itère via le
 * membre double de l'union (1, 2, 3 affichés) sans erreur
 */
static void test_vm_for_double_loop_var(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable x : reel\nBegin\nPour x de 1 a 3\n  Afficher x\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_GT((int) (x != NULL), 0);
  ASSERT_EQ_INT(x->val.type, V_DOUBLE);
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_STR(app.results, "1\n2\n3\n");
}

/**
 * @brief Vérifie qu'une boucle Pour sur une variable chaîne est une erreur
 * @details Teste que "Pour s de \"a\" a 3" avec s déclaré chaine ne lit pas
 * le membre numérique inactif de l'union : error_count incrémenté, corps
 * non exécuté, exécution poursuivie après la boucle
 */
static void test_vm_for_string_loop_var_is_error(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable s : chaine\nBegin\ns <- \"abc\"\nPour s de \"a\" a 3\n  "
      "Afficher \"corps\"\nFinPour\nAfficher \"apres\"\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_STR(app.results, "apres\n");
}

/**
 * @brief Vérifie l'exécution d'un Si vrai
 * @details Teste que la branche Alors est exécutée
 */
static void test_vm_if_true(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- "
                    "10\nSi x > 5 Alors\n  y <- 1\nSinon\n  y <- 2\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  ASSERT_GT((int) (y != NULL), 0);
  ASSERT_EQ_INT(y->val.i, 1);
}

/**
 * @brief Vérifie l'exécution d'un Si faux
 * @details Teste que la branche Sinon est exécutée
 */
static void test_vm_if_false(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- "
                    "3\nSi x > 5 Alors\n  y <- 1\nSinon\n  y <- 2\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  ASSERT_GT((int) (y != NULL), 0);
  ASSERT_EQ_INT(y->val.i, 2);
}

/**
 * @brief Vérifie l'exécution d'un Si sans Sinon (faux)
 * @details Teste que rien ne se passe si condition fausse et pas de Sinon
 */
static void test_vm_if_no_else_false(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- "
                    "3\ny <- 99\nSi x > 5 Alors\n  y <- 1\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  ASSERT_GT((int) (y != NULL), 0);
  ASSERT_EQ_INT(y->val.i, 99);
}

/**
 * @brief Vérifie l'exécution d'une boucle TantQue
 * @details Teste que "TantQue i <= 3" avec incrémentation calcule 1+2+3=6
 */
static void test_vm_while_simple(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable i : integer\nVariable s : "
                    "integer\nBegin\ni <- 1\ns <- 0\nTantQue i <= 3 Faire\n  s "
                    "<- s + i\ni <- i + 1\nFinTantQue\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  Var* i = find_var(&app, "i");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 6);
  ASSERT_EQ_INT(i->val.i, 4);
}

/**
 * @brief Vérifie l'exécution d'une boucle Repeter/Jusqu'à
 * @details Teste que la boucle s'exécute au moins une fois
 */
static void test_vm_repeat_until(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable i : integer\nVariable s : integer\nBegin\ni <- "
                    "1\ns <- 0\nRepeter\n  s <- s + i\ni <- i + 1\nJusqu'a i > 3\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  Var* i = find_var(&app, "i");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 6);
  ASSERT_EQ_INT(i->val.i, 4);
}

/**
 * @brief Vérifie l'exécution d'Afficher
 * @details Teste que la sortie est ajoutée aux résultats
 */
static void test_vm_print(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 42\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(strlen(app.results), 0);
  // Vérifier que "42" est dans les résultats
  int found = strstr(app.results, "42") != NULL;
  ASSERT_EQ_INT(found, 1);
}

/**
 * @brief Vérifie la déclaration de variables
 * @details Teste que "Variable x : integer" crée la variable
 */
static void test_vm_declare_variables(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x, y : integer\nBegin\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  Var* y = find_var(&app, "y");
  ASSERT_GT((int) (x != NULL), 0);
  ASSERT_GT((int) (y != NULL), 0);
  ASSERT_EQ_INT(x->defined, 0); // Pas initialisée
  ASSERT_EQ_INT(y->defined, 0);
}

/**
 * @brief Vérifie l'exécution d'une boucle Pour imbriquée
 * @details Teste que les boucles imbriquées fonctionnent correctement
 */
static void test_vm_nested_for(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nVariable i : integer\nVariable j "
                    ": integer\nBegin\ns <- 0\nPour i de 1 a 2\n  Pour j de 1 a 3\n    s <- "
                    "s + 1\n  FinPour\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 6); // 2 * 3 = 6
}

/**
 * @brief Vérifie le reset d'exécution
 * @details Teste que reset_exec() remet l'état à zéro
 */
static void test_vm_reset_exec(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 5\nEnd\n";
  run_program(src);
  Var* x = find_var(&app, "x");
  ASSERT_EQ_INT(x->val.i, 5);

  // When
  reset_exec(&app);

  // Then
  ASSERT_EQ_INT(app.nvars, 0);
  ASSERT_EQ_INT(app.pc, 0);
  ASSERT_EQ_INT(app.running, 1);
  ASSERT_EQ_INT(app.results[0], 0);
}

/**
 * @brief Vérifie l'exécution d'assignations avec expressions complexes
 * @details Teste que les priorités d'opérateurs sont respectées
 */
static void test_vm_complex_expr(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 2 + 3 * 4\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_GT((int) (x != NULL), 0);
  ASSERT_EQ_INT(x->val.i, 14);
}

/**
 * @brief Vérifie le mode strict pour variable non déclarée
 * @details Teste que app.strict_vars=1 signale une erreur sur variable non déclarée
 */
static void test_vm_strict_mode(void)
{
  // Given
  app.strict_vars = 1;
  app.error_count = 0;
  const char* src = "Algorithm Test\nBegin\nx <- 5\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(app.error_count, 0);
  app.strict_vars = 0;
}

/**
 * @brief Vérifie Lire/INPUT en mode batch (saisie via stdin)
 * @details Teste que Lire lit une valeur depuis stdin quand app.batch=1
 */
static void test_vm_input_batch(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nLire x\nAfficher x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "42\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  ASSERT_GT(strlen(app.results), 0);
  int found = strstr(app.results, "42") != NULL;
  ASSERT_EQ_INT(found, 1);
}

/**
 * @brief Vérifie FOR avec bornes non entières rejetées
 * @details Teste que "Pour i de 10.5 a 0.5 pas -1" est une erreur de type :
 * les bornes de Pour doivent être entières (le pas est entier). L'ancien
 * comportement tronquait silencieusement les bornes réelles. Le corps de
 * boucle n'est pas exécuté et error_count est incrémenté.
 */
static void test_vm_for_negative_step_double_bounds(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : real\nVariable i : real\nBegin\ns <- 0\nPour i "
                    "de 10.5 a 0.5 pas -1\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.type, V_DOUBLE);
  ASSERT_EQ_INT((int) (s->val.d + 0.5), 0);
  ASSERT_GT(app.error_count, 0);
}

/**
 * @brief Vérifie FOR avec borne de fin non entière rejetée
 * @details Teste que "Pour i de 10 a 0.5 pas -1" est une erreur de type :
 * la borne de fin doit être entière. L'ancien comportement tronquait 0.5
 * à 0 silencieusement. Le corps de boucle n'est pas exécuté.
 */
static void test_vm_for_negative_step_mixed_bounds(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nVariable i : real\nBegin\ns <- 0\nPour "
                    "i de 10 a 0.5 pas -1\n  s <- s + 1\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 0);
  ASSERT_GT(app.error_count, 0);
}

/**
 * @brief Vérifie boucles FOR imbriquées profondément (4 niveaux)
 * @details Teste 4 boucles FOR imbriquées
 */
static void test_vm_deeply_nested_for(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable s : integer\nVariable a,b,c,d : integer\nBegin\ns <- 0\nPour a de "
      "1 a 2\n  Pour b de 1 a 3\n    Pour c de 1 a 2\n      Pour d de 1 a 2\n        s <- s + 1\n  "
      "    FinPour\n    FinPour\n  FinPour\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  // 2 * 3 * 2 * 2 = 24
  ASSERT_EQ_INT(s->val.i, 24);
}

/**
 * @brief Vérifie FOR avec step=0 (doit être traité comme step=1)
 * @details Teste le cas limite step=0
 */
static void test_vm_for_zero_step(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nVariable i : integer\nBegin\ns <- "
                    "0\nPour i de 1 a 3 pas 0\n  s <- s + 1\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then - step 0 est traité comme 1
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 3); // 1, 2, 3
}

/**
 * @brief Vérifie FOR avec start > end et step positif (ne doit pas exécuter)
 * @details Teste le cas où la boucle ne s'exécute pas
 */
static void test_vm_for_empty_range(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nVariable i : integer\nBegin\ns <- "
                    "0\nPour i de 10 a 1 pas 1\n  s <- s + 1\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 0); // boucle vide
}

/**
 * @brief Vérifie FOR avec step négatif et start < end (ne doit pas exécuter)
 * @details Teste le cas où la boucle ne s'exécute pas
 */
static void test_vm_for_empty_range_negative_step(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nVariable i : integer\nBegin\ns <- "
                    "0\nPour i de 1 a 10 pas -1\n  s <- s + 1\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 0); // boucle vide
}

/**
 * @brief Vérifie le mode strict pour variable FOR non déclarée
 * @details Teste que l'utilisation d'une variable FOR non déclarée en mode strict incrémente
 * error_count
 */
static void test_vm_for_undeclared_strict(void)
{
  // Given
  app.strict_vars = 1;
  app.error_count = 0;
  const char* src = "Algorithm Test\nBegin\nPour i de 1 a 3\n  Afficher i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(app.error_count, 0);
  app.strict_vars = 0;
}

/**
 * @brief Vérifie FOR avec variable non déclarée sans mode strict (auto-déclaration)
 * @details Teste que la variable est créée automatiquement si pas en mode strict
 */
static void test_vm_for_undeclared_auto(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nPour i de 1 a 3\n  Afficher i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* i = find_var(&app, "i");
  ASSERT_GT((int) (i != NULL), 0);
  ASSERT_EQ_INT(i->defined, 1);
}

/**
 * @brief Vérifie la déclaration de variable string
 * @details Teste que "Variable x : chaine" crée une variable de type V_STR
 */
static void test_vm_declare_string_var(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : chaine\nBegin\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_GT((int) (x != NULL), 0);
  ASSERT_EQ_INT(x->type, V_STR);
  ASSERT_EQ_INT(x->defined, 0);
}

/**
 * @brief Vérifie la déclaration de variable boolean
 * @details Teste que "Variable x : booleen" crée une variable de type V_BOOL
 */
static void test_vm_declare_bool_var(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : booleen\nBegin\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_GT((int) (x != NULL), 0);
  ASSERT_EQ_INT(x->type, V_BOOL);
  ASSERT_EQ_INT(x->defined, 0);
}

/**
 * @brief Vérifie la troncature du buffer de résultats
 * @details Teste que l'ajout répété de chaînes logue une erreur de troncature
 */
static void test_vm_result_buffer_truncation(void)
{
  // Given - imprimer beaucoup de fois pour dépasser 4096 octets
  const char* src =
      "Algorithm Test\nVariable i : integer\nBegin\n"
      "Pour i de 1 a 100\n"
      "  Afficher \"xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\"\n"
      "FinPour\nEnd\n";

  // When
  app.error_count = 0;
  run_program(src);

  // Then - le buffer est tronqué, error_count incrémenté
  ASSERT_GT(app.error_count, 0);
  ASSERT_GT(strlen(app.results), 0);
}

/**
 * @brief Vérifie un Si avec égalité vraie
 * @details Teste que "Si x = 1 Alors" exécute la branche Alors
 *          (régression : la ligne était classée assignation, boucle infinie)
 */
static void test_vm_if_equality_true(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- "
                    "1\nSi x = 1 Alors\n  y <- 1\nSinon\n  y <- 2\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  ASSERT_GT((int) (y != NULL), 0);
  ASSERT_EQ_INT(y->val.i, 1);
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie un Si avec égalité fausse
 * @details Teste que "Si x = 1 Alors" avec x=2 exécute la branche Sinon
 */
static void test_vm_if_equality_false(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- "
                    "2\nSi x = 1 Alors\n  y <- 1\nSinon\n  y <- 2\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  ASSERT_GT((int) (y != NULL), 0);
  ASSERT_EQ_INT(y->val.i, 2);
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie un TantQue avec égalité
 * @details Teste que "TantQue x = 0 Faire" boucle une fois puis sort
 *          (régression : la ligne était classée assignation, boucle infinie)
 */
static void test_vm_while_equality(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 0\nTantQue x = 0 "
                    "Faire\n  x <- 1\nFinTantQue\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_GT((int) (x != NULL), 0);
  ASSERT_EQ_INT(x->val.i, 1);
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie un Jusqu'a avec égalité
 * @details Teste que "Jusqu'a x = 2" répète jusqu'à x égal à 2
 *          (régression : la ligne était classée assignation, pas de répétition)
 */
static void test_vm_repeat_until_equality(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable x : integer\nBegin\nx <- 0\nRepeter\n  x <- x + 1\nJusqu'a x = "
      "2\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_GT((int) (x != NULL), 0);
  ASSERT_EQ_INT(x->val.i, 2);
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie l'affichage d'une chaîne contenant =
 * @details Teste que "Afficher \"a=b\"" affiche a=b au lieu de rester muet
 *          (régression : le '=' dans la chaîne déclenchait une assignation)
 */
static void test_vm_print_equals_in_string(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher \"a=b\"\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_EQ_STR(app.results, "a=b\n");
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie l'exécution d'un FinTantQue orphelin
 * @details Teste que le programme termine (jump=-1 gardé, pas de saut vers
 *          stmts[-1]) et que l'erreur de parsing est signalée
 */
static void test_vm_orphan_endwhile_terminates(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher \"hi\"\nFinTantQue\nAfficher \"end\"\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_STR(app.results, "hi\nend\n");
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie l'exécution d'un Sinon orphelin
 * @details Teste que le programme termine au lieu de sauter vers stmts[-1]
 */
static void test_vm_orphan_else_terminates(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher \"hi\"\nSinon\nAfficher \"end\"\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_STR(app.results, "hi\nend\n");
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie l'exécution d'un Si non fermé avec condition fausse
 * @details Teste que le programme termine (jump_false=-1 gardé) et que
 *          l'erreur de parsing est signalée, sans sémantique imposée au corps
 */
static void test_vm_unclosed_if_false_terminates(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- 3\nSi x > 5 "
      "Alors\n  y <- 1\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie l'affichage d'une chaîne contenant une virgule
 * @details Teste que "Afficher \"a,b\"" affiche a,b en un seul argument
 *          (régression : le découpage sur ',' coupait la chaîne en "a 0")
 */
static void test_vm_print_comma_in_string(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher \"a,b\"\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_EQ_STR(app.results, "a,b\n");
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie l'affichage d'une chaîne virgule suivie d'un argument
 * @details Teste que "Afficher \"a,b\", 42" affiche deux arguments séparés
 */
static void test_vm_print_comma_in_string_multiple_args(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher \"a,b\", 42\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_EQ_STR(app.results, "a,b 42\n");
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie l'affichage d'une chaîne virgule entre parenthèses
 * @details Teste que "Afficher (\"a,b\")" évalue la parenthèse comme
 *          un seul argument contenant la virgule
 */
static void test_vm_print_comma_in_parentheses_string(void)
{
  // Given
  const char* src = "Algorithm Test\nBegin\nAfficher (\"a,b\")\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_EQ_STR(app.results, "a,b\n");
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie la lecture d'une chaîne déclarée avec le type accentué
 * @details Teste que "Variable s : chaîne" + Lire affecte la chaîne saisie
 *          (régression : le type accentué retombait sur integer, résultat 0)
 */
static void test_vm_input_batch_string_accented_type(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable s : chaîne\nBegin\nLire s\nAfficher s\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "hello\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  ASSERT_EQ_STR(app.results, "hello\n");
}

/**
 * @brief Vérifie la lecture d'un réel déclaré avec le type accentué
 * @details Teste que "Variable x : réel" + Lire préserve la partie décimale
 *          (régression : le type accentué retombait sur integer, résultat 3)
 */
static void test_vm_input_batch_double_accented_type(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : réel\nBegin\nLire x\nAfficher x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "3.14\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  ASSERT_EQ_STR(app.results, "3.14\n");
}

/**
 * @brief Vérifie la lecture d'un booléen déclaré avec le type accentué
 * @details Teste que "Variable b : booléen" + Lire 1 affiche Vrai
 *          (régression : le type accentué retombait sur integer, affiche 1)
 */
static void test_vm_input_batch_bool_accented_type(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable b : booléen\nBegin\nLire b\nAfficher b\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "1\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  ASSERT_EQ_STR(app.results, "Vrai\n");
}

/**
 * @brief Vérifie une boucle Repeat/Until anglaise de bout en bout
 * @details Teste que Repeat…Until répète jusqu'à la condition vraie
 *          (régression : mots-clés anglais non normalisés, corps exécuté
 *          une seule fois)
 */
static void test_vm_repeat_until_english(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 0\nRepeat\n  x <- x + "
                    "1\nUntil x >= 3\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_GT((int) (x != NULL), 0);
  ASSERT_EQ_INT(x->val.i, 3);
  ASSERT_EQ_STR(app.results, "3\n");
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie une lecture Read anglaise en mode batch
 * @details Teste que "Read x" lit la valeur depuis stdin comme "Lire x"
 */
static void test_vm_input_batch_english_read(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nRead x\nAfficher x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "42\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  ASSERT_EQ_STR(app.results, "42\n");
}

/**
 * @brief Vérifie une boucle For anglaise avec step de bout en bout
 * @details Teste que "For i from 1 to 5 step 2" somme 1+3+5=9
 *          (régression : "step" non normalisé en "pas")
 */
static void test_vm_for_english_step(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nVariable i : integer\nBegin\ns <- "
                    "0\nFor i from 1 to 5 step 2\n  s <- s + i\nEndFor\nAfficher s\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 9);
  ASSERT_EQ_STR(app.results, "9\n");
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie IF avec condition entière
 * @details Teste que "Si x Alors" avec x=5 (entier) exécute la branche Alors
 */
static void test_vm_if_int_condition(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable y : integer\nBegin\nx <- 5\nSi "
                    "x Alors\n  y <- 1\nSinon\n  y <- 2\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  ASSERT_GT((int) (y != NULL), 0);
  ASSERT_EQ_INT(y->val.i, 1);
}

/**
 * @brief Vérifie IF avec condition double
 * @details Teste que "Si x Alors" avec x=3.14 (double) exécute la branche Alors
 */
static void test_vm_if_double_condition(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : real\nVariable y : integer\nBegin\nx <- 3.14\nSi "
                    "x Alors\n  y <- 1\nSinon\n  y <- 2\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  ASSERT_GT((int) (y != NULL), 0);
  ASSERT_EQ_INT(y->val.i, 1);
}

/**
 * @brief Vérifie WHILE avec condition entière
 * @details Teste que "TantQue x Faire" avec x=3 (entier) boucle 3 fois
 */
static void test_vm_while_int_condition(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable s : integer\nBegin\nx <- 3\ns "
                    "<- 0\nTantQue x Faire\n  s <- s + 1\n  x <- x - 1\nFinTantQue\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  Var* x = find_var(&app, "x");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 3);
  ASSERT_EQ_INT(x->val.i, 0);
}

/**
 * @brief Vérifie WHILE avec condition double
 * @details Teste que "TantQue x > 0 Faire" avec x=2.5 (double) boucle tant que x > 0
 */
static void test_vm_while_double_condition(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : real\nVariable s : integer\nBegin\nx <- 2.5\ns "
                    "<- 0\nTantQue x > 0 Faire\n  s <- s + 1\n  x <- x - 1.0\nFinTantQue\nEnd\n";

  // When
  run_program(src);

  // Then - 2.5, 1.5, 0.5 (3 itérations), puis x = -0.5 <= 0, arrêt
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 3);
}

/**
 * @brief Vérifie REPEAT/UNTIL avec condition entière
 * @details Teste que la boucle s'exécute au moins une fois avec condition entière
 */
static void test_vm_repeat_until_int(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nVariable s : integer\nBegin\nx <- 1\ns "
                    "<- 0\nRepeter\n  s <- s + x\n  x <- x + 1\nJusqu'a x > 3\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 6); // 1+2+3
}

/**
 * @brief Vérifie REPEAT/UNTIL avec condition double
 * @details Teste que la boucle s'exécute avec condition double
 */
static void test_vm_repeat_until_double(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : real\nVariable s : integer\nBegin\nx <- 1.0\ns "
                    "<- 0\nRepeter\n  s <- s + 1\n  x <- x + 1.0\nJusqu'a x > 3.0\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT((int) (s != NULL), 0);
  ASSERT_EQ_INT(s->val.i, 3); // 1.0, 2.0, 3.0
}

/**
 * @brief Vérifie Afficher avec valeur double
 * @details Teste que l'affichage d'un double formate correctement
 */
static void test_vm_print_double(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : real\nBegin\nx <- 3.14\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(strlen(app.results), 0);
  int found = strstr(app.results, "3.14") != NULL;
  ASSERT_EQ_INT(found, 1);
}

/**
 * @brief Vérifie Afficher avec valeur string
 * @details Teste que l'affichage d'une string fonctionne
 */
static void test_vm_print_string(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : chaine\nBegin\nx <- \"hello\"\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(strlen(app.results), 0);
  int found = strstr(app.results, "hello") != NULL;
  ASSERT_EQ_INT(found, 1);
}

/**
 * @brief Vérifie Afficher avec valeur boolean
 * @details Teste que l'affichage d'un booléen affiche Vrai/Faux
 */
static void test_vm_print_bool(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : booleen\nBegin\nx <- Vrai\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(strlen(app.results), 0);
  int found = strstr(app.results, "Vrai") != NULL;
  ASSERT_EQ_INT(found, 1);
}

/**
 * @brief Vérifie Afficher multiples valeurs
 * @details Teste que "Afficher a, b, c" ajoute des espaces
 */
static void test_vm_print_multiple(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable a : integer\nVariable b : real\nBegin\na <- 1\nb <- "
                    "2.5\nAfficher a, b\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_GT(strlen(app.results), 0);
  int found1 = strstr(app.results, "1") != NULL;
  int found2 = strstr(app.results, "2.5") != NULL;
  ASSERT_EQ_INT(found1, 1);
  ASSERT_EQ_INT(found2, 1);
}

/**
 * @brief Vérifie Lire en mode batch avec string
 * @details Teste que Lire lit une chaîne depuis stdin en mode batch
 */
static void test_vm_input_batch_string(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : chaine\nBegin\nLire x\nAfficher x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "hello world\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  ASSERT_GT(strlen(app.results), 0);
  int found = strstr(app.results, "hello world") != NULL;
  ASSERT_EQ_INT(found, 1);
}

/**
 * @brief Vérifie Lire en mode batch avec double
 * @details Teste que Lire lit un double depuis stdin en mode batch
 */
static void test_vm_input_batch_double(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : real\nBegin\nLire x\nAfficher x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "3.14\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  ASSERT_GT(strlen(app.results), 0);
  int found = strstr(app.results, "3.14") != NULL;
  ASSERT_EQ_INT(found, 1);
}

/**
 * @brief Vérifie Lire en mode batch avec boolean
 * @details Teste que Lire lit un booléen (entier non-nul) depuis stdin en mode batch
 */
static void test_vm_input_batch_bool(void)
{
  // Given
  int saved_stdin = dup(STDIN_FILENO);
  app.batch = 1;
  const char* src = "Algorithm Test\nVariable x : booleen\nBegin\nLire x\nAfficher x\nEnd\n";
  int pipefd[2];
  pipe(pipefd);
  const char* input = "1\n";
  write(pipefd[1], input, strlen(input));
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);

  // When
  run_program(src);

  // Then
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  app.batch = 0;
  ASSERT_GT(strlen(app.results), 0);
  int found = strstr(app.results, "Vrai") != NULL;
  ASSERT_EQ_INT(found, 1);
}

/**
 * @brief Vérifie ENDFOR sans jump (pc++)
 * @details Teste le cas où ENDFOR n'a pas de jump valide
 */
static void test_vm_endfor_no_jump(void)
{
  // Given - programme qui termine par ENDFOR sans jump valide
  const char* src =
      "Algorithm Test\nVariable i : integer\nBegin\nPour i de 1 a 2\n  Afficher i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* i = find_var(&app, "i");
  ASSERT_GT((int) (i != NULL), 0);
  // Vérifier que le programme termine correctement
  ASSERT_EQ_INT(app.running, 0);
}

/**
 * @brief Vérifie mise à jour type variable existante dans add_var
 * @details Teste que add_var met à jour le type si la variable existe déjà
 */
static void test_vm_add_var_update_type(void)
{
  // Given - créer une variable puis la redéclarer avec un type différent
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 42\nEnd\n";

  // When
  run_program(src);
  Var* x = find_var(&app, "x");
  ASSERT_EQ_INT(x->type, V_INT);

  // Réexécuter avec type différent - mais le parser ne permet pas ça facilement
  // Ce test vérifie juste add_var directement
  reset_exec(&app);
  Var* v = add_var(&app, "y", V_INT);
  ASSERT_EQ_INT(v->type, V_INT);

  // Appeler add_var à nouveau avec type différent
  v = add_var(&app, "y", V_STR);
  ASSERT_EQ_INT(v->type, V_STR); // Type mis à jour
  ASSERT_EQ_INT(v->val.type, V_STR);
}

/* Helper for batch-input tests: replaces stdin with a pipe prefilled with
 * input (possibly empty for EOF tests) and returns the saved descriptor. */
static int feed_stdin(const char* input)
{
  int saved_stdin = dup(STDIN_FILENO);
  int pipefd[2];
  pipe(pipefd);
  if (strlen(input) > 0)
  {
    ssize_t written = write(pipefd[1], input, strlen(input));
    (void) written;
  }
  close(pipefd[1]);
  dup2(pipefd[0], STDIN_FILENO);
  close(pipefd[0]);
  /* Clear any EOF flag left on the stdio stream by a previous test:
   * swapping the fd underneath stdin does not reset it. */
  clearerr(stdin);
  return saved_stdin;
}

static void restore_stdin(int saved_stdin)
{
  dup2(saved_stdin, STDIN_FILENO);
  close(saved_stdin);
  clearerr(stdin);
  app.batch = 0;
}

/**
 * @brief Vérifie le rejet d'une assignation réel vers entier non intégral
 * @details Teste que "x <- 3.9" sur x entier est une erreur de type et que
 * x conserve sa valeur précédente (régression : le type déclaré était
 * écrasé par le type de la valeur affectée)
 */
static void test_vm_assign_int_from_double_rejected(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 5\nx <- 3.9\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(x->type, V_INT);
  ASSERT_EQ_INT(x->val.type, V_INT);
  ASSERT_EQ_INT(x->val.i, 5);
}

/**
 * @brief Vérifie l'acceptation d'un réel intégral vers entier
 * @details Teste que "x <- 6.0" sur x entier vaut 6 sans erreur
 * (conversion sans perte : valeur entière exacte et dans les bornes)
 */
static void test_vm_assign_int_from_integral_double_ok(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 6.0\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_INT(x->val.type, V_INT);
  ASSERT_EQ_INT(x->val.i, 6);
}

/**
 * @brief Vérifie la promotion entier vers réel à l'assignation
 * @details Teste que "x <- 3" sur x réel stocke 3.0 sans erreur
 */
static void test_vm_assign_double_from_int_promoted(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable x : real\nBegin\nx <- 3\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* x = find_var(&app, "x");
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_INT(x->type, V_DOUBLE);
  ASSERT_EQ_INT(x->val.type, V_DOUBLE);
  ASSERT_EQ_INT(x->val.d == 3.0, 1);
}

/**
 * @brief Vérifie le rejet d'un entier assigné à une chaîne
 * @details Teste que "s <- 42" sur s chaîne est une erreur de type et que
 * s conserve sa valeur précédente
 */
static void test_vm_assign_string_from_int_rejected(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : chaine\nBegin\ns <- \"abc\"\ns <- 42\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(s->type, V_STR);
  ASSERT_EQ_STR(s->val.s, "abc");
}

/**
 * @brief Vérifie le rejet d'un entier assigné à un booléen
 * @details Teste que "b <- 1" sur b booléen est une erreur de type et que
 * b conserve sa valeur précédente
 */
static void test_vm_assign_bool_from_int_rejected(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable b : booleen\nBegin\nb <- Vrai\nb <- 1\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* b = find_var(&app, "b");
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(b->type, V_BOOL);
  ASSERT_EQ_INT(b->val.b, 1);
}

/**
 * @brief Vérifie la terminaison d'une boucle infinie par le fuel
 * @details Teste que "TantQue Vrai" avec max_steps=500 s'arrête avec une
 * erreur comptée au lieu de boucler indéfiniment
 */
static void test_vm_step_limit_stops_infinite_loop(void)
{
  // Given
  app.max_steps = 500;
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nx <- 0\nTantQue Vrai Faire\n"
                    "  x <- x + 1\nFinTantQue\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_EQ_INT(app.running, 0);
  ASSERT_GT(app.error_count, 0);
  ASSERT_GT(app.steps, 0);
  ASSERT_EQ_INT((int) (app.steps <= app.max_steps), 1);
}

/**
 * @brief Vérifie le rejet d'une condition chaîne
 * @details Teste que "Si \"a\" Alors" est une erreur de type et que la
 * branche Alors n'est pas exécutée
 */
static void test_vm_string_condition_type_error(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable y : integer\nBegin\ny <- 0\nSi \"a\" Alors\n"
                    "  y <- 1\nFinSi\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* y = find_var(&app, "y");
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(y->val.i, 0);
}

/**
 * @brief Vérifie Lire en batch sur EOF
 * @details Teste que Lire sans entrée disponible compte une erreur, affecte
 * 0 et arrête l'exécution (le Afficher suivant n'est pas exécuté) au lieu
 * de boucler sur des EOF répétés
 */
static void test_vm_input_batch_eof(void)
{
  // Given
  app.batch = 1;
  int saved_stdin = feed_stdin("");
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nLire x\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  restore_stdin(saved_stdin);
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_STR(app.results, "");
}

/**
 * @brief Vérifie Lire d'un entier invalide
 * @details Teste que Lire d'un texte non numérique compte une erreur et
 * affecte 0 (régression : strtol silencieux valait 0 sans erreur)
 */
static void test_vm_input_batch_invalid_int(void)
{
  // Given
  app.batch = 1;
  int saved_stdin = feed_stdin("abc\n");
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nLire x\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  restore_stdin(saved_stdin);
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_STR(app.results, "0\n");
}

/**
 * @brief Vérifie Lire d'un réel avec virgule décimale
 * @details Teste que "3,14" lu dans un réel vaut 3.14 sans erreur
 */
static void test_vm_input_batch_double_comma(void)
{
  // Given
  app.batch = 1;
  int saved_stdin = feed_stdin("3,14\n");
  const char* src = "Algorithm Test\nVariable x : reel\nBegin\nLire x\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  restore_stdin(saved_stdin);
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_STR(app.results, "3.14\n");
}

/**
 * @brief Vérifie Lire d'un booléen sous forme de mot
 * @details Teste que "Vrai" lu dans un booléen affiche Vrai sans erreur
 */
static void test_vm_input_batch_bool_word(void)
{
  // Given
  app.batch = 1;
  int saved_stdin = feed_stdin("Vrai\n");
  const char* src = "Algorithm Test\nVariable b : booleen\nBegin\nLire b\nAfficher b\nEnd\n";

  // When
  run_program(src);

  // Then
  restore_stdin(saved_stdin);
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_STR(app.results, "Vrai\n");
}

/**
 * @brief Vérifie Lire d'un entier hors bornes
 * @details Teste que "9999999999" lu dans un entier est une erreur comptée
 * et sature à INT_MAX au lieu de tronquer silencieusement
 */
static void test_vm_input_batch_int_overflow(void)
{
  // Given
  app.batch = 1;
  int saved_stdin = feed_stdin("9999999999\n");
  const char* src = "Algorithm Test\nVariable x : integer\nBegin\nLire x\nAfficher x\nEnd\n";

  // When
  run_program(src);

  // Then
  restore_stdin(saved_stdin);
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_STR(app.results, "2147483647\n");
}

/**
 * @brief Vérifie que "pas 0" est une erreur comptée au parsing
 * @details Teste que "Pour i de 1 a 3 pas 0" incrémente error_count et
 * retombe sur un pas de 1 pour terminer (régression : pas 0 converti
 * silencieusement en 1 sans erreur)
 */
static void test_vm_for_zero_step_is_error(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour i "
                    "de 1 a 3 pas 0\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(s->val.i, 6);
}

/**
 * @brief Vérifie que "pas" non numérique est une erreur comptée
 * @details Teste que "Pour i de 1 a 3 pas abc" incrémente error_count et
 * retombe sur un pas de 1 pour terminer
 */
static void test_vm_for_invalid_step_is_error(void)
{
  // Given
  const char* src = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour i "
                    "de 1 a 3 pas abc\n  s <- s + i\nFinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(s->val.i, 6);
}

/**
 * @brief Vérifie les longs tokens d'une boucle Pour sans débordement
 * @details Teste qu'un nom de variable de boucle de 100 caractères et des
 * bornes de 201 caractères sont tronqués proprement (régression fuzzing :
 * copies non bornées dans var[64]/start[128]/end[128] de parser.c,
 * stack-buffer-overflow sous ASan) et que la boucle s'exécute normalement
 */
static void test_vm_for_long_tokens_no_overflow(void)
{
  // Given
  static char src[1024];
  int pos = 0;
  const char* prefix = "Algorithm Test\nVariable s : integer\nBegin\ns <- 0\nPour ";
  strcpy(src + pos, prefix);
  pos += (int) strlen(prefix);
  for (int char_idx = 0; char_idx < 100; char_idx++)
  {
    src[pos++] = 'v';
  }
  strcpy(src + pos, " de 1");
  pos += 5;
  for (int pair_idx = 0; pair_idx < 100; pair_idx++)
  {
    src[pos++] = '+';
    src[pos++] = '0';
  }
  strcpy(src + pos, " a 3");
  pos += 4;
  for (int pair_idx = 0; pair_idx < 100; pair_idx++)
  {
    src[pos++] = '+';
    src[pos++] = '0';
  }
  strcpy(src + pos, "\n  s <- s + 1\nFinPour\nEnd\n");

  // When
  run_program(src);

  // Then
  Var* s = find_var(&app, "s");
  ASSERT_EQ_INT(app.running, 0);
  ASSERT_EQ_INT(s->val.i, 3);
}

/**
 * @brief Vérifie le diagnostic de dépassement de MAX_VARS en déclaration
 * @details Teste que déclarer 300 variables compte une erreur pour celles
 * au-delà de MAX_VARS (régression : add_var NULL ignoré silencieusement)
 */
static void test_vm_declare_too_many_variables_reports_error(void)
{
  // Given
  static char src[8192];
  int pos = 0;
  const char* header = "Algorithm Test\n";
  strcpy(src + pos, header);
  pos += (int) strlen(header);
  for (int line_idx = 0; line_idx < 30; line_idx++)
  {
    pos += sprintf(src + pos, "Variable ");
    for (int name_idx = 0; name_idx < 10; name_idx++)
    {
      pos += sprintf(src + pos, "%sv%d", name_idx > 0 ? ", " : "", line_idx * 10 + name_idx);
    }
    pos += sprintf(src + pos, " : integer\n");
  }
  strcpy(src + pos, "Debut\nFin\n");

  // When
  run_program(src);

  // Then
  ASSERT_EQ_INT(app.nvars, MAX_VARS);
  ASSERT_GT(app.error_count, 0);
}

/**
 * @brief Vérifie que la troncature des résultats n'est comptée qu'une fois
 * @details Teste que 100 lignes dépassant le tampon de 4096 octets
 * produisent exactement une erreur (régression : une erreur par ligne
 * après saturation, compteur noyé)
 */
static void test_vm_result_truncation_counted_once(void)
{
  // Given
  const char* src =
      "Algorithm Test\nVariable i : integer\nBegin\n"
      "Pour i de 1 a 100\n"
      "  Afficher \"xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\"\n"
      "FinPour\nEnd\n";

  // When
  run_program(src);

  // Then
  ASSERT_EQ_INT(app.error_count, 1);
  ASSERT_EQ_INT((int) strlen(app.results) <= 4095, 1);
}

TEST_SUITE(vm_tests)
{
  TEST_CASE(test_vm_assign_simple);
  TEST_CASE(test_vm_for_simple);
  TEST_CASE(test_vm_for_with_step);
  TEST_CASE(test_vm_for_double_loop_var);
  TEST_CASE(test_vm_for_string_loop_var_is_error);
  TEST_CASE(test_vm_for_negative_step);
  TEST_CASE(test_vm_for_negative_step_double_bounds);
  TEST_CASE(test_vm_for_negative_step_mixed_bounds);
  TEST_CASE(test_vm_deeply_nested_for);
  TEST_CASE(test_vm_for_zero_step);
  TEST_CASE(test_vm_for_empty_range);
  TEST_CASE(test_vm_for_empty_range_negative_step);
  TEST_CASE(test_vm_for_undeclared_strict);
  TEST_CASE(test_vm_for_undeclared_auto);
  TEST_CASE(test_vm_if_true);
  TEST_CASE(test_vm_if_false);
  TEST_CASE(test_vm_if_no_else_false);
  TEST_CASE(test_vm_if_int_condition);
  TEST_CASE(test_vm_if_double_condition);
  TEST_CASE(test_vm_while_simple);
  TEST_CASE(test_vm_while_int_condition);
  TEST_CASE(test_vm_while_double_condition);
  TEST_CASE(test_vm_repeat_until);
  TEST_CASE(test_vm_repeat_until_int);
  TEST_CASE(test_vm_repeat_until_double);
  TEST_CASE(test_vm_print);
  TEST_CASE(test_vm_print_double);
  TEST_CASE(test_vm_print_string);
  TEST_CASE(test_vm_print_bool);
  TEST_CASE(test_vm_print_multiple);
  TEST_CASE(test_vm_declare_variables);
  TEST_CASE(test_vm_declare_string_var);
  TEST_CASE(test_vm_declare_bool_var);
  TEST_CASE(test_vm_nested_for);
  TEST_CASE(test_vm_reset_exec);
  TEST_CASE(test_vm_complex_expr);
  TEST_CASE(test_vm_strict_mode);
  TEST_CASE(test_vm_input_batch);
  TEST_CASE(test_vm_input_batch_string);
  TEST_CASE(test_vm_input_batch_double);
  TEST_CASE(test_vm_input_batch_bool);
  TEST_CASE(test_vm_endfor_no_jump);
  TEST_CASE(test_vm_add_var_update_type);
  TEST_CASE(test_vm_result_buffer_truncation);
  TEST_CASE(test_vm_if_equality_true);
  TEST_CASE(test_vm_if_equality_false);
  TEST_CASE(test_vm_while_equality);
  TEST_CASE(test_vm_repeat_until_equality);
  TEST_CASE(test_vm_print_equals_in_string);
  TEST_CASE(test_vm_orphan_endwhile_terminates);
  TEST_CASE(test_vm_orphan_else_terminates);
  TEST_CASE(test_vm_unclosed_if_false_terminates);
  TEST_CASE(test_vm_print_comma_in_string);
  TEST_CASE(test_vm_print_comma_in_string_multiple_args);
  TEST_CASE(test_vm_print_comma_in_parentheses_string);
  TEST_CASE(test_vm_input_batch_string_accented_type);
  TEST_CASE(test_vm_input_batch_double_accented_type);
  TEST_CASE(test_vm_input_batch_bool_accented_type);
  TEST_CASE(test_vm_repeat_until_english);
  TEST_CASE(test_vm_input_batch_english_read);
  TEST_CASE(test_vm_for_english_step);
  TEST_CASE(test_vm_assign_int_from_double_rejected);
  TEST_CASE(test_vm_assign_int_from_integral_double_ok);
  TEST_CASE(test_vm_assign_double_from_int_promoted);
  TEST_CASE(test_vm_assign_string_from_int_rejected);
  TEST_CASE(test_vm_assign_bool_from_int_rejected);
  TEST_CASE(test_vm_step_limit_stops_infinite_loop);
  TEST_CASE(test_vm_string_condition_type_error);
  TEST_CASE(test_vm_input_batch_eof);
  TEST_CASE(test_vm_input_batch_invalid_int);
  TEST_CASE(test_vm_input_batch_double_comma);
  TEST_CASE(test_vm_input_batch_bool_word);
  TEST_CASE(test_vm_input_batch_int_overflow);
  TEST_CASE(test_vm_for_zero_step_is_error);
  TEST_CASE(test_vm_for_invalid_step_is_error);
  TEST_CASE(test_vm_for_long_tokens_no_overflow);
  TEST_CASE(test_vm_declare_too_many_variables_reports_error);
  TEST_CASE(test_vm_result_truncation_counted_once);
}