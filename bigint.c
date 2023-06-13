
#include <stdint.h>
#include <string.h>


/*
**************************************************************************
*
*/
#ifndef BIGINT_COEF_T
#define BIGINT_COEF_T             uintptr_t /* MUST BE UNSIGNED */
#undef  BIGINT_COEF_MAX
#define BIGINT_COEF_MAX           UINTPTR_MAX
#endif
#ifndef BIGINT_SIZE_T
#define BIGINT_SIZE_T             unsigned /* MUST BE UNSIGNED */
#endif

#if TEST
# include <assert.h>
# undef bigint_assert
# define bigint_assert(x)           assert(x)

# undef BIGINT_SIZE_T
# define BIGINT_SIZE_T             uint16_t /* MUST BE UNSIGNED */

# undef BIGINT_COEF_T
# undef BIGINT_COEF_MAX
#if 1
# define BIGINT_COEF_T             uint8_t /* MUST BE UNSIGNED */
# define BIGINT_COEF_MAX           UINT8_MAX
#else
# define BIGINT_COEF_T             uint16_t /* MUST BE UNSIGNED */
# define BIGINT_COEF_MAX           UINT16_MAX
#endif
#endif

#ifndef bigint_assert
#define bigint_assert(x)
#endif

/*
**************************************************************************
*
*/
#ifndef BIGINT_COEF_MAX
#define BIGINT_COEF_MAX           ((BIGINT_COEF_T)(~(BIGINT_COEF_T)0))
#endif

#if   BIGINT_COEF_MAX == UINT64_MAX
# define BIGINT_LOG2_BIT_COUNT    6
#elif BIGINT_COEF_MAX == UINT32_MAX
# define BIGINT_LOG2_BIT_COUNT    5
#elif BIGINT_COEF_MAX == UINT16_MAX
# define BIGINT_LOG2_BIT_COUNT    4
#elif BIGINT_COEF_MAX == UINT8_MAX
# define BIGINT_LOG2_BIT_COUNT    3
#else
# error "unexpected BIGINT_COEF_T type"
#endif

#define BIGINT_BIT_COUNT         (1 << BIGINT_LOG2_BIT_COUNT)
#define BIGINT_HALF_BIT_COUNT    (1 << (BIGINT_LOG2_BIT_COUNT - 1))
#define BIGINT_GET_HIGH_HALF(x)  ((x) >> BIGINT_HALF_BIT_COUNT)
#define BIGINT_GET_LOW_HALF(x)   ((x) & (((BIGINT_COEF_T)1 << BIGINT_HALF_BIT_COUNT) - 1))
#define BIGINT_MAKE_HIGH_HALF(x) ((x) << BIGINT_HALF_BIT_COUNT)
#define BIGINT_IS_NEG(x)         ((x) >> (BIGINT_BIT_COUNT-1))
#define BIGINT_SIGN_EXTEND(x)    ((BIGINT_COEF_T)-BIGINT_IS_NEG(x))
#define BIGINT_IS_EXTEND(x)      ((BIGINT_COEF_T)((x) + 1) <= 1)

