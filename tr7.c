/*
 * T R 7    0 . 0 1
 * Based on tinyscheme
 */

#define _TR7_SOURCE
#include "tr7-private.h"
#ifndef WIN32
# include <unistd.h>
#endif
#ifdef WIN32
# define snprintf _snprintf
#endif
#if USE_MATH
# include <math.h>
#endif

#include <string.h>
#include <stdlib.h>

#include <limits.h>
#include <float.h>
#include <ctype.h>

#if USE_STRCASECMP
# include <strings.h>
# ifndef __APPLE__
#  define stricmp strcasecmp
# endif
#endif

#if __STDC_VERSION__ >= 199901L
//# define INLINE inline
# define INLINE
#else
# define INLINE
#endif

#define cellflag(c)      tr7_cell_head(c)
#define typeflag(p)      cellflag(tr7_to_cell(p))

/*
**************************************************************************
*
* Handle shared library for load-extension
*/
#if USE_DL

#ifdef _WIN32

#include <windows.h>

static const char dl_extension[] = ".dll";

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

static const char dl_extension[] = ".so";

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

static const char dl_init_function_name[] = "init_tr7";

static void make_filename(const char *name, char *filename)
{
   strcpy(filename, name);
   strcat(filename, dl_extension);
}

static int dl_load_ext(tr7_scheme_t tsc, const char *name)
{
   char filename[PATH_MAX + 1];
   HMODULE handle;
   void (*module_init)(tr7_scheme_t tsc);

   make_filename(name, filename);
   handle = dl_attach(filename);
   if (handle != 0) {
      module_init = (void (*)(tr7_scheme_t )) dl_proc(handle, dl_init_function_name);
      if (module_init == 0)
         dl_detach(handle);
      else {
         (*module_init) (tsc);
         return 1;
      }
   }
   return 0;
}

#endif
/*
**************************************************************************
*
*/
#ifdef __APPLE__
static int stricmp(const char *s1, const char *s2)
{
   unsigned char c1, c2;
   for (;;) {
      c1 = tolower(*s1);
      c2 = tolower(*s2);
      if (c1 < c2)
         return -1;
      if (c1 > c2)
         return 1;
      if (c1 == 0)
         return 0;
      s1++, s2++;
   }
}
#endif                          /* __APPLE__ */

#if USE_STRLWR
static char *strlwr(char *s)
{
   char *p = s;
   while (*s) {
      *s = tolower(*s);
      s++;
   }
   return p;
}
#endif

static const char *fold(char low[STRBUFFSIZE], const char *p)
{
   int i;
   for (i = 0 ; p[i] && i < STRBUFFSIZE - 1 ; i++)
      low[i] = tolower(p[i]);
   low[i] = 0;
   return low;
}

/*************************************************************/
#define TOK_EOF     (-1)
#define TOK_LPAREN  0
#define TOK_RPAREN  1
#define TOK_DOT     2
#define TOK_ATOM    3
#define TOK_QUOTE   4
#define TOK_COMMENT 5
#define TOK_DQUOTE  6
#define TOK_BQUOTE  7
#define TOK_COMMA   8
#define TOK_ATMARK  9
#define TOK_SHARP   10
#define TOK_SHARP_CONST 11
#define TOK_VEC     12
#define TOK_VEC_U8  13

#define BACKQUOTE '`'
#define DELIMITERS  "()\";\f\t\v\n\r "

#ifndef prompt
#define prompt "tr7> "
#endif

#ifndef FIRST_CELLSEGS
#define FIRST_CELLSEGS 3
#endif

/*
**************************************************************************
*
*/
/*
 * Computes a hasing code for the key
 * the returned value is wrapped to be in the
 * interval 0 .. table_size - 1
 *
 * If FOLD_HASH_CODE is defined, the returned code is independant
 * of the case of the key, allowing keys to be later checked
 * with case sensitivity. This is not defined mainline, because
 * the effect of #!fold-case directive is to translate to lowercases
 * before any hashing.
 */
static unsigned int hash_fn(const char *key)
{
   unsigned int hashed;
   const char *i;
   char c;

   i = key;
   if (!(c = *i))
      hashed = 0;
   else {
#ifdef FOLD_HASH_CODE
#define CODEOF(x) ((unsigned int)tolower(x))
#else
#define CODEOF(x) ((unsigned int)(x))
#endif
      hashed = CODEOF(c);
      while ((c = *++i)) {
         hashed = (hashed << 5) | (hashed >> (sizeof(unsigned int) * CHAR_BIT - 5));
         hashed ^= CODEOF(c);
      }
#undef CODEOF
   }

   return hashed;
}

/*
**************************************************************************
*
*/
/* is c alphabetic and ASCII? */
static INLINE int Cisalpha(int c)
{
   return isascii(c) && isalpha(c);
}

/* is c digit and ASCII? */
static INLINE int Cisdigit(int c)
{
   return isascii(c) && isdigit(c);
}

/* is c space and ASCII? */
static INLINE int Cisspace(int c)
{
   return isascii(c) && isspace(c);
}

/* is c upper letter and ASCII? */
static INLINE int Cisupper(int c)
{
   return isascii(c) && isupper(c);
}

/* is c lower letter and ASCII? */
static INLINE int Cislower(int c)
{
   return isascii(c) && islower(c);
}

/*
**************************************************************************
*
*/

#define is_control_code(c)  ((c) == 127 || ((unsigned)(c)) < 32)
#if USE_ASCII_NAMES
static const char charnames[33][4] = {
/* 0.. 7*/   "nul", "soh", "stx", "etx", "eot", "enq", "ack", "bel",
/* 8..15*/   "bs",  "ht",  "lf",  "vt",  "ff",  "cr",  "so",  "si",
/*16..23*/   "dle", "dc1", "dc2", "dc3", "dc4", "nak", "syn", "etb",
/*24..31*/   "can", "em",  "sub", "esc", "fs",  "gs",  "rs",  "us",
/*!127!!*/   "del"
};

/*
 * Put in *'pc' the code for the character of given 'name'
 * and return 1
 * If 'name' is not for a known character, returns 0
 */
static int get_control_code(const char *name, int *pc)
{
   int i;
   for (i = 0; i <= 32; i++) {
      if (strcmp(name, charnames[i]) == 0) {
         *pc = i == 32 ? 127 : i;
         return 1;
      }
   }
   return 0;
}

/*
 * Return the name of the character or NULL is unknown
 */
static void get_control_name(char *buf, size_t size, int c)
{
   snprintf(buf, size, "#\\%s", charnames[((unsigned)c) < 32 ? c : 32]);
}
#else
#define get_control_code(name,pc)     (0)
#define get_control_name(buf,size,c) snprintf(buf,size,"#\\x%x",c)
#endif

/*
**************************************************************************
*
*/


#define NRITEMSIZE(size)   (((size) + sizeof(union tr7_cell) - 1) / sizeof(union tr7_cell))
#define NRITEMTYPE(type)   NRITEMSIZE(sizeof(type))


static tr7_cell_t get_items(tr7_scheme_t tsc, int n, int final);
static tr7_t push_recent_cell(tr7_scheme_t tsc, void *last);
static tr7_t push_recent_alloc(tr7_scheme_t tsc, tr7_t last);
static void gc(tr7_scheme_t tsc);

static void port_close(tr7_scheme_t tsc, tr7_t p, int flag);
static port *port_rep_from_file(tr7_scheme_t tsc, FILE *, int prop);
static int basic_inchar(port * pt);

static int environment_set(tr7_scheme_t tsc, tr7_t env, tr7_t symbol, tr7_t value, int create);
static const char *keywordname(tr7_t x);

/*
**************************************************************************
*
*/

/* check c is in chars */
static INLINE int is_one_of(char *s, int c)
{
   if (c == EOF) return 1;
   while (*s && *s != c) s++;
   return *s != 0;
}

/*
**************************************************************************
*
*/

/* get number atom (integer) */
tr7_t mk_integer(tr7_scheme_t tsc, tr7_int_t num)
{
   /* TODO shift to long integer if overflow */
   return tr7_from_int(num);
}

tr7_t mk_double(tr7_scheme_t tsc, double n)
{
   tr7_double_t x = (tr7_double_t) get_items(tsc, NRITEMTYPE(double), 0);
   *x = n;
   push_recent_cell(tsc, x);
   return tr7_from_double(x);
}

int tr7_is_number(tr7_t t)
{
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
   case TR7_KIND_DOUBLE:
      return 1;
   default:
      return 0;
   }
}

int tr7_is_integer(tr7_t t)
{
   double x;
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      return 1;
   case TR7_KIND_DOUBLE:
      x = *tr7_to_double(t);
      return isfinite(x) && round(x) == x;
   default:
      return 0;
   }
}

int tr7_is_real(tr7_t t)
{
   return tr7_is_double(t);
}

int tr7_is_exact(tr7_t t)
{
   return tr7_is_int(t);
}

int tr7_is_exact_integer(tr7_t t)
{
   return tr7_is_int(t);
}

int tr7_is_NaN(tr7_t t)
{
   return tr7_is_double(t) && isnan(*tr7_to_double(t));
}

int tr7_is_finite(tr7_t t)
{
   return !tr7_is_double(t) || isfinite(*tr7_to_double(t));
}

int tr7_is_infinite(tr7_t t)
{
   return tr7_is_double(t) && isinf(*tr7_to_double(t));
}

tr7_int_t ivalue(tr7_t t)
{
   if (tr7_kind(t) == TR7_KIND_DOUBLE)
      return (tr7_int_t)*tr7_to_double(t);
   return tr7_to_int(t);
}

double rvalue(tr7_t t)
{
   if (tr7_kind(t) == TR7_KIND_DOUBLE)
      return *tr7_to_double(t);
   return (double)tr7_to_int(t);
}

/*
**************************************************************************
*
*/

#if USE_MATH
/* Round to nearest. Round to even if midway */
static double round_per_R5RS(double x)
{
   double fl = floor(x);
   double ce = ceil(x);
   double dfl = x - fl;
   double dce = ce - x;
   if (dfl > dce) {
      return ce;
   }
   else if (dfl < dce) {
      return fl;
   }
   else {
      if (fmod(fl, 2.0) == 0.0) {       /* I imagine this holds */
         return fl;
      }
      else {
         return ce;
      }
   }
}
#endif

static int is_zero_double(double x)
{
   return x < DBL_MIN && x > -DBL_MIN;
}

/*
**************************************************************************
*
*/

/* a == b */
int tr7_eq_num(tr7_t a, tr7_t b)
{
   switch (tr7_kind(a)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      switch (tr7_kind(b)) {
      case TR7_KIND_EINT:
      case TR7_KIND_OINT:
         return tr7_to_int(a) == tr7_to_int(b);
      case TR7_KIND_DOUBLE:
         return (double)tr7_to_int(a) == *tr7_to_double(b);
      default:
         break;
      }
      break;
   case TR7_KIND_DOUBLE:
      switch (tr7_kind(b)) {
      case TR7_KIND_EINT:
      case TR7_KIND_OINT:
         return *tr7_to_double(a) == (double)tr7_to_int(b);
      case TR7_KIND_DOUBLE:
         return *tr7_to_double(a) == *tr7_to_double(b);
      default:
         break;
      }
      break;
   default:
      break;
   }
   return 0;
}

/* a < b */
int tr7_lt_num(tr7_t a, tr7_t b)
{
   switch (tr7_kind(a)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      switch (tr7_kind(b)) {
      case TR7_KIND_EINT:
      case TR7_KIND_OINT:
         return tr7_to_int(a) < tr7_to_int(b);
      case TR7_KIND_DOUBLE:
         return (double)tr7_to_int(a) < *tr7_to_double(b);
      default:
         break;
      }
      break;
   case TR7_KIND_DOUBLE:
      switch (tr7_kind(b)) {
      case TR7_KIND_EINT:
      case TR7_KIND_OINT:
         return *tr7_to_double(a) < (double)tr7_to_int(b);
      case TR7_KIND_DOUBLE:
         return *tr7_to_double(a) < *tr7_to_double(b);
      default:
         break;
      }
      break;
   default:
      break;
   }
   return 0;
}

/* a <= b */
int tr7_le_num(tr7_t a, tr7_t b)
{
   switch (tr7_kind(a)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      switch (tr7_kind(b)) {
      case TR7_KIND_EINT:
      case TR7_KIND_OINT:
         return tr7_to_int(a) <= tr7_to_int(b);
      case TR7_KIND_DOUBLE:
         return (double)tr7_to_int(a) <= *tr7_to_double(b);
      default:
         break;
      }
      break;
   case TR7_KIND_DOUBLE:
      switch (tr7_kind(b)) {
      case TR7_KIND_EINT:
      case TR7_KIND_OINT:
         return *tr7_to_double(a) <= (double)tr7_to_int(b);
      case TR7_KIND_DOUBLE:
         return *tr7_to_double(a) <= *tr7_to_double(b);
      default:
         break;
      }
      break;
   default:
      break;
   }
   return 0;
}

/*
**************************************************************************
*
*/

typedef struct tr7_num tr7_num_t;

struct tr7_num {
   unsigned is_int: 1;
   union {
      tr7_int_t _int;
      double _double;
   } real;
};

/* n <- i */
void tr7_num_set_int(tr7_num_t *n, tr7_int_t i)
{
   n->is_int = 1;
   n->real._int = i;
}

/* n <- i */
void tr7_num_set_double(tr7_num_t *n, double d)
{
   n->is_int = 0;
   n->real._int = d;
}

/* n <- t */
void tr7_num_set(tr7_num_t *n, tr7_t t)
{
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      n->is_int = 1;
      n->real._int = tr7_to_int(t);
      break;
   case TR7_KIND_DOUBLE:n->is_int = 0;
      n->real._double = *tr7_to_double(t);
      break;
   default:
      break;
   }
}

/* n <- t */
tr7_num_t tr7_num(tr7_t t)
{
   tr7_num_t n;
   tr7_num_set(&n, t);
   return n;
}

/* get the tr7_t for the number n */
tr7_t tr7_num_get(tr7_scheme_t tsc, tr7_num_t *n)
{
   if (n->is_int) {
      return mk_integer(tsc, n->real._int);
   }
   else {
      return mk_double(tsc, n->real._double);
   }
}

/* n = min(n, i) */
void tr7_num_min_int(tr7_num_t *n, tr7_int_t i)
{
   double di;
   if (n->is_int) {
      if (i < n->real._int)
         n->real._int = i;
   }
   else {
      di = (double)i;
      if (di < n->real._double)
         n->real._double = di;
   }
}

/* n = min(n, d) */
void tr7_num_min_double(tr7_num_t *n, double d)
{
   double di;
   if (!n->is_int) {
      if (d < n->real._double)
         n->real._double = d;
   }
   else {
      di = (double)n->real._int;
      n->is_int = 0;
      n->real._double = d < di ? d : di;
   }
}

/* n = min(n, t) */
void tr7_num_min(tr7_num_t *n, tr7_t t)
{
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      tr7_num_min_int(n, tr7_to_int(t));
      break;
   case TR7_KIND_DOUBLE:
      tr7_num_min_double(n, *tr7_to_double(t));
      break;
   default:
      break;
   }
}

/* n = max(n, i) */
void tr7_num_max_int(tr7_num_t *n, tr7_int_t i)
{
   double di;
   if (n->is_int) {
      if (i > n->real._int)
         n->real._int = i;
   }
   else {
      di = (double)i;
      if (di > n->real._double)
         n->real._double = di;
   }
}

/* n = max(n, d) */
void tr7_num_max_double(tr7_num_t *n, double d)
{
   double di;
   if (!n->is_int) {
      if (d > n->real._double)
         n->real._double = d;
   }
   else {
      di = (double)n->real._int;
      n->is_int = 0;
      n->real._double = d > di ? d : di;
   }
}

/* n = max(n, t) */
void tr7_num_max(tr7_num_t *n, tr7_t t)
{
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      tr7_num_max_int(n, tr7_to_int(t));
      break;
   case TR7_KIND_DOUBLE:
      tr7_num_max_double(n, *tr7_to_double(t));
      break;
   default:
      break;
   }
}

/* n += i */
void tr7_num_add_int(tr7_num_t *n, tr7_int_t i)
{
   if (n->is_int)
      n->real._int += i;
   else
      n->real._double += (double)i;
}

/* n += d */
void tr7_num_add_double(tr7_num_t *n, double d)
{
   if (!n->is_int)
      n->real._double += d;
   else {
      n->is_int = 0;
      n->real._double = (double)n->real._int + d;
   }
}

/* n += t */
void tr7_num_add(tr7_num_t *n, tr7_t t)
{
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      tr7_num_add_int(n, tr7_to_int(t));
      break;
   case TR7_KIND_DOUBLE:
      tr7_num_add_double(n, *tr7_to_double(t));
      break;
   default:
      break;
   }
}

/* n -= i */
void tr7_num_sub_int(tr7_num_t *n, tr7_int_t i)
{
   if (n->is_int)
      n->real._int -= i;
   else
      n->real._double -= (double)i;
}

/* n -= d */
void tr7_num_sub_double(tr7_num_t *n, double d)
{
   if (!n->is_int)
      n->real._double -= d;
   else {
      n->is_int = 0;
      n->real._double = (double)n->real._int - d;
   }
}

/* n -= t */
void tr7_num_sub(tr7_num_t *n, tr7_t t)
{
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      tr7_num_sub_int(n, tr7_to_int(t));
      break;
   case TR7_KIND_DOUBLE:
      tr7_num_sub_double(n, *tr7_to_double(t));
      break;
   default:
      break;
   }
}

/* n *= i */
void tr7_num_mul_int(tr7_num_t *n, tr7_int_t i)
{
   if (n->is_int)
      n->real._int *= i;
   else
      n->real._double *= (double)i;
}

/* n *= d */
void tr7_num_mul_double(tr7_num_t *n, double d)
{
   if (!n->is_int)
      n->real._double *= d;
   else {
      n->is_int = 0;
      n->real._double = (double)n->real._int * d;
   }
}

/* n *= t */
void tr7_num_mul(tr7_num_t *n, tr7_t t)
{
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      tr7_num_mul_int(n, tr7_to_int(t));
      break;
   case TR7_KIND_DOUBLE:
      tr7_num_mul_double(n, *tr7_to_double(t));
      break;
   default:
      break;
   }
}

/*
**************************************************************************
*
*/

typedef struct num_ {
   char is_fixnum;
   union {
      tr7_int_t ivalue;
      double rvalue;
   } value;
} num;

#define INIT_INUM(v,i) ((v).is_fixnum = 1, (v).value.ivalue = i)

static tr7_t mk_number(tr7_scheme_t tsc, num n)
{
   if (n.is_fixnum) {
      return mk_integer(tsc, n.value.ivalue);
   }
   else {
      return mk_double(tsc, n.value.rvalue);
   }
}

INLINE num nvalue(tr7_t t)
{
   num n;
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      n.is_fixnum = 1;
      n.value.ivalue = tr7_to_int(t);
      break;
   case TR7_KIND_DOUBLE:
      n.is_fixnum = 0;
      n.value.rvalue = *tr7_to_double(t);
      break;
   default:
      break;
   }
   return n;
}

/* r <- a / b */
static num num_div(num a, num b)
{
   num r;
   ldiv_t d;
   if (a.is_fixnum) {
      if (b.is_fixnum) {
         d = ldiv(a.value.ivalue, b.value.ivalue);
         if (d.rem == 0) {
            r.value.ivalue = d.quot;
            r.is_fixnum = 1;
         }
         else {
            r.value.rvalue = (double) a.value.ivalue / (double) b.value.ivalue;
            r.is_fixnum = 0;
         }
      }
      else {
         r.value.rvalue = (double) a.value.ivalue / b.value.rvalue;
         r.is_fixnum = 0;
      }
   }
   else {
      r.value.rvalue = a.value.rvalue / (b.is_fixnum ? (double) b.value.ivalue : b.value.rvalue);
      r.is_fixnum = 0;
   }
   return r;
}

/* r <- a // b */
static num num_intdiv(num a, num b)
{
   num r;
   if (a.is_fixnum) {
      if (b.is_fixnum) {
         r.value.ivalue = a.value.ivalue / b.value.ivalue;
         r.is_fixnum = 1;
      }
      else {
         r.value.rvalue = (double) a.value.ivalue / b.value.rvalue;
         r.is_fixnum = 0;
      }
   }
   else {
      r.value.rvalue = a.value.rvalue / (b.is_fixnum ? (double) b.value.ivalue : b.value.rvalue);
      r.is_fixnum = 0;
   }
   return r;
}

#define num_ivalue(n)       (n.is_fixnum ? (n).value.ivalue : (tr7_int_t)(n).value.rvalue)
#define num_rvalue(n)       (n.is_fixnum ? (double)(n).value.ivalue : (n).value.rvalue)

static num num_rem(num a, num b)
{
   num ret;
   tr7_int_t e1, e2, res;
   ret.is_fixnum = a.is_fixnum && b.is_fixnum;
   e1 = num_ivalue(a);
   e2 = num_ivalue(b);
   res = e1 % e2;
   /* remainder should have same sign as second operand */
   if (res > 0) {
      if (e1 < 0) {
         res -= labs(e2);
      }
   }
   else if (res < 0) {
      if (e1 > 0) {
         res += labs(e2);
      }
   }
   ret.value.ivalue = res;
   return ret;
}

static num num_mod(num a, num b)
{
   num ret;
   tr7_int_t e1, e2, res;
   ret.is_fixnum = a.is_fixnum && b.is_fixnum;
   e1 = num_ivalue(a);
   e2 = num_ivalue(b);
   res = e1 % e2;
   /* modulo should have same sign as second operand */
   if (res * e2 < 0) {
      res += e2;
   }
   ret.value.ivalue = res;
   return ret;
}

/*
**************************************************************************
*
*/

/* get cons cells */
tr7_t tr7_cons_n(tr7_scheme_t tsc, int count, tr7_t items[], tr7_t last)
{
   tr7_t result;
   tr7_pair_t pairs;

   pairs = (tr7_pair_t) get_items(tsc, NRITEMTYPE(*pairs) * count, 0);
   if (pairs != NULL) {
      result = tr7_from_pair(pairs);
      while (--count) {
         pairs->car = items[0];
         pairs->cdr = tr7_from_pair(&pairs[1]);
         items++;
         pairs++;
      }
      pairs->car = items[0];
      pairs->cdr = last;
      push_recent_alloc(tsc, result);
   }
   else if (count <= 1) {
      result = tr7_NIL;
   }
   else {
      result = tr7_cons_n(tsc, count - (count >> 1), &items[count >> 1], last);
      if (!tr7_is_NIL(result))
         result = tr7_cons_n(tsc, count >> 1, items, result);
   }
   return result;
}

/* get new cons cell */
tr7_t tr7_cons(tr7_scheme_t tsc, tr7_t a, tr7_t b)
{
   tr7_t result;
   tr7_pair_t pair;

   pair = (tr7_pair_t) get_items(tsc, 2, 0);
   if (pair == NULL)
      result = tr7_NIL;
   else {
      result = tr7_from_pair(pair);
      pair->car = a;
      pair->cdr = b;
      push_recent_alloc(tsc, result);
   }
   return result;
}

#define cons3(tsc,a,b,c)            tr7_cons_n(tsc,2,(tr7_t[2]){a,b},c)
#define cons4(tsc,a,b,c,d)          tr7_cons_n(tsc,3,(tr7_t[3]){a,b,c},d)
#define cons5(tsc,a,b,c,d,e)        tr7_cons_n(tsc,4,(tr7_t[4]){a,b,c,d},e)
#define cons6(tsc,a,b,c,d,e,f)      tr7_cons_n(tsc,5,(tr7_t[5]){a,b,c,d,e},f)
#define cons7(tsc,a,b,c,d,e,f,g)    tr7_cons_n(tsc,6,(tr7_t[6]){a,b,c,d,e,f},g)
#define cons8(tsc,a,b,c,d,e,f,g,h)  tr7_cons_n(tsc,7,(tr7_t[7]){a,b,c,d,e,f,g},h)

/*****************************************************************************/

#define list1(tsc,a)                tr7_cons(tsc,a,tr7_NIL)
#define list2(tsc,a,b)              cons3(tsc,a,b,tr7_NIL)
#define list3(tsc,a,b,c)            cons4(tsc,a,b,c,tr7_NIL)
#define list4(tsc,a,b,c,d)          cons5(tsc,a,b,c,d,tr7_NIL)
#define list5(tsc,a,b,c,d,e)        cons6(tsc,a,b,c,d,e,tr7_NIL)
#define list6(tsc,a,b,c,d,e,f)      cons7(tsc,a,b,c,d,e,f,tr7_NIL)
#define list7(tsc,a,b,c,d,e,f,g)    cons8(tsc,a,b,c,d,e,f,g,tr7_NIL)

/*****************************************************************************/

tr7_t tr7_car_or_void(tr7_t t) { return tr7_is_pair(t) ? tr7_car(t) : tr7_VOID; }
tr7_t tr7_cdr_or_void(tr7_t t) { return tr7_is_pair(t) ? tr7_cdr(t) : tr7_VOID; }

tr7_t tr7_caar_or_void(tr7_t t) { return tr7_car_or_void(tr7_car_or_void(t)); }
tr7_t tr7_cadr_or_void(tr7_t t) { return tr7_car_or_void(tr7_cdr_or_void(t)); }
tr7_t tr7_cdar_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_car_or_void(t)); }
tr7_t tr7_cddr_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_cdr_or_void(t)); }

tr7_t tr7_caaar_or_void(tr7_t t) { return tr7_car_or_void(tr7_caar_or_void(t)); }
tr7_t tr7_caadr_or_void(tr7_t t) { return tr7_car_or_void(tr7_cadr_or_void(t)); }
tr7_t tr7_cadar_or_void(tr7_t t) { return tr7_car_or_void(tr7_cdar_or_void(t)); }
tr7_t tr7_caddr_or_void(tr7_t t) { return tr7_car_or_void(tr7_cddr_or_void(t)); }
tr7_t tr7_cdaar_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_caar_or_void(t)); }
tr7_t tr7_cdadr_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_cadr_or_void(t)); }
tr7_t tr7_cddar_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_cdar_or_void(t)); }
tr7_t tr7_cdddr_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_cddr_or_void(t)); }

tr7_t tr7_caaaar_or_void(tr7_t t) { return tr7_car_or_void(tr7_caaar_or_void(t)); }
tr7_t tr7_caaadr_or_void(tr7_t t) { return tr7_car_or_void(tr7_caadr_or_void(t)); }
tr7_t tr7_caadar_or_void(tr7_t t) { return tr7_car_or_void(tr7_cadar_or_void(t)); }
tr7_t tr7_caaddr_or_void(tr7_t t) { return tr7_car_or_void(tr7_caddr_or_void(t)); }
tr7_t tr7_cadaar_or_void(tr7_t t) { return tr7_car_or_void(tr7_cdaar_or_void(t)); }
tr7_t tr7_cadadr_or_void(tr7_t t) { return tr7_car_or_void(tr7_cdadr_or_void(t)); }
tr7_t tr7_caddar_or_void(tr7_t t) { return tr7_car_or_void(tr7_cddar_or_void(t)); }
tr7_t tr7_cadddr_or_void(tr7_t t) { return tr7_car_or_void(tr7_cdddr_or_void(t)); }
tr7_t tr7_cdaaar_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_caaar_or_void(t)); }
tr7_t tr7_cdaadr_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_caadr_or_void(t)); }
tr7_t tr7_cdadar_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_cadar_or_void(t)); }
tr7_t tr7_cdaddr_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_caddr_or_void(t)); }
tr7_t tr7_cddaar_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_cdaar_or_void(t)); }
tr7_t tr7_cddadr_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_cdadr_or_void(t)); }
tr7_t tr7_cdddar_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_cddar_or_void(t)); }
tr7_t tr7_cddddr_or_void(tr7_t t) { return tr7_cdr_or_void(tr7_cdddr_or_void(t)); }

/*****************************************************************************/
/* Result is:
   proper list: length
   circular list: -1
   not even a pair: -2
   dotted list: -2 minus length before dot
*/
int tr7_list_length(tr7_t a)
{
   int i = 0;
   tr7_t slow, fast;

   slow = fast = a;
   for (;;) {
      if (tr7_is_NIL(fast))
         return i;
      if (!tr7_is_pair(fast))
         return -2 - i;
      fast = tr7_cdr(fast);
      i++;
      if ((i & 1) == 0) {
         /* Safe because we would have already returned if `fast'
            encountered a non-pair. */
         slow = tr7_cdr(slow);
         if (tr7eq(fast, slow)) {
            /* the fast tr7_t has looped back around and caught up
               with the slow tr7_t, hence the structure is circular,
               not of finite length, and therefore not a list */
            return -1;
         }
      }
   }
}

/*Get 'count' pairs of the 'list' in 'pairs' and return the found count */
int tr7_get_list_pairs(tr7_t list, int count, tr7_pair_t pairs[])
{
   tr7_pair_t p;
   int i = 0;
   while (i < count && tr7_is_pair(list)) {
      pairs[i++] = p = tr7_to_pair(list);
      list = p->cdr;
   }
   return i;
}

/* reverse list --- in-place */
static tr7_t reverse_in_place(tr7_t tail, tr7_t list)
{
   tr7_t p = list, result = tail, q;

   while (tr7_is_pair(p)) {
      q = tr7_cdr(p);
      tr7_cdr(p) = result;
      result = p;
      p = q;
   }
   return result;
}

/* Like scheme's assq but returns a pair pointer or NULL */
tr7_pair_t tr7_assq_pair(tr7_t x, tr7_t list)
{
   tr7_pair_t plist, pitem;

   plist = tr7_as_pair(list);
   while (plist != NULL) {
      pitem = tr7_as_pair(plist->car);
      if (pitem != NULL && tr7eq(x, pitem->car))
         return pitem;
      plist = tr7_as_pair(plist->cdr);
   }
   return NULL;
}

/* Like scheme's memq but returns a pair pointer or NULL */
tr7_pair_t tr7_memq_pair(tr7_t x, tr7_t list)
{
   tr7_pair_t plist;

   plist = tr7_as_pair(list);
   while (plist != NULL && !tr7eq(x, plist->car))
      plist = tr7_as_pair(plist->cdr);
   return plist;
}

/* Like scheme's assq */
tr7_t tr7_assq(tr7_t x, tr7_t list)
{
   tr7_pair_t pair = tr7_assq_pair(x, list);
   return pair ? tr7_from_pair(pair) : tr7_FALSE;
}

/* Like scheme's memq */
tr7_t tr7_memq(tr7_t x, tr7_t list)
{
   tr7_pair_t pair = tr7_memq_pair(x, list);
   return pair ? tr7_from_pair(pair) : tr7_FALSE;
}

/*
**************************************************************************
*
* Management of buffers
*/

