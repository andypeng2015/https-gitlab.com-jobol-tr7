/*================= opexe 0 ====================*/
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_T0LVL)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_T1LVL)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_READ_INTERNAL)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_VALUEPRINT)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_EVAL)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_E0ARGS)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_E1ARGS)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_E2ARGS)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_APPLY)
#if USE_TRACING
   _OP_DEF(opexe_0, "tracing", 1, 1, TST_NATURAL, OP_TRACING)
#endif
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_DOMACRO)
   _KW_DEF(opexe_0, "lambda", 0, 0, 0, OP_LAMBDA)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_LAMBDA1)
   _OP_DEF(opexe_0, "make-closure", 1, 2, TST_PAIR TST_ENVIRONMENT, OP_MKCLOSURE)
   _KW_DEF(opexe_0, "quote", 0, 0, 0, OP_QUOTE)
   _KW_DEF(opexe_0, "define", 0, 0, 0, OP_DEF0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_DEF1)
   _OP_DEF(opexe_0, "defined?", 1, 2, TST_SYMBOL TST_ENVIRONMENT, OP_DEFP)
   _KW_DEF(opexe_0, "begin", 0, 0, 0, OP_BEGIN)
   _KW_DEF(opexe_0, "if", 0, 0, 0, OP_IF0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_IF1)
   _KW_DEF(opexe_0, "when", 0, 0, 0, OP_WHEN0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_WHEN1)
   _KW_DEF(opexe_0, "unless", 0, 0, 0, OP_UNLESS0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_UNLESS1)
   _KW_DEF(opexe_0, "set!", 0, 0, 0, OP_SET0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_SET1)
   _KW_DEF(opexe_0, "let", 0, 0, 0, OP_LET0)
   _KW_DEF(opexe_0, "letrec", 0, 0, 0, OP_LET0REC)
   _KW_DEF(opexe_0, "let-values", 0, 0, 0, OP_LET0VAL)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_LET1)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_LET2)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_LET3)
   _KW_DEF(opexe_0, "let*", 0, 0, 0, OP_LET0AST)
   _KW_DEF(opexe_0, "letrec*", 0, 0, 0, OP_LET0ASTREC)
   _KW_DEF(opexe_0, "let*-values", 0, 0, 0, OP_LET0ASTVAL)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_LET1AST)
   _KW_DEF(opexe_0, "cond", 0, 0, 0, OP_COND0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_COND1)
   _KW_DEF(opexe_0, "and", 0, 0, 0, OP_AND0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_AND1)
   _KW_DEF(opexe_0, "or", 0, 0, 0, OP_OR0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_OR1)
   _KW_DEF(opexe_0, "cons-stream", 0, 0, 0, OP_C0STREAM)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_C1STREAM)
   _KW_DEF(opexe_0, "macro", 0, 0, 0, OP_MACRO0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_MACRO1)
   _KW_DEF(opexe_0, "define-syntax", 0, 0, 0, OP_DEF0SYN)
   _KW_DEF(opexe_0, "let-syntax", 0, 0, 0, OP_LET0SYN)
   _KW_DEF(opexe_0, "letrec-syntax", 0, 0, 0, OP_LET0SYNREC)
   _KW_DEF(opexe_0, "case", 0, 0, 0, OP_CASE0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_CASE1)
   _OP_DEF(opexe_0, "eval", 1, 2, TST_ANY TST_ENVIRONMENT, OP_PEVAL)
   _KW_DEF(opexe_0, "define-record-type", 0, 0, 0, OP_TYPDEF)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_TYPCON)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_TYPP)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_TYPACC)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_TYPMOD)
   _OP_DEF(opexe_0, "make-parameter", 1, 2, TST_ANY, OP_MKPARAM)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_MKPARAMCVT)
   _KW_DEF(opexe_0, "parameterize", 1, INF_ARG, TST_LIST TST_ANY, OP_PARAM0)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_PARAM1)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_PARAM2)
   _OP_DEF(opexe_0, 0, 0, 0, 0, OP_PARAMCVT)
   _OP_DEF(opexe_0, "include", 1, INF_ARG, TST_STRING, OP_INCLUDE)
   _OP_DEF(opexe_0, "include-ci", 1, INF_ARG, TST_STRING, OP_INCLUDE_CI)

/*================= opexe equivalence ====================*/
   _OP_DEF(opexe_eq, "eq?", 2, 2, TST_ANY, OP_EQ)
   _OP_DEF(opexe_eq, "eqv?", 2, 2, TST_ANY, OP_EQV)
   _OP_DEF(opexe_eq, "equal?", 2, 2, TST_ANY, OP_EQUAL)

