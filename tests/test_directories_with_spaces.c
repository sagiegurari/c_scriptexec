#include "fsio.h"
#include "scriptexec.h"
#include "test.h"
#include <string.h>

#define WORKING_DIRECTORY      "./working dir with spaces"
#define TEMPORARY_DIRECTORY    "./temp dir with spaces/"


void test_impl(void)
{
  fsio_remove(WORKING_DIRECTORY);
  fsio_remove(TEMPORARY_DIRECTORY);
  assert_true(fsio_mkdirs(WORKING_DIRECTORY, FSIO_MODE_ALL));

  struct ScriptExecOptions options = scriptexec_create_options();

  options.working_directory   = WORKING_DIRECTORY;
  options.temporary_directory = TEMPORARY_DIRECTORY;

  struct ScriptExecResult result = scriptexec_run_with_options("pwd\necho test", options);

  assert_num_equal(result.code, 0);
  assert_true(strstr(result.out, "working dir with spaces") != NULL);
  assert_true(strstr(result.out, "test\n") != NULL);
  assert_string_equal(result.err, "");

  free(result.out);
  free(result.err);

  fsio_remove(WORKING_DIRECTORY);
  fsio_remove(TEMPORARY_DIRECTORY);
}


int main(void)
{
  test_run(test_impl);
}