/* copy/init a buffer of memory (TODO: adding a zero at end is not needed for
 * true buffers) */
static char *store_buffer(tr7_scheme_t tsc, const char *buf, size_t len, int fill)
{
   char *q;

   q = (char *) tsc->malloc(len + 1);
   if (q == 0) {
      tsc->no_memory = 1;
      return tsc->strbuff;
   }
   if (len) {
      if (buf != 0)
         memcpy(q, buf, len);
      else if (fill <= 255)
         memset(q, fill, len);
   }
   q[len] = 0;
   return q;
}

static tr7_buffer_t create_buffer(tr7_scheme_t tsc, const char *buf, size_t len, int fill, int kind)
{
   tr7_buffer_t buffer;
   char *sptr;
   int copy = fill >= 0;

   if (!copy)
      sptr = (char*)buf;
   else {
      sptr = store_buffer(tsc, buf, len, fill);
      if (!sptr)
         return NULL;
   }
   buffer = (tr7_buffer_t)get_items(tsc, 2, copy);
   if (buffer == NULL) {
      if (copy)
         free(sptr);
   }
   else {
      buffer->head = tr7_make_head(len, kind);
      buffer->value = sptr;
      push_recent_cell(tsc, buffer);
   }
   return buffer;
}

/*
**************************************************************************
*
* Management of strings, atoms and symbols
*/

#define cell_strvalue(c)   (((tr7_buffer_t)(c))->value)
#define cell_symvalue(c)   (((tr7_buffer_t)(c))->value)
#define cell_strlength(c)  ((int)(tr7_head_uvalue(((tr7_buffer_t)(c))->head)))
#define cell_symlength(c)  ((int)(tr7_head_uvalue(((tr7_buffer_t)(c))->head)))
#define strvalue(p)        cell_strvalue(tr7_to_cell(p))
#define symvalue(p)        cell_symvalue(tr7_to_cell(p))
#define strlength(p)       cell_strlength(tr7_to_cell(p))
#define symlength(p)       cell_symlength(tr7_to_cell(p))

INLINE char *symname(tr7_t p)
{
   return symvalue(p);
}

tr7_t mk_counted_string_fill(tr7_scheme_t tsc, const char *str, size_t len, int fill)
{
   tr7_buffer_t buf = create_buffer(tsc, str, len, fill, TR7_HEAD_KIND_STRING);
   return buf ? tr7_from_cell(buf) : tr7_NIL;
}

tr7_t mk_counted_string(tr7_scheme_t tsc, const char *str, size_t len)
{
   return mk_counted_string_fill(tsc, str, len, 0);
}

tr7_t mk_empty_string(tr7_scheme_t tsc, size_t len, int fill)
{
   return mk_counted_string_fill(tsc, 0, len, fill);
}

/* get new string */
tr7_t mk_string(tr7_scheme_t tsc, const char *str)
{
   return mk_counted_string_fill(tsc, str, strlen(str), 0);
}

/* returns the new symbol */
static tr7_t mk_symbol(tr7_scheme_t tsc, const char *name, int copy)
{
   tr7_buffer_t buf = create_buffer(tsc, name, strlen(name), -!copy, TR7_HEAD_KIND_SYMBOL);
   return buf ? tr7_from_cell(buf) : tr7_NIL;
}

static void finalize_string(tr7_scheme_t tsc, tr7_cell_t a)
{
   tsc->free(cell_strvalue(a));
}

static void finalize_symbol(tr7_scheme_t tsc, tr7_cell_t a)
{
   tsc->free(cell_symvalue(a));
}

/*
**************************************************************************
*
*/
/* get a new bytevector */
tr7_buffer_t tr7_make_bytevector(tr7_scheme_t tsc, size_t len, int fill)
{
   return create_buffer(tsc, 0, len, fill, TR7_HEAD_KIND_BYTEVECTOR);
}

static void finalize_bytevector(tr7_scheme_t tsc, tr7_cell_t a)
{
   tsc->free(tr7_to_buffer(a)->value);
}

/*
**************************************************************************
*
*/
extern char **environ;
static char **memo_argv = NULL;

void tr7_set_argv(char **argv)
{
   memo_argv = argv;
}

tr7_t tr7_command_line(tr7_scheme_t tsc)
{
   tr7_t result, item;
   char **argv;

   result = tr7_NIL;
   argv = memo_argv;
   if (argv) {
      while (*argv) {
         /* TODO: avoid copy and make immutable */
         item = mk_string(tsc, *argv++);
         result = tr7_cons(tsc, item, result);
      }
      result = reverse_in_place(tr7_NIL, result);
   }
   return result;
}

/*
**************************************************************************
*
*/

#define cellvectorlength(c)   tr7_head_uvalue(((tr7_vector_t)(c))->head)
#define vectorlength(t)       cellvectorlength(tr7_to_cell(t))

static tr7_t vector_elem(tr7_t vec, int ielem)
{
   tr7_vector_t x = (tr7_vector_t)tr7_to_cell(vec);
   return x->items[ielem];
}

static tr7_t set_vector_elem(tr7_t vec, int ielem, tr7_t a)
{
   tr7_vector_t x = (tr7_vector_t)tr7_to_cell(vec);
   return x->items[ielem] = a;
}

static tr7_t mk_vector(tr7_scheme_t tsc, int len, tr7_t init)
{
   int i;
   tr7_vector_t vec = (tr7_vector_t) get_items(tsc, 1 + len, 0);
   if (vec == NULL)
      return tr7_NIL;
   /* Record it as a vector so that gc understands it. */
   vec->head = tr7_make_head(len, TR7_HEAD_KIND_VECTOR);
   for(i = 0 ; i < len ; i++)
      vec->items[i] = init;
   return push_recent_cell(tsc, vec);
}

/*
**************************************************************************
*
*/


static tr7_t oblist_initial_value(tr7_scheme_t tsc, int size)
{
   return mk_vector(tsc, size, tr7_NIL);  /* probably should be bigger */
}

static tr7_t oblist_get(tr7_scheme_t tsc, const char *name, int create, int copy)
{
   int location;
   tr7_t x, h, s;

   location = hash_fn(name) % vectorlength(tsc->oblist);
   h = x = vector_elem(tsc->oblist, location);
   for ( ; !tr7_is_NIL(x) ; x = tr7_cdr(x)) {
      s = tr7_car(x);
      if (strcmp(name, symname(s)) == 0)
         return s;
   }
   if (!create)
      s = tr7_NIL;
   else {
      s = mk_symbol(tsc, name, copy);
      set_vector_elem(tsc->oblist, location, tr7_cons(tsc, s, h));
   }
   return s;
}

/* get new symbol */
tr7_t get_symbol(tr7_scheme_t tsc, const char *name, int copy)
{
   return oblist_get(tsc, name, 1, copy);
}

static tr7_t oblist_all_symbols(tr7_scheme_t tsc)
{
   tr7_uint_t i;
   tr7_t x;
   tr7_t ob_list = tr7_NIL;

   for (i = 0; i < vectorlength(tsc->oblist); i++) {
      for (x = vector_elem(tsc->oblist, i); !tr7_is_NIL(x); x = tr7_cdr(x)) {
         ob_list = tr7_cons(tsc, tr7_car(x), ob_list);
      }
   }
   return ob_list;
}

/*
**************************************************************************
*
*/


/* The interaction-environment has about 300 variables in it. */
#define SYMBOL_DICTIONARY_SIZE 461

tr7_t mk_environment(tr7_scheme_t tsc, tr7_t lower)
{
   tr7_environment_t x;
   tr7_t upper;

   if (tr7_is_NIL(lower)) {
      upper = mk_vector(tsc, SYMBOL_DICTIONARY_SIZE, tr7_NIL);
   }
   else {
      upper = tr7_NIL;          /* empty list */
   }

   x = (tr7_environment_t) get_items(tsc, 3, 0);
   x->head = TR7_HEAD_KIND_ENVIRONMENT;
   x->upper = upper;
   x->lower = lower;
   return push_recent_cell(tsc, x);
}

/*
**************************************************************************
*
*/

#define _OP_DEF(A,B,C,D,E,OP) _X_DEF(A,B,C,D,E,OP,0)
#define _KW_DEF(A,B,C,D,E,OP) _X_DEF(A,B,C,D,E,OP,1)

/* operator code */
enum scheme_opcodes {
#define _X_DEF(A,B,C,D,E,OP,K) OP,
#include "opdefines.h"
#undef _X_DEF
   OP_MAXDEFINED
};



#define opernum(t)       ((enum scheme_opcodes)tr7_to_oper(t))


static const char *opername(tr7_t x);

/*
**************************************************************************
*
*/

tr7_t mk_foreign_func(tr7_scheme_t tsc, foreign_func f)
{
   tr7_ff_t x = (tr7_ff_t) get_items(tsc, 2, 0);

   x->head = TR7_HEAD_KIND_FOREIGN;
   x->ff = f;
   return push_recent_cell(tsc, x);
}

/*
**************************************************************************
*
*/

/* make closure. c is code. e is environment */
static tr7_t mk_closure(tr7_scheme_t tsc, tr7_t code, tr7_t env)
{
   tr7_closure_t x = (tr7_closure_t) get_items(tsc, 3, 0);

   x->head = TR7_HEAD_KIND_CLOSURE;
   x->code = code;
   x->env = env;
   return push_recent_cell(tsc, x);
}

/*
**************************************************************************
*
*/

tr7_t mk_macro(tr7_scheme_t tsc, tr7_t p)
{
   if (tr7_is_closure(p))
      tr7_to_closure(p)->head = TR7_HEAD_KIND_MACRO;
   return p;
}

int tr7_is_proc(tr7_t t)
{
     /*--
      * continuation should be procedure by the example
      * (call-with-current-continuation procedure?) ==> #t
      * in R^3 report sec. 6.9
      */
      return tr7_is_oper(t)
          || tr7_is_closure(t)
          || tr7_is_continuation(t)
          || tr7_is_ff(t);
}

/*
**************************************************************************
*
* Create a parameter object
*/
static tr7_t mk_parameter(tr7_scheme_t tsc, tr7_t init, tr7_t converter)
{
   tr7_parameter_t p = (tr7_parameter_t) get_items(tsc, 3, 0);

   p->head = TR7_HEAD_KIND_PARAMETER;
   p->value = init;
   p->converter = converter;
   return tr7_from_parameter(p);
}
/*
**************************************************************************
*
*/

/* make continuation. */
static tr7_t mk_continuation(tr7_scheme_t tsc, tr7_t dump)
{
   tr7_continuation_t x = (tr7_continuation_t) get_items(tsc, 2, 0);

   x->head = TR7_HEAD_KIND_CONTINUATION;
   x->dump = dump;
   return push_recent_cell(tsc, x);
}

/*
**************************************************************************
*
*/

#define cellproval(c)   ((c)->_promise.code_or_value)
#define cellprocode(c)  ((c)->_promise.code_or_value)
#define cellproenv(c)   ((c)->_promise.env)
#define proval(t)       cellproval(tr7_to_cell(t))
#define procode(t)      cellprocode(tr7_to_cell(t))
#define proenv(t)       cellproenv(tr7_to_cell(t))

INLINE int promise_was_forced(tr7_t p)
{
   return tr7_to_promise(p)->head & TR7_PROMISE_FLAG_FORCED;
}

INLINE int promise_is_delay_force(tr7_t p)
{
   return tr7_to_promise(p)->head & TR7_PROMISE_FLAG_DELAY_FORCE;
}

INLINE tr7_t tr7_promise_value(tr7_t p)
{
   return tr7_to_promise(p)->code_or_value;
}

INLINE void tr7_promise_set_value(tr7_t p, tr7_t value)
{
   tr7_promise_t x = tr7_to_promise(p);
   x->head |= TR7_PROMISE_FLAG_FORCED;
   x->code_or_value = value;
   x->env = tr7_NIL;
}

INLINE tr7_t promise_code(tr7_t p)
{
   return tr7_to_promise(p)->code_or_value;
}

INLINE tr7_t promise_env(tr7_t p)
{
   return tr7_to_promise(p)->env;
}

static tr7_t mk_promise(tr7_scheme_t tsc, int flags, tr7_t code, tr7_t env)
{
   tr7_promise_t x = (tr7_promise_t) get_items(tsc, 3, 0);

   x->head = TR7_HEAD_KIND_PROMISE | flags;
   x->code_or_value = code;
   x->env = env;
   return push_recent_cell(tsc, x);
}

/*
**************************************************************************
*
*/

#define RECORD_COUNT_WIDTH    8
#define typeid(t)             tr7_to_int(t)
#define typelength(t)         (tr7_to_int(t) & ((1 << RECORD_COUNT_WIDTH) - 1))
#define typeindex(t)          (tr7_to_int(t) >> RECORD_COUNT_WIDTH)
#define mk_typeid(idx,len)    (((idx) << RECORD_COUNT_WIDTH) | (len))
#define typeofid(id)          tr7_from_int(id)

#define cellrecordtype(c)     typeofid(tr7_head_uvalue(tr7_cell_head(c)))
#define cellrecordlength(c)   ((int)(tr7_head_uvalue(tr7_cell_head(c)) & ((1 << RECORD_COUNT_WIDTH) - 1)))
#define cellrecorditem(c,i)   (((tr7_record_t)(c))->items[i])
#define recordtype(t)         cellrecordtype(tr7_to_cell(t))
#define recordlength(t)       cellrecordlength(tr7_to_cell(t))
#define recorditem(t,i)       cellrecorditem(tr7_to_cell(t),i)

static tr7_t mk_record(tr7_scheme_t tsc, tr7_t type, tr7_t init)
{
   int i;
   int len;

   len = typelength(type);
   tr7_record_t rec = (tr7_record_t) get_items(tsc, 1 + len, 0);
   if (rec == NULL)
      return tr7_NIL;

   /* Record it as a record so that gc understands it. */
   rec->head = tr7_make_head(typeid(type), TR7_HEAD_KIND_RECORD);
   i = 0;
   while (i < len) {
      if (!tr7_is_pair(init))
         return tr7_NIL;
      rec->items[i++] = tr7_car(init);
      init = tr7_cdr(init);
   }

   return push_recent_cell(tsc, rec);
}

static const char *record_typename(tr7_scheme_t tsc, tr7_t value)
{
   tr7_pair_t it;
   if (tr7_is_record(value)) {
      it = tr7_assq_pair(recordtype(value), tsc->types);
      if (it != NULL)
            return symname(tr7_car(it->cdr));
   }
   return "?";
}

/* implementation of (define-record-type ...) */
static int mk_type(tr7_scheme_t tsc, tr7_t spec)
{
   int rc;            /* return code */
   int cnt;
   int field_count;   /* count of fields */
   int idx, order;
   int memo_recent_count;
   tr7_t tid;
   tr7_t iter;
   tr7_t type_name;   /* name of the type */
   tr7_t constructor; /* constructor spec */
   tr7_t constr_name; /* name of the constructor */
   tr7_t constr_flds; /* head of constructor fields */
   tr7_t pred_name;   /* name of the predicate */
   tr7_t field_descs; /* head of the field descritpions */
   tr7_t type_record; /* the type record */
   tr7_t field_name;  /* name of a field */
   tr7_t access_name; /* accessor name */
   tr7_t modif_name;  /* modifier name */
   tr7_pair_t pairs[3];

   rc = 0;
   memo_recent_count = tsc->recent_count;

   cnt = tr7_get_list_pairs(spec, 3, pairs);
   if (cnt != 3)
      goto end;

   type_name = pairs[0]->car;
   constructor = pairs[1]->car;
   pred_name = pairs[2]->car;
   field_descs = pairs[2]->cdr;

   if (!is_symbol(type_name))
      goto end;
   if (!is_symbol(pred_name))
      goto end;

   if (!tr7_is_pair(constructor))
      goto end;

   constr_name = tr7_car(constructor);
   if (!is_symbol(constr_name))
      goto end;

   constr_flds = tr7_cdr(constructor);

   /* check length */
   field_count = tr7_list_length(field_descs);
   if (field_count < 0)
      goto end;

   /* check that constructor arguments are symbols */
   iter = constr_flds;
   idx = field_count;
   while (idx >= 0 && tr7_is_pair(iter) && is_symbol(tr7_car(iter))) {
      iter = tr7_cdr(iter);
      idx--;
   }
   if (!tr7_is_NIL(iter) || 0 != idx)
      goto end;

   /* create the constructor */
   order = 1 + tr7_list_length(tsc->types);
   tid = typeofid(mk_typeid(order, field_count));       /* tid is the type */
   type_record = cons3(tsc, tid, type_name, constr_flds); /* triplet (tid name fields...) */
   tsc->types = tr7_cons(tsc, type_record, tsc->types);
   tsc->recent_count = memo_recent_count;
   environment_set(tsc, tsc->envir, constr_name, mk_closure(tsc, list2(tsc, constr_name, cons3(tsc, tr7_from_oper(OP_TYPCON), tid, constr_name)), tsc->envir), 1);
   tsc->recent_count = memo_recent_count;
   environment_set(tsc, tsc->envir, pred_name, mk_closure(tsc, list2(tsc, pred_name, cons3(tsc, tr7_from_oper(OP_TYPP), tid, pred_name)), tsc->envir), 1);
   tsc->recent_count = memo_recent_count;

   /* iterate over fields */
   idx = 0;
   iter = constr_flds;
   while (tr7_is_pair(iter)) {
      /* get field name from constructor */
      field_name = tr7_car(iter);
      if (!is_symbol(field_name))
         goto end;

      /* prepare next and check unic field name */
      iter = tr7_cdr(iter);
      if (tr7_memq_pair(field_name, iter) != NULL)
         goto end; /* duplicated field name */

      /* search the field description */
      pairs[0] = tr7_assq_pair(field_name, field_descs);
      if (pairs[0] == NULL)
         goto end;

      cnt = tr7_get_list_pairs(pairs[0]->cdr, 3, pairs);
      if (cnt == 0 || cnt == 3 || !tr7_is_NIL(pairs[cnt - 1]->cdr))
         goto end;
      access_name = pairs[0]->car;
      if (!is_symbol(access_name))
         goto end;

      environment_set(tsc, tsc->envir, access_name, mk_closure(tsc, list2(tsc, access_name, cons4(tsc, tr7_from_oper(OP_TYPACC), tid, tr7_from_int(idx), access_name)), tsc->envir), 1);
      tsc->recent_count = memo_recent_count;

      /* optionaly creates the modifier */
      if (cnt == 2) {
         modif_name = pairs[1]->car;
         if (!is_symbol(modif_name))
            goto end;
         environment_set(tsc, tsc->envir, modif_name, mk_closure(tsc, list2(tsc, modif_name, cons4(tsc, tr7_from_oper(OP_TYPMOD), tid, tr7_from_int(idx), modif_name)), tsc->envir), 1);
         tsc->recent_count = memo_recent_count;
      }
      idx++;
   }
   rc = 1;
end:
   return rc;
}

/*
**************************************************************************
*
*/

#define transform_name(t) symname(tr7_car(tr7_to_transform(t)->literals))

static tr7_t mk_transform(tr7_scheme_t tsc, tr7_t name, tr7_t ellipsis, tr7_t literals, tr7_t rules, tr7_t envir)
{
   tr7_transform_t t;

   /* record the rule */
   t = (tr7_transform_t) get_items(tsc, 5, 0);
   if (t == NULL)
      return tr7_NIL;

   t->head = TR7_HEAD_KIND_TRANSFORM;
   t->ellipsis = tr7_is_FALSE(tr7_memq(ellipsis, literals)) ? ellipsis : tr7_NIL;
   t->literals = tr7_cons(tsc, name, literals);
   t->rules = rules;
   t->env = envir;

   return tr7_from_cell(t);
}

/*
**************************************************************************
*
*/

INLINE int is_immutable(tr7_t t)
{
   return tr7_is_cell(t) && tr7_head_is_immutable(typeflag(t));
}

INLINE void setimmutable(tr7_t t)
{
   if (tr7_is_cell(t))
      typeflag(t) = tr7_head_set_immutable(typeflag(t));
}

/*
**************************************************************************
*
*/

#define cellportof(p) ((p)->_port._port)
#define portof(p)     (tr7_to_port(p)->port)

INLINE int tr7_is_inport(tr7_t p)
{
   return tr7_is_port(p) && portof(p)->kind & port_input;
}

INLINE int tr7_is_outport(tr7_t p)
{
   return tr7_is_port(p) && (portof(p)->kind & port_output);
}

static tr7_t mk_port(tr7_scheme_t tsc, port * p)
{
   tr7_port_t x = (tr7_port_t) get_items(tsc, 2, 1);

   x->head = TR7_HEAD_KIND_PORT;
   x->port = p;
   return push_recent_cell(tsc, x);
}

static void finalize_port(tr7_scheme_t tsc, tr7_cell_t a)
{
   tr7_port_t x = (tr7_port_t)a;

   if ((x->port->kind & port_file) && x->port->rep.stdio.closeit) {
      port_close(tsc, tr7_from_cell(a), port_input | port_output);
   }
   tsc->free(x->port);
}

/*
**************************************************************************
*
*/

/* allocates a memseg of count items */

static struct memseg *alloc_memseg(tr7_scheme_t tsc, size_t count)
{
   struct memseg *ms;
   tr7_cell_t last;
   tr7_cell_t p;
   size_t size;
   size_t nru32;

   /* compute sizes */
   nru32 = (count + 31) >> 5;   /* ((count + 31) / 32) */
   size = sizeof(struct memseg);
   size += nru32 << (2 + 1);    /* 2 * nru32 * sizeof(uint32_t) */
   size += count * sizeof(union tr7_cell);

   /* allocates */
   ms = (struct memseg *) tsc->malloc(size);
   if (ms == 0)
      return 0;

   /* init bit fields */
   ms->count = count;
   ms->frees = p = &ms->items[0];
   last = &p[count];
   ms->marked = (uint32_t *) last--;
   ms->final = &ms->marked[nru32];
   memset(ms->final, 0, nru32 << 2);    /* no given final */

   /* init entries */
   while (p != last)
      p = (p->link = p + 1);
   p->link = NULL;

   /* end */
   return ms;
}

/* allocate new cell segments */
static int alloc_cellseg(tr7_scheme_t tsc, int n)
{
   long i;
   int k;
   struct memseg *ms;

   for (k = 0; k < n; k++) {
      if (tsc->segment_count >= ITEM_NSEGMENT)
         return k;
      ms = alloc_memseg(tsc, ITEM_SEGSIZE);
      if (ms == 0)
         return k;

      i = tsc->segment_count++;
      while (i > 0 && tsc->segments[i - 1] > ms) {
         tsc->segments[i] = tsc->segments[i - 1];
         i = i - 1;
      }
      tsc->segments[i] = ms;
      tsc->free_items += ms->count;
   }
   return n;
}

static tr7_cell_t find_consecutive_items(tr7_scheme_t tsc, int n, int final)
{
   struct memseg *ms;
   tr7_cell_t *px, x, y, z;
   int c;
   int i;

   i = tsc->segment_count;
   while (i > 0) {
      i--;
      ms = tsc->segments[i];
      px = &ms->frees;
      while ((x = *px) != NULL) {
         c = 1;
         y = x;
         while (c < n && y->link == (z = y + 1)) {
            y = z;
            c++;
         }
         if (c >= n) {
            *px = y->link;
            tsc->free_items -= n;
            if (final) {
               i = (int) (x - ms->items);
               ms->final[i >> 5] |= ((uint32_t) 1) << (i & 31);
            }
            return x;
         }
         px = &(x->link);
      }
   }
   return NULL;
}

/*
 * Allocation of n consecutive items in the heap of 'tsc'.
 * Returns a pointer to the first item or NULL on memory depletion.
 * The boolean 'final' tells to set of not the finalize bit for the
 * allocated bloc.
 */
static tr7_cell_t get_items(tr7_scheme_t tsc, int n, int final)
{
   tr7_cell_t x;

   if (tsc->no_memory) {
      return NULL;
   }

   /* Are there any cells available? */
   if (n < tsc->free_items) {
      x = find_consecutive_items(tsc, n, final);
      if (x != NULL) {
         return x;
      }
   }

   /* If not, try gc'ing some */
   gc(tsc);
   x = find_consecutive_items(tsc, n, final);
   if (x != NULL) {
      return x;
   }

   /* If there still aren't, try getting more heap */
   if (!alloc_cellseg(tsc, 1)) {
      tsc->no_memory = 1;
      return NULL;
   }

   x = find_consecutive_items(tsc, n, final);
   if (x != NULL) {
      return x;
   }

   /* If all fail, report failure */
   tsc->no_memory = 1;
   return NULL;
}

/* To retain recent allocs before interpreter knows about them -
   Tehom */

static int contains(tr7_t lst, tr7_t elem)
{
   return tr7eq(lst, elem)
       || (tr7_is_pair(lst) && (contains(tr7_car(lst), elem) || contains(tr7_cdr(lst), elem)));
}

static void pack_recents(tr7_scheme_t tsc)
{
   int i, j;
   tr7_t a, b;

   i = tsc->recent_count;
   while (i) {
      a = tsc->recents[--i];
      j = i;
      while (j) {
         b = tsc->recents[--j];
         if (contains(b, a)) {
            tsc->recents[i] = tsc->recents[--tsc->recent_count];
            break;
         }
         if (contains(a, b)) {
            tsc->recents[j] = a;
            tsc->recents[i] = tsc->recents[--tsc->recent_count];
            break;
         }
      }
   }
}

static tr7_t push_recent_cell(tr7_scheme_t tsc, void *last)
{
   return push_recent_alloc(tsc, tr7_from_cell(last));
}

static tr7_t push_recent_alloc(tr7_scheme_t tsc, tr7_t last)
{
   int i;

   if (!tsc->no_recent) {
      if (tsc->recent_count == NRECENTS)
         pack_recents(tsc);
      i = tsc->recent_count++;
      if (i < NRECENTS)
         tsc->recents[i] = last;
      else {
         fprintf(stderr, "\ntoo much recents: %d\n", tsc->recent_count);
         tr7_pair_t holder;
         tr7_t scdr = tsc->_sink.cdr;
         tsc->_sink.cdr = last;
         holder = (tr7_pair_t) get_items(tsc, 3, 0);
         holder->car = last;
         holder->cdr = tr7_NIL;
         if (tr7_is_NIL(scdr)) {
            tsc->_sink.car = tr7_from_pair(holder);
         }
         else {
            tr7_cdr(scdr) = tr7_from_pair(holder);
         }
         tsc->_sink.cdr = tr7_from_pair(holder);
      }
   }
   return last;
}

static INLINE void ok_to_freely_gc(tr7_scheme_t tsc)
{
   tsc->recent_count = 0;
   tsc->_sink.car = tsc->_sink.cdr = tr7_NIL;
}

/* ========== garbage collector ========== */

static int setmarked(tr7_scheme_t tsc, tr7_cell_t c, int count)
{
   struct memseg *ms;
   int i;
   int j;

   i = tsc->segment_count;
   while (i > 0) {
      ms = tsc->segments[--i];
      if (ms->items <= c && c < &ms->items[ms->count]) {
         i = (int) (c - ms->items);
         if (ms->marked[i >> 5] & (((uint32_t) 1) << (i & 31)))
            return 1;
         j = i + count;
         while (i < j) {        /* TODO: improve me */
            ms->marked[i >> 5] |= ((uint32_t) 1) << (i & 31);
            i++;
         }
         return 0;
      }
   }
   return 0;
}

/*--
 *  We use algorithm E (Knuth, The Art of Computer Programming Vol.1,
 *  sec. 2.3.5), the Schorr-Deutsch-Waite link-inversion algorithm,
 *  for marking.
 *  Note that for cells other than vector, the vector structure is used
 *  to access the items of the cell and flag is used to record where
 *  backchaining is done.
 */
static void mark(tr7_scheme_t tsc, tr7_t o)
{
   tr7_cell_t c;
   tr7_pair_t p;
   tr7_t a;
   tr7_t t;
   tr7_t x;
   int i;

   a = o;
   t = tr7_NIL;

mark_a:
   /* special NIL case */
   if (tr7_is_NIL(a))
      goto mark_next;

   /* inspect what to mark */
   switch (tr7_kind(a)) {
   case TR7_KIND_PAIR:
      goto mark_pair;

   case TR7_KIND_CELL:
      goto mark_cell;

   case TR7_KIND_DOUBLE:
      setmarked(tsc, (tr7_cell_t) tr7_to_double(a), NRITEMTYPE(double));
      goto mark_next;

   case TR7_KIND_SPECIAL:
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
   default:
      break;
   }
   goto mark_next;

mark_pair:
   p = tr7_to_pair(a);
   if (setmarked(tsc, (tr7_cell_t) p, 2))
      goto mark_next;

   /* down car */
   x = p->car;
   p->car = t;
   /* down */
   t = i2tr7(tr72i(a) ^ TR7_MASK_PTR);    /* note that moved car */
   a = x;
   goto mark_a;

mark_cell:
   c = tr7_to_cell(a);
   if (setmarked(tsc, (tr7_cell_t) c, 1))
      goto mark_next;

   switch (tr7_cell_kind(c)) {
   default:
      /* should not happen! */
      /* ns of 0 */
      goto mark_next;

   case TR7_HEAD_KIND_STRING:
   case TR7_HEAD_KIND_SYMBOL:
   case TR7_HEAD_KIND_FOREIGN:
   case TR7_HEAD_KIND_PORT:
      i = 1;
      goto mark_cell_next;

   case TR7_HEAD_KIND_CONTINUATION:
      i = 1;
      goto mark_cell_items;

   case TR7_HEAD_KIND_CLOSURE:
   case TR7_HEAD_KIND_MACRO:
   case TR7_HEAD_KIND_PROMISE:
   case TR7_HEAD_KIND_ENVIRONMENT:
   case TR7_HEAD_KIND_PARAMETER:
      i = 2;
      goto mark_cell_items;

   case TR7_HEAD_KIND_GUARD:
      i = 3;
      goto mark_cell_items;

   case TR7_HEAD_KIND_STACK:
   case TR7_HEAD_KIND_TRANSFORM:
      i = 4;
      goto mark_cell_items;

   case TR7_HEAD_KIND_VECTOR:
      i = cellvectorlength(c);
      goto mark_cell_items;

   case TR7_HEAD_KIND_RECORD:
      i = cellrecordlength(c);
      goto mark_cell_items;
   }

mark_cell_next:
   setmarked(tsc, ((tr7_cell_t) c) + 1, i);
   goto mark_next;

mark_cell_items:
   setmarked(tsc, ((tr7_cell_t) c) + 1, i);
   if (--i > TR7_MAX_HEAD_MARKIDX) {
      /* too much items, be recursive */
      mark(tsc, ((tr7_vector_t)c)->items[i]);
      while (i)
         mark(tsc, ((tr7_vector_t)c)->items[--i]);
      goto mark_next;
   }

   /* backtrack algo E */
   cellflag(c) = tr7_head_markidx_set(cellflag(c), i);
   x = ((tr7_vector_t)c)->items[i];
   ((tr7_vector_t)c)->items[i] = t;
   t = a;
   a = x;
   goto mark_a;

mark_next:                    /* up.  Undo the link switching from steps E4 and E5. */
   if (tr7_is_NIL(t))
      return;

   if (!tr7_is_ptr(t)) {
      /* restore car and down cdr */
      t = i2tr7(tr72i(t) ^ TR7_MASK_PTR); /* remove the mark */
      p = tr7_to_pair(t);
      x = p->car;
      p->car = a;
      a = p->cdr;
      p->cdr = x;
      goto mark_a;
   }

   if (tr7_is_pair(t)) {
      p = tr7_to_pair(t);
      /* restore cdr */
      x = p->cdr;
      p->cdr = a;
      /* up */
      a = t;
      t = x;
      goto mark_next;
   }

   c = tr7_to_cell(t);
   i = tr7_head_markidx_get(cellflag(c));
   x = ((tr7_vector_t)c)->items[i];
   ((tr7_vector_t)c)->items[i] = a;
   if (i > 0) {
      i--;
      cellflag(c) = tr7_head_markidx_set(cellflag(c), i);
      a = ((tr7_vector_t)c)->items[i];
      ((tr7_vector_t)c)->items[i] = x;
      goto mark_a;
   }

   a = t;
   t = x;
   goto mark_next;
}

