#include "scriptexec.h"
#include "test.h"


void test_impl(void)
{
  struct ScriptExecOptions options = scriptexec_create_options();

  options.runner              = "";
  options.working_directory   = "";
  options.temporary_directory = "";

  struct ScriptExecResult result = scriptexec_run_with_options("echo test", options);

  assert_num_equal(result.code, 0);
  assert_string_equal(result.out, "test\n");
  assert_string_equal(result.err, "");

  free(result.out);
  free(result.err);
}


int main(void)
{
  test_run(test_impl);
}
