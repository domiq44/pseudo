#include "test_framework.h"
#include "../../include/vm.h"
#include <stdio.h>
#include <stdlib.h>

int test_passed = 0;
int test_failed = 0;
App app;

static test_suite_registrar_t* suites[64];
static int suite_count = 0;

void test_reset_app(void)
{
  reset_exec(&app);
  app.error_count = 0;
  app.max_steps = 0;
  app.strict_vars = 0;
  app.batch = 0;
}

void test_register(test_suite_registrar_t* reg)
{
  if (suite_count < 64)
  {
    suites[suite_count++] = reg;
  }
}

void test_add_case(const char* case_name, void (*case_fn)(void))
{
  (void) case_name;
  (void) case_fn;
  // The test case is executed immediately when TEST_CASE is expanded in the
  // suite function
}

int test_run_all(void)
{
  printf("Running tests...\n\n");

  for (int i = 0; i < suite_count; i++)
  {
    printf("Suite: %s\n", suites[i]->suite_name);
    suites[i]->suite_fn();
    printf("  -> passed\n\n");
  }

  printf("====================\n");
  printf("Total: %d passed, %d failed\n", test_passed, test_failed);

  return test_failed ? 1 : 0;
}