/* garbage collection. parameter a is marked. */
static void gc(tr7_scheme_t tsc)
{
   struct memseg *ms;
   tr7_cell_t y, *p;
   tr7_cell_t c;
   int i, j, ji, n;
   uint32_t jm;
   size_t nru32;
   long prev;

   if (tsc->gc_verbose) {
      putstr(tsc, "gc...");
   }

   i = tsc->segment_count;
   while (i > 0) {
      ms = tsc->segments[--i];
      nru32 = (ms->count + 31) >> 5;    /* ((count + 31) / 32) */
      memset(ms->marked, 0, nru32 << 2);        /* nothing marked */
   }

   /* mark system globals */
   mark(tsc, tsc->oblist);
   mark(tsc, tsc->global_env);
   mark(tsc, tsc->types);

   /* mark current registers */
   mark(tsc, tsc->args);
   mark(tsc, tsc->envir);
   mark(tsc, tsc->code);
   tsc->dumpsave = tr7_NIL;
   mark(tsc, tsc->dump);
   mark(tsc, tsc->value);
   mark(tsc, tsc->inport);
   mark(tsc, tsc->outport);
   mark(tsc, tsc->errport);
   mark(tsc, tsc->save_inport);
   mark(tsc, tsc->loadport);

   /* Mark recent objects the interpreter doesn't know about yet. */
   for (i = tsc->recent_count ; i ;)
      mark(tsc, tsc->recents[--i]);
   mark(tsc, tsc->_sink.car);
   mark(tsc, tsc->_sink.cdr);
   /* Mark any older stuff above nested C calls */
   mark(tsc, tsc->c_nest);

   /* garbage collect */
   prev = tsc->free_items;
   tsc->free_items = 0;
   /* free-list is kept sorted by address so as to maintain consecutive
      ranges, if possible, for use with vectors. Here we scan the cells
      (which are also kept sorted by address) downwards to build the
      free-list in sorted order.
    */
   i = tsc->segment_count;
   while (i > 0) {
      n = 0;
      ms = tsc->segments[--i];
      p = &ms->frees;
      for (j = 0; j < ms->count; j++) {
         ji = j >> 5;
         jm = ((uint32_t) 1) << (j & 31);
         if (!(ms->marked[ji] & jm)) {
            y = &ms->items[j];
            if (ms->final[ji] & jm) {
               ms->final[ji] &= ~jm;
               /* add cases here for finalizing */
               c = (tr7_cell_t) y;
               switch (tr7_cell_kind(c)) {
               case TR7_HEAD_KIND_STRING:
                  finalize_string(tsc, c);
                  break;
               case TR7_HEAD_KIND_SYMBOL:
                  finalize_symbol(tsc, c);
                  break;
               case TR7_HEAD_KIND_BYTEVECTOR:
                  finalize_bytevector(tsc, c);
                  break;
               case TR7_HEAD_KIND_PORT:
                  finalize_port(tsc, c);
                  break;
               default:
                  break;
               }
            }
            *p = y;
            p = &y->link;
            ++n;
         }
      }
      tsc->free_items += n;
      *p = NULL;
   }

   if (tsc->gc_verbose) {
#if 1
      char msg[80];
      snprintf(msg, sizeof msg, "done: %ld items were recovered (%ld).\n", (tsc->free_items - prev), (long) ((sizeof(union tr7_cell)) * (tsc->free_items - prev))
          );
#else
      char msg[120];
      snprintf(msg, sizeof msg, "done: %ld items were recovered (%ld), %ld free now (%ld/%ld).\n",
               (tsc->free_items - prev),
               (long) ((sizeof(union tr7_cell)) * (tsc->free_items - prev)),
               tsc->free_items, (long) (tsc->free_items * (long) sizeof(union tr7_cell)), (long) (tsc->segment_count * (long) sizeof(union tr7_cell) * ITEM_SEGSIZE)
          );
#endif
      putstr(tsc, msg);
   }
}

/*
**************************************************************************
*
*/
/* ========== atoms implementation  ========== */

static tr7_int_t binary_decode(const char *s)
{
   tr7_int_t x = 0;

   while (*s != 0 && (*s == '1' || *s == '0')) {
      x <<= 1;
      x += *s - '0';
      s++;
   }

   return x;
}

/* make symbol or number atom from string */
static tr7_t mk_atom(tr7_scheme_t tsc, const char *q)
{
   char c;
   const char *p;
   int has_dec_point = 0;
   int has_fp_exp = 0;
   char low[STRBUFFSIZE];

   if (tsc->foldcase)
      q = fold(low, q);
   else
      q = q;

   p = q;
   c = *p++;
   if ((c == '+') || (c == '-')) {
      if (strcmp(p, "nan.0") == 0)
         return mk_double(tsc, NAN);
      if (strcmp(p, "inf.0") == 0)
         return mk_double(tsc, c == '-' ? -INFINITY : INFINITY);
      c = *p++;
      if (c == '.') {
         has_dec_point = 1;
         c = *p++;
      }
      if (!isdigit(c)) {
         return get_symbol(tsc, q, 1);
      }
   }
   else if (c == '.') {
      has_dec_point = 1;
      c = *p++;
      if (!isdigit(c)) {
         return get_symbol(tsc, q, 1);
      }
   }
   else if (!isdigit(c)) {
      return get_symbol(tsc, q, 1);
   }

   for (; (c = *p) != 0; ++p) {
      if (!isdigit(c)) {
         if (c == '.') {
            if (!has_dec_point) {
               has_dec_point = 1;
               continue;
            }
         }
         else if ((c == 'e') || (c == 'E')) {
            if (!has_fp_exp) {
               has_dec_point = 1;       /* decimal point illegal
                                           from now on */
               p++;
               if ((*p == '-') || (*p == '+') || isdigit(*p)) {
                  continue;
               }
            }
         }
         return get_symbol(tsc, q, 1);
      }
   }
   if (has_dec_point) {
      return mk_double(tsc, atof(q));
   }
   return (mk_integer(tsc, atol(q)));
}

/* make constant */
static tr7_t mk_sharp_const(tr7_scheme_t tsc, const char *name)
{
   long x;
   char tmp[STRBUFFSIZE];
   char low[STRBUFFSIZE];

   if (tsc->foldcase)
      name = fold(low, name);

   if (!strcmp(name, "t") || !strcmp(name, "true"))
      return (tr7_TRUE);
   else if (!strcmp(name, "f") || !strcmp(name, "false"))
      return (tr7_FALSE);
   else if (*name == 'o') {     /* #o (octal) */
      snprintf(tmp, STRBUFFSIZE, "0%s", name + 1);
      sscanf(tmp, "%lo", (long unsigned *) &x);
      return (mk_integer(tsc, x));
   }
   else if (*name == 'd') {     /* #d (decimal) */
      sscanf(name + 1, "%ld", (long int *) &x);
      return (mk_integer(tsc, x));
   }
   else if (*name == 'x') {     /* #x (hex) */
      snprintf(tmp, STRBUFFSIZE, "0x%s", name + 1);
      sscanf(tmp, "%lx", (long unsigned *) &x);
      return (mk_integer(tsc, x));
   }
   else if (*name == 'b') {     /* #b (binary) */
      x = binary_decode(name + 1);
      return (mk_integer(tsc, x));
   }
   else if (*name == '\\') {    /* #\w (character) */
      int c = 0;
      if (name[1] == 0)
         return tr7_NIL;
      if (name[2] == 0) {
         c = name[1];
      }
      else if (strcmp(name + 1, "space") == 0) {
         c = ' ';
      }
      else if (strcmp(name + 1, "newline") == 0) {
         c = '\n';
      }
      else if (strcmp(name + 1, "return") == 0) {
         c = '\r';
      }
      else if (strcmp(name + 1, "tab") == 0) {
         c = '\t';
      }
      else if (strcmp(name + 1, "alarm") == 0) {
         c = '\x07';
      }
      else if (strcmp(name + 1, "backspace") == 0) {
         c = '\x08';
      }
      else if (strcmp(name + 1, "delete") == 0) {
         c = '\x7f';
      }
      else if (strcmp(name + 1, "escape") == 0) {
         c = '\x1b';
      }
      else if (strcmp(name + 1, "null") == 0) {
         c = 0;
      }
      else if (name[1] == 'x' && name[2] != 0) {
         int c1 = 0;
         if (sscanf(name + 2, "%x", (unsigned int *) &c1) == 1 && c1 < UCHAR_MAX) {
            c = c1;
         }
         else {
            return tr7_NIL;
         }
      }
      else if (get_control_code(name + 1, &c)) {
         /* nothing */
      }
      else {
         return tr7_NIL;
      }
      return tr7_from_char(c);
   }
   else
      return (tr7_NIL);
}

/*
**************************************************************************
*
*/
/* ========== Routines for Reading ========== */

static int file_push(tr7_scheme_t tsc, const char *fname)
{
   FILE *fin = NULL;

   if (tsc->file_i == MAXFIL - 1)
      return 0;
   fin = fopen(fname, "r");
   if (fin == 0)
      return 0;
   tsc->file_i++;
   tsc->load_stack[tsc->file_i].kind = port_file | port_input;
   tsc->load_stack[tsc->file_i].rep.stdio.file = fin;
   tsc->load_stack[tsc->file_i].rep.stdio.closeit = 1;
   tsc->nesting_stack[tsc->file_i] = 0;
   tsc->foldcase_stack[tsc->file_i] = tsc->foldcase;
   portof(tsc->loadport) = tsc->load_stack + tsc->file_i;

#if SHOW_ERROR_LINE
   tsc->load_stack[tsc->file_i].rep.stdio.curr_line = 0;
   if (fname)
      tsc->load_stack[tsc->file_i].rep.stdio.filename = store_buffer(tsc, fname, strlen(fname), 0);
#endif
   return 1;
}

static void file_pop(tr7_scheme_t tsc)
{
   if (tsc->file_i != 0) {
      tsc->foldcase = tsc->foldcase_stack[tsc->file_i];
      tsc->nesting = tsc->nesting_stack[tsc->file_i];
      port_close(tsc, tsc->loadport, port_input);
      tsc->file_i--;
      portof(tsc->loadport) = tsc->load_stack + tsc->file_i;
   }
}

static int file_interactive(tr7_scheme_t tsc)
{
   return tsc->file_i == 0
       && tsc->load_stack[0].rep.stdio.file == stdin
       && (portof(tsc->inport)->kind & port_file);
}

static port *port_rep_from_filename(tr7_scheme_t tsc, const char *fn, int prop)
{
   FILE *f;
   char *rw;
   port *pt;
   if (prop == (port_input | port_output)) {
      rw = "a+";
   }
   else if (prop == port_output) {
      rw = "w";
   }
   else {
      rw = "r";
   }
   f = fopen(fn, rw);
   if (f == 0) {
      return 0;
   }
   pt = port_rep_from_file(tsc, f, prop);
   pt->rep.stdio.closeit = 1;

#if SHOW_ERROR_LINE
   if (fn)
      pt->rep.stdio.filename = store_buffer(tsc, fn, strlen(fn), 0);

   pt->rep.stdio.curr_line = 0;
#endif
   return pt;
}

static tr7_t port_from_filename(tr7_scheme_t tsc, const char *fn, int prop)
{
   port *pt;
   pt = port_rep_from_filename(tsc, fn, prop);
   if (pt == 0) {
      return tr7_NIL;
   }
   return mk_port(tsc, pt);
}

static port *port_rep_from_file(tr7_scheme_t tsc, FILE * f, int prop)
{
   port *pt;

   pt = (port *) tsc->malloc(sizeof *pt);
   if (pt == NULL) {
      return NULL;
   }
   pt->kind = port_file | prop;
   pt->rep.stdio.file = f;
   pt->rep.stdio.closeit = 0;
   return pt;
}

static tr7_t port_from_file(tr7_scheme_t tsc, FILE * f, int prop)
{
   port *pt;
   pt = port_rep_from_file(tsc, f, prop);
   if (pt == 0) {
      return tr7_NIL;
   }
   return mk_port(tsc, pt);
}

static port *port_rep_from_string(tr7_scheme_t tsc, char *start, char *past_the_end, int prop)
{
   port *pt;
   pt = (port *) tsc->malloc(sizeof(port));
   if (pt == 0) {
      return 0;
   }
   pt->kind = port_string | prop;
   pt->rep.string.start = start;
   pt->rep.string.curr = start;
   pt->rep.string.past_the_end = past_the_end;
   return pt;
}

static tr7_t port_from_string(tr7_scheme_t tsc, char *start, char *past_the_end, int prop)
{
   port *pt;
   pt = port_rep_from_string(tsc, start, past_the_end, prop);
   if (pt == 0) {
      return tr7_NIL;
   }
   return mk_port(tsc, pt);
}

#define BLOCK_SIZE 256

static port *port_rep_from_scratch(tr7_scheme_t tsc)
{
   port *pt;
   char *start;
   pt = (port *) tsc->malloc(sizeof(port));
   if (pt == 0) {
      return 0;
   }
   start = tsc->malloc(BLOCK_SIZE);
   if (start == 0) {
      return 0;
   }
   memset(start, ' ', BLOCK_SIZE - 1);
   start[BLOCK_SIZE - 1] = '\0';
   pt->kind = port_string | port_output | port_srfi6;
   pt->rep.string.start = start;
   pt->rep.string.curr = start;
   pt->rep.string.past_the_end = start + BLOCK_SIZE - 1;
   return pt;
}

static tr7_t port_from_scratch(tr7_scheme_t tsc)
{
   port *pt;
   pt = port_rep_from_scratch(tsc);
   if (pt == 0) {
      return tr7_NIL;
   }
   return mk_port(tsc, pt);
}

static void port_close(tr7_scheme_t tsc, tr7_t p, int flag)
{
   port *pt = portof(p);
   pt->kind &= ~flag;
   if ((pt->kind & (port_input | port_output)) == 0) {
      if (pt->kind & port_file) {

#if SHOW_ERROR_LINE
         /* Cleanup is here so (close-*-port) functions could work too */
         pt->rep.stdio.curr_line = 0;

         if (pt->rep.stdio.filename)
            tsc->free(pt->rep.stdio.filename);
#endif

         fclose(pt->rep.stdio.file);
      }
      pt->kind = port_free;
   }
}

/* get new character from input file */
static int inchar(tr7_scheme_t tsc)
{
   int c;
   port *pt;

   pt = portof(tsc->inport);
   if (pt->kind & port_saw_EOF) {
      return EOF;
   }
   c = basic_inchar(pt);
   if (c == EOF && tr7eq(tsc->inport, tsc->loadport)) {
      /* Instead, set port_saw_EOF */
      pt->kind |= port_saw_EOF;

      /* file_pop(tsc); */
      return EOF;
      /* NOTREACHED */
   }
   return c;
}

static int basic_inchar(port * pt)
{
   if (pt->kind & port_file) {
      return fgetc(pt->rep.stdio.file);
   }
   else {
      if (*pt->rep.string.curr == 0 || pt->rep.string.curr == pt->rep.string.past_the_end) {
         return EOF;
      }
      else {
         return *pt->rep.string.curr++;
      }
   }
}

/* back character to input buffer */
static void backchar(tr7_scheme_t tsc, int c)
{
   port *pt;
   if (c == EOF)
      return;
   pt = portof(tsc->inport);
   if (pt->kind & port_file) {
      ungetc(c, pt->rep.stdio.file);
   }
   else {
      if (pt->rep.string.curr != pt->rep.string.start) {
         --pt->rep.string.curr;
      }
   }
}

static int realloc_port_string(tr7_scheme_t tsc, port * p)
{
   char *start = p->rep.string.start;
   size_t new_size = p->rep.string.past_the_end - start + 1 + BLOCK_SIZE;
   char *str = tsc->malloc(new_size);
   if (str) {
      memset(str, ' ', new_size - 1);
      str[new_size - 1] = '\0';
      strcpy(str, start);
      p->rep.string.start = str;
      p->rep.string.past_the_end = str + new_size - 1;
      p->rep.string.curr -= start - str;
      tsc->free(start);
      return 1;
   }
   else {
      return 0;
   }
}

static void putchars_port(tr7_scheme_t tsc, const char *s, int len, port *pt)
{
   if (pt->kind & port_file) {
      fwrite(s, 1, len, pt->rep.stdio.file);
   }
   else {
      for (; len; len--) {
         if (pt->rep.string.curr != pt->rep.string.past_the_end) {
            *pt->rep.string.curr++ = *s++;
         }
         else if (pt->kind & port_srfi6 && realloc_port_string(tsc, pt)) {
            *pt->rep.string.curr++ = *s++;
         }
      }
   }
}

void putstr(tr7_scheme_t tsc, const char *s)
{
   port *pt = portof(tsc->outport);
   putchars_port(tsc, s, strlen(s), pt);
}

static void putchars(tr7_scheme_t tsc, const char *s, int len)
{
   port *pt = portof(tsc->outport);
   putchars_port(tsc, s, len, pt);
}

void putcharacter(tr7_scheme_t tsc, int c)
{
   char x = (char)c; /* TODO UNICODE */
   port *pt = portof(tsc->outport);
   putchars_port(tsc, &x, 1, pt);
}

/* read string string like expression (")xxx...xxx" or (|)xxx...xxx| */
static int read_str_like_exp(tr7_scheme_t tsc, char term)
{
   char *p = tsc->strbuff;
   int c;
   int c1 = 0;
   enum { st_ok, st_bsl, st_x1, st_x2, st_oct1, st_oct2 } state = st_ok;

   for (;;) {
      c = inchar(tsc);
      if (c == EOF || p >= &tsc->strbuff[sizeof(tsc->strbuff)]) {
         return -1;
      }
      switch (state) {
      case st_ok:
         switch (c) {
         case '\\':
            state = st_bsl;
            break;
         default:
            if (c == term) {
               *p = 0;
               return (int)(p - tsc->strbuff);
            }
            *p++ = c;
            break;
         }
         break;
      case st_bsl:
         switch (c) {
         case '0':
         case '1':
         case '2':
         case '3':
         case '4':
         case '5':
         case '6':
         case '7':
            state = st_oct1;
            c1 = c - '0';
            break;
         case 'x':
         case 'X':
            state = st_x1;
            c1 = 0;
            break;
         case 'n':
            *p++ = '\n';
            state = st_ok;
            break;
         case 't':
            *p++ = '\t';
            state = st_ok;
            break;
         case 'r':
            *p++ = '\r';
            state = st_ok;
            break;
         case '"':
            *p++ = '"';
            state = st_ok;
            break;
         default:
            *p++ = c;
            state = st_ok;
            break;
         }
         break;
      case st_x1:
      case st_x2:
         c = toupper(c);
         if (c >= '0' && c <= 'F') {
            if (c <= '9') {
               c1 = (c1 << 4) + c - '0';
            }
            else {
               c1 = (c1 << 4) + c - 'A' + 10;
            }
            if (state == st_x1) {
               state = st_x2;
            }
            else {
               *p++ = c1;
               state = st_ok;
            }
         }
         else {
            return -1;
         }
         break;
      case st_oct1:
      case st_oct2:
         if (c < '0' || c > '7') {
            *p++ = c1;
            backchar(tsc, c);
            state = st_ok;
         }
         else {
            if (state == st_oct2 && c1 >= 32)
               return -1;

            c1 = (c1 << 3) + (c - '0');

            if (state == st_oct1)
               state = st_oct2;
            else {
               *p++ = c1;
               state = st_ok;
            }
         }
         break;

      }
   }
}

/* read string expression "xxx...xxx" */
static tr7_t readstrexp(tr7_scheme_t tsc)
{
   int len = read_str_like_exp(tsc, '"');
   return len < 0 ? tr7_FALSE : mk_counted_string(tsc, tsc->strbuff, len);
}

static tr7_t read_atom(tr7_scheme_t tsc)
{
   int i = 0, c = inchar(tsc);

   if (c == '|') {
      i = read_str_like_exp(tsc, '|');
      if (i >= 0)
         return get_symbol(tsc, tsc->strbuff, 1);
      tsc->strbuff[0] = 0; /*TODO: <- find a correct error processing */
   }
   else {
      while (i < (int)sizeof(tsc->strbuff) && !is_one_of(DELIMITERS, c)) {
         tsc->strbuff[i++] = c;
         c = inchar(tsc);
      }
      backchar(tsc, c);
      tsc->strbuff[i] = 0;
   }

   return mk_atom(tsc, tsc->strbuff);
}

static tr7_t read_sharp_const(tr7_scheme_t tsc)
{
   int i = 0, c = inchar(tsc);

   while (i < (int)sizeof(tsc->strbuff) && !is_one_of(DELIMITERS, c)) {
      tsc->strbuff[i++] = c;
      c = inchar(tsc);
   }

   if (tsc->strbuff[0] == '\\' && i == 1)
      tsc->strbuff[i++] = c;
   else
      backchar(tsc, c);
   tsc->strbuff[i] = 0;

   return mk_sharp_const(tsc, tsc->strbuff);
}

/* skip white characters */
static INLINE int skipspace(tr7_scheme_t tsc)
{
   int c = 0, curr_line = 0;

   do {
      c = inchar(tsc);
#if SHOW_ERROR_LINE
      if (c == '\n')
         curr_line++;
#endif
   } while (isspace(c));

/* record it */
#if SHOW_ERROR_LINE
   if (tsc->load_stack[tsc->file_i].kind & port_file)
      tsc->load_stack[tsc->file_i].rep.stdio.curr_line += curr_line;
#endif

   if (c != EOF) {
      backchar(tsc, c);
      return 1;
   }
   else {
      return EOF;
   }
}

/*
 * read started (#!) directives
 * return either '\n' or EOF depending on end condition
 */
static int skip_directive(tr7_scheme_t tsc)
{
   int c;

   static const char nfc[] = "no-fold-case";
   static const char *directives[] = { nfc, &nfc[3] };
#define NDIRECTIVES ((int)(sizeof directives / sizeof *directives))
   int idirs[NDIRECTIVES] = { 0, 0 };
   int i, rdirs = NDIRECTIVES;
   c = inchar(tsc);
   while (rdirs && !isspace(c) && c != '\n' && c != EOF) {
      for (i = 0 ; i < NDIRECTIVES ; i++)
         if (idirs[i] >= 0) {
            if (c == directives[i][idirs[i]])
               idirs[i]++;
            else {
               idirs[i] = -1;
               rdirs--;
            }
         }
      c = inchar(tsc);
   }
   if (rdirs == 1 && (isspace(c) || c == '\n' || c == EOF)) {
      for (i = 0 ; i < NDIRECTIVES && idirs[i] < 0 ; i++);
      if (0 == directives[i][idirs[i]])
         tsc->foldcase = i; /* simple choice at the moment: fold-case or not */
   }
#undef NDIRECTIVES

   while (c != '\n' && c != EOF)
      c = inchar(tsc);
#if SHOW_ERROR_LINE
   if (c == '\n' && tsc->load_stack[tsc->file_i].kind & port_file)
      tsc->load_stack[tsc->file_i].rep.stdio.curr_line++;
#endif

   return c;
}

/*
 * read/skip started (#|) nestable block of comments #|...|#
 * return either '#' or EOF depending on end condition
 */
static int skip_block_comment(tr7_scheme_t tsc)
{
   int c, state = 0, nest = 1;
   for(;;) {
      c = inchar(tsc);
      if (c == EOF)
         return c;
      if (c == '|') {
         if (state != '#')
            state = c;
         else {
            nest++;
            state = 0;
         }
      }
      else if (c == '#') {
         if (state != '|')
            state = c;
         else {
            if (0 == --nest)
               return c;
            state = 0;
         }
      }
      else {
         state = 0;
#if SHOW_ERROR_LINE
         if (c == '\n' && tsc->load_stack[tsc->file_i].kind & port_file)
            tsc->load_stack[tsc->file_i].rep.stdio.curr_line++;
#endif
      }
   }
}

/* get token */
static int token(tr7_scheme_t tsc)
{
   int c;
   c = skipspace(tsc);
   if (c == EOF)
      return TOK_EOF;
   c = inchar(tsc);
   switch (c) {
   case EOF:
      return TOK_EOF;
   case '(':
      return TOK_LPAREN;
   case ')':
      return TOK_RPAREN;
   case '.':
      c = inchar(tsc);
      if (is_one_of(" \n\t", c))
         return TOK_DOT;
      backchar(tsc, c);
      backchar(tsc, '.');
      return TOK_ATOM;
   case '\'':
      return TOK_QUOTE;
   case ';':
      while ((c = inchar(tsc)) != '\n' && c != EOF);

#if SHOW_ERROR_LINE
      if (c == '\n' && tsc->load_stack[tsc->file_i].kind & port_file)
         tsc->load_stack[tsc->file_i].rep.stdio.curr_line++;
#endif
      return c == EOF ? TOK_EOF : token(tsc);
   case '"':
      return TOK_DQUOTE;
   case BACKQUOTE:
      return TOK_BQUOTE;
   case ',':
      if ((c = inchar(tsc)) == '@')
         return TOK_ATMARK;
      backchar(tsc, c);
      return TOK_COMMA;
   case '#':
      c = inchar(tsc);
      if (c == '(')
         return TOK_VEC;
      if (c == 'u') {
         c = inchar(tsc);
         if (c == '8') {
            c = inchar(tsc);
            if (c == '(')
               return TOK_VEC_U8;
            backchar(tsc, c);
            c = '8';
         }
         backchar(tsc, c);
         backchar(tsc, 'u');
         return TOK_SHARP;
      }
      if (c == '|') {
         c = skip_block_comment(tsc);
         return c == EOF ? TOK_EOF : token(tsc);
      }
      if (c == '!') {
         c = skip_directive(tsc);
         return c == EOF ? TOK_EOF : token(tsc);
      }
      backchar(tsc, c);
      if (is_one_of(" tfodxb\\", c))
         return TOK_SHARP_CONST;
      return TOK_SHARP;
   default:
      backchar(tsc, c);
      return TOK_ATOM;
   }
}

/*
**************************************************************************
*
*/
/* ========== Routines for Printing ========== */
#define   ok_abbrev(x)   (tr7_is_pair(x) && tr7_is_NIL(tr7_cdr(x)))

static void printslashstring(tr7_scheme_t tsc, char *p, int len)
{
   int i;
   unsigned char *s = (unsigned char *) p;
   putcharacter(tsc, '"');
   for (i = 0; i < len; i++) {
      if (*s == 0xff || *s == '"' || *s < ' ' || *s == '\\') {
         putcharacter(tsc, '\\');
         switch (*s) {
         case '"':
            putcharacter(tsc, '"');
            break;
         case '\n':
            putcharacter(tsc, 'n');
            break;
         case '\t':
            putcharacter(tsc, 't');
            break;
         case '\r':
            putcharacter(tsc, 'r');
            break;
         case '\\':
            putcharacter(tsc, '\\');
            break;
         default:{
               int d = *s / 16;
               putcharacter(tsc, 'x');
               if (d < 10) {
                  putcharacter(tsc, d + '0');
               }
               else {
                  putcharacter(tsc, d - 10 + 'A');
               }
               d = *s % 16;
               if (d < 10) {
                  putcharacter(tsc, d + '0');
               }
               else {
                  putcharacter(tsc, d - 10 + 'A');
               }
            }
         }
      }
      else {
         putcharacter(tsc, *s);
      }
      s++;
   }
   putcharacter(tsc, '"');
}


