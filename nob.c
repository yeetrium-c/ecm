#include "nob.h"
#include "flag.h"
#include <string.h>

#define SRCDIR "src/"
#define ODIR_BASE SRCDIR "obj/"
#define MDIR SRCDIR "main/"
#define IDIR "include/"
#define BINDIR "bin/"

File_Paths deps = {0};
bool fast, debug;
Cmd cmd = {0};
char* odir;

char* get_trgt(const char* const name, const char* const prefix, const char* const suffix, const char* const ext)
{
  char* ret = calloc(256, sizeof(char));
  snprintf(ret, 255,"%s%s%s%s", name,
      debug ? temp_sprintf("%sdb%s", prefix, suffix) : "",
      fast ? temp_sprintf("%sfast%s", prefix, suffix) : "",
      ext);
  return ret;
}

bool cc_flags(Cmd* c)
{
  cmd_append(c, "-Wall");
  cmd_append(c, "-Wextra");
  cmd_append(c, "-pedantic");
  cmd_append(c, "-mavx2");

  if (debug)
    cmd_append(c, "-ggdb", "-gdwarf-5");

  return true;
}

bool i_flags(Cmd* c)
{
  cmd_append(c, "-I.");
  cmd_append(c, "-Iinclude");

  return true;
}

bool l_flags(Cmd* c)
{
  cmd_append(c, "-lm");
  cmd_append(c, "-lgmp");

  return true;
}

bool deps_append_file(Nob_Walk_Entry entry);
bool c_to_o(Nob_Walk_Entry entry);
bool build_main(const char* const name);

int main(int argc, char**argv)
{
  NOB_GO_REBUILD_URSELF(argc, argv);

  flag_bool_var(&debug, "debug", false, "debug build");

  flag_parse(argc, argv);

  odir = strdup(temp_sprintf(ODIR_BASE"%s", debug ? "db/" : ""));

  if (!mkdir_if_not_exists(BINDIR)) return 1;
  if (!mkdir_if_not_exists(odir)) return 1;

  da_append(&deps, "nob.c");
  if (!walk_dir(IDIR, deps_append_file)) return 1;

  if (!walk_dir(SRCDIR, c_to_o)) return 1;

  if (!walk_dir(odir, deps_append_file)) return 1;

  build_main("main");

  // leak deps
  return 0;
}

// returns true iff the entry is a file
bool do_not_enter_dirs(Nob_Walk_Entry entry)
{
  if (entry.type == NOB_FILE_DIRECTORY)
  {
    if (entry.level > 0)
      *entry.action = NOB_WALK_SKIP;
    return false;
  }
  return true;
}

bool deps_append_file(Nob_Walk_Entry entry)
{
  if (!do_not_enter_dirs(entry)) return true;

  da_append(&deps, strdup(entry.path));
  return true;
}

bool cmd_append_file(Nob_Walk_Entry entry)
{
  if (!do_not_enter_dirs(entry)) return true;

  cmd_append(&cmd, strdup(entry.path));
  return true;
}

bool c_to_o(Nob_Walk_Entry entry)
{
  if (!do_not_enter_dirs(entry)) return true;

  char buff[256] = {0};

  // extract just the file nmae
  char* s = (char *)entry.path;
  while (*s) ++s;
  --s; // walk back the '\0'
  --s; // walk back the 'c' file extension
  char* save = s;
  *s = '\0';
  while (*s != '/') --s;
  ++s; // wald forward the '/'

  snprintf(buff, 255, "%s%s.o", odir, s);

  *save = '.'; // restore the file extension

  // no need to strdup it because we release it right next after
  da_append(&deps, entry.path);

  bool rebuild = !needs_rebuild(buff, deps.items, deps.count);

  // remove the last element
  // no need to free it, as it was allocated by walk_dir
  --deps.count;

  if (rebuild)
  {
    nob_log(NOB_INFO, "Nothing to be done for %s", entry.path);
    return true;
  }

  // compile the file
  Cmd c = {0};
  cmd_append(&c, "gcc");
  cmd_append(&c, entry.path);
  cmd_append(&c, "-c");
  cmd_append(&c, "-o", buff);
  (void) cc_flags(&c);
  (void) i_flags(&c);

  if (!cmd_run(&c)) return false;

  return true;
}

bool build_main(const char* const name)
{
  da_append(&deps, temp_sprintf(MDIR"%s.c", name));

  char* trgt = get_trgt(temp_sprintf(BINDIR"%s", name), "-", "", "");

  if (needs_rebuild(trgt, deps.items, deps.count))
  {
    // .os -> elf
    cmd_append(&cmd, "gcc");
    if (!walk_dir(odir, cmd_append_file)) return false;
    cmd_append(&cmd, temp_sprintf(MDIR"%s.c", name));
    cmd_append(&cmd, "-o", trgt);

    cc_flags(&cmd);
    i_flags(&cmd);
    l_flags(&cmd);

    if (!cmd_run(&cmd)) return false;
    nob_log(INFO, "%s build successfully", name);
  }
  else
    nob_log(INFO, "Nothing to be done for %s", name);

  // remove the file we just added
  // it does not need to be free as it was not strduped
  --deps.count;

  free(trgt);

  return true;
}

#define NOB_IMPLEMENTATION
#include "nob.h"

#define FLAG_IMPLEMENTATION
#include "flag.h"
