/* SCHEME.H */

#ifndef _SCHEME_H
#define _SCHEME_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Default values for #define'd symbols
 */
#ifndef STANDALONE       /* If used as standalone interpreter */
# define STANDALONE 1
#endif

#ifndef _MSC_VER
# define USE_STRCASECMP 1
# ifndef USE_STRLWR
#   define USE_STRLWR 1
# endif
# define SCHEME_EXPORT
#else
# define USE_STRCASECMP 0
# define USE_STRLWR 0
# ifdef _SCHEME_SOURCE
#  define SCHEME_EXPORT __declspec(dllexport)
# else
#  define SCHEME_EXPORT __declspec(dllimport)
# endif
#endif

#if USE_NO_FEATURES
# define USE_MATH 0
# define USE_ASCII_NAMES 0
# define USE_STRING_PORTS 0
# define USE_ERROR_HOOK 0
# define USE_TRACING 0
# define USE_COLON_HOOK 0
# define USE_DL 0
# define USE_PLIST 0
#endif

/*
 * Leave it defined if you want continuations, and also for the Sharp Zaurus.
 * Undefine it if you only care about faster speed and not strict Scheme compatibility.
 */
#define USE_SCHEME_STACK

#if USE_DL
# define USE_INTERFACE 1
#endif


#ifndef USE_MATH         /* If math support is needed */
# define USE_MATH 1
#endif

#ifndef USE_ASCII_NAMES  /* If extended escaped characters are needed */
# define USE_ASCII_NAMES 1
#endif

#ifndef USE_STRING_PORTS      /* Enable string ports */
# define USE_STRING_PORTS 1
#endif

#ifndef USE_TRACING
# define USE_TRACING 1
#endif

#ifndef USE_PLIST
# define USE_PLIST 1
#endif

/* To force system errors through user-defined error handling (see *error-hook*) */
#ifndef USE_ERROR_HOOK
# define USE_ERROR_HOOK 1
#endif

#ifndef USE_COLON_HOOK   /* Enable qualified qualifier */
# define USE_COLON_HOOK 1
#endif

#ifndef USE_STRCASECMP   /* stricmp for Unix */
# define USE_STRCASECMP 0
#endif

#ifndef USE_STRLWR
# define USE_STRLWR 1
#endif

#ifndef STDIO_ADDS_CR    /* Define if DOS/Windows */
# define STDIO_ADDS_CR 0
#endif

#ifndef INLINE
# define INLINE
#endif

#ifndef USE_INTERFACE
# define USE_INTERFACE 1
#endif

#ifndef SHOW_ERROR_LINE   /* Show error line in file */
# define SHOW_ERROR_LINE 1
#endif

/*****************************************************************************/

#define TYPE_TR7_ORIGIN  1
#define TYPE_TR7_UNION   2 /* strict but don't work, to be used for debigging */
#define TYPE_TR7_INTPTR  3 /* weak but goal at the end */

//#define TYPE_TR7 TYPE_TR7_ORIGIN
#define TYPE_TR7 TYPE_TR7_UNION
//#define TYPE_TR7 TYPE_TR7_INTPTR

typedef struct cell *cell_t;

#if TYPE_TR7 == TYPE_TR7_UNION
typedef union {
	struct cell *cell;
	intptr_t any;
} tr7_t;
#elif TYPE_TR7 == TYPE_TR7_INTPTR
typedef intptr_t tr7_t;
#else
typedef cell_t tr7_t;
#endif

#if TYPE_TR7 == TYPE_TR7_UNION
static inline tr7_t  tr7of(cell_t cell) { tr7_t r; r.cell = cell; return r; }
static inline cell_t cellof(tr7_t tr7) { return tr7.cell; }
#define tr7eq(a,b)   ((a).any == (b).any)
#else
#  define tr7of(p)   ((tr7_t)(p))
#  define cellof(t)  ((struct cell*)(t))
#  define tr7eq(a,b) ((a) == (b))
#endif

/*****************************************************************************/

/* num, for generic arithmetic */
typedef struct num {
     char is_fixnum;
     union {
          long ivalue;
          double rvalue;
     } value;
} num;


typedef struct scheme scheme;
typedef void * (*func_alloc)(size_t);
typedef void (*func_dealloc)(void *);

SCHEME_EXPORT scheme *scheme_init_new(void);
SCHEME_EXPORT scheme *scheme_init_new_custom_alloc(func_alloc malloc, func_dealloc free);
SCHEME_EXPORT int scheme_init(scheme *sc);
SCHEME_EXPORT int scheme_init_custom_alloc(scheme *sc, func_alloc, func_dealloc);
SCHEME_EXPORT void scheme_deinit(scheme *sc);
void scheme_set_input_port_file(scheme *sc, FILE *fin);
void scheme_set_input_port_string(scheme *sc, char *start, char *past_the_end);
SCHEME_EXPORT void scheme_set_output_port_file(scheme *sc, FILE *fin);
void scheme_set_output_port_string(scheme *sc, char *start, char *past_the_end);
SCHEME_EXPORT void scheme_load_file(scheme *sc, FILE *fin);
SCHEME_EXPORT void scheme_load_named_file(scheme *sc, FILE *fin, const char *filename);
SCHEME_EXPORT void scheme_load_string(scheme *sc, const char *cmd);
SCHEME_EXPORT tr7_t scheme_apply0(scheme *sc, const char *procname);
SCHEME_EXPORT tr7_t scheme_call(scheme *sc, tr7_t func, tr7_t args);
SCHEME_EXPORT tr7_t scheme_eval(scheme *sc, tr7_t obj);
void scheme_set_external_data(scheme *sc, void *p);
SCHEME_EXPORT void scheme_define(scheme *sc, tr7_t env, tr7_t symbol, tr7_t value);

