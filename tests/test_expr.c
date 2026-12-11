/**
 * @file test_expr.c
 * @brief Tests unitaires pour le module d'évaluation d'expressions (expr.c)
 * @details Couvre les littéraux, opérateurs arithmétiques, comparaisons, logique, concaténation
 */
#include "../../include/app.h"
#include "../../include/expr.h"
#include "../../include/vm.h"
#include "support/test_framework.h"
#include <limits.h>

/**
 * @brief Vérifie l'évaluation d'un littéral entier
 * @details Teste que "42" retourne un Value de type V_INT avec valeur 42
 */
static void test_eval_int_literal(void)
{
  // Given
  const char* input = "42";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 42);
}

/**
 * @brief Vérifie l'évaluation d'un littéral double
 * @details Teste que "3.5" retourne un Value de type V_DOUBLE avec valeur 3.5
 */
static void test_eval_double_literal(void)
{
  // Given
  const char* input = "3.5";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_DOUBLE);
  ASSERT_EQ_INT(result.d == 3.5, 1);
}

/**
 * @brief Vérifie l'évaluation d'un littéral chaîne
 * @details Teste que "\"hello\"" retourne un Value de type V_STR avec valeur "hello"
 */
static void test_eval_string_literal(void)
{
  // Given
  const char* input = "\"hello\"";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_STR);
  ASSERT_EQ_STR(result.s, "hello");
}

/**
 * @brief Vérifie l'évaluation du booléen vrai
 * @details Teste que "Vrai" retourne un Value de type V_BOOL avec valeur 1
 */
static void test_eval_bool_true(void)
{
  // Given
  const char* input = "Vrai";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie l'évaluation du booléen faux
 * @details Teste que "Faux" retourne un Value de type V_BOOL avec valeur 0
 */
static void test_eval_bool_false(void)
{
  // Given
  const char* input = "Faux";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie la priorité des opérateurs arithmétiques
 * @details Teste que "2+3*4" évalue à 14 (multiplication avant addition)
 */
static void test_eval_precedence(void)
{
  // Given
  const char* input = "2+3*4";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 14);
}

/**
 * @brief Vérifie l'évaluation avec parenthèses
 * @details Teste que "(2+3)*4" évalue à 20
 */
static void test_eval_parentheses(void)
{
  // Given
  const char* input = "(2+3)*4";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 20);
}

/**
 * @brief Vérifie l'opérateur modulo
 * @details Teste que "10%3" évalue à 1
 */
static void test_eval_modulo(void)
{
  // Given
  const char* input = "10%3";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 1);
}

/**
 * @brief Vérifie la division produisant un double
 * @details Teste que "10/4" évalue à 2.5 (V_DOUBLE)
 */
static void test_eval_division_double(void)
{
  // Given
  const char* input = "10/4";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_DOUBLE);
  ASSERT_EQ_INT(result.d == 2.5, 1);
}

/**
 * @brief Vérifie la concaténation de chaînes
 * @details Teste que "\"a\"+\"b\"" évalue à "ab"
 */
static void test_eval_string_concat(void)
{
  // Given
  const char* input = "\"a\"+\"b\"";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_STR);
  ASSERT_EQ_STR(result.s, "ab");
}

/**
 * @brief Vérifie les opérateurs de comparaison
 * @details Teste que "2>1" évalue à vrai (V_BOOL = 1)
 */
