/* TR7.H */

#ifndef _TR7_H
#define _TR7_H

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
#  define USE_STRCASECMP 1
#  ifndef USE_STRLWR
#    define USE_STRLWR 1
#  endif
#  define TR7_EXPORT
#else
#  define USE_STRCASECMP 0
#  define USE_STRLWR 0
#  ifdef TR7_SOURCE
#    define TR7_EXPORT __declspec(dllexport)
#  else
#    define TR7_EXPORT __declspec(dllimport)
#  endif
#endif

#if USE_NO_FEATURES
#  define USE_MATH 0
#  define USE_ASCII_NAMES 0
#  define USE_ERROR_HOOK 0
#  define USE_TRACING 0
#  define USE_DL 0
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

#ifndef USE_TRACING
#define USE_TRACING 1
#endif

/* To force system errors through user-defined error handling (see *error-hook*) */
#ifndef USE_ERROR_HOOK
#define USE_ERROR_HOOK 1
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

#ifndef USE_INTERFACE
#define USE_INTERFACE 1
#endif

#ifndef SHOW_ERROR_LINE         /* Show error line in file */
#define SHOW_ERROR_LINE 1
#endif


/*
*****************************************************************************
* Defining tr7_t types
* --------------------
*
* The basic public type exposed by TR7 is tr7_t.
*
* TR7 manages many different kind of values: characters, atoms, strings,
* numbers, pairs, ... To achieve it, the most important types
* for TR7 are: tr7_t, tr7_pair_t, tr7_cell_t, tr7_double_t
*
* Within TR7, tr7_pair_t is a pointer to a pair (a pair in the common scheme
* meaning, i.e. a pair of values). A tr7_cell_t is a pointer to one of the
* internal data used by tr7. A tr7_double_t is a pointer to a double.
*/
typedef struct tr7_pair *tr7_pair_t;
typedef union tr7_cell *tr7_cell_t;
typedef double *tr7_double_t;
/*
* A tr7_t value is a pointer with encoded low bits, a common technic
* to save memory and bits. And saving memory and bits a good thing no?
*
* The bad thing is that in most cases accessing the memory referenced
* directly using the pointer is just not possible!
*
* For that reason, defining tr7_t as a pointer is a bad idea. So
* tr7_t is defined as a signed integer of the size of a pointer.
*
* But using integer instead of pointers can be an issue when debugging
* internals of TR7. A tiny help in some case is to in fact declare that
* tr7_t is a pointer to a pair. Pair are of common use and, consequently,
* are the tartget of plain pointers.
* In that case, you can define TR7_WANT_DEBUG_POINTER like below:
*
#define TR7_WANT_DEBUG_POINTER 1
*
* But be aware it will makes many pointers irrevelant and unaligned.
* It is not so good in fact...
*/
#if !TR7_WANT_DEBUG_POINTER
typedef intptr_t tr7_t;     /* normal case */
#else
typedef tr7_pair_t tr7_t;
#endif
/*
* Managing to cast pointer and integer is obvious in assembly language
* and easy in C. But to enlight the code, improve its resilience and
* allow to have pointers to cells instead of integers, the below
* macros are used to cast:
*
* tr72i(t): casts a tr7_t value 't' to a intptr_t value
* i2tr7(i): casts a intptr_t value 'i' to a tr7_t value
* tr72u(t): casts a tr7_t value 't' to a uintptr_t value
* u2tr7(u): casts a uintptr_t value 'u' to a tr7_t value
* tr7eq(a,b): returns a boolean value true if a==b
*/
#define tr72i(t)          ((intptr_t)(t))
#define i2tr7(i)          ((tr7_t)(intptr_t)(i))
#define tr72u(t)          ((uintptr_t)(t))
#define u2tr7(u)          ((tr7_t)(uintptr_t)(u))
#define tr7eq(a,b)        ((a) == (b))
/*
*****************************************************************************
*
* As written above, tr7_t use the lower bits of a pointer compatible integer
* to encode the kind of data it represent.
*
* The count of bits used is fixed to 3.
*
* Using 3 bits is not worrying on 64 bits processors because the natural
* alignemnt of pointers is 8 bytes, implying that the 3 least significants
* bits are 0.
*
* However, on 32 bits processors, the natural alignment of 4 bytes let
* only 2 least significant bits. But tr7 takes care of that issue and
* ensures that underlying pointers are aligned on 8 bytes boundaries.
* Note that the alignement on 8 byte is natural for doubles but not guaranteed.
* But take care of it if you intend to forge your own tr7_t values.
*/
#define TR7_WIDTH_KIND     3   /* bit count for mask of kinds */
#define TR7_MASK_KIND      007 /* mask for the kinds */
/*
* (*MINOR NOTE* The above definitions are respecting a rule in naming
* for TR7: the width or the mask prefixes the name attributed. Then
* the name can be used as prefix for its values, as below)
*
* A tr7 value is made of:
*   - a kind on its 3 lower bits
*   - a value on its 29 or 61 upper bits
*
* The 3 least bits are representing 8 values. This values are
* attributed as below:
*/
#define TR7_KIND_PAIR      000 /* pointer to a pair or NIL */
#define TR7_KIND_EINT      001 /* even integers */
#define TR7_KIND_CELL      002 /* pointer to a cell */
#define TR7_KIND_SPECIAL   003 /* special cases */
#define TR7_KIND_DOUBLE    004 /* pointer to a double */
#define TR7_KIND_OINT      005 /* odd integers (must be 4 + TR7_KIND_EINT) */
#define TR7_KIND_SPARE1    006 /* spare pointer */
#define TR7_KIND_SPARE2    007 /* spare value */
/*
* When interpreting the meaning of a value, it is important to distinguish
* between values that must be shifted and values that dont must not
* be shifted.
*
* To help manipulating TR7 values the following macro are defined.
*
* tr7_kind(t): returns a intptr_t equals to the kind of tr7 value t
* tr7_is_kind(t,k): return true if kind of tr7 value t is k
* tr7_value_sh(t): returns a intptr_t equals to the value after shift
* tr7_value_eq(t): returns a intptr_t equals to the value not shifted
*                  with the 3 least bits equal to 0
* tr7_make_sh(v,k): make a tr7 of kind k and value v shifted
* tr7_make_eq(v,k): make a tr7 of kind k and value v
*                   !WARNING! for tr7_make_eq the 3 lower bits of v
*                   MUST be zero
*/
#define tr7_kind(t)       (tr72i(t) & TR7_MASK_KIND)
#define tr7_is_kind(t,k)  (tr7_kind(t) == (k))
#define tr7_value_sh(t)   (tr72i(t) >> TR7_WIDTH_KIND)
#define tr7_value_eq(t)   (tr72i(t) & ~(intptr_t)TR7_MASK_KIND)
#define tr7_make_sh(v,k)  i2tr7(((intptr_t)(v) << TR7_WIDTH_KIND) | (intptr_t)(k))
#define tr7_make_eq(v,k)  i2tr7((intptr_t)(v) | (intptr_t)(k))
/*
*****************************************************************************
*
* The lower bit tells if the value is a pointer or not.
*
* If lower bit is 0 this is a pointer
* If lower bit is 1 the value is not a pointer
*
* tr7_is_ptr(t): returns a boolean true if the tr7 value t is a pointer
* tr7_is_ptr_kind(t,k): returns true if the tr7 value t is of kind k and not
*                       NULL
* tr7_to_ptr(t,k): returns the void* given by the tr7 value t of kind k
* tr7_as_ptr(t,k): returns the void* given by the tr7 value t if of the given
*                  kind k, or otherwise returns NULL
* tr7_from_ptr(p,k): returns the tr7_t value for the pointer p of kind k
*/
#define TR7_WIDTH_PTR        1    /* count of bit used to identify pointers */
#define TR7_MASK_PTR         001 /* mask for identifying pointers */
#define TR7_TAG_PTR          000 /* value identifying pointers */

