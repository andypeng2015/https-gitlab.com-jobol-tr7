#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <float.h>
#include <ctype.h>
#include <time.h>
#include <wchar.h>
#include <locale.h>
#include <signal.h>
#ifdef _WIN32
#  define snprintf _snprintf
#endif

#include "tr7.h"


void write_value(tr7_engine_t tsc, const char *before, tr7_t value, const char *after)
{
   if (before != NULL)
      tr7_display_string(tsc, before);
   tr7_write_shared(tsc, value);
   if (after != NULL)
      tr7_display_string(tsc, after);
   tr7_flush(tsc);
}

void show_tr7_list_length(tr7_engine_t tsc)
{
   tr7_t val, len;
   val = tr7_from_utf8(tsc, "(a b c)");
   len = tr7_from_int(tsc, tr7_list_length(val));
   write_value(tsc, "list-length.1: ", len, "\n");
   val = tr7_from_utf8(tsc, "(a b . c)");
   len = tr7_from_int(tsc, tr7_list_length(val));
   write_value(tsc, "list-length.2: ", len, "\n");
   val = tr7_from_utf8(tsc, "#8=(a b . #8#)");
   len = tr7_from_int(tsc, tr7_list_length(val));
   write_value(tsc, "list-length.3: ", len, "\n");
}

void show_tr7_reverse_in_place(tr7_engine_t tsc)
{
   tr7_t val, x, y;
   x = tr7_from_utf8(tsc, "(a b c)");
   y = tr7_from_utf8(tsc, "(A B C)");
   val = tr7_reverse_in_place(x, y);
   write_value(tsc, "reverse-in-place.1: ", val, "\n");
   x = tr7_from_utf8(tsc, "(a b . c)");
   y = tr7_from_utf8(tsc, "(A)");
   val = tr7_reverse_in_place(x, y);
   write_value(tsc, "reverse-in-place.2: ", val, "\n");
   x = tr7_from_utf8(tsc, "(a . #1=(b c . #1#))");
   y = tr7_from_utf8(tsc, "(X Y)");
   val = tr7_reverse_in_place(x, y);
   write_value(tsc, "reverse-in-place.3: ", val, "\n");
}

void show_tr7_append(tr7_engine_t tsc)
{
   tr7_t val, items[] = {
         tr7_from_utf8(tsc, "#1=(A B C . #1#)"),
         tr7_from_utf8(tsc, "(A B C)"),
         tr7_from_utf8(tsc, "(M N O)"),
         tr7_from_utf8(tsc, "(X Y Z)"),
         tr7_from_int(tsc, 345) };
   val = tr7_append(tsc, 2, &items[1]);
   write_value(tsc, "append.1: ", val, "\n");
   val = tr7_append(tsc, 3, &items[2]);
   write_value(tsc, "append.2: ", val, "\n");
   val = tr7_append(tsc, 5, &items[0]);
   write_value(tsc, "append.3: ", val, "\n");
}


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
   tr7_engine_t tsc;

   setlocale(LC_ALL, "");
   setlocale(LC_NUMERIC, "C");
   tsc = tr7_engine_create(NULL);
   if (!tsc) {
      fprintf(stderr, "Could not initialize!\n");
      return 2;
   }
   tr7_load_string(tsc, "(import (scheme base)"
                        "(scheme read)"
                        "(scheme write)"
                        "(scheme file)"
                        "(scheme load)"
                        "(scheme eval)"
                        "(scheme process-context))");
   tr7_set_standard_ports(tsc);
   tr7_set_argv(argv);
   show_tr7_list_length(tsc);
   show_tr7_reverse_in_place(tsc);
   show_tr7_append(tsc);
   tr7_engine_destroy(tsc);

   return 0;
}

/*
Local variables:
c-file-style: "k&r"
End:
vim: noai ts=3 sw=3 expandtab
*/
