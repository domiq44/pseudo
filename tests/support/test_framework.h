#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include <string.h>

#include "app.h"

extern int test_passed;
extern int test_failed;
extern App app;

/* Reset global app state before each test case for isolation */
void test_reset_app(void);

#define ASSERT_EQ_INT(actual, expected)                                                            \
  do                                                                                               \
  {                                                                                                \
    if ((actual) == (expected))                                                                    \
    {                                                                                              \
      test_passed++;                                                                               \
    }                                                                                              \
    else                                                                                           \
    {                                                                                              \
      test_failed++;                                                                               \
      fprintf(stderr, "  ASSERT_EQ_INT failed: %s == %s\n", #actual, #expected);                   \
      fprintf(stderr, "    Expected: %d, Got: %d\n", (int) (expected), (int) (actual));            \
    }                                                                                              \
  } while (0)

#define ASSERT_EQ_STR(actual, expected)                                                            \
  do                                                                                               \
  {                                                                                                \
    if (strcmp((actual), (expected)) == 0)                                                         \
    {                                                                                              \
      test_passed++;                                                                               \
    }                                                                                              \
    else                                                                                           \
    {                                                                                              \
      test_failed++;                                                                               \
      fprintf(stderr, "  ASSERT_EQ_STR failed: %s == %s\n", #actual, #expected);                   \
      fprintf(stderr, "    Expected: \"%s\", Got: \"%s\"\n", (expected), (actual));                \
    }                                                                                              \
  } while (0)

#define ASSERT_GT(actual, expected)                                                                \
  do                                                                                               \
  {                                                                                                \
    if ((actual) > (expected))                                                                     \
    {                                                                                              \
      test_passed++;                                                                               \
    }                                                                                              \
    else                                                                                           \
    {                                                                                              \
      test_failed++;                                                                               \
      fprintf(stderr, "  ASSERT_GT failed: %s > %s\n", #actual, #expected);                        \
      fprintf(stderr, "    Expected > %d, Got: %d\n", (int) (expected), (int) (actual));           \
    }                                                                                              \
  } while (0)

typedef struct
{
  const char* suite_name;
  void (*suite_fn)(void);
} test_suite_registrar_t;

#define TEST_SUITE(name)                                                                           \
  static void name##_suite(void);                                                                  \
  static test_suite_registrar_t name##_registrar_instance = {#name, name##_suite};                 \
  __attribute__((constructor)) static void name##_register(void)                                   \
  {                                                                                                \
    test_register(&name##_registrar_instance);                                                     \
  }                                                                                                \
  static void name##_suite(void)

#define TEST_CASE(fn)                                                                              \
  do                                                                                               \
  {                                                                                                \
    extern void fn(void);                                                                          \
    test_reset_app();                                                                              \
    fn();                                                                                          \
  } while (0)

void test_register(test_suite_registrar_t* reg);
void test_add_case(const char* case_name, void (*case_fn)(void));
int test_run_all(void);

#endif