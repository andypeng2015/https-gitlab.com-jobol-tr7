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
#ifndef STANDALONE              /* If used as standalone interpreter */
#define STANDALONE 1
#endif

#ifndef _MSC_VER
#define USE_STRCASECMP 1
#ifndef USE_STRLWR
#define USE_STRLWR 1
#endif
#define SCHEME_EXPORT
#else
#define USE_STRCASECMP 0
#define USE_STRLWR 0
#ifdef _SCHEME_SOURCE
#define SCHEME_EXPORT __declspec(dllexport)
#else
#define SCHEME_EXPORT __declspec(dllimport)
#endif
#endif

#if USE_NO_FEATURES
#define USE_MATH 0
#define USE_ASCII_NAMES 0
#define USE_STRING_PORTS 0
#define USE_ERROR_HOOK 0
#define USE_TRACING 0
#define USE_COLON_HOOK 0
#define USE_DL 0
#define USE_PLIST 0
#endif

/*
 * Leave it defined if you want continuations, and also for the Sharp Zaurus.
 * Undefine it if you only care about faster speed and not strict Scheme compatibility.
 */
#if USE_DL
#define USE_INTERFACE 1
#endif


#ifndef USE_MATH                /* If math support is needed */
#define USE_MATH 1
#endif

#ifndef USE_ASCII_NAMES         /* If extended escaped characters are needed */
#define USE_ASCII_NAMES 1
#endif

#ifndef USE_STRING_PORTS        /* Enable string ports */
#define USE_STRING_PORTS 1
#endif

#ifndef USE_TRACING
#define USE_TRACING 1
#endif

#ifndef USE_PLIST
#define USE_PLIST 1
#endif

/* To force system errors through user-defined error handling (see *error-hook*) */
#ifndef USE_ERROR_HOOK
#define USE_ERROR_HOOK 1
#endif

#ifndef USE_COLON_HOOK          /* Enable qualified qualifier */
#define USE_COLON_HOOK 1
#endif

#ifndef USE_STRCASECMP          /* stricmp for Unix */
#define USE_STRCASECMP 0
#endif

#ifndef USE_STRLWR
#define USE_STRLWR 1
#endif

#ifndef STDIO_ADDS_CR           /* Define if DOS/Windows */
#define STDIO_ADDS_CR 0
#endif

#ifndef INLINE
#define INLINE
#endif

#ifndef USE_INTERFACE
#define USE_INTERFACE 1
#endif

#ifndef SHOW_ERROR_LINE         /* Show error line in file */
#define SHOW_ERROR_LINE 1
#endif

/*****************************************************************************/
/* basic tools */

#define p2i(t)            ((intptr_t)(t))
#define i2p(i)            ((void*)(intptr_t)(i))

/*****************************************************************************/
/* defining tr7_t type */

#define TYPE_TR7_ORIGIN  1
#define TYPE_TR7_INTPTR  2      /* weak but goal at the end */

#define TYPE_TR7 TYPE_TR7_ORIGIN
//#define TYPE_TR7 TYPE_TR7_INTPTR

   typedef struct cell *cell_t;

#if TYPE_TR7 == TYPE_TR7_INTPTR
   typedef intptr_t tr7_t;
#else
   typedef cell_t tr7_t;
#endif

#define i2tr7(i)          ((tr7_t)i2p(i))
#define tr7eq(a,b)        ((a) == (b))

/*****************************************************************************/
/* kinding tr7 */

#define TR7_WIDTH_KIND     3    /* bit count for mask of kinds */
#define TR7_MASK_KIND      0x07 /* mask for the kinds */

#define TR7_KIND_PAIR      0x00 /* pair */
#define TR7_KIND_SPECIAL   0x01 /* specials */
#define TR7_KIND_CELL      0x02 /* a cell kinds */
#define TR7_KIND_EINT      0x03 /* even integers */
#define TR7_KIND_REAL      0x04 /* real */
#define TR7_KIND_CHAR      0x05 /* char (optional, if not defined becomes VSP4)*/
#define TR7_KIND_RESERVED  0x06 /* ? */
#define TR7_KIND_OINT      0x07 /* odd integers */