/*================= opexe number ====================*/
   _OP_DEF(opexe_number, "number?", 1, 1, TST_ANY, OP_NUMBERP)
   _OP_DEF(opexe_number, "complex?", 1, 1, TST_ANY, OP_COMPLEXP)
   _OP_DEF(opexe_number, "real?", 1, 1, TST_ANY, OP_REALP)
   _OP_DEF(opexe_number, "rational?", 1, 1, TST_ANY, OP_RATIONALP)
   _OP_DEF(opexe_number, "integer?", 1, 1, TST_ANY, OP_INTEGERP)

   _OP_DEF(opexe_number, "exact?", 1, 1, TST_NUMBER, OP_EXACTP)
   _OP_DEF(opexe_number, "inexact?", 1, 1, TST_NUMBER, OP_INEXACTP)
   _OP_DEF(opexe_number, "exact-integer?", 1, 1, TST_NUMBER, OP_EXACTINTP)

   _OP_DEF(opexe_number, "finite?", 1, 1, TST_NUMBER, OP_FINITEP)
   _OP_DEF(opexe_number, "infinite?", 1, 1, TST_NUMBER, OP_INFINITEP)
   _OP_DEF(opexe_number, "nan?", 1, 1, TST_NUMBER, OP_NANP)

   _OP_DEF(opexe_number, "zero?", 1, 1, TST_NUMBER, OP_ZEROP)
   _OP_DEF(opexe_number, "positive?", 1, 1, TST_NUMBER, OP_POSITIVEP)
   _OP_DEF(opexe_number, "negative?", 1, 1, TST_NUMBER, OP_NEGATIVEP)
   _OP_DEF(opexe_number, "odd?", 1, 1, TST_INTEGER, OP_ODDP)
   _OP_DEF(opexe_number, "even?", 1, 1, TST_INTEGER, OP_EVENP)

   _OP_DEF(opexe_number, "=", 2, INF_ARG, TST_NUMBER, OP_NUMEQ)
   _OP_DEF(opexe_number, "<", 2, INF_ARG, TST_NUMBER, OP_LESS)
   _OP_DEF(opexe_number, ">", 2, INF_ARG, TST_NUMBER, OP_GRE)
   _OP_DEF(opexe_number, "<=", 2, INF_ARG, TST_NUMBER, OP_LEQ)
   _OP_DEF(opexe_number, ">=", 2, INF_ARG, TST_NUMBER, OP_GEQ)

   _OP_DEF(opexe_number, "max", 1, INF_ARG, TST_NUMBER, OP_MAX)
   _OP_DEF(opexe_number, "min", 1, INF_ARG, TST_NUMBER, OP_MIN)

   _OP_DEF(opexe_number, "+", 0, INF_ARG, TST_NUMBER, OP_ADD)
   _OP_DEF(opexe_number, "*", 0, INF_ARG, TST_NUMBER, OP_MUL)
   _OP_DEF(opexe_number, "-", 1, INF_ARG, TST_NUMBER, OP_SUB)
   _OP_DEF(opexe_number, "/", 1, INF_ARG, TST_NUMBER, OP_DIV)

   _OP_DEF(opexe_number, "abs", 1, 1, TST_NUMBER, OP_ABS)

//   _OP_DEF(opexe_number, "floor/", 1, INF_ARG, TST_NUMBER, OP_FLOOR_DIV)
//   _OP_DEF(opexe_number, "floor-quotient", 1, INF_ARG, TST_INTEGER, OP_FLOOR_QUO)
//   _OP_DEF(opexe_number, "floor-remainder", 2, 2, TST_INTEGER, OP_FLOOR_REM)
//   _OP_DEF(opexe_number, "truncate/", 1, INF_ARG, TST_NUMBER, OP_TRUNC_DIV)
//   _OP_DEF(opexe_number, "truncate-quotient", 1, INF_ARG, TST_INTEGER, OP_TRUNC_QUO)
//   _OP_DEF(opexe_number, "truncate-remainder", 2, 2, TST_INTEGER, OP_TRUNC_REM)

   _OP_DEF(opexe_number, "quotient", 1, INF_ARG, TST_INTEGER, OP_INTDIV)
   _OP_DEF(opexe_number, "remainder", 2, 2, TST_INTEGER, OP_REM)
   _OP_DEF(opexe_number, "modulo", 2, 2, TST_INTEGER, OP_MOD)

//   _OP_DEF(opexe_number, "gcd", 1, INF_ARG, TST_INTEGER, OP_GCD)
//   _OP_DEF(opexe_number, "lcm", 1, INF_ARG, TST_INTEGER, OP_LCM)

//   _OP_DEF(opexe_number, "numerator", 1, 1, TST_NUMBER, OP_NUMERATOR)
//   _OP_DEF(opexe_number, "denominator", 1, 1, TST_NUMBER, OP_DENOMINATOR)

#if USE_MATH
   _OP_DEF(opexe_number, "floor", 1, 1, TST_NUMBER, OP_FLOOR)
   _OP_DEF(opexe_number, "truncate", 1, 1, TST_NUMBER, OP_TRUNCATE)
   _OP_DEF(opexe_number, "ceiling", 1, 1, TST_NUMBER, OP_CEILING)
   _OP_DEF(opexe_number, "round", 1, 1, TST_NUMBER, OP_ROUND)
#endif

//   _OP_DEF(opexe_number, "rationalize", 2, 2, TST_NUMBER, OP_RATIONALIZE)

   _OP_DEF(opexe_number, "square", 1, 1, TST_NUMBER, OP_SQUARE)

//   _OP_DEF(opexe_number, "exact-integer-sqrt", 1, 1, TST_NUMBER, OP_EXACT_SQRT)

#if USE_MATH
   _OP_DEF(opexe_number, "expt", 2, 2, TST_NUMBER, OP_EXPT)

   _OP_DEF(opexe_number, "exact", 1, 1, TST_NUMBER, OP_INEX2EX)
   _OP_DEF(opexe_number, "inexact", 1, 1, TST_NUMBER, OP_EX2INEX)
#endif

//   _OP_DEF(opexe_number, "number->string", 1, 2, TST_NUMBER TST_INTEGER, OP_NUM2STR)
//   _OP_DEF(opexe_number, "string->number", 1, 2, TST_STRING TST_INTEGER, OP_STR2NUM)

   /* inexact library */
