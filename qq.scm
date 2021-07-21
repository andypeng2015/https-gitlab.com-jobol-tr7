;(tr7-gc-verbose #t)
;(tr7-tracing 0)


(define (qq def)
  (define (qq-append value cont) (lambda (x) (cont (append value x))))
  (define (qq-cons value cont) (lambda (x) (cont (cons value x))))
  (define (qq-consif item cont) (lambda (x) (cont (if (eq? x (cdr item)) item (cons (car item) x)))))
  (define (qq-outer depth item cont)
     (if (not (pair? item))
       (cont item)
       (let ((head (car item)) (tail (cdr item)))
           (cond
             ((eq? head 'quasiquote)
                (qq-outer (+ depth 1) tail (qq-consif item cont)))
             ((eq? head 'unquote)
                (if (zero? depth)
                   (cont (eval (car tail)))
                   (qq-outer (- depth 1) tail (qq-consif item cont))))
             ((eq? head 'unquote-splicing)
                (if (zero? depth)
                   (error "Unquote-splicing wasn't in a list:" item)
                   (qq-outer (- depth 1) tail (qq-consif item cont))))
             ((and (pair? head)
                   (eq? (car head) 'unquote-splicing)
                   (zero? depth))
                 (qq-outer depth tail (qq-append (eval (cadr head)) cont)))
             (#t
                 (qq-outer depth head 
                   (lambda (h)
                     (qq-outer depth (cdr item)
                       (if (eq? h (car item))
                         (qq-consif item cont)
                         (qq-cons h cont))))))
              ))))
  (qq-outer 0 (cadr def) (lambda (x) x)))

(macro (quasiquote def) (list 'quote (qq def)))

;;;; section 4.2.8

(define name 'a)
(define foo '(foo bar))
(define @baz 'baz)
(define name1 'x)
(define name2 'y)
(define a 3)

(tr7-show-result #t)
`(list ,(+ 1 2) 4)
`(list ,name ',name)
`(a ,(+ 1 2) ,@(map abs '(4 -5 6)) b)
`(( foo ,(- 10 3)) ,@(cdr '(c)) . ,(car '(cons)))
`#(10 5 ,(sqrt 4) ,@(map sqrt '(16 9)) 8)
`(list ,@foo , @baz)

`(a `(b ,(+ 1 2) ,(foo ,(+ 1 3) d) e) f)
`(a `(b ,,name1 ,',name2 d) e)

`((1 2) ,a ,4 ,'five 6)

(cons '(1 2) (cons a (cons 4 (cons 'five '(6)))))