/* Uses internal buffer unless string tr7_t is already available */
static void atom2str(tr7_scheme_t tsc, tr7_t l, int f, char **pp, int *plen)
{
   char *p;

   if (tr7_is_NIL(l)) {
      p = "()";
   }
   else if (tr7_is_TRUE(l)) {
      p = "#t";
   }
   else if (tr7_is_FALSE(l)) {
      p = "#f";
   }
   else if (tr7_is_EOF(l)) {
      p = "#<EOF>";
   }
   else if (tr7_is_port(l)) {
      p = "#<PORT>";
   }
   else if (tr7_is_number(l)) {
      p = tsc->strbuff;
      if (f <= 1 || f == 10) {  /* f is the base for numbers if > 1 */
         num n = nvalue(l);
         if (n.is_fixnum) {
            snprintf(p, STRBUFFSIZE, "%ld", n.value.ivalue);
         }
         else if (isnan(n.value.rvalue)) {
            p = "+nan.0";
         }
         else if (!isfinite(n.value.rvalue)) {
            snprintf(p, STRBUFFSIZE, "%cinf.0", n.value.rvalue < 0 ? '-' : '+');
         }
         else {
            snprintf(p, STRBUFFSIZE, "%.10g", n.value.rvalue);
            /* r5rs says there must be a '.' (unless 'e'?) */
            f = strcspn(p, ".e");
            if (p[f] == 0) {
               p[f] = '.';      /* not found, so add '.0' at the end */
               p[f + 1] = '0';
               p[f + 2] = 0;
            }
         }
      }
      else {
         tr7_int_t v = ivalue(l);
         if (f == 16) {
            if (v >= 0)
               snprintf(p, STRBUFFSIZE, "%llx", (long long)v);
            else
               snprintf(p, STRBUFFSIZE, "-%llx", (long long)-v);
         }
         else if (f == 8) {
            if (v >= 0)
               snprintf(p, STRBUFFSIZE, "%llo", (long long)v);
            else
               snprintf(p, STRBUFFSIZE, "-%llo", (long long)-v);
         }
         else if (f == 2) {
            tr7_uint_t b = (tr7_uint_t)((v < 0) ? -v : v);
            p = &p[STRBUFFSIZE - 1];
            *p = 0;
            do {
               *--p = (b & 1) ? '1' : '0';
               b >>= 1;
            } while (b != 0);
            if (v < 0)
               *--p = '-';
         }
      }
   }
   else if (tr7_is_string(l)) {
      if (!f) {
         p = strvalue(l);
      }
      else {                    /* Hack, uses the fact that printing is needed */
         *pp = tsc->strbuff;
         *plen = 0;
         printslashstring(tsc, strvalue(l), strlength(l));
         return;
      }
   }
   else if (tr7_is_char(l)) {
      int c = (int)tr7_to_char(l);
      p = tsc->strbuff;
      if (!f) {
         p[0] = c;
         p[1] = 0;
      }
      else {
         switch (c) {
         case ' ':
            p = "#\\space";
            break;
         case '\n':
            p = "#\\newline";
            break;
         case '\r':
            p = "#\\return";
            break;
         case '\t':
            p = "#\\tab";
            break;
         case '\x07':
            p = "#\\alarm";
            break;
         case '\x08':
            p = "#\\backspace";
            break;
         case '\x7f':
            p = "#\\delete";
            break;
         case '\x1b':
            p = "#\\escape";
            break;
         case 0:
            p = "#\\null";
            break;
         default:
            if (is_control_code(c))
               get_control_name(p, STRBUFFSIZE, c);
            else
               snprintf(p, STRBUFFSIZE, "#\\%c", c);
            break;
         }
      }
   }
   else if (is_symbol(l)) {
      p = symname(l);
   }
   else if (tr7_is_oper(l)) {
      p = tsc->strbuff;
      snprintf(p, STRBUFFSIZE, "#<%s PROCEDURE %ld>", opername(l), (long)
tr7_to_oper(l));
   }
   else if (tr7_is_keyword(l)) {
      p = tsc->strbuff;
      snprintf(p, STRBUFFSIZE, "#<%s KEYWORD %d>", keywordname(l), (int) tr7_to_keyword(l));
   }
   else if (tr7_is_macro(l)) {
      p = "#<MACRO>";
   }
   else if (tr7_is_closure(l)) {
      p = "#<CLOSURE>";
   }
   else if (tr7_is_promise(l)) {
      p = "#<PROMISE>";
   }
   else if (tr7_is_ff(l)) {
      p = tsc->strbuff;
      snprintf(p, STRBUFFSIZE, "#<FOREIGN PROCEDURE %ld>", 0L /* TODO: it was
tr7_to_oper(l) */ );
   }
   else if (tr7_is_continuation(l)) {
      p = "#<CONTINUATION>";
   }
   else if (tr7_is_record(l)) {
      p = tsc->strbuff;
      snprintf(p, STRBUFFSIZE, "#<RECORD %s>", record_typename(tsc, l));
   }
   else if (tr7_is_transform(l)) {
      p = tsc->strbuff;
      snprintf(p, STRBUFFSIZE, "#<SYNTAX %s>", transform_name(l));
   }
   else if (tr7_is_parameter(l)) {
      p = "#<PARAMETER>";
   }
   else {
      p = "#<ERROR>";
   }
   *pp = p;
   *plen = strlen(p);
}

/* print atoms */
static void print_item(tr7_scheme_t tsc, tr7_t item)
{
#define STACKSIZE 8
   tr7_t stack[STACKSIZE];
   tr7_uint_t idx, idxs[STACKSIZE], len;
   int top;
   int latom;
   char *satom;

   top = -1;
   for (;;) {
      /* loop print item */
      for (;;) {
         if (tr7_is_vector(item)) {
            if (!vectorlength(item)) {
               putstr(tsc, "#()");
               break;
            }
            else if (top == STACKSIZE - 1) {
               print_item(tsc, item);
               break;
            }
            else {
               putstr(tsc, "#(");
               idxs[++top] = 1;
               stack[top] = item;
               item = vector_elem(item, 0);
            }
         }
         else if (tr7_is_bytevector(item)) {
            char strbuf[5];
            tr7_buffer_t buf = tr7_to_bytevector(item);
            len = tr7_buffer_length(buf);
            putstr(tsc, "#u8(");
            strbuf[0] = ' ';
            for (idx = 0 ; idx < len ; idx++) {
               sprintf(&strbuf[1], "%d", (int)(unsigned char)(buf->value[idx]));
               putstr(tsc, &strbuf[!idx]);
            }
            putstr(tsc, ")");
            break;
         }
         else if (tr7_is_environment(item)) {
            putstr(tsc, "#<ENVIRONMENT>");
            break;
         }
#if DUMP_CLOSURE
         else if (tr7_is_closure(item)) {
            putstr(tsc, "#<CLOSURE ");
            print_item(tsc, tr7_to_closure(item)->code);
            putstr(tsc, ">");
            break;
         }
#endif
         else if (!tr7_is_pair(item)) {
            atom2str(tsc, item, tsc->print_flag, &satom, &latom);
            putchars(tsc, satom, latom);
            break;
         }
         else if (tr7eq(tr7_car(item), tsc->QUOTE)
                  && ok_abbrev(tr7_cdr(item))) {
            putstr(tsc, "'");
            item = tr7_cadr(item);
         }
         else if (tr7eq(tr7_car(item), tsc->QQUOTE)
                  && ok_abbrev(tr7_cdr(item))) {
            putstr(tsc, "`");
            item = tr7_cadr(item);
         }
         else if (tr7eq(tr7_car(item), tsc->UNQUOTE)
                  && ok_abbrev(tr7_cdr(item))) {
            putstr(tsc, ",");
            item = tr7_cadr(item);
         }
         else if (tr7eq(tr7_car(item), tsc->UNQUOTESP)
                  && ok_abbrev(tr7_cdr(item))) {
            putstr(tsc, ",@");
            item = tr7_cadr(item);
         }
         else {
            if (top == STACKSIZE - 1) {
               print_item(tsc, item);
               break;
            }
            else {
               putstr(tsc, "(");
               idxs[++top] = 0;
               stack[top] = tr7_cdr(item);
               item = tr7_car(item);
            }
         }
      }

      /* loop search next item */
      for (;;) {
         if (top < 0)
            return;
         idx = idxs[top];
         item = stack[top];
         if (idx) {
            if (idx >= vectorlength(item)) {
               putstr(tsc, ")");
               top--;
            }
            else {
               idxs[top] = idx + 1;
               putstr(tsc, " ");
               item = vector_elem(item, idx);
               break;
            }
         }
         else {
            if (tr7_is_NIL(item)) {
               putstr(tsc, ")");
               top--;
            }
            else if (tr7_is_pair(item)) {
               stack[top] = tr7_cdr(item);
               putstr(tsc, " ");
               item = tr7_car(item);
               break;
            }
            else {
               putstr(tsc, " . ");
               stack[top] = tr7_NIL;
               break;
            }
         }
      }
   }
#undef STACKSIZE
}

/*
**************************************************************************
*
*/
/* ========== Routines for Evaluation Cycle ========== */

static tr7_t list_star(tr7_scheme_t tsc, tr7_t d)
{
   tr7_t p, q;
   if (tr7_is_NIL(tr7_cdr(d))) {
      return tr7_car(d);
   }
   p = tr7_cons(tsc, tr7_car(d), tr7_cdr(d));
   q = p;
   while (!tr7_is_NIL(tr7_cdr(tr7_cdr(p)))) {
      d = tr7_cons(tsc, tr7_car(p), tr7_cdr(p));
      if (!tr7_is_NIL(tr7_cdr(tr7_cdr(p)))) {
         p = tr7_cdr(d);
      }
   }
   tr7_cdr(p) = tr7_car(tr7_cdr(p));
   return q;
}

/* reverse list -- produce new list */
static tr7_t reverse(tr7_scheme_t tsc, tr7_t a)
{
   tr7_t p = tr7_NIL;

   for (; tr7_is_pair(a); a = tr7_cdr(a)) {
      p = tr7_cons(tsc, tr7_car(a), p);
   }
   return (p);
}

/* append list -- produce new list (in reverse order) */
static tr7_t revappend(tr7_scheme_t tsc, tr7_t a, tr7_t b)
{
   tr7_t result = a;
   tr7_t p = b;

   while (tr7_is_pair(p)) {
      result = tr7_cons(tsc, tr7_car(p), result);
      p = tr7_cdr(p);
   }

   if (tr7_is_NIL(p)) {
      return result;
   }

   return tr7_FALSE;            /* signal an error */
}

/* equivalence of atoms */
int tr7_eq(tr7_t a, tr7_t b)
{
   return tr7eq(a, b);
}

int tr7_eqv(tr7_t a, tr7_t b)
{
   if (tr7eq(a, b))
      return 1; /* symbols, integers, specials, identity */

   return tr7_eq_num(a, b); /* TODO: avoid equality if inexacts */
}

/* protection against infinite equality search */
struct eqguard { tr7_t a, b; struct eqguard *prv; };
static int equal_unchecked(tr7_t a, tr7_t b, struct eqguard *prv);

/* compares 2 lists for equality */
static int listequal_checked(tr7_t a, tr7_t b, struct eqguard *prv)
{
   int i = 0;
   tr7_t slowa, fasta;
   tr7_t slowb, fastb;

   slowa = fasta = a;
   slowb = fastb = b;
   for (;;) {
      if (!equal_unchecked(tr7_car(fasta), tr7_car(fastb), prv))
         return 0;
      fasta = tr7_cdr(fasta);
      fastb = tr7_cdr(fastb);
      if (tr7_is_NIL(fasta))
         return tr7_is_NIL(fastb);
      if (!tr7_is_pair(fasta))
         return tr7_equal(fasta, fastb);
      if (!tr7_is_pair(fastb))
         return 0;
      i = i ^ 1;
      if ((i & 1) == 0) {
         slowa = tr7_cdr(slowa);
         slowb = tr7_cdr(slowb);
         if (tr7eq(fasta, slowa))
            i |= 2;
         if (tr7eq(fastb, slowb))
            i |= 4;
         if (i == 8 + 4 + 2)
            return 1;
         if (i == 4 + 2) {
            i = 8;
            slowa = fasta;
            slowb = fastb;
         }
      }
   }
}

/* compares 2 cells for equality */
static int cellequal_checked(tr7_t a, tr7_t b, struct eqguard *prv)
{
   tr7_cell_t cella, cellb;
   tr7_head_t heada, headb;
   tr7_uint_t length;
   tr7_t *itemsa, *itemsb;

   /* CAUTION: next is optimized!!! be aware!!! */
   cella = tr7_to_cell(a);
   cellb = tr7_to_cell(b);
   heada = tr7_cell_head(cella);
   headb = tr7_cell_head(cellb);

   if (tr7_head_kind(heada ^ headb) == 0)
      switch (tr7_head_kind(heada)) {
      case TR7_HEAD_KIND_STRING:
      case TR7_HEAD_KIND_BYTEVECTOR:
         length = tr7_head_uvalue(heada);
         return length == tr7_head_uvalue(headb)
            && !memcmp(((tr7_buffer_t)cella)->value, ((tr7_buffer_t)cellb)->value, length);
      case TR7_HEAD_KIND_RECORD:
         length = tr7_head_uvalue(heada);
         if (length != tr7_head_uvalue(headb))
            return 0;
         length &= ((1 << RECORD_COUNT_WIDTH) - 1);
         goto itemseq;
      case TR7_HEAD_KIND_VECTOR:
         length = tr7_head_uvalue(heada);
         if (length != tr7_head_uvalue(headb))
            return 0;
itemseq:
         itemsa = (tr7_t*)cella;
         itemsb = (tr7_t*)cellb;
         while (length) {
            if (!equal_unchecked(*++itemsa, *++itemsb, prv))
               return 0;
            length--;
         }
         return 1;
      }

   return 0;
}

/* unchecked recursive equality */
static int equal_unchecked(tr7_t a, tr7_t b, struct eqguard *prv)
{
   struct eqguard guard;

   /* check pure equality */
   if (tr7eq(a, b))
      return 1; /* symbols, integers, specials, identity */

   /* init the guard */
   if ((intptr_t)a < (intptr_t)b) {
      guard.a = a;
      guard.b = b;
   } else {
      guard.a = b;
      guard.b = a;
   }
   guard.prv = prv;
   while (prv != NULL) {
      if (prv->a == guard.a && prv->b == guard.b)
         return 1; /* equals? yes, doesn't avoid to fail later */
      prv = prv->prv;
   }

   /* recurse safely (if needed) now */
   if (tr7_is_pair(guard.a))
      return tr7_is_pair(guard.b) && listequal_checked(guard.a, guard.b, &guard);

   if (tr7_is_cell(guard.a))
      return tr7_is_cell(guard.b) && cellequal_checked(guard.a, guard.b, &guard);

   return tr7_eq_num(guard.a, guard.b); /* TODO: what about inexacts? */
}

int tr7_equal(tr7_t a, tr7_t b)
{
   return equal_unchecked(a, b, NULL);
}

/* true or false value macro */
/* () is #t in R5RS */
#define is_as_false(p)      tr7_is_FALSE(p)
#define is_as_true(p)       (!tr7_is_FALSE(p))

/* ========== Environment implementation  ========== */

/*
 * In this implementation, each frame of the environment may be
 * a hash table: a vector of alists hashed by variable name.
 * In practice, we use a vector only for the initial frame;
 * subsequent frames are too small and transient for the lookup
 * speed to out-weigh the cost of making a new vector.
 */

static int environment_get(tr7_t env, tr7_t symbol, tr7_t * value)
{
   tr7_t y;
   int location;

   while (!tr7_is_NIL(env)) {
      y = tr7_to_environment(env)->upper;
      if (tr7_is_vector(y)) {
         location = hash_fn(symname(symbol)) % vectorlength(y);
         y = vector_elem(y, location);
      }
      while (!tr7_is_NIL(y)) {
         if (tr7eq(tr7_caar(y), symbol)) {
            *value = tr7_cdar(y);
            return 1;
         }
         y = tr7_cdr(y);
      }
      env = tr7_to_environment(env)->lower;
   }
   return 0;
}

static int environment_set(tr7_scheme_t tsc, tr7_t env, tr7_t symbol, tr7_t value, int create)
{
   tr7_t h, y;
   int location = 0;

   while (!tr7_is_NIL(env)) {
      y = tr7_to_environment(env)->upper;
      if (tr7_is_vector(y)) {
         location = hash_fn(symname(symbol)) % vectorlength(y);
         y = vector_elem(y, location);
      }
      h = y;
      while (!tr7_is_NIL(y)) {
         if (tr7eq(tr7_caar(y), symbol)) {
            tr7_cdar(y) = value;
            return 1;
         }
         y = tr7_cdr(y);
      }
      if (create) {
         h = tr7_cons(tsc, tr7_cons(tsc, symbol, value), h);
         y = tr7_to_environment(env)->upper;
         if (tr7_is_vector(y)) {
            set_vector_elem(y, location, h);
         }
         else {
            tr7_to_environment(env)->upper = h;
         }
         return 1;
      }
      env = tr7_to_environment(env)->lower;
   }
   return 0;
}

/* ========== Evaluation Cycle: handling bindings ========== */

static void new_frame_in_env(tr7_scheme_t tsc)
{
   tsc->envir = mk_environment(tsc, tsc->envir);
}

static INLINE void new_slot_in_env(tr7_scheme_t tsc, tr7_t variable, tr7_t value)
{
   environment_set(tsc, tsc->envir, variable, value, 1);
}

static int is_binding_spec_ok(tr7_t binding, int values)
{
   tr7_t x, y;

   if (!tr7_is_pair(binding))
      return 0;

   x = tr7_car(binding);
   while (tr7_is_pair(x)) {
      y = tr7_car(x);
      if (!tr7_is_pair(y) || !tr7_is_pair(tr7_cdr(y)) || !tr7_is_NIL(tr7_cddr(y)))
         return 1;
      y = tr7_car(y);
      if (!values) {
         if (!is_symbol(y))
            return 0;
      }
      else {
         if (!tr7_is_pair(y))
            return 0;
         do {
            if (!is_symbol(tr7_car(y)))
               return 0;
            y = tr7_cdr(y);
         } while (tr7_is_pair(y));
         if (!tr7_is_NIL(y))
            return 0;
      }
      x = tr7_cdr(x);
   }
   if (!tr7_is_NIL(x))
      return 0;

   return 1;
}

static void predeclare_binding_rec(tr7_scheme_t tsc, tr7_t binding, tr7_t env)
{
   tr7_t y = binding;
   while (tr7_is_pair(y)) {
      environment_set(tsc, env, tr7_caar(y), tr7_FALSE, 1);
      y = tr7_cdr(y);
   }
}

enum bind_list_status {
   BIND_LIST_OK,
   BIND_LIST_MORE,
   BIND_LIST_MISS,
   BIND_LIST_BAD
};

static enum bind_list_status bind_list(tr7_scheme_t tsc, tr7_t names, tr7_t values)
{
   while (tr7_is_pair(names)) {
      if (!tr7_is_pair(values))
         return BIND_LIST_MISS;
      new_slot_in_env(tsc, tr7_car(names), tr7_car(values));
      names = tr7_cdr(names);
      values = tr7_cdr(values);
   }
   if (is_symbol(names))
      new_slot_in_env(tsc, names, values);
   else if (!tr7_is_NIL(names)) /* || !tr7_is_NIL(values)) */
      return BIND_LIST_BAD;
   else if (!tr7_is_NIL(values))
      return BIND_LIST_MORE;
   return BIND_LIST_OK;
}

static void bind_letitem(tr7_scheme_t tsc, tr7_t def, tr7_t value)
{
   tr7_t item = tr7_car(def);
   if (tr7_is_pair(item))
      bind_list(tsc, item, value);
   else
      new_slot_in_env(tsc, item, value);
}

/* ========== Evaluation Cycle: handling tarnsformers ========== */

static int declare_transform(tr7_scheme_t tsc, tr7_t envir, tr7_t trfspec)
{
   tr7_t name;
   tr7_t ellipsis;
   tr7_t literals;
   tr7_t rules;
   tr7_t x, y;

   /* get the name */
   if (!tr7_is_pair(trfspec))
      goto error;
   name = tr7_car(trfspec);
   if (!is_symbol(name))
      goto error;

   /* enter the syntax-rules */
   trfspec = tr7_cdr(trfspec);
   if (!tr7_is_pair(trfspec))
      goto error;
   rules = tr7_car(trfspec);
   trfspec = tr7_cdr(trfspec);
   if (!tr7_is_NIL(trfspec) || !tr7_is_pair(rules))
      goto error;
   x = tr7_car(rules);
   if (!is_symbol(x) || strcmp(symname(x), "syntax-rules"))     /* TODO: adjust/optimize */
      goto error;

   /* get the ellipsis and the literals */
   rules = tr7_cdr(rules);
   if (!tr7_is_pair(rules))
      goto error;
   ellipsis = tr7_car(rules);
   if (!is_symbol(ellipsis)) {
      literals = ellipsis;
      ellipsis = tsc->ELLIPSIS;
   }
   else {
      rules = tr7_cdr(rules);
      if (!tr7_is_pair(rules))
         goto error;
      literals = tr7_car(rules);
   }

   /* check the literals */
   x = literals;
   while (tr7_is_pair(x)) {
      if (!is_symbol(tr7_car(x)))
         goto error;
      x = tr7_cdr(x);
   }
   if (!tr7_is_NIL(x))
      goto error;

   /* get the rules */
   rules = tr7_cdr(rules);
   if (tr7_is_NIL(rules))
      goto error;

   /* check the rules */
   x = rules;
   while (tr7_is_pair(x)) {
      y = tr7_car(x);
      if (!tr7_is_pair(y) || !tr7_is_pair(tr7_car(y)))
         goto error;
      if (!tr7eq(tr7_caar(y), name))
         goto error;
      y = tr7_cdr(y);
      if (!tr7_is_pair(y))
         goto error;
      y = tr7_cdr(y);
      if (!tr7_is_NIL(y))
         goto error;
      x = tr7_cdr(x);
   }
   if (!tr7_is_NIL(x))
      goto error;

   /* record the rule */
   y = mk_transform(tsc, name, ellipsis, literals, rules, tsc->envir);
   if (!tr7_is_NIL(y))
      return environment_set(tsc, envir, name, y, 1);

 error:
   return 0;
}




















struct trf {
   tr7_scheme_t tsc;            /* the main scheme */
   tr7_t ellipsis;              /* given ellipsis */
   tr7_t underscore;            /* given underscore */
   tr7_t literals;              /* given literals */
   tr7_t envir;                 /* saved environment */
   tr7_t nonlitval;             /*  */
   tr7_t locals;                /* local bindings */
   int capture;                 /* capture the matching variables */
   int depth;                   /* depth of indexes */
   int indexes[8];              /* indexes */
};

#if 0
static int true_matching_transform(struct trf *trf, tr7_t pattern, tr7_t scan);
static int matching_transform(struct trf *trf, tr7_t pattern, tr7_t scan)
{
   int r;
   r = true_matching_transform(trf, pattern, scan);
      putstr(trf->tsc, "\n---------------------   matching\n");
      putstr(trf->tsc, "      matching code:    ");
      print_item(trf->tsc, scan);
      putstr(trf->tsc, "\n");
      putstr(trf->tsc, "      matching pattern: ");
      print_item(trf->tsc, pattern);
      putstr(trf->tsc, "\n");
      putstr(trf->tsc, r ? "      YES\n" : "      NO\n");
return r;
}
static int true_matching_transform(struct trf *trf, tr7_t pattern, tr7_t scan)
#else
static int matching_transform(struct trf *trf, tr7_t pattern, tr7_t scan)
#endif
{
   int capture, depth, found;
   tr7_t x, y, i, pat, match;

   /* match symbol */
   if (is_symbol(pattern)) {
      /* literal ? */
      match = tr7_memq(pattern, trf->literals); /* search in literals */
      if (!tr7_is_FALSE(match)) /* if found, is a literal */
         return tr7eq(pattern, scan);   /* TODO conformity */

      /* matches if it where the question */
      if (!trf->capture)
         return 1;

      /* don't capture underscore */
      if (tr7eq(pattern, trf->underscore))
         return 1;

      /* get the capture data */
      match = tr7_assq(pattern, trf->nonlitval);
      if (tr7_is_FALSE(match)) {
         /* not found, add it */
         match = list2(trf->tsc, pattern, tr7_from_int(trf->depth));
         trf->nonlitval = tr7_cons(trf->tsc, match, trf->nonlitval);
      }
      x = tr7_cdr(match); /* skip recorded depth */

      /* capture the value */
      depth = 0;
      while (depth + 1 < trf->depth) {
         i = tr7_from_int(trf->indexes[depth++]);
         y = tr7_assq(tr7_cdr(x), i);
         if (tr7_is_FALSE(y)) {
            y = list1(trf->tsc, i);
            tr7_cdr(x) = tr7_cons(trf->tsc, y, tr7_cdr(x));
         }
         x = y;
      }
      /* append at end */
      while(!tr7_is_NIL(tr7_cdr(x)))
         x = tr7_cdr(x);
      tr7_cdr(x) = list1(trf->tsc, scan);
      return 1;
   }

   /* match list */
   if (tr7_is_pair(pattern)) {
      do {
         /* get the pattern head */
         pat = tr7_car(pattern);
         pattern = tr7_cdr(pattern);
         /* check if ellipsis follows */
         if (!tr7_is_pair(pattern) || !tr7eq(tr7_car(pattern), trf->ellipsis) || tr7_is_NIL(trf->ellipsis)) {
            /* no ellipsis, check if pair matching */
            if (!tr7_is_pair(scan) || !matching_transform(trf, pat, tr7_car(scan)))
               return 0;
            scan = tr7_cdr(scan);
         } else {
            /* check depth */
            depth = trf->depth++;
            if (depth >= (int)(sizeof trf->indexes / sizeof *trf->indexes))
               return 0;
            /* ellipsis... advance pattern */
            pattern = tr7_cdr(pattern);
            /* match longuest prefix, without capturing */
            capture = trf->capture;
            trf->capture = 0;
            i = y = scan;
            found = matching_transform(trf, pattern, i);
            while (tr7_is_pair(i) && matching_transform(trf, pat, tr7_car(i))) {
               i = tr7_cdr(i);
               if (matching_transform(trf, pattern, i)) {
                  found = 1;
                  scan = i;
               }
            }
            if (!found)
               return 0;
            if (capture) {
               /* capturing... */
               trf->capture = 1;
               trf->indexes[depth] = 0;
               i = y;
               while (!tr7eq(i, scan)) {
                  matching_transform(trf, pat, tr7_car(i));
                  i = tr7_cdr(i);
                  trf->indexes[depth]++;
               }
            }
            trf->depth--;
         }
      } while (tr7_is_pair(pattern));
      return matching_transform(trf, pattern, scan);
   }

   /* match vector */
   /* TODO */

   /* match others */
#if 0
      putstr(trf->tsc, "      EQV{ ");
      print_item(trf->tsc, pattern);
      putstr(trf->tsc, " }{ ");
      print_item(trf->tsc, scan);
      putstr(trf->tsc, tr7_equal(pattern, scan) ? " } = yes\n" : " } = NO\n");
#endif
   return tr7_equal(pattern, scan);
}

#if 0
static tr7_t true_apply_transform(struct trf *trf, tr7_t template);
static tr7_t apply_transform(struct trf *trf, tr7_t template)
{
   tr7_t r;
   r = true_apply_transform(trf, template);
      putstr(trf->tsc, "\n---------------------   transform\n");
      putstr(trf->tsc, "      from: ");
      print_item(trf->tsc, template);
      putstr(trf->tsc, "\n");
      putstr(trf->tsc, "      to:   ");
      print_item(trf->tsc, r);
      putstr(trf->tsc, "\n");
      putstr(trf->tsc, trf->capture ? "      CAPTURE\n" : "      STOPPED\n");
return r;
}
static tr7_t true_apply_transform(struct trf *trf, tr7_t template)
#else
static tr7_t apply_transform(struct trf *trf, tr7_t template)
#endif
{
   int d, j, dlow, dupp, depth, hascap;
   tr7_t match, x, y, t, head, tail;

   /* transform symbols */
   if (is_symbol(template)) {
      /* literal ? */
      match = tr7_memq(template, trf->literals); /* search in literals */
      if (!tr7_is_FALSE(match))
         return template; /* yes -> the literal */

      /* captured item? */
      match = tr7_assq(template, trf->nonlitval);
      if (tr7_is_FALSE(match)) {
         /* value of the environement of transform ? */
         if (environment_get(trf->envir, template, &x))
            return x; /* yes -> its value */
         /* no, a local binding */
         match = tr7_assq(template, trf->locals);
         if (tr7_is_FALSE(match)) {
            /* create a local symbol for the given name */
            x = mk_symbol(trf->tsc, symvalue(template), 1);
            match = tr7_cons(trf->tsc, template, x);
            trf->locals = tr7_cons(trf->tsc, match, trf->locals);
         }
         return tr7_cdr(match);
      }

      /* the captured item */
      x = tr7_cdr(match);
      depth = tr7_to_int(tr7_car(x));
      x = tr7_cdr(x);
      d = 0;
      while (d + 1 < depth) {
         if (d >= trf->depth)
            return tr7_NIL;
         j = trf->indexes[d++];
         y = tr7_assq(tr7_from_int(j), x);
         if (tr7_is_FALSE(y))
            return tr7_NIL;
         x = tr7_cdr(y);
      }
      j = depth ? trf->indexes[d] : 0;
      while (j && tr7_is_pair(x)) {
         x = tr7_cdr(x);
         j--;
      }
      if (!tr7_is_pair(x))
         return tr7_NIL;
      trf->capture = 1;
      return tr7_car(x);
   }

   /* transform list */
   if (tr7_is_pair(template)) {
      /* special case of an ellipsis at start */
      t = tr7_car(template);
      template = tr7_cdr(template);
      if (tr7eq(t, trf->ellipsis) && !tr7_is_NIL(t)) {
         return tr7_is_pair(template) ? tr7_car(template) : template;
      }
      /* make a list */
      dlow = trf->depth;
      head = tail = tr7_NIL;
      for (;;) {
         /* yes, how many ellipsis ? */
         dupp = dlow;
         while (tr7_is_pair(template) && (x = tr7_car(template), !tr7_is_NIL(x)) && tr7eq(x, trf->ellipsis)) {
            dupp++;
            template = tr7_cdr(template);
         }
         /* followed by ellipsis ? */
         if (dlow == dupp) {
            /* no, not followed by ellipsis */
            x = apply_transform(trf, t);
            y = tr7_cons(trf->tsc, x, tr7_NIL);
            if (tr7_is_NIL(tail))
               head = y;
            else
               tr7_cdr(tail) = y;
            tail = y;
         }
         else {
            /* init */
            trf->depth = dupp--;
            for (d = dlow ; d <= dupp ; d++)
               trf->indexes[d] = 0;
            hascap = 0;
            /* loop */
            for (;;) {
               /* get a template instance */
               trf->capture = 0;
               x = apply_transform(trf, t);
               if (trf->capture) {
                  /* got one, record it */
                  y = tr7_cons(trf->tsc, x, tr7_NIL);
                  if (tr7_is_NIL(tail))
                     head = y;
                  else
                     tr7_cdr(tail) = y;
                  tail = y;
                  hascap = 1;
                  /* next */
                  trf->indexes[dupp]++;
               }
               else {
                  /* got none, continue next depths */
                  d = dupp;
                  while (d >= dlow && trf->indexes[d] == 0)
                     d--;
                  if (d <= dlow)
                     break; /* next, continue */
                  trf->indexes[d] = 0;
                  trf->indexes[d - 1]++;
               }
            }
            trf->capture = hascap;

            /* terminate */
            trf->depth = dlow;
         }
         if (!tr7_is_pair(template))
            break;
         t = tr7_car(template);
         template = tr7_cdr(template);
      }
      if (!tr7_is_NIL(template)) {
         x = apply_transform(trf, template);
         if (tr7_is_NIL(tail))
            head = x;
         else
            tr7_cdr(tail) = x;
      }
      return head;
   }

   /* transform vector */
   /* TODO */

   /* transform others */
   return template;
}

