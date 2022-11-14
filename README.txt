                          TR7 Version 1.00.00

     "La perfection est atteinte, non pas lorsqu'il n'y a plus rien à ajouter,
                mais lorsqu'il n'y a plus rien à retirer."
                      -- Antoine de Saint-Exupéry --

        "Perfection is achieved, not when there is nothing left to add,
               but when there is nothing left to take away."

-------------------------------------------------------------------------------

     What is TR7?
     ------------

     TR7 is a lightweight Scheme interpreter that implements the revision
     R7RS small of scheme programming language.

     It is meant to be used as an embedded scripting interpreter for
     other programs.  A lot of functionality in TR7 is included conditionally,
     to allow developers freedom in balancing features and footprint.

     This version, v1.0, is the first implementing pseudo compiling
     of the code in order to improve performance and conformity to
     standard (Scheme is normally compiled). It is also the first
     version that enforce use of import.

     Download TR7 at https://gitlab.com/jobol/tr7

     Report of issue at https://gitlab.com/jobol/tr7

     Help (very welcome) at https://gitlab.com/jobol/tr7



     Scheme Reference
     ----------------

     TR7 fully implements R7RS small (see r7rs.pdf file or
     https://small.r7rs.org/). R7RS doesn't enforce the following
     features that are currently missing:
       - immutable pairs
       - big integers: to be implemented in 1.01.
       - rationals: to be implemented in 1.01.
            Use (cond-expand ((ratios) ... for checking.
       - complexs: to be implemented in 1.01.
            Use (cond-expand ((library (scheme complex)) .... for checking

     If something seems to be missing or buggy, please use gitlab's tracker
     https://gitlab.com/jobol/tr7/-/issues.

     TR7 has a built-in implementation of SRFI-136 (see
     https://srfi.schemers.org/srfi-136/srfi-136.html).

     Some available extra features specific to TR7 are listed below.
     Note that because of the youth of TR7, these extra features may change
     in later versions.




     Content and building
     --------------------

     The main directory contains:
       - COPYING        BSD-0 license
       - Makefile       the make file
       - tr7.c          the scheme engine
       - tr7.h          header for developpers using the scheme engine
       - r7rs.pdf       R7RS small
       - README.txt     this text
       - TODO           note of what is to be done
       - srfi/          some SRFI available (see below)
       - examples/      some examples
       - tests/         some tests
       - tr7i.c         a standalone scheme REPL using the engine
       - tr7i.scm       the REPL in scheme with colors (in progress)

     Compilation is done using make. The targets are:
       - libtr7.a       static library containing the engine
       - libtr7.so.0    dynamic library containing the engine
       - tr7i           a tiny scheme interpreter using the engine

     Current SRFIs:
       - SRFI-1: lists
       - SRFI-69: basic hash tables
       - SRFI-111: boxes
       - SRFI-136: simple record inheritance (conditionnal builtin)


     Programmer's Reference
     ----------------------

     The program tr7i.c can be used as a demo of integration.

     The interpreter state is initialized with 'tr7_engine_create'.
     Custom memory allocation routines can be installed by filling
     the data of a 'tr7_config_t' structure passed to 'tr7_engine_create'.

     Files can be loaded with 'tr7_load_file'. Strings containing Scheme
     code can be loaded with 'tr7_load_string'.

     The interpreter state should be deinitialized with 'tr7_engine_destroy'

     DLLs containing foreign functions should define a function named
     'init_tr7'.  This function is called with one parameter a 'tr7_engine_t'.



     Foreign Functions
     -----------------

     The user can add foreign functions in C. For example, a function
     that squares its argument:

        tr7_t square(tr7_engine_t tsc, int nargs, tr7_t *args, void *closure)
        {
           double x = tr7_to_double(args[0]);
           return tr7_from_double(tsc, x*x);
        }

     Foreign functions can be defined as below:

        tr7_register_C_func(tsc, "square", 1, 1, TR7ARG_NUMBER, square, 0);
                                    ^      ^  ^        ^           ^    ^
         public name ---------------+      |  |        |           |    |
         minimal count of args ------------+  |        |           |    |
         maximal count of args ---------------+        |           |    |
         expected type of args ------------------------+           |    |
         address of the C function --------------------------------+    |
         closure -------------------------------------------------------+



     tr7i
     ----

     Usage: tr7i -?
     or:    tr7i [<file1> <file2> ...]
     followed by
	       -1 <file> [<arg1> <arg2> ...]
	       -c <Scheme commands> [<arg1> <arg2> ...]
     assuming that the executable is named tr7i.

     Use - in the place of a filename to denote stdin.
     The -1 flag is meant for #! usage in shell scripts. If you specify
          #! /somewhere/tr7i -1
     then tr7i will be called to process the file. For example, the
     following script echoes the Scheme list of its arguments.

	       #! /somewhere/tr7i -1
	       (display (command-line))

     The -c flag permits execution of arbitrary Scheme code.

     The following environment variables are understood by tr7i:

       TR7_PATH           path for 'load' and fallback path
       TR7_LIB_PATH       path for importing libraries
       TR7_INC_PATH       path for including files
       TR7_EXT_PATH       path for 'load-extension'
       TR7_PROMPT         string of the prompt (default is "tr7> ")



     Reader extensions
     -----------------

     When encountering an unknown character after '#', the user-specified
     procedure *sharp-hook* (if any), is called to read the expression.
     This can be used to extend the reader to handle user-defined constants
     or whatever. Currently, it should be a procedure receiving a string made
     of all the characters from the sharp (included) to the end of the line
     (excluded).


     conformity
     ----------

     TR7 implementation of R7RS small has few holes:

       - TODO...


     TR7 libraries
     -------------

     Some available extra features specific to TR7 are listed below.
     Note that because of the youth of TR7, these extra features may change
     in later versions.


     library (tr7 environment)
     -------------------------

     (environment? ANY)

        is ANY an environment?

     (defined? SYMBOL [ENV])

        is SYMBOL attached to a value in ENV (current environment by default)

     (symbols-set)

        list of known symbols

     (current-environment)

        the current environment

     (tr7-environment->list [ENV])

        list the symbols of the environment


     library (tr7 environment)
     -------------------------

     (load-extension STRING)

        loads the shared library of path STRING


     library (tr7 gc)
     ----------------

     (tr7-gc [VERBOSE])

        performs a garbage collection
        makes it verbosely if VERBOSE is given and not #f

     (tr7-gc-verbose [VERBOSE])

        if VERBOSE is given, set GC verbosity to its value
        returns the value of GC verbosity before the new setting

     (new-segment [COUNT])

        allocates COUNT segments (1 if not COUNT is given) to the memory pool


     library (tr7 trace)
     -------------------

     (tr7-tracing NUM)

        activates tracing if num is not 0

     (tr7-show-prompt [BOOL])

        without argument, return the current show-prompt status
        with an argument, set the show-prompt status and return the previous one
        when show-prompt is set to true, the is shown before reading the s-expr

     (tr7-show-eval [BOOL])

        without argument, return the current show-eval status
        with an argument, set the show-eval status and return the previous one
        when show-eval is set to true, the s-expr evaluated is shown

     (tr7-show-compile [BOOL])

        without argument, return the current show-compile status
        with an argument, set the show-compile status and return the previous one
        when show-compile is set to true, the compiled code is shown

     (tr7-show-result [BOOL])

        without argument, return the current show-result status
        with an argument, set the show-result status and return the previous one
        when show-result is set to true, the result code is shown


     library (tr7 debug)
     -------------------

     (tr7-call-stack)

        returns a representation of the current stack

     (error-object-stack ERROR)

        returns a representation of the stack when the error occured