#define tr7_is_ptr(t)        ((tr72i(t) & TR7_MASK_PTR) == TR7_TAG_PTR)
#define tr7_is_ptr_kind(t,k) (tr7_is_kind(t,k) \
                                 && ((k) != 0 || ((void*)(t)) != NULL))
#define tr7_to_ptr(t,k)      ((void*)((k) ? tr7_value_eq(t) : tr72i(t)))
#define tr7_as_ptr(t,k)      (tr7_kind(t) == (k) ? tr7_to_ptr(t,k) : NULL)
#define tr7_from_ptr(p,k)    tr7_make_eq(p,k)
/*
*****************************************************************************
*
* Macros for manipulating pairs, tr7_t value wraps a pointer to a pair
*
* tr7_is_pair(t): returns a boolean true if the tr7 value t points a pair
* tr7_to_pair(t): returns the tr_pair_t (pointer to pair) of the tr7 value t
* tr7_as_pair(t): returns the tr7_pair_t of the tr7 value t if of the kind
*                 pair, or otherwise, if t isn't a pair, returns NULL
* tr7_from_pair(p): returns the tr7_t value for the pointer p
*/
#define tr7_is_pair(t)    tr7_is_ptr_kind(t,TR7_KIND_PAIR)
#define tr7_to_pair(t)    ((tr7_pair_t)tr7_to_ptr(t,TR7_KIND_PAIR))
#define tr7_as_pair(t)    ((tr7_pair_t)tr7_as_ptr(t,TR7_KIND_PAIR))
#define tr7_from_pair(p)  tr7_from_ptr(p,TR7_KIND_PAIR)
/*
*****************************************************************************
*
* Within the pairs, a special pair is used for NIL: the value zero aka the
* pointeur null.
*/
#define tr7_NIL           tr7_from_pair(0)
#define tr7_is_NIL(t)     tr7eq(t,tr7_NIL)
/*
*****************************************************************************
*
* Macros for manipulating cells, tr7_t value wraps a pointer to a cell
*
* tr7_is_cell(t): returns a boolean true if the tr7 value t points a cell
* tr7_to_cell(t): returns the tr_cell_t (pointer to cell) of the tr7 value t
* tr7_as_pair(t): returns the tr7_cell_t of the tr7 value t if of the kind
*                 cell, or otherwise, if t isn't a cell, returns NULL
* tr7_from_cell(p): returns the tr7_t value for the pointer p
*/
#define tr7_is_cell(t)    tr7_is_ptr_kind(t,TR7_KIND_CELL)
#define tr7_to_cell(t)    ((tr7_cell_t)tr7_to_ptr(t,TR7_KIND_CELL))
#define tr7_as_cell(t)    ((tr7_cell_t)tr7_as_ptr(t,TR7_KIND_CELL))
#define tr7_from_cell(p)  tr7_from_ptr(p,TR7_KIND_CELL)
/*
*****************************************************************************
*
* Macros for manipulating reals, tr7_t value wraps a pointer to a double
*
* tr7_is_double(t): returns a boolean true if the tr7 value t points a double
* tr7_to_double(t): returns the tr_real_t (pointer to double) of the tr7 value t
* tr7_as_double(t): returns the tr7_double_t of the tr7 value t if of the kind
*                 real, or otherwise, if t isn't a real, returns NULL
* tr7_from_double(p): returns the tr7_t value for the pointer p
*/
#define tr7_is_double(t)    tr7_is_ptr_kind(t,TR7_KIND_DOUBLE)
#define tr7_to_double(t)    ((tr7_double_t)tr7_to_ptr(t,TR7_KIND_DOUBLE))
#define tr7_as_double(t)    ((tr7_double_t)tr7_as_ptr(t,TR7_KIND_DOUBLE))
#define tr7_from_double(p)  tr7_from_ptr(p,TR7_KIND_DOUBLE)
/*
*****************************************************************************
*
* Integers use 2 kinds, this let one more bit for encoding integer values,
* leading integer values of 30 or 62 bits depending on the target.
* For this reason, the equality 4 == TR7_KIND_OINT - TR7_KIND_EINT
* must be kept.
*
* For performance, it is needed to define a sub class of tr7_t that merge
* the two integer kinds. This is done below:
*/
#define TR7_WIDTH_INT      2   /* count of bit used to identify integers */
#define TR7_MASK_INT       003 /* mask for identifying integers */
#define TR7_TAG_INT        (TR7_KIND_EINT & TR7_MASK_INT)/* value identifying integers */
#define TR7_INT_MAX        (INTPTR_MAX >> TR7_WIDTH_INT)
#define TR7_INT_MIN        (INTPTR_MIN >> TR7_WIDTH_INT)
/*
* Macros for manipulating integers, tr7_t value wraps an integer value
*
* tr7_is_int(t): returns a boolean true if the tr7 value t is an integer
* tr7_to_int(t): returns the integer value of the tr7 value t
* tr7_from_int(i): returns the tr7_t value for the integer i
*/
#define tr7_is_int(t)     ((tr72i(t) & TR7_MASK_INT) == TR7_TAG_INT)
#define tr7_to_int(t)     (tr72i(t) >> TR7_WIDTH_INT)
#define tr7_from_int(i)   tr7_make_eq((i) << TR7_WIDTH_INT, TR7_TAG_INT)
/*
*****************************************************************************
*
* The kind "special" (TR7_KIND_SPECIAL) is subdivided in 8 sub kinds
* called "very special cases" and noted VSP.
*
* VSP are used to encode booleans, eof, oper and chars
*
* The 8 VSP are defined by taking the 3 least significant bits of the
* value of specials.
*
* To improve computing, the 6 lower bits of tr7_t items are treated
* altogether.
*/
#define TR7_WIDTH_VSP     (3 + TR7_WIDTH_KIND)
#define TR7_MASK_VSP      (070 | TR7_MASK_KIND)
#define TR7_TAG_VSP(n)    (((n) << TR7_WIDTH_KIND) | TR7_KIND_SPECIAL)