static void test_eval_comparison(void)
{
  // Given
  const char* input = "2>1";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie l'opérateur logique ET
 * @details Teste que "1=1 et 2>3" évalue à faux (0 et 1 = 0)
 */
static void test_eval_logical_and(void)
{
  // Given
  const char* input = "1=1 et 2>3";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie l'opérateur logique OU
 * @details Teste que "1=2 ou 3=3" évalue à vrai (0 ou 1 = 1)
 */
static void test_eval_logical_or(void)
{
  // Given
  const char* input = "1=2 ou 3=3";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie l'opérateur logique NON
 * @details Teste que "non Vrai" évalue à faux (non 1 = 0)
 */
static void test_eval_logical_not(void)
{
  // Given
  const char* input = "non Vrai";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie l'opérateur unaire moins sur un entier
 * @details Teste que "-5" évalue à -5 (V_INT)
 */
static void test_eval_unary_minus(void)
{
  // Given
  const char* input = "-5";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, -5);
}

/**
 * @brief Vérifie les opérateurs de comparaison supplémentaires
 * @details Teste <>, <=, >= et égalité de chaînes
 */
static void test_eval_comparison_operators(void)
{
  // Given
  Value r;

  // When - test <> (not equal)
  r = eval_expr(&app, "1<>2");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);

  // When - test <=
  r = eval_expr(&app, "2<=2");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);

  // When - test >=
  r = eval_expr(&app, "3>=2");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);

  // When - test string equality
  r = eval_expr(&app, "\"a\"=\"a\"");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);
}

/**
 * @brief Vérifie le mode strict pour variable non définie
 * @details Teste que l'accès à une variable non définie incrémente error_count
 */
static void test_eval_undefined_var_strict_mode(void)
{
  // Given
  app.strict_vars = 1;
  app.error_count = 0;
  const char* input = "x + 1";

  // When
  Value result = eval_expr(&app, input);

  // Then - x is undefined so returns 0, then 0 + 1 = 1
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 1);
  app.strict_vars = 0;
}

/**
 * @brief Vérifie l'évaluation d'une variable définie
 * @details Teste que "test_var + 5" évalue à 105 quand test_var = 100
 */
static void test_eval_defined_variable(void)
{
  // Given
  Var* v = add_var(&app, "test_var", V_INT);
  v->val.type = V_INT;
  v->val.i = 100;
  v->defined = 1;
  const char* input = "test_var + 5";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 105);
}

/**
 * @brief Vérifie la gestion de la division par zéro
 * @details Teste que "5/0" incrémente error_count et retourne 0.0 (V_DOUBLE)
 */
static void test_eval_division_by_zero(void)
{
  // Given
  app.error_count = 0;
  const char* input = "5/0";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_DOUBLE);
  ASSERT_EQ_INT(result.d == 0.0, 1);
}

/**
 * @brief Vérifie la gestion du modulo par zéro
 * @details Teste que "10 % 0" incrémente error_count et retourne 0 (V_INT)
 *          sans planter (régression : SIGFPE sans garde)
 */
static void test_eval_modulo_by_zero(void)
{
  // Given
  app.error_count = 0;
  const char* input = "10 % 0";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 0);
}

/**
 * @brief Vérifie l'opérateur unaire moins sur un double
 * @details Teste que "-3.5" évalue à -3.5 (V_DOUBLE)
 */
static void test_eval_neg_unary_double(void)
{
  // Given
  const char* input = "-3.5";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_DOUBLE);
  ASSERT_EQ_INT(result.d == -3.5, 1);
}

/**
 * @brief Vérifie l'opérateur NON sur un double faux (0.0)
 * @details Teste que "non 0.0" évalue à vrai (V_BOOL = 1)
 */
static void test_eval_not_double(void)
{
  // Given
  const char* input = "non 0.0";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie l'opérateur NON sur un entier vrai
 * @details Teste que "non 5" évalue à faux (V_BOOL = 0)
 */
static void test_eval_not_int(void)
{
  // Given
  const char* input = "non 5";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie l'opérateur NON sur un double vrai (0.5)
 * @details Teste que "non 0.5" évalue à faux (V_BOOL = 0)
 */
static void test_eval_not_double_truthy(void)
{
  // Given
  const char* input = "non 0.5";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie la concaténation chaîne + entier
 * @details Teste que "\"a\"+1" évalue à "a1"
 */
static void test_eval_string_concat_int(void)
{
  // Given
  const char* input = "\"a\"+1";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_STR);
  ASSERT_EQ_STR(result.s, "a1");
}

/**
 * @brief Vérifie la concaténation chaîne + double
 * @details Teste que "\"val=\" + 3.14" évalue à "val=3.14"
 */
static void test_eval_string_concat_double(void)
{
  // Given
  const char* input = "\"val=\" + 3.14";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_STR);
  ASSERT_EQ_STR(result.s, "val=3.14");
}

/**
 * @brief Vérifie la concaténation booléen + chaîne
 * @details Teste que "Vrai+\" et Faux\"" évalue à "Vrai et Faux"
 */
static void test_eval_string_concat_bool(void)
{
  // Given
  const char* input = "Vrai+\" et Faux\"";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_STR);
  ASSERT_EQ_STR(result.s, "Vrai et Faux");
}