#if 0
static tr7_t true_eval_transform(tr7_scheme_t tsc, tr7_t transform, tr7_t code);
static tr7_t eval_transform(tr7_scheme_t tsc, tr7_t transform, tr7_t code)
{
   tr7_t r;
   int opf = tsc->print_flag;
   tsc->print_flag = 1;
   r = true_eval_transform(tsc, transform, code);
   tsc->print_flag = opf;
   return r;
}
static tr7_t true_eval_transform(tr7_scheme_t tsc, tr7_t transform, tr7_t code)
#else
static tr7_t eval_transform(tr7_scheme_t tsc, tr7_t transform, tr7_t code)
#endif
{
   tr7_transform_t t;
   tr7_t pattern, rules, scanned, template, result;
   struct trf trf;

   /* retrieve the rules */
   t = tr7_to_transform(transform);
   trf.tsc = tsc;
   trf.ellipsis = t->ellipsis;
   trf.underscore = tsc->UNDERSCORE;
   trf.literals = t->literals;
   trf.envir = t->env;
   rules = t->rules;
   scanned = tr7_cdr(code);
   while (!tr7_is_NIL(rules)) {
      /* inspect the rule */
      pattern = tr7_caar(rules);
      /* skip heads */
#define DEBUG_SYNTAX 0
#if DEBUG_SYNTAX
      putstr(tsc, "\nmatching\n");
      putstr(tsc, "      syntax match code:    ");
      print_item(tsc, code);
      putstr(tsc, "\n");
      putstr(tsc, "      syntax match pattern: ");
      print_item(tsc, pattern);
      putstr(tsc, "\n");
#endif
      pattern = tr7_cdr(pattern);
      /* init match */
      trf.nonlitval = tr7_NIL;
      trf.locals = tr7_NIL;
      trf.capture = 0;
      trf.depth = 0;
      if (matching_transform(&trf, pattern, scanned)) {
#if DEBUG_SYNTAX
         putstr(tsc, "      MATCHES\n");
#endif
         trf.capture = 1;
         trf.depth = 0;
         matching_transform(&trf, pattern, scanned);
#if DEBUG_SYNTAX
         putstr(tsc, "\n      CAPTURES: ");
         print_item(tsc, trf.nonlitval);
         putstr(tsc, "\n\n");
#endif
         template = tr7_cadar(rules);
#if DEBUG_SYNTAX
         putstr(tsc, "      transform from ");
         print_item(tsc, template);
         putstr(tsc, "\n");
#endif
         result = apply_transform(&trf, template);
#if DEBUG_SYNTAX
         putstr(tsc, "      transform to ");
         print_item(tsc, result);
         putstr(tsc, "\n\n");
#endif
         return result;
      }
#if DEBUG_SYNTAX
      putstr(tsc, "      NO MATCH\n");
#endif
      /* no match try next */
      rules = tr7_cdr(rules);
   }
   return tr7_NIL;
}
#undef DEBUG_SYNTAX










































/* ========== Evaluation Cycle: handlign exceptions ========== */

#define guard_code(g) (tr7_to_guard(g)->code)
#define guard_env(g)  (tr7_to_guard(g)->env)

static tr7_t s_get_guard(tr7_scheme_t tsc, tr7_t dump)
{
   tr7_cell_t x;

   /* skip stack until guard */
   while (!tr7_is_NIL(dump)) {

      x = tr7_to_cell(dump);
      if (tr7_cell_is_stack(x)) {
         dump = tr7_cell_to_stack(x)->dump;
      }
      else if (tr7_is_NIL(tr7_cell_to_guard(x)->code)) {
         /* re-guard */
         dump = tr7_cell_to_guard(x)->env;
      }
      else {
         return dump;
      }
   }
   return tr7_NIL;
}

static void s_guard(tr7_scheme_t tsc, tr7_t code)
{
   tr7_guard_t g;

   g = (tr7_guard_t) get_items(tsc, 4, 0);
   g->head = TR7_HEAD_KIND_GUARD;
   g->dump = tsc->dump;
   g->code = code;
   g->env = tsc->envir;
   tsc->dump = tr7_from_guard(g);
}

static void s_reguard(tr7_scheme_t tsc, tr7_t guard)
{
   tr7_guard_t g, y;
   tr7_t re;

   g = (tr7_guard_t) get_items(tsc, 4, 0);
   g->head = TR7_HEAD_KIND_GUARD;

   /* what was the guard of previous */
   y = tr7_to_guard(guard);
   re = s_get_guard(tsc, y->dump);

   g->dump = tsc->dump;
   g->code = tr7_NIL;
   if (tr7_is_NIL(re)) {
      g->env = tr7_NIL;
   }
   else {
      g->env = tr7_to_guard(re)->dump;
   }
   tsc->dump = tr7_from_guard(g);
}

/* ========== Evaluation Cycle: handling errors ========== */

enum {
   Cycle_Goto,
   Cycle_Return,
   Cycle_Error,
   Cycle_Exit
};

static int Error_1(tr7_scheme_t tsc, const char *s, tr7_t a)
{
   const char *str = s;
   tr7_t x, t;
#if USE_ERROR_HOOK
   tr7_t y;
#endif

#if SHOW_ERROR_LINE
   char sbuf[STRBUFFSIZE];

   /* make sure error is not in REPL */
   if (tsc->load_stack[tsc->file_i].kind & port_file && tsc->load_stack[tsc->file_i].rep.stdio.file != stdin) {
      int ln = tsc->load_stack[tsc->file_i].rep.stdio.curr_line;
      const char *fname = tsc->load_stack[tsc->file_i].rep.stdio.filename;

      /* should never happen */
      if (!fname)
         fname = "<unknown>";

      /* we started from 0 */
      ln++;
      snprintf(sbuf, STRBUFFSIZE, "(%s : %i) %s", fname, ln, s);

      str = (const char *) sbuf;
   }
#endif
   t = mk_string(tsc, str);

#if USE_ERROR_HOOK
   if (environment_get(tsc->envir, tsc->ERROR_HOOK, &x)) {
      y = tr7_NIL;
      if (!tr7_is_NIL(a)) {
         y = tr7_cons(tsc, list2(tsc, tsc->QUOTE, a), y);
      }
      tsc->code = cons3(tsc, x, t, y);
      tsc->op = (int) OP_EVAL;
      return Cycle_Error;
   }
#endif

   x = tr7_NIL;
   if (!tr7_is_NIL(a)) {
      x = tr7_cons(tsc, a, x);
   }
   tsc->args = tr7_cons(tsc, t, x);
   tsc->op = (int) OP_ERR0;
   return Cycle_Error;
}

static int Error_0(tr7_scheme_t tsc, const char *s)
{
   return Error_1(tsc, s, tr7_NIL);
}

/* ========== Evaluation Cycle: handling stack ========== */

static int s_goto(tr7_scheme_t tsc, int op)
{
   tsc->op = op;
   return Cycle_Goto;
}

static int s_return(tr7_scheme_t tsc)
{
   tr7_cell_t x;
   tr7_t d;
   tr7_stack_t s;

   d = tsc->dump;

 again:
   /* should stop */
   if (tr7_is_NIL(d))
      return Cycle_Exit;

   /* skip guards */
   x = tr7_to_cell(d);
   if (tr7_cell_is_guard(x)) {
      d = tr7_cell_to_guard(x)->dump;
      goto again;
   }

   /* return in fact */
   s = tr7_cell_to_stack(x);
   tsc->op = tr7_head_value(s->head);
   tsc->args = s->args;
   tsc->envir = s->env;
   tsc->code = s->code;
   tsc->dump = s->dump;

   /* save the stack for fast reuse */
   s->dump = tsc->dumpsave;
   tsc->dumpsave = d;

   return Cycle_Return;         /* should not stop */
}

static int s_return_single(tr7_scheme_t tsc, tr7_t a)
{
   tsc->value = a;
   tsc->isvalues = 0;
   return s_return(tsc);
}

static int s_return_void(tr7_scheme_t tsc)
{
   tsc->value = tr7_VOID;
   tsc->isvalues = 0;
   return s_return(tsc);
}

static int s_return_values(tr7_scheme_t tsc, tr7_t a)
{
   tsc->value = a;
   tsc->isvalues = 1;
   return s_return(tsc);
}

static int s_retbool(tr7_scheme_t tsc, int value)
{
   return s_return_single(tsc, value ? tr7_TRUE : tr7_FALSE);
}

static void s_push(tr7_scheme_t tsc, enum scheme_opcodes op, tr7_t args, tr7_t code, tr7_t env)
{
   tr7_stack_t s;
   tr7_t d;

   d = tsc->dumpsave;
   if (!tr7_is_NIL(d)) {
      s = tr7_to_stack(d);
      tsc->dumpsave = s->dump;
   }
   else {
      s = (tr7_stack_t) get_items(tsc, 5, 0);
      if (s == NULL) {
         fprintf(stderr, "stack overflow!\n");
         exit(1); /* TODO: quiece gently */
      }
      d = tr7_from_stack(s);
   }
   s->head = tr7_make_head(op, TR7_HEAD_KIND_STACK);
   s->dump = tsc->dump;
   s->args = args;
   s->code = code;
   s->env = env;
   tsc->dump = d;
}

static void s_save(tr7_scheme_t tsc, enum scheme_opcodes op, tr7_t args, tr7_t code)
{
   s_push(tsc,op,args,code,tsc->envir);
}

/* ========== Evaluation Cycle ========== */

