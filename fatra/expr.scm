(define-library (scheme expr)
  (export // % ** expr)
  (import (scheme base)(scheme write))
  (begin

(define // quotient)
(define % remainder)
(define ** expt)

(define (dbg fun a b)
  (let ((r (fun a b)))
    (for-each display (list "(" fun " " a " " b ") -> " r "\n"))
    r))

(define-syntax expr
   (syntax-rules (+)
             ((_ a aa ... + b bb ...)  (dbg + (expr a aa ...) (e- b bb ...)))
             ((_ a ...)  (e- a ...))))
(define-syntax e-
   (syntax-rules (-)
             ((_ a aa ... - b bb ...)  (dbg - (e- a aa ...) (e* b bb ...)))
             ((_ a ...)  (e* a ...))))
(define-syntax e*
   (syntax-rules (*)
             ((_ a aa ... * b bb ...)  (dbg * (e* a aa ...) (e/ b bb ...)))
             ((_ a ...)  (e/ a ...))))
(define-syntax e/
   (syntax-rules (/ // %)
             ((_ a aa ... /  b bb ...) (dbg / (e/ a aa ...) (e** b bb ...)))
             ((_ a aa ... // b bb ...) (dbg // (e/ a aa ...) (e** b bb ...)))
             ((_ a aa ... %  b bb ...) (dbg % (e/ a aa ...) (e** b bb ...)))
             ((_ a ...)  (e** a ...))))
(define-syntax e**
   (syntax-rules (**)
             ((_ a aa ... ** b bb ...)  (dbg ** (e** a aa ...) (e@ b bb ...)))
             ((_ a ...)  (e@ a ...))))
(define-syntax e@
   (syntax-rules (- +)
             ((_ + a)  (e@ a ))
             ((_ - a)  (- (e@ a)))
             ((_ (a aa ...)) (expr a aa ...))
             ((_ a) a)
             ((_ a aa aaa ...) (a aa aaa ...))))
))

(import (scheme expr))

(define-syntax disp
   (syntax-rules ()
      ((disp x ...) (for-each display (list x ...)))))

(define-syntax show
   (syntax-rules ()
      ((show x ...) (for-each display (append (list 'x " ==>> " x #\newline) ...)))))

;(expr 1 + 2)
            
(define (f c) (+ c 8))

; (include "fatra/expr.scm")
;(for-each (lambda (x) (display x)(newline))
;   (list
(show
      (expr - 5)
      (expr 5)
      (expr 5 + 5)
      (expr 5 + 5 - 5)
      (expr 10 - 5 - 2)
      (expr 5 * 5)
      (expr 5 * 5 + 5)
      (expr 5 * (5 + 5))
      (expr 5 * 5 / 4)
      (expr 5 * 5 // 4)
      (expr 5 * 5 % 3)
      (expr 5 * (5 % 3))
      (expr (5 * 5) % 3)
      (expr 5 ** 5)
      (expr 5 + (f 4))
)
;))

(let ((c1    1)
      (c2    2)
      (c3    3)
      (c4    4)
      (c5    5)
      (c6    6)
      (c7    7)
      (c8    8)
      (c9    9))
      (expr c2 ** c8))