/*
************************************************************************
* Naming convention
* =================
*
* prefix of exported bigint operations: bigint_
*
* naming of operations:
*  - arithmetic: add, sub, minus, mul, div
*  - logic: and, or, not, xor, impl
*
* naming of result:
*  - i (in place),
*  - [nothing] (produce result)
*
* naming of operand:
*  - [nothing] (no operand),
*  - c (array of coefs signed),
*  - u (array of coefs unsigned),
*  - v (single coef)
*/
/*
************************************************************************
* HELPERS operations
* ===================
*
*/
int bigint_is_negative(const BIGINT_COEF_T *c0, BIGINT_SIZE_T n0)
{
   bigint_assert(n0 > 0);
   return BIGINT_IS_NEG(c0[n0 - 1]);
}
/*
* set coefs of c0 to val
*/
void bigint_set(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0, BIGINT_COEF_T val)
{
   while (n0 > 0)
      c0[--n0] = val;
}
/*
* extend the sign from k0 up to n0
*/
void bigint_extend(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0, BIGINT_SIZE_T k0)
{
   bigint_assert(k0 > 0);
   bigint_assert(n0 >= k0);
   bigint_set(c0 + k0, n0 - k0, BIGINT_SIGN_EXTEND(c0[k0 - 1]));
}
/*
* c0 <- c1
*/
void bigint_copy(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0, const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1)
{
   bigint_assert(n1 > 0);
   bigint_assert(n0 >= n1);
   memmove(c0, c1, n1 * sizeof *c0);
   bigint_extend(c0, n0, n1);
}
/*
* compute the minimal count of coefficient
*/
BIGINT_SIZE_T bigint_trim(const BIGINT_COEF_T *c0, BIGINT_SIZE_T n0)
{
   while(n0 > 1 && BIGINT_IS_EXTEND(c0[n0 - 1]) && c0[n0 - 1] == BIGINT_SIGN_EXTEND(c0[n0 - 2]))
      n0--;
   return n0;
}
/*
************************************************************************
* BIT operations
* --------------
*  
* A B|0 nor andc1 nA andc2 nB xor nand and eqv B orc1 A orc2 or 1
* -+-+-+---+-----+--+-----+--+---+----+---+---+-+----+-+----+--+-
* 0 0|0  1    0   1    0   1   0    1   0   1  0   1  0   1  0  1
* 0 1|0  0    1   1    0   0   1    1   0   0  1   1  0   0  1  1
* 1 0|0  0    0   0    1   1   1    1   0   0  0   0  1   1  1  1
* 1 1|0  0    0   0    0   0   0    0   1   1  1   1  1   1  1  1
*
* -------------------------------------------------
*
* compute the length in bits
*/
BIGINT_SIZE_T bigint_length(const BIGINT_COEF_T *c0, BIGINT_SIZE_T n0)
{
   BIGINT_COEF_T c;
   BIGINT_SIZE_T n;

   n = bigint_trim(c0, n0);
   if (n > 0) {
      c = c0[--n];
      if (BIGINT_IS_NEG(c))
         c = ~c;
      n <<= BIGINT_LOG2_BIT_COUNT;
      while(c) {
         n++;
         c >>= 1;
      }
   }
   return n;
}
/*
* compute the count of bits set
*/
BIGINT_SIZE_T bigint_count(const BIGINT_COEF_T *c0, BIGINT_SIZE_T n0)
{
   const uint64_t counts = 0x4332322132212110;
   BIGINT_COEF_T c;
   BIGINT_SIZE_T n = 0, i;

   n0 = bigint_trim(c0, n0);
   if (n0 > 0) {
      for (i = 0 ; i < n0 ; i++) {
         c = c0[i];
         while(c) {
            n += (BIGINT_SIZE_T)(7 & (counts >> ((c & 15) << 2)));
            c >>= 4;
         }
      }
      if (BIGINT_IS_NEG(c0[n0 - 1])) {
         n = (n0 << BIGINT_LOG2_BIT_COUNT) - n;
      }
   }
   return n;
}
/*
* check if a bit at idx is set
*/
int bigint_bit_is_set(const BIGINT_COEF_T *c0, BIGINT_SIZE_T n0, BIGINT_SIZE_T idx)
{
   BIGINT_SIZE_T off = idx >> BIGINT_LOG2_BIT_COUNT, sft = idx & (BIGINT_BIT_COUNT - 1);
   if (off >= n0)
      return bigint_is_negative(c0, n0);
   return (int)((c0[off] >> sft) & 1);
}
/*
* check if a bit at idx is set
*/
int bigint_first_bit_set(const BIGINT_COEF_T *c0, BIGINT_SIZE_T n0)
{
   BIGINT_SIZE_T idx = 0, r = 0;
   while(idx < n0) {
      BIGINT_COEF_T c = c0[idx];
      if (c != 0) {
         /* issue with ffs: what type? */
         while ((c & 255) == 0) {
            c >>= 8;
            r += 8;
         }
         if ((c & 15) == 0) {
            c >>= 4;
            r += 4;
         }
         if ((c & 3) == 0) {
            c >>= 2;
            r += 2;
         }
         if ((c & 1) == 0)
            r++;
         return (int)r;
      }
      r += BIGINT_BIT_COUNT;
      idx++;
   }
   return -1;
}
/*
* set/clear the bit of index
*/
void bigint_copy_bit_in_place(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                          BIGINT_SIZE_T idx, int value)
{
   BIGINT_SIZE_T off = idx >> BIGINT_LOG2_BIT_COUNT, sft = idx & (BIGINT_BIT_COUNT - 1);
   BIGINT_COEF_T msk = (BIGINT_COEF_T)(((BIGINT_COEF_T)1) << sft);
   bigint_assert(off < n0);
   if (value)
      c0[off] |= msk;
   else
      c0[off] &= ~msk;
}
/*
* swap the bits of indexes idx1 and idx2
*/
void bigint_bit_swap_in_place(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                          BIGINT_SIZE_T idx1, BIGINT_SIZE_T idx2)
{
   BIGINT_COEF_T msk1, msk2;
   BIGINT_SIZE_T off1 = idx1 >> BIGINT_LOG2_BIT_COUNT, sft1 = idx1 & (BIGINT_BIT_COUNT - 1);
   BIGINT_SIZE_T off2 = idx2 >> BIGINT_LOG2_BIT_COUNT, sft2 = idx2 & (BIGINT_BIT_COUNT - 1);
   bigint_assert(off1 < n0);
   bigint_assert(off2 < n0);
   msk1 = (BIGINT_COEF_T)(((BIGINT_COEF_T)1) << sft1);
   msk2 = (BIGINT_COEF_T)(((BIGINT_COEF_T)1) << sft2);
   if (((msk1 & c0[off1]) == 0) != ((msk2 & c0[off2]) == 0)) {
      c0[off2] ^= msk2;
      c0[off1] ^= msk1;
   }
}
/*
* 
*/
void bigint_bit_reverse_in_place(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                             BIGINT_SIZE_T idx1, BIGINT_SIZE_T idx2)
{
   if (idx2)
      while (idx1 < --idx2)
         bigint_bit_swap_in_place(c0, n0, idx1++, idx2);
}
/*
* c0 <- not c1
* n0 and n1 are the count of coefs
*/
void bigint_not(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0, const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1)
{
   BIGINT_SIZE_T i;
   BIGINT_COEF_T vn1;

   bigint_assert(n1 > 0);
   bigint_assert(n0 >= n1);

   /* sub common part */
   i = 0;
   do {
      vn1 = ~c1[i];
      c0[i] = vn1;
   }
   while (++i < n1);

   /* propagate to remaining part */
   if (i < n0) {
      vn1 = BIGINT_SIGN_EXTEND(vn1);
      do { c0[i] = vn1; } while(++i < n0);
   }
}
/*
* c0 <- c1 OP c2
* n0, n1 and n2 are the count of coefs
*/
static
void bitwise_op(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                const BIGINT_COEF_T *c2, BIGINT_SIZE_T n2,
                BIGINT_COEF_T (*OP)(BIGINT_COEF_T,BIGINT_COEF_T))
{
   BIGINT_SIZE_T i, n;
   BIGINT_COEF_T v1, v2, v0;

   bigint_assert(n1 > 0);
   bigint_assert(n2 > 0);
   bigint_assert(n0 >= n1);
   bigint_assert(n0 >= n2);

   /* sub common part */
   n = n1 < n2 ? n1 : n2;
   i = 0;
   do {
      v1 = c1[i];
      v2 = c2[i];
      c0[i] = OP(v1, v2);
   }
   while (++i < n);

   /* single part */
   if (n1 > n2) {
      v2 = BIGINT_SIGN_EXTEND(v2);
      for ( ; i < n1 ; i++) {
         v1 = c1[i];
         c0[i] = OP(v1, v2);
      }
      v1 = BIGINT_SIGN_EXTEND(v1);
   }
   else {
      v1 = BIGINT_SIGN_EXTEND(v1);
      for ( ; i < n2 ; i++) {
         v2 = c2[i];
         c0[i] = OP(v1, v2);
      }
      v2 = BIGINT_SIGN_EXTEND(v2);
   }

   /* remaining part */
   if (i < n0) {
      v0 = OP(v1, v2);
      do { c0[i] = v0; } while(++i < n0);
   }
}
/*
* definition of the operations
*  - bigint_and
*  - bigint_ior
*  - bigint_xor
*  - bigint_eqv
*  - bigint_nand
*  - bigint_nor
*  - bigint_andc1
*  - bigint_andc2
*  - bigint_orc1
*  - bigint_orc2
*/
static BIGINT_COEF_T op_and(BIGINT_COEF_T v1, BIGINT_COEF_T v2)   { return   v1 & v2; }
static BIGINT_COEF_T op_ior(BIGINT_COEF_T v1, BIGINT_COEF_T v2)   { return   v1 | v2; }
static BIGINT_COEF_T op_xor(BIGINT_COEF_T v1, BIGINT_COEF_T v2)   { return   v1 ^ v2; }
static BIGINT_COEF_T op_eqv(BIGINT_COEF_T v1, BIGINT_COEF_T v2)   { return ~(v1 ^ v2); }
static BIGINT_COEF_T op_nand(BIGINT_COEF_T v1, BIGINT_COEF_T v2)  { return ~(v1 & v2); }
static BIGINT_COEF_T op_nor(BIGINT_COEF_T v1, BIGINT_COEF_T v2)   { return ~(v1 | v2); }
static BIGINT_COEF_T op_andc1(BIGINT_COEF_T v1, BIGINT_COEF_T v2) { return  ~v1 & v2; }
static BIGINT_COEF_T op_andc2(BIGINT_COEF_T v1, BIGINT_COEF_T v2) { return   v1 & ~v2; }
static BIGINT_COEF_T op_orc1(BIGINT_COEF_T v1, BIGINT_COEF_T v2)  { return  ~v1 | v2; }
static BIGINT_COEF_T op_orc2(BIGINT_COEF_T v1, BIGINT_COEF_T v2)  { return   v1 | ~v2; }