#define tr7_vsp(t)        (tr72i(t) & TR7_MASK_VSP)
#define tr7_is_vsp(n,t)   (tr7_vsp(t) == TR7_TAG_VSP(n))
#define tr7_vsp_value(t)  (tr72i(t) >> TR7_WIDTH_VSP)
#define tr7_make_vsp(n,v) i2tr7(((intptr_t)(v) << TR7_WIDTH_VSP) | (intptr_t)TR7_TAG_VSP(n))
/*
*****************************************************************************
*
* Attribution of very special numbers
*/
#define TR7_VSP_PREDEF       0    /* predefined constants */
#define TR7_VSP_OPERATOR     1    /* predefined operators */
#define TR7_VSP_KEYWORD      2    /* predefined keywords */
#define TR7_VSP_CHARACTER    3    /* character */
#define TR7_VSP_SPARE4       4
#define TR7_VSP_SPARE5       5
#define TR7_VSP_SPARE6       6
#define TR7_VSP_SPARE7       7
/*
*****************************************************************************
*
* The very special kind VSP_PREDEF is used to encode some well known
* predefineds:
*
*  - the booleans values for False and True
*  - the EOF (end-of-file) mark
*  - the VOID value
*/
#define tr7_FALSE         tr7_make_vsp(TR7_VSP_PREDEF,0)
#define tr7_TRUE          tr7_make_vsp(TR7_VSP_PREDEF,1)
#define tr7_EOF           tr7_make_vsp(TR7_VSP_PREDEF,2)
#define tr7_VOID          tr7_make_vsp(TR7_VSP_PREDEF,3)