#if USE_MATH
   _OP_DEF(opexe_number, "exp", 1, 1, TST_NUMBER, OP_EXP)
   _OP_DEF(opexe_number, "log", 1, 1, TST_NUMBER, OP_LOG) // 1, 2!!
   _OP_DEF(opexe_number, "sin", 1, 1, TST_NUMBER, OP_SIN)
   _OP_DEF(opexe_number, "cos", 1, 1, TST_NUMBER, OP_COS)
   _OP_DEF(opexe_number, "tan", 1, 1, TST_NUMBER, OP_TAN)
   _OP_DEF(opexe_number, "asin", 1, 1, TST_NUMBER, OP_ASIN)
   _OP_DEF(opexe_number, "acos", 1, 1, TST_NUMBER, OP_ACOS)
   _OP_DEF(opexe_number, "atan", 1, 2, TST_NUMBER, OP_ATAN)

   _OP_DEF(opexe_number, "sqrt", 1, 1, TST_NUMBER, OP_SQRT)
#endif

   /* complex library */
//   _OP_DEF(opexe_number, "make-rectangular", 2, 2, TST_NUMBER, OP_CPLX_MKREC)
//   _OP_DEF(opexe_number, "make-polar", 2, 2, TST_NUMBER, OP_CPLX_MKPOL)
//   _OP_DEF(opexe_number, "real-part", 1, 1, TST_NUMBER, OP_CPLX_REAL)
//   _OP_DEF(opexe_number, "imag-part", 1, 1, TST_NUMBER, OP_CPLX_IMAG)
//   _OP_DEF(opexe_number, "magnitude", 1, 1, TST_NUMBER, OP_CPLX_MAGN)
//   _OP_DEF(opexe_number, "angle", 1, 1, TST_NUMBER, OP_CPLX_ANGLE)

/*================= opexe boolean ====================*/
   _OP_DEF(opexe_boolean, "boolean?", 1, 1, TST_NONE, OP_BOOLP)
   _OP_DEF(opexe_boolean, "not", 1, 1, TST_NONE, OP_NOT)
   _OP_DEF(opexe_boolean, "boolean=?", 1, INF_ARG, TST_NONE, OP_BOOLEQP)

/*================= opexe pair and list ====================*/
   _OP_DEF(opexe_pair_list, "pair?", 1, 1, TST_ANY, OP_PAIRP)
   _OP_DEF(opexe_pair_list, "cons", 2, 2, TST_NONE, OP_CONS)
   _OP_DEF(opexe_pair_list, "car", 1, 1, TST_PAIR, OP_CAR)
   _OP_DEF(opexe_pair_list, "cdr", 1, 1, TST_PAIR, OP_CDR)
   _OP_DEF(opexe_pair_list, "set-car!", 2, 2, TST_PAIR TST_ANY, OP_SETCAR)
   _OP_DEF(opexe_pair_list, "set-cdr!", 2, 2, TST_PAIR TST_ANY, OP_SETCDR)
   _OP_DEF(opexe_pair_list, "caar", 1, 1, TST_PAIR, OP_CAAR)
   _OP_DEF(opexe_pair_list, "cadr", 1, 1, TST_PAIR, OP_CADR)
   _OP_DEF(opexe_pair_list, "cdar", 1, 1, TST_PAIR, OP_CDAR)
   _OP_DEF(opexe_pair_list, "cddr", 1, 1, TST_PAIR, OP_CDDR)
   _OP_DEF(opexe_pair_list, "null?", 1, 1, TST_NONE, OP_NULLP)
   _OP_DEF(opexe_pair_list, "list?", 1, 1, TST_ANY, OP_LISTP)
   _OP_DEF(opexe_pair_list, "make-list", 1, 2, TST_NATURAL TST_ANY, OP_MKLIST)
   _OP_DEF(opexe_pair_list, "list", 0, INF_ARG, TST_ANY, OP_LIST)
   _OP_DEF(opexe_pair_list, "length", 1, 1, TST_LIST, OP_LIST_LENGTH)
   _OP_DEF(opexe_pair_list, "append", 0, INF_ARG, TST_NONE, OP_APPEND)
   _OP_DEF(opexe_pair_list, "reverse", 1, 1, TST_LIST, OP_REVERSE)
   _OP_DEF(opexe_pair_list, "list-tail", 2, 2, TST_LIST TST_NATURAL, OP_LISTTAIL)
   _OP_DEF(opexe_pair_list, "list-ref", 2, 2, TST_LIST TST_NATURAL, OP_LISTREF)
   _OP_DEF(opexe_pair_list, "list-set!", 3, 3, TST_LIST TST_NATURAL TST_ANY, OP_LISTSET)
   _OP_DEF(opexe_pair_list, "memq", 2, 2, TST_ANY TST_LIST, OP_MEMQ)
   _OP_DEF(opexe_pair_list, "memv", 2, 2, TST_ANY TST_LIST, OP_MEMV)
   _OP_DEF(opexe_pair_list, "member", 2, 3, TST_ANY TST_LIST TST_PROC, OP_MEMBER)
   _OP_DEF(opexe_pair_list, "assq", 2, 2, TST_ANY TST_LIST, OP_ASSQ)
   _OP_DEF(opexe_pair_list, "assv", 2, 2, TST_ANY TST_LIST, OP_ASSV)
   _OP_DEF(opexe_pair_list, "assoc", 2, 3, TST_ANY TST_LIST TST_PROC, OP_ASSOC)
   _OP_DEF(opexe_pair_list, "list-copy", 1, 1, TST_ANY, OP_LISTCOPY)

   /* cxr library */
   _OP_DEF(opexe_cxr, "caaar", 1, 1, TST_PAIR, OP_CAAAR)
   _OP_DEF(opexe_cxr, "caadr", 1, 1, TST_PAIR, OP_CAADR)
   _OP_DEF(opexe_cxr, "cadar", 1, 1, TST_PAIR, OP_CADAR)
   _OP_DEF(opexe_cxr, "caddr", 1, 1, TST_PAIR, OP_CADDR)
   _OP_DEF(opexe_cxr, "cdaar", 1, 1, TST_PAIR, OP_CDAAR)
   _OP_DEF(opexe_cxr, "cdadr", 1, 1, TST_PAIR, OP_CDADR)
   _OP_DEF(opexe_cxr, "cddar", 1, 1, TST_PAIR, OP_CDDAR)
   _OP_DEF(opexe_cxr, "cdddr", 1, 1, TST_PAIR, OP_CDDDR)
   _OP_DEF(opexe_cxr, "caaaar", 1, 1, TST_PAIR, OP_CAAAAR)
   _OP_DEF(opexe_cxr, "caaadr", 1, 1, TST_PAIR, OP_CAAADR)
   _OP_DEF(opexe_cxr, "caadar", 1, 1, TST_PAIR, OP_CAADAR)
   _OP_DEF(opexe_cxr, "caaddr", 1, 1, TST_PAIR, OP_CAADDR)
   _OP_DEF(opexe_cxr, "cadaar", 1, 1, TST_PAIR, OP_CADAAR)
   _OP_DEF(opexe_cxr, "cadadr", 1, 1, TST_PAIR, OP_CADADR)
   _OP_DEF(opexe_cxr, "caddar", 1, 1, TST_PAIR, OP_CADDAR)
   _OP_DEF(opexe_cxr, "cadddr", 1, 1, TST_PAIR, OP_CADDDR)
   _OP_DEF(opexe_cxr, "cdaaar", 1, 1, TST_PAIR, OP_CDAAAR)
   _OP_DEF(opexe_cxr, "cdaadr", 1, 1, TST_PAIR, OP_CDAADR)
   _OP_DEF(opexe_cxr, "cdadar", 1, 1, TST_PAIR, OP_CDADAR)
   _OP_DEF(opexe_cxr, "cdaddr", 1, 1, TST_PAIR, OP_CDADDR)
   _OP_DEF(opexe_cxr, "cddaar", 1, 1, TST_PAIR, OP_CDDAAR)
   _OP_DEF(opexe_cxr, "cddadr", 1, 1, TST_PAIR, OP_CDDADR)
   _OP_DEF(opexe_cxr, "cdddar", 1, 1, TST_PAIR, OP_CDDDAR)
   _OP_DEF(opexe_cxr, "cddddr", 1, 1, TST_PAIR, OP_CDDDDR)

