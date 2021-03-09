/* tr7dl.c Dynamic Loader for TR7 */
/* Original Copyright (c) 1999 Alexander Shendi     */
/* Modifications for NT and dl_* interface, scm_load_ext: D. Souflis */
/* Refurbished by Stephen Gildea */
/* Refurbished by José Bollo for TR7 */

#define _TR7_SOURCE

#include "tr7dl.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef PATH_MAX
#define PATH_MAX 1024
#endif

static const char init_function_name[] = "init_tr7";

#ifdef _WIN32

#include <windows.h>

#define SUFFIX ".dll"

static void display_w32_error_msg(const char *additional_message)
{
   LPVOID msg_buf;

   FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_ALLOCATE_BUFFER, NULL, GetLastError(), 0, (LPTSTR) & msg_buf, 0, NULL);
   fprintf(stderr, "scheme load-extension: %s: %s", additional_message, msg_buf);
   LocalFree(msg_buf);
}

static HMODULE dl_attach(const char *module)
{
   HMODULE dll = LoadLibrary(module);
   if (!dll)
      display_w32_error_msg(module);
   return dll;
}

static FARPROC dl_proc(HMODULE mo, const char *proc)
{
   FARPROC procedure = GetProcAddress(mo, proc);
   if (!procedure)
      display_w32_error_msg(proc);
   return procedure;
}

static void dl_detach(HMODULE mo)
{
   (void) FreeLibrary(mo);
}

#else

#include <dlfcn.h>

#define SUFFIX ".so"

typedef void *HMODULE;
typedef void (*FARPROC)();

static HMODULE dl_attach(const char *module)
{
   HMODULE so = dlopen(module, RTLD_LAZY);
   if (!so) {
      fprintf(stderr, "Error loading scheme extension \"%s\": %s\n", module, dlerror());
   }
   return so;
}

static FARPROC dl_proc(HMODULE mo, const char *proc)
{
   const char *errmsg;
   FARPROC fp = (FARPROC) dlsym(mo, proc);
   if ((errmsg = dlerror()) == 0) {
      return fp;
   }
   fprintf(stderr, "Error initializing scheme module \"%s\": %s\n", proc, errmsg);
   return 0;
}

static void dl_detach(HMODULE mo)
{
   (void) dlclose(mo);
}
#endif

static void make_filename(const char *name, char *filename)
{
   strcpy(filename, name);
   strcat(filename, SUFFIX);
}

tr7_t scm_load_ext(tr7_scheme_t tsc, tr7_t args)
{
   tr7_t first_arg;
   tr7_t retval;
   char filename[PATH_MAX + 1];
   char *name;
   HMODULE dll_handle;
   void (*module_init)(tr7_scheme_t tsc);

   retval = tr7_FALSE;
   if (tr7_is_pair(args)) {
      first_arg = pair_car(args);
      if (tr7_is_string(first_arg)) {
         name = tr7_string_value(first_arg);
         make_filename(name, filename);
         dll_handle = dl_attach(filename);
         if (dll_handle != 0) {
            module_init = (void (*)(tr7_scheme_t )) dl_proc(dll_handle, init_function_name);
            if (module_init == 0)
               dl_detach(dll_handle);
            else {
               (*module_init) (tsc);
               retval = tr7_TRUE;
            }
         }
      }
   }

   return (retval);
}


/*
Local variables:
c-file-style: "k&r"
End:
vim: noai ts=3 sw=3 tw=80 expandtab
*/