#define tr7_is_FALSE(t)   tr7eq(t, tr7_FALSE)
#define tr7_is_TRUE(t)    tr7eq(t, tr7_TRUE)
#define tr7_is_boolean(t) (tr7_is_FALSE(t) || tr7_is_TRUE(t))
#define tr7_is_EOF(t)     tr7eq(t, tr7_EOF)
#define tr7_is_VOID(t)    tr7eq(t, tr7_VOID)
/*
*****************************************************************************
*
* The very special kind VSP_OPERATOR is used to encode operators
*/
#define tr7_is_oper(t)    tr7_is_vsp(TR7_VSP_OPERATOR,t)
#define tr7_to_oper(t)    tr7_vsp_value(t)
#define tr7_from_oper(v)  tr7_make_vsp(TR7_VSP_OPERATOR,v)
/*
*****************************************************************************
*
* The very special kind VSP_KEYWORD is used to encode keywords
*/
#define tr7_is_keyword(t)    tr7_is_vsp(TR7_VSP_KEYWORD,t)
#define tr7_to_keyword(t)    tr7_vsp_value(t)
#define tr7_from_keyword(v)  tr7_make_vsp(TR7_VSP_KEYWORD,v)
/*
*****************************************************************************
*
* The very special kind VSP_CHARACTER is used to encode characters
*/
#define tr7_is_char(t)    tr7_is_vsp(TR7_VSP_CHARACTER,t)
#define tr7_to_char(t)    tr7_vsp_value(t)
#define tr7_from_char(v)  tr7_make_vsp(TR7_VSP_CHARACTER,v)
/*
**************************************************************************
*
* Definition of pairs and helpers
*/
struct tr7_pair {
   tr7_t cdr;
   tr7_t car;
};
#define tr7_pair_car(p)  (p)->car
#define tr7_pair_cdr(p)  (p)->cdr