/*================= opexe symbol ====================*/
   _OP_DEF(opexe_symbol, "symbol?", 1, 1, TST_ANY, OP_SYMBOLP)
   _OP_DEF(opexe_symbol, "symbol=?", 1, INF_ARG, TST_ANY, OP_SYMBOLEQP)
   _OP_DEF(opexe_symbol, "symbol->string", 1, 1, TST_SYMBOL, OP_SYM2STR)
   _OP_DEF(opexe_symbol, "string->symbol", 1, 1, TST_STRING, OP_STR2SYM)

/*================= opexe char ====================*/
   _OP_DEF(opexe_char, "char?", 1, 1, TST_ANY, OP_CHARP)
   _OP_DEF(opexe_char, "char=?", 2, INF_ARG, TST_CHAR, OP_CHAREQP)
   _OP_DEF(opexe_char, "char<?", 2, INF_ARG, TST_CHAR, OP_CHARLTP)
   _OP_DEF(opexe_char, "char>?", 2, INF_ARG, TST_CHAR, OP_CHARGTP)
   _OP_DEF(opexe_char, "char<=?", 2, INF_ARG, TST_CHAR, OP_CHARLEP)
   _OP_DEF(opexe_char, "char>=?", 2, INF_ARG, TST_CHAR, OP_CHARGEP)
   _OP_DEF(opexe_char, "char->integer", 1, 1, TST_CHAR, OP_CHAR2INT)
   _OP_DEF(opexe_char, "integer->char", 1, 1, TST_NATURAL, OP_INT2CHAR)

   /* char library */
   _OP_DEF(opexe_char, "char-ci=?", 2, INF_ARG, TST_CHAR, OP_CHARCIEQP)
   _OP_DEF(opexe_char, "char-ci<?", 2, INF_ARG, TST_CHAR, OP_CHARCILTP)
   _OP_DEF(opexe_char, "char-ci>?", 2, INF_ARG, TST_CHAR, OP_CHARCIGTP)
   _OP_DEF(opexe_char, "char-ci<=?", 2, INF_ARG, TST_CHAR, OP_CHARCILEP)
   _OP_DEF(opexe_char, "char-ci>=?", 2, INF_ARG, TST_CHAR, OP_CHARCIGEP)
   _OP_DEF(opexe_char, "char-alphabetic?", 1, 1, TST_CHAR, OP_CHARALPHAP)
   _OP_DEF(opexe_char, "char-numeric?", 1, 1, TST_CHAR, OP_CHARNUMP)
   _OP_DEF(opexe_char, "char-whitespace?", 1, 1, TST_CHAR, OP_CHARWHITEP)
   _OP_DEF(opexe_char, "char-upper-case?", 1, 1, TST_CHAR, OP_CHARUPPERP)
   _OP_DEF(opexe_char, "char-lower-case?", 1, 1, TST_CHAR, OP_CHARLOWERP)
   _OP_DEF(opexe_char, "digit-value", 1, 1, TST_CHAR, OP_DIGVAL)
   _OP_DEF(opexe_char, "char-upcase", 1, 1, TST_CHAR, OP_CHARUP)
   _OP_DEF(opexe_char, "char-downcase", 1, 1, TST_CHAR, OP_CHARDOWN)
   _OP_DEF(opexe_char, "char-foldcase", 1, 1, TST_CHAR, OP_CHARFOLD)

