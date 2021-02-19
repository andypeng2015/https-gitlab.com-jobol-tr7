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
#if USE_DL
# include "tr7dl.h"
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
 * The returned code is inde pendant of the case
 * of the key, allowing keys to be later checked
 * with case sensitivity or not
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
      hashed = tolower(c);
      while ((c = *++i)) {
         hashed = (hashed << 5) | (hashed >> (sizeof(unsigned int) * CHAR_BIT - 5));
         hashed ^= tolower(c);
      }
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

static tr7_item_t get_items(scheme * sc, int n, int final);
static void push_recent_alloc(scheme * sc, tr7_t last);

#define NRITEMSIZE(size)   (((size) + sizeof(union tr7_item) - 1) / sizeof(union tr7_item))
#define NRITEMTYPE(type)   NRITEMSIZE(sizeof(type))


static void push_recent_alloc(scheme * sc, tr7_t recent);
static void port_close(scheme * sc, tr7_t p, int flag);
static void gc(scheme * sc);
static port *port_rep_from_file(scheme * sc, FILE *, int prop);
static int basic_inchar(port * pt);
static INLINE int is_one_of(char *s, int c);
static int environment_set(scheme * sc, tr7_t env, tr7_t symbol, tr7_t value, int create);
static const char *keywordname(tr7_t x);

/*
**************************************************************************
*
*/


#if USE_MATH
static double round_per_R5RS(double x);
#endif
static int is_zero_double(double x);

#define INIT_INUM(v,i) ((v).is_fixnum = 1, (v).value.ivalue = i)
#define cell_ivalue_unchecked(c)  ((c)->_number._number.value.ivalue)
#define cell_rvalue_unchecked(c)  ((c)->_number._number.value.rvalue)
#define cell_set_num_integer(c)   ((c)->_number._number.is_fixnum=1)
#define cell_set_num_real(c)      ((c)->_number._number.is_fixnum=0)

/* get number atom (integer) */
tr7_t mk_integer(scheme * sc, long num)
{
   /* TODO shift to long integer if overflow */
   return tr7_from_int(num);
}

tr7_t mk_real(scheme * sc, double n)
{
   tr7_real_t x = (tr7_real_t) get_items(sc, NRITEMTYPE(double), 0);
   push_recent_alloc(sc, tr7_from_cell(x));
   *x = n;
   return tr7_from_real(x);
}

static tr7_t mk_number(scheme * sc, num n)
{
   if (n.is_fixnum) {
      return mk_integer(sc, n.value.ivalue);
   }
   else {
      return mk_real(sc, n.value.rvalue);
   }
}

INLINE int is_number(tr7_t t)
{
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
   case TR7_KIND_REAL:
      return 1;
   default:
      return 0;
   }
}

static INLINE int num_is_integer(tr7_t t)
{
   return tr7_is_int(t);
}

INLINE int is_integer(tr7_t t)
{
   double x;
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      return 1;
   case TR7_KIND_REAL:
      return fabs(modf(*tr7_to_real(t), &x)) == 0.0;
   default:
      return 0;
   }
}

INLINE int is_real(tr7_t t)
{
   return tr7_is_real(t);
}

INLINE num nvalue(tr7_t t)
{
   num n;
   switch (tr7_kind(t)) {
   case TR7_KIND_EINT:
   case TR7_KIND_OINT:
      n.is_fixnum = 1;
      n.value.ivalue = (long) tr7_to_int(t);
      break;
   case TR7_KIND_REAL:
      n.is_fixnum = 0;
      n.value.rvalue = *tr7_to_real(t);
      break;
   default:
      break;
   }
   return n;
}

long ivalue(tr7_t t)
{
   num n = nvalue(t);
   return n.is_fixnum ? n.value.ivalue : (long) n.value.rvalue;
}

double rvalue(tr7_t t)
{
   num n = nvalue(t);
   return n.is_fixnum ? (double) n.value.ivalue : n.value.rvalue;
}

/* r <- a + b */
static num num_add(num a, num b)
{
   num r;
   if (a.is_fixnum) {
      if (b.is_fixnum) {
         r.value.ivalue = a.value.ivalue + b.value.ivalue;
         r.is_fixnum = 1;
      }
      else {
         r.value.rvalue = (double) a.value.ivalue + b.value.rvalue;
         r.is_fixnum = 0;
      }
   }
   else {
      r.value.rvalue = a.value.rvalue + (b.is_fixnum ? (double) b.value.ivalue : b.value.rvalue);
      r.is_fixnum = 0;
   }
   return r;
}

/* r <- a - b */
static num num_sub(num a, num b)
{
   num r;
   if (a.is_fixnum) {
      if (b.is_fixnum) {
         r.value.ivalue = a.value.ivalue - b.value.ivalue;
         r.is_fixnum = 1;
      }
      else {
         r.value.rvalue = (double) a.value.ivalue - b.value.rvalue;
         r.is_fixnum = 0;
      }
   }
   else {
      r.value.rvalue = a.value.rvalue - (b.is_fixnum ? (double) b.value.ivalue : b.value.rvalue);
      r.is_fixnum = 0;
   }
   return r;
}