#define tr7_car(t)       tr7_pair_car(tr7_to_pair(t))
#define tr7_cdr(t)       tr7_pair_cdr(tr7_to_pair(t))

#define tr7_caar(t)      tr7_car(tr7_car(t))
#define tr7_cadr(t)      tr7_car(tr7_cdr(t))
#define tr7_cdar(t)      tr7_cdr(tr7_car(t))
#define tr7_cddr(t)      tr7_cdr(tr7_cdr(t))

#define tr7_caaar(t)     tr7_car(tr7_caar(t))
#define tr7_caadr(t)     tr7_car(tr7_cadr(t))
#define tr7_cadar(t)     tr7_car(tr7_cdar(t))
#define tr7_caddr(t)     tr7_car(tr7_cddr(t))
#define tr7_cdaar(t)     tr7_cdr(tr7_caar(t))
#define tr7_cdadr(t)     tr7_cdr(tr7_cadr(t))
#define tr7_cddar(t)     tr7_cdr(tr7_cdar(t))
#define tr7_cdddr(t)     tr7_cdr(tr7_cddr(t))

#define tr7_caaaar(t)    tr7_car(tr7_caaar(t))
#define tr7_caaadr(t)    tr7_car(tr7_caadr(t))
#define tr7_caadar(t)    tr7_car(tr7_cadar(t))
#define tr7_caaddr(t)    tr7_car(tr7_caddr(t))
#define tr7_cadaar(t)    tr7_car(tr7_cdaar(t))
#define tr7_cadadr(t)    tr7_car(tr7_cdadr(t))
#define tr7_caddar(t)    tr7_car(tr7_cddar(t))
#define tr7_cadddr(t)    tr7_car(tr7_cdddr(t))
#define tr7_cdaaar(t)    tr7_cdr(tr7_caaar(t))
#define tr7_cdaadr(t)    tr7_cdr(tr7_caadr(t))
#define tr7_cdadar(t)    tr7_cdr(tr7_cadar(t))
#define tr7_cdaddr(t)    tr7_cdr(tr7_caddr(t))
#define tr7_cddaar(t)    tr7_cdr(tr7_cdaar(t))
#define tr7_cddadr(t)    tr7_cdr(tr7_cdadr(t))
#define tr7_cdddar(t)    tr7_cdr(tr7_cddar(t))
#define tr7_cddddr(t)    tr7_cdr(tr7_cdddr(t))