#define bw(x) \
   void bigint_##x(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0, \
               const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1, \
               const BIGINT_COEF_T *c2, BIGINT_SIZE_T n2) { \
      bitwise_op(c0, n0, c1, n1, c2, n2, op_##x); }

bw(and)
bw(ior)
bw(xor)
bw(eqv)
bw(nand)
bw(nor)
bw(andc1)
bw(andc2)
bw(orc1)
bw(orc2)
#undef bw
/*
* r <- every (c0 OP c1)
* n0 and n1 are the count of coefs
*/
static
int bitwise_test(const BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                int (*OP)(BIGINT_COEF_T,BIGINT_COEF_T))
{
   BIGINT_SIZE_T i, n;
   BIGINT_COEF_T v1, v0;

   bigint_assert(n0 > 0);
   bigint_assert(n1 > 0);

   /* sub common part */
   n = n0 < n1 ? n0 : n1;
   i = 0;
   do {
      v0 = c0[i];
      v1 = c1[i];
      if (0 == OP(v0, v1))
         return 0;
   }
   while (++i < n);

   /* single part */
   if (n1 > n0) {
      v0 = BIGINT_SIGN_EXTEND(v0);
      for ( ; i < n1 ; i++) {
         v1 = c1[i];
         if (0 == OP(v0, v1))
            return 0;
      }
   }
   else {
      v1 = BIGINT_SIGN_EXTEND(v1);
      for ( ; i < n0 ; i++) {
         v0 = c0[i];
         if (0 == OP(v0, v1))
            return 0;
      }
   }
   return 1;
}
/*
* definition of the operations
*  - bigint_is_any_bit_set
*  - bigint_is_every_bit_set
*/
static int op_is_no_bit_set(BIGINT_COEF_T v0, BIGINT_COEF_T v1)    { return !(v0 & v1); }
static int op_is_every_bit_set(BIGINT_COEF_T v0, BIGINT_COEF_T v1) { return v0 == (v0 & v1); }

int bigint_is_any_bit_set(const BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                      const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1)
{
   return !bitwise_test(c0, n0, c1, n1, op_is_no_bit_set);
}

int bigint_is_every_bit_set(const BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                      const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1)
{
   return !bitwise_test(c0, n0, c1, n1, op_is_every_bit_set);
}

/*
* c0 <- (c1 & c2) | (~c1 & c3)
*/
void bigint_if(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
           const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
           const BIGINT_COEF_T *c2, BIGINT_SIZE_T n2,
           const BIGINT_COEF_T *c3, BIGINT_SIZE_T n3)
{
   BIGINT_SIZE_T i;
   BIGINT_COEF_T v1, v2, v3;

   bigint_assert(n1 > 0);
   bigint_assert(n2 > 0);
   bigint_assert(n3 > 0);
   bigint_assert(n0 >= n1);
   bigint_assert(n0 >= n2);
   bigint_assert(n0 >= n3);

   v1 = c1[0];
   v2 = c2[0];
   v3 = c3[0];
   c0[0] = (v1 & v2) | (~v1 & v3);
   for (i = 1 ; i < n0 ; i++) {
      if (i < n1)
         v1 = c1[i];
      else if (i == n1)
         v1 = BIGINT_SIGN_EXTEND(v1);
      if (i < n2)
         v2 = c2[i];
      else if (i == n2)
         v2 = BIGINT_SIGN_EXTEND(v2);
      if (i < n3)
         v3 = c3[i];
      else if (i == n3)
         v3 = BIGINT_SIGN_EXTEND(v3);
      c0[i] = (v1 & v2) | (~v1 & v3);
   }
}
/*
* c0 <- c1 << count
* c0 must differ from c1
*/
void bigint_shift_left(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
            const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
            BIGINT_SIZE_T count)
{
   BIGINT_SIZE_T i, n, nl, nr;
   BIGINT_COEF_T v1, pv1, v0;

   bigint_assert(n1 > 0);
   bigint_assert(n0 >= n1 + (count + BIGINT_BIT_COUNT - 1) / BIGINT_BIT_COUNT);

   /* fill right part with zeros */
   n = count >> BIGINT_LOG2_BIT_COUNT;
   for (i = 0 ; i < n ; i++)
      c0[i] = 0;
   c0 += n;
   n0 -= n;

   /* get remaining shift */
   nl = count & (BIGINT_BIT_COUNT - 1);
   if (nl == 0) {
      bigint_copy(c0, n0, c1, n1);
      return;
   }
   nr = BIGINT_BIT_COUNT - nl;
   
   /* first of c1 */
   v1 = c1[0];
   v0 = v1 << nl;
   c0[0] = v0;

   /* nexts of c1 */
   for (i = 1 ; i < n1 ; i++) {
      pv1 = v1;
      v1 = c1[i];
      v0 = (v1 << nl) | (pv1 >> nr);
      c0[i] = v0;
   }

   /* remaining */
   if (i < n0) {
      pv1 = v1;
      v1 = BIGINT_SIGN_EXTEND(v1);
      v0 = (v1 << nl) | (pv1 >> nr);
      c0[i] = v0;
      while (++i < n0)
         c0[i] = v1;
   }
}
/*
* c0 <- c1 >> count
*/
void bigint_shift_right(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
            const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
            BIGINT_SIZE_T count)
{
   BIGINT_SIZE_T i, n, nl, nr;
   BIGINT_COEF_T v1, pv1, v0;

   bigint_assert(n0 > 0);
   bigint_assert(n1 > 0);

   /* skip removed part */
   n = count >> BIGINT_LOG2_BIT_COUNT;
   if (n >= n1) {
      bigint_set(c0, n0, BIGINT_SIGN_EXTEND(c1[n1 - 1]));
      return;
   }
   c1 += n;
   n1 -= n;

   /* get remaining shift */
   nr = count & (BIGINT_BIT_COUNT - 1);
   if (nr == 0) {
      bigint_copy(c0, n0, c1, n1);
      return;
   }
   nl = BIGINT_BIT_COUNT - nr;

   /* first of c1 */
   v1 = c1[0];

   /* nexts of c1 */
   for (i = 1 ; i < n1 ; i++) {
      pv1 = v1;
      v1 = c1[i];
      v0 = (v1 << nl) | (pv1 >> nr);
      c0[i - 1] = v0;
   }

   /* remaining */
   if (i <= n0) {
      pv1 = v1;
      v1 = BIGINT_SIGN_EXTEND(v1);
      v0 = (v1 << nl) | (pv1 >> nr);
      c0[i - 1] = v0;
      while (i < n0)
         c0[i++] = v1;
   }
}
/*
* c0 <- c1 << count if count >= 0 else c1 >> -count
*/
void bigint_shift(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
            const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
            int count)
{
   if (count > 0)
      bigint_shift_left(c0, n0, c1, n1, (BIGINT_SIZE_T)count);
   else if (count < 0)
      bigint_shift_right(c0, n0, c1, n1, (BIGINT_SIZE_T)-count);
   else
      bigint_copy(c0, n0, c1, n1);
}
/*
* c0 <- c1[start..end[
* c0 must differ from c1
*/
void bigint_bf_get(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
               const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
               BIGINT_SIZE_T start, BIGINT_SIZE_T end)
{
   BIGINT_SIZE_T i, n, nl, nr, count;
   BIGINT_COEF_T v1, pv1, v0;

   bigint_assert(n1 > 0);
   bigint_assert(start < end); /* otherwise zero */
   count = end - start;
   bigint_assert(n0 >= (count + BIGINT_BIT_COUNT - 1) / BIGINT_BIT_COUNT);

   /* skip removed part and get first of c1 */
   n = start >> BIGINT_LOG2_BIT_COUNT;
   if (n >= n1) {
      v1 = BIGINT_SIGN_EXTEND(c1[n1 - 1]);
      n1 = 0;
   }
   else {
      v1 = c1[0];
      c1 += n;
      n1 -= n;
   }

   /* get shift numbers */
   nr = start & (BIGINT_BIT_COUNT - 1);
   nl = BIGINT_BIT_COUNT - nr;

   /* extract */
   for (i = 1 ; ; i++, count -= BIGINT_BIT_COUNT) {
      pv1 = v1;
      if (i < n1)
         v1 = c1[i];
      else if (i == n1)
         v1 = BIGINT_SIGN_EXTEND(v1);
      if (nr)
         v0 = (v1 << nl) | (pv1 >> nr);
      else
         v0 = pv1;
      if (count > BIGINT_BIT_COUNT)
         c0[i - 1] = v0;
      else {
         v0 &= (((BIGINT_COEF_T)1) << count) - 1;
         c0[i - 1] = v0;
         while(i < n0)
            c0[i++] = 0;
         return;
      }
   }
}
/*
************************************************************************
* ARITHMETIC operations
* ---------------------
*
* c0 <- - c1
* n0 and n1 are the count of coefs
* TODO: instead of returning carry, return if neg -> neg
*/
unsigned bigint_minus(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0, const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1)
{
   BIGINT_SIZE_T i;
   BIGINT_COEF_T vn1, vn1c, carry;

   bigint_assert(n1 > 0);
   bigint_assert(n0 >= n1);

   /* sub common part */
   carry = 1;
   i = 0;
   do {
      vn1 = ~c1[i];
      vn1c = vn1 + carry;
      c0[i] = vn1c;
      carry = vn1 > vn1c;
   }
   while (++i < n1);

   /* propagate to remaining part */
   if (i < n0) {
      vn1 = BIGINT_SIGN_EXTEND(vn1);
      do {
         vn1c = vn1 + carry;
         c0[i] = vn1c;
         carry = vn1 > vn1c;
      }
      while(++i < n0);
   }

   /* carry */
   return (unsigned)carry;
}
/*
* c0 <- c1 + c2
* n0, n1 and n2 are the count of coefs
*/
unsigned bigint_add(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                  const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                  const BIGINT_COEF_T *c2, BIGINT_SIZE_T n2)
{
   BIGINT_SIZE_T i, nm, nM;
   BIGINT_COEF_T vm, vM, vmc, vmcM, carry;
   const BIGINT_COEF_T *cm, *cM;

   bigint_assert(n1 > 0);
   bigint_assert(n2 > 0);
   bigint_assert(n0 >= n1);
   bigint_assert(n0 >= n2);

   if (n1 <= n2) {
      cm = c1; nm = n1;
      cM = c2; nM = n2;
   }
   else {
      cm = c2; nm = n2;
      cM = c1; nM = n1;
   }

   /* add common part */
   carry = 0;
   i = 0;
   do {
      vm = cm[i];
      vmc = vm + carry;
      carry = vmc < vm;
      vM = cM[i];
      vmcM = vmc + vM;
      c0[i] = vmcM;
      carry += vmcM < vmc;
   }
   while (++i < nm);

   /* propagate to single part */
   vm = BIGINT_SIGN_EXTEND(vm);
   for ( ; i < nM ; i++) {
      vmc = vm + carry;
      carry = vmc < vm;
      vM = cM[i];
      vmcM = vmc + vM;
      c0[i] = vmcM;
      carry += vmcM < vmc;
   }

   /* propagate to remaining part */
   if (i < n0) {
      vM = BIGINT_SIGN_EXTEND(vM);
      vmc = vm + carry;
      vmcM = vmc + vM;
      c0[i] = vmcM;
      carry = (vmc < vm) + (vmcM < vmc);
      if (++i < n0) {
         vmc = vm + carry;
         vmcM = vmc + vM;
         carry = (vmc < vm) + (vmcM < vmc);
         do { c0[i] = vmcM; } while(++i < n0);
      }
   }

   /* carry */
   return (unsigned)carry;
}
/*
* c0 <- c1 - c2
* n0, n1 and n2 are the count of coefs
*/
unsigned bigint_sub(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                  const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                  const BIGINT_COEF_T *c2, BIGINT_SIZE_T n2)
{
   BIGINT_SIZE_T i, n;
   BIGINT_COEF_T v1, v2, v1b, v1b2, borrow;

   bigint_assert(n1 > 0);
   bigint_assert(n2 > 0);
   bigint_assert(n0 >= n1);
   bigint_assert(n0 >= n2);

   /* sub common part */
   borrow = 0;
   n = n1 < n2 ? n1 : n2;
   i = 0;
   do {
      v1 = c1[i];
      v1b = v1 - borrow;
      borrow = v1b > v1;
      v2 = c2[i];
      v1b2 = v1b - v2;
      c0[i] = v1b2;
      borrow += v1b2 > v1b;
   }
   while (++i < n);

   /* propagate to single part */
   if (n1 > n2) {
      v2 = BIGINT_SIGN_EXTEND(v2);
      for ( ; i < n1 ; i++) {
         v1 = c1[i];
         v1b = v1 - borrow;
         borrow = v1b > v1;
         v1b2 = v1b - v2;
         c0[i] = v1b2;
         borrow += v1b2 > v1b;
      }
      v1 = BIGINT_SIGN_EXTEND(v1);
   }
   else {
      v1 = BIGINT_SIGN_EXTEND(v1);
      for ( ; i < n2 ; i++) {
         v1b = v1 - borrow;
         borrow = v1b > v1;
         v2 = c2[i];
         v1b2 = v1b - v2;
         c0[i] = v1b2;
         borrow += v1b2 > v1b;
      }
      v2 = BIGINT_SIGN_EXTEND(v2);
   }

   /* propagate to remaining part */
   if (i < n0) {
      v1b = v1 - borrow;
      v1b2 = v1b - v2;
      c0[i] = v1b2;
      borrow = (v1b > v1) + (v1b2 > v1b);
      if (++i < n0) {
         v1b = v1 - borrow;
         v1b2 = v1b - v2;
         borrow = (v1b > v1) + (v1b2 > v1b);
         do { c0[i] = v1b2; } while(++i < n0);
      }
   }

   /* borrow */
   return (unsigned)borrow;
}
/*
* (carry, *r) = carry + x * (vH , vL)
*/
static
BIGINT_COEF_T umulx(BIGINT_COEF_T *r, BIGINT_COEF_T carry,
                BIGINT_COEF_T x, BIGINT_COEF_T vH, BIGINT_COEF_T vL)
{
   BIGINT_COEF_T qll, qlh, qhl, qhh, hl, hh, rl, rh, m, mh, ml;

   hl = BIGINT_GET_LOW_HALF(x);
   qll = hl * vL;
   qlh = hl * vH;

   rl = qll + carry;
   rh = rl < qll;

   hh = BIGINT_GET_HIGH_HALF(x);
   qhl = hh * vL;
   qhh = hh * vH;

   m = qlh + qhl;
   rh = rh + BIGINT_MAKE_HIGH_HALF((BIGINT_COEF_T)(m < qhl));

   ml = BIGINT_MAKE_HIGH_HALF(m);
   mh = BIGINT_GET_HIGH_HALF(m);
   *r = rl = rl + ml;
   rh = rh + (rl < ml);

   return rh + qhh + mh;
}
/*
* c0 <- c1 * v + r
*/
static
BIGINT_COEF_T umulv(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                   const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                   BIGINT_COEF_T v, BIGINT_COEF_T r)
{
   BIGINT_SIZE_T i;
   BIGINT_COEF_T v1, vL, vH;

   bigint_assert(n1 > 0);
   bigint_assert(n0 >= n1);

   /* add common part */
   vL = BIGINT_GET_LOW_HALF(v);
   vH = BIGINT_GET_HIGH_HALF(v);
   for (i = 0 ; i < n1 ; i++) {
      v1 = c1[i];
      r = umulx(&c0[i], r, v1, vH, vL);
   }

   /* propagate to remaining part */
   if (i < n0) {
      c0[i] = r;
      while (++i < n0)
         c0[i] = 0;
      r = 0;
   }

   /* carry */
   return r;
}
/*
* c0 <- c0 + c1 * v
*/
static
unsigned umuladdv(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                       const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                       BIGINT_COEF_T v)
{
   BIGINT_SIZE_T i;
   BIGINT_COEF_T s, rl, rh, vL, vH, v1;

   bigint_assert(n1 > 0);
   bigint_assert(n0 >= n1);

   /* add common part */
   vL = BIGINT_GET_LOW_HALF(v);
   vH = BIGINT_GET_HIGH_HALF(v);
   rl = rh = 0;
   for (i = 0 ; i < n1 ; i++) {
      s = c0[i] + rl;
      rh += s < rl;
      v1 = c1[i];
      s = umulx(&c0[i], s, v1, vH, vL);
      rl = s + rh;
      rh = rl < rh;
   }

   /* propagate to remaining part */
   if (i < n0) {
      if (rl) {
         s = c0[i] + rl;
         c0[i] = s;
         rh += s < rl;
      }
      rl = rh;
      while (++i < n0 && rl) {
         s = c0[i] + rl;
         c0[i] = s;
         rl = s < rl;
      }
   }

   /* carry */
   return (unsigned)rl;
}
/*
* c0 <- c1 * c2
* n0, n1 and n2 are the count of coefs
* c0 must not be neither c1 nor c2
*/
unsigned bigint_mul(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                  const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                  const BIGINT_COEF_T *c2, BIGINT_SIZE_T n2)
{
   BIGINT_SIZE_T i;
   BIGINT_COEF_T r;

   bigint_assert(n1 > 0);
   bigint_assert(n2 > 0);
   bigint_assert(n0 >= n1 + n2);

   /* compute c1 * c2 as unsigned */
   r = umulv(c0, n0, c1, n1, c2[0], 0);
   for (i = 1 ; i < n2; i++)
      r += umuladdv(&c0[i], n0 - i, c1, n1, c2[i]);

   /*
   * apply sign fixes
   *
   * when the number c1 (resp. c2) is negative, its absolute value |c1| (resp. |c2|)
   * is given by N1 - c1 (resp. N2 - c2) where N1 (resp. N2) is a power of 2
   * depending of n1 (resp. n2).
   *
   * two cases exists: one term is negative or both are negative
   *
   * case 1: c1 >= 0 and c2 < 0 (or, resp., c1 < 0 and c2 >= 0)
   *
   *     - c0 <= 0
   *     - |c0| = N0 - c0 = |c1|.|c2| = c1.(N2 - c2)
   *
   *         N0 - c0 = c1.(N2 - c2)
   *         N0 - c1.(N2 - c2) = c0
   *         N0 + c1.c2 - c1.N2 = c0
   *
   *     It implies c0 = N0 + c1 * c2 - N2 * c1 but adding N0 has not
   *     practical effect on truncated integer lesser than N0. So at then
   *     end:
   *            c0 = c1.c2 - N1.c2    (or, resp., c0 = c1.c2 - N2.c1)
   *
   * case 2: c1 < 0 and c2 < 0
   *
   *     - c0 > 0
   *     - |c0| = c0 = |c1|.|c2| = (N1 - c1).(N2 - c2)
   *
   *        c0 = c1.c2 - N1.c2 - N2.c1 + N1.N2
   *
   *     There is here a big difference with the first case. In the first case,
   *     the corrective term N1.c2 or N2.c1 is positive. Here, both terms are
   *     negatives and the substraction used 'bigint_sub' detect it and extends
   *     the sign automatically. It has the same effect as substracting
   *     N1.(c2 - N2) or N2.(c1 - N1). Let note ~ the substraction with sign
   *     extension.
   *
   *       ~ N1.c2 ~ N2.c1  = - N1.(c2 - N2) - N2.(c1 - N1)
   *                        = - N1.c2 + N1.N2 - N2.c1 + N1.N2
   *                        = - N1.c2 - N2.c1 + 2.N1.N2
   *
   *         So - N1.c2 - N2.c1 = ~ N1.c2 ~ N2.c1 - 2.N1.N2
   *
   *     And then c0 = c1.c2 (~ N1.c2 ~ N2.c1 - 2.N1.N2) + N1.N2
   *                 = c1.c2 ~ N1.c2 ~ N2.c1 - N1.N2
   *     Giving
   *              c0 = c1.c2 - N1.c2 - N2.c1 - N1.N2
   */
   i = bigint_is_negative(c1, n1);
   if (i)
      r -= bigint_sub(&c0[n1], n0 - n1, &c0[n1], n0 - n1, c2, n2);
   if (bigint_is_negative(c2, n2)) {
      r -= bigint_sub(&c0[n2], n0 - n2, &c0[n2], n0 - n2, c1, n1);
      if (i) {
         BIGINT_SIZE_T n = n1 + n2;
         if (n < n0) {
            BIGINT_COEF_T one = 1;
            r += bigint_sub(&c0[n], n0 - n, &c0[n], n0 - n, &one, 1);
         }
      }
   }

   return (unsigned)r;
}
/*
* c0 <- c0 + (c1 << sft)
*/
static
void uaddsft(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                  const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                  BIGINT_SIZE_T sft)
{
   BIGINT_SIZE_T i, sl;
   BIGINT_COEF_T s, r, v0, v1, pL;

   bigint_assert(n1 > 0);
   bigint_assert(n0 >= n1);

   sl = sft & (BIGINT_BIT_COUNT - 1);
   c0 += (sft >> BIGINT_LOG2_BIT_COUNT);

   /* add common part */
   r = 0;
   for (i = 0 ; i < n1 ; i++) {
      v0 = c0[i];
      s = v0 + r;
      r = s < v0;
      v1 = c1[i];
      pL = v1 << sl;
      s = s + pL;
      r += s < pL;
      c0[i] = s;
      r += v1 >> (BIGINT_BIT_COUNT - sl);
   }

   /* propagate to remaining part */
   for ( ; r != 0 && i < n0 ; i++) {
      v0 = c0[i];
      s = v0 + r;
      r = s < v0;
      c0[i] = s;
   }
}

/*
* c0 <- c0 - ((c1 * vL) << sft)
*/
static
void umulsub(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                    const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                    BIGINT_COEF_T vL, BIGINT_SIZE_T sft)
{
   BIGINT_SIZE_T i, sl;
   BIGINT_COEF_T bL, bH, v1, v1L, v1H, pHH, pH, pL, phl, v0, v0b, v0bp;

   bigint_assert(n1 > 0);
   bigint_assert(n0 >= n1);

   sl = sft & (BIGINT_BIT_COUNT - 1);
   c0 += (sft >> BIGINT_LOG2_BIT_COUNT);

   /* mul sub common part */
   bL = bH = 0;
   for (i = 0 ; i < n1 ; i++) {
      v1 = c1[i];
      v1L = BIGINT_GET_LOW_HALF(v1);
      v1H = BIGINT_GET_HIGH_HALF(v1);
      pL = v1L * vL;
      pH = v1H * vL;
      phl = pH << BIGINT_HALF_BIT_COUNT;
      pH = pH >> BIGINT_HALF_BIT_COUNT;
      pL += phl;
      pH += phl > pL;
      pHH = pH >> (BIGINT_BIT_COUNT - sl);
      pH = (pH << sl) | (pL >> (BIGINT_BIT_COUNT - sl));
      pL = pL << sl;

      v0 = c0[i];
      v0b = v0 - bL;
      bL = v0b > v0;
      v0bp = v0b - pL;
      bL += v0bp > v0b;
      c0[i] = v0bp;
      bL += pH;
      pHH += bL < pH;
      bL += bH;
      pHH += bL < bH;
      bH = pHH;
   }

   /* propagate to remaining part */
   for ( ; (bL != 0 || bH != 0) && i < n0 ; i++) {
      v0 = c0[i];
      v0b = v0 - bL;
      bL = v0b > v0;
      c0[i] = v0b;
      bL += bH;
      bH = bL < bH;
   }
}

/*
* c0 <- c1 // c2 and c3 <- c1 % c2
* n0, n1, n2, n3 are the count of coefs
* c0 must not be neither c1 nor c2
*/
static
int udivcc(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
            const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
            const BIGINT_COEF_T *c2, BIGINT_SIZE_T n2,
            BIGINT_COEF_T *c3, BIGINT_SIZE_T n3)
{
   BIGINT_SIZE_T l1, l2, s2, s1, bs, s;
//   BIGINT_COEF_T q1[n1], qn, qd, q;
   BIGINT_COEF_T q1[n1>4?n1:4], qn, qd, q;

   bigint_assert(!bigint_is_negative(c1, n1));
   bigint_assert(!bigint_is_negative(c2, n2));

   l2 = bigint_length(c2, n2);
   if (l2 == 0)
      return 0;
   if (l2 >= BIGINT_HALF_BIT_COUNT) {
      s2 = l2 - BIGINT_HALF_BIT_COUNT;
      bs = BIGINT_BIT_COUNT - 1;
   }
   else {
      s2 = 0;
      bs = l2 + BIGINT_HALF_BIT_COUNT - 1;
   }
   bigint_shift_right(&qd, 1, c2, n2, s2);
   qd++;
   n2 = (l2 + BIGINT_BIT_COUNT) >> BIGINT_LOG2_BIT_COUNT;

   memset(c0, 0, n0 * sizeof *c0);
   bigint_copy(q1, n1, c1, n1);

   for(;;) {
      l1 = bigint_length(q1, n1);
      if (l1 <= l2) {
         bigint_copy(c3, n3, q1, n1);
         if (l1 == l2) {
            unsigned b = bigint_sub(q1, n1, q1, n1, c2, n2);
            if (b == 0) {
               bigint_copy(c3, n3, q1, n1);
               q = 1;
               uaddsft(c0, n0, &q, 1, 0);
            }
         }
         return 1;
      }
      n1 = (l1 + BIGINT_BIT_COUNT) >> BIGINT_LOG2_BIT_COUNT;
      s1 = l1 > bs ? l1 - bs : 0;
      bigint_shift_right(&qn, 1, q1, n1, s1);
      q = qn / qd;
      if (s2 <= s1)
         s = s1 - s2;
      else {
         q >>= s2 - s1;
         s = 0;
         if (q == 0)
            q = 1;
      }
      bigint_assert(q > 0);
      bigint_assert((q >> BIGINT_HALF_BIT_COUNT) == 0);
      /* mulsub */
      umulsub(q1, n1, c2, n2, q, s);
      /* addshft */
      uaddsft(c0, n0, &q, 1, s);
   }

}
/*
* c0 <- c1 // c2 and c3 <- c1 % c2
* n0, n1 and n2 are the count of coefs
* c0 must not be neither c1 nor c2
*/
void bigint_divcc(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
              const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
              const BIGINT_COEF_T *c2, BIGINT_SIZE_T n2,
              BIGINT_COEF_T *c3, BIGINT_SIZE_T n3)
{
   bigint_assert(n0 > 0);
   bigint_assert(n1 > 0);
   bigint_assert(n2 > 0);
   bigint_assert(n3 >= n2);

   if (bigint_is_negative(c1, n1)) {
      BIGINT_SIZE_T nx1 = n1 + 1;
      BIGINT_COEF_T cx1[nx1];
      bigint_minus(cx1, nx1, c1, n1);
      nx1 = bigint_trim(cx1, nx1);
      if (bigint_is_negative(c2, n2)) {
         BIGINT_SIZE_T nx2 = n2 + 2;
         BIGINT_COEF_T cx2[nx2];
         bigint_minus(cx2, nx2, c2, n2);
         nx2 = bigint_trim(cx2, nx2);
         udivcc(c0, n0, cx1, nx1, cx2, nx2, c3, n3);
      }
      else {
         udivcc(c0, n0, cx1, nx1, c2, n2, c3, n3);
         bigint_minus(c0, n0, c0, n0);
      }
      bigint_minus(c3, n3, c3, n3);
   }
   else {
      if (bigint_is_negative(c2, n2)) {
         BIGINT_SIZE_T nx2 = n2 + 2;
         BIGINT_COEF_T cx2[nx2];
         bigint_minus(cx2, nx2, c2, n2);
         nx2 = bigint_trim(cx2, nx2);
         udivcc(c0, n0, c1, n1, cx2, nx2, c3, n3);
         bigint_minus(c0, n0, c0, n0);
      }
      else {
         udivcc(c0, n0, c1, n1, c2, n2, c3, n3);
      }
   }
}


/*
* c0 <- c1 / v    (c0 and c1 can point the same location)
*/
static
BIGINT_COEF_T udivv(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                   const BIGINT_COEF_T *c1, BIGINT_SIZE_T n1,
                   BIGINT_COEF_T v)
{
   BIGINT_SIZE_T i;
   BIGINT_COEF_T r, v1, v1L, v1H, x, v0L, v0H;

   bigint_assert(n1 > 0);
   bigint_assert(n0 == n1);
   bigint_assert(v <= BIGINT_MAKE_HIGH_HALF(1));

   r = 0;
   for (i = n1 ; i > 0 ;) {
      v1 = c1[--i];
      v1H = BIGINT_GET_HIGH_HALF(v1);
      x = BIGINT_MAKE_HIGH_HALF(r) | v1H;
      v0H = x / v;
      r = x % v;
      v1L = BIGINT_GET_LOW_HALF(v1);
      x = BIGINT_MAKE_HIGH_HALF(r) | v1L;
      v0L = x / v;
      r = x % v;
      c0[i] = BIGINT_MAKE_HIGH_HALF(v0H) | v0L;
   }

   /* remainder */
   return r;
}

static const unsigned char digbitcvtcoefs[] = {
  1, 1, 1, 1,  /* 2  ~ 0.0 & 0.0 */
  46, 29, 12, 19,  /* 3  ~ 0.0007851263547 & 0.001028947824 */
  2, 1, 1, 2,  /* 4  ~ 0.0 & 0.0 */
  7, 3, 25, 58,  /* 5  ~ 0.004911968838 & 0.0008310753825 */
  44, 17, 12, 31,  /* 6  ~ 0.001266089313 & 0.0006306454404 */
  59, 21, 5, 14,  /* 7  ~ 0.0007725733035 & 0.002626757878 */
  3, 1, 1, 3,  /* 8  ~ 0.0 & -1.665334537e-16 */
  54, 17, 6, 19,  /* 9  ~ 0.002064902731 & 0.001028947824 */
  10, 3, 19, 63,  /* 10  ~ 0.00343331888 & 0.001851330204 */
  45, 13, 11, 38,  /* 11  ~ 0.0006090141773 & 0.001414415921 */
  61, 17, 12, 43,  /* 12  ~ 0.0009129226305 & 0.000454651364 */
  63, 17, 10, 37,  /* 13  ~ 0.001470807584 & 0.0001188427408 */
  61, 16, 5, 19,  /* 14  ~ 0.001351352329 & 0.001935505805 */
  43, 11, 10, 39,  /* 15  ~ 0.0005631878929 & 0.001766819387 */
  4, 1, 1, 4,  /* 16  ~ 0.0 & 0.0 */
  45, 11, 12, 49,  /* 17  ~ 0.0008431268473 & 0.001011308061 */
  46, 11, 6, 25,  /* 18  ~ 0.002852132921 & 0.0007820003462 */
  17, 4, 13, 55,  /* 19  ~ 0.0004878818082 & 0.004055594087 */
  13, 3, 13, 56,  /* 20  ~ 0.002638923692 & 0.003304736313 */
  22, 5, 13, 57,  /* 21  ~ 0.001749094267 & 0.001756605195 */
  58, 13, 11, 49,  /* 22  ~ 0.0004724465092 & 0.00109689398 */
  59, 13, 2, 9,  /* 23  ~ 0.003293772153 & 0.005235990235 */
  23, 5, 12, 55,  /* 24  ~ 0.003279743133 & 0.0003554547028 */
  14, 3, 11, 51,  /* 25  ~ 0.004911968838 & 0.001616040932 */
  33, 7, 10, 47,  /* 26  ~ 0.002945681037 & 9.35570513e-05 */
  62, 13, 4, 19,  /* 27  ~ 0.003016531319 & 0.001028947824 */
  53, 11, 5, 24,  /* 28  ~ 0.002252152441 & 0.001532275429 */
  39, 8, 7, 34,  /* 29  ~ 0.003503308245 & 0.0001725578204 */
  54, 11, 10, 49,  /* 30  ~ 0.0004484129898 & 0.001406244002 */
  5, 1, 12, 59,  /* 31  ~ 0.00924543291 & 0.007633147875 */
  5, 1, 1, 5,  /* 32  ~ 0.0 & 1.387778781e-16 */
  61, 12, 1, 5,  /* 33  ~ 0.00771930445 & 0.008878823872 */
  56, 11, 12, 61,  /* 34  ~ 0.000677400458 & 0.0008123622132 */
  36, 7, 8, 41,  /* 35  ~ 0.002646398311 & 0.0008357106234 */
  57, 11, 6, 31,  /* 36  ~ 0.002300455108 & 0.0006306454404 */
};
static BIGINT_SIZE_T digbitcvt(BIGINT_SIZE_T cnt, BIGINT_SIZE_T off)
{
   return (cnt * digbitcvtcoefs[off] + digbitcvtcoefs[off + 1] - 1) / digbitcvtcoefs[off + 1];
}
/*
* the max count of digits for a count of coefs
*/
BIGINT_SIZE_T bigint_get_digit_max_count(BIGINT_SIZE_T ncoef, BIGINT_SIZE_T base)
{
   bigint_assert(ncoef > 0);
   bigint_assert(base >= 2 && base <= 36);
   return digbitcvt((ncoef << BIGINT_LOG2_BIT_COUNT) - 1, ((base - 2) << 2) + 2);
}
/*
* the max count of coefs for a count of digits
*/
BIGINT_SIZE_T bigint_get_coef_max_count(BIGINT_SIZE_T ndigits, BIGINT_SIZE_T base)
{
   bigint_assert(ndigits > 0);
   bigint_assert(base >= 2 && base <= 36);
   return 1 + (digbitcvt(ndigits, (base - 2) << 2) >> BIGINT_LOG2_BIT_COUNT);
}

/*
* read a number
*/
BIGINT_SIZE_T bigint_from_text(BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                    const char *digits, BIGINT_SIZE_T ndigits,
                    unsigned base)
{
   BIGINT_COEF_T r, a, h, l;
   char car;
   unsigned char digit;
   BIGINT_SIZE_T i, clen, idig;

   bigint_assert(n0 > 0);
   bigint_assert(base >= 2 && base <= 36);
   bigint_assert(ndigits > 0);

   clen = idig = 0;
   while (idig < ndigits) {

      /* get the digit value */
      car = digits[idig++];
      if (car == '_')
         continue;
      else if (car >= '0' && car <= '9')
         digit = (unsigned char)(car - '0');
      else if (car >= 'A' && car <= 'Z')
         digit = (unsigned char)(car - 'A' + 10);
      else if (car >= 'a' && car <= 'z')
         digit = (unsigned char)(car - 'a' + 10);
      else
         return 0;
      if (digit >= base)
         return 0;

      /* add the digit */
      r = (BIGINT_COEF_T)digit;
      if (clen == 0)
         c0[clen++] = r;
      else {
         switch(base) {
         case 10:
            for(i = 0 ; i < clen ; i++) {
               a = c0[i];
               l = a & 15;
               l = (l << 3) + (l << 1) + r;
               h = a >> 4;
               h = (h << 3) + (h << 1) + (l >> 4);
               c0[i] = (h << 4) | (l & 15);
               r = h >> (BIGINT_BIT_COUNT - 4);
            }
            break;
         case 2:
            for(i = 0 ; i < clen ; i++) {
               a = c0[i];
               c0[i] = (a << 1) | r;
               r = a >> (BIGINT_BIT_COUNT - 1);
            }
            break;
         case 8:
            for(i = 0 ; i < clen ; i++) {
               a = c0[i];
               c0[i] = (a << 3) | r;
               r = a >> (BIGINT_BIT_COUNT - 3);
            }
            break;
         case 16:
            for(i = 0 ; i < clen ; i++) {
               a = c0[i];
               c0[i] = (a << 4) | r;
               r = a >> (BIGINT_BIT_COUNT - 4);
            }
            break;
         default:
            r = umulv(c0, clen, c0, clen, (BIGINT_COEF_T)base, r);
            break;
         }
         if (r != 0) {
            if (clen >= n0)
               return 0;
            c0[clen++] = r;
         }
      }
   }
   for (i = clen; i  < n0; i++)
      c0[i] = 0;
   return clen + !!BIGINT_IS_NEG(c0[clen - 1]);
}

/*
* write a number CAUTION c0 is modified
*/
BIGINT_SIZE_T bigint_to_text(char *digits, BIGINT_SIZE_T ndigits,
                    BIGINT_COEF_T *c0, BIGINT_SIZE_T n0,
                    unsigned base)
{
   BIGINT_COEF_T r, a, h, l;
   char car;
   unsigned i, idig = 0;

   bigint_assert(!bigint_is_negative(c0, n0));
   bigint_assert(base >= 2 && base <= 36);
   bigint_assert(base <= BIGINT_MAKE_HIGH_HALF(1));

   n0 = bigint_trim(c0, n0);
   while (n0 > 0) {
      /* avoid overflow */
      if (idig >= ndigits)
         return 0;

      /* get the digit value */
      i = n0 - 1;
      a = c0[i];
      switch(base) {
      case 10:
         r = a % 10;
         c0[i] = a = a / 10;
         if (a == 0)
            n0 = i;
         while(i > 0) {
            a = c0[--i];
            h = BIGINT_GET_HIGH_HALF(a) | BIGINT_MAKE_HIGH_HALF(r);
            r = h % 10;
            h = h / 10;
            l = BIGINT_GET_LOW_HALF(a) | BIGINT_MAKE_HIGH_HALF(r);
            r = l % 10;
            l = l / 10;
            c0[i] = l | BIGINT_MAKE_HIGH_HALF(h);
         }
         break;
      case 2:
         r = a & 1;
         c0[i] = a = a >> 1;
         if (a == 0)
            n0 = i;
         while(i > 0) {
            a = c0[--i];
            c0[i] = (a >> 1) | (r << (BIGINT_BIT_COUNT - 1));
            r = a & 1;
         }
         break;
      case 8:
         r = a & 7;
         c0[i] = a = a >> 3;
         if (a == 0)
            n0 = i;
         while(i > 0) {
            a = c0[--i];
            c0[i] = (a >> 3) | (r << (BIGINT_BIT_COUNT - 3));
            r = a & 7;
         }
         break;
      case 16:
         r = a & 15;
         c0[i] = a = a >> 4;
         if (a == 0)
            n0 = i;
         while(i > 0) {
            a = c0[--i];
            c0[i] = (a >> 4) | (r << (BIGINT_BIT_COUNT - 4));
            r = a & 15;
         }
         break;
      default:
         r = udivv(c0, n0, c0, n0, (BIGINT_COEF_T)base);
         n0 = bigint_trim(c0, n0);
         if (n0 == 1 && c0[0] == 0)
            n0 = 0;
         break;
      }

      /* set the digit value */
      if (r > 9)
         car = (char)('a' - 10 + r);
      else
         car = (char)('0' + r);
      digits[idig++] = car;
   }
   /* revert digits */
   for (i = 0; i < idig - i - 1; i++) {
      car = digits[i];
      digits[i] = digits[idig - i - 1];
      digits[idig - i - 1] = car;
   }
   return idig;
}









#if TEST
#include <stdio.h>
#include <endian.h>
#include <stdlib.h>

void fmtle(int x, uint32_t *r, unsigned *n)
{
   *r = htole32((uint32_t)(int32_t)x);
   *n = bigint_trim((BIGINT_COEF_T*)r, sizeof *r / sizeof(BIGINT_COEF_T));
}

void askloop()
{
   unsigned u, na, nb, nc;
   int a, b, c;
   uint32_t la, lb, lc;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;
   BIGINT_COEF_T *pb = (BIGINT_COEF_T*)&lb;
   BIGINT_COEF_T *pc = (BIGINT_COEF_T*)&lc;

   nc = sizeof lc / sizeof(BIGINT_COEF_T);

   for(;;) {
      printf("a ? ");
      if (scanf("%d", &a) < 0) break;
      printf("b ? ");
      if (scanf("%d", &b) < 0) break;

      fmtle(a, &la, &na);
      fmtle(b, &lb, &nb);

      u = bigint_minus(pc, nc, pa, na);
      c = (int)le32toh(lc);
      printf("-a = %d [%u]\n", c, u);

      u = bigint_minus(pc, nc, pb, nb);
      c = (int)le32toh(lc);
      printf("-b = %d [%u]\n", c, u);

      u = bigint_add(pc, nc, pa, na, pb, nb);
      c = (int)le32toh(lc);
      printf("a + b = %d [%u]\n", c, u);

      u = bigint_add(pc, nc, pb, nb, pa, na);
      c = (int)le32toh(lc);
      printf("b + a = %d [%u]\n", c, u);

      u = bigint_sub(pc, nc, pa, na, pb, nb);
      c = (int)le32toh(lc);
      printf("a - b = %d [%u]\n", c, u);

      u = bigint_sub(pc, nc, pb, nb, pa, na);
      c = (int)le32toh(lc);
      printf("b - a = %d [%u]\n", c, u);

      if (nb == 1 && !bigint_is_negative(pb, 1)) {
         u = umulv(pc, nc, pa, na, pb[0], 0);
         c = (int)le32toh(lc);
         printf("a . b = %d [%u]\n", c, u);
      }

      if (nb + na <= nc) {
         u = bigint_mul(pc, nc, pa, na, pb, nb);
         c = (int)le32toh(lc);
         printf("a * b = %d [%u]\n", c, u);
      }
      printf("\n");
   }
}

void fmtle64(int64_t x, uint64_t *r, unsigned *n)
{
   *r = htole64((uint64_t)x);
   *n = bigint_trim((BIGINT_COEF_T*)r, sizeof *r / sizeof(BIGINT_COEF_T));
}

typedef BIGINT_SIZE_T (*opern)(const BIGINT_COEF_T*,BIGINT_SIZE_T);
typedef void (*oper1)(BIGINT_COEF_T*,BIGINT_SIZE_T,const BIGINT_COEF_T*,BIGINT_SIZE_T);
typedef unsigned (*oper1u)(BIGINT_COEF_T*,BIGINT_SIZE_T,const BIGINT_COEF_T*,BIGINT_SIZE_T);
typedef void (*oper1n)(BIGINT_COEF_T*,BIGINT_SIZE_T,const BIGINT_COEF_T*,BIGINT_SIZE_T,BIGINT_SIZE_T);
typedef void (*oper2)(BIGINT_COEF_T*,BIGINT_SIZE_T,const BIGINT_COEF_T*,BIGINT_SIZE_T,const BIGINT_COEF_T*,BIGINT_SIZE_T);
typedef unsigned (*oper2u)(BIGINT_COEF_T*,BIGINT_SIZE_T,const BIGINT_COEF_T*,BIGINT_SIZE_T,const BIGINT_COEF_T*,BIGINT_SIZE_T);
typedef void (*oper22)(BIGINT_COEF_T*,BIGINT_SIZE_T,const BIGINT_COEF_T*,BIGINT_SIZE_T,const BIGINT_COEF_T*,BIGINT_SIZE_T,BIGINT_COEF_T*,BIGINT_SIZE_T);

void test1(oper1 op, int64_t r, int64_t a)
{
   int64_t c;
   unsigned na, nc;
   uint64_t la, lc;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;
   BIGINT_COEF_T *pc = (BIGINT_COEF_T*)&lc;

   nc = sizeof lc / sizeof(BIGINT_COEF_T);

   fmtle64(a, &la, &na);

   op(pc, nc, pa, na);

   c = le64toh(lc);
   if (c != r) {
      printf("\nerr a=%ld r=%ld c=%ld\n", a, r, c);
      exit(1);
   }
}

void test1u(oper1u op, int64_t r, int64_t a)
{
   int64_t c;
   unsigned na, nc;
   uint64_t la, lc;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;
   BIGINT_COEF_T *pc = (BIGINT_COEF_T*)&lc;

   nc = sizeof lc / sizeof(BIGINT_COEF_T);

   fmtle64(a, &la, &na);

   op(pc, nc, pa, na);

   c = le64toh(lc);
   if (c != r) {
      printf("\nerr a=%ld r=%ld c=%ld\n", a, r, c);
      exit(1);
   }
}

void test1n(oper1n op, int64_t r, int64_t a, unsigned n)
{
   int64_t c;
   unsigned na, nc;
   uint64_t la, lc;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;
   BIGINT_COEF_T *pc = (BIGINT_COEF_T*)&lc;

   nc = sizeof lc / sizeof(BIGINT_COEF_T);

   fmtle64(a, &la, &na);

   op(pc, nc, pa, na, n);

   c = le64toh(lc);
   if (c != r) {
      printf("\nerr a=%ld n=%u r=%ld c=%ld\n", a, n, r, c);
      exit(1);
   }
}

unsigned bc(int64_t a)
{
   uint64_t x = (uint64_t)(a < 0 ? ~a : a);
   unsigned n = 0;
   for ( ; x ; x >>= 1) n += (unsigned)(x & 1);
   return n;
}

unsigned bl(int64_t a)
{
   uint64_t x = (uint64_t)(a < 0 ? ~a : a);
   unsigned n = 0;
   for ( ; x ; n++) x >>= 1;
   return n;
}

void testn(opern op, unsigned r, int64_t a)
{
   unsigned n, na;
   uint64_t la;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;

   fmtle64(a, &la, &na);
   na = sizeof la / sizeof(BIGINT_COEF_T);
   n = ((opern)op)(pa, na);

   if (n != r) {
      printf("\nerr a=%lx n=%u r=%u\n", a, n, r);
      exit(1);
   }
}

void test2(oper2 op, int64_t r, int64_t a, int64_t b)
{
   int64_t c;
   unsigned na, nb, nc;
   uint64_t la, lb, lc;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;
   BIGINT_COEF_T *pb = (BIGINT_COEF_T*)&lb;
   BIGINT_COEF_T *pc = (BIGINT_COEF_T*)&lc;

   nc = sizeof lc / sizeof(BIGINT_COEF_T);

   fmtle64(a, &la, &na);
   fmtle64(b, &lb, &nb);

   op(pc, nc, pa, na, pb, nb);

   c = le64toh(lc);
   if (c != r) {
      printf("\nerr a=%ld b=%ld r=%ld c=%ld\n", a, b, r, c);
      exit(1);
   }
}

void test2u(oper2u op, int64_t r, int64_t a, int64_t b)
{
   int64_t c;
   unsigned na, nb, nc;
   uint64_t la, lb, lc;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;
   BIGINT_COEF_T *pb = (BIGINT_COEF_T*)&lb;
   BIGINT_COEF_T *pc = (BIGINT_COEF_T*)&lc;

   nc = sizeof lc / sizeof(BIGINT_COEF_T);

   fmtle64(a, &la, &na);
   fmtle64(b, &lb, &nb);

   op(pc, nc, pa, na, pb, nb);

   c = le64toh(lc);
   if (c != r) {
      printf("\nerr a=%ld b=%ld r=%ld c=%ld\n", a, b, r, c);
      exit(1);
   }
}

void test22(oper22 op, int64_t r1, int64_t r2, int64_t a, int64_t b)
{
   int64_t c, d;
   unsigned na, nb, nc, nd;
   uint64_t la, lb, lc, ld;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;
   BIGINT_COEF_T *pb = (BIGINT_COEF_T*)&lb;
   BIGINT_COEF_T *pc = (BIGINT_COEF_T*)&lc;
   BIGINT_COEF_T *pd = (BIGINT_COEF_T*)&ld;

   nc = nd = sizeof lc / sizeof(BIGINT_COEF_T);

   fmtle64(a, &la, &na);
   fmtle64(b, &lb, &nb);

   op(pc, nc, pa, na, pb, nb, pd, nd);

   c = le64toh(lc);
   d = le64toh(ld);
   if (c != r1 || d != r2) {
      printf("\nerr a=%ld b=%ld r1=%ld c=%ld r2=%ld d=%ld\n", a, b, r1, c, r2, d);
      exit(1);
   }
}


void randloop()
{
   for(;;) {
      for(int i=0; i < 1000; i++) {
         int64_t a = mrand48(), b = mrand48();
         unsigned n;
         test1u(bigint_minus, -a, a);
         test1u(bigint_minus, -b, b);
         test2u(bigint_add, a + b, a, b);
         test2u(bigint_sub, a - b, a, b);
         test2u(bigint_mul, a * b, a, b);
         test1(bigint_not, ~a, a);
         test1(bigint_not, ~b, b);
         test2(bigint_and, a & b, a, b);
         test2(bigint_ior, a | b, a, b);
         test2(bigint_xor, a ^ b, a, b);
         test2(bigint_eqv, a ^ ~ b, a, b);
         test2(bigint_nand, ~(a & b), a, b);
         test2(bigint_nor, ~(a | b), a, b);
         test2(bigint_andc1, ~a & b, a, b);
         test2(bigint_andc2, a & ~b, a, b);
         test2(bigint_orc1, ~a | b, a, b);
         test2(bigint_orc2, a | ~b, a, b);
         n = (unsigned)(b & 31);
         test1n(bigint_shift_left, a << n, a, n);
         test1n(bigint_shift_right, a >> n, a, n);
         n = (unsigned)(a & 31);
         test1n(bigint_shift_left, b << n, b, n);
         test1n(bigint_shift_right, b >> n, b, n);
         testn(bigint_length, bl(a), a);
         testn(bigint_length, bl(b), b);
         testn(bigint_count, bc(a), a);
         testn(bigint_count, bc(b), b);
         if (b)
            test22(bigint_divcc, a/b, a%b, a, b);
         if (a)
            test22(bigint_divcc, b/a, b%a, b, a);
      }
      printf(".");
      //printf("\n\n");
      fflush(stdout);
   }
}

void tdiv()
{
   unsigned na, nb, nc, nd;
   int a, b, c, d;
   uint32_t la, lb, lc, ld;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;
   BIGINT_COEF_T *pb = (BIGINT_COEF_T*)&lb;
   BIGINT_COEF_T *pc = (BIGINT_COEF_T*)&lc;
   BIGINT_COEF_T *pd = (BIGINT_COEF_T*)&ld;

   nd = nc = sizeof lc / sizeof(BIGINT_COEF_T);

   for(;;) {
      printf("a ? ");
      if (scanf("%d", &a) < 0) break;
      printf("b ? ");
      if (scanf("%d", &b) < 0) break;

      fmtle(a, &la, &na);
      fmtle(b, &lb, &nb);

      c = d = 0;
      bigint_divcc(pc, nc, pa, na, pb, nb, pd, nd);
      c = (int)le32toh(lc);
      d = (int)le32toh(ld);
      printf("a / b = %d\n", c);
      printf("a %% b = %d\n", d);
      printf("\n");
   }
}

void testp(int64_t a, unsigned base)
{
   char buffer[100];
   int64_t b;
   unsigned na, nb, nd;
   uint64_t la, lb;
   BIGINT_COEF_T *pa = (BIGINT_COEF_T*)&la;
   BIGINT_COEF_T *pb = (BIGINT_COEF_T*)&lb;

   fmtle64(a, &la, &na);

   nd = bigint_to_text(buffer, (unsigned)sizeof buffer, pa, na, base);
   nb = bigint_from_text(pb, sizeof lb / sizeof(BIGINT_COEF_T), buffer, nd, base);

   b = le64toh(lb);
   if (b != a || na != nb) {
      buffer[nd] = 0;
      printf("\nerr base=%u a=%ld b=%ld na=%u nb=%u text=%s\n", base, a, b, na, nb, buffer);
      exit(1);
   }
}


void tcvtxt()
{
   for(;;) {
      for(int i=0; i < 1000; i++) {
         int64_t a = lrand48();
         unsigned b = 2;
         while(b < 36 && b <= BIGINT_MAKE_HIGH_HALF(1))
            testp(a, b++);
      }
      printf(".");
      //printf("\n\n");
      fflush(stdout);
   }
}

void tcvmxd()
{
   unsigned base, ndigi, ncoef;
   for (base = 2 ; base <= 36 ; base++) {
      for (ndigi = 1 ; ndigi <= 20 ; ndigi++)
         printf("base=%u ndigi=%u -> ncoef <= %u\n", base, ndigi, bigint_get_coef_max_count(ndigi, base));
      for (ncoef = 1 ; ncoef <= 10 ; ncoef++)
         printf("base=%u ncoef=%u -> ndigi <= %u\n", base, ncoef, bigint_get_digit_max_count(ncoef, base));
      printf("\n");
   }
}

void spec()
{
   
}

int main(int ac, char **av)
{
   spec();
   tcvmxd();
   tcvtxt();
   //tdiv();
   //randloop();
   //askloop();
}
#endif

/*
Local variables:
c-file-style: "k&r"
End:
vim: noai ts=3 sw=3 expandtab
*/