/* r <- a * b */
static num num_mul(num a, num b)
{
   num r;
   if (a.is_fixnum) {
      if (b.is_fixnum) {
         r.value.ivalue = a.value.ivalue * b.value.ivalue;
         r.is_fixnum = 1;
      }
      else {
         r.value.rvalue = (double) a.value.ivalue * b.value.rvalue;
         r.is_fixnum = 0;
      }
   }
   else {
      r.value.rvalue = a.value.rvalue * (b.is_fixnum ? (double) b.value.ivalue : b.value.rvalue);
      r.is_fixnum = 0;
   }
   return r;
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

#define num_ivalue(n)       (n.is_fixnum?(n).value.ivalue:(long)(n).value.rvalue)
#define num_rvalue(n)       (!n.is_fixnum?(n).value.rvalue:(double)(n).value.ivalue)

static num num_rem(num a, num b)
{
   num ret;
   long e1, e2, res;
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
   long e1, e2, res;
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

static int num_eq(num a, num b)
{
   int ret;
   int is_fixnum = a.is_fixnum && b.is_fixnum;
   if (is_fixnum) {
      ret = a.value.ivalue == b.value.ivalue;
   }
   else {
      ret = num_rvalue(a) == num_rvalue(b);
   }
   return ret;
}

static int num_lt(num a, num b)
{
   int ret;
   int is_fixnum = a.is_fixnum && b.is_fixnum;
   if (is_fixnum) {
      ret = a.value.ivalue < b.value.ivalue;
   }
   else {
      ret = num_rvalue(a) < num_rvalue(b);
   }
   return ret;
}

static int num_gt(num a, num b)
{
   return num_lt(b, a);
}

static int num_ge(num a, num b)
{
   return !num_lt(a, b);
}

static int num_le(num a, num b)
{
   return !num_lt(b, a);
}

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

#define cellcar(c)       ((c)->_pair._car)
#define cellcdr(c)       ((c)->_pair._cdr)

#define paircar(c)       ((c)->car)
#define paircdr(c)       ((c)->cdr)
#define car(p)           paircar(tr7_to_pair(p))
#define cdr(p)           paircdr(tr7_to_pair(p))

#define caar(p)          car(car(p))
#define cadr(p)          car(cdr(p))
#define cdar(p)          cdr(car(p))
#define cddr(p)          cdr(cdr(p))
#define cadar(p)         car(cdr(car(p)))
#define caddr(p)         car(cdr(cdr(p)))
#define cdaar(p)         cdr(car(car(p)))
#define cadaar(p)        car(cdr(car(car(p))))
#define cadddr(p)        car(cdr(cdr(cdr(p))))
#define cddddr(p)        cdr(cdr(cdr(cdr(p))))

/*****************************************************************************/

tr7_t pair_car(tr7_t p)
{
   return car(p);
}

tr7_t pair_cdr(tr7_t p)
{
   return cdr(p);
}

tr7_t set_car(tr7_t p, tr7_t q)
{
   return car(p) = q;
}

tr7_t set_cdr(tr7_t p, tr7_t q)
{
   return cdr(p) = q;
}

INLINE int is_pair(tr7_t p)
{
   return tr7_is_pair(p) && !tr7_is_NIL(p);
}

/*********************************************
****** WARNING!!!! A GARBAGE COLLECTION DURING
****** ALLOCATION (GET_ITEMS) INVALIDATES THE
****** PARAMETERS POINTERS
****** TO BE FIXED!!!!
*********************************************/
/* get cons cells */
tr7_t tr7_cons_count(scheme * sc, int count, tr7_t items[])
{
   tr7_t result;
   tr7_pair_t pairs;

   count--;
   pairs = (tr7_pair_t) get_items(sc, 2 * count, 0);
   if (pairs == NULL)
      result = tr7_NIL;
   else {
      result = tr7_from_pair(pairs);
      while (--count) {
         pairs->car = items[0];
         pairs->cdr = tr7_from_pair(&pairs[1]);
         items++;
         pairs++;
      }
      pairs->car = items[0];
      pairs->cdr = items[1];
      push_recent_alloc(sc, result);
   }
   return result;
}

/* get new cons cell */
tr7_t cons(scheme * sc, tr7_t a, tr7_t b)
{
   tr7_t result;
   tr7_pair_t pair;

   pair = (tr7_pair_t) get_items(sc, 2, 0);
   if (pair == NULL)
      result = tr7_NIL;
   else {
      result = tr7_from_pair(pair);
      pair->car = a;
      pair->cdr = b;
      push_recent_alloc(sc, result);
   }
   return result;
}

#define cons3(sc,a,b,c)            tr7_cons_count(sc,3,(tr7_t[3]){a,b,c})
#define cons4(sc,a,b,c,d)          tr7_cons_count(sc,4,(tr7_t[4]){a,b,c,d})
#define cons5(sc,a,b,c,d,e)        tr7_cons_count(sc,5,(tr7_t[5]){a,b,c,d,e})
#define cons6(sc,a,b,c,d,e,f)      tr7_cons_count(sc,6,(tr7_t[6]){a,b,c,d,e,f})
#define cons7(sc,a,b,c,d,e,f,g)    tr7_cons_count(sc,7,(tr7_t[7]){a,b,c,d,e,f,g})
#define cons8(sc,a,b,c,d,e,f,g,h)  tr7_cons_count(sc,8,(tr7_t[8]){a,b,c,d,e,f,g,h})

/*****************************************************************************/

#define list1(sc,a)                cons(sc,a,tr7_NIL)
#define list2(sc,a,b)              cons3(sc,a,b,tr7_NIL)
#define list3(sc,a,b,c)            cons4(sc,a,b,c,tr7_NIL)
#define list4(sc,a,b,c,d)          cons5(sc,a,b,c,d,tr7_NIL)
#define list5(sc,a,b,c,d,e)        cons6(sc,a,b,c,d,e,tr7_NIL)
#define list6(sc,a,b,c,d,e,f)      cons7(sc,a,b,c,d,e,f,tr7_NIL)
#define list7(sc,a,b,c,d,e,f,g)    cons8(sc,a,b,c,d,e,f,g,tr7_NIL)

/* Result is:
   proper list: length
   circular list: -1
   not even a pair: -2
   dotted list: -2 minus length before dot
*/
int list_length(tr7_t a)
{
   int i = 0;
   tr7_t slow, fast;

   slow = fast = a;
   while (1) {
      if (tr7_is_NIL(fast))
         return i;
      if (!is_pair(fast))
         return -2 - i;
      fast = cdr(fast);
      ++i;
      if ((i & 1) == 0) {       /* TODO check if using & 3 works */
         /* Safe because we would have already returned if `fast'
            encountered a non-pair. */
         slow = cdr(slow);
         if (tr7eq(fast,slow)) {
            /* the fast tr7_t has looped back around and caught up
               with the slow tr7_t, hence the structure is circular,
               not of finite length, and therefore not a list */
            return -1;
         }
      }
   }
}

static int is_list(tr7_t a)
{
   return list_length(a) >= 0;
}

/*Get 'count' pairs of the 'list' in 'pairs' and return the found count */
int tr7_get_list_pairs(tr7_t list, int count, tr7_pair_t pairs[])
{
   tr7_pair_t p;
   int i = 0;
   while (i < count && is_pair(list)) {
      pairs[i++] = p = tr7_to_pair(list);
      list = p->cdr;
   }
   return i;
}

/* Like scheme's assq but returns a pair pointer or NULL */
tr7_pair_t tr7_assq_pair(tr7_t x, tr7_t list)
{
   tr7_pair_t plist, pitem;
   tr7_t item;

   while (is_pair(list)) {
      plist = tr7_to_pair(list);
      item = plist->car;
      if (is_pair(item)) {
         pitem = tr7_to_pair(item);
         if (tr7eq(x, pitem->car))
            return pitem;
      }
      list = plist->cdr;
   }
   return NULL;
}

/* Like scheme's assq */
tr7_t tr7_assq(tr7_t x, tr7_t list)
{
   tr7_pair_t pair = tr7_assq_pair(x, list);
   return pair ? tr7_from_pair(pair) : tr7_FALSE;
}

/* Like scheme's memq but returns a pair pointer or NULL */
tr7_pair_t tr7_memq_pair(tr7_t x, tr7_t list)
{
   tr7_pair_t plist;

   while (is_pair(list)) {
      plist = tr7_to_pair(list);
      if (tr7eq(x, plist->car))
         return plist;
      list = plist->cdr;
   }
   return NULL;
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
* Management of strings, atoms and symbols
*/

#define cell_strvalue(c)   ((c)->strsym.svalue)
#define cell_symvalue(c)   ((c)->strsym.svalue)
#define cell_strlength(c)  ((int)(tr7_head_uvalue((c)->strsym.head)))
#define cell_symlength(c)  ((int)(tr7_head_uvalue((c)->strsym.head)))
#define strvalue(p)        cell_strvalue(tr7_to_cell(p))
#define symvalue(p)        cell_symvalue(tr7_to_cell(p))
#define strlength(p)       cell_strlength(tr7_to_cell(p))
#define symlength(p)       cell_symlength(tr7_to_cell(p))

INLINE char *string_value(tr7_t p)
{
   return strvalue(p);
}

INLINE char *symname(tr7_t p)
{
   return symvalue(p);
}

/* allocate name to string area */
static char *store_string(scheme * sc, int len_str, const char *str, int fill)
{
   char *q;

   q = (char *) sc->malloc(len_str + 1);
   if (q == 0) {
      sc->no_memory = 1;
      return sc->strbuff;
   }
   if (len_str) {
      if (str != 0) {
         memcpy(q, str, len_str);
      }
      else {
         memset(q, fill, len_str);
      }
   }
   q[len_str] = 0;
   return q;
}

static tr7_t create_strsym(scheme * sc, const char *str, int len, int fill, int kind)
{
   tr7_item_t items;
   tr7_cell_t cell;
   tr7_t result;
   char *sptr;
   int copy = fill >= 0;

   result = tr7_NIL;
   items = get_items(sc, 2, copy);
   if (items != NULL) {
      cell = (tr7_cell_t) items;
      cell->strsym.head = tr7_make_head(len, kind);
      if (!copy)
         sptr = (char*)str;
      else
         sptr = store_string(sc, len, str, fill);
      cell->strsym.svalue = sptr;
      if (sptr) {
         result = tr7_from_cell(cell);
         push_recent_alloc(sc, result);
      }
   }
   return tr7_from_cell(cell);
}

tr7_t mk_counted_string_fill(scheme * sc, const char *str, int len, char fill)
{
   return create_strsym(sc, str, len, fill, TR7_HEAD_KIND_STRING);
}

tr7_t mk_counted_string(scheme * sc, const char *str, int len)
{
   return mk_counted_string_fill(sc, str, len, 0);
}

tr7_t mk_empty_string(scheme * sc, int len, char fill)
{
   return mk_counted_string_fill(sc, 0, len, fill);
}

/* get new string */
tr7_t mk_string(scheme * sc, const char *str)
{
   return mk_counted_string_fill(sc, str, strlen(str), 0);
}

/* returns the new symbol */
static tr7_t mk_symbol(scheme * sc, const char *name)
{
   return create_strsym(sc, name, strlen(name), 0, TR7_HEAD_KIND_SYMBOL);
}

static void finalize_string(scheme * sc, tr7_cell_t a)
{
   sc->free(cell_strvalue(a));
}

static void finalize_symbol(scheme * sc, tr7_cell_t a)
{
   sc->free(cell_symvalue(a));
}

/*
**************************************************************************
*
*/

#define cellvectorlength(c)   ((int)tr7_head_uvalue((c)->vector.head))
#define vectorlength(t)       cellvectorlength(tr7_to_cell(t))

static void fill_vector(tr7_t vec, tr7_t obj)
{
   tr7_cell_t x = tr7_to_cell(vec);
   int i = cellvectorlength(x);
   while (i)
      x->vector.items[--i] = obj;
}

static tr7_t vector_elem(tr7_t vec, int ielem)
{
   tr7_cell_t x = tr7_to_cell(vec);
   return x->vector.items[ielem];
}

static tr7_t set_vector_elem(tr7_t vec, int ielem, tr7_t a)
{
   tr7_cell_t x = tr7_to_cell(vec);
   return x->vector.items[ielem] = a;
}

static tr7_t get_vector_object(scheme * sc, int len, tr7_t init)
{
   tr7_t result;
   tr7_cell_t vec = (tr7_cell_t) get_items(sc, 1 + len, 0);
   if (vec == NULL) {
      return tr7_NIL;
   }
   /* Record it as a vector so that gc understands it. */
   vec->vector.head = tr7_make_head(len, TR7_HEAD_KIND_VECTOR);
   result = tr7_from_cell(vec);
   fill_vector(result, init);
   push_recent_alloc(sc, result);
   return result;
}

static tr7_t mk_vector(scheme * sc, int len)
{
   return get_vector_object(sc, len, tr7_NIL);
}

/*
**************************************************************************
*
*/

#define SYMBOL_DICTIONARY_SIZE 461

static tr7_t oblist_initial_value(scheme * sc, int size)
{
   return mk_vector(sc, size);  /* probably should be bigger */
}

static tr7_t oblist_get(scheme * sc, const char *name, int create)
{
   int (*cmp)(const char *, const char *);
   int location;
   tr7_t x, h, s;
   char *n;

   location = hash_fn(name) % vectorlength(sc->oblist);
   h = x = vector_elem(sc->oblist, location);
   cmp = sc->foldcase ? stricmp : strcmp;
   while (!tr7_is_NIL(x)) {
      s = car(x);
      n = symname(s);
      if (cmp(name, n) == 0) {
         return s;
      }
      x = cdr(x);
   }
   if (!create)
      s = tr7_NIL;
   else {
      s = mk_symbol(sc, name);
      set_vector_elem(sc->oblist, location, cons(sc, s, h));
   }
   return s;
}

/* get new symbol */
tr7_t get_symbol(scheme * sc, const char *name)
{
   return oblist_get(sc, name, 1);
}

static tr7_t oblist_all_symbols(scheme * sc)
{
   int i;
   tr7_t x;
   tr7_t ob_list = tr7_NIL;

   for (i = 0; i < vectorlength(sc->oblist); i++) {
      for (x = vector_elem(sc->oblist, i); !tr7_is_NIL(x); x = cdr(x)) {
         ob_list = cons(sc, x, ob_list);
      }
   }
   return ob_list;
}

/*
**************************************************************************
*
*/


/* The interaction-environment has about 300 variables in it. */
#define ENVIRONMENT_BASE_SIZE    461

#define cellenvupper(c)  ((c)->_env._upper)
#define cellenvlower(c)  ((c)->_env._lower)
#define envupper(t)      cellenvupper(tr7_to_cell(t))
#define envlower(t)      cellenvlower(tr7_to_cell(t))


tr7_t mk_environment(scheme * sc, tr7_t lower)
{
   tr7_cell_t x;
   tr7_t upper;

   if (tr7_is_NIL(lower)) {
      upper = mk_vector(sc, 461);
   }
   else {
      upper = tr7_NIL;          /* empty list */
   }

   x = (tr7_cell_t) get_items(sc, 3, 0);
   cellflag(x) = TR7_HEAD_KIND_ENVIRONMENT;
   cellenvupper(x) = upper;
   cellenvlower(x) = lower;
   push_recent_alloc(sc, tr7_from_cell(x));

   return tr7_from_cell(x);
}

/*
**************************************************************************
*
*/


#define procnum(t)       ((enum scheme_opcodes)tr7_to_proc(t))

INLINE int is_proc(tr7_t t)
{
   return tr7_is_proc(t);
}


static tr7_t mk_proc(scheme * sc, enum scheme_opcodes op)
{
   return tr7_from_proc((int) op);
}

static const char *procname(tr7_t x);

/*
**************************************************************************
*
*/

tr7_t mk_foreign_func(scheme * sc, foreign_func f)
{
   tr7_cell_t x = (tr7_cell_t) get_items(sc, 2, 0);

   cellflag(x) = TR7_HEAD_KIND_FOREIGN;
   x->_ff._ff = f;
   push_recent_alloc(sc, tr7_from_cell(x));
   return tr7_from_cell(x);
}

/*
**************************************************************************
*
*/

#define cellclocode(c)  ((c)->_closure._code)
#define cellcloenv(c)   ((c)->_closure._env)
#define clocode(t)      cellclocode(tr7_to_cell(t))
#define cloenv(t)       cellcloenv(tr7_to_cell(t))

INLINE tr7_t closure_code(tr7_t p)
{
   return clocode(p);
}

INLINE tr7_t closure_env(tr7_t p)
{
   return cloenv(p);
}

/* make closure. c is code. e is environment */
static tr7_t mk_closure(scheme * sc, tr7_t code, tr7_t env)
{
   tr7_cell_t x = (tr7_cell_t) get_items(sc, 3, 0);

   cellflag(x) = TR7_HEAD_KIND_CLOSURE;
   cellclocode(x) = code;
   cellcloenv(x) = env;
   push_recent_alloc(sc, tr7_from_cell(x));
   return tr7_from_cell(x);
}

/*
**************************************************************************
*
*/

tr7_t mk_macro(scheme * sc, tr7_t p)
{
   if (is_closure(p))
      cellflag(tr7_to_cell(p)) = TR7_HEAD_KIND_MACRO;
   return p;
}

/*
**************************************************************************
*
*/

#define cell_cont_dump(c)     ((c)->_continuation._dump)
#define cont_dump(t)          cell_cont_dump(tr7_to_cell(t))

/* make continuation. */
static tr7_t mk_continuation(scheme * sc, tr7_t d)
{
   tr7_cell_t x = (tr7_cell_t) get_items(sc, 2, 0);

   cellflag(x) = TR7_HEAD_KIND_CONTINUATION;
   cell_cont_dump(x) = d;
   push_recent_alloc(sc, tr7_from_cell(x));
   return tr7_from_cell(x);
}

/*
**************************************************************************
*
*/

#define cellproval(c)   ((c)->_promise._code_or_value)
#define cellprocode(c)  ((c)->_promise._code_or_value)
#define cellproenv(c)   ((c)->_promise._env)
#define proval(t)       cellproval(tr7_to_cell(t))
#define procode(t)      cellprocode(tr7_to_cell(t))
#define proenv(t)       cellproenv(tr7_to_cell(t))

INLINE int promise_has_value(tr7_t p)
{
   return typeflag(p) & TR7_HEAD_IMMUTABLE;
}

INLINE tr7_t promise_value(tr7_t p)
{
   return proval(p);
}

INLINE void promise_set_value(tr7_t p, tr7_t value)
{
   typeflag(p) |= TR7_HEAD_IMMUTABLE;
   proval(p) = value;
   proenv(p) = tr7_NIL;
}

INLINE tr7_t promise_code(tr7_t p)
{
   return procode(p);
}

INLINE tr7_t promise_env(tr7_t p)
{
   return proenv(p);
}

static tr7_t mk_promise(scheme * sc, tr7_t code, tr7_t env)
{
   tr7_cell_t x = (tr7_cell_t) get_items(sc, 3, 0);

   cellflag(x) = TR7_HEAD_KIND_PROMISE;
   cellprocode(x) = code;
   cellproenv(x) = env;
   push_recent_alloc(sc, tr7_from_cell(x));
   return tr7_from_cell(x);
}

static tr7_t mk_promise_value(scheme * sc, tr7_t value)
{
   tr7_cell_t x = (tr7_cell_t) get_items(sc, 3, 0);

   cellflag(x) = TR7_HEAD_KIND_PROMISE | TR7_HEAD_IMMUTABLE;
   cellprocode(x) = value;
   cellproenv(x) = tr7_NIL;
   push_recent_alloc(sc, tr7_from_cell(x));
   return tr7_from_cell(x);
}

/*
**************************************************************************
*
*/

#define RECORD_COUNT_WIDTH    5
#define typeid(t)             tr7_to_int(t)
#define typelength(t)         (tr7_to_int(t) & ((1 << RECORD_COUNT_WIDTH) - 1))
#define typeindex(t)          (tr7_to_int(t) >> RECORD_COUNT_WIDTH)
#define mk_typeid(idx,len)    (((idx) << RECORD_COUNT_WIDTH) | (len))
#define typeofid(id)          tr7_from_int(id)

#define cellrecordtype(c)     typeofid(tr7_head_uvalue((c)->record.head))
#define cellrecordlength(c)   ((int)(tr7_head_uvalue((c)->record.head) & ((1 << RECORD_COUNT_WIDTH) - 1)))
#define cellrecorditem(c,i)   ((c)->record.items[i])
#define recordtype(t)         cellrecordtype(tr7_to_cell(t))
#define recordlength(t)       cellrecordlength(tr7_to_cell(t))
#define recorditem(t,i)       cellrecorditem(tr7_to_cell(t),i)

static tr7_t mk_record(scheme * sc, tr7_t type, tr7_t init)
{
   tr7_t result;
   int i;
   int len;

   len = typelength(type);
   tr7_cell_t rec = (tr7_cell_t) get_items(sc, 1 + len, 0);
   if (rec == NULL) {
      return tr7_NIL;
   }

   /* Record it as a record so that gc understands it. */
   rec->record.head = tr7_make_head(typeid(type), TR7_HEAD_KIND_RECORD);
   i = 0;
   while (i < len) {
      if (!is_pair(init)) {
         return tr7_NIL;
      }
      rec->record.items[i++] = car(init);
      init = cdr(init);
   }

   result = tr7_from_cell(rec);
   push_recent_alloc(sc, result);
   return result;
}

/* implementation of (define-record-type ...) */
static int mk_type(scheme * sc, tr7_t spec)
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
   memo_recent_count = sc->recent_count;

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

   if (!is_pair(constructor))
      goto end;

   constr_name = car(constructor);
   if (!is_symbol(constr_name))
      goto end;

   constr_flds = cdr(constructor);

   /* check length */
   field_count = list_length(field_descs);
   if (field_count < 0)
      goto end;

   /* check that constructor arguments are symbols */
   iter = constr_flds;
   idx = field_count;
   while (idx >= 0 && is_pair(iter) && is_symbol(car(iter))) {
      iter = cdr(iter);
      idx--;
   }
   if (!tr7_is_NIL(iter) || 0 != idx)
      goto end;

   /* create the constructor */
   order = 1 + list_length(sc->types);
   tid = typeofid(mk_typeid(order, field_count));       /* tid is the type */
   type_record = cons3(sc, tid, type_name, constr_flds); /* triplet (tid name fields...) */
   sc->types = cons(sc, type_record, sc->types);
   sc->recent_count = memo_recent_count;
   environment_set(sc, sc->envir, constr_name, mk_closure(sc, list2(sc, constr_name, cons3(sc, mk_proc(sc, OP_TYPCON), tid, constr_name)), sc->envir), 1);
   sc->recent_count = memo_recent_count;
   environment_set(sc, sc->envir, pred_name, mk_closure(sc, list2(sc, pred_name, cons3(sc, mk_proc(sc, OP_TYPP), tid, pred_name)), sc->envir), 1);
   sc->recent_count = memo_recent_count;

   /* iterate over fields */
   idx = 0;
   iter = constr_flds;
   while (is_pair(iter)) {
      /* get field name from constructor */
      field_name = car(iter);
      if (!is_symbol(field_name))
         goto end;

      /* prepare next and check unic field name */
      iter = cdr(iter);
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

      environment_set(sc, sc->envir, access_name, mk_closure(sc, list2(sc, access_name, cons4(sc, mk_proc(sc, OP_TYPACC), tid, tr7_from_int(idx), access_name)), sc->envir), 1);
      sc->recent_count = memo_recent_count;

      /* optionaly creates the modifier */
      if (cnt == 2) {
         modif_name = pairs[1]->car;
         if (!is_symbol(modif_name))
            goto end;
         environment_set(sc, sc->envir, modif_name, mk_closure(sc, list2(sc, modif_name, cons4(sc, mk_proc(sc, OP_TYPMOD), tid, tr7_from_int(idx), modif_name)), sc->envir), 1);
         sc->recent_count = memo_recent_count;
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

#define transform_name(t) symname(car(tr7_to_cell(t)->_transform._literals))

static tr7_t mk_transform(scheme * sc, tr7_t name, tr7_t ellipsis, tr7_t literals, tr7_t rules, tr7_t envir)
{
   tr7_cell_t t;

   /* record the rule */
   t = (tr7_cell_t) get_items(sc, 5, 0);
   if (t == NULL)
      return tr7_NIL;

   t->_transform._head = TR7_HEAD_KIND_TRANSFORM;
   t->_transform._ellipsis = tr7_is_FALSE(tr7_memq(ellipsis, literals)) ? ellipsis : tr7_NIL;
   t->_transform._literals = cons(sc, name, literals);
   t->_transform._rules = rules;
   t->_transform._env = envir;

   return tr7_from_cell(t);
}

/*
**************************************************************************
*
*/

INLINE int is_immutable(tr7_t t)
{
   return tr7_is_cell(t) && (typeflag(t) & TR7_HEAD_IMMUTABLE);
}

INLINE void setimmutable(tr7_t t)
{
   if (tr7_is_cell(t))
      typeflag(t) |= TR7_HEAD_IMMUTABLE;
}

/*
**************************************************************************
*
*/

#define cellportof(p) ((p)->_port._port)
#define portof(p)     cellportof(tr7_to_cell(p))
INLINE int is_inport(tr7_t p)
{
   return is_port(p) && portof(p)->kind & port_input;
}

INLINE int is_outport(tr7_t p)
{
   return is_port(p) && portof(p)->kind & port_output;
}

static tr7_t mk_port(scheme * sc, port * p)
{
   tr7_cell_t x = (tr7_cell_t) get_items(sc, 2, 1);

   cellflag(x) = TR7_HEAD_KIND_PORT;
   cellportof(x) = p;
   push_recent_alloc(sc, tr7_from_cell(x));
   return tr7_from_cell(x);
}

static void finalize_port(scheme * sc, tr7_cell_t a)
{
   if (cellportof(a)->kind & port_file && cellportof(a)->rep.stdio.closeit) {
      port_close(sc, tr7_from_cell(a), port_input | port_output);
   }
   sc->free(cellportof(a));
}

/*
**************************************************************************
*
*/

/* allocates a memseg of count items */

static struct memseg *alloc_memseg(scheme * sc, size_t count)
{
   struct memseg *ms;
   tr7_item_t last;
   tr7_item_t p;
   size_t size;
   size_t nru32;

   /* compute sizes */
   nru32 = (count + 31) >> 5;   /* ((count + 31) / 32) */
   size = sizeof(struct memseg);
   size += nru32 << (2 + 1);    /* 2 * nru32 * sizeof(uint32_t) */
   size += count * sizeof(union tr7_item);

   /* allocates */
   ms = (struct memseg *) sc->malloc(size);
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
      p = (p->item = p + 1);
   p->item = NULL;

   /* end */
   return ms;
}

/* allocate new cell segments */
static int alloc_cellseg(scheme * sc, int n)
{
   long i;
   int k;
   struct memseg *ms;

   for (k = 0; k < n; k++) {
      if (sc->segment_count >= ITEM_NSEGMENT)
         return k;
      ms = alloc_memseg(sc, ITEM_SEGSIZE);
      if (ms == 0)
         return k;

      i = sc->segment_count++;
      while (i > 0 && sc->segments[i - 1] > ms) {
         sc->segments[i] = sc->segments[i - 1];
         i = i - 1;
      }
      sc->segments[i] = ms;
      sc->free_items += ms->count;
   }
   return n;
}

static tr7_item_t find_consecutive_items(scheme * sc, int n, int final)
{
   struct memseg *ms;
   tr7_item_t *px, x, y, z;
   int c;
   int i;

   i = sc->segment_count;
   while (i > 0) {
      i--;
      ms = sc->segments[i];
      px = &ms->frees;
      while ((x = *px) != NULL) {
         c = 1;
         y = x;
         while (c < n && y->item == (z = y + 1)) {
            y = z;
            c++;
         }
         if (c >= n) {
            *px = y->item;
            sc->free_items -= n;
            if (final) {
               i = (int) (x - ms->items);
               ms->final[i >> 5] |= ((uint32_t) 1) << (i & 31);
            }
            return x;
         }
         px = &(x->item);
      }
   }
   return NULL;
}

/*
 * Allocation of n consecutive items in the heap of 'sc'.
 * Returns a pointer to the first item or NULL on memory depletion.
 * The boolean 'final' tells to set of not the finalize bit for the
 * allocated bloc.
 */
static tr7_item_t get_items(scheme * sc, int n, int final)
{
   tr7_item_t x;

   if (sc->no_memory) {
      return NULL;
   }

   /* Are there any cells available? */
   if (n < sc->free_items) {
      x = find_consecutive_items(sc, n, final);
      if (x != NULL) {
         return x;
      }
   }

   /* If not, try gc'ing some */
   gc(sc);
   x = find_consecutive_items(sc, n, final);
   if (x != NULL) {
      return x;
   }

   /* If there still aren't, try getting more heap */
   if (!alloc_cellseg(sc, 1)) {
      sc->no_memory = 1;
      return NULL;
   }

   x = find_consecutive_items(sc, n, final);
   if (x != NULL) {
      return x;
   }

   /* If all fail, report failure */
   sc->no_memory = 1;
   return NULL;
}

/* To retain recent allocs before interpreter knows about them -
   Tehom */

static int contains(tr7_t lst, tr7_t elem)
{
   return tr7eq(lst, elem)
       || (is_pair(lst)
           && (tr7eq(car(lst), elem)
               || tr7eq(cdr(lst), elem)
               || contains(car(lst), elem)
               || contains(cdr(lst), elem)
           ));
}

static void pack_recents(scheme * sc)
{
   int i, j;
   tr7_t a, b;

   i = sc->recent_count;
   while (i) {
      a = sc->recents[--i];
      j = i;
      while (j) {
         b = sc->recents[--j];
         if (contains(b, a)) {
            sc->recents[i] = sc->recents[--sc->recent_count];
            break;
         }
         if (contains(a, b)) {
            sc->recents[j] = a;
            sc->recents[i] = sc->recents[--sc->recent_count];
            break;
         }
      }
   }
}

static void push_recent_alloc(scheme * sc, tr7_t last)
{
   int i;

   if (!sc->no_recent) {
      if (sc->recent_count == NRECENTS)
         pack_recents(sc);
      i = sc->recent_count++;
      if (i < NRECENTS)
         sc->recents[i] = last;
      else {
         fprintf(stderr, "\ntoo much recents: %d\n", sc->recent_count);
         tr7_pair_t holder;
         tr7_t scdr = paircdr(&sc->_sink);
         paircdr(&sc->_sink) = last;
         holder = (tr7_pair_t) get_items(sc, 3, 0);
         paircar(holder) = last;
         paircdr(holder) = tr7_NIL;
         if (tr7_is_NIL(scdr)) {
            paircar(&sc->_sink) = tr7_from_pair(holder);
         }
         else {
            paircdr(tr7_to_pair(scdr)) = tr7_from_pair(holder);
         }
         paircdr(&sc->_sink) = tr7_from_pair(holder);
      }
   }
}

static INLINE void ok_to_freely_gc(scheme * sc)
{
   sc->recent_count = 0;
   paircar(&sc->_sink) = tr7_NIL;
   paircdr(&sc->_sink) = tr7_NIL;
}

/* ========== garbage collector ========== */

static int setmarked(scheme * sc, tr7_item_t c, int count)
{
   struct memseg *ms;
   int i;
   int j;

   i = sc->segment_count;
   while (i > 0) {
      ms = sc->segments[--i];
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
static void mark(scheme * sc, tr7_t o)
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

   case TR7_KIND_REAL:
      setmarked(sc, (tr7_item_t) tr7_to_real(a), NRITEMTYPE(double));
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
   if (setmarked(sc, (tr7_item_t) p, 2))
      goto mark_next;

   /* down car */
   x = paircar(p);
   paircar(p) = t;
   /* down */
   t = i2tr7(tr72i(a) ^ TR7_MASK_PTR);    /* note that moved car */
   a = x;
   goto mark_a;

 mark_cell:
   c = tr7_to_cell(a);
   if (setmarked(sc, (tr7_item_t) c, 1))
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
   setmarked(sc, ((tr7_item_t) c) + 1, i);
   goto mark_next;

 mark_cell_items:
   setmarked(sc, ((tr7_item_t) c) + 1, i);
   if (--i > T_MAX_MARKIDX) {
      /* too much items */
      mark(sc, c->vector.items[i]);
      while (i)
         mark(sc, c->vector.items[--i]);
      goto mark_next;
   }

   /* backtrack algo E */
   cellflag(c) = T_SET_MARKIDX(cellflag(c), i);
   x = c->vector.items[i];
   c->vector.items[i] = t;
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
      x = paircar(p);
      paircar(p) = a;
      a = paircdr(p);
      paircdr(p) = x;
      goto mark_a;
   }

   if (tr7_is_pair(t)) {
      p = tr7_to_pair(t);
      /* restore cdr */
      x = paircdr(p);
      paircdr(p) = a;
      /* up */
      a = t;
      t = x;
      goto mark_next;
   }

   c = tr7_to_cell(t);
   i = T_GET_MARKIDX(cellflag(c));
   x = c->vector.items[i];
   c->vector.items[i] = a;
   if (i > 0) {
      i--;
      cellflag(c) = T_SET_MARKIDX(cellflag(c), i);
      a = c->vector.items[i];
      c->vector.items[i] = x;
      goto mark_a;
   }

   a = t;
   t = x;
   goto mark_next;
}

/* garbage collection. parameter a is marked. */
static void gc(scheme * sc)
{
   struct memseg *ms;
   tr7_item_t y, *p;
   tr7_cell_t c;
   int i, j, ji, n;
   uint32_t jm;
   size_t nru32;
   long prev;

   if (sc->gc_verbose) {
      putstr(sc, "gc...");
   }

   i = sc->segment_count;
   while (i > 0) {
      ms = sc->segments[--i];
      nru32 = (ms->count + 31) >> 5;    /* ((count + 31) / 32) */
      memset(ms->marked, 0, nru32 << 2);        /* nothing marked */
   }

   /* mark system globals */
   mark(sc, sc->oblist);
   mark(sc, sc->global_env);
   mark(sc, sc->types);

   /* mark current registers */
   mark(sc, sc->args);
   mark(sc, sc->envir);
   mark(sc, sc->code);
   sc->dumpsave = tr7_NIL;
   mark(sc, sc->dump);
   mark(sc, sc->value);
   mark(sc, sc->inport);
   mark(sc, sc->save_inport);
   mark(sc, sc->outport);
   mark(sc, sc->loadport);

   /* Mark recent objects the interpreter doesn't know about yet. */
   i = sc->recent_count;
   while (i)
      mark(sc, sc->recents[--i]);
   mark(sc, paircar(&sc->_sink));
   mark(sc, paircdr(&sc->_sink));
   /* Mark any older stuff above nested C calls */
   mark(sc, sc->c_nest);

   /* garbage collect */
   prev = sc->free_items;
   sc->free_items = 0;
   /* free-list is kept sorted by address so as to maintain consecutive
      ranges, if possible, for use with vectors. Here we scan the cells
      (which are also kept sorted by address) downwards to build the
      free-list in sorted order.
    */
   i = sc->segment_count;
   while (i > 0) {
      n = 0;
      ms = sc->segments[--i];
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
                  finalize_string(sc, c);
                  break;
               case TR7_HEAD_KIND_SYMBOL:
                  finalize_symbol(sc, c);
                  break;
               case TR7_HEAD_KIND_PORT:
                  finalize_port(sc, c);
                  break;
               default:
                  break;
               }
            }
            *p = y;
            p = &y->item;
            ++n;
         }
      }
      sc->free_items += n;
      *p = NULL;
   }

   if (sc->gc_verbose) {
#if 1
      char msg[80];
      snprintf(msg, sizeof msg, "done: %ld items were recovered (%ld).\n", (sc->free_items - prev), (long) ((sizeof(union tr7_item)) * (sc->free_items - prev))
          );
#else
      char msg[120];
      snprintf(msg, sizeof msg, "done: %ld items were recovered (%ld), %ld free now (%ld/%ld).\n",
               (sc->free_items - prev),
               (long) ((sizeof(union tr7_item)) * (sc->free_items - prev)),
               sc->free_items, (long) (sc->free_items * (long) sizeof(union tr7_item)), (long) (sc->segment_count * (long) sizeof(union tr7_item) * ITEM_SEGSIZE)
          );
#endif
      putstr(sc, msg);
   }
}

/*
**************************************************************************
*
*/
/* ========== atoms implementation  ========== */

static long binary_decode(const char *s)
{
   long x = 0;

   while (*s != 0 && (*s == '1' || *s == '0')) {
      x <<= 1;
      x += *s - '0';
      s++;
   }

   return x;
}

/* make symbol or number atom from string */
static tr7_t mk_atom(scheme * sc, char *q)
{
   char c, *p;
   int has_dec_point = 0;
   int has_fp_exp = 0;

   p = q;
   c = *p++;
   if ((c == '+') || (c == '-')) {
      c = *p++;
      if (c == '.') {
         has_dec_point = 1;
         c = *p++;
      }
      if (!isdigit(c)) {
         return (get_symbol(sc, strlwr(q)));
      }
   }
   else if (c == '.') {
      has_dec_point = 1;
      c = *p++;
      if (!isdigit(c)) {
         return (get_symbol(sc, strlwr(q)));
      }
   }
   else if (!isdigit(c)) {
      return (get_symbol(sc, strlwr(q)));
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
         return (get_symbol(sc, strlwr(q)));
      }
   }
   if (has_dec_point) {
      return mk_real(sc, atof(q));
   }
   return (mk_integer(sc, atol(q)));
}