/*================= opexe string ====================*/
   _OP_DEF(opexe_string, "string?", 1, 1, TST_ANY, OP_STRINGP)
   _OP_DEF(opexe_string, "make-string", 1, 2, TST_NATURAL TST_CHAR, OP_MKSTRING)
   _OP_DEF(opexe_string, "string", 0, INF_ARG, TST_CHAR, OP_STRING)
   _OP_DEF(opexe_string, "string-length", 1, 1, TST_STRING, OP_STRLEN)
   _OP_DEF(opexe_string, "string-ref", 2, 2, TST_STRING TST_NATURAL, OP_STRREF)
   _OP_DEF(opexe_string, "string-set!", 3, 3, TST_STRING TST_NATURAL TST_CHAR, OP_STRSET)
   _OP_DEF(opexe_string, "string=?", 2, INF_ARG, TST_STRING, OP_STRING_EQP)
   _OP_DEF(opexe_string, "string<?", 2, INF_ARG, TST_STRING, OP_STRING_LTP)
   _OP_DEF(opexe_string, "string>?", 2, INF_ARG, TST_STRING, OP_STRING_GTP)
   _OP_DEF(opexe_string, "string<=?", 2, INF_ARG, TST_STRING, OP_STRING_LEP)
   _OP_DEF(opexe_string, "string>=?", 2, INF_ARG, TST_STRING, OP_STRING_GEP)
   _OP_DEF(opexe_string, "string-append", 0, INF_ARG, TST_STRING, OP_STRAPPEND)
   _OP_DEF(opexe_string, "string->list", 1, 3, TST_STRING TST_NATURAL TST_NATURAL, OP_STR2LST)
   _OP_DEF(opexe_string, "list->string", 1, 1, TST_LIST, OP_LST2STR)
   _OP_DEF(opexe_string, "substring", 3, 3, TST_STRING TST_NATURAL, OP_SUBSTR)
   _OP_DEF(opexe_string, "string-copy", 1, 3, TST_STRING TST_NATURAL, OP_STRCPY)
   _OP_DEF(opexe_string, "string-copy!", 3, 5, TST_STRING TST_NATURAL TST_STRING TST_NATURAL, OP_STRCPYSET)
   _OP_DEF(opexe_string, "string-fill!", 2, 4, TST_STRING TST_CHAR TST_NATURAL, OP_STRFILL)

   /* char library */
   _OP_DEF(opexe_string, "string-ci=?", 2, INF_ARG, TST_STRING, OP_STRINGCI_EQP)
   _OP_DEF(opexe_string, "string-ci<?", 2, INF_ARG, TST_STRING, OP_STRINGCI_LTP)
   _OP_DEF(opexe_string, "string-ci>?", 2, INF_ARG, TST_STRING, OP_STRINGCI_GTP)
   _OP_DEF(opexe_string, "string-ci<=?", 2, INF_ARG, TST_STRING, OP_STRINGCI_LEP)
   _OP_DEF(opexe_string, "string-ci>=?", 2, INF_ARG, TST_STRING, OP_STRINGCI_GEP)
   _OP_DEF(opexe_string, "string-upcase", 1, 1, TST_STRING, OP_STRUP)
   _OP_DEF(opexe_string, "string-downcase", 1, 1, TST_STRING, OP_STRDOWN)
   _OP_DEF(opexe_string, "string-foldcase", 1, 1, TST_STRING, OP_STRFOLD)

/*================= opexe vector ====================*/
   _OP_DEF(opexe_vector, "vector?", 1, 1, TST_ANY, OP_VECTORP)
   _OP_DEF(opexe_vector, "make-vector", 1, 2, TST_NATURAL TST_ANY, OP_MKVECTOR)
   _OP_DEF(opexe_vector, "vector", 0, INF_ARG, TST_NONE, OP_VECTOR)
   _OP_DEF(opexe_vector, "vector-length", 1, 1, TST_VECTOR, OP_VECLEN)
   _OP_DEF(opexe_vector, "vector-ref", 2, 2, TST_VECTOR TST_NATURAL, OP_VECREF)
   _OP_DEF(opexe_vector, "vector-set!", 3, 3, TST_VECTOR TST_NATURAL TST_ANY, OP_VECSET)
   _OP_DEF(opexe_vector, "vector->list", 1, 3, TST_VECTOR TST_NATURAL, OP_VEC2LST)
   _OP_DEF(opexe_vector, "list->vector", 1, 1, TST_LIST, OP_LST2VEC)
   _OP_DEF(opexe_vector, "vector->string", 1, 3, TST_VECTOR TST_NATURAL, OP_VEC2STR)
   _OP_DEF(opexe_vector, "string->vector", 1, 3, TST_STRING TST_NATURAL, OP_STR2VEC)
   _OP_DEF(opexe_vector, "vector-copy", 1, 3, TST_VECTOR TST_NATURAL, OP_VECCPY)
   _OP_DEF(opexe_vector, "vector-copy!", 3, 5, TST_VECTOR TST_NATURAL TST_VECTOR TST_NATURAL, OP_VECCPYSET)
   _OP_DEF(opexe_vector, "vector-append", 1, INF_ARG, TST_VECTOR, OP_VECAPPEND)
   _OP_DEF(opexe_vector, "vector-fill!", 2, 4, TST_VECTOR TST_ANY TST_NATURAL, OP_VECFILL)