/**
 * @brief Vérifie l'opérateur soustraction sur entiers
 * @details Teste que "10-3" évalue à 7 (V_INT)
 */
static void test_eval_subtraction(void)
{
  // Given
  const char* input = "10-3";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 7);
}

/**
 * @brief Vérifie l'opérateur soustraction sur doubles
 * @details Teste que "5.5-2.0" évalue à 3.5 (V_DOUBLE)
 */
static void test_eval_subtraction_double(void)
{
  // Given
  const char* input = "5.5-2.0";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_DOUBLE);
  ASSERT_EQ_INT(result.d == 3.5, 1);
}

/**
 * @brief Vérifie les opérateurs < et >
 * @details Teste < et > sur entiers et chaînes
 */
static void test_eval_comparison_lt_gt(void)
{
  // Given
  Value r;

  // When - test <
  r = eval_expr(&app, "1<2");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);

  // When - test >
  r = eval_expr(&app, "3>2");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);

  // When - test string <
  r = eval_expr(&app, "\"a\"<\"b\"");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);

  // When - test string >
  r = eval_expr(&app, "\"b\">\"a\"");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);
}

/**
 * @brief Vérifie les opérateurs <= et >=
 * @details Teste <= et >= sur entiers et chaînes
 */
static void test_eval_comparison_le_ge(void)
{
  // Given
  Value r;

  // When - test <=
  r = eval_expr(&app, "2<=2");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);

  // When - test >=
  r = eval_expr(&app, "3>=2");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);

  // When - test string <=
  r = eval_expr(&app, "\"a\"<=\"a\"");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);

  // When - test string >=
  r = eval_expr(&app, "\"b\">=\"a\"");
  // Then
  ASSERT_EQ_INT(r.type, V_BOOL);
  ASSERT_EQ_INT(r.b, 1);
}

/**
 * @brief Vérifie l'opérateur ET avec entiers
 * @details Teste que "5 et 0" évalue à faux (V_BOOL = 0)
 */
