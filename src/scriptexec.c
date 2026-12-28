#define _POSIX_C_SOURCE    200809L
#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE

#include "fsio.h"
#include "scriptexec.h"
#include "stringbuffer.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

// private functions
static struct ScriptExecResult _scriptexec_create_result(void);
static bool _scriptexec_append_string(struct StringBuffer *, const char *);
static bool _scriptexec_append_quoted_string(struct StringBuffer *, const char *);
static char *_scriptexec_read_and_delete_text_file(char *);
static int _scriptexec_decode_exit_code(int);

struct ScriptExecOptions scriptexec_create_options(void)
{
  struct ScriptExecOptions options =
  {
    .runner              = NULL,
    .working_directory   = NULL,
    .exit_on_error       = true,
    .print_commands      = false,
    .temporary_directory = NULL
  };

  return(options);
}


struct ScriptExecResult scriptexec_run(const char *script)
{
  struct ScriptExecOptions options = scriptexec_create_options();

  return(scriptexec_run_with_options(script, options));
}


struct ScriptExecResult scriptexec_run_with_options(const char *script, struct ScriptExecOptions options)
{
  struct ScriptExecResult result = _scriptexec_create_result();

  if (script == NULL)
  {
    result.code = -1;
    return(result);
  }

  struct StringBuffer *buffer = stringbuffer_new();
  if (buffer == NULL)
  {
    result.code = -1;
    return(result);
  }

  bool success                    = false;
  bool delete_temporary_directory = false;
  char *cwd                       = NULL;
  char *updated_script            = NULL;
  char *script_file               = NULL;
  char *out_file                  = NULL;
  char *err_file                  = NULL;
  char *command                   = NULL;
  char *dir_name                  = NULL;
  char *runner                    = options.runner;
  char template[]                 = "/tmp/scriptexec_XXXXXX";

  // move to cwd
  cwd = getcwd(NULL, 0);
  if (cwd == NULL)
  {
    result.code = -1;
    goto cleanup;
  }

  success = _scriptexec_append_string(buffer, "cd ");
  success = _scriptexec_append_quoted_string(buffer, cwd) && success;
  success = stringbuffer_append(buffer, '\n') && success;

  // move to requested working directory
  if ((options.working_directory != NULL) && (options.working_directory[0] != '\0'))
  {
    success = _scriptexec_append_string(buffer, "cd ") && success;
    success = _scriptexec_append_quoted_string(buffer, options.working_directory) && success;
    success = stringbuffer_append(buffer, '\n') && success;
  }

  if (options.exit_on_error)
  {
    success = _scriptexec_append_string(buffer, "set -e\n") && success;
  }

  if (options.print_commands)
  {
    success = _scriptexec_append_string(buffer, "set -x\n") && success;
  }

  success = _scriptexec_append_string(buffer, script) && success;
  if (success)
  {
    updated_script = stringbuffer_to_string(buffer);
  }

  if (updated_script == NULL)
  {
    result.code = -1;
    goto cleanup;
  }

  if ((options.temporary_directory == NULL) || (options.temporary_directory[0] == '\0'))
  {
    dir_name                   = mkdtemp(template);
    delete_temporary_directory = true;
  }
  else
  {
    dir_name = options.temporary_directory;
  }

  if (dir_name == NULL)
  {
    result.code = -1;
    goto cleanup;
  }

  script_file = fsio_join_paths(dir_name, "script");
  if (script_file == NULL)
  {
    result.code = -1;
    goto cleanup;
  }

  // write script file
  if (!fsio_write_text_file(script_file, updated_script))
  {
    result.code = -1;
    goto cleanup;
  }

  success = stringbuffer_clear(buffer);
  success = _scriptexec_append_string(buffer, script_file) && success;
  success = _scriptexec_append_string(buffer, ".out") && success;
  if (success)
  {
    out_file = stringbuffer_to_string(buffer);
  }

  success = stringbuffer_clear(buffer);
  success = _scriptexec_append_string(buffer, script_file) && success;
  success = _scriptexec_append_string(buffer, ".err") && success;
  if (success)
  {
    err_file = stringbuffer_to_string(buffer);
  }

  if ((out_file == NULL) || (err_file == NULL))
  {
    result.code = -1;
    goto cleanup;
  }

  // create command
  if ((runner == NULL) || (runner[0] == '\0'))
  {
    runner = "sh";
  }
  success = stringbuffer_clear(buffer);
  success = _scriptexec_append_string(buffer, runner) && success;
  success = stringbuffer_append(buffer, ' ') && success;
  success = _scriptexec_append_quoted_string(buffer, script_file) && success;
  success = _scriptexec_append_string(buffer, " 2> ") && success;
  success = _scriptexec_append_quoted_string(buffer, err_file) && success;
  success = _scriptexec_append_string(buffer, " 1> ") && success;
  success = _scriptexec_append_quoted_string(buffer, out_file) && success;
  if (success)
  {
    command = stringbuffer_to_string(buffer);
  }

  if (command == NULL)
  {
    result.code = -1;
    goto cleanup;
  }

  result.code = _scriptexec_decode_exit_code(system(command));

  // read out/err
  result.out = _scriptexec_read_and_delete_text_file(out_file);
  result.err = _scriptexec_read_and_delete_text_file(err_file);

cleanup:
  free(command);
  free(err_file);
  free(out_file);
  if (script_file != NULL)
  {
    remove(script_file);
    free(script_file);
  }
  free(updated_script);
  free(cwd);
  stringbuffer_release(buffer);

  // delete temp directory
  if (delete_temporary_directory && (dir_name != NULL))
  {
    rmdir(dir_name);
  }

  return(result);
} /* scriptexec_run_with_options */

static struct ScriptExecResult _scriptexec_create_result(void)
{
  struct ScriptExecResult result = { .code = 0, .out = NULL, .err = NULL };

  return(result);
}


static bool _scriptexec_append_string(struct StringBuffer *buffer, const char *text)
{
  if (text == NULL)
  {
    return(false);
  }

  return(stringbuffer_append_string(buffer, (char *)text));
}


static bool _scriptexec_append_quoted_string(struct StringBuffer *buffer, const char *text)
{
  if (text == NULL)
  {
    return(false);
  }

  bool success = stringbuffer_append(buffer, '\'');

  for (size_t index = 0; text[index] != '\0'; index++)
  {
    if (text[index] == '\'')
    {
      success = _scriptexec_append_string(buffer, "'\\''") && success;
    }
    else
    {
      success = stringbuffer_append(buffer, text[index]) && success;
    }
  }

  success = stringbuffer_append(buffer, '\'') && success;

  return(success);
}


static char *_scriptexec_read_and_delete_text_file(char *file)
{
  char *text = NULL;

  if (file != NULL)
  {
    text = fsio_read_text_file(file);

    remove(file);
  }

  if (text == NULL)
  {
    // never return NULL so callers can always use/free the result
    text = malloc(sizeof(char));
    if (text != NULL)
    {
      text[0] = '\0';
    }
  }

  return(text);
}


static int _scriptexec_decode_exit_code(int status)
{
  if (status == -1)
  {
    return(-1);
  }

  if (WIFEXITED(status))
  {
    return(WEXITSTATUS(status));
  }

  if (WIFSIGNALED(status))
  {
    return(128 + WTERMSIG(status));
  }

  return(-1);
}
