;;;; section 2.2

(define fact
   (lambda (n)
      (if (= n 0)
          1            ;Base case: return 1
          (* n (fact (- n 1))))))

;;;; section 4.1.1

(define x 28)
x

;;;; section 4.1.2

(quote a)
(quote #(a b c))
(quote (+ 1 2))

'a
'#(a b c)
'()
'(+ 1 2)
'(quote a)
''a

'145932
145932
'"abc"
"abc"
;todo;'#
;todo;#
;todo;'#(a 10)
#(a 10)
;todo;'#u8(64 65)
;todo;#u8(64 65)
'#t
#t

;;;; section 4.1.3

(+ 3 4)
((if #f + *) 3 4)

;;;; section 4.1.4

(lambda (x) (+ x x))
((lambda (x) (+ x x)) 4)

(define reverse-subtract
   (lambda (x y) (- y x)))
(reverse-subtract 7 10)

(define add4
   (let ((x 4))
      (lambda (y) (+ x y))))
(add4 6)

((lambda x x) 3 4 5 6)
((lambda (x y . z) z) 3 4 5 6)

;;;; section 4.1.5

(if (> 3 2) 'yes 'no)
(if (> 2 3) 'yes 'no)
(if (> 3 2)
   (- 3 2)
   (+ 3 2))

;;;; section 4.1.6

(define x 2)
(+ x 1)
(set! x 4)
(+ x 1)

;;;; section 4.1.7

;todo;(include "inc1.scm")
;todo;(include-ci "inc1.scm")


;;;; section 4.2.1

(cond ((> 3 2) 'greater)
      ((< 3 2) 'less))

(cond ((> 3 3) 'greater)
      ((< 3 3) 'less)
      (else 'equal))

(cond ((assv 'b '((a 1) (b 2))) => cadr)
      (else #f))

