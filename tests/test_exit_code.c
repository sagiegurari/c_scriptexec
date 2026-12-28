#include "scriptexec.h"
#include "test.h"


void test_impl(void)
{
  struct ScriptExecResult result = scriptexec_run("echo out\nexit 3");

  assert_num_equal(result.code, 3);
  assert_string_equal(result.out, "out\n");
  assert_string_equal(result.err, "");

  free(result.out);
  free(result.err);
}


int main(void)
{
  test_run(test_impl);
}