#define tr7_kind(t)       (p2i(t) & TR7_MASK_KIND)
#define tr7_value_sh(t)   (p2i(t) >> TR7_WIDTH_KIND)
#define tr7_value_eq(t)   (p2i(t) & ~(intptr_t)TR7_MASK_KIND)
#define tr7_make_sh(v,k)  i2tr7(((intptr_t)(v) << TR7_WIDTH_KIND) | (intptr_t)(k))
#define tr7_make_eq(v,k)  i2tr7((intptr_t)(v) | (intptr_t)(k))

#define tr7_is_kind(t,k)  (tr7_kind(t) == (k))

/*****************************************************************************/
/* kind group of: singleton NIL */

#define TR7_NIL           (0x00)
#define tr7_NIL           i2tr7(TR7_NIL)
#define tr7_is_nil(t)     (p2i(t) == TR7_NIL)

/*****************************************************************************/
/* kind group of: pointers */

#define TR7_MASK_PTR       0x01 /* mask for pointers */
#define TR7_PTR            0x00 /* masked value for pointers */

#define tr7_is_ptr(t)     ((p2i(t) & TR7_MASK_PTR) == TR7_PTR)
#define tr7_ptr_value(t)  ((void*)tr7_value_eq(t))
#define tr7_make_ptr(p,k) tr7_make_eq(p,k)

/*****************************************************************************/
/* kind group of: integers */

#define TR7_WIDTH_INT      2
#define TR7_MASK_INT       0x03 /* mask for integers */
#define TR7_INT            0x03 /* masked value for integers */

#define tr7_is_int(t)     ((p2i(t) & TR7_MASK_INT) == TR7_INT)
#define tr7_int_value(t)  (p2i(t) >> TR7_WIDTH_INT)
#define tr7_make_int(v)   tr7_make_eq((v) << TR7_WIDTH_INT, TR7_INT)

/*****************************************************************************/
/* kind group of: definition of very special (VSP) true, false, eof, proc, char, ... */

#define TR7_MASK_VSP      (0x38 | TR7_MASK_KIND)
#define TR7_WIDTH_VSP     (3 + TR7_WIDTH_KIND)

#define TR7_VSP_0         (0x00 | TR7_KIND_SPECIAL)
#define TR7_VSP_1         (0x08 | TR7_KIND_SPECIAL)
#define TR7_VSP_2         (0x10 | TR7_KIND_SPECIAL)
#define TR7_VSP_3         (0x18 | TR7_KIND_SPECIAL)
#define TR7_VSP_4         (0x20 | TR7_KIND_SPECIAL)
#define TR7_VSP_5         (0x28 | TR7_KIND_SPECIAL)
#define TR7_VSP_6         (0x30 | TR7_KIND_SPECIAL)
#define TR7_VSP_7         (0x38 | TR7_KIND_SPECIAL)

#define TR7_FALSE         TR7_VSP_0
#define TR7_TRUE          TR7_VSP_1
#define TR7_EOF           TR7_VSP_2

#define tr7_FALSE         i2tr7(TR7_FALSE)
#define tr7_TRUE          i2tr7(TR7_TRUE)
#define tr7_EOF           i2tr7(TR7_EOF)

#define tr7_is_false(t)   (p2i(t) == TR7_FALSE)
#define tr7_is_true(t)    (p2i(t) == TR7_TRUE)
#define tr7_is_boolean(t) (tr7_is_false(t) || tr7_is_true(t))

#define tr7_is_eof(t)     (p2i(t) == TR7_EOF)

/*****************************************************************************/
/* kind group of: proc */

#define TR7_MASK_PROC     TR7_MASK_VSP
#define TR7_WIDTH_PROC    TR7_WIDTH_VSP
#define TR7_PROC          TR7_VSP_3

#define tr7_is_proc(t)    ((p2i(t) & TR7_MASK_PROC) == TR7_PROC)
#define tr7_proc_value(t) (p2i(t) >> TR7_WIDTH_PROC)
#define tr7_make_proc(v)  tr7_make_eq((v) << TR7_WIDTH_PROC, TR7_PROC)

