# PROJECT.md - Standards et conventions du projet

Ce fichier rassemble les règles spécifiques au projet `pseudo` (interpréteur de
pseudo-code en C11). Il est la référence pour toute contribution ou modification
de code.

---

## Couverture de tests obligatoire

**Tout code de production doit être couvert par des tests unitaires.**

Chaque nouveau module de production doit s'accompagner d'un fichier de tests
unitaires correspondant dans `./tests/`.

---

## Organisation

- Tests unitaires : `./tests/`
- Framework de test maison : `./tests/support/`
- **Un fichier de test par module** (ex: `test_expr.c`, `test_parser.c`, `test_vm.c`)

---

## Conventions de code

### Cartouche de fichier (header)

**Chaque fichier de code (production et test) doit commencer par un cartouche décrivant son rôle.**

```c
/**
 * @file test_expr.c
 * @brief Tests unitaires pour le module d'évaluation d'expressions (expr.c)
 * @details Couvre les littéraux, opérateurs arithmétiques, comparaisons, logique, concaténation
 */
```

### Commentaire de fonction de test

**Chaque fonction de test unitaire doit commencer par un commentaire décrivant ce que fait ce test.**

```c
/**
 * @brief Vérifie l'évaluation d'un littéral entier
 * @details Teste que "42" retourne un Value de type V_INT avec valeur 42
 */
static void test_eval_int_literal(void) {
```

### Accolades obligatoires (braces)

**Toutes les structures de contrôle (`if`, `else if`, `else`, `for`, `while`, `do-while`) doivent utiliser des accolades `{}`, même pour une seule instruction.**

Cela évite les erreurs `readability-braces-around-statements` et `readability-inconsistent-ifelse-braces` de clang-tidy (traitées comme erreurs via `-warnings-as-errors`).

```c
/* ✓ Correct */
if (condition) {
    action();
}
else if (other) {
    other_action();
}
else {
    default_action();
}

/* ✗ Incorrect - pas d'accolades */
if (condition)
    action();
else if (other)
    other_action();
```

Pour les boucles :

```c
/* ✓ Correct */
for (int i = 0; i < n; i++) {
    do_something();
}

while (condition) {
    iterate();
}

/* ✗ Incorrect */
for (int i = 0; i < n; i++)
    do_something();
```

Cette règle s'applique aussi au code généré automatiquement (ex: snippets, templates).

---

## Structure des fonctions de test

- **1 fonction par scénario de test**
- Respecter le pattern **AAA** (Arrange, Act, Assert)
- Dans chaque fonction, **séparer visuellement** les 3 phases :
  - `// Given` - Préparation des données/état initial
  - `// When` - Exécution du code testé
  - `// Then` - Vérifications/assertions

---

## Exemple de structure

```c
// tests/test_expr.c

#include "support/test_framework.h"
#include "expr.h"

static void test_eval_int_literal(void) {
    // Given
    const char *input = "42";

    // When
    Value result = eval_expr(input);

    // Then
    ASSERT_EQ_INT(result.type, V_INT);
    ASSERT_EQ_INT(result.i, 42);
}

static void test_eval_addition(void) {
    // Given
    const char *input = "2+3*4";

    // When
    Value result = eval_expr(input);

    // Then
    ASSERT_EQ_INT(result.type, V_INT);
    ASSERT_EQ_INT(result.i, 14);  // priorité * avant +
}

static void test_eval_undefined_var_strict_mode(void) {
    // Given
    strict_vars = 1;
    error_count = 0;
    const char *input = "x + 1";

    // When
    Value result = eval_expr(input);

    // Then
    ASSERT_GT(error_count, 0);
    ASSERT_EQ_INT(result.type, V_INT);
    ASSERT_EQ_INT(result.i, 0);
    strict_vars = 0;
}

// Registration
TEST_SUITE(expr_tests) {
    TEST_CASE(test_eval_int_literal);
    TEST_CASE(test_eval_addition);
    TEST_CASE(test_eval_undefined_var_strict_mode);
}
```

---

## Fichiers requis

| Module | Fichier de test |
| -------- | ----------------- |
| expr.c | tests/test_expr.c |
| parser.c | tests/test_parser.c |
| vm.c | tests/test_vm.c |
| log.c | tests/test_log.c |
| config.c | tests/test_config.c |
| ui.c | tests/test_ui.c |
| clipboard.c | tests/test_clipboard.c |
| resize.c | tests/test_resize.c |
| utils.c | _(couvert indirectement via expr/vm, pas de fichier dédié)_ |
| main.c (batch/CLI) | tests/integration.sh (`make test-integration`) |

---

## Framework de test (./tests/support/)

Le framework fournit :

- `ASSERT_EQ_INT(actual, expected)`
- `ASSERT_EQ_STR(actual, expected)`
- `ASSERT_GT(actual, expected)`
- `TEST_SUITE(name)` + `TEST_CASE(fn)` pour l'enregistrement
- Runner automatique qui exécute toutes les suites

---

## Exécution

```bash
make test
make test-integration
```

Doit compiler et exécuter tous les tests sans échec.

---

## Documentation Markdown

**Toute documentation du projet doit être au format Markdown.**

- Tous les fichiers `.md` doivent passer `markdownlint` sans erreur avant commit.
- Configuration dans `.markdownlint.json`.
- Vérification : `markdownlint "**/*.md"`