#define tr7_car_ck(t)       (tr7_is_pair(t) ? tr7_car(t) : tr7_VOID)
#define tr7_cdr_ck(t)       (tr7_is_pair(t) ? tr7_cdr(t) : tr7_VOID)

#define tr7_caar_ck(t)      tr7_car_ck(tr7_car_ck(t))
#define tr7_cadr_ck(t)      tr7_car_ck(tr7_cdr_ck(t))
#define tr7_cdar_ck(t)      tr7_cdr_ck(tr7_car_ck(t))
#define tr7_cddr_ck(t)      tr7_cdr_ck(tr7_cdr_ck(t))

#define tr7_caaar_ck(t)     tr7_car_ck(tr7_caar_ck(t))
#define tr7_caadr_ck(t)     tr7_car_ck(tr7_cadr_ck(t))
#define tr7_cadar_ck(t)     tr7_car_ck(tr7_cdar_ck(t))
#define tr7_caddr_ck(t)     tr7_car_ck(tr7_cddr_ck(t))
#define tr7_cdaar_ck(t)     tr7_cdr_ck(tr7_caar_ck(t))
#define tr7_cdadr_ck(t)     tr7_cdr_ck(tr7_cadr_ck(t))
#define tr7_cddar_ck(t)     tr7_cdr_ck(tr7_cdar_ck(t))
#define tr7_cdddr_ck(t)     tr7_cdr_ck(tr7_cddr_ck(t))

#define tr7_caaaar_ck(t)    tr7_car_ck(tr7_caaar_ck(t))
#define tr7_caaadr_ck(t)    tr7_car_ck(tr7_caadr_ck(t))
#define tr7_caadar_ck(t)    tr7_car_ck(tr7_cadar_ck(t))
#define tr7_caaddr_ck(t)    tr7_car_ck(tr7_caddr_ck(t))
#define tr7_cadaar_ck(t)    tr7_car_ck(tr7_cdaar_ck(t))
#define tr7_cadadr_ck(t)    tr7_car_ck(tr7_cdadr_ck(t))
#define tr7_caddar_ck(t)    tr7_car_ck(tr7_cddar_ck(t))
#define tr7_cadddr_ck(t)    tr7_car_ck(tr7_cdddr_ck(t))
#define tr7_cdaaar_ck(t)    tr7_cdr_ck(tr7_caaar_ck(t))
#define tr7_cdaadr_ck(t)    tr7_cdr_ck(tr7_caadr_ck(t))
#define tr7_cdadar_ck(t)    tr7_cdr_ck(tr7_cadar_ck(t))
#define tr7_cdaddr_ck(t)    tr7_cdr_ck(tr7_caddr_ck(t))
#define tr7_cddaar_ck(t)    tr7_cdr_ck(tr7_cdaar_ck(t))
#define tr7_cddadr_ck(t)    tr7_cdr_ck(tr7_cdadr_ck(t))
#define tr7_cdddar_ck(t)    tr7_cdr_ck(tr7_cddar_ck(t))
#define tr7_cddddr_ck(t)    tr7_cdr_ck(tr7_cdddr_ck(t))

/*
*****************************************************************************
*/

typedef struct tr7_config tr7_config_t;
typedef void *(*tr7_malloc_t)(size_t);
typedef void (*tr7_free_t)(void *);

struct tr7_config
{
   int main_dictionary_size;
   tr7_malloc_t malloc;
   tr7_free_t free;
};

typedef struct tr7_scheme *tr7_scheme_t;
typedef tr7_t(*foreign_func) (tr7_scheme_t , tr7_t);

