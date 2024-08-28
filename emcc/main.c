#include <stdio.h>
#include "tr7.h"

int main() {
	tr7_engine_t tsc;
	tsc = tr7_engine_create(NULL);
	if (!tsc) {
		fprintf(stderr, "Could not initialize!\n");
		return 2;
	}
	tr7_import_lib(tsc, "scheme/base");
	tr7_import_lib(tsc, "scheme/read");
	tr7_import_lib(tsc, "scheme/write");
	tr7_import_lib(tsc, "tr7/misc");
	tr7_load_string(tsc, "(display (list \"Hello World from TR7\" (tr7-version))) (newline)"
			"(define (fib n)"
  "(if (<= n 1) n"
      "(+ (fib (- n 1))"
	       "(fib (- n 2)))))"
"(display (fib 24))"
"(newline)");
	tr7_engine_destroy(tsc);
    return 0;
}