static int opexe_load(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   switch (op) {
   case OP_LOAD:               /* load */
      if (!file_push(tsc, strvalue(tr7_car(tsc->args))))
         return Error_1(tsc, "unable to open", tr7_car(tsc->args));
      if (!tr7_is_NIL(tr7_cdr(tsc->args)))
         tsc->envir = tr7_cadr(tsc->args); /* TODO: else (interaction-environment) */
      tsc->args = mk_integer(tsc, tsc->file_i);
      return s_goto(tsc, OP_T0LVL);

#if USE_DL
   case OP_LOADEXT:            /* load-extension */
      if (!dl_load_ext(tsc, strvalue(tr7_car(tsc->args))))
         return Error_1(tsc, "unable to load extension", tr7_car(tsc->args));
      return s_return_void(tsc);
#endif

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_0(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t x, y, z, zz;

   switch (op) {
   case OP_T0LVL:              /* top level */
      /* If we reached the end of file, this loop is done. */
      if (portof(tsc->loadport)->kind & port_saw_EOF) {
         if (tsc->file_i == 0) {
            tsc->args = tr7_NIL;
            return s_goto(tsc, OP_QUIT);
         }
         else {
            file_pop(tsc);
            return s_return(tsc);
         }
         /* NOTREACHED */
      }

      /* If interactive, be nice to user. */
      if (file_interactive(tsc)) {
         tsc->envir = tsc->global_env;
         tsc->dump = tr7_NIL;
         tsc->dumpsave = tr7_NIL;
         putstr(tsc, "\n");
         putstr(tsc, prompt);
      }

      /* Set up another iteration of REPL */
      tsc->nesting = 0;
      tsc->save_inport = tsc->inport;
      tsc->inport = tsc->loadport;
      s_save(tsc, OP_T0LVL, tr7_NIL, tr7_NIL);
      s_save(tsc, OP_VALUEPRINT, tr7_NIL, tr7_NIL);
      s_save(tsc, OP_T1LVL, tr7_NIL, tr7_NIL);
      return s_goto(tsc, OP_READ_INTERNAL);

   case OP_T1LVL:              /* top level */
      tsc->code = tsc->value;
      tsc->inport = tsc->save_inport;
      return s_goto(tsc, OP_EVAL);

   case OP_READ_INTERNAL:      /* internal read */
      tsc->tok = token(tsc);
      if (tsc->tok == TOK_EOF) {
         return s_return_single(tsc, tr7_EOF);
      }
      return s_goto(tsc, OP_RDSEXPR);

   case OP_VALUEPRINT:         /* print evaluation result */
      /* OP_VALUEPRINT is always pushed, because when changing from
         non-interactive to interactive mode, it needs to be
         already on the stack */
      if (tsc->tracing) {
         putstr(tsc, "\nGives: ");
      }
      if (file_interactive(tsc)) {
         tsc->print_flag = 1;
         print_item(tsc, tsc->value);
      }
      return s_return(tsc);

   case OP_EVAL:               /* main part of evaluation */
#if USE_TRACING
      if (tsc->tracing) {
         putstr(tsc, "\nEval: ");
         print_item(tsc, tsc->code);
      }
#endif
      x = tsc->code;
      if (!tr7_is_pair(x)) {
         if (!is_symbol(x)) {
            return s_return_single(tsc, x);
         }
         /* symbol */
         if (environment_get(tsc->envir, x, &y)) {
            return s_return_single(tsc, y);
         }
         return Error_1(tsc, "eval: unbound variable:", x);
      }
      /* pair */
      x = tr7_car(x);
      if (!(is_symbol(x) && environment_get(tsc->envir, x, &y))) {
         s_save(tsc, OP_E0ARGS, tr7_NIL, tsc->code);
         tsc->code = x;
         return s_goto(tsc, OP_EVAL);
      }
      tsc->value = y;
      tsc->args = tr7_NIL;
      /* fallthrough */
      return s_goto(tsc, OP_E0ARGS);

   case OP_E0ARGS:             /* eval arguments */
      x = tsc->value;
      if (tr7_is_keyword(x)) {
         tsc->code = tr7_cdr(tsc->code);
         return s_goto(tsc, tr7_to_keyword(tsc->value));
      }
      if (tr7_is_transform(x)) {    /* syntax rule */
         y = eval_transform(tsc, x, tsc->code);
         if (tr7_is_NIL(y))
            return Error_1(tsc, "unmatched syntax:", tsc->code);
         tsc->code = y;
         return s_goto(tsc, OP_EVAL);
      }
      if (tr7_is_macro(x)) {        /* macro expansion */
         s_save(tsc, OP_DOMACRO, tr7_NIL, tr7_NIL);
         tsc->args = tr7_cons(tsc, tsc->code, tr7_NIL);
         tsc->code = x;
         return s_goto(tsc, OP_APPLY);
      }
      tsc->code = tr7_cdr(tsc->code);
      /* fallthrough */
      return s_goto(tsc, OP_E1ARGS);

   case OP_E1ARGS:             /* eval arguments */
      tsc->args = tr7_cons(tsc, tsc->value, tsc->args);
      if (tr7_is_pair(tsc->code)) {  /* continue */
         s_save(tsc, OP_E1ARGS, tsc->args, tr7_cdr(tsc->code));
         tsc->code = tr7_car(tsc->code);
         tsc->args = tr7_NIL;
         return s_goto(tsc, OP_EVAL);
      }
      else if (!tr7_is_NIL(tsc->code)) {
         s_save(tsc, OP_E2ARGS, tsc->args, tr7_cdr(tsc->code));
         tsc->args = tr7_NIL;
         return s_goto(tsc, OP_EVAL);
      }
      tsc->value = tr7_NIL;
      /* fallthrough */
      return s_goto(tsc, OP_E2ARGS);

   case OP_E2ARGS:             /* eval arguments, end */
      x = reverse_in_place(tsc->value, tsc->args);
      tsc->code = tr7_car(x);
      tsc->args = tr7_cdr(x);
      /* fallthrough */

   case OP_APPLY:              /* apply 'code' to 'args' */
#if USE_TRACING
      if (tsc->tracing) {
         tsc->print_flag = 1;
         putstr(tsc, "\nApply to: ");
         print_item(tsc, tsc->args);
      }
#endif
      if (tr7_is_oper(tsc->code)) {
         return s_goto(tsc, tr7_to_oper(tsc->code)); /* PROCEDURE */
      }
      else if (tr7_is_ff(tsc->code)) {
         /* Keep nested calls from GC'ing the arglist */
         push_recent_alloc(tsc, tsc->args);
         x = tr7_to_ff(tsc->code)->ff(tsc, tsc->args);
         return s_return_single(tsc, x);
      }
      else if (tr7_is_closure(tsc->code) || tr7_is_macro(tsc->code)) {    /* CLOSURE */
         /* make environment */
         tsc->envir = tr7_to_closure(tsc->code)->env;
         new_frame_in_env(tsc);
         z = tr7_to_closure(tsc->code)->code;
         x = tr7_car(z);
         switch (bind_list(tsc, x, tsc->args)) {
         case BIND_LIST_OK:
            break;
         case BIND_LIST_MORE:
            /* return Error_0(tsc,"too many arguments"); */
            break;
         case BIND_LIST_MISS:
            return Error_0(tsc, "not enough arguments");
         case BIND_LIST_BAD:
            return Error_1(tsc, "bad parameter list: ", x);
         }
         tsc->code = tr7_cdr(z);
         tsc->args = tr7_NIL;
         return s_goto(tsc, OP_BEGIN);
      }
      else if (tr7_is_continuation(tsc->code)) {     /* CONTINUATION */
         tsc->dump = tr7_to_continuation(tsc->code)->dump;
         return s_return_single(tsc, !tr7_is_NIL(tsc->args) ? tr7_car(tsc->args) : tr7_NIL);
      }
      else if (tr7_is_parameter(tsc->code)) {    /* PARAMETER */
         x = tsc->args;
         if (tr7_is_NIL(x))
            return s_return_single(tsc, tr7_to_parameter(tsc->code)->value);
         if (!tr7_is_pair(x) || !tr7_is_NIL(tr7_cdr(x)))
            return Error_0(tsc, "wrong parameter argument");
         zz = tr7_to_parameter(tsc->code)->converter;
         if (tr7_is_NIL(zz)) {
            tr7_to_parameter(tsc->code)->value = tr7_car(x);
            return s_return_single(tsc, tr7_car(x));
         }
         s_save(tsc, OP_PARAMCVT, tsc->code, tr7_NIL);
         tsc->code = zz;
         return s_goto(tsc,OP_APPLY);
      }
      else {
         return Error_0(tsc, "illegal function");
      }

#if USE_TRACING
   case OP_TRACING:{
         int tr = tsc->tracing;
         tsc->tracing = ivalue(tr7_car(tsc->args));
         return s_return_single(tsc, mk_integer(tsc, tr));
      }
#endif

   case OP_DOMACRO:            /* do macro */
      tsc->code = tsc->value;
      return s_goto(tsc, OP_EVAL);

   case OP_LAMBDA:             /* lambda */
      /* If the hook is defined, apply it to tsc->code, otherwise
         set tsc->value fall thru */
      if (environment_get(tsc->envir, tsc->COMPILE_HOOK, &x)) {
         s_save(tsc, OP_LAMBDA1, tsc->args, tsc->code);
         tsc->args = tr7_cons(tsc, tsc->code, tr7_NIL);
         tsc->code = x;
         return s_goto(tsc, OP_APPLY);
      }
      tsc->value = tsc->code;
      /* fall through */

   case OP_LAMBDA1:
      return s_return_single(tsc, mk_closure(tsc, tsc->value, tsc->envir));

   case OP_MKCLOSURE:          /* make-closure */
      x = tr7_car(tsc->args);
      if (tr7eq(tr7_car(x), tsc->LAMBDA)) {
         x = tr7_cdr(x);
      }
      if (tr7_is_NIL(tr7_cdr(tsc->args))) {
         y = tsc->envir;
      }
      else {
         y = tr7_cadr(tsc->args);
      }
      return s_return_single(tsc, mk_closure(tsc, x, y));

   case OP_QUOTE:              /* quote */
      return s_return_single(tsc, tr7_car(tsc->code));

   case OP_DEF0:               /* define */
      if (is_immutable(tr7_car(tsc->code)))
         return Error_1(tsc, "define: unable to alter immutable", tr7_car(tsc->code));

      x = tr7_car(tsc->code);
      if (tr7_is_pair(x)) {
         tsc->code = cons3(tsc, tsc->LAMBDA, tr7_cdr(x), tr7_cdr(tsc->code));
         x = tr7_car(x);
      }
      else {
         tsc->code = tr7_cadr(tsc->code);
      }
      if (!is_symbol(x)) {
         return Error_0(tsc, "variable is not a symbol");
      }
      s_save(tsc, OP_DEF1, tr7_NIL, x);
      return s_goto(tsc, OP_EVAL);

   case OP_DEF1:               /* define */
      environment_set(tsc, tsc->envir, tsc->code, tsc->value, 1);
      return s_return_single(tsc, tsc->code);


   case OP_DEFP:               /* defined? */
      x = tsc->envir;
      if (!tr7_is_NIL(tr7_cdr(tsc->args))) {
         x = tr7_cadr(tsc->args);
      }
      return s_retbool(tsc, environment_get(x, tr7_car(tsc->args), &y));

   case OP_GUARD:
      x = tsc->code;
      if (!tr7_is_pair(x) || !tr7_is_pair(tr7_cdr(x))
         || !tr7_is_pair(tr7_car(x)) || !is_symbol(tr7_caar(x))
         || !tr7_is_pair(tr7_cdar(x)))
         return Error_1(tsc, "invalid guard:", x);
      s_guard(tsc, tr7_car(x));
      tsc->code = tr7_cadr(x);
      return s_goto(tsc, OP_EVAL);

   case OP_RAISE:
   case OP_RAISECON:
      z = tsc->args;
      z = tr7_car(z);
      tsc->value = z;
      /* fallthrough */

   case OP_RERAISE:
      y = s_get_guard(tsc, tsc->dump);
      if (tr7_is_NIL(y)) {
         /* return Error_1(tsc, "unguarded raise:", tsc->value); */
         return s_return(tsc);
      }
      tsc->envir = mk_environment(tsc, guard_env(y));
      x = guard_code(y);
      new_slot_in_env(tsc, tr7_car(x), tsc->value);
      x = tr7_cdr(x);
      s_reguard(tsc, y);
      if (op != OP_RAISECON)
         s_save(tsc, OP_RERAISE, tr7_NIL, tr7_NIL);
      s_save(tsc, OP_COND1, tsc->value, x);
      tsc->code = tr7_caar(x);
      return s_goto(tsc, OP_EVAL);


   case OP_SET0:               /* set! */
      if (is_immutable(tr7_car(tsc->code)))
         return Error_1(tsc, "set!: unable to alter immutable variable", tr7_car(tsc->code));
      s_save(tsc, OP_SET1, tr7_NIL, tr7_car(tsc->code));
      tsc->code = tr7_cadr(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_SET1:               /* set! */
      if (environment_set(tsc, tsc->envir, tsc->code, tsc->value, 0)) {
         return s_return(tsc);
      }
      else {
         return Error_1(tsc, "set!: unbound variable:", tsc->code);
      }

   case OP_BEGIN:              /* begin */
oper_begin:
      if (!tr7_is_pair(tsc->code)) {
         return s_return_single(tsc, tsc->code);
      }
      if (!tr7_is_NIL(tr7_cdr(tsc->code))) {
         s_save(tsc, OP_BEGIN, tr7_NIL, tr7_cdr(tsc->code));
      }
      tsc->code = tr7_car(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_IF0:                /* if */
      if (!tr7_is_pair(tsc->code))
         return Error_0(tsc, "if: without <test>");
      x = tr7_cdr(tsc->code);
      if (tr7_is_NIL(x))
         return Error_0(tsc, "if: without <consequent>");
      s_save(tsc, OP_IF1, tr7_NIL, x);
      tsc->code = tr7_car(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_IF1:                /* if */
      if (is_as_true(tsc->value))
         tsc->code = tr7_car(tsc->code);
      else {
         x = tr7_cdr(tsc->code);
         if (tr7_is_NIL(x))
            return s_return_single(tsc, tr7_FALSE);
         tsc->code = tr7_cadr(tsc->code);
      }
      return s_goto(tsc, OP_EVAL);

   case OP_WHEN0:              /* when */
      if (!tr7_is_pair(tsc->code))
         return Error_0(tsc, "when: without <test>");
      x = tr7_cdr(tsc->code);
      if (tr7_is_NIL(x))
         return Error_0(tsc, "when: without <consequent>");
      s_save(tsc, OP_WHEN1, tr7_NIL, x);
      tsc->code = tr7_car(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_WHEN1:              /* when */
      if (is_as_true(tsc->value))
         goto oper_begin;
      return s_return(tsc);

   case OP_UNLESS0:            /* unless */
      if (!tr7_is_pair(tsc->code))
         return Error_0(tsc, "unless: without <test>");
      x = tr7_cdr(tsc->code);
      if (tr7_is_NIL(x))
         return Error_0(tsc, "unless: without <consequent>");
      s_save(tsc, OP_UNLESS1, tr7_NIL, x);
      tsc->code = tr7_car(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_UNLESS1:            /* unless */
      if (!is_as_true(tsc->value))
         goto oper_begin;
      return s_return(tsc);

   case OP_LET0:               /* let */
   case OP_LET0REC:            /* letrec */
   case OP_LET0VAL:            /* let-values */
      z = mk_environment(tsc, tsc->envir);
      x = tsc->code;
      if (op == OP_LET0 && is_symbol(tr7_car(x))) {
         /* named let, section 4.2.4 */
         s_push(tsc, OP_LET3, tr7_NIL, x, z);
         x = tr7_cdr(x);
      }
      else {
         s_push(tsc, OP_LET2, tr7_NIL, x, z);
      }
      if (!is_binding_spec_ok(x, op == OP_LET0VAL)) {
         return Error_1(tsc, "Bad syntax of binding:", tsc->code);
      }
      x = tr7_car(x);
      if (op == OP_LET0REC) {
         tsc->envir = z;
         predeclare_binding_rec(tsc, x, z);
      }
      tsc->code = x;
      tsc->args = tr7_NIL;
      goto let_start;

   case OP_LET1:               /* let (calculate parameters) */
      tsc->args = tr7_cons(tsc, tsc->value, tsc->args);
let_start:
      x = tsc->code;
      if (tr7_is_pair(x)) {         /* continue */
         s_save(tsc, OP_LET1, tsc->args, tr7_cdr(x));
         tsc->code = tr7_cadar(x);
         tsc->args = tr7_NIL;
         return s_goto(tsc, OP_EVAL);
      }
      /* return the lst of computed values */
      y = reverse_in_place(tr7_NIL, tsc->args);
      return s_return_single(tsc, y);

   case OP_LET2:
      /* declare values */
      y = tsc->value;
      x = tr7_car(tsc->code);
      while (!tr7_is_NIL(y)) {
         bind_letitem(tsc, tr7_car(x), tr7_car(y));
         x = tr7_cdr(x);
         y = tr7_cdr(y);
      }
      tsc->code = tr7_cdr(tsc->code);
      tsc->args = tr7_NIL;
      return s_goto(tsc, OP_BEGIN);

   case OP_LET3:
      /* named let, section 4.2.4 */
      z = tr7_NIL;
      y = tsc->value;
      x = tr7_cadr(tsc->code);
      while (!tr7_is_NIL(y)) {
         z = tr7_cons(tsc, tr7_caar(x), z);
         new_slot_in_env(tsc, tr7_caar(x), tr7_car(y));
         x = tr7_cdr(x);
         y = tr7_cdr(y);
      }
      y = tr7_cddr(tsc->code);
      z = reverse_in_place(tr7_NIL, z);
      x = mk_closure(tsc, tr7_cons(tsc, z, y), tsc->envir);
      new_slot_in_env(tsc, tr7_car(tsc->code), x);
      tsc->code = y;
      tsc->args = tr7_NIL;
      return s_goto(tsc, OP_BEGIN);

   case OP_LET0AST:            /* let* */
   case OP_LET0ASTREC:         /* letrec* */
   case OP_LET0ASTVAL:         /* let*-values */
      x = tsc->code;
      if (!is_binding_spec_ok(x, op == OP_LET0ASTVAL)) {
         return Error_1(tsc, "Bad syntax of binding:", tsc->code);
      }
      if (tr7_is_NIL(tr7_car(x))) {
         new_frame_in_env(tsc);
         tsc->code = tr7_cdr(x);
         return s_goto(tsc, OP_BEGIN);
      }
      z = mk_environment(tsc, tsc->envir);
      y = tr7_car(x);
      s_push(tsc, OP_LET1AST, tr7_cdr(x), y, z);
      if (op == OP_LET0ASTREC) {
         tsc->envir = z;
         predeclare_binding_rec(tsc, y, z);
      }
      tsc->code = tr7_cadar(y);
      return s_goto(tsc, OP_EVAL);

   case OP_LET1AST:            /* let* (calculate parameters) */
      bind_letitem(tsc, tr7_car(tsc->code), tsc->value);
      tsc->code = tr7_cdr(tsc->code);
      if (tr7_is_pair(tsc->code)) {  /* continue */
         s_save(tsc, OP_LET1AST, tsc->args, tsc->code);
         tsc->code = tr7_cadar(tsc->code);
         tsc->args = tr7_NIL;
         return s_goto(tsc, OP_EVAL);
      }
      else {                    /* end */
         tsc->code = tsc->args;
         tsc->args = tr7_NIL;
         return s_goto(tsc, OP_BEGIN);
      }

   case OP_COND0:              /* cond */
      if (!tr7_is_pair(tsc->code)) {
         return Error_0(tsc, "syntax error in cond");
      }
      s_save(tsc, OP_COND1, tr7_NIL, tsc->code);
      tsc->code = tr7_caar(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_COND1:              /* cond */
      if (is_as_true(tsc->value)) {
         x = tsc->code = tr7_cdar(tsc->code);
         if (tr7_is_NIL(x)) {
            return s_return(tsc);
         }
         if (tr7eq(tr7_car(x), tsc->FEED_TO)) {
            if (!tr7_is_pair(tr7_cdr(x))) {
               return Error_0(tsc, "syntax error in cond");
            }
            y = list2(tsc, tsc->QUOTE, tsc->value);
            tsc->code = list2(tsc, tr7_cadr(x), y);
            return s_goto(tsc, OP_EVAL);
         }
         return s_goto(tsc, OP_BEGIN);
      }
      else {
         x = tsc->code = tr7_cdr(tsc->code);
         if (tr7_is_NIL(x)) {
            return s_return_single(tsc, tsc->args);
         }
         else {
            s_save(tsc, OP_COND1, tsc->args, x);
            tsc->code = tr7_caar(x);
            return s_goto(tsc, OP_EVAL);
         }
      }

   case OP_AND0:               /* and */
      if (tr7_is_NIL(tsc->code)) {
         return s_return_single(tsc, tr7_TRUE);
      }
      s_save(tsc, OP_AND1, tr7_NIL, tr7_cdr(tsc->code));
      tsc->code = tr7_car(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_AND1:               /* and */
      if (is_as_false(tsc->value)) {
         return s_return(tsc);
      }
      else if (tr7_is_NIL(tsc->code)) {
         return s_return(tsc);
      }
      else {
         s_save(tsc, OP_AND1, tr7_NIL, tr7_cdr(tsc->code));
         tsc->code = tr7_car(tsc->code);
         return s_goto(tsc, OP_EVAL);
      }

   case OP_OR0:                /* or */
      if (tr7_is_NIL(tsc->code)) {
         return s_return_single(tsc, tr7_FALSE);
      }
      s_save(tsc, OP_OR1, tr7_NIL, tr7_cdr(tsc->code));
      tsc->code = tr7_car(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_OR1:                /* or */
      if (is_as_true(tsc->value)) {
         return s_return(tsc);
      }
      else if (tr7_is_NIL(tsc->code)) {
         return s_return(tsc);
      }
      else {
         s_save(tsc, OP_OR1, tr7_NIL, tr7_cdr(tsc->code));
         tsc->code = tr7_car(tsc->code);
         return s_goto(tsc, OP_EVAL);
      }

   case OP_C0STREAM:           /* cons-stream */
      s_save(tsc, OP_C1STREAM, tr7_NIL, tr7_cdr(tsc->code));
      tsc->code = tr7_car(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_C1STREAM:           /* cons-stream */
      x = mk_promise(tsc, 0, tsc->code, tsc->envir);
      return s_return_single(tsc, tr7_cons(tsc, tsc->value, x));

   case OP_MACRO0:             /* macro */
      x = tr7_car(tsc->code);
      if (tr7_is_pair(x)) {
         tsc->code = cons3(tsc, tsc->LAMBDA, tr7_cdr(x), tr7_cdr(tsc->code));
         x = tr7_car(x);
      }
      else {
         tsc->code = tr7_cadr(tsc->code);
      }
      if (!is_symbol(x)) {
         return Error_0(tsc, "variable is not a symbol");
      }
      s_save(tsc, OP_MACRO1, tr7_NIL, x);
      return s_goto(tsc, OP_EVAL);

   case OP_MACRO1:             /* macro */
      x = mk_macro(tsc, tsc->value);
      environment_set(tsc, tsc->envir, tsc->code, tsc->value, 1);
      return s_return_single(tsc, tsc->code);

   case OP_DEF0SYN:            /* define-syntax */
      if (!declare_transform(tsc, tsc->envir, tsc->code))
         return Error_1(tsc, "bad transformer spec", tsc->code);
      return s_return_single(tsc, tr7_TRUE);

   case OP_LET0SYN:            /* let-syntax */
   case OP_LET0SYNREC:         /* letrec-syntax */
      x = tsc->code;
      z = mk_environment(tsc, tsc->envir);
      if (!is_binding_spec_ok(x, 0)) {
         return Error_1(tsc, "Bad syntax of binding:", tsc->code);
      }
      y = tr7_cdr(x);
      x = tr7_car(x);
      if (op == OP_LET0SYNREC) {
         tsc->envir = z;
         predeclare_binding_rec(tsc, x, z);
      }
      while (tr7_is_pair(x)) {
         if (!declare_transform(tsc, z, tr7_car(x)))
            return Error_1(tsc, "bad transformer spec", tr7_car(x));
         x = tr7_cdr(x);
      }
      tsc->envir = z;
      tsc->code = y;
      tsc->args = tr7_NIL;
      return s_goto(tsc, OP_BEGIN);

   case OP_CASE0:              /* case */
      s_save(tsc, OP_CASE1, tr7_NIL, tr7_cdr(tsc->code));
      tsc->code = tr7_car(tsc->code);
      return s_goto(tsc, OP_EVAL);

   case OP_CASE1:              /* case */
      x = tsc->code;
      while (tr7_is_pair(x)) {
         /* inspect clause */
         y = tr7_car(x);
         if (!tr7_is_pair(y))
            return Error_0(tsc, "case clause is not a list");
         z = tr7_car(y);
         if (tr7eq(z, tsc->ELSE)) {
            goto case_found;
         }
         else if (tr7_is_pair(z)) {
            do {
               if (tr7_eqv(tr7_car(z), tsc->value)) {
                  goto case_found;
               }
               z = tr7_cdr(z);
            } while (tr7_is_pair(z));
         }
         else
            return Error_0(tsc, "case clause is not valid");
         x = tr7_cdr(x);
      }
      return s_return_single(tsc, tr7_NIL);

case_found:
      x = tr7_cdr(y);
      if (!tr7_is_pair(x) || !tr7eq(tr7_car(x), tsc->FEED_TO)) {
         tsc->code = x;
         return s_goto(tsc, OP_BEGIN);
      }
      x = tr7_cdr(x);
      if (!tr7_is_pair(x)) {
         return Error_0(tsc, "syntax error in case");
      }
      y = list2(tsc, tsc->QUOTE, tsc->value);
      tsc->code = list2(tsc, tr7_car(x), y);
      return s_goto(tsc, OP_EVAL);

   case OP_PAPPLY:             /* apply */
      tsc->code = tr7_car(tsc->args);
      tsc->args = list_star(tsc, tr7_cdr(tsc->args));
      return s_goto(tsc, OP_APPLY);

   case OP_PEVAL:              /* eval */
      if (!tr7_is_NIL(tr7_cdr(tsc->args))) {
         tsc->envir = tr7_cadr(tsc->args);
      }
      tsc->code = tr7_car(tsc->args);
      return s_goto(tsc, OP_EVAL);

   case OP_CONTINUATION:       /* call-with-current-continuation */
      tsc->code = tr7_car(tsc->args);
      tsc->args = tr7_cons(tsc, mk_continuation(tsc, tsc->dump), tr7_NIL);
      return s_goto(tsc, OP_APPLY);

   case OP_TYPDEF:             /* define-record-type */
      x = tsc->code;
      if (!mk_type(tsc, x))
         return Error_0(tsc, "error type constructor");
      return s_return_single(tsc, tr7_NIL);

   case OP_TYPCON:             /* record-type (constructor TYPE VALUES...) */
      x = tsc->args;
      if (!tr7_is_pair(x) || (y = tr7_car(x), z = tr7_cdr(x), typelength(y) != tr7_list_length(z))) {
         return Error_0(tsc, "error type constructor");
      }
      x = mk_record(tsc, y, z);
      return s_return_single(tsc, x);

   case OP_TYPP:               /* record-type (predicate TYPE TARGET) */
      x = tsc->args;
      if (!tr7_is_pair(x) || (y = tr7_cdr(x), !tr7_is_pair(y))) {
         return Error_0(tsc, "error type predicat");
      }
      z = tr7_car(y);
      return s_retbool(tsc, tr7_is_record(z) && tr7eq(tr7_car(x), recordtype(z)));

   case OP_TYPACC:             /* record-type (accessor TYPE INDEX TARGET) */
      x = tsc->args;
      if (!tr7_is_pair(x) || (y = tr7_cdr(x), !tr7_is_pair(y)) || (z = tr7_cdr(y), !tr7_is_pair(z))
          || (z = tr7_car(z), !tr7_is_record(z)) || (y = tr7_car(y), !tr7_is_int(y))) {
         return Error_0(tsc, "error type accessor");
      }
      if (!tr7eq(tr7_car(x), recordtype(z))) {
         return Error_0(tsc, "bad type");
      }
      return s_return_single(tsc, recorditem(z, tr7_to_int(y)));

   case OP_TYPMOD:             /* record-type (modifier TYPE INDEX TARGET VALUE) */
      x = tsc->args;
      if (!tr7_is_pair(x)
          || (y = tr7_cdr(x), !tr7_is_pair(y)) || (zz = tr7_cdr(y), !tr7_is_pair(zz))
          || (z = tr7_car(zz), !tr7_is_record(z)) || (y = tr7_car(y), !tr7_is_int(y))
          || (zz = tr7_cdr(zz), !tr7_is_pair(zz))) {
         return Error_0(tsc, "error type modifier");
      }
      if (!tr7eq(tr7_car(x), recordtype(z))) {
         return Error_0(tsc, "bad type");
      }
      zz = tr7_car(zz);
       recorditem(z, tr7_to_int(y)) = zz;
      return s_return_single(tsc, zz);

   case OP_MKPARAM: /* make-parameter */
      x = tsc->args;
      z = tr7_car(x); /* initial value 'z */
      zz = tr7_cdr(x);
      if (tr7_is_NIL(zz)) {
         /* no converter, fast path */
         x = mk_parameter(tsc, z, tr7_NIL);
         return s_return_single(tsc, x);
      }
      /* with converter 'zz */
      zz = tr7_car(zz);
      if (!tr7_is_proc(zz))
         return Error_0(tsc, "make-parameter invalid converter");
      x = mk_parameter(tsc, tr7_NIL, zz);
      s_save(tsc, OP_MKPARAMCVT, x, tr7_NIL);
      tsc->code = zz;
      tsc->args = tr7_cons(tsc, z, tr7_NIL);
      return s_goto(tsc,OP_APPLY);

   case OP_MKPARAMCVT:
      tr7_to_parameter(tsc->args)->value = tsc->value;
      return s_return_single(tsc, tsc->args);

   case OP_PARAMCVT:
      tr7_to_parameter(tsc->args)->value = tsc->value;
      return s_return(tsc);

   case OP_PARAM0: /* parameterize */
      x = tsc->code;
      zz = tr7_cdr(x); /* body */
      x = tr7_car(x); /* list of params */

      if (tr7_is_NIL(x))
         return Error_0(tsc, "parametrerize expect parameter");
      tsc->args = tr7_cons(tsc, tr7_NIL, x);

next_parameterize:
      y = tr7_car(x);
      if (!tr7_is_pair(y))
         return Error_0(tsc, "parametrerize expect list");

      tsc->code = tr7_car(y);
      y = tr7_cdr(y);
      if (!tr7_is_pair(y))
         return Error_0(tsc, "parametrerize expect value");
      if (!tr7_is_NIL(tr7_cdr(y)))
         return Error_0(tsc, "parametrerize extra argument");

      s_save(tsc, OP_PARAM1, tsc->args, zz);
      return s_goto(tsc, OP_EVAL);

   case OP_PARAM1:
      x = tsc->value;
      if (!tr7_is_parameter(x))
         return Error_0(tsc, "parametrerize expects parameter");
      /* record value of the parameter */
      z = tr7_cons(tsc, x, tr7_to_parameter(x)->value);
      z = tr7_cons(tsc, z, tr7_car(tsc->args));
      tr7_car(tsc->args) = z;

      /* insert setting of value in zz */
      y = tr7_cdr(tsc->args);
      z = tr7_cdar(y);
      z = tr7_cons(tsc, x, z);
      zz = tr7_cons(tsc, z, tsc->code);
      x = tr7_cdr(y);
      tr7_cdr(tsc->args) = x;
      if (!tr7_is_NIL(x))
         goto next_parameterize;

      s_save(tsc, OP_PARAM2, tr7_car(tsc->args), tr7_NIL);
      tsc->code = zz;
      return s_goto(tsc, OP_BEGIN);

   case OP_PARAM2:
      x = tsc->args;
      while(!tr7_is_NIL(x)) {
         y = tr7_car(x);
         x = tr7_cdr(x);
         tr7_to_parameter(tr7_car(y))->value = tr7_cdr(y);
      }
      return s_return(tsc);

   case OP_INCLUDE:     /* include */
   case OP_INCLUDE_CI:  /* include-ci */
      x = tsc->args;
      y = tr7_car(x);
      x = tr7_cdr(x);
      if (!tr7_is_NIL(x))
         s_save(tsc, op, x, tr7_NIL);
      if (file_interactive(tsc)) {
         fprintf(portof(tsc->outport)->rep.stdio.file, "Loading %s\n", strvalue(y));
      }
      if (!file_push(tsc, strvalue(y)))
         return Error_1(tsc, "unable to open", y);
      tsc->foldcase = op == OP_INCLUDE_CI;
      tsc->args = mk_integer(tsc, tsc->file_i);
      return s_goto(tsc, OP_T0LVL);

   case OP_VALUES:     /* values */
      return s_return_values(tsc, tsc->args);

   case OP_CALLVALS0:  /* call-with-values */
      s_save(tsc, OP_CALLVALS1, tr7_cdr(tsc->args), tr7_NIL);
      tsc->code = tr7_car(tsc->args);
      tsc->args = tr7_NIL;
      return s_goto(tsc, OP_APPLY);

   case OP_CALLVALS1:
      tsc->code = tr7_car(tsc->args);
      tsc->args = tsc->isvalues ? tsc->value : list1(tsc, tsc->value);
      return s_goto(tsc, OP_APPLY);

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_lazy(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t x, y;
   switch (op) {
   case OP_DELAY:              /* delay */
      x = mk_promise(tsc, 0, tsc->code, tsc->envir);
      return s_return_single(tsc, x);

   case OP_DELAYFORCE:         /* delay-force */
      x = mk_promise(tsc, TR7_PROMISE_FLAG_DELAY_FORCE, tsc->code, tsc->envir);
      return s_return_single(tsc, x);

   case OP_PROMISEP:           /* promise? */
      return s_retbool(tsc, tr7_is_promise(tr7_car(tsc->args)));

   case OP_FORCE:              /* force */
      x = tr7_car(tsc->args);
      if (!tr7_is_promise(x))
         return s_return_single(tsc, x);
      if (promise_was_forced(x))
         return s_return_single(tsc, tr7_promise_value(x));

force_now:
      if (promise_is_delay_force(x))
         s_save(tsc, OP_FORCE_DELAYED, tr7_NIL, x);
      else
         s_save(tsc, OP_SAVE_FORCED, tr7_NIL, x);
      tsc->envir = promise_env(x);
      tsc->code = promise_code(x);
      new_frame_in_env(tsc);
      tsc->args = tr7_NIL;
      return s_goto(tsc, OP_BEGIN);

   case OP_SAVE_FORCED:        /* Save forced value replacing promise */
      tr7_promise_set_value(tsc->code, tsc->value);
      return s_return(tsc);

   case OP_FORCE_DELAYED:
      y = tsc->code;
      x = tsc->value;
      if (tr7_is_promise(x)) {
         if (promise_was_forced(x))
            tsc->value = x = tr7_promise_value(x);
         else {
            s_save(tsc, OP_SAVE_FORCED, tr7_NIL, y);
            goto force_now;
         }
      }
      tr7_promise_set_value(y, x);
      return s_return(tsc);

   case OP_MKPROMISE:
      x = tr7_car(tsc->args);
      x = mk_promise(tsc, TR7_PROMISE_FLAG_FORCED, x, tr7_NIL);
      return s_return_single(tsc, x);

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_eq(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   switch (op) {

   case OP_EQ:                 /* eq? */
      return s_retbool(tsc, tr7eq(tr7_car(tsc->args), tr7_cadr(tsc->args)));

   case OP_EQV:                /* eqv? */
      return s_retbool(tsc, tr7_eqv(tr7_car(tsc->args), tr7_cadr(tsc->args)));

   case OP_EQUAL:              /* equal? */
      return s_retbool(tsc, tr7_equal(tr7_car(tsc->args), tr7_cadr(tsc->args)));

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_number(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t x, a, b;
   tr7_num_t n;
   num v;
#if USE_MATH
   double dd;
#endif
   int s;
   int (*comp_func)(tr7_t, tr7_t) = 0;
   void (*minmax_func)(tr7_num_t*, tr7_t) = 0;

   switch (op) {
   case OP_ADD:                /* + */
      x = tsc->args;
      if (tr7_is_NIL(x))
         return s_return_single(tsc, tr7_from_int(0));
      tr7_num_set(&n, tr7_car(x));
      for (x = tr7_cdr(x); !tr7_is_NIL(x); x = tr7_cdr(x))
         tr7_num_add(&n, tr7_car(x));
      return s_return_single(tsc, tr7_num_get(tsc, &n));

   case OP_SUB:                /* - */
      x = tsc->args;
      if (tr7_is_NIL(tr7_cdr(x)))
         tr7_num_set_int(&n, 0);
      else {
         tr7_num_set(&n, tr7_car(x));
         x = tr7_cdr(x);
      }
      for (; !tr7_is_NIL(x) ; x = tr7_cdr(x))
         tr7_num_sub(&n, tr7_car(x));
      return s_return_single(tsc, tr7_num_get(tsc, &n));

   case OP_MUL:                /* * */
      x = tsc->args;
      if (tr7_is_NIL(x))
         return s_return_single(tsc, tr7_from_int(1));
      tr7_num_set(&n, tr7_car(x));
      for (x = tr7_cdr(x); !tr7_is_NIL(x); x = tr7_cdr(x))
         tr7_num_mul(&n, tr7_car(x));
      return s_return_single(tsc, tr7_num_get(tsc, &n));

   case OP_DIV:                /* / */
      if (tr7_is_NIL(tr7_cdr(tsc->args))) {
         x = tsc->args;
         INIT_INUM(v, 1);
      }
      else {
         x = tr7_cdr(tsc->args);
         v = nvalue(tr7_car(tsc->args));
      }
      for (; !tr7_is_NIL(x); x = tr7_cdr(x)) {
         if (!is_zero_double(rvalue(tr7_car(x))))
            v = num_div(v, nvalue(tr7_car(x)));
         else {
            return Error_0(tsc, "/: division by zero");
         }
      }
      return s_return_single(tsc, mk_number(tsc, v));

   case OP_INTDIV:             /* quotient */
      if (tr7_is_NIL(tr7_cdr(tsc->args))) {
         x = tsc->args;
         INIT_INUM(v, 1);
      }
      else {
         x = tr7_cdr(tsc->args);
         v = nvalue(tr7_car(tsc->args));
      }
      for (; !tr7_is_NIL(x); x = tr7_cdr(x)) {
         if (ivalue(tr7_car(x)) != 0)
            v = num_intdiv(v, nvalue(tr7_car(x)));
         else {
            return Error_0(tsc, "quotient: division by zero");
         }
      }
      return s_return_single(tsc, mk_number(tsc, v));

   case OP_REM:                /* remainder */
      v = nvalue(tr7_car(tsc->args));
      if (ivalue(tr7_cadr(tsc->args)) != 0)
         v = num_rem(v, nvalue(tr7_cadr(tsc->args)));
      else {
         return Error_0(tsc, "remainder: division by zero");
      }
      return s_return_single(tsc, mk_number(tsc, v));

   case OP_MOD:                /* modulo */
      v = nvalue(tr7_car(tsc->args));
      if (ivalue(tr7_cadr(tsc->args)) != 0)
         v = num_mod(v, nvalue(tr7_cadr(tsc->args)));
      else {
         return Error_0(tsc, "modulo: division by zero");
      }
      return s_return_single(tsc, mk_number(tsc, v));

   case OP_NUMEQ:              /* = */
      comp_func = tr7_eq_num;
      goto compare;
   case OP_LESS:               /* < */
      comp_func = tr7_lt_num;
      goto compare;
   case OP_LEQ:                /* <= */
      comp_func = tr7_le_num;
      goto compare;
   case OP_GRE:                /* > */
      comp_func = tr7_lt_num;
      goto revcompare;
   case OP_GEQ:                /* >= */
      comp_func = tr7_le_num;
      goto revcompare;
compare:
      x = tsc->args;
      b = tr7_car(x);
      x = tr7_cdr(x);
      s = 1;
      while (s && tr7_is_pair(x)) {
         a = b;
         b = tr7_car(x);
         x = tr7_cdr(x);
         s = comp_func(a, b);
      }
      return s_retbool(tsc, s);
revcompare:
      x = tsc->args;
      b = tr7_car(x);
      x = tr7_cdr(x);
      s = 1;
      while (s && tr7_is_pair(x)) {
         a = b;
         b = tr7_car(x);
         x = tr7_cdr(x);
         s = comp_func(b, a);
      }
      return s_retbool(tsc, s);

   case OP_ZEROP:            /* zero? */
      x = tr7_car(tsc->args);
      if (tr7_is_int(x))
         return s_retbool(tsc, tr7_to_int(x) == 0);
      return s_retbool(tsc, *tr7_to_double(x) == 0);

   case OP_POSITIVEP:        /* positive? */
      x = tr7_car(tsc->args);
      if (tr7_is_int(x))
         return s_retbool(tsc, tr7_to_int(x) > 0);
      return s_retbool(tsc, *tr7_to_double(x) > 0);

   case OP_NEGATIVEP:        /* negative? */
      x = tr7_car(tsc->args);
      if (tr7_is_int(x))
         return s_retbool(tsc, tr7_to_int(x) < 0);
      return s_retbool(tsc, *tr7_to_double(x) < 0);

   case OP_ODDP:             /* odd? */
      x = tr7_car(tsc->args);
      return s_retbool(tsc, 0 != (tr7_to_int(x) & 1));

   case OP_EVENP:            /* even? */
      x = tr7_car(tsc->args);
      return s_retbool(tsc, 0 == (tr7_to_int(x) & 1));

   case OP_ABS:              /* abs */
      x = tr7_car(tsc->args);
      if (tr7_is_int(x)) {
         if (tr7_to_int(x) < 0)
            x = tr7_from_int(-tr7_to_int(x));
      }
      else {
         if (*tr7_to_double(x) < 0)
            x = mk_double(tsc, -*tr7_to_double(x));
      }
      return s_return_single(tsc, x);

   case OP_SQUARE:           /* square */
      x = tr7_car(tsc->args);
      tr7_num_set(&n, x);
      tr7_num_mul(&n, x);
      return s_return_single(tsc, tr7_num_get(tsc, &n));

   case OP_MIN:               /* min */
      minmax_func = tr7_num_min;
      goto minmax;
   case OP_MAX:               /* max */
      minmax_func = tr7_num_max;
      goto minmax;
minmax:
      x = tsc->args;
      tr7_num_set(&n, tr7_car(x));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x))
         minmax_func(&n, tr7_car(x));
      return s_return_single(tsc, tr7_num_get(tsc, &n));

#if USE_MATH
   case OP_INEX2EX:            /* exact */
      x = tr7_car(tsc->args);
      if (tr7_is_double(x)) {
         v.value.rvalue = *tr7_to_double(x);
         if (modf(v.value.rvalue, &dd) != 0.0)
            return Error_1(tsc, "exact: not integral:", x);
         if (dd > TR7_INT_MAX || dd < TR7_INT_MIN)
            return Error_1(tsc, "exact: out of range:", x);
         x = tr7_from_int((tr7_int_t)dd);
      }
      return s_return_single(tsc, x);

   case OP_EX2INEX:           /* inexact */
      x = tr7_car(tsc->args);
      if (tr7_is_int(x))
         x = mk_double(tsc, tr7_to_int(x));
      return s_return_single(tsc, x);

   case OP_EXP:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, exp(rvalue(x))));

   case OP_LOG:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, log(rvalue(x))));

   case OP_SIN:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, sin(rvalue(x))));

   case OP_COS:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, cos(rvalue(x))));

   case OP_TAN:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, tan(rvalue(x))));

   case OP_ASIN:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, asin(rvalue(x))));

   case OP_ACOS:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, acos(rvalue(x))));

   case OP_ATAN:
      x = tr7_car(tsc->args);
      if (tr7_is_NIL(tr7_cdr(tsc->args))) {
         return s_return_single(tsc, mk_double(tsc, atan(rvalue(x))));
      }
      else {
         tr7_t y = tr7_cadr(tsc->args);
         return s_return_single(tsc, mk_double(tsc, atan2(rvalue(x), rvalue(y))));
      }

   case OP_SQRT:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, sqrt(rvalue(x))));

   case OP_EXPT:{
         double result;
         int real_result = 1;
         tr7_t y = tr7_cadr(tsc->args);
         x = tr7_car(tsc->args);
         if (tr7_is_int(x) && tr7_is_int(y))
            real_result = 0;
         /* This 'if' is an R5RS compatibility fix. */
         /* NOTE: Remove this 'if' fix for R6RS.    */
         if (rvalue(x) == 0 && rvalue(y) < 0) {
            result = 0.0;
         }
         else {
            result = pow(rvalue(x), rvalue(y));
         }
         /* Before returning integer result make sure we can. */
         /* If the test fails, result is too big for integer. */
         if (!real_result) {
            tr7_int_t result_as_int = (tr7_int_t) result;
            if (result != (double) result_as_int)
               real_result = 1;
         }
         if (real_result) {
            return s_return_single(tsc, mk_double(tsc, result));
         }
         else {
            return s_return_single(tsc, mk_integer(tsc, result));
         }
      }

   case OP_FLOOR:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, floor(rvalue(x))));

   case OP_CEILING:
      x = tr7_car(tsc->args);
      return s_return_single(tsc, mk_double(tsc, ceil(rvalue(x))));

   case OP_TRUNCATE:{
         double rvalue_of_x;
         x = tr7_car(tsc->args);
         rvalue_of_x = rvalue(x);
         if (rvalue_of_x > 0) {
            return s_return_single(tsc, mk_double(tsc, floor(rvalue_of_x)));
         }
         else {
            return s_return_single(tsc, mk_double(tsc, ceil(rvalue_of_x)));
         }
      }

   case OP_ROUND:
      x = tr7_car(tsc->args);
      if (tr7_is_int(x))
         return s_return_single(tsc, x);
      return s_return_single(tsc, mk_double(tsc, round_per_R5RS(rvalue(x))));