/*================= opexe bytevector ====================*/
   _OP_DEF(opexe_bytevector, "bytevector?", 1, 1, TST_ANY, OP_BYTEVECP)
   _OP_DEF(opexe_bytevector, "bytevector", 0, INF_ARG, TST_NONE, OP_BYTEVECTOR)
   _OP_DEF(opexe_bytevector, "make-bytevector", 1, 2, TST_NATURAL, OP_MKBYTEVEC)
   _OP_DEF(opexe_bytevector, "bytevector-length", 1, 1, TST_BYTEVEC, OP_BYTEVECLEN)
   _OP_DEF(opexe_bytevector, "bytevector-u8-ref", 2, 2, TST_BYTEVEC TST_NATURAL, OP_BYTEVECREF)
   _OP_DEF(opexe_bytevector, "bytevector-u8-set!", 3, 3, TST_BYTEVEC TST_NATURAL, OP_BYTEVECSET)
   _OP_DEF(opexe_bytevector, "bytevector-copy", 1, 3, TST_BYTEVEC TST_NATURAL, OP_BYTEVECCOPY)
   _OP_DEF(opexe_bytevector, "bytevector-copy!", 3, 5, TST_BYTEVEC TST_NATURAL TST_BYTEVEC TST_NATURAL, OP_BYTEVECCOPYSET)
   _OP_DEF(opexe_bytevector, "bytevector-append", 1, INF_ARG, TST_BYTEVEC, OP_BYTEVECAPPEND)
//   _OP_DEF(opexe_bytevector, "bytevector-fill!", 2, 4, TST_BYTEVEC TST_ANY TST_NATURAL, OP_BYTEVECFILL) // NOT IN R7RS
   _OP_DEF(opexe_bytevector, "utf8->string", 1, 3, TST_BYTEVEC TST_NATURAL, OP_BYTEVECSTRING)
   _OP_DEF(opexe_bytevector, "string->utf8", 1, 3, TST_STRING TST_NATURAL, OP_STRINGBYTEVEC)

/*================= opexe control ====================*/
   _OP_DEF(opexe_control, "procedure?", 1, 1, TST_ANY, OP_PROCP)
   _OP_DEF(opexe_control, "apply", 1, INF_ARG, TST_NONE, OP_PAPPLY)
//   _OP_DEF(opexe_control, "map", 1, INF_ARG, TST_LIST, OP_MAP)
//   _OP_DEF(opexe_control, "string-map", 1, INF_ARG, TST_STRING, OP_STRMAP)
//   _OP_DEF(opexe_control, "vector-map", 1, INF_ARG, TST_VECTOR, OP_VECMAP)
//   _OP_DEF(opexe_control, "for-each", 1, INF_ARG, TST_LIST, OP_FOREACH)
//   _OP_DEF(opexe_control, "string-for-each", 1, INF_ARG, TST_STRING, OP_STRFOREACH)
//   _OP_DEF(opexe_control, "vector-for-each", 1, INF_ARG, TST_VECTOR, OP_VECFOREACH)
   _OP_DEF(opexe_control, "call-with-current-continuation", 1, 1, TST_NONE, OP_CONTINUATION)
   _OP_DEF(opexe_control, "values", 0, INF_ARG, TST_ANY, OP_VALUES)
   _OP_DEF(opexe_control, "call-with-values", 2, 2, TST_ANY, OP_CALLVALS0)
   _OP_DEF(opexe_control, 0, 0, 0, 0, OP_CALLVALS1)
//   _OP_DEF(opexe_control, "dynamic-wind", 3, 3, TST_VECTOR, OP_DYNWIND)

/*================= opexe exception ====================*/
//   _OP_DEF(opexe_exception, "with-exception-handler", 2, 2, TST_NONE, OP_WITH_EXC_HNDL)
   _KW_DEF(opexe_exception, "guard", 0, 0, 0, OP_GUARD) // HERITED, TODO: DROP
   _OP_DEF(opexe_exception, "raise", 1, 1, TST_NONE, OP_RAISE)
   _OP_DEF(opexe_exception, "raise-continuable", 1, 1, TST_NONE, OP_RAISECON)
   _OP_DEF(opexe_exception, 0, 0, 0, 0, OP_RERAISE)
   _OP_DEF(opexe_exception, "error", 1, INF_ARG, TST_STRING TST_ANY, OP_ERROR)
//   _OP_DEF(opexe_exception, "error-object?", 1, 1, TST_NONE, OP_ERROROBJP)
//   _OP_DEF(opexe_exception, "error-object-message", 1, 1, TST_ERROBJ, OP_ERRMSG)
//   _OP_DEF(opexe_exception, "error-object-irritants", 1, 1, TST_ERROBJ, OP_ERRIRRIT)
//   _OP_DEF(opexe_exception, "read-error?", 1, 1, TST_NONE, OP_READERRP)
//   _OP_DEF(opexe_exception, "file-error?", 1, 1, TST_NONE, OP_FILEERRP)

