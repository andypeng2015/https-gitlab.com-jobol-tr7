;;; SRFI-1 list-processing library                        -*- Scheme -*-
;;;
;;; Copyright (c) 1998, 1999 by Olin Shivers. You may do as you please with
;;; this code as long as you do not remove this copyright notice or
;;; hold me liable for its use. Please send bug reports to shivers@ai.mit.edu.
;;;     -Olin
;;; Version modified for r7rs by José Bollo, 2021
;;; Version modified for TR7 by José Bollo, 2024

(import (scheme base) (scheme cxr))

;;; adaptation to TR7
(cond-expand
  ((library (tr7 extra))
    (import (tr7 extra))

      (define (dotted-list? x)
        (< (length* x) -1))

      (define (circular-list? x)
        (= (length* x) -1))

      (define (length+ x)
        (let ((len (length* x)))
          (cond
            ((>= len 0) len)
            ((= len -1) #f)
            (else (error "length+, dotted list" x)))))
  )
  (else

    (define (dotted-list? x)
      (let lp ((x x) (lag x))
        (if (pair? x)
            (let ((x (cdr x)))
              (if (pair? x)
                  (let ((x   (cdr x))
                        (lag (cdr lag)))
                    (and (not (eq? x lag)) (lp x lag)))
                  (not (null? x))))
            (not (null? x)))))

    (define (circular-list? x)
      (let lp ((x x) (lag x))
        (and (pair? x)
             (let ((x (cdr x)))
               (and (pair? x)
                    (let ((x   (cdr x))
                          (lag (cdr lag)))
                      (or (eq? x lag) (lp x lag))))))))

    (define (length+ x)                ; Returns #f if X is circular.
      (let lp ((x x) (lag x) (len 0))
        (if (pair? x)
            (let ((x (cdr x))
                  (len (+ len 1)))
              (if (pair? x)
                  (let ((x   (cdr x))
                        (lag (cdr lag))
                        (len (+ len 1)))
                    (and (not (eq? x lag)) (lp x lag len)))
                  len))
            len)))

    (define (car+cdr pair) (values (car pair) (cdr pair)))

    (define (cons* first . rest)
      (let lp ((x first) (rest rest))
        (if (pair? rest)
            (cons x (lp (car rest) (cdr rest)))
            x)))

    (define (append-reverse! rev-head tail)
      (let lp ((rev-head rev-head) (tail tail))
        (if (null-list? rev-head) tail
            (let ((next-rev (cdr rev-head)))
              (set-cdr! rev-head tail)
              (lp next-rev rev-head)))))

    (define (append-reverse rev-head tail)
      (let lp ((rev-head rev-head) (tail tail))
        (if (null-list? rev-head) tail
            (lp (cdr rev-head) (cons (car rev-head) tail)))))

    (define (check-types . x) #t)
  ))

;;; CAUTION types are not checked
(check-types #f)

(define (check-arg pred val caller)
  (let lp ((val val))
    (if (pred val)
      val
      (lp (error "Bad argument" val pred caller)))))

(define (:optional val def)
  (if (pair? val)
    (car val)
    def))

(define (natural? n)
  (and (integer? n) (>= n 0)))

;;; Constructors

(define (xcons d a) (cons a d)) 

(define (tree-copy x)
  (let lp ((x x))
    (if (not (pair? x)) x
        (cons (lp (car x)) (lp (cdr x))))))

(define (list-tabulate len proc)
  (check-arg natural? len list-tabulate)
  (check-arg procedure? proc list-tabulate)
  (do ((i   (- len 1) (- i 1))
       (ans  '()      (cons (proc i) ans)))
      ((< i 0) ans)))

(define (iota count . maybe-start+step)
  (check-arg natural? count iota)
  (if (zero? count)
    '()
    (let-values
        (((start step)
           (if (null? maybe-start+step)
              (values 0 1)
              (if (null? (cdr maybe-start+step))
                (values (car maybe-start+step) 1)
                (values (car maybe-start+step) (cadr maybe-start+step))))))
      (check-arg number? start iota)
      (check-arg number? step iota)
      (do ((n  (- count 1)      (- n 1))
           (v  (+ start step)   (+ v step))
           (r  (cons start '()) (cons v r)))
        ((zero? n) (append-reverse! r '()))))))

(define (%last-pair lis)
  (do ((cur  lis       nxt)
       (nxt  (cdr lis) (cdr nxt)))
    ((not (pair? nxt)) cur)))

(define (circular-list val1 . vals)
  (let ((ans (cons val1 vals)))
    (set-cdr! (%last-pair ans) ans)
    ans))

(define (zip list1 . more-lists)
  (apply map list list1 more-lists))

;;; predicates

(define proper-list? list?)

(define (not-pair? x) (not (pair? x)))

(define (null-list? l)
  (cond ((pair? l) #f)
        ((null? l) #t)
        (else (error "null-list?: argument out of domain" l))))

(define (list= = . lists)
  (or (null? lists)
      (let lp1 ((list-a (car lists)) (others (cdr lists)))
        (or (null? others)
            (let ((list-b (car others))
                  (others (cdr others)))
              (if (eq? list-a list-b)
                  (lp1 list-b others)
                  (let lp2 ((pair-a list-a) (pair-b list-b))
                    (cond
                       ((and (null? pair-a) (null? pair-b))
                          (lp1 list-b others))
                       ((and (pair? pair-a) (pair? pair-b))
                          (and (= (car pair-a) (car pair-b))
                               (lp2 (cdr pair-a) (cdr pair-b))))
                       (else
                          (error "list=, out of domain"
                              (if (or (null? pair-a) (pair? pair-a)) list-b list-a)))))))))))

;;; Selectors

(check-types #t)
(define first  car)
(define second cadr)
(define third  caddr)
(define fourth cadddr)
(define (fifth   x) (car    (cddddr x)))
(define (sixth   x) (cadr   (cddddr x)))
(define (seventh x) (caddr  (cddddr x)))
(define (eighth  x) (cadddr (cddddr x)))
(define (ninth   x) (car  (cddddr (cddddr x))))
(define (tenth   x) (cadr (cddddr (cddddr x))))
(check-types #f)

;;; take & drop

(define (take lis k)
  (check-arg natural? k take)
  (list-copy* lis 0 k))

(define drop list-tail)

(define (%take! lis k)
  (if (zero? k)
    '()
    (begin
      (set-cdr! (list-tail lis (- k 1)) '())
      lis)))

(define (take! lis k)
  (check-arg natural? k take!)
  (%take! lis k))

(define (%prelen lis k)
  (let ((len (length* lis)))
     (if (>= len k)
        (- len k)
        (let ((cnt (- -2 len k)))
           (if (>= cnt 0)
              cnt
              (error (if (= len -1) "circular list" "list too short") lis k))))))

(define (take-right lis k)
  (check-arg natural? k take-right)
  (let ((cnt (%prelen lis k)))
     (list-tail lis cnt)))

(define (drop-right lis k)
  (check-arg natural? k drop-right)
  (let ((cnt (%prelen lis k)))
     (list-copy* lis 0 cnt)))

(define (drop-right! lis k)
  (check-arg natural? k drop-right)
  (let ((cnt (%prelen lis k)))
      (%take! lis cnt)))

(define (split-at lis k)
  (check-arg natural? k split-at)
  (do ((cp '()  (cons (car it) cp))
       (it lis  (cdr it))
       (n  k    (- n 1)))
     ((zero? n) (values (append-reverse! cp '()) it))
     (unless (pair? it)
        (error "split-at, bad list" lis k))))

(define (split-at! lis k)
  (check-arg natural? k split-at!)
  (if (zero? k)
      (values '() lis)
      (let* ((prev (list-tail lis (- k 1)))
             (suffix (cdr prev)))
        (set-cdr! prev '())
        (values lis suffix))))

(define (last lis)
  (car (last-pair lis)))

(define (last-pair lis)
  (check-arg pair? lis last-pair)
  (%last-pair lis))

;;; Unzippers -- 1 through 5
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

(check-types #t)

(define (unzip1 lis) (map car lis))

(check-types #f)

(define (unzip2 lis)
    (if (pair? lis)
       (let*-values (((it nxt) (car+cdr lis))
                     ((e1 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e2 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((_)      (or it (error "unzip2, bad item" (car lis))))
                     ((a b)    (unzip2 nxt)))
          (values (cons e1 a) (cons e2 b)))
       (if (null? lis)
          (values '() '())
          (error "unzip2, bad list" lis))))

(define (unzip3 lis)
    (if (pair? lis)
       (let*-values (((it nxt) (car+cdr lis))
                     ((e1 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e2 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e3 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((_)      (or it (error "unzip3, bad item" (car lis))))
                     ((a b c)  (unzip3 nxt)))
          (values (cons e1 a) (cons e2 b) (cons e3 c)))
       (if (null? lis)
          (values '() '() '())
          (error "unzip3, bad list" lis))))

(define (unzip4 lis)
    (if (pair? lis)
       (let*-values (((it nxt) (car+cdr lis))
                     ((e1 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e2 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e3 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e4 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((_)      (or it (error "unzip4, bad item" (car lis))))
                     ((a b c d) (unzip4 nxt)))
          (values (cons e1 a) (cons e2 b) (cons e3 c) (cons e4 d)))
       (if (null? lis)
          (values '() '() '() '())
          (error "unzip4, bad list" lis))))

(define (unzip5 lis)
    (if (pair? lis)
       (let*-values (((it nxt) (car+cdr lis))
                     ((e1 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e2 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e3 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e4 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((e5 it)  (if (pair? it) (car+cdr it) (values #f #f)))
                     ((_)      (or it (error "unzip5, bad item" (car lis))))
                     ((a b c d e) (unzip5 nxt)))
          (values (cons e1 a) (cons e2 b) (cons e3 c) (cons e4 d) (cons e5 e)))
       (if (null? lis)
          (values '() '() '() '() '())
          (error "unzip5, bad list" lis))))

;;; append! append-reverse append-reverse! concatenate concatenate!
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

(define (append! . lists)
  (let loop ((lists lists))
     (if (null? lists)
        '()
        (let ((first (car lists))
              (rest  (loop (cdr lists))))
           (cond
              ((null? first)
                  rest)
              ((not (pair? first))
                 (error "append!, not a list" first))
              ((null? rest)
                  first)
              (else
                 (do ((last first        next)
                      (next (cdr first) (cdr next)))
                    ((null? next)
                        (begin (set-cdr! last rest)
                               first))
                    (unless (pair? next)
                       (error "append!, improper list" first)))))))))

(check-types #t)

(define (concatenate  lists) (apply append  lists))
(define (concatenate! lists) (apply append! lists))

;;; Fold/map internal utilities
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;; These little internal utilities are used by the general
;;; fold & mapper funs for the n-ary cases . It'd be nice if they got inlined.
;;; One the other hand, the n-ary cases are painfully inefficient as it is.
;;; An aggressive implementation should simply re-write these functions
;;; for raw efficiency; I have written them for as much clarity, portability,
;;; and simplicity as can be achieved.
;;;
;;; I use the dreaded call/cc to do local aborts. A good compiler could
;;; handle this with extreme efficiency. An implementation that provides
;;; a one-shot, non-persistent continuation grabber could help the compiler
;;; out by using that in place of the call/cc's in these routines.
;;;
;;; These functions have funky definitions that are precisely tuned to
;;; the needs of the fold/map procs -- for example, to minimize the number
;;; of times the argument lists need to be examined.

(define (%cars+ lists last-elt)        ; (append! (map car lists) (list last-elt))
  (let lp ((lists lists))
    (if (pair? lists) (cons (caar lists) (lp (cdr lists))) (list last-elt))))

;;; LISTS is a (not very long) non-empty list of lists.
;;; Return two lists: the cars & the cdrs of the lists.
;;; However, if any of the lists is empty, just abort and return [() ()].

(define (%cars+cdrs lists)
  (call-with-current-continuation
    (lambda (abort)
      (let lp ((lists lists))
        (if (pair? lists)
            (let-values (((list other-lists) (car+cdr lists)))
              (if (null-list? list) (abort (values '() '())) ; LIST is empty -- bail out
                  (let-values (((a d) (car+cdr list)))
                    (let-values (((cars cdrs) (lp other-lists)))
                      (values (cons a cars) (cons d cdrs))))))
            (values '() '()))))))

;;; Like %CARS+CDRS, but we pass in a final elt tacked onto the end of the
;;; cars list. What a hack.
(define (%cars+cdrs+ lists cars-final)
  (call-with-current-continuation
    (lambda (abort)
      (let lp ((lists lists))
        (if (pair? lists)
            (let-values (((list other-lists) (car+cdr lists)))
              (if (null-list? list) (abort '() '()) ; LIST is empty -- bail out
                  (let-values (((a d) (car+cdr list)))
                    (let-values (((cars cdrs) (lp other-lists)))
                      (values (cons a cars) (cons d cdrs))))))
            (values (list cars-final) '()))))))

;;; Like %CARS+CDRS, but blow up if any list is empty.
(define (%cars+cdrs/no-test lists)
  (let lp ((lists lists))
    (if (pair? lists)
        (let-values (((list other-lists) (car+cdr lists)))
          (let-values (((a d) (car+cdr list)))
            (let-values (((cars cdrs) (lp other-lists)))
              (values (cons a cars) (cons d cdrs)))))
        (values '() '()))))

(check-types #f)


;;; - when (and (every pair? lists) (every (lambda (x) (pair? (cdr x))) lists))
;;;    (values LAST (map cdr lists))
;;; - when (and (every pair? lists) (not (every (lambda (x) (pair? (cdr x))) lists)))
;;;    (values LAST #f)
;;; - otherwise
;;;    (values #f #f)
(define (%cdrs* lists)
  (if (null? lists)
    (values #f '())
    (let-values (((first nexts) (car+cdr lists)))
      (cond
        ((pair? first)
           (let*-values (((nlst n-cdrs) (%cdrs* nexts))
                         ((f-cdr)       (cdr first))
                         ((last)        (or nlst first)))
             (cond
               ((pair? f-cdr)
                 (values last (and n-cdrs (cons f-cdr n-cdrs))))
               ((null? f-cdr)
                 (values last #f))
               (else
                 (error "not a proper list" first)))))
        ((null? first)
          (values #f #f))
        (else
          (error "not a proper list" first))))))

;;; - when (and (every pair? lists) (every (lambda (x) (pair? (cdr x))) lists))
;;;    (map cdr lists)
;;; - otherwise
;;;    #f
(define (%cdrs lists)
  (if (null? lists)
    '()
    (let-values (((first nexts) (car+cdr lists)))
      (cond
        ((pair? first)
           (let ((f-cdr (cdr first)))
             (cond
              ((pair? f-cdr)
                (let ((n-cdrs (%cdrs nexts)))
                  (and n-cdrs (cons f-cdr n-cdrs))))
              ((null? f-cdr)
                #f)
              (else
                (error "not a proper list" first)))))
        ((null? first)
          #f)
        (else
          (error "not a proper list" first))))))

;;; - when (and (every pair? lists) (every (lambda (x) (pair? (cdr x))) lists))
;;;    (values (map car lists) (map cdr lists) LAST)
;;; - when (and (every pair? lists) (not (every (lambda (x) (pair? (cdr x))) lists)))
;;;    (values (map car lists) #f LAST)
;;; - otherwise
;;;    (values #f #f #f)
;;; where LAST is the last pair of the returned list of cars
(define (%cars*cdrs lists)
  (if (null? lists)
    (values '() '() #f)
    (let-values (((first nexts) (car+cdr lists)))
      (cond
        ((pair? first)
          (let-values (((nxars nxdrs lasta) (%cars*cdrs nexts)))
            (if (not nxars)
              (values #f #f #f)
              (let*-values (((f-car f-cdr) (car+cdr first))
                            ((head)        (cons f-car nxars) (or lasta))
                            ((last)        (or lasta head)))
                (cond
                  ((pair? f-cdr)
                    (values head (and nxdrs (cons f-cdr nxdrs)) last))
                  ((null? f-cdr)
                    (values head #f last))
                  (else
                    (error "not a proper list")))))))
        ((null? first)
          (values #f #f #f))
        (else
          (error "not a proper list"))))))

;;; - when (and (every pair? lists) (every (lambda (x) (pair? (cdr x))) lists))
;;;    (values (concat (map car lists) tail) (map cdr lists))
;;; - when (and (every pair? lists) (not (every (lambda (x) (pair? (cdr x))) lists)))
;;;    (values (concat (map car lists) tail) #f)
;;; - otherwise
;;;    (values #f #f)
;(define (%cars&cdrs* lists tail)
;  (let-values (((cars cdrs last) (%cars*cdrs lists)))
;    (when cars
;      (set-cdr! last tail))
;    (values cars cdrs)))
(define (%cars&cdrs* lists tail)
  (if (null? lists)
    (values tail '())
    (let-values (((first nexts) (car+cdr lists)))
      (cond
        ((pair? first)
          (let-values (((nxars nxdrs) (%cars&cdrs* nexts tail))
                       ((f-car f-cdr) (car+cdr first)))
            (cond
              ((pair? f-cdr)
                (values (and nxars (cons f-car nxars)) (and nxdrs (cons f-cdr nxdrs))))
              ((null? f-cdr)
                (values (and nxars (cons f-car nxars)) #f))
              (else
                (error "not a proper list")))))
        ((null? first)
          (values #f #f))
        (else
          (error "not a proper list"))))))


(define (%cars&cdrs+ lists final)
   (%cars&cdrs* lists (cons final '())))

(define (%cars&cdrs lists)
   (%cars&cdrs* lists '()))

;;; count
;;;;;;;;;
(define (count pred list1 . lists)
  (check-arg procedure? pred count)
  (if (pair? lists)

      ;; N-ary case
      (let lp ((lis (cons list1 lists)) (i 0))
        (let-values (((kars kdrs) (%cars&cdrs lis)))
	  (if (not kars)
	    i
	    (let ((i (if (apply pred kars) (+ i 1) i)))
	      (if (not kdrs)
		i
		(lp kdrs i))))))

      ;; Fast path
      (let lp ((lis list1) (i 0))
        (cond
	  ((pair? lis)
            (lp (cdr lis) (if (pred (car lis)) (+ i 1) i)))
	  ((null? lis)
	    i)
	  (else
            (error "not a proper list"))))))


;;; fold/unfold
;;;;;;;;;;;;;;;

(define (unfold-right p f g seed . maybe-tail)
  (check-arg procedure? p unfold-right)
  (check-arg procedure? f unfold-right)
  (check-arg procedure? g unfold-right)
  (do ((seed seed                       (g seed))
       (ans  (:optional maybe-tail '()) (cons (f seed) ans)))
    ((p seed) ans)))

(define (unfold p f g seed . maybe-tail-gen)
  (check-arg procedure? p unfold)
  (check-arg procedure? f unfold)
  (check-arg procedure? g unfold)
  (let lp ((seed seed))
    (if (p seed)
      (if (null? maybe-tail-gen)
        '()
        (if (pair? (cdr maybe-tail-gen))
          (apply error "Too many arguments" unfold p f g seed maybe-tail-gen)
          (let ((tail-gen (car maybe-tail-gen)))
            (check-arg procedure? tail-gen unfold)
            (tail-gen seed))))
      (cons (f seed) (lp (g seed))))))

(define (fold kons knil lis1 . lists)
  (check-arg procedure? kons fold)
  (if (pair? lists)
      (let lp ((lists (cons lis1 lists)) (ans knil))        ; N-ary case
        (let-values (((cars+ans cdrs) (%cars&cdrs+ lists ans)))
          (if cars+ans
              (let ((ans (apply kons cars+ans)))
                (if cdrs
                  (lp cdrs ans)
                  ans))
              ans)))

      (let lp ((lis lis1) (ans knil))                        ; Fast path
        (if (pair? lis)
          (lp (cdr lis) (kons (car lis) ans))
          (if (null? lis)
            ans
            (error "fold, improper list" lis))))))

(define (fold-right kons knil lis1 . lists)
  (check-arg procedure? kons fold-right)
  (if (pair? lists)

      (let lp ((lists (cons lis1 lists)))        ; N-ary case
        (let-values (((cars cdrs last) (%cars*cdrs lists)))
          (if cars
            (let ((seed (if cdrs (lp cdrs) knil)))
              (set-cdr! last (list seed))
              (apply kons cars))
            knil)))

      (let lp ((lis lis1))                                ; Fast path
        (if (pair? lis)
          (kons (car lis) (lp (cdr lis)))
          (if (null? lis)
            knil
            (error "fold-right, improper list" lis))))))

(define (pair-fold-right f zero lis1 . lists)
  (check-arg procedure? f pair-fold-right)
  (if (pair? lists)
     (let lp ((lists (cons lis1 lists)))                ; N-ary case
        (let-values (((last cdrs) (%cdrs* lists)))
          (if (not last)
            zero
            (begin
              (set-cdr! last (if cdrs (lp cdrs) zero))
              (apply f lists)))))

     (let lp ((lis lis1))                                ; Fast path
        (if (pair? lis)
          (f lis (lp (cdr lis)))
          (if (null? lis)
            zero
            (error "pair-fold-right, improper list" lis))))))

(define (pair-fold f zero lis1 . lists)
  (check-arg procedure? f pair-fold)
  (if (pair? lists)
      (let lp ((lists (cons lis1 lists)) (ans zero))        ; N-ary case
        (let-values (((last cdrs) (%cdrs* lists)))
          (if (not last)
            ans
            (begin
              (set-cdr! last (list ans))
              (let ((ans (apply f lists)))
                (if cdrs
                  (lp cdrs ans)
                  ans))))))

      (let lp ((lis lis1) (ans zero))
        (case
          ((pair? lis)
            (let ((n-lis  (cdr lis)))    ; Grab the cdr now,
              (lp n-lis (f lis ans))))
          ((null? lis)
            ans)
          (else
            (error "pair-fold, improper list" lis))))))


;;; REDUCE and REDUCE-RIGHT only use RIDENTITY in the empty-list case.
;;; These cannot meaningfully be n-ary.

(define (reduce f ridentity lis)
  (if (pair? lis)
    (fold f (car lis) (cdr lis))
    (if (null? lis)
      ridentity
      (error "reduce, improper list" lis))))

(define (reduce-right f ridentity lis)
  (check-arg procedure? f reduce-right)
  (if (pair? lis)
    (let lp ((head (car lis)) (lis (cdr lis)))
      (if (pair? lis)
          (f head (lp (car lis) (cdr lis)))
          (if (null? lis)
            head
            (error "reduce-right, improper list" lis))))
    (if (null? lis)
      ridentity
      (error "reduce-right, improper list" lis))))

;;; Mappers: append-map append-map! pair-for-each map! filter-map map-in-order
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

(define (append-map f lis1 . lists)
  (really-append-map append-map  append  f lis1 lists))
(define (append-map! f lis1 . lists)
  (really-append-map append-map! append! f lis1 lists))

(check-types #t)

(define (really-append-map who appender f lis1 lists)
  (check-arg procedure? f who)
  (if (pair? lists)
      (let-values (((cars cdrs) (%cars+cdrs (cons lis1 lists))))
        (if (null? cars) '()
            (let lp ((cars cars) (cdrs cdrs))
              (let ((vals (apply f cars)))
                (let-values (((cars2 cdrs2) (%cars+cdrs cdrs)))
                  (if (null? cars2) vals
                      (appender vals (lp cars2 cdrs2))))))))

      ;; Fast path
      (if (null-list? lis1) '()
          (let lp ((elt (car lis1)) (rest (cdr lis1)))
            (let ((vals (f elt)))
              (if (null-list? rest) vals
                  (appender vals (lp (car rest) (cdr rest)))))))))


(define (pair-for-each proc lis1 . lists)
  (check-arg procedure? proc pair-for-each)
  (if (pair? lists)

      (let lp ((lists (cons lis1 lists)))
        (let ((tails (%cdrs lists)))
          (if (pair? tails)
              (begin (apply proc lists)
                     (lp tails)))))

      ;; Fast path.
      (let lp ((lis lis1))
        (if (not (null-list? lis))
            (let ((tail (cdr lis)))        ; Grab the cdr now,
              (proc lis)                ; in case PROC SET-CDR!s LIS.
              (lp tail))))))

;;; We stop when LIS1 runs out, not when any list runs out.
(define (map! f lis1 . lists)
  (check-arg procedure? f map!)
  (if (pair? lists)
      (let lp ((lis1 lis1) (lists lists))
        (if (not (null-list? lis1))
            (let-values (((heads tails) (%cars+cdrs/no-test lists)))
              (set-car! lis1 (apply f (car lis1) heads))
              (lp (cdr lis1) tails))))

      ;; Fast path.
      (pair-for-each (lambda (pair) (set-car! pair (f (car pair)))) lis1))
  lis1)


;;; Map F across L, and save up all the non-false results.
(define (filter-map f lis1 . lists)
  (check-arg procedure? f filter-map)
  (if (pair? lists)
      (let lp ((lists (cons lis1 lists)))
        (let-values (((cars cdrs) (%cars+cdrs lists)))
          (if (pair? cars)
              (cond ((apply f cars) => (lambda (x) (cons x (lp cdrs))))
                    (else (lp cdrs))) ; Tail call in this arm.
              '())))

      ;; Fast path.
      (let lp ((lis lis1))
        (if (null-list? lis) lis
            (let ((tail (lp (cdr lis))))
              (cond ((f (car lis)) => (lambda (x) (cons x tail)))
                    (else tail)))))))


;;; We extend MAP to handle arguments of unequal length.
(define map-in-order map)


;;; filter, remove, partition
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;; FILTER, REMOVE, PARTITION and their destructive counterparts do not
;;; disorder the elements of their argument.

;; This FILTER shares the longest tail of L that has no deleted elements.
;; If Scheme had multi-continuation calls, they could be made more efficient.

(define (filter pred lis)                        ; Sleazing with EQ? makes this
  (check-arg procedure? pred filter)                ; one faster.
  (let lp ((lis lis))
    (if (null-list? lis) lis                        ; Use NOT-PAIR? to handle dotted lists.
        (let ((head (car lis))
              (tail (cdr lis)))
          (if (pred head)
              (let ((new-tail (lp tail)))        ; Replicate the RECUR call so
                (if (eq? tail new-tail) lis
                    (cons head new-tail)))
              (lp tail))))))                        ; this one can be a tail call.


;;; This implementation of FILTER!
;;; - doesn't cons, and uses no stack;
;;; - is careful not to do redundant SET-CDR! writes, as writes to memory are
;;;   usually expensive on modern machines, and can be extremely expensive on
;;;   modern Schemes (e.g., ones that have generational GC's).
;;; It just zips down contiguous runs of in and out elts in LIS doing the
;;; minimal number of SET-CDR!s to splice the tail of one run of ins to the
;;; beginning of the next.

(define (filter! pred lis)
  (check-arg procedure? pred filter!)
  (let lp ((ans lis))
    (cond ((null-list? ans)       ans)                        ; Scan looking for
          ((not (pred (car ans))) (lp (cdr ans)))        ; first cons of result.

          ;; ANS is the eventual answer.
          ;; SCAN-IN: (CDR PREV) = LIS and (CAR PREV) satisfies PRED.
          ;;          Scan over a contiguous segment of the list that
          ;;          satisfies PRED.
          ;; SCAN-OUT: (CAR PREV) satisfies PRED. Scan over a contiguous
          ;;           segment of the list that *doesn't* satisfy PRED.
          ;;           When the segment ends, patch in a link from PREV
          ;;           to the start of the next good segment, and jump to
          ;;           SCAN-IN.
          (else (letrec ((scan-in (lambda (prev lis)
                                    (if (pair? lis)
                                        (if (pred (car lis))
                                            (scan-in lis (cdr lis))
                                            (scan-out prev (cdr lis))))))
                         (scan-out (lambda (prev lis)
                                     (let lp ((lis lis))
                                       (if (pair? lis)
                                           (if (pred (car lis))
                                               (begin (set-cdr! prev lis)
                                                      (scan-in lis (cdr lis)))
                                               (lp (cdr lis)))
                                           (set-cdr! prev lis))))))
                  (scan-in ans (cdr ans))
                  ans)))))



;;; Answers share common tail with LIS where possible;
;;; the technique is slightly subtle.

(define (partition pred lis)
  (check-arg procedure? pred partition)
  (let lp ((lis lis))
    (if (null-list? lis) (values lis lis)        ; Use NOT-PAIR? to handle dotted lists.
        (let ((elt (car lis))
              (tail (cdr lis)))
          (let-values (((in out) (lp tail)))
            (if (pred elt)
                (values (if (pair? out) (cons elt in) lis) out)
                (values in (if (pair? in) (cons elt out) lis))))))))



;;; This implementation of PARTITION!
;;; - doesn't cons, and uses no stack;
;;; - is careful not to do redundant SET-CDR! writes, as writes to memory are
;;;   usually expensive on modern machines, and can be extremely expensive on
;;;   modern Schemes (e.g., ones that have generational GC's).
;;; It just zips down contiguous runs of in and out elts in LIS doing the
;;; minimal number of SET-CDR!s to splice these runs together into the result
;;; lists.

(define (partition! pred lis)
  (check-arg procedure? pred partition!)
  (if (null-list? lis) (values lis lis)

      ;; This pair of loops zips down contiguous in & out runs of the
      ;; list, splicing the runs together. The invariants are
      ;;   SCAN-IN:  (cdr in-prev)  = LIS.
      ;;   SCAN-OUT: (cdr out-prev) = LIS.
      (letrec ((scan-in (lambda (in-prev out-prev lis)
                          (let lp ((in-prev in-prev) (lis lis))
                            (if (pair? lis)
                                (if (pred (car lis))
                                    (lp lis (cdr lis))
                                    (begin (set-cdr! out-prev lis)
                                           (scan-out in-prev lis (cdr lis))))
                                (set-cdr! out-prev lis))))) ; Done.

               (scan-out (lambda (in-prev out-prev lis)
                           (let lp ((out-prev out-prev) (lis lis))
                             (if (pair? lis)
                                 (if (pred (car lis))
                                     (begin (set-cdr! in-prev lis)
                                            (scan-in lis out-prev (cdr lis)))
                                     (lp lis (cdr lis)))
                                 (set-cdr! in-prev lis)))))) ; Done.

        ;; Crank up the scan&splice loops.
        (if (pred (car lis))
            ;; LIS begins in-list. Search for out-list's first pair.
            (let lp ((prev-l lis) (l (cdr lis)))
              (cond ((not (pair? l)) (values lis l))
                    ((pred (car l)) (lp l (cdr l)))
                    (else (scan-out prev-l l (cdr l))
                          (values lis l))))        ; Done.

            ;; LIS begins out-list. Search for in-list's first pair.
            (let lp ((prev-l lis) (l (cdr lis)))
              (cond ((not (pair? l)) (values l lis))
                    ((pred (car l))
                     (scan-in l prev-l (cdr l))
                     (values l lis))                ; Done.
                    (else (lp l (cdr l)))))))))


;;; Inline us, please.
(define (remove  pred l) (filter  (lambda (x) (not (pred x))) l))
(define (remove! pred l) (filter! (lambda (x) (not (pred x))) l))


;;; Here's the taxonomy for the DELETE/ASSOC/MEMBER functions.
;;; (I don't actually think these are the world's most important
;;; functions -- the procedural FILTER/REMOVE/FIND/FIND-TAIL variants
;;; are far more general.)
;;;
;;; Function                        Action
;;; ---------------------------------------------------------------------------
;;; remove pred lis                Delete by general predicate
;;; delete x lis [=]                Delete by element comparison
;;;
;;; find pred lis                Search by general predicate
;;; find-tail pred lis                Search by general predicate
;;; member x lis [=]                Search by element comparison
;;;
;;; assoc key lis [=]                Search alist by key comparison
;;; alist-delete key alist [=]        Alist-delete by key comparison

(define (delete x lis . maybe-=)
  (let ((= (:optional maybe-= equal?)))
    (filter (lambda (y) (not (= x y))) lis)))

(define (delete! x lis . maybe-=)
  (let ((= (:optional maybe-= equal?)))
    (filter! (lambda (y) (not (= x y))) lis)))

;; Extended from R4RS to take an optional comparison argument.
;(define (member x lis . maybe-=)
;  (let ((= (:optional maybe-= equal?)))
;    (find-tail (lambda (y) (= x y)) lis)))

;;; R4RS, hence we don't bother to define.
;;; The MEMBER and then FIND-TAIL call should definitely
;;; be inlined for MEMQ & MEMV.
;(define (memq    x lis) (member x lis eq?))
;(define (memv    x lis) (member x lis eqv?))


;;; right-duplicate deletion
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;; delete-duplicates delete-duplicates!
;;;
;;; Beware -- these are N^2 algorithms. To efficiently remove duplicates
;;; in long lists, sort the list to bring duplicates together, then use a
;;; linear-time algorithm to kill the dups. Or use an algorithm based on
;;; element-marking. The former gives you O(n lg n), the latter is linear.

(define (delete-duplicates lis . maybe-=)
  (let ((elt= (:optional maybe-= equal?)))
    (check-arg procedure? elt= delete-duplicates)
    (let lp ((lis lis))
      (if (null-list? lis) lis
          (let* ((x (car lis))
                 (tail (cdr lis))
                 (new-tail (lp (delete x tail elt=))))
            (if (eq? tail new-tail) lis (cons x new-tail)))))))

(define (delete-duplicates! lis . maybe-=)
  (let ((elt= (:optional maybe-= equal?)))
    (check-arg procedure? elt= delete-duplicates!)
    (let lp ((lis lis))
      (if (null-list? lis) lis
          (let* ((x (car lis))
                 (tail (cdr lis))
                 (new-tail (lp (delete! x tail elt=))))
            (if (eq? tail new-tail) lis (cons x new-tail)))))))


;;; alist stuff
;;;;;;;;;;;;;;;

;;; Extended from R4RS to take an optional comparison argument.
;(define (assoc x lis . maybe-=)
;  (let ((= (:optional maybe-= equal?)))
;    (find (lambda (entry) (= x (car entry))) lis)))

(define (alist-cons key datum alist) (cons (cons key datum) alist))

(define (alist-copy alist)
  (map (lambda (elt) (cons (car elt) (cdr elt)))
       alist))

(define (alist-delete key alist . maybe-=)
  (let ((= (:optional maybe-= equal?)))
    (filter (lambda (elt) (not (= key (car elt)))) alist)))

(define (alist-delete! key alist . maybe-=)
  (let ((= (:optional maybe-= equal?)))
    (filter! (lambda (elt) (not (= key (car elt)))) alist)))


;;; find find-tail take-while drop-while span break any every list-index
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

(define (find pred list)
  (cond ((find-tail pred list) => car)
        (else #f)))

(define (find-tail pred list)
  (check-arg procedure? pred find-tail)
  (let lp ((list list))
    (and (not (null-list? list))
         (if (pred (car list)) list
             (lp (cdr list))))))

(define (take-while pred lis)
  (check-arg procedure? pred take-while)
  (let lp ((lis lis))
    (if (null-list? lis) '()
        (let ((x (car lis)))
          (if (pred x)
              (cons x (lp (cdr lis)))
              '())))))

(define (drop-while pred lis)
  (check-arg procedure? pred drop-while)
  (let lp ((lis lis))
    (if (null-list? lis) '()
        (if (pred (car lis))
            (lp (cdr lis))
            lis))))

(define (take-while! pred lis)
  (check-arg procedure? pred take-while!)
  (if (or (null-list? lis) (not (pred (car lis)))) '()
      (begin (let lp ((prev lis) (rest (cdr lis)))
               (if (pair? rest)
                   (let ((x (car rest)))
                     (if (pred x) (lp rest (cdr rest))
                         (set-cdr! prev '())))))
             lis)))

(define (span pred lis)
  (check-arg procedure? pred span)
  (let lp ((lis lis))
    (if (null-list? lis) (values '() '())
        (let ((x (car lis)))
          (if (pred x)
              (let-values (((prefix suffix) (lp (cdr lis))))
                (values (cons x prefix) suffix))
              (values '() lis))))))

(define (span! pred lis)
  (check-arg procedure? pred span!)
  (if (or (null-list? lis) (not (pred (car lis)))) (values '() lis)
      (let ((suffix (let lp ((prev lis) (rest (cdr lis)))
                      (if (null-list? rest) rest
                          (let ((x (car rest)))
                            (if (pred x) (lp rest (cdr rest))
                                (begin (set-cdr! prev '())
                                       rest)))))))
        (values lis suffix))))


(define (break  pred lis) (span  (lambda (x) (not (pred x))) lis))
(define (break! pred lis) (span! (lambda (x) (not (pred x))) lis))

(define (any pred lis1 . lists)
  (check-arg procedure? pred any)
  (if (pair? lists)

      ;; N-ary case
      (let-values (((heads tails) (%cars+cdrs (cons lis1 lists))))
        (and (pair? heads)
             (let lp ((heads heads) (tails tails))
               (let-values (((next-heads next-tails) (%cars+cdrs tails)))
                 (if (pair? next-heads)
                     (or (apply pred heads) (lp next-heads next-tails))
                     (apply pred heads)))))) ; Last PRED app is tail call.

      ;; Fast path
      (and (not (null-list? lis1))
           (let lp ((head (car lis1)) (tail (cdr lis1)))
             (if (null-list? tail)
                 (pred head)                ; Last PRED app is tail call.
                 (or (pred head) (lp (car tail) (cdr tail))))))))


(define (every pred lis1 . lists)
  (check-arg procedure? pred every)
  (if (pair? lists)

      ;; N-ary case
      (let-values (((heads tails) (%cars+cdrs (cons lis1 lists))))
        (or (not (pair? heads))
            (let lp ((heads heads) (tails tails))
              (let-values (((next-heads next-tails) (%cars+cdrs tails)))
                (if (pair? next-heads)
                    (and (apply pred heads) (lp next-heads next-tails))
                    (apply pred heads)))))) ; Last PRED app is tail call.

      ;; Fast path
      (or (null-list? lis1)
          (let lp ((head (car lis1))  (tail (cdr lis1)))
            (if (null-list? tail)
                (pred head)        ; Last PRED app is tail call.
                (and (pred head) (lp (car tail) (cdr tail))))))))

(define (list-index pred lis1 . lists)
  (check-arg procedure? pred list-index)
  (if (pair? lists)

      ;; N-ary case
      (let lp ((lists (cons lis1 lists)) (n 0))
        (let-values (((heads tails) (%cars+cdrs lists)))
          (and (pair? heads)
               (if (apply pred heads) n
                   (lp tails (+ n 1))))))

      ;; Fast path
      (let lp ((lis lis1) (n 0))
        (and (not (null-list? lis))
             (if (pred (car lis)) n (lp (cdr lis) (+ n 1)))))))

;;; Reverse
;;;;;;;;;;;

;R4RS, so not defined here.
;(define (reverse lis) (fold cons '() lis))

;(define (reverse! lis)
;  (pair-fold (lambda (pair tail) (set-cdr! pair tail) pair) '() lis))

(define (reverse! lis)
  (append-reverse! lis '()))

;;; Lists-as-sets
;;;;;;;;;;;;;;;;;

;;; This is carefully tuned code; do not modify casually.
;;; - It is careful to share storage when possible;
;;; - Side-effecting code tries not to perform redundant writes.
;;; - It tries to avoid linear-time scans in special cases where constant-time
;;;   computations can be performed.
;;; - It relies on similar properties from the other list-lib procs it calls.
;;;   For example, it uses the fact that the implementations of MEMBER and
;;;   FILTER in this source code share longest common tails between args
;;;   and results to get structure sharing in the lset procedures.

(define (%lset2<= = lis1 lis2) (every (lambda (x) (member x lis2 =)) lis1))

(define (lset<= = . lists)
  (check-arg procedure? = lset<=)
  (or (not (pair? lists)) ; 0-ary case
      (let lp ((s1 (car lists)) (rest (cdr lists)))
        (or (not (pair? rest))
            (let ((s2 (car rest))  (rest (cdr rest)))
              (and (or (eq? s2 s1)        ; Fast path
                       (%lset2<= = s1 s2)) ; Real test
                   (lp s2 rest)))))))

(define (lset= = . lists)
  (define (flip proc) (lambda (x y) (proc y x)))
  (check-arg procedure? = lset=)
  (or (not (pair? lists)) ; 0-ary case
      (let lp ((s1 (car lists)) (rest (cdr lists)))
        (or (not (pair? rest))
            (let ((s2   (car rest))
                  (rest (cdr rest)))
              (and (or (eq? s1 s2)            ; Fast path
                       (and (%lset2<= = s1 s2) ; Real test
                            (%lset2<= (flip =) s2 s1)))
                   (lp s2 rest)))))))

(define (lset-adjoin = lis . elts)
  (check-arg procedure? = lset-adjoin)
  (fold (lambda (elt ans) (if (member elt ans =) ans (cons elt ans)))
        lis elts))


(define (lset-union = . lists)
  (check-arg procedure? = lset-union)
  (reduce (lambda (lis ans)                ; Compute ANS + LIS.
            (cond ((null? lis) ans)        ; Don't copy any lists
                  ((null? ans) lis)        ; if we don't have to.
                  ((eq? lis ans) ans)
                  (else
                   (fold (lambda (elt ans) (if (any (lambda (x) (= x elt)) ans)
                                               ans
                                               (cons elt ans)))
                         ans lis))))
          '() lists))

(define (lset-union! = . lists)
  (check-arg procedure? = lset-union!)
  (reduce (lambda (lis ans)                ; Splice new elts of LIS onto the front of ANS.
            (cond ((null? lis) ans)        ; Don't copy any lists
                  ((null? ans) lis)        ; if we don't have to.
                  ((eq? lis ans) ans)
                  (else
                   (pair-fold (lambda (pair ans)
                                (let ((elt (car pair)))
                                  (if (any (lambda (x) (= x elt)) ans)
                                      ans
                                      (begin (set-cdr! pair ans) pair))))
                              ans lis))))
          '() lists))


(define (lset-intersection = lis1 . lists)
  (check-arg procedure? = lset-intersection)
  (let ((lists (delete lis1 lists eq?))) ; Throw out any LIS1 vals.
    (cond ((any null-list? lists) '())                ; Short cut
          ((null? lists)          lis1)                ; Short cut
          (else (filter (lambda (x)
                          (every (lambda (lis) (member x lis =)) lists))
                        lis1)))))

(define (lset-intersection! = lis1 . lists)
  (check-arg procedure? = lset-intersection!)
  (let ((lists (delete lis1 lists eq?))) ; Throw out any LIS1 vals.
    (cond ((any null-list? lists) '())                ; Short cut
          ((null? lists)          lis1)                ; Short cut
          (else (filter! (lambda (x)
                           (every (lambda (lis) (member x lis =)) lists))
                         lis1)))))


(define (lset-difference = lis1 . lists)
  (check-arg procedure? = lset-difference)
  (let ((lists (filter pair? lists)))        ; Throw out empty lists.
    (cond ((null? lists)     lis1)        ; Short cut
          ((memq lis1 lists) '())        ; Short cut
          (else (filter (lambda (x)
                          (every (lambda (lis) (not (member x lis =)))
                                 lists))
                        lis1)))))

(define (lset-difference! = lis1 . lists)
  (check-arg procedure? = lset-difference!)
  (let ((lists (filter pair? lists)))        ; Throw out empty lists.
    (cond ((null? lists)     lis1)        ; Short cut
          ((memq lis1 lists) '())        ; Short cut
          (else (filter! (lambda (x)
                           (every (lambda (lis) (not (member x lis =)))
                                  lists))
                         lis1)))))


(define (lset-xor = . lists)
  (check-arg procedure? = lset-xor)
  (reduce (lambda (b a)                        ; Compute A xor B:
            ;; Note that this code relies on the constant-time
            ;; short-cuts provided by LSET-DIFF+INTERSECTION,
            ;; LSET-DIFFERENCE & APPEND to provide constant-time short
            ;; cuts for the cases A = (), B = (), and A eq? B. It takes
            ;; a careful case analysis to see it, but it's carefully
            ;; built in.

            ;; Compute a-b and a^b, then compute b-(a^b) and
            ;; cons it onto the front of a-b.
            (let-values (((a-b a-int-b)   (lset-diff+intersection = a b)))
              (cond ((null? a-b)     (lset-difference = b a))
                    ((null? a-int-b) (append b a))
                    (else (fold (lambda (xb ans)
                                  (if (member xb a-int-b =) ans (cons xb ans)))
                                a-b
                                b)))))
          '() lists))


(define (lset-xor! = . lists)
  (check-arg procedure? = lset-xor!)
  (reduce (lambda (b a)                        ; Compute A xor B:
            ;; Note that this code relies on the constant-time
            ;; short-cuts provided by LSET-DIFF+INTERSECTION,
            ;; LSET-DIFFERENCE & APPEND to provide constant-time short
            ;; cuts for the cases A = (), B = (), and A eq? B. It takes
            ;; a careful case analysis to see it, but it's carefully
            ;; built in.

            ;; Compute a-b and a^b, then compute b-(a^b) and
            ;; cons it onto the front of a-b.
            (let-values (((a-b a-int-b)   (lset-diff+intersection! = a b)))
              (cond ((null? a-b)     (lset-difference! = b a))
                    ((null? a-int-b) (append! b a))
                    (else (pair-fold (lambda (b-pair ans)
                                       (if (member (car b-pair) a-int-b =) ans
                                           (begin (set-cdr! b-pair ans) b-pair)))
                                     a-b
                                     b)))))
          '() lists))


(define (lset-diff+intersection = lis1 . lists)
  (check-arg procedure? = lset-diff+intersection)
  (cond ((every null-list? lists) (values lis1 '()))        ; Short cut
        ((memq lis1 lists)        (values '() lis1))        ; Short cut
        (else (partition (lambda (elt)
                           (not (any (lambda (lis) (member elt lis =))
                                     lists)))
                         lis1))))

(define (lset-diff+intersection! = lis1 . lists)
  (check-arg procedure? = lset-diff+intersection!)
  (cond ((every null-list? lists) (values lis1 '()))        ; Short cut
        ((memq lis1 lists)        (values '() lis1))        ; Short cut
        (else (partition! (lambda (elt)
                            (not (any (lambda (lis) (member elt lis =))
                                      lists)))
                          lis1))))

(check-types #t)
