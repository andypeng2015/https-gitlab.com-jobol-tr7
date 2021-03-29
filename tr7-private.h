/* tr7-private.h */

#ifndef _TR7_PRIVATE_H
#define _TR7_PRIVATE_H

#include "tr7.h"
/*------------------ Ugly internals -----------------------------------*/
/*------------------ Of interest only to FFI users --------------------*/

#ifdef __cplusplus
extern "C" {
#endif

/*
**************************************************************************
*
* Definition for ports
*/
enum scheme_port_kind {
   port_free = 0,
   port_file = 1,
   port_string = 2,
   port_srfi6 = 4,
   port_input = 16,
   port_output = 32,
   port_saw_EOF = 64
};

typedef struct port {
   unsigned char kind;
   union {
      struct {
         FILE *file;
         int closeit;
#if SHOW_ERROR_LINE
         int curr_line;
         char *filename;
#endif
      } stdio;
      struct {
         char *start;
         char *past_the_end;
         char *curr;
      } string;
   } rep;
} port;

/*
**************************************************************************
*
* Definition of head of cell
*
* Any cell starts with a head that fits an intptr_t to be compaible
* in size and alignement with pointers being in the same heap.
*
* The 10 least significant bits are used to hold flags. The remaining
* bits can be used to store any value.
*/
typedef intptr_t tr7_head_t;

/*
**************************************************************************
*
* 
*/

#define TR7_SHIFT_HEAD_KIND        0
#define TR7_WIDTH_HEAD_KIND        5
#define TR7_MASK_HEAD_KIND         0037

#define TR7_SHIFT_HEAD_MARKIDX     5
#define TR7_WIDTH_HEAD_MARKIDX     2
#define TR7_MASK_HEAD_MARKIDX      0140
#define TR7_MAX_HEAD_MARKIDX       ((1 << TR7_WIDTH_HEAD_MARKIDX) - 1)

#define TR7_SHIFT_HEAD_IMMUTABLE   7
#define TR7_WIDTH_HEAD_IMMUTABLE   1
#define TR7_MASK_HEAD_IMMUTABLE    0200

#define TR7_WIDTH_HEAD_FLAGS       8
#define TR7_MASK_HEAD_FLAGS        0377

#define tr7_head_kind(h)           ((h) & TR7_MASK_HEAD_KIND)

#define tr7_head_markidx_get(h)    (((h) >> TR7_SHIFT_HEAD_MARKIDX) & TR7_MAX_HEAD_MARKIDX)
#define tr7_head_markidx_set(h,v)  (((h) & ~TR7_MASK_HEAD_MARKIDX) | ((v) << TR7_SHIFT_HEAD_MARKIDX))

#define tr7_head_is_immutable(h)   ((h) & TR7_MASK_HEAD_IMMUTABLE)
#define tr7_head_set_immutable(h)  ((h) | TR7_MASK_HEAD_IMMUTABLE)

#define tr7_head_flags(h)          ((h) & TR7_MASK_HEAD_FLAGS)
#define tr7_head_value(h)          ((h) >> TR7_WIDTH_HEAD_FLAGS)
#define tr7_head_uvalue(h)         (((uintptr_t)(h)) >> TR7_WIDTH_HEAD_FLAGS)
#define tr7_head_set_value(h,v)    (((v) << TR7_WIDTH_HEAD_FLAGS) | tr7_head_flags(h))

#define tr7_make_head(v,f)         (((v) << TR7_WIDTH_HEAD_FLAGS) | (f))

/*
**************************************************************************
*
* 
*/
#define TR7_HEAD_KIND_NONE           0

   /* size 2 */
#define TR7_HEAD_KIND_STRING         1
#define TR7_HEAD_KIND_SYMBOL         2
#define TR7_HEAD_KIND_BYTEVECTOR     4
#define TR7_HEAD_KIND_PORT           4
#define TR7_HEAD_KIND_FOREIGN        5
#define TR7_HEAD_KIND_CONTINUATION   6
#define TR7_HEAD_KIND_RATIONAL       7  /* reserved */
#define TR7_HEAD_KIND_COMPLEX        8  /* reserved */

   /* size 3 */
#define TR7_HEAD_KIND_CLOSURE        9
#define TR7_HEAD_KIND_MACRO         10
#define TR7_HEAD_KIND_PROMISE       11
#define TR7_HEAD_KIND_ENVIRONMENT   12
#define TR7_HEAD_KIND_PARAMETER     13

   /* size 4 */
#define TR7_HEAD_KIND_GUARD         14

   /* size 5 */
#define TR7_HEAD_KIND_STACK         15
#define TR7_HEAD_KIND_TRANSFORM     16

   /* size ... */
#define TR7_HEAD_KIND_RECORD        17
#define TR7_HEAD_KIND_VECTOR        18
#define TR7_HEAD_KIND_BIGINT        19  /* reserved */


/*
**************************************************************************
*
* Definition of items. Items are used in the head. Heap contains values:
* the items that can have many types. The more important cases are:
*
*   - a head: tr7_head_t
*   - any pointer: for its usefulness a pointer to an item, tr7_item_t
*/
/*
typedef union tr7_cell *tr7_cell_t;

union tr7_cell {
   tr7_head_t head;
   tr7_cell_t item;
};
*/
/*
**************************************************************************
*
* Definition of cell headers
*/
/* cell is an union of types */
union tr7_cell {

   /* most common case */
   tr7_head_t head;

   /* for links */
   tr7_cell_t item;
};

/*
**************************************************************************
*
* Macros for cell operations
*/
#define tr7_cell_head(c)       ((c)->head)
#define tr7_cell_kind(c)       tr7_head_kind(tr7_cell_head(c))
#define tr7_cell_is_kind(c,k)  (tr7_cell_kind(c) == (k))

#define tr7_is_cell_kind(t,k) \
            (tr7_is_cell(t) && (tr7_cell_is_kind(tr7_to_cell(t), (k))))

/*
**************************************************************************
*
* Definition of buffers. Buffers are used for strings, symbols
* and bytevectors
*
*/
typedef struct tr7_buffer *tr7_buffer_t;

struct tr7_buffer {
   tr7_head_t head;
   char *value;
};

#define tr7_to_buffer(t)     ((tr7_buffer_t)tr7_to_cell(t))

#define tr7_is_string(t)     tr7_is_cell_kind((t), TR7_HEAD_KIND_STRING)
#define tr7_to_string(t)     tr7_to_buffer(t)
#define tr7_string_value(t)  (tr7_to_string(t)->value)

/*
**************************************************************************
*
* Definition of ports
*/
typedef struct tr7_port *tr7_port_t;

struct tr7_port {
   tr7_head_t head;
   port *port;
};
#define tr7_is_port(t)     tr7_is_cell_kind((t), TR7_HEAD_KIND_PORT)
#define tr7_to_port(t)     ((tr7_port_t)tr7_to_cell(t))
/*
**************************************************************************
*
* Definition of foreign functions
*/
typedef struct tr7_ff *tr7_ff_t;

struct tr7_ff {
   tr7_head_t head;
   foreign_func ff;
};
#define tr7_is_ff(t)    tr7_is_cell_kind((t), TR7_HEAD_KIND_FOREIGN)
#define tr7_to_ff(t)    ((tr7_ff_t)tr7_to_cell(t))
/*
**************************************************************************
*
* Definition of continuations
*/
typedef struct tr7_continuation *tr7_continuation_t;

struct tr7_continuation {
   tr7_head_t head;
   tr7_t dump;
};
#define tr7_is_continuation(t)    tr7_is_cell_kind((t), TR7_HEAD_KIND_CONTINUATION)
#define tr7_to_continuation(t)    ((tr7_continuation_t)tr7_to_cell(t))
/*
**************************************************************************
*
* Definition of environments
*/
typedef struct tr7_environment *tr7_environment_t;

struct tr7_environment {
   tr7_head_t head;
   tr7_t upper;             /* on top */
   tr7_t lower;             /* below */
};
#define tr7_is_environment(t)    tr7_is_cell_kind((t), TR7_HEAD_KIND_ENVIRONMENT)
#define tr7_to_environment(t)    ((tr7_environment_t)tr7_to_cell(t))
/*
**************************************************************************
*
* Definition of closures
*/
typedef struct tr7_closure *tr7_closure_t;

struct tr7_closure {
   tr7_head_t head;
   tr7_t code;
   tr7_t env;
};
#define tr7_is_closure(t)    tr7_is_cell_kind((t), TR7_HEAD_KIND_CLOSURE)
#define tr7_to_closure(t)    ((tr7_closure_t)tr7_to_cell(t))
#define tr7_is_macro(t)      tr7_is_cell_kind((t), TR7_HEAD_KIND_MACRO)
/*
**************************************************************************
*
* Definition of promises
*/
typedef struct tr7_promise *tr7_promise_t;

struct tr7_promise {
   tr7_head_t head;
   tr7_t code_or_value;
   tr7_t env;
};
#define tr7_is_promise(t)             tr7_is_cell_kind((t), TR7_HEAD_KIND_PROMISE)
#define tr7_to_promise(t)             ((tr7_promise_t)tr7_to_cell(t))
#define TR7_PROMISE_FLAG_FORCED       tr7_make_head(1,0)
#define TR7_PROMISE_FLAG_DELAY_FORCE  tr7_make_head(2,0)
#define TR7_PROMISE_IS_FORCED(p)      (((p)->head & TR7_PROMISE_FLAG_FORCED) != 0)
#define TR7_PROMISE_IS_DELAY_FORCE(p) (((p)->head & TR7_PROMISE_FLAG_DELAY_FORCE) != 0)
/*
**************************************************************************
*
* Definition of parameters
*
* A parameter has a current value and a converter
* The head is used only to record the kind
*/
typedef struct tr7_parameter *tr7_parameter_t;

struct tr7_parameter {
   tr7_head_t head;
   tr7_t value;
   tr7_t converter;
};

#define tr7_is_parameter(t)   tr7_is_cell_kind((t), TR7_HEAD_KIND_PARAMETER)
#define tr7_to_parameter(t)   ((tr7_parameter_t)tr7_to_cell(t))
#define tr7_from_parameter(p) tr7_from_cell(p)
/*
**************************************************************************
*
* Definition of syntax transforms
*/
typedef struct tr7_transform *tr7_transform_t;

struct tr7_transform {
   tr7_head_t head;
   tr7_t ellipsis;
   tr7_t literals;
   tr7_t rules;
   tr7_t env;
};
#define tr7_is_transform(t)       tr7_is_cell_kind((t), TR7_HEAD_KIND_TRANSFORM)
#define tr7_to_transform(t)       ((tr7_transform_t)tr7_to_cell(t))
/*
**************************************************************************
*
* Definition of stack items
*/
typedef struct tr7_stack *tr7_stack_t;

struct tr7_stack {
   tr7_head_t head;         /* has op */
   tr7_t dump;
   tr7_t args;
   tr7_t code;
   tr7_t env;
};
#define tr7_cell_is_stack(c)  tr7_cell_is_kind((c), TR7_HEAD_KIND_STACK)
#define tr7_cell_to_stack(c)  ((tr7_stack_t)(c))
#define tr7_is_stack(t)       tr7_is_cell_kind((t), TR7_HEAD_KIND_STACK)
#define tr7_to_stack(t)       tr7_cell_to_stack(tr7_to_cell(t))
#define tr7_from_stack(s)     tr7_from_cell(s)
/*
**************************************************************************
*
* Definition of guards
*/
typedef struct tr7_guard *tr7_guard_t;

struct tr7_guard {
   tr7_head_t head;
   tr7_t dump;
   tr7_t code;              /* caution! NIL for reguard */
   tr7_t env;               /* caution! used for reguard as dump */
};

#define tr7_cell_is_guard(c)  tr7_cell_is_kind((c), TR7_HEAD_KIND_GUARD)
#define tr7_cell_to_guard(c)  ((tr7_guard_t)(c))
#define tr7_is_guard(t)       tr7_is_cell_kind((t), TR7_HEAD_KIND_GUARD)
#define tr7_to_guard(t)       tr7_cell_to_guard(tr7_to_cell(t))
#define tr7_from_guard(g)     tr7_from_cell(g)
/*
**************************************************************************
*
* Definition of vectors
*/
typedef struct tr7_vector *tr7_vector_t;

struct tr7_vector {
   tr7_head_t head;
   tr7_t items[];
};
#define tr7_is_vector(t)       tr7_is_cell_kind((t), TR7_HEAD_KIND_VECTOR)
#define tr7_to_vector(t)       ((tr7_vector_t)tr7_to_cell(t))
/*
**************************************************************************
*
* Definition of records
*/
typedef struct tr7_record *tr7_record_t;

struct tr7_record {
   tr7_head_t head;
   tr7_t items[];
};
#define tr7_is_record(t)       tr7_is_cell_kind((t), TR7_HEAD_KIND_RECORD)
#define tr7_to_record(t)       ((tr7_record_t)tr7_to_cell(t))
/*
**************************************************************************
*
* 
*/
#define     is_symbol(t)       tr7_is_cell_kind((t), TR7_HEAD_KIND_SYMBOL)
#define tr7_is_bytevector(t)   tr7_is_cell_kind((t), TR7_HEAD_KIND_BYTEVECTOR)




#define cellflag(c)      tr7_cell_head(c)
#define typeflag(p)      cellflag(tr7_to_cell(p))

/*
**************************************************************************
*
* Definition of memory segments
*/
struct memseg {
   int count;
   uint32_t *final;
   uint32_t *marked;
   tr7_cell_t frees;
   union tr7_cell items[];
};
/*
**************************************************************************
*
* Definition of 
*/
struct tr7_scheme {
/* We use 4 registers. */
   tr7_t args;               /* register for arguments of function */
   tr7_t envir;              /* stack register for current environment */
   tr7_t code;               /* register for current code */
   tr7_t dump;               /* stack register for next evaluation */
   int op;                   /* the operation */
   int isvalues;             /* is set for values? */
   tr7_t value;              /* returned value(s) */

/* hot items */
   tr7_t dumpsave;           /* save of stack register */
   tr7_t oblist;             /* tr7_t to symbol table */

#ifndef ITEM_SEGSIZE
#define ITEM_SEGSIZE    15000   /* # of items in one segment */
#endif
#ifndef ITEM_NSEGMENT
#define ITEM_NSEGMENT   10      /* # of segments for items */
#endif
   int segment_count;
   struct memseg *segments[ITEM_NSEGMENT];
   long free_items;          /* # of free items */
   char gc_verbose;          /* if gc_verbose is not zero, print gc status */
   char no_memory;           /* Whether mem. alloc. has failed */

#ifndef NRECENTS
#define NRECENTS 15
#endif
   char no_recent;           /* set to avoid recent recording */
   int recent_count;         /* count of recent pushed */
   tr7_t recents[NRECENTS];  /* the recents recorded */

/* arrays for segments */
   tr7_malloc_t malloc;
   tr7_free_t free;

/* return code */
   int retcode;
   int tracing;

   int interactive_repl;     /* are we in an interactive REPL? */

   struct tr7_pair _sink;
   tr7_t sink;               /* when mem. alloc. fails */
   tr7_t global_env;         /* tr7_t to global environment */
   tr7_t c_nest;             /* stack for nested calls from C */
   int foldcase;             /* should fold the case or no */
   tr7_t types;              /* the recorded types */

/* global pointers to special symbols */
   tr7_t LAMBDA;             /* tr7_t to syntax lambda */
   tr7_t QUOTE;              /* tr7_t to syntax quote */

   tr7_t ELSE;               /* tr7_t to symbol else */
   tr7_t QQUOTE;             /* tr7_t to symbol quasiquote */
   tr7_t UNQUOTE;            /* tr7_t to symbol unquote */
   tr7_t UNQUOTESP;          /* tr7_t to symbol unquote-splicing */
   tr7_t FEED_TO;            /* => */
   tr7_t ELLIPSIS;           /* ... */
   tr7_t UNDERSCORE;         /* _ */
   tr7_t ERROR_HOOK;         /* *error-hook* */
   tr7_t SHARP_HOOK;         /* *sharp-hook* */
   tr7_t COMPILE_HOOK;       /* *compile-hook* */

   tr7_t inport;
   tr7_t outport;
   tr7_t errport;
   tr7_t save_inport;
   tr7_t loadport;

#ifndef MAXFIL
#define MAXFIL 64
#endif
   port load_stack[MAXFIL];  /* Stack of open files for port -1 (LOADing) */
   int nesting_stack[MAXFIL];
   int foldcase_stack[MAXFIL];
   int file_i;
   int nesting;

#ifndef LINESIZE
#define LINESIZE 1024
#endif
   char linebuff[LINESIZE];
#ifndef STRBUFFSIZE
#define STRBUFFSIZE 256
#endif
   char strbuff[STRBUFFSIZE];

   FILE *tmpfp;
   int tok;
   int print_flag;

   void *ext_data;           /* For the benefit of foreign functions */

   void *dump_base;          /* tr7_t to base of allocated dump stack */
   int dump_size;            /* number of frames allocated for dump stack */
};

/*
**************************************************************************
*
*/

/*
**************************************************************************
*
* Definition of cell headers
*/

int is_number(tr7_t p);
long ivalue(tr7_t p);
double rvalue(tr7_t p);
int is_integer(tr7_t p);
int is_real(tr7_t p);
int is_character(tr7_t p);
int charvalue(tr7_t p);

//int is_port(tr7_t p);

//int is_symbol(tr7_t p);
char *symname(tr7_t p);
int hasprop(tr7_t p);

int is_syntax(tr7_t p);
int is_proc(tr7_t p);
char *syntaxname(tr7_t p);
tr7_t closure_code(tr7_t p);
tr7_t closure_env(tr7_t p);

int is_immutable(tr7_t p);
void setimmutable(tr7_t p);

#ifdef __cplusplus
}
#endif
#endif
/*
Local variables:
c-file-style: "k&r"
End:
vim: noai ts=3 sw=3 expandtab
*/