/*================= opexe port ====================*/
//   _OP_DEF(opexe_port, "call-with-port", 2, 2, TST_PORT TST_PROC, OP_CALLWPORT)

   _OP_DEF(opexe_port, "input-port?", 1, 1, TST_ANY, OP_INPORTP)
   _OP_DEF(opexe_port, "output-port?", 1, 1, TST_ANY, OP_OUTPORTP)
//   _OP_DEF(opexe_port, "textual-port?", 1, 1, TST_ANY, OP_TXTPORTP)
//   _OP_DEF(opexe_port, "binary-port?", 1, 1, TST_ANY, OP_BINPORTP)
   _OP_DEF(opexe_port, "port?", 1, 1, TST_ANY, OP_PORTP)

//   _OP_DEF(opexe_port, "input-port-open?", 1, 1, TST_PORT, OP_INPORTOPENP)
//   _OP_DEF(opexe_port, "output-port-open?", 1, 1, TST_PORT, OP_OUTPORTOPENP)

   _OP_DEF(opexe_port, "current-input-port", 0, 0, 0, OP_CURR_INPORT)
   _OP_DEF(opexe_port, "current-output-port", 0, 0, 0, OP_CURR_OUTPORT)
//   _OP_DEF(opexe_port, "current-error-port", 0, 0, 0, OP_CURR_ERRPORT)

//   _OP_DEF(opexe_port, "close-port", 1, 1, TST_PORT, OP_CLOSE_PORT)
   _OP_DEF(opexe_port, "close-input-port", 1, 1, TST_INPORT, OP_CLOSE_INPORT)
   _OP_DEF(opexe_port, "close-output-port", 1, 1, TST_OUTPORT, OP_CLOSE_OUTPORT)

   _OP_DEF(opexe_port, "open-input-string", 1, 1, TST_STRING, OP_OPEN_INSTRING)
   _OP_DEF(opexe_port, "open-input-output-string", 1, 1, TST_STRING, OP_OPEN_INOUTSTRING) //CHECK
   _OP_DEF(opexe_port, "open-output-string", 0, 1, TST_STRING, OP_OPEN_OUTSTRING)
   _OP_DEF(opexe_port, "get-output-string", 1, 1, TST_OUTPORT, OP_GET_OUTSTRING)

//   _OP_DEF(opexe_port, "open-input-bytevector", 1, 1, TST_STRING, OP_OPEN_INBYTEVEC)
//   _OP_DEF(opexe_port, "open-output-bytevector", 0, 1, TST_STRING, OP_OPEN_OUTBYTEVEC)
//   _OP_DEF(opexe_port, "get-output-bytevector", 1, 1, TST_OUTPORT, OP_GET_OUTBYTEVEC)

   /* file library */
//   _OP_DEF(opexe_port, "call-with-input-file", 2, 2, TST_STRING TST_PROC, OP_CALLWINFILE)
//   _OP_DEF(opexe_port, "call-with-output-file", 2, 2, TST_STRING TST_PROC, OP_CALLWOUTFILE)

//   _OP_DEF(opexe_port, "with-input-from-file", 2, 2, TST_STRING TST_PROC, OP_WITHINFILE)
//   _OP_DEF(opexe_port, "with-output-to-file", 2, 2, TST_STRING TST_PROC, OP_WITHOUTFILE)

   _OP_DEF(opexe_port, "open-input-file", 1, 1, TST_STRING, OP_OPEN_INFILE)
//   _OP_DEF(opexe_port, "open-binary-input-file", 1, 1, TST_STRING, OP_OPEN_BININFILE)
   _OP_DEF(opexe_port, "open-output-file", 1, 1, TST_STRING, OP_OPEN_OUTFILE)
//   _OP_DEF(opexe_port, "open-binary-output-file", 1, 1, TST_STRING, OP_OPEN_BINOUTFILE)
   _OP_DEF(opexe_port, "open-input-output-file", 1, 1, TST_STRING, OP_OPEN_INOUTFILE) // CHECK

/*================= opexe input ====================*/
   _OP_DEF(opexe_input, "read-char", 0, 1, TST_INPORT, OP_READ_CHAR)
   _OP_DEF(opexe_input, "peek-char", 0, 1, TST_INPORT, OP_PEEK_CHAR)
//   _OP_DEF(opexe_input, "read-line", 0, 1, TST_INPORT, OP_READ_LINE)
   _OP_DEF(opexe_input, "eof-object?", 1, 1, TST_NONE, OP_EOFOBJP)
   _OP_DEF(opexe_input, "eof-object", 0, 0, 0, OP_EOFOBJ)
   _OP_DEF(opexe_input, "char-ready?", 0, 1, TST_INPORT, OP_CHAR_READY)
//   _OP_DEF(opexe_input, "read-string", 1, 2, TST_NATURAL TST_INPORT, OP_READ_STRING)
//   _OP_DEF(opexe_input, "read-u8", 0, 1, TST_INPORT, OP_READ_BYTE)
//   _OP_DEF(opexe_input, "peek-u8", 0, 1, TST_INPORT, OP_PEEK_BYTE)
//   _OP_DEF(opexe_input, "u8-ready?", 0, 1, TST_INPORT, OP_BYTE_READY)
//   _OP_DEF(opexe_input, "read-bytevector", 1, 2, TST_NATURAL TST_INPORT, OP_READ_BYTEVEC)
//   _OP_DEF(opexe_input, "read-bytevector!", 1, 4, TST_BYTEVEC TST_INPORT TST_NATURAL, OP_READ_BYTEVEC_SET)

   /* read library */
   _OP_DEF(opexe_input, "read", 0, 1, TST_INPORT, OP_READ)

