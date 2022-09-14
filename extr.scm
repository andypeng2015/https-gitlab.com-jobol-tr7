#!./tr7i -1

(define input-files '(
; local
   tests/test-cases.scm
   tests/test-dynamic-wind.scm
   ;tests/test-import.scm
   tests/test-ref.scm
   tests/test-compile.scm
   tests/test-srfi-1.scm
; r7rs-benchmark
   /home/jobol/extra/scheme/r7rs-benchmarks/src/ack.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/divrec.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/diviter.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/fibc.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/compiler.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/bv2string.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/graphs.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/pnpoly.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/simplex.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/nucleic.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/tak.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/peval.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/cpstak.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/mbrot.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/common.scm
   ;/home/jobol/extra/scheme/r7rs-benchmarks/src/alexpander.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/earley.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/deriv.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/dynamic.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/ray.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/matrix.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/maze.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/equal.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/puzzle.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/ctak.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/paraffins.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/gcbench.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/fib.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/read1.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/fibfp.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/string.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/primes.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/scheme.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/nqueens.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/mbrotZ.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/read0.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/slatex.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/array1.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/triangl.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/mperm.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/pi.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/parsing.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/quicksort.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/fft.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/destruc.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/browse.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/lattice.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/wc.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/ntakl.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/sumfp.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/takl.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/sum1.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/cat.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/sum.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/nboyer.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/tail.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/chudnovsky.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/conform.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/mazefun.scm
   /home/jobol/extra/scheme/r7rs-benchmarks/src/sboyer.scm
))

;; used for debuging: #t or #f or a list of tags
(define debugset #t)

;; check if debug of key is allowed
(define (debug? key)
   (case debugset
      ((#f) #f)
      ((#t) #t)
      (else (assq key debugset))))

; returns the string representation of x
(define (strof x)
   (define pstr (open-output-string))
   (display x pstr)
   (get-output-string pstr))

;; returns the symbol of the instruction
;; or #f if not an instruction
;; use fact that string representation of
;; instructions looks like __NAME__
(define (instr x)
   (if (pair? x)
      #f
      (let ((s (strof x)))
         (and (> (string-length s) 2)
              (eqv? (string-ref s 0) #\_)
              (eqv? (string-ref s 1) #\_)
              (string->symbol s)))))

(define all-terms #f)

(define (process-term term)
   (if (pair? term)
      (unless (memq term all-terms)
         (set! all-terms (cons term all-terms))
         (let ((i (instr (car term))))
            (case i
               ((#f)
                  (process-term (car term))
                  (process-term (cdr term)))
               (else
                  (display "I: ")
                  (display i)
                  (newline)
                  (process-term (cdr term))))))))
 
(define (process-prog prog)
   (set! all-terms '())
   (process-term prog))

(define (process-entry entry)
   (when (debug? 'entry)
      (write-shared entry)
      (newline))
   (process-prog entry))

(define (process-file file)
   (when (debug? 'file)
      (newline)
      (newline)
      (display file)
      (newline)
      (newline))
   (call-with-input-file (symbol->string file)
      (lambda (p)
         (do ((x (read p) (read p)))
            ((eof-object? x)(close-input-port p))
            (guard (x (else #t))
               (process-entry (compile x)))))))

(for-each process-file input-files)


;; vim: noai ts=3 sw=3 expandtab