typedef tr7_t (*foreign_func)(scheme *, tr7_t);

tr7_t _cons(scheme *sc, tr7_t a, tr7_t b, int immutable);
tr7_t mk_integer(scheme *sc, long num);
tr7_t mk_real(scheme *sc, double num);
tr7_t mk_symbol(scheme *sc, const char *name);
tr7_t gensym(scheme *sc);
tr7_t mk_string(scheme *sc, const char *str);
tr7_t mk_counted_string(scheme *sc, const char *str, int len);
tr7_t mk_empty_string(scheme *sc, int len, char fill);
tr7_t mk_character(scheme *sc, int c);
tr7_t mk_foreign_func(scheme *sc, foreign_func f);
void putstr(scheme *sc, const char *s);
int list_length(scheme *sc, tr7_t a);
int eqv(tr7_t a, tr7_t b);


#if USE_INTERFACE
struct scheme_interface {
  void (*scheme_define)(scheme *sc, tr7_t env, tr7_t symbol, tr7_t value);
  tr7_t (*cons)(scheme *sc, tr7_t a, tr7_t b);
  tr7_t (*immutable_cons)(scheme *sc, tr7_t a, tr7_t b);
  tr7_t (*reserve_cells)(scheme *sc, int n);
  tr7_t (*mk_integer)(scheme *sc, long num);
  tr7_t (*mk_real)(scheme *sc, double num);
  tr7_t (*mk_symbol)(scheme *sc, const char *name);
  tr7_t (*gensym)(scheme *sc);
  tr7_t (*mk_string)(scheme *sc, const char *str);
  tr7_t (*mk_counted_string)(scheme *sc, const char *str, int len);
  tr7_t (*mk_character)(scheme *sc, int c);
  tr7_t (*mk_vector)(scheme *sc, int len);
  tr7_t (*mk_foreign_func)(scheme *sc, foreign_func f);
  void (*putstr)(scheme *sc, const char *s);
  void (*putcharacter)(scheme *sc, int c);

  int (*is_string)(tr7_t p);
  char *(*string_value)(tr7_t p);
  int (*is_number)(tr7_t p);
  num (*nvalue)(tr7_t p);
  long (*ivalue)(tr7_t p);
  double (*rvalue)(tr7_t p);
  int (*is_integer)(tr7_t p);
  int (*is_real)(tr7_t p);
  int (*is_character)(tr7_t p);
  int (*charvalue)(tr7_t p);
  int (*is_list)(scheme *sc, tr7_t p);
  int (*is_vector)(tr7_t p);
  int (*list_length)(scheme *sc, tr7_t vec);
  long (*vector_length)(tr7_t vec);
  void (*fill_vector)(tr7_t vec, tr7_t elem);
  tr7_t (*vector_elem)(tr7_t vec, int ielem);
  tr7_t (*set_vector_elem)(tr7_t vec, int ielem, tr7_t newel);
  int (*is_port)(tr7_t p);

  int (*is_pair)(tr7_t p);
  tr7_t (*pair_car)(tr7_t p);
  tr7_t (*pair_cdr)(tr7_t p);
  tr7_t (*set_car)(tr7_t p, tr7_t q);
  tr7_t (*set_cdr)(tr7_t p, tr7_t q);

  int (*is_symbol)(tr7_t p);
  char *(*symname)(tr7_t p);

  int (*is_syntax)(tr7_t p);
  int (*is_proc)(tr7_t p);
  int (*is_foreign)(tr7_t p);
  char *(*syntaxname)(tr7_t p);
  int (*is_closure)(tr7_t p);
  int (*is_macro)(tr7_t p);
  tr7_t (*closure_code)(tr7_t p);
  tr7_t (*closure_env)(tr7_t p);

  int (*is_continuation)(tr7_t p);
  int (*is_promise)(tr7_t p);
  int (*is_environment)(tr7_t p);
  int (*is_immutable)(tr7_t p);
  void (*setimmutable)(tr7_t p);
  void (*load_file)(scheme *sc, FILE *fin);
  void (*load_string)(scheme *sc, const char *input);
};
#endif

#if !STANDALONE
typedef struct scheme_registerable
{
  foreign_func  f;
  const char *  name;
}
scheme_registerable;

void scheme_register_foreign_func_list(scheme * sc,
                                       scheme_registerable * list,
                                       int n);

#endif /* !STANDALONE */

#ifdef __cplusplus
}
#endif

#endif


/*
Local variables:
c-file-style: "k&r"
End:
*/
