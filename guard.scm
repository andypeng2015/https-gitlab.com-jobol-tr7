
(define (id x) x)
(define (zz x)
   (display "<<<")
   (error "failed" x)
   (display ">>>")
   "end")

(define (test val)
   (guard (e (#t (display "!!!") (cons #f e)))
       (cons #t (val))))

(display "id: ")
(display (test (lambda () (id 5))))
(newline)

(display "zz: ")
(display (test (lambda () (tr7-tracing 0) (zz 5))))
(newline)