/* make constant */
static tr7_t mk_sharp_const(scheme * sc, char *name)
{
   long x;
   char tmp[STRBUFFSIZE];

   if (!strcmp(name, "t") || !strcmp(name, "true"))
      return (tr7_TRUE);
   else if (!strcmp(name, "f") || !strcmp(name, "false"))
      return (tr7_FALSE);
   else if (*name == 'o') {     /* #o (octal) */
      snprintf(tmp, STRBUFFSIZE, "0%s", name + 1);
      sscanf(tmp, "%lo", (long unsigned *) &x);
      return (mk_integer(sc, x));
   }
   else if (*name == 'd') {     /* #d (decimal) */
      sscanf(name + 1, "%ld", (long int *) &x);
      return (mk_integer(sc, x));
   }
   else if (*name == 'x') {     /* #x (hex) */
      snprintf(tmp, STRBUFFSIZE, "0x%s", name + 1);
      sscanf(tmp, "%lx", (long unsigned *) &x);
      return (mk_integer(sc, x));
   }
   else if (*name == 'b') {     /* #b (binary) */
      x = binary_decode(name + 1);
      return (mk_integer(sc, x));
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

static int file_push(scheme * sc, const char *fname)
{
   FILE *fin = NULL;

   if (sc->file_i == MAXFIL - 1)
      return 0;
   fin = fopen(fname, "r");
   if (fin != 0) {
      sc->file_i++;
      sc->load_stack[sc->file_i].kind = port_file | port_input;
      sc->load_stack[sc->file_i].rep.stdio.file = fin;
      sc->load_stack[sc->file_i].rep.stdio.closeit = 1;
      sc->nesting_stack[sc->file_i] = 0;
      portof(sc->loadport) = sc->load_stack + sc->file_i;

#if SHOW_ERROR_LINE
      sc->load_stack[sc->file_i].rep.stdio.curr_line = 0;
      if (fname)
         sc->load_stack[sc->file_i].rep.stdio.filename = store_string(sc, strlen(fname), fname, 0);
#endif
   }
   return fin != 0;
}

static void file_pop(scheme * sc)
{
   if (sc->file_i != 0) {
      sc->nesting = sc->nesting_stack[sc->file_i];
      port_close(sc, sc->loadport, port_input);
      sc->file_i--;
      portof(sc->loadport) = sc->load_stack + sc->file_i;
   }
}

static int file_interactive(scheme * sc)
{
   return sc->file_i == 0 && sc->load_stack[0].rep.stdio.file == stdin && portof(sc->inport)->kind & port_file;
}

static port *port_rep_from_filename(scheme * sc, const char *fn, int prop)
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
   pt = port_rep_from_file(sc, f, prop);
   pt->rep.stdio.closeit = 1;

#if SHOW_ERROR_LINE
   if (fn)
      pt->rep.stdio.filename = store_string(sc, strlen(fn), fn, 0);

   pt->rep.stdio.curr_line = 0;
#endif
   return pt;
}

static tr7_t port_from_filename(scheme * sc, const char *fn, int prop)
{
   port *pt;
   pt = port_rep_from_filename(sc, fn, prop);
   if (pt == 0) {
      return tr7_NIL;
   }
   return mk_port(sc, pt);
}

static port *port_rep_from_file(scheme * sc, FILE * f, int prop)
{
   port *pt;

   pt = (port *) sc->malloc(sizeof *pt);
   if (pt == NULL) {
      return NULL;
   }
   pt->kind = port_file | prop;
   pt->rep.stdio.file = f;
   pt->rep.stdio.closeit = 0;
   return pt;
}

static tr7_t port_from_file(scheme * sc, FILE * f, int prop)
{
   port *pt;
   pt = port_rep_from_file(sc, f, prop);
   if (pt == 0) {
      return tr7_NIL;
   }
   return mk_port(sc, pt);
}

static port *port_rep_from_string(scheme * sc, char *start, char *past_the_end, int prop)
{
   port *pt;
   pt = (port *) sc->malloc(sizeof(port));
   if (pt == 0) {
      return 0;
   }
   pt->kind = port_string | prop;
   pt->rep.string.start = start;
   pt->rep.string.curr = start;
   pt->rep.string.past_the_end = past_the_end;
   return pt;
}

static tr7_t port_from_string(scheme * sc, char *start, char *past_the_end, int prop)
{
   port *pt;
   pt = port_rep_from_string(sc, start, past_the_end, prop);
   if (pt == 0) {
      return tr7_NIL;
   }
   return mk_port(sc, pt);
}

#define BLOCK_SIZE 256

static port *port_rep_from_scratch(scheme * sc)
{
   port *pt;
   char *start;
   pt = (port *) sc->malloc(sizeof(port));
   if (pt == 0) {
      return 0;
   }
   start = sc->malloc(BLOCK_SIZE);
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

static tr7_t port_from_scratch(scheme * sc)
{
   port *pt;
   pt = port_rep_from_scratch(sc);
   if (pt == 0) {
      return tr7_NIL;
   }
   return mk_port(sc, pt);
}

static void port_close(scheme * sc, tr7_t p, int flag)
{
   port *pt = portof(p);
   pt->kind &= ~flag;
   if ((pt->kind & (port_input | port_output)) == 0) {
      if (pt->kind & port_file) {

#if SHOW_ERROR_LINE
         /* Cleanup is here so (close-*-port) functions could work too */
         pt->rep.stdio.curr_line = 0;

         if (pt->rep.stdio.filename)
            sc->free(pt->rep.stdio.filename);
#endif

         fclose(pt->rep.stdio.file);
      }
      pt->kind = port_free;
   }
}

/* get new character from input file */
static int inchar(scheme * sc)
{
   int c;
   port *pt;

   pt = portof(sc->inport);
   if (pt->kind & port_saw_EOF) {
      return EOF;
   }
   c = basic_inchar(pt);
   if (c == EOF && tr7eq(sc->inport, sc->loadport)) {
      /* Instead, set port_saw_EOF */
      pt->kind |= port_saw_EOF;

      /* file_pop(sc); */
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
static void backchar(scheme * sc, int c)
{
   port *pt;
   if (c == EOF)
      return;
   pt = portof(sc->inport);
   if (pt->kind & port_file) {
      ungetc(c, pt->rep.stdio.file);
   }
   else {
      if (pt->rep.string.curr != pt->rep.string.start) {
         --pt->rep.string.curr;
      }
   }
}

static int realloc_port_string(scheme * sc, port * p)
{
   char *start = p->rep.string.start;
   size_t new_size = p->rep.string.past_the_end - start + 1 + BLOCK_SIZE;
   char *str = sc->malloc(new_size);
   if (str) {
      memset(str, ' ', new_size - 1);
      str[new_size - 1] = '\0';
      strcpy(str, start);
      p->rep.string.start = str;
      p->rep.string.past_the_end = str + new_size - 1;
      p->rep.string.curr -= start - str;
      sc->free(start);
      return 1;
   }
   else {
      return 0;
   }
}

void putstr(scheme * sc, const char *s)
{
   port *pt = portof(sc->outport);
   if (pt->kind & port_file) {
      fputs(s, pt->rep.stdio.file);
   }
   else {
      for (; *s; s++) {
         if (pt->rep.string.curr != pt->rep.string.past_the_end) {
            *pt->rep.string.curr++ = *s;
         }
         else if (pt->kind & port_srfi6 && realloc_port_string(sc, pt)) {
            *pt->rep.string.curr++ = *s;
         }
      }
   }
}

static void putchars(scheme * sc, const char *s, int len)
{
   port *pt = portof(sc->outport);
   if (pt->kind & port_file) {
      fwrite(s, 1, len, pt->rep.stdio.file);
   }
   else {
      for (; len; len--) {
         if (pt->rep.string.curr != pt->rep.string.past_the_end) {
            *pt->rep.string.curr++ = *s++;
         }
         else if (pt->kind & port_srfi6 && realloc_port_string(sc, pt)) {
            *pt->rep.string.curr++ = *s++;
         }
      }
   }
}

void putcharacter(scheme * sc, int c)
{
   port *pt = portof(sc->outport);
   if (pt->kind & port_file) {
      fputc(c, pt->rep.stdio.file);
   }
   else {
      if (pt->rep.string.curr != pt->rep.string.past_the_end) {
         *pt->rep.string.curr++ = c;
      }
      else if (pt->kind & port_srfi6 && realloc_port_string(sc, pt)) {
         *pt->rep.string.curr++ = c;
      }
   }
}

/* read characters up to delimiter, but cater to character constants */
static char *readstr_upto(scheme * sc, char *delim)
{
   char *p = sc->strbuff;

   while ((p < &sc->strbuff[sizeof(sc->strbuff)]) && !is_one_of(delim, (*p++ = inchar(sc))));

   if (p == sc->strbuff + 2 && p[-2] == '\\') {
      *p = 0;
   }
   else {
      backchar(sc, p[-1]);
      *--p = '\0';
   }
   return sc->strbuff;
}

/* read string expression "xxx...xxx" */
static tr7_t readstrexp(scheme * sc)
{
   char *p = sc->strbuff;
   int c;
   int c1 = 0;
   enum { st_ok, st_bsl, st_x1, st_x2, st_oct1, st_oct2 } state = st_ok;

   for (;;) {
      c = inchar(sc);
      if (c == EOF || p >= &sc->strbuff[sizeof(sc->strbuff)]) {
         return tr7_FALSE;
      }
      switch (state) {
      case st_ok:
         switch (c) {
         case '\\':
            state = st_bsl;
            break;
         case '"':
            *p = 0;
            return mk_counted_string(sc, sc->strbuff, p - sc->strbuff);
         default:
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
            return tr7_FALSE;
         }
         break;
      case st_oct1:
      case st_oct2:
         if (c < '0' || c > '7') {
            *p++ = c1;
            backchar(sc, c);
            state = st_ok;
         }
         else {
            if (state == st_oct2 && c1 >= 32)
               return tr7_FALSE;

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

/* check c is in chars */
static INLINE int is_one_of(char *s, int c)
{
   if (c == EOF)
      return 1;
   while (*s)
      if (*s++ == c)
         return (1);
   return (0);
}

/* skip white characters */
static INLINE int skipspace(scheme * sc)
{
   int c = 0, curr_line = 0;

   do {
      c = inchar(sc);
#if SHOW_ERROR_LINE
      if (c == '\n')
         curr_line++;
#endif
   } while (isspace(c));

/* record it */
#if SHOW_ERROR_LINE
   if (sc->load_stack[sc->file_i].kind & port_file)
      sc->load_stack[sc->file_i].rep.stdio.curr_line += curr_line;
#endif

   if (c != EOF) {
      backchar(sc, c);
      return 1;
   }
   else {
      return EOF;
   }
}

/* get token */
static int token(scheme * sc)
{
   int c;
   c = skipspace(sc);
   if (c == EOF) {
      return (TOK_EOF);
   }
   switch (c = inchar(sc)) {
   case EOF:
      return (TOK_EOF);
   case '(':
      return (TOK_LPAREN);
   case ')':
      return (TOK_RPAREN);
   case '.':
      c = inchar(sc);
      if (is_one_of(" \n\t", c)) {
         return (TOK_DOT);
      }
      else {
         backchar(sc, c);
         backchar(sc, '.');
         return TOK_ATOM;
      }
   case '\'':
      return (TOK_QUOTE);
   case ';':
      while ((c = inchar(sc)) != '\n' && c != EOF);

#if SHOW_ERROR_LINE
      if (c == '\n' && sc->load_stack[sc->file_i].kind & port_file)
         sc->load_stack[sc->file_i].rep.stdio.curr_line++;
#endif

      if (c == EOF) {
         return (TOK_EOF);
      }
      else {
         return (token(sc));
      }
   case '"':
      return (TOK_DQUOTE);
   case BACKQUOTE:
      return (TOK_BQUOTE);
   case ',':
      if ((c = inchar(sc)) == '@') {
         return (TOK_ATMARK);
      }
      else {
         backchar(sc, c);
         return (TOK_COMMA);
      }
   case '#':
      c = inchar(sc);
      if (c == '(') {
         return (TOK_VEC);
      }
      else if (c == '!') {
         while ((c = inchar(sc)) != '\n' && c != EOF);

#if SHOW_ERROR_LINE
         if (c == '\n' && sc->load_stack[sc->file_i].kind & port_file)
            sc->load_stack[sc->file_i].rep.stdio.curr_line++;
#endif

         if (c == EOF) {
            return (TOK_EOF);
         }
         else {
            return (token(sc));
         }
      }
      else {
         backchar(sc, c);
         if (is_one_of(" tfodxb\\", c)) {
            return TOK_SHARP_CONST;
         }
         else {
            return (TOK_SHARP);
         }
      }
   default:
      backchar(sc, c);
      return (TOK_ATOM);
   }
}

/*
**************************************************************************
*
*/
/* ========== Routines for Printing ========== */
#define   ok_abbrev(x)   (is_pair(x) && tr7_is_NIL(cdr(x)))

static void printslashstring(scheme * sc, char *p, int len)
{
   int i;
   unsigned char *s = (unsigned char *) p;
   putcharacter(sc, '"');
   for (i = 0; i < len; i++) {
      if (*s == 0xff || *s == '"' || *s < ' ' || *s == '\\') {
         putcharacter(sc, '\\');
         switch (*s) {
         case '"':
            putcharacter(sc, '"');
            break;
         case '\n':
            putcharacter(sc, 'n');
            break;
         case '\t':
            putcharacter(sc, 't');
            break;
         case '\r':
            putcharacter(sc, 'r');
            break;
         case '\\':
            putcharacter(sc, '\\');
            break;
         default:{
               int d = *s / 16;
               putcharacter(sc, 'x');
               if (d < 10) {
                  putcharacter(sc, d + '0');
               }
               else {
                  putcharacter(sc, d - 10 + 'A');
               }
               d = *s % 16;
               if (d < 10) {
                  putcharacter(sc, d + '0');
               }
               else {
                  putcharacter(sc, d - 10 + 'A');
               }
            }
         }
      }
      else {
         putcharacter(sc, *s);
      }
      s++;
   }
   putcharacter(sc, '"');
}


/* Uses internal buffer unless string tr7_t is already available */
static void atom2str(scheme * sc, tr7_t l, int f, char **pp, int *plen)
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
   else if (is_port(l)) {
      p = "#<PORT>";
   }
   else if (is_number(l)) {
      p = sc->strbuff;
      if (f <= 1 || f == 10) {  /* f is the base for numbers if > 1 */
         num n = nvalue(l);
         if (n.is_fixnum) {
            snprintf(p, STRBUFFSIZE, "%ld", n.value.ivalue);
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
         long v = ivalue(l);
         if (f == 16) {
            if (v >= 0)
               snprintf(p, STRBUFFSIZE, "%lx", v);
            else
               snprintf(p, STRBUFFSIZE, "-%lx", -v);
         }
         else if (f == 8) {
            if (v >= 0)
               snprintf(p, STRBUFFSIZE, "%lo", v);
            else
               snprintf(p, STRBUFFSIZE, "-%lo", -v);
         }
         else if (f == 2) {
            unsigned long b = (v < 0) ? -v : v;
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
   else if (is_string(l)) {
      if (!f) {
         p = strvalue(l);
      }
      else {                    /* Hack, uses the fact that printing is needed */
         *pp = sc->strbuff;
         *plen = 0;
         printslashstring(sc, strvalue(l), strlength(l));
         return;
      }
   }
   else if (tr7_is_char(l)) {
      int c = (int)tr7_to_char(l);
      p = sc->strbuff;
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
   else if (is_proc(l)) {
      p = sc->strbuff;
      snprintf(p, STRBUFFSIZE, "#<%s PROCEDURE %ld>", procname(l), (long) procnum(l));
   }
   else if (tr7_is_keyword(l)) {
      p = sc->strbuff;
      snprintf(p, STRBUFFSIZE, "#<%s KEYWORD %d>", keywordname(l), (int) tr7_to_keyword(l));
   }
   else if (is_macro(l)) {
      p = "#<MACRO>";
   }
   else if (is_closure(l)) {
      p = "#<CLOSURE>";
   }
   else if (is_promise(l)) {
      p = "#<PROMISE>";
   }
   else if (is_foreign(l)) {
      p = sc->strbuff;
      snprintf(p, STRBUFFSIZE, "#<FOREIGN PROCEDURE %ld>", 0L /* TODO: it was procnum(l) */ );
   }
   else if (is_continuation(l)) {
      p = "#<CONTINUATION>";
   }
   else if (is_record(l)) {
      p = "#<RECORD>";
   }
   else if (is_transform(l)) {
      p = sc->strbuff;
      snprintf(p, STRBUFFSIZE, "#<SYNTAX %s>", transform_name(l));
   }
   else {
      p = "#<ERROR>";
   }
   *pp = p;
   *plen = strlen(p);
}

/* print atoms */
static void printatom(scheme * sc, tr7_t l, int f)
{
   char *p;
   int len;
   atom2str(sc, l, f, &p, &len);
   putchars(sc, p, len);
}

static void print_item(scheme * sc, tr7_t item)
{
#define STACKSIZE 8
   tr7_t stack[STACKSIZE];
   int top, i, idxs[STACKSIZE], n;

   top = 0;
   for (;;) {
      /* loop print item */
      for (;;) {
         if (is_vector(item)) {
            if (!vectorlength(item)) {
               putstr(sc, "#()");
               break;
            }
            else if (top == STACKSIZE) {
               print_item(sc, item);
               break;
            }
            else {
               putstr(sc, "#(");
               idxs[top] = 1;
               stack[top] = item;
               top++;
               item = vector_elem(item, 0);
            }
         }
         else if (is_environment(item)) {
            putstr(sc, "#<ENVIRONMENT>");
            break;
         }
         else if (!is_pair(item)) {
            printatom(sc, item, sc->print_flag);
            break;
         }
         else if (tr7eq(car(item), sc->QUOTE)
                  && ok_abbrev(cdr(item))) {
            putstr(sc, "'");
            item = cadr(item);
         }
         else if (tr7eq(car(item), sc->QQUOTE)
                  && ok_abbrev(cdr(item))) {
            putstr(sc, "`");
            item = cadr(item);
         }
         else if (tr7eq(car(item), sc->UNQUOTE)
                  && ok_abbrev(cdr(item))) {
            putstr(sc, ",");
            item = cadr(item);
         }
         else if (tr7eq(car(item), sc->UNQUOTESP)
                  && ok_abbrev(cdr(item))) {
            putstr(sc, ",@");
            item = cadr(item);
         }
         else {
            if (top == STACKSIZE) {
               print_item(sc, item);
               break;
            }
            else {
               putstr(sc, "(");
               idxs[top] = 0;
               stack[top] = cdr(item);
               top++;
               item = car(item);
            }
         }
      }

      /* loop search next item */
      for (;;) {
         if (top == 0) {
            return;
         }
         n = top - 1;
         i = idxs[n];
         item = stack[n];
         if (i) {
            if (i >= vectorlength(item)) {
               putstr(sc, ")");
               top = n;
            }
            else {
               idxs[n] = i + 1;
               putstr(sc, " ");
               item = vector_elem(item, i);
               break;
            }
         }
         else {
            if (tr7_is_NIL(item)) {
               putstr(sc, ")");
               top = n;
            }
            else if (is_pair(item)) {
               stack[n] = cdr(item);
               putstr(sc, " ");
               item = car(item);
               break;
            }
            else {
               putstr(sc, " . ");
               stack[n] = tr7_NIL;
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

static tr7_t list_star(scheme * sc, tr7_t d)
{
   tr7_t p, q;
   if (tr7_is_NIL(cdr(d))) {
      return car(d);
   }
   p = cons(sc, car(d), cdr(d));
   q = p;
   while (!tr7_is_NIL(cdr(cdr(p)))) {
      d = cons(sc, car(p), cdr(p));
      if (!tr7_is_NIL(cdr(cdr(p)))) {
         p = cdr(d);
      }
   }
   cdr(p) = car(cdr(p));
   return q;
}

/* reverse list -- produce new list */
static tr7_t reverse(scheme * sc, tr7_t a)
{
   tr7_t p = tr7_NIL;

   for (; is_pair(a); a = cdr(a)) {
      p = cons(sc, car(a), p);
   }
   return (p);
}

/* reverse list --- in-place */
static tr7_t reverse_in_place(tr7_t term, tr7_t list)
{
   tr7_t p = list, result = term, q;

   while (is_pair(p)) {
      q = cdr(p);
      cdr(p) = result;
      result = p;
      p = q;
   }
   return result;
}

/* append list -- produce new list (in reverse order) */
static tr7_t revappend(scheme * sc, tr7_t a, tr7_t b)
{
   tr7_t result = a;
   tr7_t p = b;

   while (is_pair(p)) {
      result = cons(sc, car(p), result);
      p = cdr(p);
   }

   if (tr7_is_NIL(p)) {
      return result;
   }

   return tr7_FALSE;            /* signal an error */
}

/* equivalence of atoms */
int eqv(tr7_t a, tr7_t b)
{
   if (tr7eq(a, b))
      return 1;

   if (is_string(a)) {
      if (is_string(b))
         return (strvalue(a) == strvalue(b));
   }
   else if (is_number(a)) {
      if (is_number(b))
         return num_eq(nvalue(a), nvalue(b));   /*TODO: optimize for reals */
   }
   return 0;
}

int equal(tr7_t a, tr7_t b)
{
   if (tr7eq(a, b))
      return 1;

   if (is_string(a)) {
      if (is_string(b))
         return !strcmp(strvalue(a), strvalue(b));
   }
   else if (is_number(a)) {
      if (is_number(b))
         return num_eq(nvalue(a), nvalue(b));   /*TODO: optimize for reals */
   }
   return 0;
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
      y = envupper(env);
      if (is_vector(y)) {
         location = hash_fn(symname(symbol)) % vectorlength(y);
         y = vector_elem(y, location);
      }
      while (!tr7_is_NIL(y)) {
         if (tr7eq(caar(y), symbol)) {
            *value = cdar(y);
            return 1;
         }
         y = cdr(y);
      }
      env = envlower(env);
   }
   return 0;
}

static int environment_set(scheme * sc, tr7_t env, tr7_t symbol, tr7_t value, int create)
{
   tr7_t h, y;
   int location = 0;

   while (!tr7_is_NIL(env)) {
      y = envupper(env);
      if (is_vector(y)) {
         location = hash_fn(symname(symbol)) % vectorlength(y);
         y = vector_elem(y, location);
      }
      h = y;
      while (!tr7_is_NIL(y)) {
         if (tr7eq(caar(y), symbol)) {
            cdar(y) = value;
            return 1;
         }
         y = cdr(y);
      }
      if (create) {
         h = cons(sc, cons(sc, symbol, value), h);
         y = envupper(env);
         if (is_vector(y)) {
            set_vector_elem(y, location, h);
         }
         else {
            envupper(env) = h;
         }
         return 1;
      }
      env = envlower(env);
   }
   return 0;
}

/* ========== Evaluation Cycle: handling bindings ========== */

static void new_frame_in_env(scheme * sc)
{
   sc->envir = mk_environment(sc, sc->envir);
}

static INLINE void new_slot_in_env(scheme * sc, tr7_t variable, tr7_t value)
{
   environment_set(sc, sc->envir, variable, value, 1);
}

static int is_binding_spec_ok(tr7_t binding, int values)
{
   tr7_t x, y;

   if (!is_pair(binding))
      return 0;

   x = car(binding);
   while (is_pair(x)) {
      y = car(x);
      if (!is_pair(y) || !is_pair(cdr(y)) || !tr7_is_NIL(cddr(y)))
         return 1;
      y = car(y);
      if (!values) {
         if (!is_symbol(y))
            return 0;
      }
      else {
         if (!is_pair(y))
            return 0;
         do {
            if (!is_symbol(car(y)))
               return 0;
            y = cdr(y);
         } while (is_pair(y));
         if (!tr7_is_NIL(y))
            return 0;
      }
      x = cdr(x);
   }
   if (!tr7_is_NIL(x))
      return 0;

   return 1;
}

static void predeclare_binding_rec(scheme * sc, tr7_t binding, tr7_t env)
{
   tr7_t y = binding;
   while (is_pair(y)) {
      environment_set(sc, env, caar(y), tr7_FALSE, 1);
      y = cdr(y);
   }
}

enum bind_list_status {
   BIND_LIST_OK,
   BIND_LIST_MORE,
   BIND_LIST_MISS,
   BIND_LIST_BAD
};

static enum bind_list_status bind_list(scheme * sc, tr7_t names, tr7_t values)
{
   while (is_pair(names)) {
      if (!is_pair(values))
         return BIND_LIST_MISS;
      new_slot_in_env(sc, car(names), car(values));
      names = cdr(names);
      values = cdr(values);
   }
   if (is_symbol(names))
      new_slot_in_env(sc, names, values);
   else if (!tr7_is_NIL(names)) /* || !tr7_is_NIL(values)) */
      return BIND_LIST_BAD;
   else if (!tr7_is_NIL(values))
      return BIND_LIST_MORE;
   return BIND_LIST_OK;
}

static void bind_letitem(scheme * sc, tr7_t def, tr7_t value)
{
   tr7_t item = car(def);
   if (is_pair(item))
      bind_list(sc, item, value);
   else
      new_slot_in_env(sc, item, value);
}

/* ========== Evaluation Cycle: handling tarnsformers ========== */

static int declare_transform(scheme * sc, tr7_t envir, tr7_t trfspec)
{
   tr7_t name;
   tr7_t ellipsis;
   tr7_t literals;
   tr7_t rules;
   tr7_t x, y;

   /* get the name */
   if (!is_pair(trfspec))
      goto error;
   name = car(trfspec);
   if (!is_symbol(name))
      goto error;

   /* enter the syntax-rules */
   trfspec = cdr(trfspec);
   if (!is_pair(trfspec))
      goto error;
   rules = car(trfspec);
   trfspec = cdr(trfspec);
   if (!tr7_is_NIL(trfspec) || !is_pair(rules))
      goto error;
   x = car(rules);
   if (!is_symbol(x) || strcmp(symname(x), "syntax-rules"))     /* TODO: adjust/optimize */
      goto error;

   /* get the ellipsis and the literals */
   rules = cdr(rules);
   if (!is_pair(rules))
      goto error;
   ellipsis = car(rules);
   if (!is_symbol(ellipsis)) {
      literals = ellipsis;
      ellipsis = sc->ELLIPSIS;
   }
   else {
      rules = cdr(rules);
      if (!is_pair(rules))
         goto error;
      literals = car(rules);
   }

   /* check the literals */
   x = literals;
   while (is_pair(x)) {
      if (!is_symbol(car(x)))
         goto error;
      x = cdr(x);
   }
   if (!tr7_is_NIL(x))
      goto error;

   /* get the rules */
   rules = cdr(rules);
   if (tr7_is_NIL(rules))
      goto error;

   /* check the rules */
   x = rules;
   while (is_pair(x)) {
      y = car(x);
      if (!is_pair(y) || !is_pair(car(y)))
         goto error;
      if (!tr7eq(caar(y), name))
         goto error;
      y = cdr(y);
      if (!is_pair(y))
         goto error;
      y = cdr(y);
      if (!tr7_is_NIL(y))
         goto error;
      x = cdr(x);
   }
   if (!tr7_is_NIL(x))
      goto error;

   /* record the rule */
   y = mk_transform(sc, name, ellipsis, literals, rules, sc->envir);
   if (!tr7_is_NIL(y))
      return environment_set(sc, envir, name, y, 1);

 error:
   return 0;
}




















struct trf {
   scheme *sc;                  /* the main scheme */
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
      putstr(trf->sc, "\n---------------------   matching\n");
      putstr(trf->sc, "      matching code:    ");
      print_item(trf->sc, scan);
      putstr(trf->sc, "\n");
      putstr(trf->sc, "      matching pattern: ");
      print_item(trf->sc, pattern);
      putstr(trf->sc, "\n");
      putstr(trf->sc, r ? "      YES\n" : "      NO\n");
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
         match = list2(trf->sc, pattern, tr7_from_int(trf->depth));
         trf->nonlitval = cons(trf->sc, match, trf->nonlitval);
      }
      x = cdr(match); /* skip recorded depth */

      /* capture the value */
      depth = 0;
      while (depth + 1 < trf->depth) {
         i = tr7_from_int(trf->indexes[depth++]);
         y = tr7_assq(cdr(x), i);
         if (tr7_is_FALSE(y)) {
            y = list1(trf->sc, i);
            set_cdr(x, cons(trf->sc, y, cdr(x)));
         }
         x = y;
      }
      /* append at end */
      while(!tr7_is_NIL(cdr(x)))
         x = cdr(x);
      set_cdr(x, list1(trf->sc, scan));
      return 1;
   }

   /* match list */
   if (is_pair(pattern)) {
      do {
         /* get the pattern head */
         pat = car(pattern);
         pattern = cdr(pattern);
         /* check if ellipsis follows */
         if (!is_pair(pattern) || !tr7eq(car(pattern), trf->ellipsis) || tr7_is_NIL(trf->ellipsis)) {
            /* no ellipsis, check if pair matching */
            if (!is_pair(scan) || !matching_transform(trf, pat, car(scan)))
               return 0;
            scan = cdr(scan);
         } else {
            /* check depth */
            depth = trf->depth++;
            if (depth >= (int)(sizeof trf->indexes / sizeof *trf->indexes))
               return 0;
            /* ellipsis... advance pattern */
            pattern = cdr(pattern);
            /* match longuest prefix, without capturing */
            capture = trf->capture;
            trf->capture = 0;
            i = y = scan;
            found = matching_transform(trf, pattern, i);
            while (is_pair(i) && matching_transform(trf, pat, car(i))) {
               i = cdr(i);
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
                  matching_transform(trf, pat, car(i));
                  i = cdr(i);
                  trf->indexes[depth]++;
               }
            }
            trf->depth--;
         }
      } while (is_pair(pattern));
      return matching_transform(trf, pattern, scan);
   }

   /* match vector */
   /* TODO */

   /* match others */
#if 0
      putstr(trf->sc, "      EQV{ ");
      print_item(trf->sc, pattern);
      putstr(trf->sc, " }{ ");
      print_item(trf->sc, scan);
      putstr(trf->sc, equal(pattern, scan) ? " } = yes\n" : " } = NO\n");
#endif
   return equal(pattern, scan);
}

#if 0
static tr7_t true_apply_transform(struct trf *trf, tr7_t template);
static tr7_t apply_transform(struct trf *trf, tr7_t template)
{
   tr7_t r;
   r = true_apply_transform(trf, template);
      putstr(trf->sc, "\n---------------------   transform\n");
      putstr(trf->sc, "      from: ");
      print_item(trf->sc, template);
      putstr(trf->sc, "\n");
      putstr(trf->sc, "      to:   ");
      print_item(trf->sc, r);
      putstr(trf->sc, "\n");
      putstr(trf->sc, trf->capture ? "      CAPTURE\n" : "      STOPPED\n");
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
            x = mk_symbol(trf->sc, symvalue(template));
            match = cons(trf->sc, template, x);
            trf->locals = cons(trf->sc, match, trf->locals);
         }
         return cdr(match);
      }

      /* the captured item */
      x = cdr(match);
      depth = tr7_to_int(car(x));
      x = cdr(x);
      d = 0;
      while (d + 1 < depth) {
         if (d >= trf->depth)
            return tr7_NIL;
         j = trf->indexes[d++];
         y = tr7_assq(tr7_from_int(j), x);
         if (tr7_is_FALSE(y))
            return tr7_NIL;
         x = cdr(y);
      }
      j = depth ? trf->indexes[d] : 0;
      while (j && is_pair(x)) {
         x = cdr(x);
         j--;
      }
      if (!is_pair(x))
         return tr7_NIL;
      trf->capture = 1;
      return car(x);
   }

   /* transform list */
   if (is_pair(template)) {
      /* special case of an ellipsis at start */
      t = car(template);
      template = cdr(template);
      if (tr7eq(t, trf->ellipsis) && !tr7_is_NIL(t)) {
         return is_pair(template) ? car(template) : template;
      }
      /* make a list */
      dlow = trf->depth;
      head = tail = tr7_NIL;
      for (;;) {
         /* yes, how many ellipsis ? */
         dupp = dlow;
         while (is_pair(template) && (x = car(template), !tr7_is_NIL(x)) && tr7eq(x, trf->ellipsis)) {
            dupp++;
            template = cdr(template);
         }
         /* followed by ellipsis ? */
         if (dlow == dupp) {
            /* no, not followed by ellipsis */
            x = apply_transform(trf, t);
            y = cons(trf->sc, x, tr7_NIL);
            if (tr7_is_NIL(tail))
               head = y;
            else
               set_cdr(tail, y);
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
                  y = cons(trf->sc, x, tr7_NIL);
                  if (tr7_is_NIL(tail))
                     head = y;
                  else
                     set_cdr(tail, y);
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
         if (!is_pair(template))
            break;
         t = car(template);
         template = cdr(template);
      }
      if (!tr7_is_NIL(template)) {
         x = apply_transform(trf, template);
         if (tr7_is_NIL(tail))
            head = x;
         else
            set_cdr(tail, x);
      }
      return head;
   }

   /* transform vector */
   /* TODO */

   /* transform others */
   return template;
}

#if 0
static tr7_t true_eval_transform(scheme * sc, tr7_t transform, tr7_t code);
static tr7_t eval_transform(scheme * sc, tr7_t transform, tr7_t code)
{
   tr7_t r;
   int opf = sc->print_flag;
   sc->print_flag = 1;
   r = true_eval_transform(sc, transform, code);
   sc->print_flag = opf;
   return r;
}
static tr7_t true_eval_transform(scheme * sc, tr7_t transform, tr7_t code)
#else
static tr7_t eval_transform(scheme * sc, tr7_t transform, tr7_t code)
#endif
{
   tr7_cell_t t;
   tr7_t pattern, rules, scanned, template, result;
   struct trf trf;

   /* retrieve the rules */
   t = tr7_to_cell(transform);
   trf.sc = sc;
   trf.ellipsis = t->_transform._ellipsis;
   trf.underscore = sc->UNDERSCORE;
   trf.literals = t->_transform._literals;
   trf.envir = t->_transform._env;
   rules = t->_transform._rules;
   scanned = cdr(code);
   while (!tr7_is_NIL(rules)) {
      /* inspect the rule */
      pattern = caar(rules);
      /* skip heads */
#define DEBUG_SYNTAX 0
#if DEBUG_SYNTAX
      putstr(sc, "\nmatching\n");
      putstr(sc, "      syntax match code:    ");
      print_item(sc, code);
      putstr(sc, "\n");
      putstr(sc, "      syntax match pattern: ");
      print_item(sc, pattern);
      putstr(sc, "\n");
#endif
      pattern = cdr(pattern);
      /* init match */
      trf.nonlitval = tr7_NIL;
      trf.locals = tr7_NIL;
      trf.capture = 0;
      trf.depth = 0;
      if (matching_transform(&trf, pattern, scanned)) {
#if DEBUG_SYNTAX
         putstr(sc, "      MATCHES\n");
#endif
         trf.capture = 1;
         trf.depth = 0;
         matching_transform(&trf, pattern, scanned);
#if DEBUG_SYNTAX
         putstr(sc, "\n      CAPTURES: ");
         print_item(sc, trf.nonlitval);
         putstr(sc, "\n\n");
#endif
         template = cadar(rules);
#if DEBUG_SYNTAX
         putstr(sc, "      transform from ");
         print_item(sc, template);
         putstr(sc, "\n");
#endif
         result = apply_transform(&trf, template);
#if DEBUG_SYNTAX
         putstr(sc, "      transform to ");
         print_item(sc, result);
         putstr(sc, "\n\n");
#endif
         return result;
      }
#if DEBUG_SYNTAX
      putstr(sc, "      NO MATCH\n");
#endif
      /* no match try next */
      rules = cdr(rules);
   }
   return tr7_NIL;
}
#undef DEBUG_SYNTAX










































/* ========== Evaluation Cycle: handlign exceptions ========== */

#define guard_dump(g) (tr7_to_cell(g)->_guard._dump)
#define guard_code(g) (tr7_to_cell(g)->_guard._code)
#define guard_env(g)  (tr7_to_cell(g)->_guard._env)

static tr7_t _s_get_guard(scheme * sc, tr7_t dump)
{
   tr7_cell_t x;

   /* skip stack until guard */
   while (!tr7_is_NIL(dump)) {
      x = tr7_to_cell(dump);
      if (tr7_cell_kind(x) == TR7_HEAD_KIND_STACK) {
         dump = x->_stack._dump;
      }
      else if (tr7_is_NIL(x->_guard._code)) {
         dump = x->_guard._env;
      }
      else {
         return dump;
      }
   }
   return tr7_NIL;
}

static void _s_guard(scheme * sc, tr7_t code)
{
   tr7_cell_t x;

   x = (tr7_cell_t) get_items(sc, 4, 0);
   x->_guard._head = TR7_HEAD_KIND_GUARD;
   x->_guard._dump = sc->dump;
   x->_guard._code = code;
   x->_guard._env = sc->envir;
   sc->dump = tr7_from_cell(x);
}

static void _s_reguard(scheme * sc, tr7_t guard)
{
   tr7_cell_t x, y;
   tr7_t re;

   x = (tr7_cell_t) get_items(sc, 4, 0);
   x->_guard._head = TR7_HEAD_KIND_GUARD;

   /* what was the guard of previous */
   y = tr7_to_cell(guard);
   re = _s_get_guard(sc, guard_dump(y));

   x->_guard._dump = sc->dump;
   x->_guard._code = tr7_NIL;
   if (tr7_is_NIL(re)) {
      x->_guard._env = tr7_NIL;
   }
   else {
      y = tr7_to_cell(re);
      x->_guard._env = y->_guard._dump;
   }
   sc->dump = tr7_from_cell(x);
}

/* ========== Evaluation Cycle: handling errors ========== */

enum {
   Cycle_Goto,
   Cycle_Return,
   Cycle_Error,
   Cycle_Exit
};

static int _Error_1(scheme * sc, const char *s, tr7_t a)
{
   const char *str = s;
   tr7_t x, t;
#if USE_ERROR_HOOK
   tr7_t y;
#endif

#if SHOW_ERROR_LINE
   char sbuf[STRBUFFSIZE];

   /* make sure error is not in REPL */
   if (sc->load_stack[sc->file_i].kind & port_file && sc->load_stack[sc->file_i].rep.stdio.file != stdin) {
      int ln = sc->load_stack[sc->file_i].rep.stdio.curr_line;
      const char *fname = sc->load_stack[sc->file_i].rep.stdio.filename;

      /* should never happen */
      if (!fname)
         fname = "<unknown>";

      /* we started from 0 */
      ln++;
      snprintf(sbuf, STRBUFFSIZE, "(%s : %i) %s", fname, ln, s);

      str = (const char *) sbuf;
   }
#endif
   t = mk_string(sc, str);

#if USE_ERROR_HOOK
   if (environment_get(sc->envir, sc->ERROR_HOOK, &x)) {
      y = tr7_NIL;
      if (!tr7_is_NIL(a)) {
         y = cons(sc, list2(sc, sc->QUOTE, a), y);
      }
      sc->code = cons3(sc, x, t, y);
      sc->op = (int) OP_EVAL;
      return Cycle_Error;
   }
#endif

   x = tr7_NIL;
   if (!tr7_is_NIL(a)) {
      x = cons(sc, a, x);
   }
   sc->args = cons(sc, t, x);
   sc->op = (int) OP_ERR0;
   return Cycle_Error;
}


/* ========== Evaluation Cycle: handling stack ========== */

/* Too small to turn into function */
#define Error_1(sc,s, a)        return _Error_1(sc,s,a)
#define Error_0(sc,s)           return _Error_1(sc,s,tr7_NIL)
#define s_goto(sc,a)            return ((sc->op = (int)(a)), Cycle_Goto)
#define s_return(sc,a)          return _s_return(sc,a)
#define s_save(sc,op,args,code) s_push(sc,op,args,code,sc->envir)
#define s_retbool(tf)           s_return(sc,(tf) ? tr7_TRUE : tr7_FALSE)

static int _s_return(scheme * sc, tr7_t a)
{
   tr7_cell_t x;
   tr7_t d;

   sc->value = a;
   d = sc->dump;

 again:
   /* should stop */
   if (tr7_is_NIL(d))
      return Cycle_Exit;

   /* skip guards */
   x = tr7_to_cell(d);
   if (tr7_cell_kind(x) == TR7_HEAD_KIND_GUARD) {
      d = x->_guard._dump;
      goto again;
   }

   /* return in fact */
   sc->op = tr7_head_value(x->_stack._head);
   sc->args = x->_stack._args;
   sc->envir = x->_stack._env;
   sc->code = x->_stack._code;
   sc->dump = x->_stack._dump;

   /* save the stack for fast reuse */
   x->_stack._dump = sc->dumpsave;
   sc->dumpsave = d;

   return Cycle_Return;         /* should not stop */
}

static void s_push(scheme * sc, enum scheme_opcodes op, tr7_t args, tr7_t code, tr7_t env)
{
   tr7_cell_t x;
   tr7_t d;

   d = sc->dumpsave;
   if (!tr7_is_NIL(d)) {
      x = tr7_to_cell(d);
      sc->dumpsave = x->_stack._dump;
   }
   else {
      x = (tr7_cell_t) get_items(sc, 5, 0);
      d = tr7_from_cell(x);
   }
   x->_stack._head = tr7_make_head(op, TR7_HEAD_KIND_STACK);
   x->_stack._dump = sc->dump;
   x->_stack._args = args;
   x->_stack._code = code;
   x->_stack._env = env;
   sc->dump = d;
}

/* ========== Evaluation Cycle ========== */

static int opexe_0(scheme * sc, enum scheme_opcodes op)
{
   tr7_t x, y, z, zz;

   switch (op) {
   case OP_LOAD:               /* load */
      if (file_interactive(sc)) {
         fprintf(portof(sc->outport)->rep.stdio.file, "Loading %s\n", strvalue(car(sc->args)));
      }
      if (!file_push(sc, strvalue(car(sc->args)))) {
         Error_1(sc, "unable to open", car(sc->args));
      }
      else {
         sc->args = mk_integer(sc, sc->file_i);
         s_goto(sc, OP_T0LVL);
      }

   case OP_T0LVL:              /* top level */
      /* If we reached the end of file, this loop is done. */
      if (portof(sc->loadport)->kind & port_saw_EOF) {
         if (sc->file_i == 0) {
            sc->args = tr7_NIL;
            s_goto(sc, OP_QUIT);
         }
         else {
            file_pop(sc);
            s_return(sc, sc->value);
         }
         /* NOTREACHED */
      }

      /* If interactive, be nice to user. */
      if (file_interactive(sc)) {
         sc->envir = sc->global_env;
         sc->dump = tr7_NIL;
         sc->dumpsave = tr7_NIL;
         putstr(sc, "\n");
         putstr(sc, prompt);
      }

      /* Set up another iteration of REPL */
      sc->nesting = 0;
      sc->save_inport = sc->inport;
      sc->inport = sc->loadport;
      s_save(sc, OP_T0LVL, tr7_NIL, tr7_NIL);
      s_save(sc, OP_VALUEPRINT, tr7_NIL, tr7_NIL);
      s_save(sc, OP_T1LVL, tr7_NIL, tr7_NIL);
      s_goto(sc, OP_READ_INTERNAL);

   case OP_T1LVL:              /* top level */
      sc->code = sc->value;
      sc->inport = sc->save_inport;
      s_goto(sc, OP_EVAL);

   case OP_READ_INTERNAL:      /* internal read */
      sc->tok = token(sc);
      if (sc->tok == TOK_EOF) {
         s_return(sc, tr7_EOF);
      }
      s_goto(sc, OP_RDSEXPR);

   case OP_VALUEPRINT:         /* print evaluation result */
      /* OP_VALUEPRINT is always pushed, because when changing from
         non-interactive to interactive mode, it needs to be
         already on the stack */
      if (sc->tracing) {
         putstr(sc, "\nGives: ");
      }
      if (file_interactive(sc)) {
         sc->print_flag = 1;
         print_item(sc, sc->value);
      }
      s_return(sc, sc->value);

   case OP_EVAL:               /* main part of evaluation */
#if USE_TRACING
      if (sc->tracing) {
         putstr(sc, "\nEval: ");
         print_item(sc, sc->code);
      }
#endif
      x = sc->code;
      if (!is_pair(x)) {
         if (!is_symbol(x)) {
            s_return(sc, x);
         }
         /* symbol */
         if (environment_get(sc->envir, x, &y)) {
            s_return(sc, y);
         }
         Error_1(sc, "eval: unbound variable:", x);
      }
      /* pair */
      x = car(x);
      if (!(is_symbol(x) && environment_get(sc->envir, x, &y))) {
         s_save(sc, OP_E0ARGS, tr7_NIL, sc->code);
         sc->code = x;
         s_goto(sc, OP_EVAL);
      }
      sc->value = y;
      sc->args = tr7_NIL;
      /* fallthrough */
      s_goto(sc, OP_E0ARGS);

   case OP_E0ARGS:             /* eval arguments */
      x = sc->value;
      if (tr7_is_keyword(x)) {
         sc->code = cdr(sc->code);
         s_goto(sc, tr7_to_keyword(sc->value));
      }
      if (is_transform(x)) {    /* syntax rule */
         y = eval_transform(sc, x, sc->code);
         if (tr7_is_NIL(y))
            Error_1(sc, "unmatched syntax:", sc->code);
         sc->code = y;
         s_goto(sc, OP_EVAL);
      }
      if (is_macro(x)) {        /* macro expansion */
         s_save(sc, OP_DOMACRO, tr7_NIL, tr7_NIL);
         sc->args = cons(sc, sc->code, tr7_NIL);
         sc->code = x;
         s_goto(sc, OP_APPLY);
      }
      sc->code = cdr(sc->code);
      /* fallthrough */
      s_goto(sc, OP_E1ARGS);

   case OP_E1ARGS:             /* eval arguments */
      sc->args = cons(sc, sc->value, sc->args);
      if (is_pair(sc->code)) {  /* continue */
         s_save(sc, OP_E1ARGS, sc->args, cdr(sc->code));
         sc->code = car(sc->code);
         sc->args = tr7_NIL;
         s_goto(sc, OP_EVAL);
      }
      else if (!tr7_is_NIL(sc->code)) {
         s_save(sc, OP_E2ARGS, sc->args, cdr(sc->code));
         sc->args = tr7_NIL;
         s_goto(sc, OP_EVAL);
      }
      sc->value = tr7_NIL;
      /* fallthrough */
      s_goto(sc, OP_E2ARGS);

   case OP_E2ARGS:             /* eval arguments, end */
      x = reverse_in_place(sc->value, sc->args);
      sc->code = car(x);
      sc->args = cdr(x);
      /* fallthrough */

   case OP_APPLY:              /* apply 'code' to 'args' */
#if USE_TRACING
      if (sc->tracing) {
         sc->print_flag = 1;
         putstr(sc, "\nApply to: ");
         print_item(sc, sc->args);
      }
#endif
      if (is_proc(sc->code)) {
         s_goto(sc, procnum(sc->code)); /* PROCEDURE */
      }
      else if (is_foreign(sc->code)) {
         /* Keep nested calls from GC'ing the arglist */
         push_recent_alloc(sc, sc->args);
         x = tr7_to_cell(sc->code)->_ff._ff(sc, sc->args);
         s_return(sc, x);
      }
      else if (is_closure(sc->code) || is_macro(sc->code)) {    /* CLOSURE */
         /* make environment */
         sc->envir = closure_env(sc->code);
         new_frame_in_env(sc);
         z = closure_code(sc->code);
         x = car(z);
         switch (bind_list(sc, x, sc->args)) {
         case BIND_LIST_OK:
            break;
         case BIND_LIST_MORE:
            /* Error_0(sc,"too many arguments"); */
            break;
         case BIND_LIST_MISS:
            Error_0(sc, "not enough arguments");
         case BIND_LIST_BAD:
            Error_1(sc, "bad parameter list: ", x);
         }
         sc->code = cdr(z);
         sc->args = tr7_NIL;
         s_goto(sc, OP_BEGIN);
      }
      else if (is_continuation(sc->code)) {     /* CONTINUATION */
         sc->dump = cont_dump(sc->code);
         s_return(sc, !tr7_is_NIL(sc->args) ? car(sc->args) : tr7_NIL);
      }
      else {
         Error_0(sc, "illegal function");
      }

#if USE_TRACING
   case OP_TRACING:{
         int tr = sc->tracing;
         sc->tracing = ivalue(car(sc->args));
         s_return(sc, mk_integer(sc, tr));
      }
#endif

   case OP_DOMACRO:            /* do macro */
      sc->code = sc->value;
      s_goto(sc, OP_EVAL);

#if 1
   case OP_LAMBDA:             /* lambda */
      /* If the hook is defined, apply it to sc->code, otherwise
         set sc->value fall thru */
      if (!environment_get(sc->envir, sc->COMPILE_HOOK, &x)) {
         sc->value = sc->code;
         /* Fallthru */
      }
      else {
         s_save(sc, OP_LAMBDA1, sc->args, sc->code);
         sc->args = cons(sc, sc->code, tr7_NIL);
         sc->code = x;
         s_goto(sc, OP_APPLY);
      }
      /* fall through */

   case OP_LAMBDA1:
      s_return(sc, mk_closure(sc, sc->value, sc->envir));

#else
   case OP_LAMBDA:             /* lambda */
      s_return(sc, mk_closure(sc, sc->code, sc->envir));

#endif

   case OP_MKCLOSURE:          /* make-closure */
      x = car(sc->args);
      if (tr7eq(car(x), sc->LAMBDA)) {
         x = cdr(x);
      }
      if (tr7_is_NIL(cdr(sc->args))) {
         y = sc->envir;
      }
      else {
         y = cadr(sc->args);
      }
      s_return(sc, mk_closure(sc, x, y));

   case OP_QUOTE:              /* quote */
      s_return(sc, car(sc->code));

   case OP_DEF0:               /* define */
      if (is_immutable(car(sc->code)))
         Error_1(sc, "define: unable to alter immutable", car(sc->code));

      x = car(sc->code);
      if (is_pair(x)) {
         sc->code = cons3(sc, sc->LAMBDA, cdr(x), cdr(sc->code));
         x = car(x);
      }
      else {
         sc->code = cadr(sc->code);
      }
      if (!is_symbol(x)) {
         Error_0(sc, "variable is not a symbol");
      }
      s_save(sc, OP_DEF1, tr7_NIL, x);
      s_goto(sc, OP_EVAL);

   case OP_DEF1:               /* define */
      environment_set(sc, sc->envir, sc->code, sc->value, 1);
      s_return(sc, sc->code);


   case OP_DEFP:               /* defined? */
      x = sc->envir;
      if (!tr7_is_NIL(cdr(sc->args))) {
         x = cadr(sc->args);
      }
      s_retbool(environment_get(x, car(sc->args), &y));

   case OP_GUARD:
      x = sc->code;
      if (!is_pair(x) || !is_pair(cdr(x)) || !is_pair(car(x)) || !is_symbol(caar(x)) || !is_pair(cdar(x)))
         Error_1(sc, "invalid guard:", x);
      _s_guard(sc, car(x));
      sc->code = cadr(x);
      s_goto(sc, OP_EVAL);

   case OP_RAISE:
   case OP_RAISECON:
      z = sc->args;
      z = car(z);
      sc->value = z;
      /* fallthrough */

   case OP_RERAISE:
      y = _s_get_guard(sc, sc->dump);
      if (tr7_is_NIL(y)) {
         /* Error_1(sc, "unguarded raise:", sc->value); */
         s_return(sc, sc->value);
      }
      sc->envir = mk_environment(sc, guard_env(y));
      x = guard_code(y);
      new_slot_in_env(sc, car(x), sc->value);
      x = cdr(x);
      _s_reguard(sc, y);
      if (op != OP_RAISECON)
         s_save(sc, OP_RERAISE, tr7_NIL, tr7_NIL);
      s_save(sc, OP_COND1, sc->value, x);
      sc->code = caar(x);
      s_goto(sc, OP_EVAL);


   case OP_SET0:               /* set! */
      if (is_immutable(car(sc->code)))
         Error_1(sc, "set!: unable to alter immutable variable", car(sc->code));
      s_save(sc, OP_SET1, tr7_NIL, car(sc->code));
      sc->code = cadr(sc->code);
      s_goto(sc, OP_EVAL);

   case OP_SET1:               /* set! */
      if (environment_set(sc, sc->envir, sc->code, sc->value, 0)) {
         s_return(sc, sc->value);
      }
      else {
         Error_1(sc, "set!: unbound variable:", sc->code);
      }

   case OP_BEGIN:              /* begin */
      if (!is_pair(sc->code)) {
         s_return(sc, sc->code);
      }
      if (!tr7_is_NIL(cdr(sc->code))) {
         s_save(sc, OP_BEGIN, tr7_NIL, cdr(sc->code));
      }
      sc->code = car(sc->code);
      s_goto(sc, OP_EVAL);

   case OP_IF0:                /* if */
      if (!is_pair(sc->code))
         Error_0(sc, "if: without <test>");
      x = cdr(sc->code);
      if (tr7_is_NIL(x))
         Error_0(sc, "if: without <consequent>");
      s_save(sc, OP_IF1, tr7_NIL, x);
      sc->code = car(sc->code);
      s_goto(sc, OP_EVAL);

   case OP_IF1:                /* if */
      if (is_as_true(sc->value))
         sc->code = car(sc->code);
      else {
         x = cdr(sc->code);
         if (tr7_is_NIL(x))
            s_return(sc, tr7_FALSE);
         sc->code = cadr(sc->code);
      }
      s_goto(sc, OP_EVAL);

   case OP_LET0:               /* let */
   case OP_LET0REC:            /* letrec */
   case OP_LET0VAL:            /* let-values */
      z = mk_environment(sc, sc->envir);
      x = sc->code;
      if (op == OP_LET0 && is_symbol(car(x))) {
         /* named let, section 4.2.4 */
         s_push(sc, OP_LET3, tr7_NIL, x, z);
         x = cdr(x);
      }
      else {
         s_push(sc, OP_LET2, tr7_NIL, x, z);
      }
      if (!is_binding_spec_ok(x, op == OP_LET0VAL)) {
         Error_1(sc, "Bad syntax of binding:", sc->code);
      }
      x = car(x);
      if (op == OP_LET0REC) {
         sc->envir = z;
         predeclare_binding_rec(sc, x, z);
      }
      sc->code = x;
      sc->args = tr7_NIL;
      goto let_start;

   case OP_LET1:               /* let (calculate parameters) */
      sc->args = cons(sc, sc->value, sc->args);
    let_start:
      x = sc->code;
      if (is_pair(x)) {         /* continue */
         s_save(sc, OP_LET1, sc->args, cdr(x));
         sc->code = cadar(x);
         sc->args = tr7_NIL;
         s_goto(sc, OP_EVAL);
      }
      /* return the lst of computed values */
      y = reverse_in_place(tr7_NIL, sc->args);
      s_return(sc, y);

   case OP_LET2:
      /* declare values */
      y = sc->value;
      x = car(sc->code);
      while (!tr7_is_NIL(y)) {
         bind_letitem(sc, car(x), car(y));
         x = cdr(x);
         y = cdr(y);
      }
      sc->code = cdr(sc->code);
      sc->args = tr7_NIL;
      s_goto(sc, OP_BEGIN);

   case OP_LET3:
      /* named let, section 4.2.4 */
      z = tr7_NIL;
      y = sc->value;
      x = cadr(sc->code);
      while (!tr7_is_NIL(y)) {
         z = cons(sc, caar(x), z);
         new_slot_in_env(sc, caar(x), car(y));
         x = cdr(x);
         y = cdr(y);
      }
      y = cddr(sc->code);
      z = reverse_in_place(tr7_NIL, z);
      x = mk_closure(sc, cons(sc, z, y), sc->envir);
      new_slot_in_env(sc, car(sc->code), x);
      sc->code = y;
      sc->args = tr7_NIL;
      s_goto(sc, OP_BEGIN);

   case OP_LET0AST:            /* let* */
   case OP_LET0ASTREC:         /* letrec* */
   case OP_LET0ASTVAL:         /* let*-values */
      x = sc->code;
      if (!is_binding_spec_ok(x, op == OP_LET0ASTVAL)) {
         Error_1(sc, "Bad syntax of binding:", sc->code);
      }
      if (tr7_is_NIL(car(x))) {
         new_frame_in_env(sc);
         sc->code = cdr(x);
         s_goto(sc, OP_BEGIN);
      }
      z = mk_environment(sc, sc->envir);
      y = car(x);
      s_push(sc, OP_LET1AST, cdr(x), y, z);
      if (op == OP_LET0ASTREC) {
         sc->envir = z;
         predeclare_binding_rec(sc, y, z);
      }
      sc->code = cadar(y);
      s_goto(sc, OP_EVAL);

   case OP_LET1AST:            /* let* (calculate parameters) */
      bind_letitem(sc, car(sc->code), sc->value);
      sc->code = cdr(sc->code);
      if (is_pair(sc->code)) {  /* continue */
         s_save(sc, OP_LET1AST, sc->args, sc->code);
         sc->code = cadar(sc->code);
         sc->args = tr7_NIL;
         s_goto(sc, OP_EVAL);
      }
      else {                    /* end */
         sc->code = sc->args;
         sc->args = tr7_NIL;
         s_goto(sc, OP_BEGIN);
      }

   case OP_COND0:              /* cond */
      if (!is_pair(sc->code)) {
         Error_0(sc, "syntax error in cond");
      }
      s_save(sc, OP_COND1, tr7_NIL, sc->code);
      sc->code = caar(sc->code);
      s_goto(sc, OP_EVAL);

   case OP_COND1:              /* cond */
      if (is_as_true(sc->value)) {
         x = sc->code = cdar(sc->code);
         if (tr7_is_NIL(x)) {
            s_return(sc, sc->value);
         }
         if (tr7eq(car(x), sc->FEED_TO)) {
            if (!is_pair(cdr(x))) {
               Error_0(sc, "syntax error in cond");
            }
            y = list2(sc, sc->QUOTE, sc->value);
            sc->code = list2(sc, cadr(x), y);
            s_goto(sc, OP_EVAL);
         }
         s_goto(sc, OP_BEGIN);
      }
      else {
         x = sc->code = cdr(sc->code);
         if (tr7_is_NIL(x)) {
            s_return(sc, sc->args);
         }
         else {
            s_save(sc, OP_COND1, sc->args, x);
            sc->code = caar(x);
            s_goto(sc, OP_EVAL);
         }
      }

   case OP_DELAY:              /* delay */
      x = mk_promise(sc, sc->code, sc->envir);
      s_return(sc, x);

   case OP_AND0:               /* and */
      if (tr7_is_NIL(sc->code)) {
         s_return(sc, tr7_TRUE);
      }
      s_save(sc, OP_AND1, tr7_NIL, cdr(sc->code));
      sc->code = car(sc->code);
      s_goto(sc, OP_EVAL);

   case OP_AND1:               /* and */
      if (is_as_false(sc->value)) {
         s_return(sc, sc->value);
      }
      else if (tr7_is_NIL(sc->code)) {
         s_return(sc, sc->value);
      }
      else {
         s_save(sc, OP_AND1, tr7_NIL, cdr(sc->code));
         sc->code = car(sc->code);
         s_goto(sc, OP_EVAL);
      }

   case OP_OR0:                /* or */
      if (tr7_is_NIL(sc->code)) {
         s_return(sc, tr7_FALSE);
      }
      s_save(sc, OP_OR1, tr7_NIL, cdr(sc->code));
      sc->code = car(sc->code);
      s_goto(sc, OP_EVAL);

   case OP_OR1:                /* or */
      if (is_as_true(sc->value)) {
         s_return(sc, sc->value);
      }
      else if (tr7_is_NIL(sc->code)) {
         s_return(sc, sc->value);
      }
      else {
         s_save(sc, OP_OR1, tr7_NIL, cdr(sc->code));
         sc->code = car(sc->code);
         s_goto(sc, OP_EVAL);
      }

   case OP_C0STREAM:           /* cons-stream */
      s_save(sc, OP_C1STREAM, tr7_NIL, cdr(sc->code));
      sc->code = car(sc->code);
      s_goto(sc, OP_EVAL);

   case OP_C1STREAM:           /* cons-stream */
      x = mk_promise(sc, sc->code, sc->envir);
      s_return(sc, cons(sc, sc->value, x));

   case OP_MACRO0:             /* macro */
      x = car(sc->code);
      if (is_pair(x)) {
         sc->code = cons3(sc, sc->LAMBDA, cdr(x), cdr(sc->code));
         x = car(x);
      }
      else {
         sc->code = cadr(sc->code);
      }
      if (!is_symbol(x)) {
         Error_0(sc, "variable is not a symbol");
      }
      s_save(sc, OP_MACRO1, tr7_NIL, x);
      s_goto(sc, OP_EVAL);

   case OP_MACRO1:             /* macro */
      x = mk_macro(sc, sc->value);
      environment_set(sc, sc->envir, sc->code, sc->value, 1);
      s_return(sc, sc->code);

   case OP_DEF0SYN:            /* define-syntax */
      if (!declare_transform(sc, sc->envir, sc->code))
         Error_1(sc, "bad transformer spec", sc->code);
      s_return(sc, tr7_TRUE);

   case OP_LET0SYN:            /* let-syntax */
   case OP_LET0SYNREC:         /* letrec-syntax */
      x = sc->code;
      z = mk_environment(sc, sc->envir);
      if (!is_binding_spec_ok(x, 0)) {
         Error_1(sc, "Bad syntax of binding:", sc->code);
      }
      y = cdr(x);
      x = car(x);
      if (op == OP_LET0SYNREC) {
         sc->envir = z;
         predeclare_binding_rec(sc, x, z);
      }
      while (is_pair(x)) {
         if (!declare_transform(sc, z, car(x)))
            Error_1(sc, "bad transformer spec", car(x));
         x = cdr(x);
      }
      sc->envir = z;
      sc->code = y;
      sc->args = tr7_NIL;
      s_goto(sc, OP_BEGIN);

   case OP_CASE0:              /* case */
      s_save(sc, OP_CASE1, tr7_NIL, cdr(sc->code));
      sc->code = car(sc->code);
      s_goto(sc, OP_EVAL);

   case OP_CASE1:              /* case */
      x = sc->code;
      while (is_pair(x)) {
         /* inspect clause */
         y = car(x);
         if (!is_pair(y))
            Error_0(sc, "case clause is not a list");
         z = car(y);
         if (tr7eq(z, sc->ELSE)) {
            goto case_found;
         }
         else if (is_pair(z)) {
            do {
               if (eqv(car(z), sc->value)) {
                  goto case_found;
               }
               z = cdr(z);
            } while (is_pair(z));
         }
         else
            Error_0(sc, "case clause is not valid");
         x = cdr(x);
      }
      s_return(sc, tr7_NIL);

    case_found:
      x = cdr(y);
      if (!is_pair(x) || !tr7eq(car(x), sc->FEED_TO)) {
         sc->code = x;
         s_goto(sc, OP_BEGIN);
      }
      x = cdr(x);
      if (!is_pair(x)) {
         Error_0(sc, "syntax error in case");
      }
      y = list2(sc, sc->QUOTE, sc->value);
      sc->code = list2(sc, car(x), y);
      s_goto(sc, OP_EVAL);

   case OP_PAPPLY:             /* apply */
      sc->code = car(sc->args);
      sc->args = list_star(sc, cdr(sc->args));
      s_goto(sc, OP_APPLY);

   case OP_PEVAL:              /* eval */
      if (!tr7_is_NIL(cdr(sc->args))) {
         sc->envir = cadr(sc->args);
      }
      sc->code = car(sc->args);
      s_goto(sc, OP_EVAL);

   case OP_CONTINUATION:       /* call-with-current-continuation */
      sc->code = car(sc->args);
      sc->args = cons(sc, mk_continuation(sc, sc->dump), tr7_NIL);
      s_goto(sc, OP_APPLY);

   case OP_TYPDEF:             /* define-record-type */
      x = sc->code;
      if (!mk_type(sc, x))
         Error_0(sc, "error type constructor");
      s_return(sc, tr7_NIL);

   case OP_TYPCON:             /* record-type (constructor TYPE VALUES...) */
      x = sc->args;
      if (!is_pair(x) || (y = car(x), z = cdr(x), typelength(y) != list_length(z))) {
         Error_0(sc, "error type constructor");
      }
      x = mk_record(sc, y, z);
      s_return(sc, x);

   case OP_TYPP:               /* record-type (predicate TYPE TARGET) */
      x = sc->args;
      if (!is_pair(x) || (y = cdr(x), !is_pair(y))) {
         Error_0(sc, "error type predicat");
      }
      z = car(y);
      s_retbool(is_record(z) && tr7eq(car(x), recordtype(z)));

   case OP_TYPACC:             /* record-type (accessor TYPE INDEX TARGET) */
      x = sc->args;
      if (!is_pair(x) || (y = cdr(x), !is_pair(y)) || (z = cdr(y), !is_pair(z))
          || (z = car(z), !is_record(z)) || (y = car(y), !tr7_is_int(y))) {
         Error_0(sc, "error type accessor");
      }
      if (!tr7eq(car(x), recordtype(z))) {
         Error_0(sc, "bad type");
      }
      s_return(sc, recorditem(z, tr7_to_int(y)));

   case OP_TYPMOD:             /* record-type (modifier TYPE INDEX TARGET VALUE) */
      x = sc->args;
      if (!is_pair(x)
          || (y = cdr(x), !is_pair(y)) || (zz = cdr(y), !is_pair(zz))
          || (z = car(zz), !is_record(z)) || (y = car(y), !tr7_is_int(y))
          || (zz = cdr(zz), !is_pair(zz))) {
         Error_0(sc, "error type modifier");
      }
      if (!tr7eq(car(x), recordtype(z))) {
         Error_0(sc, "bad type");
      }
      zz = car(zz);
       recorditem(z, tr7_to_int(y)) = zz;
      s_return(sc, zz);

   default:
      snprintf(sc->strbuff, STRBUFFSIZE, "%d: illegal operator", sc->op);
      Error_0(sc, sc->strbuff);
   }
}

static int opexe_2(scheme * sc, enum scheme_opcodes op)
{
   tr7_t x;
   num v;
#if USE_MATH
   double dd;
#endif

   switch (op) {
#if USE_MATH
   case OP_INEX2EX:            /* inexact->exact */
      x = car(sc->args);
      v = nvalue(x);
      if (v.is_fixnum) {
         s_return(sc, x);
      }
      else if (modf(v.value.rvalue, &dd) == 0.0) {
         s_return(sc, mk_integer(sc, (long) dd));
      }
      else {
         Error_1(sc, "inexact->exact: not integral:", x);
      }

   case OP_EXP:
      x = car(sc->args);
      s_return(sc, mk_real(sc, exp(rvalue(x))));

   case OP_LOG:
      x = car(sc->args);
      s_return(sc, mk_real(sc, log(rvalue(x))));

   case OP_SIN:
      x = car(sc->args);
      s_return(sc, mk_real(sc, sin(rvalue(x))));

   case OP_COS:
      x = car(sc->args);
      s_return(sc, mk_real(sc, cos(rvalue(x))));

   case OP_TAN:
      x = car(sc->args);
      s_return(sc, mk_real(sc, tan(rvalue(x))));

   case OP_ASIN:
      x = car(sc->args);
      s_return(sc, mk_real(sc, asin(rvalue(x))));

   case OP_ACOS:
      x = car(sc->args);
      s_return(sc, mk_real(sc, acos(rvalue(x))));

   case OP_ATAN:
      x = car(sc->args);
      if (tr7_is_NIL(cdr(sc->args))) {
         s_return(sc, mk_real(sc, atan(rvalue(x))));
      }
      else {
         tr7_t y = cadr(sc->args);
         s_return(sc, mk_real(sc, atan2(rvalue(x), rvalue(y))));
      }

   case OP_SQRT:
      x = car(sc->args);
      s_return(sc, mk_real(sc, sqrt(rvalue(x))));

   case OP_EXPT:{
         double result;
         int real_result = 1;
         tr7_t y = cadr(sc->args);
         x = car(sc->args);
         if (num_is_integer(x) && num_is_integer(y))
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
            long result_as_long = (long) result;
            if (result != (double) result_as_long)
               real_result = 1;
         }
         if (real_result) {
            s_return(sc, mk_real(sc, result));
         }
         else {
            s_return(sc, mk_integer(sc, result));
         }
      }

   case OP_FLOOR:
      x = car(sc->args);
      s_return(sc, mk_real(sc, floor(rvalue(x))));

   case OP_CEILING:
      x = car(sc->args);
      s_return(sc, mk_real(sc, ceil(rvalue(x))));

   case OP_TRUNCATE:{
         double rvalue_of_x;
         x = car(sc->args);
         rvalue_of_x = rvalue(x);
         if (rvalue_of_x > 0) {
            s_return(sc, mk_real(sc, floor(rvalue_of_x)));
         }
         else {
            s_return(sc, mk_real(sc, ceil(rvalue_of_x)));
         }
      }

   case OP_ROUND:
      x = car(sc->args);
      if (num_is_integer(x))
         s_return(sc, x);
      s_return(sc, mk_real(sc, round_per_R5RS(rvalue(x))));
#endif

   case OP_ADD:                /* + */
      INIT_INUM(v, 0);
      for (x = sc->args; !tr7_is_NIL(x); x = cdr(x)) {
         v = num_add(v, nvalue(car(x)));
      }
      s_return(sc, mk_number(sc, v));

   case OP_MUL:                /* * */
      INIT_INUM(v, 1);
      for (x = sc->args; !tr7_is_NIL(x); x = cdr(x)) {
         v = num_mul(v, nvalue(car(x)));
      }
      s_return(sc, mk_number(sc, v));

   case OP_SUB:                /* - */
      if (tr7_is_NIL(cdr(sc->args))) {
         x = sc->args;
         INIT_INUM(v, 0);
      }
      else {
         x = cdr(sc->args);
         v = nvalue(car(sc->args));
      }
      for (; !tr7_is_NIL(x); x = cdr(x)) {
         v = num_sub(v, nvalue(car(x)));
      }
      s_return(sc, mk_number(sc, v));

   case OP_DIV:                /* / */
      if (tr7_is_NIL(cdr(sc->args))) {
         x = sc->args;
         INIT_INUM(v, 1);
      }
      else {
         x = cdr(sc->args);
         v = nvalue(car(sc->args));
      }
      for (; !tr7_is_NIL(x); x = cdr(x)) {
         if (!is_zero_double(rvalue(car(x))))
            v = num_div(v, nvalue(car(x)));
         else {
            Error_0(sc, "/: division by zero");
         }
      }
      s_return(sc, mk_number(sc, v));

   case OP_INTDIV:             /* quotient */
      if (tr7_is_NIL(cdr(sc->args))) {
         x = sc->args;
         INIT_INUM(v, 1);
      }
      else {
         x = cdr(sc->args);
         v = nvalue(car(sc->args));
      }
      for (; !tr7_is_NIL(x); x = cdr(x)) {
         if (ivalue(car(x)) != 0)
            v = num_intdiv(v, nvalue(car(x)));
         else {
            Error_0(sc, "quotient: division by zero");
         }
      }
      s_return(sc, mk_number(sc, v));

   case OP_REM:                /* remainder */
      v = nvalue(car(sc->args));
      if (ivalue(cadr(sc->args)) != 0)
         v = num_rem(v, nvalue(cadr(sc->args)));
      else {
         Error_0(sc, "remainder: division by zero");
      }
      s_return(sc, mk_number(sc, v));

   case OP_MOD:                /* modulo */
      v = nvalue(car(sc->args));
      if (ivalue(cadr(sc->args)) != 0)
         v = num_mod(v, nvalue(cadr(sc->args)));
      else {
         Error_0(sc, "modulo: division by zero");
      }
      s_return(sc, mk_number(sc, v));

   case OP_CAR:                /* car */
      s_return(sc, caar(sc->args));

   case OP_CDR:                /* cdr */
      s_return(sc, cdar(sc->args));

   case OP_CONS:               /* cons */
      cdr(sc->args) = cadr(sc->args);
      s_return(sc, sc->args);

   case OP_SETCAR:             /* set-car! */
      if (!is_immutable(car(sc->args))) {
         caar(sc->args) = cadr(sc->args);
         s_return(sc, car(sc->args));
      }
      else {
         Error_0(sc, "set-car!: unable to alter immutable pair");
      }

   case OP_SETCDR:             /* set-cdr! */
      if (!is_immutable(car(sc->args))) {
         cdar(sc->args) = cadr(sc->args);
         s_return(sc, car(sc->args));
      }
      else {
         Error_0(sc, "set-cdr!: unable to alter immutable pair");
      }

   case OP_CHAR2INT:{          /* char->integer */
         int c = (int)tr7_to_char(car(sc->args));
         s_return(sc, mk_integer(sc, c));
      }

   case OP_INT2CHAR:{          /* integer->char */
         int c = ivalue(car(sc->args));
         s_return(sc, tr7_from_char(c));
      }

   case OP_CHARUPCASE:         /* char-upcase */  {
         int c = (int)tr7_to_char(car(sc->args));
         c = toupper(c);
         s_return(sc, tr7_from_char(c));
      }

   case OP_CHARDNCASE:         /* char-downcase */  {
         int c = (int)tr7_to_char(car(sc->args));
         c = tolower(c);
         s_return(sc, tr7_from_char(c));
      }

   case OP_STR2SYM:            /* string->symbol */
      s_return(sc, get_symbol(sc, strvalue(car(sc->args))));

   case OP_SYM2STR:            /* symbol->string */
      x = mk_string(sc, symname(car(sc->args)));
      setimmutable(x);
      s_return(sc, x);

   case OP_STR2ATOM:           /* string->atom */  {
         char *s = strvalue(car(sc->args));
         long pf = 0;
         if (!tr7_is_NIL(cdr(sc->args))) {
            /* we know cadr(sc->args) is a natural number */
            /* see if it is 2, 8, 10, or 16, or error */
            pf = ivalue(cadr(sc->args));
            if (pf == 16 || pf == 10 || pf == 8 || pf == 2) {
               /* base is OK */
            }
            else {
               pf = -1;
            }
         }
         if (pf < 0) {
            Error_1(sc, "string->atom: bad base:", cadr(sc->args));
         }
         else if (*s == '#') {  /* no use of base! */
            s_return(sc, mk_sharp_const(sc, s + 1));
         }
         else {
            if (pf == 0 || pf == 10) {
               s_return(sc, mk_atom(sc, s));
            }
            else {
               char *ep;
               long iv = strtol(s, &ep, (int) pf);
               if (*ep == 0) {
                  s_return(sc, mk_integer(sc, iv));
               }
               else {
                  s_return(sc, tr7_FALSE);
               }
            }
         }
      }

   case OP_ATOM2STR:           /* atom->string */  {
         long pf = 0;
         x = car(sc->args);
         if (!tr7_is_NIL(cdr(sc->args))) {
            /* we know cadr(sc->args) is a natural number */
            /* see if it is 2, 8, 10, or 16, or error */
            pf = ivalue(cadr(sc->args));
            if (is_number(x)
                && (pf == 16 || pf == 10 || pf == 8 || pf == 2)) {
               /* base is OK */
            }
            else {
               pf = -1;
            }
         }
         if (pf < 0) {
            Error_1(sc, "atom->string: bad base:", cadr(sc->args));
         }
         else if (is_number(x) || tr7_is_char(x) || is_string(x)
                  || is_symbol(x)) {
            char *p;
            int len;
            atom2str(sc, x, (int) pf, &p, &len);
            s_return(sc, mk_counted_string(sc, p, len));
         }
         else {
            Error_1(sc, "atom->string: not an atom:", x);
         }
      }

   case OP_MKSTRING:{          /* make-string */
         int fill = ' ';
         int len;

         len = ivalue(car(sc->args));

         if (!tr7_is_NIL(cdr(sc->args))) {
            fill = (int)tr7_to_char(cadr(sc->args));
         }
         s_return(sc, mk_empty_string(sc, len, (char) fill));
      }

   case OP_STRLEN:             /* string-length */
      s_return(sc, mk_integer(sc, strlength(car(sc->args))));

   case OP_STRREF:{            /* string-ref */
         char *str;
         int index;

         str = strvalue(car(sc->args));

         index = ivalue(cadr(sc->args));

         if (index >= strlength(car(sc->args))) {
            Error_1(sc, "string-ref: out of bounds:", cadr(sc->args));
         }

         s_return(sc, tr7_from_char(((unsigned char *) str)[index]));
      }

   case OP_STRSET:{            /* string-set! */
         char *str;
         int index;
         int c;

         if (is_immutable(car(sc->args))) {
            Error_1(sc, "string-set!: unable to alter immutable string:", car(sc->args));
         }
         str = strvalue(car(sc->args));

         index = ivalue(cadr(sc->args));
         if (index >= strlength(car(sc->args))) {
            Error_1(sc, "string-set!: out of bounds:", cadr(sc->args));
         }

         c = (int)tr7_to_char(caddr(sc->args));

         str[index] = (char) c;
         s_return(sc, car(sc->args));
      }

   case OP_STRAPPEND:{         /* string-append */
         /* in 1.29 string-append was in Scheme in init.scm but was too slow */
         int len = 0;
         tr7_t newstr;
         char *pos;

         /* compute needed length for new string */
         for (x = sc->args; !tr7_is_NIL(x); x = cdr(x)) {
            len += strlength(car(x));
         }
         newstr = mk_empty_string(sc, len, ' ');
         /* store the contents of the argument strings into the new string */
         for (pos = strvalue(newstr), x = sc->args; !tr7_is_NIL(x); pos += strlength(car(x)), x = cdr(x)) {
            memcpy(pos, strvalue(car(x)), strlength(car(x)));
         }
         s_return(sc, newstr);
      }

   case OP_SUBSTR:{            /* substring */
         char *str;
         int index0;
         int index1;
         int len;

         str = strvalue(car(sc->args));

         index0 = ivalue(cadr(sc->args));

         if (index0 > strlength(car(sc->args))) {
            Error_1(sc, "substring: start out of bounds:", cadr(sc->args));
         }

         if (!tr7_is_NIL(cddr(sc->args))) {
            index1 = ivalue(caddr(sc->args));
            if (index1 > strlength(car(sc->args)) || index1 < index0) {
               Error_1(sc, "substring: end out of bounds:", caddr(sc->args));
            }
         }
         else {
            index1 = strlength(car(sc->args));
         }

         len = index1 - index0;
         x = mk_empty_string(sc, len, ' ');
         memcpy(strvalue(x), str + index0, len);
         strvalue(x)[len] = 0;

         s_return(sc, x);
      }

   case OP_VECTOR:{            /* vector */
         int i;
         tr7_t vec;
         int len = list_length(sc->args);
         if (len < 0) {
            Error_1(sc, "vector: not a proper list:", sc->args);
         }
         vec = mk_vector(sc, len);
         if (tr7_is_NIL(vec)) {
            Error_0(sc, "memory depletion");
         }
         for (x = sc->args, i = 0; is_pair(x); x = cdr(x), i++) {
            set_vector_elem(vec, i, car(x));
         }
         s_return(sc, vec);
      }

   case OP_MKVECTOR:{          /* make-vector */
         tr7_t fill = tr7_NIL;
         int len;
         tr7_t vec;

         len = ivalue(car(sc->args));

         if (!tr7_is_NIL(cdr(sc->args))) {
            fill = cadr(sc->args);
         }
         vec = mk_vector(sc, len);
         if (tr7_is_NIL(vec)) {
            Error_0(sc, "memory depletion");
         }
         if (!tr7_is_NIL(fill)) {
            fill_vector(vec, fill);
         }
         s_return(sc, vec);
      }

   case OP_VECLEN:             /* vector-length */
      s_return(sc, mk_integer(sc, vectorlength(car(sc->args))));

   case OP_VECREF:{            /* vector-ref */
         int index;

         index = ivalue(cadr(sc->args));

         if (index >= vectorlength(car(sc->args))) {
            Error_1(sc, "vector-ref: out of bounds:", cadr(sc->args));
         }

         s_return(sc, vector_elem(car(sc->args), index));
      }

   case OP_VECSET:{            /* vector-set! */
         int index;

         if (is_immutable(car(sc->args))) {
            Error_1(sc, "vector-set!: unable to alter immutable vector:", car(sc->args));
         }

         index = ivalue(cadr(sc->args));
         if (index >= vectorlength(car(sc->args))) {
            Error_1(sc, "vector-set!: out of bounds:", cadr(sc->args));
         }

         set_vector_elem(car(sc->args), index, caddr(sc->args));
         s_return(sc, car(sc->args));
      }

   default:
      snprintf(sc->strbuff, STRBUFFSIZE, "%d: illegal operator", sc->op);
      Error_0(sc, sc->strbuff);
   }
}

static int opexe_3(scheme * sc, enum scheme_opcodes op)
{
   tr7_t x;
   num v;
   int (*comp_func)(num, num) = 0;

   switch (op) {
   case OP_NOT:                /* not */
      s_retbool(is_as_false(car(sc->args)));
   case OP_BOOLP:              /* boolean? */
      s_retbool(tr7_is_boolean(car(sc->args)));
   case OP_EOFOBJP:            /* eof-object? */
      s_retbool(tr7_is_EOF(car(sc->args)));
   case OP_EOFOBJ:             /* eof-object */
      s_return(sc, tr7_EOF);
   case OP_NULLP:              /* null? */
      s_retbool(tr7_is_NIL(car(sc->args)));
   case OP_NUMEQ:              /* = */
      comp_func = num_eq;
      goto compare;
   case OP_LESS:               /* < */
      comp_func = num_lt;
      goto compare;
   case OP_GRE:                /* > */
      comp_func = num_gt;
      goto compare;
   case OP_LEQ:                /* <= */
      comp_func = num_le;
      goto compare;
   case OP_GEQ:                /* >= */
      comp_func = num_ge;
      goto compare;
    compare:
      x = sc->args;
      v = nvalue(car(x));
      x = cdr(x);

      for (; !tr7_is_NIL(x); x = cdr(x)) {
         if (!comp_func(v, nvalue(car(x)))) {
            s_retbool(0);
         }
         v = nvalue(car(x));
      }
      s_retbool(1);
   case OP_SYMBOLP:            /* symbol? */
      s_retbool(is_symbol(car(sc->args)));
   case OP_NUMBERP:            /* number? */
      s_retbool(is_number(car(sc->args)));
   case OP_STRINGP:            /* string? */
      s_retbool(is_string(car(sc->args)));
   case OP_INTEGERP:           /* integer? */
      s_retbool(is_integer(car(sc->args)));
   case OP_REALP:              /* real? */
      s_retbool(is_number(car(sc->args)));      /* All numbers are real */
   case OP_CHARP:              /* char? */
      s_retbool(tr7_is_char(car(sc->args)));
   case OP_CHARAP:             /* char-alphabetic? */
      s_retbool(Cisalpha((int)tr7_to_char(car(sc->args))));
   case OP_CHARNP:             /* char-numeric? */
      s_retbool(Cisdigit((int)tr7_to_char(car(sc->args))));
   case OP_CHARWP:             /* char-whitespace? */
      s_retbool(Cisspace((int)tr7_to_char(car(sc->args))));
   case OP_CHARUP:             /* char-upper-case? */
      s_retbool(Cisupper((int)tr7_to_char(car(sc->args))));
   case OP_CHARLP:             /* char-lower-case? */
      s_retbool(Cislower((int)tr7_to_char(car(sc->args))));
   case OP_PORTP:              /* port? */
      s_retbool(is_port(car(sc->args)));
   case OP_INPORTP:            /* input-port? */
      s_retbool(is_inport(car(sc->args)));
   case OP_OUTPORTP:           /* output-port? */
      s_retbool(is_outport(car(sc->args)));
   case OP_PROCP:              /* procedure? */
     /*--
              * continuation should be procedure by the example
              * (call-with-current-continuation procedure?) ==> #t
                 * in R^3 report sec. 6.9
              */
      s_retbool(is_proc(car(sc->args)) || is_closure(car(sc->args))
                || is_continuation(car(sc->args))
                || is_foreign(car(sc->args)));
   case OP_PAIRP:              /* pair? */
      s_retbool(is_pair(car(sc->args)));
   case OP_LISTP:              /* list? */
      s_retbool(list_length(car(sc->args)) >= 0);

   case OP_ENVP:               /* environment? */
      s_retbool(is_environment(car(sc->args)));
   case OP_VECTORP:            /* vector? */
      s_retbool(is_vector(car(sc->args)));
   case OP_EQ:                 /* eq? */
      s_retbool(tr7eq(car(sc->args), cadr(sc->args)));
   case OP_EQV:                /* eqv? */
      s_retbool(eqv(car(sc->args), cadr(sc->args)));

   default:
      snprintf(sc->strbuff, STRBUFFSIZE, "%d: illegal operator", sc->op);
      Error_0(sc, sc->strbuff);
   }
}

static int opexe_4(scheme * sc, enum scheme_opcodes op)
{
   tr7_t x, y, z;

   switch (op) {
   case OP_PROMISEP:           /* promise? */
      s_retbool(is_promise(car(sc->args)));

   case OP_FORCE:              /* force */
      x = car(sc->args);
      if (is_promise(x)) {
         if (promise_has_value(x))
            x = promise_value(x);
         else {
            s_save(sc, OP_SAVE_FORCED, tr7_NIL, x);
            sc->envir = promise_env(x);
            sc->code = promise_code(x);
            new_frame_in_env(sc);
            sc->args = tr7_NIL;
            s_goto(sc, OP_BEGIN);
         }
      }
      s_return(sc, x);

   case OP_SAVE_FORCED:        /* Save forced value replacing promise */
      promise_set_value(sc->code, sc->value);
      s_return(sc, sc->value);

   case OP_MKPROMISE:
      x = car(sc->args);
      s_return(sc, mk_promise_value(sc, x));

   case OP_WRITE:              /* write */
   case OP_DISPLAY:            /* display */
   case OP_WRITE_CHAR:         /* write-char */
      if (op == OP_WRITE) {
         sc->print_flag = 1;
      }
      else {
         sc->print_flag = 0;
      }
      x = sc->args;
      z = cdr(x);
      if (!is_pair(z) || (z = car(z), y = sc->outport, tr7eq(z, y))) {
         print_item(sc, car(x));
      }
      else {
         sc->outport = z;
         print_item(sc, car(x));
         sc->outport = y;
      }
      s_return(sc, tr7_TRUE);

   case OP_NEWLINE:            /* newline */
      if (is_pair(sc->args)) {
         if (!tr7eq(car(sc->args), sc->outport)) {
            x = cons(sc, sc->outport, tr7_NIL);
            s_save(sc, OP_SET_OUTPORT, x, tr7_NIL);
            sc->outport = car(sc->args);
         }
      }
      putstr(sc, "\n");
      s_return(sc, tr7_TRUE);

   case OP_ERR0:               /* error */
      sc->retcode = -1;
      if (!is_string(car(sc->args))) {
         sc->args = cons(sc, mk_string(sc, " -- "), sc->args);
         setimmutable(car(sc->args));
      }
      putstr(sc, "Error: ");
      putstr(sc, strvalue(car(sc->args)));
      sc->args = cdr(sc->args);
      while (!tr7_is_NIL(sc->args)) {
         sc->print_flag = 1;
         putstr(sc, " ");
         print_item(sc, car(sc->args));
         sc->args = cdr(sc->args);
      }
      putstr(sc, "\n");
      if (sc->interactive_repl) {
         s_goto(sc, OP_T0LVL);
      }
      return 1;

   case OP_REVERSE:            /* reverse */
      s_return(sc, reverse(sc, car(sc->args)));

   case OP_LIST_STAR:          /* list* */
      s_return(sc, list_star(sc, sc->args));

   case OP_APPEND:             /* append */
      x = tr7_NIL;
      y = sc->args;
      if (tr7eq(y, x)) {
         s_return(sc, x);
      }

      /* cdr() in the while condition is not a typo. If car() */
      /* is used (append '() 'a) will return the wrong result. */
      while (!tr7_is_NIL(cdr(y))) {
         x = revappend(sc, x, car(y));
         y = cdr(y);
         if (tr7eq(x, tr7_FALSE)) {
            Error_0(sc, "non-list argument to append");
         }
      }

      s_return(sc, reverse_in_place(car(y), x));

   case OP_QUIT:               /* quit */
      if (is_pair(sc->args)) {
         sc->retcode = ivalue(car(sc->args));
      }
      return Cycle_Exit;

   case OP_GC:                 /* gc */
      gc(sc);
      s_return(sc, tr7_TRUE);

   case OP_GCVERB:             /* gc-verbose */
      {
         int was = sc->gc_verbose;

         sc->gc_verbose = !tr7_is_FALSE(car(sc->args));
         s_retbool(was);
      }

   case OP_NEWSEGMENT:         /* new-segment */
      if (!is_pair(sc->args) || !is_number(car(sc->args))) {
         Error_0(sc, "new-segment: argument must be a number");
      }
      alloc_cellseg(sc, (int) ivalue(car(sc->args)));
      s_return(sc, tr7_TRUE);

   case OP_OBLIST:             /* oblist */
      s_return(sc, oblist_all_symbols(sc));

   case OP_CURR_INPORT:        /* current-input-port */
      s_return(sc, sc->inport);

   case OP_CURR_OUTPORT:       /* current-output-port */
      s_return(sc, sc->outport);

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
         p = port_from_filename(sc, strvalue(car(sc->args)), prop);
         if (tr7_is_NIL(p)) {
            s_return(sc, tr7_FALSE);
         }
         s_return(sc, p);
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
         p = port_from_string(sc, strvalue(car(sc->args)), strvalue(car(sc->args)) + strlength(car(sc->args)), prop);
         if (tr7_is_NIL(p)) {
            s_return(sc, tr7_FALSE);
         }
         s_return(sc, p);
      }
   case OP_OPEN_OUTSTRING:     /* open-output-string */  {
         tr7_t p;
         if (tr7_is_NIL(car(sc->args))) {
            p = port_from_scratch(sc);
            if (tr7_is_NIL(p)) {
               s_return(sc, tr7_FALSE);
            }
         }
         else {
            p = port_from_string(sc, strvalue(car(sc->args)), strvalue(car(sc->args)) + strlength(car(sc->args)), port_output);
            if (tr7_is_NIL(p)) {
               s_return(sc, tr7_FALSE);
            }
         }
         s_return(sc, p);
      }
   case OP_GET_OUTSTRING:      /* get-output-string */  {
         port *p;

         if ((p = portof(car(sc->args)))->kind & port_string) {
            off_t size;
            char *str;

            size = p->rep.string.curr - p->rep.string.start + 1;
            str = sc->malloc(size);
            if (str != NULL) {
               tr7_t s;

               memcpy(str, p->rep.string.start, size - 1);
               str[size - 1] = '\0';
               s = mk_string(sc, str);
               sc->free(str);
               s_return(sc, s);
            }
         }
         s_return(sc, tr7_FALSE);
      }

   case OP_CLOSE_INPORT:       /* close-input-port */
      port_close(sc, car(sc->args), port_input);
      s_return(sc, tr7_TRUE);

   case OP_CLOSE_OUTPORT:      /* close-output-port */
      port_close(sc, car(sc->args), port_output);
      s_return(sc, tr7_TRUE);

   case OP_INT_ENV:            /* interaction-environment */
      s_return(sc, sc->global_env);

   case OP_CURR_ENV:           /* current-environment */
      s_return(sc, sc->envir);

   default:
      snprintf(sc->strbuff, STRBUFFSIZE, "%d: illegal operator", sc->op);
      Error_0(sc, sc->strbuff);
   }
}

static int opexe_5(scheme * sc, enum scheme_opcodes op)
{
   tr7_t x;

   if (sc->nesting != 0) {
      int n = sc->nesting;
      sc->nesting = 0;
      sc->retcode = -1;
      Error_1(sc, "unmatched parentheses:", mk_integer(sc, n));
   }

   switch (op) {
      /* ========== reading part ========== */
   case OP_READ:
      if (!is_pair(sc->args)) {
         s_goto(sc, OP_READ_INTERNAL);
      }
      if (!is_inport(car(sc->args))) {
         Error_1(sc, "read: not an input port:", car(sc->args));
      }
      if (tr7eq(car(sc->args), sc->inport)) {
         s_goto(sc, OP_READ_INTERNAL);
      }
      x = sc->inport;
      sc->inport = car(sc->args);
      x = cons(sc, x, tr7_NIL);
      s_save(sc, OP_SET_INPORT, x, tr7_NIL);
      s_goto(sc, OP_READ_INTERNAL);

   case OP_READ_CHAR:          /* read-char */
   case OP_PEEK_CHAR:          /* peek-char */  {
         int c;
         if (is_pair(sc->args)) {
            if (!tr7eq(car(sc->args), sc->inport)) {
               x = sc->inport;
               x = cons(sc, x, tr7_NIL);
               s_save(sc, OP_SET_INPORT, x, tr7_NIL);
               sc->inport = car(sc->args);
            }
         }
         c = inchar(sc);
         if (c == EOF) {
            s_return(sc, tr7_EOF);
         }
         if (sc->op == OP_PEEK_CHAR) {
            backchar(sc, c);
         }
         s_return(sc, tr7_from_char(c));
      }

   case OP_CHAR_READY:         /* char-ready? */  {
         tr7_t p = sc->inport;
         int res;
         if (is_pair(sc->args)) {
            p = car(sc->args);
         }
         res = portof(p)->kind & port_string;
         s_retbool(res);
      }

   case OP_SET_INPORT:         /* set-input-port */
      sc->inport = car(sc->args);
      s_return(sc, sc->value);

   case OP_SET_OUTPORT:        /* set-output-port */
      sc->outport = car(sc->args);
      s_return(sc, sc->value);

   case OP_RDSEXPR:
      switch (sc->tok) {
      case TOK_EOF:
         s_return(sc, tr7_EOF);
      case TOK_VEC:
         s_save(sc, OP_RDVEC, tr7_NIL, tr7_NIL);
         /* fall through */
      case TOK_LPAREN:
         sc->tok = token(sc);
         if (sc->tok == TOK_RPAREN) {
            s_return(sc, tr7_NIL);
         }
         else if (sc->tok == TOK_DOT) {
            Error_0(sc, "syntax error: illegal dot expression");
         }
         else {
            sc->nesting_stack[sc->file_i]++;
            s_save(sc, OP_RDLIST, tr7_NIL, tr7_NIL);
            s_goto(sc, OP_RDSEXPR);
         }
      case TOK_QUOTE:
         s_save(sc, OP_RDQUOTE, tr7_NIL, tr7_NIL);
         sc->tok = token(sc);
         s_goto(sc, OP_RDSEXPR);
      case TOK_BQUOTE:
         sc->tok = token(sc);
         if (sc->tok == TOK_VEC) {
            s_save(sc, OP_RDQQUOTEVEC, tr7_NIL, tr7_NIL);
            sc->tok = TOK_LPAREN;
            s_goto(sc, OP_RDSEXPR);
         }
         else {
            s_save(sc, OP_RDQQUOTE, tr7_NIL, tr7_NIL);
         }
         s_goto(sc, OP_RDSEXPR);
      case TOK_COMMA:
         s_save(sc, OP_RDUNQUOTE, tr7_NIL, tr7_NIL);
         sc->tok = token(sc);
         s_goto(sc, OP_RDSEXPR);
      case TOK_ATMARK:
         s_save(sc, OP_RDUQTSP, tr7_NIL, tr7_NIL);
         sc->tok = token(sc);
         s_goto(sc, OP_RDSEXPR);
      case TOK_ATOM:
         s_return(sc, mk_atom(sc, readstr_upto(sc, DELIMITERS)));
      case TOK_DQUOTE:
         x = readstrexp(sc);
         if (tr7eq(x, tr7_FALSE)) {
            Error_0(sc, "Error reading string");
         }
         setimmutable(x);
         s_return(sc, x);
      case TOK_SHARP:
         if (!environment_get(sc->envir, sc->SHARP_HOOK, &x)) {
            Error_0(sc, "undefined sharp expression");
         }
         else {
            sc->code = cons(sc, x, tr7_NIL);
            s_goto(sc, OP_EVAL);
         }
      case TOK_SHARP_CONST:
         x = mk_sharp_const(sc, readstr_upto(sc, DELIMITERS));
         if (tr7_is_NIL(x)) {
            Error_0(sc, "undefined sharp expression");
         }
         else {
            s_return(sc, x);
         }
      default:
         Error_0(sc, "syntax error: illegal token");
      }
      break;

   case OP_RDLIST:{
         sc->args = cons(sc, sc->value, sc->args);
         sc->tok = token(sc);
/* We now skip comments in the scanner
          while (sc->tok == TOK_COMMENT) {
               int c;
               while ((c=inchar(sc)) != '\n' && c!=EOF)
                    ;
               sc->tok = token(sc);
          }
*/
         if (sc->tok == TOK_EOF) {
            s_return(sc, tr7_EOF);
         }
         else if (sc->tok == TOK_RPAREN) {
            int c = inchar(sc);
            if (c != '\n')
               backchar(sc, c);
#if SHOW_ERROR_LINE
            else if (sc->load_stack[sc->file_i].kind & port_file)
               sc->load_stack[sc->file_i].rep.stdio.curr_line++;
#endif
            sc->nesting_stack[sc->file_i]--;
            s_return(sc, reverse_in_place(tr7_NIL, sc->args));
         }
         else if (sc->tok == TOK_DOT) {
            s_save(sc, OP_RDDOT, sc->args, tr7_NIL);
            sc->tok = token(sc);
            s_goto(sc, OP_RDSEXPR);
         }
         else {
            s_save(sc, OP_RDLIST, sc->args, tr7_NIL);;
            s_goto(sc, OP_RDSEXPR);
         }
      }

   case OP_RDDOT:
      if (token(sc) != TOK_RPAREN) {
         Error_0(sc, "syntax error: illegal dot expression");
      }
      else {
         sc->nesting_stack[sc->file_i]--;
         s_return(sc, reverse_in_place(sc->value, sc->args));
      }

   case OP_RDQUOTE:
      s_return(sc, list2(sc, sc->QUOTE, sc->value));

   case OP_RDQQUOTE:
      s_return(sc, list2(sc, sc->QQUOTE, sc->value));

   case OP_RDQQUOTEVEC:
      s_return(sc, list3(sc, get_symbol(sc, "apply"), get_symbol(sc, "vector"), list2(sc, sc->QQUOTE, sc->value)));

   case OP_RDUNQUOTE:
      s_return(sc, list2(sc, sc->UNQUOTE, sc->value));

   case OP_RDUQTSP:
      s_return(sc, list2(sc, sc->UNQUOTESP, sc->value));

   case OP_RDVEC:
      /*sc->code=cons(sc,mk_proc(sc,OP_VECTOR),sc->value);
         s_goto(sc,OP_EVAL); Cannot be quoted */
      /*x=cons(sc,mk_proc(sc,OP_VECTOR),sc->value);
         s_return(sc,x); Cannot be part of pairs */
      /*sc->code=mk_proc(sc,OP_VECTOR);
         sc->args=sc->value;
         s_goto(sc,OP_APPLY); */
      sc->args = sc->value;
      s_goto(sc, OP_VECTOR);

   default:
      snprintf(sc->strbuff, STRBUFFSIZE, "%d: illegal operator", sc->op);
      Error_0(sc, sc->strbuff);

   }
}

static int opexe_6(scheme * sc, enum scheme_opcodes op)
{
   tr7_t x, y;
   long v;

   switch (op) {
   case OP_LIST_LENGTH:        /* length *//* a.k */
      v = list_length(car(sc->args));
      if (v < 0) {
         Error_1(sc, "length: not a list:", car(sc->args));
      }
      s_return(sc, mk_integer(sc, v));

   case OP_ASSQ:               /* assq *//* a.k */
      x = car(sc->args);
      y = cadr(sc->args);
      s_return(sc, tr7_assq(x, y));

   case OP_GET_CLOSURE:        /* get-closure-code *//* a.k */
      sc->args = car(sc->args);
      if (tr7_is_NIL(sc->args)) {
         s_return(sc, tr7_FALSE);
      }
      else if (is_closure(sc->args)) {
         s_return(sc, cons(sc, sc->LAMBDA, closure_code(sc->value)));
      }
      else if (is_macro(sc->args)) {
         s_return(sc, cons(sc, sc->LAMBDA, closure_code(sc->value)));
      }
      else {
         s_return(sc, tr7_FALSE);
      }
   case OP_CLOSUREP:           /* closure? */
      s_retbool(is_closure(car(sc->args)));
   case OP_MACROP:             /* macro? */
      s_retbool(is_macro(car(sc->args)));
   default:
      snprintf(sc->strbuff, STRBUFFSIZE, "%d: illegal operator", sc->op);
      Error_0(sc, sc->strbuff);
   }
}

typedef int (*dispatch_func)(scheme *, enum scheme_opcodes);

typedef int (*test_predicate)(tr7_t);
static int _is_any(tr7_t p) { return 1; }
static int _is_string(tr7_t p) { return is_string(p); }
static int _is_symbol(tr7_t p) { return is_symbol(p); }
static int _is_port(tr7_t p) { return is_port(p); }
static int _is_environment(tr7_t p) { return is_environment(p); }
static int _is_pair(tr7_t p) { return is_pair(p); }
static int _is_character(tr7_t p) { return tr7_is_char(p); }
static int _is_vector(tr7_t p) { return is_vector(p); }
static int _is_number(tr7_t p) { return is_number(p); }
static int _is_integer(tr7_t p) { return is_integer(p); }
static int _is_nonneg(tr7_t p) { return is_integer(p) && ivalue(p) >= 0; }

/* Correspond carefully with following defines! */
static struct {
   test_predicate fct;
   const char *kind;
} tests[] = {
   { 0, 0 },                    /* unused */
   { _is_any, 0 },
   { _is_string, "string" },
   { _is_symbol, "symbol" },
   { _is_port, "port" },
   { is_inport, "input port" },
   { is_outport, "output port" },
   { _is_environment, "environment" },
   { _is_pair, "pair" },
   { 0, "pair or '()" },
   { _is_character, "character" },
   { _is_vector, "vector" },
   { _is_number, "number" },
   { _is_integer, "integer" },
   { _is_nonneg, "non-negative integer" }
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

typedef struct {
   dispatch_func func;
   char *name;
   unsigned function:1;
   unsigned min_arity:10;
   unsigned max_arity:10;
   char *arg_tests_encoding;
} op_code_info;

#define INF_ARG 0x3ff

static op_code_info dispatch_table[] = {
#define _OP_DEF(A,B,C,D,E,OP) {A,(B?B:#OP),(!!B),C,D,E},
#include "opdefines.h"
   { 0 }
};

static const char *procname(tr7_t x)
{
   int n = procnum(x);
   const char *name = dispatch_table[n].name;
   if (name == 0) {
      name = "ILLEGAL!";
   }
   return name;
}

static void init_procs(scheme * sc)
{
   tr7_t x, y;
   int i;

   i = sizeof(dispatch_table) / sizeof(dispatch_table[0]);
   while (i) {
      i--;
      if (dispatch_table[i].function) {
         x = get_symbol(sc, dispatch_table[i].name);
         y = mk_proc(sc, i);
         new_slot_in_env(sc, x, y);
      }
   }
}

/*****************************************************************************/

struct {
   const char *name;
   int num;
} keywords[] = {
   { "and", OP_AND0 },
   { "begin", OP_BEGIN },
   { "case", OP_CASE0 },
   { "cond", OP_COND0 },
   { "cons-stream", OP_C0STREAM },
   { "define", OP_DEF0 },
   { "define-record-type", OP_TYPDEF },
   { "define-syntax", OP_DEF0SYN },
   { "delay", OP_DELAY },
   { "guard", OP_GUARD },
   { "if", OP_IF0 },
   { "lambda", OP_LAMBDA },
   { "let", OP_LET0 },
   { "let*", OP_LET0AST },
   { "let*-values", OP_LET0ASTVAL },
   { "let-syntax", OP_LET0SYN },
   { "let-values", OP_LET0VAL },
   { "letrec", OP_LET0REC },
   { "letrec*", OP_LET0ASTREC },
   { "letrec-syntax", OP_LET0SYNREC },
   { "macro", OP_MACRO0 },
   { "or", OP_OR0 },
   { "quote", OP_QUOTE },
   { "set!", OP_SET0 }
};

static const char *keywordname(tr7_t x)
{
   int i;

   i = (int) (sizeof keywords / sizeof *keywords);
   while (i) {
      i--;
      if (keywords[i].num == tr7_to_keyword(x))
         return keywords[i].name;
   }
   return "ILLEGAL!";
}

static void init_keywords(scheme * sc)
{
   int i;
   tr7_t x, y;

   i = (int) (sizeof keywords / sizeof *keywords);
   while (i) {
      i--;
      x = get_symbol(sc, keywords[i].name);
      y = tr7_from_keyword(keywords[i].num);
      new_slot_in_env(sc, x, y);
   }
}

/*****************************************************************************/

/* kernel of this interpreter */
static void Eval_Cycle(scheme * sc, enum scheme_opcodes op)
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

   sc->op = op;
   for (;;) {
      op_code_info *pcd = dispatch_table + sc->op;
#if USE_TRACING
      if (sc->tracing) {
         snprintf(msg, STRBUFFSIZE, "\n[OP %d%s%s]", sc->op, pcd->name ? " " : "", pcd->name ? : "");
         putstr(sc, msg);
      }
#endif
      if (pcd->function) {      /* if built-in function, check arguments */
         arglist = sc->args;
         n = list_length(arglist);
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
            if (n && pcd->arg_tests_encoding != 0) {
               /* it is asserted that max_arity == 0 implies arg_tests_encoding == 0 */
               i = 0;
               t = pcd->arg_tests_encoding;
               do {
                  arg = car(arglist);
                  j = (int) t[0];
                  if (j == TST_LIST[0]) {
                     if (!tr7_is_NIL(arg) && !is_pair(arg))
                        break;
                  }
                  else {
                     if (!tests[j].fct(arg))
                        break;
                  }

                  t = &t[t[1] != 0];    /* last test is replicated as necessary */
                  arglist = cdr(arglist);
                  i++;
               } while (i < n);
               if (i < n) {
                  snprintf(msg, STRBUFFSIZE, "%s: argument %d must be: %s", pcd->name, i + 1, tests[j].kind);
                  ok = 0;
               }
            }
         }
         if (!ok) {
            _Error_1(sc, msg, tr7_NIL);
            pcd = dispatch_table + sc->op;
         }
      }
      ok_to_freely_gc(sc);
      r = pcd->func(sc, (enum scheme_opcodes) sc->op);
      if (sc->no_memory) {
         fprintf(stderr, "No memory!\n");
         break;
      }
      if (r == Cycle_Exit)
         break;
#if USE_TRACING
      if (r == Cycle_Return && sc->tracing) {
         sc->print_flag = 1;
         putstr(sc, "\nReturns: ");
         print_item(sc, sc->value);
      }
#endif
   }
}

/* ========== Initialization of internal keywords ========== */

/* initialization of TinyScheme */

scheme *scheme_init_new()
{
   scheme *sc = (scheme *) malloc(sizeof(scheme));
   if (!scheme_init(sc)) {
      free(sc);
      return 0;
   }
   else {
      return sc;
   }
}

scheme *scheme_init_new_custom_alloc(func_alloc malloc, func_dealloc free)
{
   scheme *sc = (scheme *) malloc(sizeof(scheme));
   if (!scheme_init_custom_alloc(sc, malloc, free)) {
      free(sc);
      return 0;
   }
   else {
      return sc;
   }
}


int scheme_init(scheme * sc)
{
   return scheme_init_custom_alloc(sc, malloc, free);
}

int scheme_init_custom_alloc(scheme * sc, func_alloc malloc, func_dealloc free)
{
   tr7_t x;

   /* init sink */
   sc->malloc = malloc;
   sc->free = free;
   sc->segment_count = 0;
   paircar(&sc->_sink) = tr7_NIL;
   paircdr(&sc->_sink) = tr7_NIL;
   sc->sink = tr7_from_pair(&sc->_sink);
   sc->free_items = 0;
   sc->no_memory = 0;
   sc->inport = tr7_NIL;
   sc->outport = tr7_NIL;
   sc->save_inport = tr7_NIL;
   sc->loadport = tr7_NIL;
   sc->global_env = tr7_NIL;
   sc->args = tr7_NIL;
   sc->envir = tr7_NIL;
   sc->code = tr7_NIL;
   sc->value = tr7_NIL;
   sc->oblist = tr7_NIL;
   sc->c_nest = tr7_NIL;
   sc->nesting = 0;
   sc->interactive_repl = 0;

   if (alloc_cellseg(sc, FIRST_CELLSEGS) != FIRST_CELLSEGS) {
      sc->no_memory = 1;
      return 0;
   }

   sc->no_recent = 1;           /* dont record recents during init */
   sc->recent_count = 0;
   sc->gc_verbose = 0;
   sc->dump = tr7_NIL;
   sc->dumpsave = tr7_NIL;
   sc->code = tr7_NIL;
   sc->tracing = 0;

   /* init c_nest */
   sc->c_nest = tr7_NIL;

   sc->foldcase = 0;
   sc->types = tr7_NIL;
   sc->oblist = oblist_initial_value(sc, SYMBOL_DICTIONARY_SIZE);
   /* init global_env */
   sc->global_env = mk_environment(sc, tr7_NIL);
   sc->envir = sc->global_env;
   /* init else */
   sc->ELSE = x = get_symbol(sc, "else");
   new_slot_in_env(sc, x, tr7_TRUE);    /* should really else be #t ? */

   init_keywords(sc);
   init_procs(sc);

   /* initialization of global pointers to special symbols */
   sc->LAMBDA = get_symbol(sc, "lambda");
   sc->QUOTE = get_symbol(sc, "quote");
   sc->QQUOTE = get_symbol(sc, "quasiquote");
   sc->UNQUOTE = get_symbol(sc, "unquote");
   sc->UNQUOTESP = get_symbol(sc, "unquote-splicing");
   sc->FEED_TO = get_symbol(sc, "=>");
   sc->ELLIPSIS = get_symbol(sc, "...");
   sc->UNDERSCORE = get_symbol(sc, "_");
   sc->ERROR_HOOK = get_symbol(sc, "*error-hook*");
   sc->SHARP_HOOK = get_symbol(sc, "*sharp-hook*");
   sc->COMPILE_HOOK = get_symbol(sc, "*compile-hook*");

   sc->no_recent = 0;           /* init done, record recents */
   return !sc->no_memory;
}

void scheme_set_input_port_file(scheme * sc, FILE * fin)
{
   sc->inport = port_from_file(sc, fin, port_input);
}

void scheme_set_input_port_string(scheme * sc, char *start, char *past_the_end)
{
   sc->inport = port_from_string(sc, start, past_the_end, port_input);
}

void scheme_set_output_port_file(scheme * sc, FILE * fout)
{
   sc->outport = port_from_file(sc, fout, port_output);
}

void scheme_set_output_port_string(scheme * sc, char *start, char *past_the_end)
{
   sc->outport = port_from_string(sc, start, past_the_end, port_output);
}

void scheme_set_external_data(scheme * sc, void *p)
{
   sc->ext_data = p;
}

void scheme_deinit(scheme * sc)
{
   int i;

#if SHOW_ERROR_LINE
   char *fname;
#endif

   sc->oblist = tr7_NIL;
   sc->global_env = tr7_NIL;
   sc->types = tr7_NIL;
   sc->dump = tr7_NIL;
   sc->dumpsave = tr7_NIL;
   sc->envir = tr7_NIL;
   sc->code = tr7_NIL;
   sc->args = tr7_NIL;
   sc->value = tr7_NIL;
   if (is_port(sc->inport)) {
      typeflag(sc->inport) = TR7_HEAD_KIND_NONE;
   }
   sc->inport = tr7_NIL;
   sc->outport = tr7_NIL;
   if (is_port(sc->save_inport)) {
      typeflag(sc->save_inport) = TR7_HEAD_KIND_NONE;
   }
   sc->save_inport = tr7_NIL;
   if (is_port(sc->loadport)) {
      typeflag(sc->loadport) = TR7_HEAD_KIND_NONE;
   }
   sc->loadport = tr7_NIL;
   sc->gc_verbose = 0;
   gc(sc);

   for (i = 0; i < sc->segment_count; i++) {
      sc->free(sc->segments[i]);
   }

#if SHOW_ERROR_LINE
   for (i = 0; i <= sc->file_i; i++) {
      if (sc->load_stack[i].kind & port_file) {
         fname = sc->load_stack[i].rep.stdio.filename;
         if (fname)
            sc->free(fname);
      }
   }
#endif
}

void scheme_load_file(scheme * sc, FILE * fin)
{
   scheme_load_named_file(sc, fin, 0);
}

void scheme_load_named_file(scheme * sc, FILE * fin, const char *filename)
{
   sc->dump = tr7_NIL;
   sc->envir = sc->global_env;
   sc->file_i = 0;
   sc->load_stack[0].kind = port_input | port_file;
   sc->load_stack[0].rep.stdio.file = fin;
   sc->loadport = mk_port(sc, sc->load_stack);
   sc->retcode = 0;
   if (fin == stdin) {
      sc->interactive_repl = 1;
   }

#if SHOW_ERROR_LINE
   sc->load_stack[0].rep.stdio.curr_line = 0;
   if (fin != stdin && filename)
      sc->load_stack[0].rep.stdio.filename = store_string(sc, strlen(filename), filename, 0);
   else
      sc->load_stack[0].rep.stdio.filename = NULL;
#endif

   sc->inport = sc->loadport;
   sc->args = mk_integer(sc, sc->file_i);
   Eval_Cycle(sc, OP_T0LVL);
   typeflag(sc->loadport) = TR7_HEAD_KIND_NONE;
   if (sc->retcode == 0) {
      sc->retcode = sc->nesting != 0;
   }
}

void scheme_load_string(scheme * sc, const char *cmd)
{
   sc->dump = tr7_NIL;
   sc->envir = sc->global_env;
   sc->file_i = 0;
   sc->load_stack[0].kind = port_input | port_string;
   sc->load_stack[0].rep.string.start = (char *) cmd;   /* This func respects const */
   sc->load_stack[0].rep.string.past_the_end = (char *) cmd + strlen(cmd);
   sc->load_stack[0].rep.string.curr = (char *) cmd;
   sc->loadport = mk_port(sc, sc->load_stack);
   sc->retcode = 0;
   sc->interactive_repl = 0;
   sc->inport = sc->loadport;
   sc->args = mk_integer(sc, sc->file_i);
   Eval_Cycle(sc, OP_T0LVL);
   typeflag(sc->loadport) = TR7_HEAD_KIND_NONE;
   if (sc->retcode == 0) {
      sc->retcode = sc->nesting != 0;
   }
}

void scheme_define(scheme * sc, tr7_t envir, tr7_t symbol, tr7_t value)
{
   environment_set(sc, envir, symbol, value, 1);
}

#if !STANDALONE
void scheme_register_foreign_func(scheme * sc, scheme_registerable * sr)
{
   scheme_define(sc, sc->global_env, get_symbol(sc, sr->name), mk_foreign_func(sc, sr->f));
}

void scheme_register_foreign_func_list(scheme * sc, scheme_registerable * list, int count)
{
   int i;
   for (i = 0; i < count; i++) {
      scheme_register_foreign_func(sc, &list[i]);
   }
}

void save_from_C_call(scheme * sc)
{
   int n;
   tr7_t saved_data;
   tr7_t recents;

   recents = car(sc->sink);
   n = min(sc->recent_count, NRECENTS);
   while (n)
      recents = cons(sc, sc->recents[--n], recent);
   saved_data = cons(sc, recents, cons(sc, sc->envir, sc->dump));
   /* Push */
   sc->c_nest = cons(sc, saved_data, sc->c_nest);
   /* Truncate the dump stack so TS will return here when done, not
      directly resume pre-C-call operations. */
   sc->dump = tr7_NIL;
}

void restore_from_C_call(scheme * sc)
{
   tr7_t recents = caar(sc->nest);
   while (!tr7_is_NIL(recents)) {
      push_recent_alloc(sc, car(recents));
      recents = cdr(recents);
   }
   car(sc->sink) = caar(sc->c_nest);
   sc->envir = cadar(sc->c_nest);
   sc->dump = cdr(cdar(sc->c_nest));
   /* Pop */
   sc->c_nest = cdr(sc->c_nest);
}

/* "func" and "args" are assumed to be already eval'ed. */
tr7_t scheme_call(scheme * sc, tr7_t func, tr7_t args)
{
   int old_repl = sc->interactive_repl;
   sc->interactive_repl = 0;
   save_from_C_call(sc);
   sc->envir = sc->global_env;
   sc->args = args;
   sc->code = func;
   sc->retcode = 0;
   Eval_Cycle(sc, OP_APPLY);
   sc->interactive_repl = old_repl;
   restore_from_C_call(sc);
   return sc->value;
}

tr7_t scheme_eval(scheme * sc, tr7_t obj)
{
   int old_repl = sc->interactive_repl;
   sc->interactive_repl = 0;
   save_from_C_call(sc);
   sc->args = tr7_NIL;
   sc->code = obj;
   sc->retcode = 0;
   Eval_Cycle(sc, OP_EVAL);
   sc->interactive_repl = old_repl;
   restore_from_C_call(sc);
   return sc->value;
}

tr7_t scheme_apply0(scheme * sc, const char *procname)
{
   return scheme_eval(sc, cons(sc, get_symbol(sc, procname), tr7_NIL));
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
   scheme sc;
   FILE *fin;
   char *file_name = InitFile;
   int retcode;
   int isfile = 1;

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
      return 1;
   }
   if (!scheme_init(&sc)) {
      fprintf(stderr, "Could not initialize!\n");
      return 2;
   }
   scheme_set_input_port_file(&sc, stdin);
   scheme_set_output_port_file(&sc, stdout);
#if USE_DL
   scheme_define(&sc, sc.global_env, get_symbol(&sc, "load-extension"), mk_foreign_func(&sc, scm_load_ext));
#endif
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
         tr7_t args = tr7_NIL;
         isfile = file_name[1] == '1';
         file_name = *argv++;
         if (strcmp(file_name, "-") == 0) {
            fin = stdin;
         }
         else if (isfile) {
            fin = fopen(file_name, "r");
         }
         for (; *argv; argv++) {
            tr7_t value = mk_string(&sc, *argv);
            args = cons(&sc, value, args);
         }
         args = reverse_in_place(tr7_NIL, args);
         scheme_define(&sc, sc.global_env, get_symbol(&sc, "*args*"), args);

      }
      else {
         fin = fopen(file_name, "r");
      }
      if (isfile && fin == 0) {
         fprintf(stderr, "Could not open file %s\n", file_name);
      }
      else {
         if (isfile) {
            scheme_load_named_file(&sc, fin, file_name);
         }
         else {
            scheme_load_string(&sc, file_name);
         }
         if (!isfile || fin != stdin) {
            if (sc.retcode != 0) {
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
      scheme_load_named_file(&sc, stdin, 0);
   }
   retcode = sc.retcode;
   scheme_deinit(&sc);

   return retcode;
}

#endif

/*
Local variables:
c-file-style: "k&r"
indent: -kr -nut -i3 -l200 -br -nce
End:
vim: noai ts=3 sw=3 tw=80 expandtab
*/
