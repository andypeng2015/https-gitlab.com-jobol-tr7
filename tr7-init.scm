;    Initialization file for tr7 0.01
(tr7-gc-verbose #t)
;(tr7-tracing 0)

;;=============================== old for tr7 ============================================

;;;;; I/O

(define (input-output-port? p)
     (and (input-port? p) (output-port? p)))

(tr7-gc-verbose #f)

