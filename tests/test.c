#include "test.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


void test_run(void (*fn)(void))
{
  printf("Test ... ");
  fn();
  printf("Done\n");
}


void test_fail(void)
{
  printf(" Error\n");
  exit(1);
}


void assert_true(bool value)
{
  if (!value)
  {
    test_fail();
  }
}


void assert_num_equal(size_t value1, size_t value2)
{
  if (value1 != value2)
  {
    printf("Assert Failed, value: %zu not equals to value: %zu\n", value1, value2);
    test_fail();
  }
}


void assert_string_equal(char *value1, char *value2)
{
  if ((value1 == NULL) || (value2 == NULL) || (strcmp(value1, value2) != 0))
  {
    printf("assert failed, value: %s not equals to value: %s\n",
      (value1 != NULL ? value1 : "(null)"), (value2 != NULL ? value2 : "(null)"));
    test_fail();
  }
}


void assert_string_starts_with(char *string, char *prefix)
{
  if ((string == NULL) || (prefix == NULL) || (strncmp(prefix, string, strlen(prefix)) != 0))
  {
    printf("assert failed, value: %s does not start with: %s\n",
      (string != NULL ? string : "(null)"), (prefix != NULL ? prefix : "(null)"));
    test_fail();
  }
}