#endif

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_2(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t x;

   switch (op) {
   case OP_STR2SYM:            /* string->symbol */
      return s_return_single(tsc, get_symbol(tsc, strvalue(tr7_car(tsc->args)), 1));

   case OP_SYM2STR:            /* symbol->string */
      x = mk_string(tsc, symname(tr7_car(tsc->args)));
      setimmutable(x);
      return s_return_single(tsc, x);

   case OP_STR2ATOM:           /* string->atom */  {
         char *s = strvalue(tr7_car(tsc->args));
         tr7_int_t pf = 0;
         if (!tr7_is_NIL(tr7_cdr(tsc->args))) {
            /* we know cadr(tsc->args) is a natural number */
            /* see if it is 2, 8, 10, or 16, or error */
            pf = ivalue(tr7_cadr(tsc->args));
            if (pf == 16 || pf == 10 || pf == 8 || pf == 2) {
               /* base is OK */
            }
            else {
               pf = -1;
            }
         }
         if (pf < 0) {
            return Error_1(tsc, "string->atom: bad base:", tr7_cadr(tsc->args));
         }
         else if (*s == '#') {  /* no use of base! */
            return s_return_single(tsc, mk_sharp_const(tsc, s + 1));
         }
         else {
            if (pf == 0 || pf == 10) {
               return s_return_single(tsc, mk_atom(tsc, s));
            }
            else {
               char *ep;
               long long iv = strtoll(s, &ep, (int) pf);
               if (*ep == 0) {
                  return s_return_single(tsc, mk_integer(tsc, (tr7_int_t)iv));
               }
               else {
                  return s_return_single(tsc, tr7_FALSE);
               }
            }
         }
      }

   case OP_ATOM2STR:           /* atom->string */  {
         tr7_int_t pf = 0;
         x = tr7_car(tsc->args);
         if (!tr7_is_NIL(tr7_cdr(tsc->args))) {
            /* we know cadr(tsc->args) is a natural number */
            /* see if it is 2, 8, 10, or 16, or error */
            pf = ivalue(tr7_cadr(tsc->args));
            if (tr7_is_number(x)
                && (pf == 16 || pf == 10 || pf == 8 || pf == 2)) {
               /* base is OK */
            }
            else {
               pf = -1;
            }
         }
         if (pf < 0) {
            return Error_1(tsc, "atom->string: bad base:", tr7_cadr(tsc->args));
         }
         else if (tr7_is_number(x) || tr7_is_char(x) || tr7_is_string(x)
                  || is_symbol(x)) {
            char *p;
            int len;
            atom2str(tsc, x, (int) pf, &p, &len);
            return s_return_single(tsc, mk_counted_string(tsc, p, len));
         }
         else {
            return Error_1(tsc, "atom->string: not an atom:", x);
         }
      }

   case OP_MKSTRING:{          /* make-string */
         int fill = ' ';
         int len;

         len = ivalue(tr7_car(tsc->args));

         if (!tr7_is_NIL(tr7_cdr(tsc->args))) {
            fill = (int)tr7_to_char(tr7_cadr(tsc->args));
         }
         return s_return_single(tsc, mk_empty_string(tsc, len, (char) fill));
      }

   case OP_STRLEN:             /* string-length */
      return s_return_single(tsc, mk_integer(tsc, strlength(tr7_car(tsc->args))));

   case OP_STRREF:{            /* string-ref */
         char *str;
         int index;

         str = strvalue(tr7_car(tsc->args));
         index = ivalue(tr7_cadr(tsc->args));
         if (index >= strlength(tr7_car(tsc->args)))
            return Error_1(tsc, "string-ref: out of bounds:", tr7_cadr(tsc->args));

         return s_return_single(tsc, tr7_from_char(((unsigned char *) str)[index]));
      }

   case OP_STRSET:{            /* string-set! */
         char *str;
         int index;
         int c;

         if (is_immutable(tr7_car(tsc->args))) {
            return Error_1(tsc, "string-set!: unable to alter immutable string:", tr7_car(tsc->args));
         }
         str = strvalue(tr7_car(tsc->args));

         index = ivalue(tr7_cadr(tsc->args));
         if (index >= strlength(tr7_car(tsc->args))) {
            return Error_1(tsc, "string-set!: out of bounds:", tr7_cadr(tsc->args));
         }

         c = (int)tr7_to_char(tr7_caddr(tsc->args));

         str[index] = (char) c;
         return s_return_single(tsc, tr7_car(tsc->args));
      }

   case OP_STRAPPEND:{         /* string-append */
         /* in 1.29 string-append was in Scheme in init.scm but was too slow */
         int len = 0;
         tr7_t newstr;
         char *pos;

         /* compute needed length for new string */
         for (x = tsc->args; !tr7_is_NIL(x); x = tr7_cdr(x)) {
            len += strlength(tr7_car(x));
         }
         newstr = mk_empty_string(tsc, len, ' ');
         /* store the contents of the argument strings into the new string */
         for (pos = strvalue(newstr), x = tsc->args; !tr7_is_NIL(x); pos += strlength(tr7_car(x)), x = tr7_cdr(x)) {
            memcpy(pos, strvalue(tr7_car(x)), strlength(tr7_car(x)));
         }
         return s_return_single(tsc, newstr);
      }

   case OP_SUBSTR:{            /* substring */
         char *str;
         int index0;
         int index1;
         int len;

         str = strvalue(tr7_car(tsc->args));

         index0 = ivalue(tr7_cadr(tsc->args));

         if (index0 > strlength(tr7_car(tsc->args))) {
            return Error_1(tsc, "substring: start out of bounds:", tr7_cadr(tsc->args));
         }

         if (!tr7_is_NIL(tr7_cddr(tsc->args))) {
            index1 = ivalue(tr7_caddr(tsc->args));
            if (index1 > strlength(tr7_car(tsc->args)) || index1 < index0) {
               return Error_1(tsc, "substring: end out of bounds:", tr7_caddr(tsc->args));
            }
         }
         else {
            index1 = strlength(tr7_car(tsc->args));
         }

         len = index1 - index0;
         x = mk_empty_string(tsc, len, ' ');
         memcpy(strvalue(x), str + index0, len);
         strvalue(x)[len] = 0;

         return s_return_single(tsc, x);
      }

   case OP_VECTOR:{            /* vector */
         int i;
         tr7_t vec;
         int len = tr7_list_length(tsc->args);
         if (len < 0) {
            return Error_1(tsc, "vector: not a proper list:", tsc->args);
         }
         vec = mk_vector(tsc, len, tr7_NIL);
         if (tr7_is_NIL(vec)) {
            return Error_0(tsc, "memory depletion");
         }
         for (x = tsc->args, i = 0; tr7_is_pair(x); x = tr7_cdr(x), i++) {
            set_vector_elem(vec, i, tr7_car(x));
         }
         return s_return_single(tsc, vec);
      }

   case OP_MKVECTOR:{          /* make-vector */
         tr7_t fill = tr7_NIL;
         int len;
         tr7_t vec;

         len = ivalue(tr7_car(tsc->args));

         if (!tr7_is_NIL(tr7_cdr(tsc->args))) {
            fill = tr7_cadr(tsc->args);
         }
         vec = mk_vector(tsc, len, fill);
         if (tr7_is_NIL(vec)) {
            return Error_0(tsc, "memory depletion");
         }
         return s_return_single(tsc, vec);
      }

   case OP_VECLEN:             /* vector-length */
      return s_return_single(tsc, mk_integer(tsc, vectorlength(tr7_car(tsc->args))));

   case OP_VECREF:{            /* vector-ref */
         tr7_uint_t index = (tr7_uint_t)ivalue(tr7_cadr(tsc->args));

         if (index >= vectorlength(tr7_car(tsc->args))) {
            return Error_1(tsc, "vector-ref: out of bounds:", tr7_cadr(tsc->args));
         }

         return s_return_single(tsc, vector_elem(tr7_car(tsc->args), index));
      }

   case OP_VECSET:{            /* vector-set! */
         tr7_uint_t index;

         if (is_immutable(tr7_car(tsc->args))) {
            return Error_1(tsc, "vector-set!: unable to alter immutable vector:", tr7_car(tsc->args));
         }

         index = (tr7_uint_t)ivalue(tr7_cadr(tsc->args));
         if (index >= vectorlength(tr7_car(tsc->args))) {
            return Error_1(tsc, "vector-set!: out of bounds:", tr7_cadr(tsc->args));
         }

         set_vector_elem(tr7_car(tsc->args), index, tr7_caddr(tsc->args));
         return s_return_single(tsc, tr7_car(tsc->args));
      }

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_bytevector(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   char c;
   int i;
   tr7_uint_t length, len;
   tr7_int_t iat, istart, iend, ilen, ival;
   tr7_t k, x;
   tr7_buffer_t bvfrom, bvto;
   int listlen;

   switch (op) {
   case OP_BYTEVECP:           /* bytevector? */
      return s_retbool(tsc, tr7_is_bytevector(tr7_car(tsc->args)));

   case OP_BYTEVECTOR:         /* bytevector */
      listlen = tr7_list_length(tsc->args);
      if (listlen < 0)
         return Error_1(tsc, "bytevector: not a proper list:", tsc->args);
      bvto = tr7_make_bytevector(tsc, listlen, 256);
      if (NULL == bvto)
         return Error_0(tsc, "memory depletion");
      for (x = tsc->args, i = 0; tr7_is_pair(x); x = tr7_cdr(x), i++) {
         k = tr7_car(x);
         ival = tr7_is_int(k) ? tr7_to_int(k) : -1;
         if (ival < 0 || ival > 255)
            return Error_1(tsc, "wrong byte value", k);
         bvto->value[i] = (char)ival;
      }
      return s_return_single(tsc, tr7_from_cell(bvto));

   case OP_MKBYTEVEC:         /* make-bytevector */
      x = tsc->args;
      ilen = tr7_to_int(tr7_car(x));
      x = tr7_cdr(x);
      if (!tr7_is_pair(x))
         ival = 0;
      else {
         k = tr7_car(x);
         ival = tr7_to_int(k);
         if (ival < 0 || ival > 255)
            return Error_1(tsc, "wrong byte value", k);
      }
      bvto = tr7_make_bytevector(tsc, (size_t)ilen, (int)ival);
      if (NULL == bvto)
         return Error_0(tsc, "memory depletion");
      return s_return_single(tsc, tr7_from_cell(bvto));

   case OP_BYTEVECLEN:        /* bytevector-length */
      bvfrom = tr7_to_bytevector(tr7_car(tsc->args));
      length = tr7_buffer_length(bvfrom);
      return s_return_single(tsc, tr7_from_int(length));

   case OP_BYTEVECREF:        /* bytevector-u8-ref */
      x = tsc->args;
      bvfrom = tr7_to_bytevector(tr7_car(x));
      length = tr7_buffer_length(bvfrom);
      x = tr7_cadr(x);
      iat = tr7_to_int(x);
      if ((tr7_uint_t)iat >= length)
         return Error_1(tsc, "bad bytevector index", x);
      c = bvfrom->value[(tr7_uint_t)iat];
      return s_return_single(tsc, tr7_from_int((tr7_int_t)(unsigned char)c));

   case OP_BYTEVECSET:        /* bytevector-u8-set! */
      x = tsc->args;
      bvto = tr7_to_bytevector(tr7_car(x));
      length = tr7_buffer_length(bvto);
      x = tr7_cdr(x);
      iat = tr7_to_int(tr7_car(x));
      if ((tr7_uint_t)iat >= length)
         return Error_1(tsc, "bad bytevector index", tr7_car(x));
      ival = tr7_to_int(tr7_cadr(x));
      if (ival < 0 || ival > 255)
         return Error_1(tsc, "wrong byte value", tr7_cadr(x));
      bvto->value[(tr7_uint_t)iat] = (char)ival;
      return s_return_void(tsc);

   case OP_BYTEVECCOPY:       /* bytevector-copy */
      x = tsc->args;
      bvfrom = tr7_to_bytevector(tr7_car(x));
      length = tr7_buffer_length(bvfrom);
      istart = 0;
      iend = (tr7_int_t)length;
      x = tr7_cdr(x);
      if (tr7_is_pair(x)) {
         istart =  tr7_to_int(tr7_car(x));
         if ((tr7_uint_t)istart >= length)
            return Error_1(tsc, "bad bytevector start", tr7_car(x));
         x = tr7_cdr(x);
         if (tr7_is_pair(x)) {
            iend =  tr7_to_int(tr7_car(x));
            if ((tr7_uint_t)iend > length || iend < istart)
               return Error_1(tsc, "bad bytevector end", tr7_car(x));
         }
      }
      length = (tr7_uint_t)(iend - istart);
      bvto = tr7_make_bytevector(tsc, length, 256);
      if (NULL == bvto)
         return Error_0(tsc, "memory depletion");
      memcpy(bvto->value, &bvfrom->value[istart], length);
      return s_return_single(tsc, tr7_from_cell(bvto));

   case OP_BYTEVECCOPYSET:    /* bytevector-copy! */
      x = tsc->args;
      bvto = tr7_to_bytevector(tr7_car(x));
      length = tr7_buffer_length(bvto);
      x = tr7_cdr(x);
      iat = tr7_to_int(tr7_car(x));
      if ((tr7_uint_t)iat >= length)
         return Error_1(tsc, "bad bytevector index", tr7_car(x));
      x = tr7_cdr(x);
      bvfrom = tr7_to_bytevector(tr7_car(x));
      len = tr7_buffer_length(bvto);
      istart = 0;
      iend = (tr7_int_t)len;
      x = tr7_cdr(x);
      if (tr7_is_pair(x)) {
         istart =  tr7_to_int(tr7_car(x));
         if ((tr7_uint_t)istart >= len)
            return Error_1(tsc, "bad bytevector start", tr7_car(x));
         x = tr7_cdr(x);
         if (tr7_is_pair(x)) {
            iend =  tr7_to_int(tr7_car(x));
            if ((tr7_uint_t)iend > len || iend < istart)
               return Error_1(tsc, "bad bytevector end", tr7_car(x));
         }
      }
      len = (tr7_uint_t)(iend - istart);
      if ((tr7_uint_t)iat + len > length)
         return Error_0(tsc, "bad bytevector length");
      if (bvto == bvfrom)
         memmove(&bvto->value[iat], &bvto->value[istart], len);
      else
         memcpy(&bvto->value[iat], &bvfrom->value[istart], len);
      return s_return_void(tsc);

   case OP_BYTEVECAPPEND:     /* bytevector-append */
      length = 0;
      for (x = tsc->args; tr7_is_pair(x); x = tr7_cdr(x)) {
         bvfrom = tr7_to_bytevector(tr7_car(x));
         length += tr7_buffer_length(bvfrom);
      }
      bvto = tr7_make_bytevector(tsc, length, 256);
      if (NULL == bvto)
         return Error_0(tsc, "memory depletion");
      length = 0;
      for (x = tsc->args; tr7_is_pair(x); x = tr7_cdr(x)) {
         bvfrom = tr7_to_bytevector(tr7_car(x));
         len = tr7_buffer_length(bvfrom);
         memcpy(&bvto->value[length], bvfrom->value, len);
         length += len;
      }
      return s_return_single(tsc, tr7_from_cell(bvto));

   case OP_BYTEVECSTRING:     /* utf8->string */
   case OP_STRINGBYTEVEC:     /* string->utf8 */
   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_boolean(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t v, x;
   switch (op) {
   case OP_BOOLP:              /* boolean? */
      return s_retbool(tsc, tr7_is_boolean(tr7_car(tsc->args)));
   case OP_NOT:                /* not */
      return s_retbool(tsc, is_as_false(tr7_car(tsc->args)));
   case OP_BOOLEQP:
      x = tsc->args;
      v = tr7_car(x);
      if (!tr7_is_boolean(v))
         return s_return_single(tsc, tr7_FALSE);
      for (x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x))
         if (v != tr7_car(x))
            return s_return_single(tsc, tr7_FALSE);
      return s_return_single(tsc, tr7_TRUE);
   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_pair_list(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t v, x;
   tr7_int_t n;

   switch (op) {
   case OP_PAIRP:              /* pair? */
      return s_retbool(tsc, tr7_is_pair(tr7_car(tsc->args)));

   case OP_CONS:               /* cons */
      tr7_cdr(tsc->args) = tr7_cadr(tsc->args);
      return s_return_single(tsc, tsc->args);

   case OP_CAR:                /* car */
      return s_return_single(tsc, tr7_caar(tsc->args));

   case OP_CDR:                /* cdr */
      return s_return_single(tsc, tr7_cdar(tsc->args));

   case OP_SETCAR:             /* set-car! */
      if (is_immutable(tr7_car(tsc->args)))
         return Error_0(tsc, "set-car!: unable to alter immutable pair");
      tr7_caar(tsc->args) = tr7_cadr(tsc->args);
      return s_return_single(tsc, tr7_car(tsc->args));

   case OP_SETCDR:             /* set-cdr! */
      if (is_immutable(tr7_car(tsc->args)))
         return Error_0(tsc, "set-cdr!: unable to alter immutable pair");
      tr7_cdar(tsc->args) = tr7_cadr(tsc->args);
      return s_return_single(tsc, tr7_car(tsc->args));

   case OP_CAAR:                /* caar */
      x = tr7_caar(tsc->args);
      if (!tr7_is_pair(x))
         return Error_0(tsc, "caar: first car isn't a pair");
      return s_return_single(tsc, tr7_car(x));

   case OP_CADR:                /* cadr */
      x = tr7_cdar(tsc->args);
      if (!tr7_is_pair(x))
         return Error_0(tsc, "cadr: first cdr isn't a pair");
      return s_return_single(tsc, tr7_car(x));

   case OP_CDAR:                /* cdar */
      x = tr7_caar(tsc->args);
      if (!tr7_is_pair(x))
         return Error_0(tsc, "cdar: first car isn't a pair");
      return s_return_single(tsc, tr7_cdr(x));

   case OP_CDDR:                /* cddr */
      x = tr7_cdar(tsc->args);
      if (!tr7_is_pair(x))
         return Error_0(tsc, "cddr: first cdr isn't a pair");
      return s_return_single(tsc, tr7_cdr(x));

   case OP_NULLP:              /* null? */
      return s_retbool(tsc, tr7_is_NIL(tr7_car(tsc->args)));

   case OP_LISTP:              /* list? */
      return s_retbool(tsc, tr7_list_length(tr7_car(tsc->args)) >= 0);

   case OP_MKLIST:             /* make-list */
      x = tsc->args;
      n = tr7_to_int(tr7_car(x));
      x = tr7_cdr(x);
      x = tr7_is_pair(x) ? tr7_car(x) : tr7_NIL;
      for (v = tr7_NIL ; n > 0 ; n--)
         v = tr7_cons(tsc, x, v);
      return s_return_single(tsc, v);

   case OP_LIST:               /* list */
      return s_return_single(tsc, tsc->args);

   case OP_LIST_LENGTH:        /* length */
      n = (tr7_int_t)tr7_list_length(tr7_car(tsc->args));
      if (n < 0)
         return Error_1(tsc, "length: not a list:", tr7_car(tsc->args));
      return s_return_single(tsc, mk_integer(tsc, n));

   case OP_APPEND:             /* append */
      v = tr7_NIL;
      x = tsc->args;
      if (tr7eq(x, v))
         return s_return_single(tsc, v);

      /* tr7_cdr() in the while condition is not a typo. If tr7_car() */
      /* is used (append '() 'a) will return the wrong result. */
      while (!tr7_is_NIL(tr7_cdr(x))) {
         v = revappend(tsc, v, tr7_car(x));
         if (tr7eq(v, tr7_FALSE))
            return Error_0(tsc, "non-list argument to append");
         x = tr7_cdr(x);
      }
      return s_return_single(tsc, reverse_in_place(tr7_car(x), v)); /* TODO: avoid reversing */

   case OP_REVERSE:            /* reverse */
      return s_return_single(tsc, reverse(tsc, tr7_car(tsc->args)));

   case OP_LISTTAIL:           /* list-tail */
      x = tsc->args;
      v = tr7_car(x);
      for (n = tr7_to_int(tr7_cadr(x)) ; n > 0 ; n--, v = tr7_cdr(v))
         if (!tr7_is_pair(v))
            return Error_0(tsc, "invalid list-tail arguments");
      return s_return_single(tsc, v);

   case OP_LISTREF:           /* list-ref */
      x = tsc->args;
      v = tr7_car(x);
      for (n = tr7_to_int(tr7_cadr(x)) ; n > 0 ; n--, v = tr7_cdr(v))
         if (!tr7_is_pair(v))
            return Error_0(tsc, "invalid list-ref arguments");
      if (!tr7_is_pair(v))
         return Error_0(tsc, "invalid list-ref arguments");
      return s_return_single(tsc, tr7_car(v));

   case OP_LISTSET:           /* list-set! */
      x = tsc->args;
      v = tr7_car(x);
      x = tr7_cdr(x);
      for (n = tr7_to_int(tr7_car(x)) ; n > 0 ; n--, v = tr7_cdr(v))
         if (!tr7_is_pair(v))
            return Error_0(tsc, "invalid list-set! arguments");
      if (!tr7_is_pair(v))
         return Error_0(tsc, "invalid list-set! arguments");
      tr7_car(v) = tr7_cadr(x);
      return s_return_void(tsc);

   case OP_ASSQ:               /* assq */
      x = tsc->args;
      return s_return_single(tsc, tr7_assq(tr7_car(x), tr7_cadr(x)));

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_char(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   int c, oc;
   tr7_t x;

   switch (op) {
   case OP_CHARP:              /* char? */
      return s_retbool(tsc, tr7_is_char(tr7_car(tsc->args)));

   case OP_CHAREQP:            /* char=? */
      x = tsc->args;
      c = (int)tr7_to_char(tr7_car(x));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = (int)tr7_to_char(tr7_car(x));
         if (!(c == oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHARLTP:           /* char<? */
      x = tsc->args;
      c = (int)tr7_to_char(tr7_car(x));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = (int)tr7_to_char(tr7_car(x));
         if (!(c < oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHARGTP:           /* char>? */
      x = tsc->args;
      c = (int)tr7_to_char(tr7_car(x));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = (int)tr7_to_char(tr7_car(x));
         if (!(c > oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHARLEP:           /* char<=? */
      x = tsc->args;
      c = (int)tr7_to_char(tr7_car(x));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = (int)tr7_to_char(tr7_car(x));
         if (!(c <= oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHARGEP:           /* char>=? */
      x = tsc->args;
      c = (int)tr7_to_char(tr7_car(x));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = (int)tr7_to_char(tr7_car(x));
         if (!(c >= oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHAR2INT:           /* char->integer */
      c = (int)tr7_to_char(tr7_car(tsc->args));
      return s_return_single(tsc, mk_integer(tsc, c));

   case OP_INT2CHAR:           /* integer->char */
      c = ivalue(tr7_car(tsc->args));
      return s_return_single(tsc, tr7_from_char(c));

   case OP_CHARCIEQP:          /* char-ci=? */
      x = tsc->args;
      c = toupper((int)tr7_to_char(tr7_car(x)));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = toupper((int)tr7_to_char(tr7_car(x)));
         if (!(c == oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHARCILTP:         /* char-ci<? */
      x = tsc->args;
      c = toupper((int)tr7_to_char(tr7_car(x)));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = toupper((int)tr7_to_char(tr7_car(x)));
         if (!(c < oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHARCIGTP:         /* char-ci>? */
      x = tsc->args;
      c = toupper((int)tr7_to_char(tr7_car(x)));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = toupper((int)tr7_to_char(tr7_car(x)));
         if (!(c > oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHARCILEP:         /* char-ci<=? */
      x = tsc->args;
      c = toupper((int)tr7_to_char(tr7_car(x)));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = toupper((int)tr7_to_char(tr7_car(x)));
         if (!(c <= oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHARCIGEP:         /* char-ci>=? */
      x = tsc->args;
      c = toupper((int)tr7_to_char(tr7_car(x)));
      for(x = tr7_cdr(x) ; tr7_is_pair(x) ; x = tr7_cdr(x)) {
         oc = toupper((int)tr7_to_char(tr7_car(x)));
         if (!(c >= oc))
            return s_return_single(tsc, tr7_FALSE);
         c = oc;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_CHARAP:             /* char-alphabetic? */
      return s_retbool(tsc, Cisalpha((int)tr7_to_char(tr7_car(tsc->args))));
   case OP_CHARNP:             /* char-numeric? */
      return s_retbool(tsc, Cisdigit((int)tr7_to_char(tr7_car(tsc->args))));
   case OP_CHARWP:             /* char-whitespace? */
      return s_retbool(tsc, Cisspace((int)tr7_to_char(tr7_car(tsc->args))));
   case OP_CHARUP:             /* char-upper-case? */
      return s_retbool(tsc, Cisupper((int)tr7_to_char(tr7_car(tsc->args))));
   case OP_CHARLP:             /* char-lower-case? */
      return s_retbool(tsc, Cislower((int)tr7_to_char(tr7_car(tsc->args))));

   case OP_CHARUPCASE:         /* char-upcase */
      c = (int)tr7_to_char(tr7_car(tsc->args));
      c = toupper(c);
      return s_return_single(tsc, tr7_from_char(c));

   case OP_CHARDNCASE:         /* char-downcase */
   case OP_CHARFOCASE:         /* char-foldcase */
      c = (int)tr7_to_char(tr7_car(tsc->args));
      c = tolower(c);
      return s_return_single(tsc, tr7_from_char(c));

   case OP_DIGVAL:             /* char->integer */
      c = (int)tr7_to_char(tr7_car(tsc->args));
      if (!Cisdigit(c))
         return s_return_single(tsc, tr7_FALSE);
      return s_return_single(tsc, mk_integer(tsc, c - '0'));

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_3(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   switch (op) {
   case OP_EOFOBJ:             /* eof-object */
      return s_return_single(tsc, tr7_EOF);
   case OP_EOFOBJP:            /* eof-object? */
      return s_retbool(tsc, tr7_is_EOF(tr7_car(tsc->args)));
   case OP_PORTP:              /* port? */
      return s_retbool(tsc, tr7_is_port(tr7_car(tsc->args)));
   case OP_PROCP:              /* procedure? */
      return s_retbool(tsc, tr7_is_proc(tr7_car(tsc->args)));
   case OP_STRINGP:            /* string? */
      return s_retbool(tsc, tr7_is_string(tr7_car(tsc->args)));
   case OP_SYMBOLP:            /* symbol? */
      return s_retbool(tsc, is_symbol(tr7_car(tsc->args)));
   case OP_VECTORP:            /* vector? */
      return s_retbool(tsc, tr7_is_vector(tr7_car(tsc->args)));

   case OP_NUMBERP:            /* number? */
      return s_retbool(tsc, tr7_is_number(tr7_car(tsc->args)));
   case OP_INTEGERP:           /* integer? */
      return s_retbool(tsc, tr7_is_integer(tr7_car(tsc->args)));
   case OP_REALP:              /* real? */
      return s_retbool(tsc, tr7_is_number(tr7_car(tsc->args)));      /* All numbers are real */
   case OP_COMPLEXP:           /* complex? */
      return s_retbool(tsc, tr7_is_number(tr7_car(tsc->args)));
   case OP_RATIONALP:          /* rational? */
      return s_retbool(tsc, tr7_is_integer(tr7_car(tsc->args)));
   case OP_EXACTP:             /* exact? */
      return s_retbool(tsc, tr7_is_exact(tr7_car(tsc->args)));
   case OP_INEXACTP:           /* inexact? */
      return s_retbool(tsc, !tr7_is_exact(tr7_car(tsc->args)));
   case OP_EXACTINTP:          /* exact-integer? */
      return s_retbool(tsc, tr7_is_exact_integer(tr7_car(tsc->args)));
   case OP_FINITEP:            /* finite? */
      return s_retbool(tsc, tr7_is_finite(tr7_car(tsc->args)));
   case OP_INFINITEP:          /* infinite? */
      return s_retbool(tsc, tr7_is_infinite(tr7_car(tsc->args)));
   case OP_NANP:               /* nan? */
      return s_retbool(tsc, tr7_is_NaN(tr7_car(tsc->args)));

   case OP_INPORTP:            /* input-port? */
      return s_retbool(tsc, tr7_is_inport(tr7_car(tsc->args)));
   case OP_OUTPORTP:           /* output-port? */
      return s_retbool(tsc, tr7_is_outport(tr7_car(tsc->args)));
   case OP_ENVP:               /* environment? */
      return s_retbool(tsc, tr7_is_environment(tr7_car(tsc->args)));

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_4(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t x, y, z;

   switch (op) {
   case OP_WRITE:              /* write */
   case OP_DISPLAY:            /* display */
   case OP_WRITE_CHAR:         /* write-char */
      if (op == OP_WRITE) {
         tsc->print_flag = 1;
      }
      else {
         tsc->print_flag = 0;
      }
      x = tsc->args;
      z = tr7_cdr(x);
      if (!tr7_is_pair(z) || (z = tr7_car(z), y = tsc->outport, tr7eq(z, y))) {
         print_item(tsc, tr7_car(x));
      }
      else {
         tsc->outport = z;
         print_item(tsc, tr7_car(x));
         tsc->outport = y;
      }
      return s_return_single(tsc, tr7_TRUE);

   case OP_NEWLINE:            /* newline */
      if (tr7_is_pair(tsc->args)) {
         if (!tr7eq(tr7_car(tsc->args), tsc->outport)) {
            x = tr7_cons(tsc, tsc->outport, tr7_NIL);
            s_save(tsc, OP_SET_OUTPORT, x, tr7_NIL);
            tsc->outport = tr7_car(tsc->args);
         }
      }
      putstr(tsc, "\n");
      return s_return_single(tsc, tr7_TRUE);

   case OP_ERR0:               /* error */
      /* TODO: implement raise error-object */
      tsc->retcode = -1;
      if (!tr7_is_string(tr7_car(tsc->args))) {
         tsc->args = tr7_cons(tsc, mk_string(tsc, " -- "), tsc->args);
         setimmutable(tr7_car(tsc->args));
      }
      x = tsc->outport;
      tsc->outport = tsc->errport;
      putstr(tsc, "Error: ");
      putstr(tsc, strvalue(tr7_car(tsc->args)));
      tsc->args = tr7_cdr(tsc->args);
      while (!tr7_is_NIL(tsc->args)) {
         tsc->print_flag = 1;
         putstr(tsc, " ");
         print_item(tsc, tr7_car(tsc->args));
         tsc->args = tr7_cdr(tsc->args);
      }
      putstr(tsc, "\n");
      tsc->outport = x;
      if (tsc->interactive_repl) {
         return s_goto(tsc, OP_T0LVL);
      }
      return s_goto(tsc, OP_T0LVL); /*TODO: NOT ACCURATE IF IN EVAL!!!!*/

   case OP_LIST_STAR:          /* list* */
      return s_return_single(tsc, list_star(tsc, tsc->args));

   case OP_QUIT:               /* quit */
      if (tr7_is_pair(tsc->args)) {
         tsc->retcode = ivalue(tr7_car(tsc->args));
      }
      return Cycle_Exit;

   case OP_GC:                 /* gc */
      gc(tsc);
      return s_return_single(tsc, tr7_TRUE);

   case OP_GCVERB:             /* gc-verbose */
      {
         int was = tsc->gc_verbose;

         tsc->gc_verbose = !tr7_is_FALSE(tr7_car(tsc->args));
         return s_retbool(tsc, was);
      }

   case OP_NEWSEGMENT:         /* new-segment */
      if (!tr7_is_pair(tsc->args) || !tr7_is_number(tr7_car(tsc->args))) {
         return Error_0(tsc, "new-segment: argument must be a number");
      }
      alloc_cellseg(tsc, (int) ivalue(tr7_car(tsc->args)));
      return s_return_single(tsc, tr7_TRUE);

   case OP_OBLIST:             /* oblist */
      return s_return_single(tsc, oblist_all_symbols(tsc));

   case OP_CURR_INPORT:        /* current-input-port */
      return s_return_single(tsc, tsc->inport);

   case OP_CURR_OUTPORT:       /* current-output-port */
      return s_return_single(tsc, tsc->outport);

   case OP_OPEN_INFILE:        /* open-input-file */
   case OP_OPEN_OUTFILE:       /* open-output-file */
   case OP_OPEN_INOUTFILE:     /* open-input-output-file */  {
         int prop = 0;
         tr7_t p;
         switch (op) {
         case OP_OPEN_INFILE:
            prop = port_input;
            break;
         case OP_OPEN_OUTFILE:
            prop = port_output;
            break;
         case OP_OPEN_INOUTFILE:
            prop = port_input | port_output;
            break;
         }
         p = port_from_filename(tsc, strvalue(tr7_car(tsc->args)), prop);
         if (tr7_is_NIL(p)) {
            return s_return_single(tsc, tr7_FALSE);
         }
         return s_return_single(tsc, p);
      }

   case OP_OPEN_INSTRING:      /* open-input-string */
   case OP_OPEN_INOUTSTRING:   /* open-input-output-string */  {
         int prop = 0;
         tr7_t p;
         switch (op) {
         case OP_OPEN_INSTRING:
            prop = port_input;
            break;
         case OP_OPEN_INOUTSTRING:
            prop = port_input | port_output;
            break;
         }
         p = port_from_string(tsc, strvalue(tr7_car(tsc->args)), strvalue(tr7_car(tsc->args)) + strlength(tr7_car(tsc->args)), prop);
         if (tr7_is_NIL(p)) {
            return s_return_single(tsc, tr7_FALSE);
         }
         return s_return_single(tsc, p);
      }
   case OP_OPEN_OUTSTRING:     /* open-output-string */  {
         tr7_t p;
         if (tr7_is_NIL(tr7_car(tsc->args))) {
            p = port_from_scratch(tsc);
            if (tr7_is_NIL(p)) {
               return s_return_single(tsc, tr7_FALSE);
            }
         }
         else {
            p = port_from_string(tsc, strvalue(tr7_car(tsc->args)), strvalue(tr7_car(tsc->args)) + strlength(tr7_car(tsc->args)), port_output);
            if (tr7_is_NIL(p)) {
               return s_return_single(tsc, tr7_FALSE);
            }
         }
         return s_return_single(tsc, p);
      }
   case OP_GET_OUTSTRING:      /* get-output-string */  {
         port *p;

         if ((p = portof(tr7_car(tsc->args)))->kind & port_string) {
            off_t size;
            char *str;

            size = p->rep.string.curr - p->rep.string.start + 1;
            str = tsc->malloc(size);
            if (str != NULL) {
               tr7_t s;

               memcpy(str, p->rep.string.start, size - 1);
               str[size - 1] = '\0';
               s = mk_string(tsc, str);
               tsc->free(str);
               return s_return_single(tsc, s);
            }
         }
         return s_return_single(tsc, tr7_FALSE);
      }

   case OP_CLOSE_INPORT:       /* close-input-port */
      port_close(tsc, tr7_car(tsc->args), port_input);
      return s_return_single(tsc, tr7_TRUE);

   case OP_CLOSE_OUTPORT:      /* close-output-port */
      port_close(tsc, tr7_car(tsc->args), port_output);
      return s_return_single(tsc, tr7_TRUE);

   case OP_INT_ENV:            /* interaction-environment */
      return s_return_single(tsc, tsc->global_env);

   case OP_CURR_ENV:           /* current-environment */
      return s_return_single(tsc, tsc->envir);

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_5(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t x;

   if (tsc->nesting != 0) {
      int n = tsc->nesting;
      tsc->nesting = 0;
      tsc->retcode = -1;
      return Error_1(tsc, "unmatched parentheses:", mk_integer(tsc, n));
   }

   switch (op) {
      /* ========== reading part ========== */
   case OP_READ:
      if (!tr7_is_pair(tsc->args)) {
         return s_goto(tsc, OP_READ_INTERNAL);
      }
      if (!tr7_is_inport(tr7_car(tsc->args))) {
         return Error_1(tsc, "read: not an input port:", tr7_car(tsc->args));
      }
      if (tr7eq(tr7_car(tsc->args), tsc->inport)) {
         return s_goto(tsc, OP_READ_INTERNAL);
      }
      x = tsc->inport;
      tsc->inport = tr7_car(tsc->args);
      x = tr7_cons(tsc, x, tr7_NIL);
      s_save(tsc, OP_SET_INPORT, x, tr7_NIL);
      return s_goto(tsc, OP_READ_INTERNAL);

   case OP_READ_CHAR:          /* read-char */
   case OP_PEEK_CHAR:          /* peek-char */  {
         int c;
         if (tr7_is_pair(tsc->args)) {
            if (!tr7eq(tr7_car(tsc->args), tsc->inport)) {
               x = tsc->inport;
               x = tr7_cons(tsc, x, tr7_NIL);
               s_save(tsc, OP_SET_INPORT, x, tr7_NIL);
               tsc->inport = tr7_car(tsc->args);
            }
         }
         c = inchar(tsc);
         if (c == EOF) {
            return s_return_single(tsc, tr7_EOF);
         }
         if (tsc->op == OP_PEEK_CHAR) {
            backchar(tsc, c);
         }
         return s_return_single(tsc, tr7_from_char(c));
      }

   case OP_CHAR_READY:         /* char-ready? */  {
         tr7_t p = tsc->inport;
         int res;
         if (tr7_is_pair(tsc->args)) {
            p = tr7_car(tsc->args);
         }
         res = portof(p)->kind & port_string;
         return s_retbool(tsc, res);
      }

   case OP_SET_INPORT:         /* set-input-port */
      tsc->inport = tr7_car(tsc->args);
      return s_return(tsc);

   case OP_SET_OUTPORT:        /* set-output-port */
      tsc->outport = tr7_car(tsc->args);
      return s_return(tsc);

   case OP_RDSEXPR:
      switch (tsc->tok) {
      case TOK_EOF:
         return s_return_single(tsc, tr7_EOF);

      case TOK_VEC_U8:
         s_save(tsc, OP_RDVEC_U8, tr7_NIL, tr7_NIL);
         goto lparen;

      case TOK_VEC:
         s_save(tsc, OP_RDVEC, tr7_NIL, tr7_NIL);
         /* fall through */

      case TOK_LPAREN:
lparen:
         tsc->tok = token(tsc);
         if (tsc->tok == TOK_RPAREN)
            return s_return_single(tsc, tr7_NIL);
         if (tsc->tok == TOK_DOT)
            return Error_0(tsc, "syntax error: illegal dot expression");
         tsc->nesting_stack[tsc->file_i]++;
         s_save(tsc, OP_RDLIST, tr7_NIL, tr7_NIL);
         return s_goto(tsc, OP_RDSEXPR);

      case TOK_QUOTE:
         s_save(tsc, OP_RDQUOTE, tr7_NIL, tr7_NIL);
         tsc->tok = token(tsc);
         return s_goto(tsc, OP_RDSEXPR);

      case TOK_BQUOTE:
         tsc->tok = token(tsc);
         if (tsc->tok == TOK_VEC) {
            s_save(tsc, OP_RDQQUOTEVEC, tr7_NIL, tr7_NIL);
            goto lparen;
         }
         if (tsc->tok == TOK_VEC_U8) {
            s_save(tsc, OP_RDQQUOTEVEC_U8, tr7_NIL, tr7_NIL);
            goto lparen;
         }
         s_save(tsc, OP_RDQQUOTE, tr7_NIL, tr7_NIL);
         return s_goto(tsc, OP_RDSEXPR);

      case TOK_COMMA:
         s_save(tsc, OP_RDUNQUOTE, tr7_NIL, tr7_NIL);
         tsc->tok = token(tsc);
         return s_goto(tsc, OP_RDSEXPR);

      case TOK_ATMARK:
         s_save(tsc, OP_RDUQTSP, tr7_NIL, tr7_NIL);
         tsc->tok = token(tsc);
         return s_goto(tsc, OP_RDSEXPR);

      case TOK_ATOM:
         x = read_atom(tsc);
         return s_return_single(tsc, x);

      case TOK_DQUOTE:
         x = readstrexp(tsc);
         if (tr7eq(x, tr7_FALSE))
            return Error_0(tsc, "Error reading string");
         setimmutable(x);
         return s_return_single(tsc, x);

      case TOK_SHARP:
         if (!environment_get(tsc->envir, tsc->SHARP_HOOK, &x))
            return Error_0(tsc, "undefined sharp expression");
         tsc->code = tr7_cons(tsc, x, tr7_NIL);
         return s_goto(tsc, OP_EVAL);

      case TOK_SHARP_CONST:
         x = read_sharp_const(tsc);
         if (tr7_is_NIL(x))
            return Error_0(tsc, "undefined sharp expression");
         return s_return_single(tsc, x);

      default:
         break;
      }
      return Error_0(tsc, "syntax error: illegal token");

   case OP_RDLIST:
         tsc->args = tr7_cons(tsc, tsc->value, tsc->args);
         tsc->tok = token(tsc);
         if (tsc->tok == TOK_EOF)
            return s_return_single(tsc, tr7_EOF);
         if (tsc->tok == TOK_RPAREN) {
            tsc->nesting_stack[tsc->file_i]--;
            return s_return_single(tsc, reverse_in_place(tr7_NIL, tsc->args));
         }
         if (tsc->tok == TOK_DOT) {
            s_save(tsc, OP_RDDOT, tsc->args, tr7_NIL);
            tsc->tok = token(tsc);
            return s_goto(tsc, OP_RDSEXPR);
         }
         s_save(tsc, OP_RDLIST, tsc->args, tr7_NIL);;
         return s_goto(tsc, OP_RDSEXPR);

   case OP_RDDOT:
      if (token(tsc) != TOK_RPAREN)
         return Error_0(tsc, "syntax error: illegal dot expression");
      tsc->nesting_stack[tsc->file_i]--;
      return s_return_single(tsc, reverse_in_place(tsc->value, tsc->args));

   case OP_RDQUOTE:
      return s_return_single(tsc, list2(tsc, tsc->QUOTE, tsc->value));

   case OP_RDQQUOTE:
      return s_return_single(tsc, list2(tsc, tsc->QQUOTE, tsc->value));

   case OP_RDQQUOTEVEC:
      return s_return_single(tsc, list3(tsc, get_symbol(tsc, "apply", 0), get_symbol(tsc, "vector", 0), list2(tsc, tsc->QQUOTE, tsc->value)));

   case OP_RDUNQUOTE:
      return s_return_single(tsc, list2(tsc, tsc->UNQUOTE, tsc->value));

   case OP_RDUQTSP:
      return s_return_single(tsc, list2(tsc, tsc->UNQUOTESP, tsc->value));

   case OP_RDVEC:
      tsc->args = tsc->value;
      return s_goto(tsc, OP_VECTOR);

   case OP_RDVEC_U8:
      tsc->args = tsc->value;
      return s_goto(tsc, OP_BYTEVECTOR);

   case OP_RDQQUOTEVEC_U8:
      return s_return_single(tsc, list3(tsc, get_symbol(tsc, "apply", 0), get_symbol(tsc, "bytevector", 0), list2(tsc, tsc->QQUOTE, tsc->value)));

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);

   }
}

static int opexe_6(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t x;

   switch (op) {
   case OP_GET_CLOSURE:        /* get-closure-code *//* a.k */
      x = tr7_car(tsc->args);
      if (tr7_is_closure(x) || tr7_is_macro(x))
         return s_return_single(tsc, tr7_cons(tsc, tsc->LAMBDA, tr7_to_closure(x)->code));
      return s_return_single(tsc, tr7_FALSE);
   case OP_CLOSUREP:           /* closure? */
      return s_retbool(tsc, tr7_is_closure(tr7_car(tsc->args)));
   case OP_MACROP:             /* macro? */
      return s_retbool(tsc, tr7_is_macro(tr7_car(tsc->args)));
   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

static int opexe_process_context(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   tr7_t x, y, z;
   char *str, **argv;
   int rc;

   switch (op) {

   case OP_CMDLINE:     /* command-line */
      x = tr7_command_line(tsc);
      return s_return_single(tsc, x);

   case OP_EXIT:         /* exit */
      /* TODO unwind afters */

   case OP_EMERGEXIT:    /* emergency-exit */
      rc = EXIT_SUCCESS;
      if (tr7_is_pair(tsc->args)) {
         x = tr7_car(tsc->args);
         if (!tr7_is_TRUE(x)) {
            if (tr7_is_int(x))
               rc = (int)tr7_to_int(x);
            else
               rc = EXIT_FAILURE;
         }
      }
      exit(rc);
      return Error_0(tsc, "exit failed?");

   case OP_GETENVVAR:   /* get-environment-variable */
      /* TODO: avoid copy and make immutable */
      str = getenv(tr7_string_value(tr7_car(tsc->args)));
      if (str == NULL)
         x = tr7_FALSE;
      else
         x = mk_string(tsc, str);
      return s_return_single(tsc, x);

   case OP_GETENVVARS:  /* get-environment-variables */
      /* TODO: avoid copy and make immutable */
      x = tr7_NIL;
      argv = environ;
      if (argv) {
         while (*argv) {
            str = strchr(*argv, '=');
            if (str == NULL) {
               y = mk_string(tsc, *argv);
               z = mk_string(tsc, "");
            } else {
               y = mk_counted_string(tsc, *argv, (int)(str - *argv));
               z = mk_string(tsc, &str[1]);
            }
            x = tr7_cons(tsc, tr7_cons(tsc, y, z), x);
            argv++;
         }
      }
      return s_return_single(tsc, x);

   default:
      snprintf(tsc->strbuff, STRBUFFSIZE, "%d: illegal operator", tsc->op);
      return Error_0(tsc, tsc->strbuff);
   }
}

typedef int (*dispatch_func)(tr7_scheme_t , enum scheme_opcodes);

typedef int (*test_predicate)(tr7_t);
static int _is_any(tr7_t p) { return 1; }
static int _is_string(tr7_t p) { return tr7_is_string(p); }
static int _is_symbol(tr7_t p) { return is_symbol(p); }
static int _is_port(tr7_t p) { return tr7_is_port(p); }
static int _is_environment(tr7_t p) { return tr7_is_environment(p); }
static int _is_pair(tr7_t p) { return tr7_is_pair(p); }
static int _is_character(tr7_t p) { return tr7_is_char(p); }
static int _is_vector(tr7_t p) { return tr7_is_vector(p); }
static int _is_number(tr7_t p) { return tr7_is_number(p); }
static int _is_integer(tr7_t p) { return tr7_is_integer(p); }
static int _is_nonneg(tr7_t p) { return tr7_is_integer(p) && ivalue(p) >= 0; }
static int _is_bytevector(tr7_t p) { return tr7_is_bytevector(p); }

/* Correspond carefully with following defines! */
static struct {
   test_predicate fct;
   const char *kind;
} tests[] = {
/* 000 */   { 0, 0 },                    /* unused */
/* 001 */   { _is_any, 0 },
/* 002 */   { _is_string, "string" },
/* 003 */   { _is_symbol, "symbol" },
/* 004 */   { _is_port, "port" },
/* 005 */   { tr7_is_inport, "input port" },
/* 006 */   { tr7_is_outport, "output port" },
/* 007 */   { _is_environment, "environment" },
/* 010 */   { _is_pair, "pair" },
/* 011 */   { 0, "pair or '()" },
/* 012 */   { _is_character, "character" },
/* 013 */   { _is_vector, "vector" },
/* 014 */   { _is_number, "number" },
/* 015 */   { _is_integer, "integer" },
/* 016 */   { _is_nonneg, "non-negative integer" },
/* 017 */   { _is_bytevector, "bytevector" }
};

#define TST_NONE 0
#define TST_ANY "\001"
#define TST_STRING "\002"
#define TST_SYMBOL "\003"
#define TST_PORT "\004"
#define TST_INPORT "\005"
#define TST_OUTPORT "\006"
#define TST_ENVIRONMENT "\007"
#define TST_PAIR "\010"
#define TST_LIST "\011"
#define TST_CHAR "\012"
#define TST_VECTOR "\013"
#define TST_NUMBER "\014"
#define TST_INTEGER "\015"
#define TST_NATURAL "\016"
#define TST_BYTEVEC "\017"

typedef struct {
   dispatch_func func;
   unsigned function:1;
   unsigned keyword:1;
   unsigned min_arity:5;
   unsigned max_arity:24;
   char *arg_tests_encoding;
   char *name;
} op_code_info;

#define INF_ARG 0xffffff

static op_code_info dispatch_table[] = {
#define _X_DEF(DFUN,NAME,MIN,MAX,ARGS,OP,KEYW) \
   {DFUN,(!!NAME && !KEYW),KEYW,MIN,MAX,ARGS,(NAME?NAME:#OP)},
#include "opdefines.h"
#undef _X_DEF
   { 0 }
};

static const char *opname(int index)
{
   const char *name = dispatch_table[index].name;
   return name ? name : "ILLEGAL!";
}

static const char *opername(tr7_t x)
{
   return opname((int)tr7_to_oper(x));
}

static const char *keywordname(tr7_t x)
{
   return opname((int)tr7_to_keyword(x));
}

static void init_opers(tr7_scheme_t tsc)
{
   tr7_t x, y;
   int i;

   i = sizeof(dispatch_table) / sizeof(dispatch_table[0]);
   while (i) {
      i--;
      if (dispatch_table[i].name) {
         x = get_symbol(tsc, dispatch_table[i].name, 0);
         if (dispatch_table[i].keyword)
            y = tr7_from_keyword(i);
         else
            y = tr7_from_oper(i);
         new_slot_in_env(tsc, x, y);
      }
   }
}

/*****************************************************************************/

/* kernel of this interpreter */
static void Eval_Cycle(tr7_scheme_t tsc, enum scheme_opcodes op)
{
   char msg[STRBUFFSIZE];
   int ok;
   int n;
   int i;
   int j;
   const char *t;
   tr7_t arglist;
   tr7_t arg;
   int r;

   tsc->op = op;
   for (;;) {
      op_code_info *pcd = dispatch_table + tsc->op;
#if USE_TRACING
      if (tsc->tracing) {
         snprintf(msg, STRBUFFSIZE, "\n[OP %d%s%s]", tsc->op, pcd->name ? " " : "", pcd->name ? : "");
         putstr(tsc, msg);
      }
#endif
      if (pcd->function) {      /* if built-in function, check arguments */
         arglist = tsc->args;
         n = tr7_list_length(arglist);
         /* Check number of arguments */
         if (n < pcd->min_arity) {
            snprintf(msg, STRBUFFSIZE, "%s: needs%s %d argument(s)", pcd->name, pcd->min_arity == pcd->max_arity ? "" : " at least", pcd->min_arity);
            ok = 0;
         }
         else if (n > pcd->max_arity) {
            snprintf(msg, STRBUFFSIZE, "%s: needs%s %d argument(s)", pcd->name, pcd->min_arity == pcd->max_arity ? "" : " at most", pcd->max_arity);
            ok = 0;
         }
         else {
            ok = 1;
            t = pcd->arg_tests_encoding;
            if (n && t != 0) {
               /* it is asserted that max_arity == 0 implies arg_tests_encoding == 0 */
               i = 0;
               do {
                  arg = tr7_car(arglist);
                  j = (int) t[0];
                  if (j == TST_LIST[0]) {
                     if (!tr7_is_NIL(arg) && !tr7_is_pair(arg))
                        break;
                  }
                  else {
                     if (!tests[j].fct(arg))
                        break;
                  }

                  t = &t[t[1] != 0];    /* last test is replicated as necessary */
                  arglist = tr7_cdr(arglist);
                  i++;
               } while (i < n);
               if (i < n) {
                  snprintf(msg, STRBUFFSIZE, "%s: argument %d must be: %s", pcd->name, i + 1, tests[j].kind);
                  ok = 0;
               }
            }
         }
         if (!ok) {
            Error_1(tsc, msg, tr7_NIL);
            pcd = dispatch_table + tsc->op;
         }
      }
      ok_to_freely_gc(tsc);
      r = pcd->func(tsc, (enum scheme_opcodes) tsc->op);
      if (tsc->no_memory) {
         fprintf(stderr, "No memory!\n");
         break;
      }
      if (r == Cycle_Exit)
         break;
#if USE_TRACING
      if (r == Cycle_Return && tsc->tracing) {
         tsc->print_flag = 1;
         putstr(tsc, "\nReturns: ");
         print_item(tsc, tsc->value);
      }
#endif
   }
}

/* ========== Initialization of internal keywords ========== */

/* initialization of TinyScheme */

void tr7_config_init_default(tr7_config_t *config)
{
   config->main_dictionary_size = SYMBOL_DICTIONARY_SIZE;
   config->malloc = malloc;
   config->free = free;
}

static int scheme_init_real(tr7_scheme_t tsc, tr7_config_t *config)
{
   tr7_t x;

   /* init sink */
   tsc->malloc = config->malloc;
   tsc->free = config->free;
   tsc->segment_count = 0;
   tsc->_sink.car = tr7_NIL;
   tsc->_sink.cdr = tr7_NIL;
   tsc->sink = tr7_from_pair(&tsc->_sink);
   tsc->free_items = 0;
   tsc->no_memory = 0;
   tsc->inport = tr7_NIL;
   tsc->outport = tr7_NIL;
   tsc->errport = tr7_NIL;
   tsc->save_inport = tr7_NIL;
   tsc->loadport = tr7_NIL;
   tsc->global_env = tr7_NIL;
   tsc->args = tr7_NIL;
   tsc->envir = tr7_NIL;
   tsc->code = tr7_NIL;
   tsc->isvalues = 0;
   tsc->value = tr7_NIL;
   tsc->oblist = tr7_NIL;
   tsc->c_nest = tr7_NIL;
   tsc->nesting = 0;
   tsc->interactive_repl = 0;

   if (alloc_cellseg(tsc, FIRST_CELLSEGS) != FIRST_CELLSEGS) {
      tsc->no_memory = 1;
      return 0;
   }

   tsc->no_recent = 1;           /* dont record recents during init */
   tsc->recent_count = 0;
   tsc->gc_verbose = 0;
   tsc->dump = tr7_NIL;
   tsc->dumpsave = tr7_NIL;
   tsc->code = tr7_NIL;
   tsc->tracing = 0;

   /* init c_nest */
   tsc->c_nest = tr7_NIL;

   tsc->foldcase = 0;
   tsc->types = tr7_NIL;
   tsc->oblist = oblist_initial_value(tsc, config->main_dictionary_size);
   /* init global_env */
   tsc->global_env = mk_environment(tsc, tr7_NIL);
   tsc->envir = tsc->global_env;
   /* init else */
   tsc->ELSE = x = get_symbol(tsc, "else", 0);
   new_slot_in_env(tsc, x, tr7_TRUE);    /* should really else be #t ? */

   init_opers(tsc);

   /* initialization of global pointers to special symbols */
   tsc->LAMBDA = get_symbol(tsc, "lambda", 0);
   tsc->QUOTE = get_symbol(tsc, "quote", 0);
   tsc->QQUOTE = get_symbol(tsc, "quasiquote", 0);
   tsc->UNQUOTE = get_symbol(tsc, "unquote", 0);
   tsc->UNQUOTESP = get_symbol(tsc, "unquote-splicing", 0);
   tsc->FEED_TO = get_symbol(tsc, "=>", 0);
   tsc->ELLIPSIS = get_symbol(tsc, "...", 0);
   tsc->UNDERSCORE = get_symbol(tsc, "_", 0);
   tsc->ERROR_HOOK = get_symbol(tsc, "*error-hook*", 0);
   tsc->SHARP_HOOK = get_symbol(tsc, "*sharp-hook*", 0);
   tsc->COMPILE_HOOK = get_symbol(tsc, "*compile-hook*", 0);

   tsc->no_recent = 0;           /* init done, record recents */
   return !tsc->no_memory;
}

void scheme_deinit(tr7_scheme_t tsc)
{
   int i;

#if SHOW_ERROR_LINE
   char *fname;
#endif

   tsc->oblist = tr7_NIL;
   tsc->global_env = tr7_NIL;
   tsc->types = tr7_NIL;
   tsc->dump = tr7_NIL;
   tsc->dumpsave = tr7_NIL;
   tsc->envir = tr7_NIL;
   tsc->code = tr7_NIL;
   tsc->args = tr7_NIL;
   tsc->isvalues = 0;
   tsc->value = tr7_NIL;
   if (tr7_is_port(tsc->inport)) {
      typeflag(tsc->inport) = TR7_HEAD_KIND_NONE;
   }
   tsc->inport = tr7_NIL;
   tsc->outport = tr7_NIL;
   if (tr7_is_port(tsc->save_inport)) {
      typeflag(tsc->save_inport) = TR7_HEAD_KIND_NONE;
   }
   tsc->save_inport = tr7_NIL;
   if (tr7_is_port(tsc->loadport)) {
      typeflag(tsc->loadport) = TR7_HEAD_KIND_NONE;
   }
   tsc->loadport = tr7_NIL;
   tsc->gc_verbose = 0;
   gc(tsc);

   for (i = 0; i < tsc->segment_count; i++) {
      tsc->free(tsc->segments[i]);
   }

#if SHOW_ERROR_LINE
   for (i = 0; i <= tsc->file_i; i++) {
      if (tsc->load_stack[i].kind & port_file) {
         fname = tsc->load_stack[i].rep.stdio.filename;
         if (fname)
            tsc->free(fname);
      }
   }
#endif
}

static int scheme_init(tr7_scheme_t tsc, tr7_config_t *config)
{
   tr7_config_t defconfig;
   if (config == NULL) {
      tr7_config_init_default(&defconfig);
      config = &defconfig;
   }
   return scheme_init_real(tsc, config);
}

tr7_scheme_t tr7_scheme_create(tr7_config_t *config)
{
   tr7_malloc_t fmalloc = config == NULL || config->malloc == NULL ? malloc : config->malloc;
   tr7_free_t ffree = config == NULL || config->free == NULL ? free : config->free;
   tr7_scheme_t tsc = (tr7_scheme_t ) fmalloc(sizeof(*tsc));
   if (!scheme_init(tsc, config)) {
      ffree(tsc);
      return NULL;
   }
   else {
      return tsc;
   }
}

void tr7_scheme_destroy(tr7_scheme_t tsc)
{
   scheme_deinit(tsc);
   tsc->free(tsc);
}


void tr7_set_standard_ports(tr7_scheme_t tsc)
{
   tr7_set_ports(tsc, stdin, stdout, stderr);
}

void tr7_set_ports(tr7_scheme_t tsc, FILE * fin, FILE * fout, FILE * ferr)
{
   tr7_set_input_port_file(tsc, fin);
   tr7_set_output_port_file(tsc, fout);
   tr7_set_error_port_file(tsc, ferr);
}

void tr7_set_input_port_file(tr7_scheme_t tsc, FILE * fin)
{
   tsc->inport = port_from_file(tsc, fin, port_input);
}

void tr7_set_input_port_string(tr7_scheme_t tsc, char *start, char *past_the_end)
{
   tsc->inport = port_from_string(tsc, start, past_the_end, port_input);
}

void tr7_set_output_port_file(tr7_scheme_t tsc, FILE * fout)
{
   tsc->outport = port_from_file(tsc, fout, port_output);
}

void tr7_set_output_port_string(tr7_scheme_t tsc, char *start, char *past_the_end)
{
   tsc->outport = port_from_string(tsc, start, past_the_end, port_output);
}

void tr7_set_error_port_file(tr7_scheme_t tsc, FILE * ferr)
{
   tsc->errport = port_from_file(tsc, ferr, port_output);
}

void tr7_set_error_port_string(tr7_scheme_t tsc, char *start, char *past_the_end)
{
   tsc->errport = port_from_string(tsc, start, past_the_end, port_output);
}

void scheme_load_file(tr7_scheme_t tsc, FILE * fin)
{
   scheme_load_named_file(tsc, fin, 0);
}

void scheme_load_named_file(tr7_scheme_t tsc, FILE * fin, const char *filename)
{
   tsc->dump = tr7_NIL;
   tsc->envir = tsc->global_env;
   tsc->file_i = 0;
   tsc->load_stack[0].kind = port_input | port_file;
   tsc->load_stack[0].rep.stdio.file = fin;
   tsc->loadport = mk_port(tsc, tsc->load_stack);
   tsc->retcode = 0;
   if (fin == stdin) {
      tsc->interactive_repl = 1;
   }

#if SHOW_ERROR_LINE
   tsc->load_stack[0].rep.stdio.curr_line = 0;
   if (fin != stdin && filename)
      tsc->load_stack[0].rep.stdio.filename = store_buffer(tsc, filename, strlen(filename), 0);
   else
      tsc->load_stack[0].rep.stdio.filename = NULL;
#endif

   tsc->inport = tsc->loadport;
   tsc->args = mk_integer(tsc, tsc->file_i);
   Eval_Cycle(tsc, OP_T0LVL);
   typeflag(tsc->loadport) = TR7_HEAD_KIND_NONE;
   if (tsc->retcode == 0) {
      tsc->retcode = tsc->nesting != 0;
   }
}

void scheme_load_string(tr7_scheme_t tsc, const char *cmd)
{
   tsc->dump = tr7_NIL;
   tsc->envir = tsc->global_env;
   tsc->file_i = 0;
   tsc->load_stack[0].kind = port_input | port_string;
   tsc->load_stack[0].rep.string.start = (char *) cmd;   /* This func respects const */
   tsc->load_stack[0].rep.string.past_the_end = (char *) cmd + strlen(cmd);
   tsc->load_stack[0].rep.string.curr = (char *) cmd;
   tsc->loadport = mk_port(tsc, tsc->load_stack);
   tsc->retcode = 0;
   tsc->interactive_repl = 0;

   tsc->inport = tsc->loadport;
   tsc->args = mk_integer(tsc, tsc->file_i);
   Eval_Cycle(tsc, OP_T0LVL);
   typeflag(tsc->loadport) = TR7_HEAD_KIND_NONE;
   if (tsc->retcode == 0) {
      tsc->retcode = tsc->nesting != 0;
   }
}

void scheme_define(tr7_scheme_t tsc, tr7_t envir, tr7_t symbol, tr7_t value)
{
   environment_set(tsc, envir, symbol, value, 1);
}

#if !STANDALONE
void scheme_register_foreign_func(tr7_scheme_t tsc, scheme_registerable * sr)
{
   scheme_define(tsc, tsc->global_env, get_symbol(tsc, sr->name, 1), mk_foreign_func(tsc, sr->f));
}

void scheme_register_foreign_func_list(tr7_scheme_t tsc, scheme_registerable * list, int count)
{
   int i;
   for (i = 0; i < count; i++) {
      scheme_register_foreign_func(tsc, &list[i]);
   }
}

void save_from_C_call(tr7_scheme_t tsc)
{
   int n;
   tr7_t saved_data;
   tr7_t recents;

   recents = tr7_car(tsc->sink);
   n = min(tsc->recent_count, NRECENTS);
   while (n)
      recents = tr7_cons(tsc, tsc->recents[--n], recent);
   saved_data = tr7_cons(tsc, recents, tr7_cons(tsc, tsc->envir, tsc->dump));
   /* Push */
   tsc->c_nest = tr7_cons(tsc, saved_data, tsc->c_nest);
   /* Truncate the dump stack so TS will return here when done, not
      directly resume pre-C-call operations. */
   tsc->dump = tr7_NIL;
}

void restore_from_C_call(tr7_scheme_t tsc)
{
   tr7_t recents = tr7_caar(tsc->nest);
   while (!tr7_is_NIL(recents)) {
      push_recent_alloc(tsc, tr7_car(recents));
      recents = tr7_cdr(recents);
   }
   tr7_car(tsc->sink) = tr7_caar(tsc->c_nest);
   tsc->envir = cadar(tsc->c_nest);
   tsc->dump = tr7_cdr(cdar(tsc->c_nest));
   /* Pop */
   tsc->c_nest = tr7_cdr(tsc->c_nest);
}

/* "func" and "args" are assumed to be already eval'ed. */
tr7_t scheme_call(tr7_scheme_t tsc, tr7_t func, tr7_t args)
{
   int old_repl = tsc->interactive_repl;
   tsc->interactive_repl = 0;
   save_from_C_call(tsc);
   tsc->envir = tsc->global_env;
   tsc->args = args;
   tsc->code = func;
   tsc->retcode = 0;
   Eval_Cycle(tsc, OP_APPLY);
   tsc->interactive_repl = old_repl;
   restore_from_C_call(tsc);
   return tsc->value;
}

tr7_t scheme_eval(tr7_scheme_t tsc, tr7_t obj)
{
   int old_repl = tsc->interactive_repl;
   tsc->interactive_repl = 0;
   save_from_C_call(tsc);
   tsc->args = tr7_NIL;
   tsc->code = obj;
   tsc->retcode = 0;
   Eval_Cycle(tsc, OP_EVAL);
   tsc->interactive_repl = old_repl;
   restore_from_C_call(tsc);
   return tsc->value;
}

tr7_t scheme_apply0(tr7_scheme_t tsc, const char *procname)
{
   return scheme_eval(tsc, tr7_cons(tsc, get_symbol(tsc, procname, 1), tr7_NIL));
}


#endif

/* ========== Main ========== */

#if STANDALONE

#define banner "TinyR7 0.01"

#ifndef InitFile
#define InitFile "init.scm"
#endif

#if defined(__APPLE__) && !defined (OSX)
int main()
{
   extern MacTS_main(int argc, char **argv);
   char **argv;
   int argc = ccommand(&argv);
   MacTS_main(argc, argv);
   return 0;
}

int MacTS_main(int argc, char **argv)
{
#else
int main(int argc, char **argv)
{
#endif
   struct tr7_scheme tsc;
   FILE *fin = 0;
   char *file_name = InitFile;
   int retcode;
   int isfile = 1;

   tr7_set_argv(argv);
   if (argc == 1) {
      printf(banner);
   }
   if (argc == 2 && strcmp(argv[1], "-?") == 0) {
      printf("Usage: tr7 -?\n");
      printf("or:    tr7 [<file1> <file2> ...]\n");
      printf("followed by\n");
      printf("          -1 <file> [<arg1> <arg2> ...]\n");
      printf("          -c <Scheme commands> [<arg1> <arg2> ...]\n");
      printf("assuming that the executable is named tr7.\n");
      printf("Use - as filename for stdin.\n");
      return 0;
   }
   if (!scheme_init(&tsc, NULL)) {
      fprintf(stderr, "Could not initialize!\n");
      return 2;
   }
   setlinebuf(stdout);
   setlinebuf(stderr);
   tr7_set_standard_ports(&tsc);
   argv++;
   if (access(file_name, 0) != 0) {
      char *p = getenv("TR7INIT");
      if (p != 0) {
         file_name = p;
      }
   }
   do {
      if (strcmp(file_name, "-") == 0) {
         fin = stdin;
      }
      else if (strcmp(file_name, "-1") == 0 || strcmp(file_name, "-c") == 0) {
         isfile = file_name[1] == '1';
         tr7_set_argv(argv);
         file_name = *argv++;
         if (strcmp(file_name, "-") == 0) {
            fin = stdin;
         }
         else if (isfile) {
            fin = fopen(file_name, "r");
         }
         while (*argv) argv++;
      }
      else {
         fin = fopen(file_name, "r");
      }
      if (isfile && fin == 0) {
         fprintf(stderr, "Could not open file %s\n", file_name);
      }
      else {
         if (isfile) {
            scheme_load_named_file(&tsc, fin, file_name);
         }
         else {
            scheme_load_string(&tsc, file_name);
         }
         if (!isfile || fin != stdin) {
            if (tsc.retcode != 0) {
               fprintf(stderr, "Errors encountered reading %s\n", file_name);
            }
            if (isfile) {
               fclose(fin);
            }
         }
      }
      file_name = *argv++;
   } while (file_name != 0);
   if (argc == 1) {
      scheme_load_named_file(&tsc, stdin, 0);
   }
   retcode = tsc.retcode;
   scheme_deinit(&tsc);

   return retcode;
}

#endif

/*
Local variables:
c-file-style: "k&r"
indent: -kr -nut -i3 -l200 -br -nce
End:
vim: noai ts=3 sw=3 expandtab
*/