TR7_EXPORT void         tr7_config_init_default(tr7_config_t *config);
TR7_EXPORT tr7_scheme_t tr7_scheme_create(tr7_config_t *config);
TR7_EXPORT void         tr7_scheme_destroy(tr7_scheme_t tsc);


TR7_EXPORT void tr7_set_ports(tr7_scheme_t tsc, FILE * fin, FILE * fout, FILE * ferr);
TR7_EXPORT void tr7_set_standard_ports(tr7_scheme_t tsc);
TR7_EXPORT void tr7_set_input_port_file(tr7_scheme_t tsc, FILE * fin);
TR7_EXPORT void tr7_set_input_port_string(tr7_scheme_t tsc, char *start, char *past_the_end);
TR7_EXPORT void tr7_set_output_port_file(tr7_scheme_t tsc, FILE * fout);
TR7_EXPORT void tr7_set_output_port_string(tr7_scheme_t tsc, char *start, char *past_the_end);
TR7_EXPORT void tr7_set_error_port_file(tr7_scheme_t tsc, FILE * ferr);
TR7_EXPORT void tr7_set_error_port_string(tr7_scheme_t tsc, char *start, char *past_the_end);

TR7_EXPORT void scheme_load_file(tr7_scheme_t tsc, FILE * fin);
TR7_EXPORT void scheme_load_named_file(tr7_scheme_t tsc, FILE * fin, const char *filename);
TR7_EXPORT void scheme_load_string(tr7_scheme_t tsc, const char *cmd);
TR7_EXPORT tr7_t scheme_apply0(tr7_scheme_t tsc, const char *procname);
TR7_EXPORT tr7_t scheme_call(tr7_scheme_t tsc, tr7_t func, tr7_t args);
TR7_EXPORT tr7_t scheme_eval(tr7_scheme_t tsc, tr7_t obj);
TR7_EXPORT void scheme_set_external_data(tr7_scheme_t tsc, void *p);
TR7_EXPORT void scheme_define(tr7_scheme_t tsc, tr7_t env, tr7_t symbol, tr7_t value);

extern tr7_t tr7_cons(tr7_scheme_t tsc, tr7_t a, tr7_t b);
extern tr7_t mk_integer(tr7_scheme_t tsc, long num);
extern tr7_t mk_double(tr7_scheme_t tsc, double num);
extern tr7_t get_symbol(tr7_scheme_t tsc, const char *name, int copy);
extern tr7_t gensym(tr7_scheme_t tsc);
extern tr7_t mk_string(tr7_scheme_t tsc, const char *str);
extern tr7_t mk_counted_string(tr7_scheme_t tsc, const char *str, int len);
extern tr7_t mk_empty_string(tr7_scheme_t tsc, int len, char fill);
extern tr7_t mk_character(int c);
extern tr7_t mk_foreign_func(tr7_scheme_t tsc, foreign_func f);
extern void putstr(tr7_scheme_t tsc, const char *s);
extern int list_length(tr7_t a);
extern int eqv(tr7_t a, tr7_t b);


extern int tr7_is_proc(tr7_t t);




extern int tr7_get_list_pairs(tr7_t list, int count, tr7_pair_t pairs[]);
extern tr7_pair_t tr7_assq_pair(tr7_t x, tr7_t list);
extern tr7_pair_t tr7_memq_pair(tr7_t x, tr7_t list);
extern tr7_t tr7_assq(tr7_t x, tr7_t list);
extern tr7_t tr7_memq(tr7_t x, tr7_t list);

#if !STANDALONE
typedef struct scheme_registerable {
foreign_func f;
const char *name;
} scheme_registerable;

void scheme_register_foreign_func_list(tr7_scheme_t tsc, scheme_registerable * list, int n);

#endif                          /* !STANDALONE */

#ifdef __cplusplus
}
#endif
#endif
/*
Local variables:
c-file-style: "k&r"
End:
vim: noai ts=3 sw=3 tw=80 expandtab
*/
