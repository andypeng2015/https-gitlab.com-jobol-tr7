#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <float.h>
#include <ctype.h>
#include <time.h>
#include <wchar.h>
#include <locale.h>
#if USE_MATH
#  include <math.h>
#endif
#ifdef WIN32
#  define snprintf _snprintf
#else
#  include <unistd.h>
#endif
#include "tr7.h"

#define INITVAR        "TR7INIT"
#ifndef INITFILE
#define INITFILE       "tr7-init.scm"
#endif
#define BANNER         "Tiny R7RS interpreter TR7 0.01\n"

#if defined(__APPLE__) && !defined (OSX)
static int MacTS_main(int argc, char **argv);
int main()
{
   char **argv;
   int argc = ccommand(&argv);
   MacTS_main(argc, argv);
   return 0;
}
#undef main
#define main MacTS_main
#endif

int main(int argc, char **argv)
{
   tr7_scheme_t tsc;
   int retcode;
   int isfile = 1;

   setlocale(LC_ALL, "");
   setlocale(LC_NUMERIC, "C");
   if (argc == 2 && strcmp(argv[1], "-?") == 0) {
      printf("Usage: %s -?\n", argv[0]);
      printf("or:    %s [<file1> <file2> ...]\n", argv[0]);
      printf("followed by\n");
      printf("          -1 <file> [<arg1> <arg2> ...]\n");
      printf("          -c <Scheme commands> [<arg1> <arg2> ...]\n");
      printf("Use - as filename for stdin.\n");
      return 0;
   }
   setvbuf(stdin, NULL, _IONBF, 0);
   setvbuf(stdout, NULL, _IOLBF, 0);
   setvbuf(stderr, NULL, _IOLBF, 0);
   tsc = tr7_scheme_create(NULL);
   if (!tsc) {
      fprintf(stderr, "Could not initialize!\n");
      return 2;
   }
   tr7_set_standard_ports(tsc);
   tr7_set_argv(argv);
   //if (argc == 1) printf(BANNER); REMOVE BECAUSE CONFLICTING
   tr7_load_file(tsc, NULL, getenv(INITVAR) != NULL ? getenv(INITVAR) : INITFILE);
   if (argc == 1)
      tr7_load_file(tsc, stdin, "<stdin>");
   for (argv++ ; *argv != NULL ; argv++) {
      if (strcmp(*argv, "-") == 0)
         tr7_load_file(tsc, stdin, "<stdin>");
      else if (strcmp(*argv, "-1") != 0 && strcmp(*argv, "-c") != 0)
         tr7_load_file(tsc, NULL, *argv);
      else {
         isfile = (*argv++)[1] == '1';
         if (*argv == NULL) {
            fprintf(stderr, "no argument for %s!\n", *--argv);
            return 3;
         }
         tr7_set_argv(argv);
         if (isfile)
            tr7_load_file(tsc, NULL, *argv);
         else
            tr7_load_string(tsc, *argv);
         while (argv[1])
            argv++;
      }
   }
   retcode = 0;// TODO tsc.retcode;
   tr7_scheme_destroy(tsc);

   return retcode;
}

/*
Local variables:
c-file-style: "k&r"
End:
vim: noai ts=3 sw=3 expandtab
*/