/*****************************************************************************/
/* kind group of: characters */

#if defined(TR7_KIND_CHAR)
#  define TR7_MASK_CHAR     TR7_MASK_KIND
#  define TR7_WIDTH_CHAR    TR7_WIDTH_KIND
#  define TR7_CHAR          TR7_KIND_CHAR
#else
#  define TR7_MASK_CHAR     TR7_MASK_VSP
#  define TR7_WIDTH_CHAR    TR7_WIDTH_VSP
#  define TR7_CHAR          TR7_VSP_4
#endif

#define tr7_is_char(t)    ((p2i(t) & TR7_MASK_CHAR) == TR7_CHAR)
#define tr7_char_value(t) (p2i(t) >> TR7_WIDTH_CHAR)
#define tr7_make_char(v)  tr7_make_eq((v) << TR7_WIDTH_CHAR, TR7_CHAR)

/*****************************************************************************/
/* kind group of: real */

#define tr7_is_real(t)    tr7_is_kind(t, TR7_KIND_REAL)
#define tr7_real_value(t) ((struct cell*)tr7_ptr_value(t))
#define tr7_make_real(p)  tr7_make_ptr(p,TR7_KIND_REAL)

/*****************************************************************************/
/* kind group of: pair */

#define tr7_is_pair(t)    tr7_is_kind(t, TR7_KIND_PAIR)
#if TR7_KIND_PAIR
#define tr7_pair_value(t) ((struct cell*)tr7_ptr_value(t))
#define tr7_make_pair(p)  tr7_make_ptr(p,TR7_KIND_PAIR)
#else
#define tr7_pair_value(t) ((struct cell*)(t))
#define tr7_make_pair(p)  ((tr7_t)(p))
#endif

/*****************************************************************************/
/* kind group of: cell */

#define tr7_is_cell(t)    tr7_is_kind(t, TR7_KIND_CELL)
#define tr7_cell_value(t) ((struct cell*)tr7_ptr_value(t))
#define tr7_make_cell(p)  tr7_make_ptr(p,TR7_KIND_CELL)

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
   typedef void *(*func_alloc)(size_t);
   typedef void (*func_dealloc)(void *);

   SCHEME_EXPORT scheme *scheme_init_new(void);
   SCHEME_EXPORT scheme *scheme_init_new_custom_alloc(func_alloc malloc, func_dealloc free);
   SCHEME_EXPORT int scheme_init(scheme * sc);
   SCHEME_EXPORT int scheme_init_custom_alloc(scheme * sc, func_alloc, func_dealloc);
   SCHEME_EXPORT void scheme_deinit(scheme * sc);
   void scheme_set_input_port_file(scheme * sc, FILE * fin);
   void scheme_set_input_port_string(scheme * sc, char *start, char *past_the_end);
   SCHEME_EXPORT void scheme_set_output_port_file(scheme * sc, FILE * fin);
   void scheme_set_output_port_string(scheme * sc, char *start, char *past_the_end);
   SCHEME_EXPORT void scheme_load_file(scheme * sc, FILE * fin);
   SCHEME_EXPORT void scheme_load_named_file(scheme * sc, FILE * fin, const char *filename);
   SCHEME_EXPORT void scheme_load_string(scheme * sc, const char *cmd);
   SCHEME_EXPORT tr7_t scheme_apply0(scheme * sc, const char *procname);
   SCHEME_EXPORT tr7_t scheme_call(scheme * sc, tr7_t func, tr7_t args);
   SCHEME_EXPORT tr7_t scheme_eval(scheme * sc, tr7_t obj);
   void scheme_set_external_data(scheme * sc, void *p);
   SCHEME_EXPORT void scheme_define(scheme * sc, tr7_t env, tr7_t symbol, tr7_t value);

   typedef tr7_t(*foreign_func) (scheme *, tr7_t);

   tr7_t _cons(scheme * sc, tr7_t a, tr7_t b);
   tr7_t mk_integer(scheme * sc, long num);
   tr7_t mk_real(scheme * sc, double num);
   tr7_t get_symbol(scheme * sc, const char *name);
   tr7_t gensym(scheme * sc);
   tr7_t mk_string(scheme * sc, const char *str);
   tr7_t mk_counted_string(scheme * sc, const char *str, int len);
   tr7_t mk_empty_string(scheme * sc, int len, char fill);
   tr7_t mk_character(int c);
   tr7_t mk_foreign_func(scheme * sc, foreign_func f);
   void putstr(scheme * sc, const char *s);
   int list_length(tr7_t a);
   int eqv(tr7_t a, tr7_t b);