static void test_eval_logical_and_int(void)
{
  // Given
  const char* input = "5 et 0";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie l'opérateur ET avec doubles
 * @details Teste que "1.5 et 0" évalue à faux (V_BOOL = 0)
 */
static void test_eval_logical_and_double(void)
{
  // Given
  const char* input = "1.5 et 0";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie l'opérateur ET avec doubles vrais
 * @details Teste que "1.5 et 1" évalue à vrai (V_BOOL = 1)
 */
static void test_eval_logical_and_double_truthy(void)
{
  // Given
  const char* input = "1.5 et 1";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie l'opérateur OU avec entiers
 * @details Teste que "0 ou 5" évalue à vrai (V_BOOL = 1)
 */
static void test_eval_logical_or_int(void)
{
  // Given
  const char* input = "0 ou 5";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie l'opérateur OU avec doubles
 * @details Teste que "0 ou 1.5" évalue à vrai (V_BOOL = 1)
 */
static void test_eval_logical_or_double(void)
{
  // Given
  const char* input = "0 ou 1.5";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie l'opérateur OU avec doubles faux
 * @details Teste que "0.0 ou 0.0" évalue à faux (V_BOOL = 0)
 */
static void test_eval_logical_or_double_falsy(void)
{
  // Given
  const char* input = "0.0 ou 0.0";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie la concaténation mixte entier + chaîne
 * @details Teste que "1+\"test\"" évalue à "1test"
 */
static void test_eval_mixed_concat(void)
{
  // Given
  const char* input = "1+\"test\"";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_STR);
  ASSERT_EQ_STR(result.s, "1test");
}

/**
 * @brief Vérifie l'opérateur logique AND anglais
 * @details Teste que "Vrai and Faux" évalue à Vrai=Faux (forme anglaise de "et")
 */
static void test_eval_logical_and_english(void)
{
  // Given
  const char* input = "Vrai and Faux";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie l'opérateur logique OR anglais
 * @details Teste que "Faux or Vrai" évalue à Vrai (forme anglaise de "ou")
 */
static void test_eval_logical_or_english(void)
{
  // Given
  const char* input = "Faux or Vrai";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie l'opérateur logique NOT anglais
 * @details Teste que "not Faux" évalue à Vrai (forme anglaise de "non")
 */
static void test_eval_logical_not_english(void)
{
  // Given
  const char* input = "not Faux";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie que la soustraction de chaînes est une erreur de type
 * @details Teste que "\"a\" - \"b\"" incrémente error_count et retourne 0
 * (régression : retournait silencieusement 0 sans erreur)
 */
static void test_eval_string_subtraction_type_error(void)
{
  // Given
  app.error_count = 0;
  const char* input = "\"a\" - \"b\"";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 0);
}

/**
 * @brief Vérifie que la multiplication d'une chaîne est une erreur de type
 * @details Teste que "\"a\" * 2" incrémente error_count et retourne 0
 */
static void test_eval_string_multiplication_type_error(void)
{
  // Given
  app.error_count = 0;
  const char* input = "\"a\" * 2";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 0);
}

/**
 * @brief Vérifie que l'addition de booléens est une erreur de type
 * @details Teste que "Vrai + Vrai" incrémente error_count et retourne 0
 */
static void test_eval_bool_addition_type_error(void)
{
  // Given
  app.error_count = 0;
  const char* input = "Vrai + Vrai";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 0);
}

/**
 * @brief Vérifie que le modulo sur un réel est une erreur de type
 * @details Teste que "5.5 % 2" incrémente error_count et retourne 0
 * (régression : lisait le champ entier de la valeur réelle)
 */
static void test_eval_modulo_double_type_error(void)
{
  // Given
  app.error_count = 0;
  const char* input = "5.5 % 2";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 0);
}

/**
 * @brief Vérifie qu'une comparaison chaîne/entier est une erreur de type
 * @details Teste que "\"a\" = 1" incrémente error_count et retourne Faux
 */
static void test_eval_mixed_comparison_type_error(void)
{
  // Given
  app.error_count = 0;
  const char* input = "\"a\" = 1";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie qu'une comparaison booléen/entier est une erreur de type
 * @details Teste que "Vrai = 1" incrémente error_count et retourne Faux
 */
static void test_eval_bool_int_comparison_type_error(void)
{
  // Given
  app.error_count = 0;
  const char* input = "Vrai = 1";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie que "et" sur une chaîne est une erreur de type
 * @details Teste que "\"a\" et Vrai" incrémente error_count et retourne Faux
 */
static void test_eval_string_and_type_error(void)
{
  // Given
  app.error_count = 0;
  const char* input = "\"a\" et Vrai";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie que "non" sur une chaîne est une erreur de type
 * @details Teste que "non \"a\"" incrémente error_count et retourne Faux
 */
static void test_eval_not_string_type_error(void)
{
  // Given
  app.error_count = 0;
  const char* input = "non \"a\"";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie le débordement d'une addition entière
 * @details Teste que "2147483647 + 1" sature à INT_MAX et incrémente
 * error_count (régression : débordement signé indéfini, résultat négatif)
 */
static void test_eval_overflow_addition(void)
{
  // Given
  app.error_count = 0;
  const char* input = "2147483647 + 1";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, INT_MAX);
}

/**
 * @brief Vérifie le débordement d'une multiplication entière
 * @details Teste que "2000000000 * 2" sature à INT_MAX avec erreur comptée
 */
static void test_eval_overflow_multiplication(void)
{
  // Given
  app.error_count = 0;
  const char* input = "2000000000 * 2";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, INT_MAX);
}

/**
 * @brief Vérifie le débordement d'une soustraction entière
 * @details Teste que "-2000000000 - 2000000000" sature à INT_MIN avec erreur
 */
static void test_eval_overflow_subtraction(void)
{
  // Given
  app.error_count = 0;
  const char* input = "-2000000000 - 2000000000";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, INT_MIN);
}

/**
 * @brief Vérifie le débordement d'un littéral entier trop grand
 * @details Teste que "9999999999" sature à INT_MAX avec erreur comptée
 */
static void test_eval_overflow_literal(void)
{
  // Given
  app.error_count = 0;
  const char* input = "9999999999";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, INT_MAX);
}

/**
 * @brief Vérifie que des opérations valides ne comptent aucune erreur
 * @details Teste que "2 + 3 * 4 - 1" vaut 13 avec error_count à 0
 */
static void test_eval_valid_ops_no_error(void)
{
  // Given
  app.error_count = 0;
  const char* input = "2 + 3 * 4 - 1";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 13);
}

/**
 * @brief Vérifie le court-circuit de "et" sur une division par zéro
 * @details Teste que "Faux et (1/0=0)" vaut Faux sans erreur comptée :
 * le membre droit n'est pas évalué quand le résultat est déjà décidé
 */
static void test_eval_and_short_circuit_div_zero(void)
{
  // Given
  app.error_count = 0;
  const char* input = "Faux et (1/0=0)";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie le court-circuit de "ou" sur une division par zéro
 * @details Teste que "Vrai ou (1/0=0)" vaut Vrai sans erreur comptée
 */
static void test_eval_or_short_circuit_div_zero(void)
{
  // Given
  app.error_count = 0;
  const char* input = "Vrai ou (1/0=0)";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie que "et" évalue le membre droit quand nécessaire
 * @details Teste que "Vrai et (1/0=0)" compte l'erreur de division par zéro
 */
static void test_eval_and_true_evaluates_rhs(void)
{
  // Given
  app.error_count = 0;
  const char* input = "Vrai et (1/0=0)";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
}

/**
 * @brief Vérifie que "ou" évalue le membre droit quand nécessaire
 * @details Teste que "Faux ou (1/0=0)" compte l'erreur de division par zéro
 */
static void test_eval_or_false_evaluates_rhs(void)
{
  // Given
  app.error_count = 0;
  const char* input = "Faux ou (1/0=0)";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
}

/**
 * @brief Vérifie le court-circuit imbriqué de "ou" sur "et"
 * @details Teste que "Vrai ou Faux et (1/0=0)" vaut Vrai sans erreur :
 * tout le membre droit du "ou" est sauté, y compris son "et" interne
 */
static void test_eval_or_short_circuit_nested_and(void)
{
  // Given
  app.error_count = 0;
  const char* input = "Vrai ou Faux et (1/0=0)";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 1);
}

/**
 * @brief Vérifie le court-circuit en chaîne de "et"
 * @details Teste que "Faux et (1/0=0) et Vrai" vaut Faux sans erreur
 */
static void test_eval_and_short_circuit_chain(void)
{
  // Given
  app.error_count = 0;
  const char* input = "Faux et (1/0=0) et Vrai";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
}

/**
 * @brief Vérifie le court-circuit sur variable indéfinie en mode strict
 * @details Teste que "Faux et y" avec y non définie en mode strict ne
 * compte aucune erreur : le membre droit n'est pas évalué
 */
static void test_eval_and_short_circuit_undefined_strict(void)
{
  // Given
  app.error_count = 0;
  app.strict_vars = 1;
  const char* input = "Faux et y";

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_EQ_INT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_BOOL);
  ASSERT_EQ_INT(result.b, 0);
  app.strict_vars = 0;
}

/**
 * @brief Vérifie la protection contre les parenthèses trop imbriquées
 * @details Teste qu'une expression avec 600 niveaux de parenthèses est
 * rejetée avec une erreur comptée au lieu de déborder la pile C
 * (régression trouvée suite au fuzzing : récursion descendante non bornée)
 */
static void test_eval_deep_nesting_rejected(void)
{
  // Given
  app.error_count = 0;
  static char input[2048];
  int pos = 0;
  for (int level = 0; level < 600; level++)
  {
    input[pos++] = '(';
  }
  input[pos++] = '1';
  for (int level = 0; level < 600; level++)
  {
    input[pos++] = ')';
  }
  input[pos] = '\0';

  // When
  Value result = eval_expr(&app, input);

  // Then
  ASSERT_GT(app.error_count, 0);
  ASSERT_EQ_INT(result.type, V_INT);
  ASSERT_EQ_INT(result.i, 0);
}

TEST_SUITE(expr_tests)
{
  TEST_CASE(test_eval_int_literal);
  TEST_CASE(test_eval_double_literal);
  TEST_CASE(test_eval_string_literal);
  TEST_CASE(test_eval_bool_true);
  TEST_CASE(test_eval_bool_false);
  TEST_CASE(test_eval_precedence);
  TEST_CASE(test_eval_parentheses);
  TEST_CASE(test_eval_modulo);
  TEST_CASE(test_eval_division_double);
  TEST_CASE(test_eval_string_concat);
  TEST_CASE(test_eval_comparison);
  TEST_CASE(test_eval_logical_and);
  TEST_CASE(test_eval_logical_or);
  TEST_CASE(test_eval_logical_not);
  TEST_CASE(test_eval_unary_minus);
  TEST_CASE(test_eval_comparison_operators);
  TEST_CASE(test_eval_undefined_var_strict_mode);
  TEST_CASE(test_eval_defined_variable);
  TEST_CASE(test_eval_division_by_zero);
  TEST_CASE(test_eval_modulo_by_zero);
  TEST_CASE(test_eval_neg_unary_double);
  TEST_CASE(test_eval_not_double);
  TEST_CASE(test_eval_not_int);
  TEST_CASE(test_eval_not_double_truthy);
  TEST_CASE(test_eval_string_concat_int);
  TEST_CASE(test_eval_string_concat_double);
  TEST_CASE(test_eval_string_concat_bool);
  TEST_CASE(test_eval_subtraction);
  TEST_CASE(test_eval_subtraction_double);
  TEST_CASE(test_eval_comparison_lt_gt);
  TEST_CASE(test_eval_comparison_le_ge);
  TEST_CASE(test_eval_logical_and_int);
  TEST_CASE(test_eval_logical_and_double);
  TEST_CASE(test_eval_logical_and_double_truthy);
  TEST_CASE(test_eval_logical_or_int);
  TEST_CASE(test_eval_logical_or_double);
  TEST_CASE(test_eval_logical_or_double_falsy);
  TEST_CASE(test_eval_mixed_concat);
  TEST_CASE(test_eval_logical_and_english);
  TEST_CASE(test_eval_logical_or_english);
  TEST_CASE(test_eval_logical_not_english);
  TEST_CASE(test_eval_string_subtraction_type_error);
  TEST_CASE(test_eval_string_multiplication_type_error);
  TEST_CASE(test_eval_bool_addition_type_error);
  TEST_CASE(test_eval_modulo_double_type_error);
  TEST_CASE(test_eval_mixed_comparison_type_error);
  TEST_CASE(test_eval_bool_int_comparison_type_error);
  TEST_CASE(test_eval_string_and_type_error);
  TEST_CASE(test_eval_not_string_type_error);
  TEST_CASE(test_eval_overflow_addition);
  TEST_CASE(test_eval_overflow_multiplication);
  TEST_CASE(test_eval_overflow_subtraction);
  TEST_CASE(test_eval_overflow_literal);
  TEST_CASE(test_eval_valid_ops_no_error);
  TEST_CASE(test_eval_and_short_circuit_div_zero);
  TEST_CASE(test_eval_or_short_circuit_div_zero);
  TEST_CASE(test_eval_and_true_evaluates_rhs);
  TEST_CASE(test_eval_or_false_evaluates_rhs);
  TEST_CASE(test_eval_or_short_circuit_nested_and);
  TEST_CASE(test_eval_and_short_circuit_chain);
  TEST_CASE(test_eval_and_short_circuit_undefined_strict);
  TEST_CASE(test_eval_deep_nesting_rejected);
}