/*================= opexe output ====================*/
   _OP_DEF(opexe_output, "write-char", 1, 2, TST_CHAR TST_OUTPORT, OP_WRITE_CHAR)
   _OP_DEF(opexe_output, "newline", 0, 1, TST_OUTPORT, OP_NEWLINE)
//   _OP_DEF(opexe_output, "write-string", 1, 4, TST_STRING TST_OUTPORT TST_NATURAL, OP_WRITE_STRING)
//   _OP_DEF(opexe_output, "write-bytevector", 1, 4, TST_BYTEVEC TST_OUTPORT TST_NATURAL, OP_WRITE_BYTEVEC)
//   _OP_DEF(opexe_output, "flush-output-port", 0, 1, TST_OUTPORT, OP_FLUSH_OUTPORT)

   /* write library */
   _OP_DEF(opexe_output, "write", 1, 2, TST_ANY TST_OUTPORT, OP_WRITE)
//   _OP_DEF(opexe_output, "write-shared", 1, 2, TST_ANY TST_OUTPORT, OP_WRITE_SHARED)
//   _OP_DEF(opexe_output, "write-simple", 1, 2, TST_ANY TST_OUTPORT, OP_WRITE_SIMPLE)
   _OP_DEF(opexe_output, "display", 1, 2, TST_ANY TST_OUTPORT, OP_DISPLAY)

/*================= opexe 2 ====================*/
   _OP_DEF(opexe_2, "atom->string", 1, 2, TST_ANY TST_NATURAL, OP_ATOM2STR)
   _OP_DEF(opexe_2, "string->atom", 1, 2, TST_STRING TST_NATURAL, OP_STR2ATOM)
   _OP_DEF(opexe_2, "environment?", 1, 1, TST_ANY, OP_ENVP)

/*================= opexe lazy ====================*/
   _KW_DEF(opexe_lazy, "delay", 0, 0, 0, OP_DELAY)
   _OP_DEF(opexe_lazy, "promise?", 1, 1, TST_ANY, OP_PROMISEP)
   _OP_DEF(opexe_lazy, "force", 1, 1, TST_ANY, OP_FORCE)
   _KW_DEF(opexe_lazy, "delay-force", 1, 1, TST_ANY, OP_DELAYFORCE)
   _OP_DEF(opexe_lazy, 0, 0, 0, 0, OP_SAVE_FORCED)
   _OP_DEF(opexe_lazy, 0, 0, 0, 0, OP_FORCE_DELAYED)
   _OP_DEF(opexe_lazy, "make-promise", 1, 1, TST_ANY, OP_MKPROMISE)

/*================= opexe 4 ====================*/
   _OP_DEF(opexe_4, "list*", 1, INF_ARG, TST_NONE, OP_LIST_STAR)
   _OP_DEF(opexe_4, "quit", 0, 1, TST_NUMBER, OP_QUIT)
   _OP_DEF(opexe_4, "gc", 0, 0, 0, OP_GC)
   _OP_DEF(opexe_4, "gc-verbose", 0, 1, TST_NONE, OP_GCVERB)
   _OP_DEF(opexe_4, "new-segment", 0, 1, TST_NUMBER, OP_NEWSEGMENT)
   _OP_DEF(opexe_4, "oblist", 0, 0, 0, OP_OBLIST)
   _OP_DEF(opexe_4, "interaction-environment", 0, 0, 0, OP_INT_ENV)
   _OP_DEF(opexe_4, "current-environment", 0, 0, 0, OP_CURR_ENV)

/*================= opexe 5 ====================*/
   _OP_DEF(opexe_5, "set-input-port", 1, 1, TST_INPORT, OP_SET_INPORT)
   _OP_DEF(opexe_5, "set-output-port", 1, 1, TST_OUTPORT, OP_SET_OUTPORT)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDSEXPR)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDLIST)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDDOT)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDQUOTE)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDQQUOTE)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDQQUOTEVEC)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDUNQUOTE)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDUQTSP)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDVEC)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDVEC_U8)
   _OP_DEF(opexe_5, 0, 0, 0, 0, OP_RDQQUOTEVEC_U8)

/*================= opexe 6 ====================*/
   _OP_DEF(opexe_6, "get-closure-code", 1, 1, TST_NONE, OP_GET_CLOSURE)
   _OP_DEF(opexe_6, "closure?", 1, 1, TST_NONE, OP_CLOSUREP)
   _OP_DEF(opexe_6, "macro?", 1, 1, TST_NONE, OP_MACROP)

/*================= opexe process-context ====================*/
   _OP_DEF(opexe_process_context, "command-line", 0, 0, 0, OP_CMDLINE)
   _OP_DEF(opexe_process_context, "exit", 0, 1, TST_NONE, OP_EXIT)
   _OP_DEF(opexe_process_context, "emergency-exit", 0, 1, TST_NONE, OP_EMERGEXIT)
   _OP_DEF(opexe_process_context, "get-environment-variable", 1, 1, TST_STRING, OP_GETENVVAR)
   _OP_DEF(opexe_process_context, "get-environment-variables", 0, 0, 0, OP_GETENVVARS)

/*================= opexe load ====================*/
   _OP_DEF(opexe_load, "load", 1, 2, TST_STRING TST_ENVIRONMENT, OP_LOAD)
#if USE_DL
   _OP_DEF(opexe_load, "load-extension", 1, 1, TST_STRING, OP_LOADEXT)
#endif