#if USE_INTERFACE
   struct scheme_interface {
      void (*scheme_define)(scheme * sc, tr7_t env, tr7_t symbol, tr7_t value);
       tr7_t(*cons) (scheme * sc, tr7_t a, tr7_t b);
       tr7_t(*immutable_cons) (scheme * sc, tr7_t a, tr7_t b);
       tr7_t(*reserve_cells) (scheme * sc, int n);
       tr7_t(*mk_integer) (scheme * sc, long num);
       tr7_t(*mk_real) (scheme * sc, double num);
       tr7_t(*get_symbol) (scheme * sc, const char *name);
       tr7_t(*gensym) (scheme * sc);
       tr7_t(*mk_string) (scheme * sc, const char *str);
       tr7_t(*mk_counted_string) (scheme * sc, const char *str, int len);
       tr7_t(*mk_character) (int c);
       tr7_t(*mk_vector) (scheme * sc, int len);
       tr7_t(*mk_foreign_func) (scheme * sc, foreign_func f);
      void (*putstr)(scheme * sc, const char *s);
      void (*putcharacter)(scheme * sc, int c);

      int (*is_string)(tr7_t p);
      char *(*string_value)(tr7_t p);
      int (*is_number)(tr7_t p);
       num(*nvalue) (tr7_t p);
      long (*ivalue)(tr7_t p);
      double (*rvalue)(tr7_t p);
      int (*is_integer)(tr7_t p);
      int (*is_real)(tr7_t p);
      int (*is_character)(tr7_t p);
      int (*charvalue)(tr7_t p);
      int (*is_list)(tr7_t p);
      int (*is_vector)(tr7_t p);
      int (*list_length)(tr7_t vec);
      long (*vector_length)(tr7_t vec);
      void (*fill_vector)(tr7_t vec, tr7_t elem);
       tr7_t(*vector_elem) (tr7_t vec, int ielem);
       tr7_t(*set_vector_elem) (tr7_t vec, int ielem, tr7_t newel);
      int (*is_port)(tr7_t p);

      int (*is_pair)(tr7_t p);
       tr7_t(*pair_car) (tr7_t p);
       tr7_t(*pair_cdr) (tr7_t p);
       tr7_t(*set_car) (tr7_t p, tr7_t q);
       tr7_t(*set_cdr) (tr7_t p, tr7_t q);

      int (*is_symbol)(tr7_t p);
      char *(*symname)(tr7_t p);

      int (*is_syntax)(tr7_t p);
      int (*is_proc)(tr7_t p);
      int (*is_foreign)(tr7_t p);
      char *(*syntaxname)(tr7_t p);
      int (*is_closure)(tr7_t p);
      int (*is_macro)(tr7_t p);
       tr7_t(*closure_code) (tr7_t p);
       tr7_t(*closure_env) (tr7_t p);

      int (*is_continuation)(tr7_t p);
      int (*is_promise)(tr7_t p);
      int (*is_environment)(tr7_t p);
      int (*is_immutable)(tr7_t p);
      void (*setimmutable)(tr7_t p);
      void (*load_file)(scheme * sc, FILE * fin);
      void (*load_string)(scheme * sc, const char *input);
   };
#endif

#if !STANDALONE
   typedef struct scheme_registerable {
      foreign_func f;
      const char *name;
   } scheme_registerable;

   void scheme_register_foreign_func_list(scheme * sc, scheme_registerable * list, int n);

#endif                          /* !STANDALONE */

#ifdef __cplusplus
}
#endif
#endif
/*
Local variables:
c-file-style: "k&r"
End:
*/
