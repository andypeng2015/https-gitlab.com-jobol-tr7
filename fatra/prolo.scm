;
; This is a tiny PROLOG interpreter writen for R7RS
;
; As R7RS expects (not (eq? 'a 'A)) PROLOG variables are
; symbols beginning with a capital letter.
; (TODO customize variable detection and report)
;

(import (scheme base))

;------------------------------------------------------
; import 'fold' from R7RS LARGE or else define it
;------------------------------------------------------
(cond-expand
  ((library (scheme list))
     (import (only (scheme list) fold))
  )(else
     (define (fold kons knil lis)
        (if (null? lis)
           knil
           (fold kons (kons (car lis) knil) (cdr lis))))
  ))

;------------------------------------------------------
; definition of database primitives using hash-maps or a-lists
;------------------------------------------------------
(cond-expand

  ((library (srfi 69))

     ; if hash is available, use it
     (import (srfi 69))

     ; returns a new empty database object
     (define (db-new)
          (make-hash-table))

     ; adds in db the couple (rule vars) at the key (name arity)
     (define (db-add! db name arity rule vars)
       (let* ((entry (list (cons rule (or vars '()))))
              (key   (cons name arity))
              (root  (hash-table-ref/default db key #f)))
         (if root
           (begin
              (set-cdr! (cdr root) entry)
              (set-cdr! root entry))
           (let ((root (cons entry entry)))
              (hash-table-set! db key root)))))

     ; returns the list of couples (rule vars) at the key (name arity)
     (define (db-get db name arity)
        (hash-table-ref/default db (cons name arity) '()))

     ; fold the database
     (define (db-fold proc seed db)
        (hash-table-fold db
                         (lambda (key value se)
                            (fold proc se (car value)))
                         seed))

     ; iterate (proc (rule . vars)) until false
     (define (db-search-name-arity db name arity proc)
        (let loop ((lis (car (hash-table-ref/default db (cons name arity) '(().#f)))))
           (when (pair? lis)
              (proc (car lis))
              (loop (cdr lis)))))

     ; iterate (proc (rule . vars)) until false
     (define (db-search-arity db arity proc)
        (hash-table-walk
              db
              (lambda (key val)
                 (if (equal? arity (cdr key))
                     (let loop ((lis (car val)))
                        (when (pair? lis)
                           (proc (car lis))
                           (loop (cdr lis))))))))

  )(else
     ; hash is not available, use a-list

     ; returns a new empty database object
     (define (db-new)
          (cons #f '()))

     ; like (assoc (cons name arity) db) but avoid creation of temporary pair
     (define (%db-assoc db name arity)
       (let loop ((it (cdr db)))
          (if (null? it)
             #f
             (let ((head (car it)))
                (if (and (equal? name (caar head)) (equal? arity (cdar head)))
                   head
                   (loop (cdr it)))))))

     ; adds in db the couple (rule vars) at the key (name arity)
     (define (db-add! db name arity rule vars)
       (let ((head (%db-assoc db name arity))
             (pair (list (cons rule vars))))
          (if head
             (begin
                (set-cdr! (cddr head) pair)
                (set-cdr! (cdr head) pair))
             (set-cdr! db (cons (cons (cons name arity) (cons pair pair)) (cdr db))))))

     ; returns the list of couples (rule vars) at the key (name arity)
     (define (db-get db name arity)
        (let ((head (%db-assoc db name arity)))
           (and head (cadr head))))

     ; fold the database
     (define (db-fold proc seed db)
        (fold (lambda (it se) (fold proc se (cadr it)))
              seed
              (cdr db)))

     ; iterate (proc (rule . vars)) until false
     (define (db-search-name-arity db name arity proc)
        (let ((head (%db-assoc db name arity)))
           (if head
              (let loop ((lis (cadr head)))
                 (when (pair? lis)
                     (proc (car lis))
                     (loop (cdr lis)))))))

     ; iterate (proc (rule . vars)) until false
     (define (db-search-arity db arity proc)
       (let main-loop ((it (cdr db)))
          (unless (null? it)
             (let ((head (car it)))
                (if (equal? arity (cdar head))
                    (let inner-loop ((lis (cadr head)))
                      (if (null? lis)
                         (main-loop (cdr it))
                         (begin
                            (proc (car lis))
                            (inner-loop (cdr lis))))))))))

  ))

;------------------------------------------------------
; transformation of clauses for fast variable handling
;------------------------------------------------------
; variable type is use for fast check of var?
(define-record-type VARNAME
  (!varname! name)
  varname?
  (name varname))

; check if x is a variable name symbol
(define (var-symbol? x)
  (and (symbol? x)
       (let ((s (symbol->string x)))
          (and (positive? (string-length s))
               (let ((c (string-ref s 0)))
                  (char<=? #\A c #\Z))))))

; return (cons kar kdr)
(define (consif orig kar kdr)
   (if (and (eq? (car orig) kar) (eq? (cdr orig) kdr))
      orig
      (cons kar kdr)))

; transform a horn clause by replacing variables by var and collecting it in a list
(define (horn->rule+vars horn vars)
  (cond ((pair? horn)
             (let*-values (((prime  vars-prime)  (horn->rule+vars (car horn) vars))
                           ((second vars-second) (horn->rule+vars (cdr horn) vars-prime))
                           ((repl)               (consif horn prime second)))
                (values repl vars-second)))
        ((var-symbol? horn)
             (let loop ((it vars))
               (if (null? it)
                 (let ((var  (!varname! horn))) (values var (cons var vars)))
                 (if (eq? horn (varname (car it)))
                   (values (car it) vars)
                   (loop (cdr it))))))
        (else
             (values horn vars))))

(define (rule->horn rule)
  (cond ((pair? rule)
             (consif rule (rule->horn (car rule)) (rule->horn (cdr rule))))
        ((varname? rule)
             (varname rule))
        (else
             rule)))

;------------------------------------------------------
; primitives for setting clauses and facts
;------------------------------------------------------
; check if a clause is valid
(define (horn-clause? clause)
  (and (pair? clause)
       (let loop ((it clause))
         (or (null? it)
             (and (pair? it)
                (case (car it) ((! !! true false) #t) (else #f))
                (loop (cdr it)))
             (and (pair? it)
                  (pair? (car it))
                  (symbol? (caar it))
; lines commented for allowing second order logic
;                  (not (eq? (caar it) '_))
;                  (not (var-symbol? (caar it)))
                  (loop (cdr it)))))))

; add an HORN clause to the db
(define (db-add-horn! db clause)
  (unless (horn-clause? clause)
    (error "bad clause" clause))
  (let-values (((rule vars) (horn->rule+vars clause '())))
    (db-add! db (caar rule) (length (cdar rule)) rule vars)))

; add a procedure to the db
(define (db-add-proc! db name arity proc)
  (db-add! db name arity proc name))

;------------------------------------------------------
; manage vars and environment
;------------------------------------------------------
; variable type is use for fast check of var?
(define-record-type VAR
  (!var! name value)
  var?
  (name  var-name)
  (value var-get  var-set!))

; symbol of the variable
(define (vsym var)
  (varname (var-name var)))

; create the environment for the variable set
(define (make-env vars)
  (map (lambda (name)
           (let ((r (!var! name #f)))
              (var-set! r r)
              r))
       vars))

; search the variable in the environment
(define (search-env env name)
  (let loop ((it env))
      (let ((v (car it)))
         (if (eq? (var-name v) name)
            v
            (loop (cdr it))))))

; dump an item
(define (dump-item item)
   (cond
       ((list? item)              (map dump-item item))
       ((not (var? item))         item)
       ((eq? (var-get item) item) (vsym item))
       (else                      (cons (vsym item) (dump-item (var-get item))))))

; dereference the variable: last variable of the chain or its value
(define (deref var)
   (let ((val (var-get var)))
      (if (eq? val var)
        var
        (if (var? val)
           (deref val)
           val))))

; value of a term in environment
(define (value-of term env)
  (cond
    ((varname? term)
       (deref (search-env env term)))
    (else
      term)))

; call with var set to val then clear var
(define (call-with-var-set var val proc)
  (var-set! var val)
  (proc)
  (var-set! var var))

;------------------------------------------------------
; manage vars and environment
;------------------------------------------------------
; call proc when x and y are unified in the respective environments env-x and env-y
(define (unify x y env-x env-y proc)
  (let ((x (value-of x env-x))
        (y (value-of y env-y)))
    (cond
          ((eq? x y)
             (proc))
          ((or (eq? x '_) (eq? y '_))
             (proc))
          ((var? x)
             (call-with-var-set x y proc))
          ((var? y)
             (call-with-var-set y x proc))
          ((pair? x)
             (if (pair? y)
               (unify (car x) (car y) env-x env-y
                 (lambda ()
                   (unify (cdr x) (cdr y) env-x env-y proc))))))))

; call proc if cdr of term is proven in environment env
(define (prove-rest db term env ruva proc)
  (let ((rule  (car ruva)))
    (if (procedure? rule)
       (rule db term env proc)
       (let ((subenv (make-env (cdr ruva))))
          (unify (cdr term) (cdar rule) env subenv
             (lambda ()
                (prove-sequence db (cdr rule) subenv proc)))))))

; call proc if unified car of term and cdr of term is proven in environment env
(define (prove-all db term env ruva proc)
  (let* ((rule (car ruva))
         (name (if (procedure? rule)
                        (cdr ruva)
                        (caar rule))))
    (call-with-var-set
        (value-of (car term) env)
        name
        (lambda ()
           (prove-rest db term env ruva proc)))))

; call proc term is proven in environment env
(define (prove-term db term env proc)
  (case term
     ((!) (proc) (raise 'cut))
     ((!!) (raise 'cut))
     ((false) #f)
     ((true) (proc))
     (else
        (guard (x ((eq? x 'cut) x))
           (let ((name  (value-of (car term) env))
                 (arity (length (cdr term))))
             (cond
                ((eq? name '_)
                  (db-search-arity db arity (lambda (ruva)
                     (prove-rest db term env ruva proc))))
                ((var? name)
                  (db-search-arity db arity (lambda (ruva)
                     (prove-all db term env ruva proc))))
                (else
                  (db-search-name-arity db name arity (lambda (ruva)
                     (prove-rest db term env ruva proc))))))))))

; call proc when sequence seq is proven in environment env
(define (prove-sequence db seq env proc)
   (if (null? seq)
      (proc)
      (prove-term db (car seq) env (lambda ()
            (prove-sequence db (cdr seq) env proc)))))

; call (proc solution seed) with a-list of solution variables
; the returned value becomes the seed of the next call
; last seed is returned
(define (prove db question proc seed)
  (unless (horn-clause? question)
    (error "bad query" question))
  (let-values (((rule vars) (horn->rule+vars question '())))
    (let* ((env (make-env vars))
           (get (lambda (var) (cons (vsym var) (dump-item (deref var))))))
       (prove-sequence db rule env (lambda ()
                 (set! seed (proc (map get env) seed))))
       seed)))

; creates an iterator for solving the question
; iterate on solutions
(define (prove-iterator db question)

    (define (on-solution sol it-pair)
        (call/cc (lambda (cont)
             (set-cdr! it-pair cont)
             ((car it-pair) sol))))

    (define (get-next it-pair)
        (call/cc (lambda (cont)
             (set-car! it-pair cont)
             ((cdr it-pair)))))

    (define (get-first it-pair)
        (set-cdr! it-pair get-next)
        (call/cc (lambda (cont)
             (set-car! it-pair cont)
             (prove db question on-solution it-pair)
             (set-cdr! it-pair eof-object)
             (eof-object))))

    (let ((it-pair (cons eof-object get-first)))
        (lambda () ((cdr it-pair) it-pair))))

;------------------------------------------------------
; default database
;------------------------------------------------------
; implementation of (not X)
(define (impl-not db terms env proc)
  ; use guard to skip unneeded computation
  (guard (x ((eq? x 'not) x))
       (prove-sequence db (cdr terms) env
           ; when sequence is proven stop
           (lambda () (raise 'not)))
       (proc)))

; implementation of (add A B R)
(define (impl-add db terms env proc)
  (let-values (((a b r) (apply values (map (lambda (x) (value-of x env)) (cdr terms)))))
    (cond
      ((and (var? a) (number? b) (number? r))
         (call-with-var-set a (- r b) proc))
      ((and (number? a) (var? b) (number? r))
         (call-with-var-set b (- r a) proc))
      ((and (number? a) (number? b) (var? r))
         (call-with-var-set r (+ a b) proc))
      ((and (number? a) (number? b) (number? r) (= r (+ a b)))
         (proc)))))

; implementation of (mul A B R)
(define (impl-mul db terms env proc)
  (let-values (((a b r) (apply values (map (lambda (x) (value-of x env)) (cdr terms)))))
    (cond
      ((and (var? a) (number? b) (number? r) (not (zero? b)))
         (call-with-var-set a (/ r b) proc))
      ((and (number? a) (var? b) (number? r) (not (zero? a)))
         (call-with-var-set b (/ r a) proc))
      ((and (number? a) (number? b) (var? r))
         (call-with-var-set r (* a b) proc))
      ((and (number? a) (number? b) (number? r) (= r (* a b)))
         (proc)))))

; implementation of (> A B)
(define (impl-gt db terms env proc)
  (let-values (((a b) (apply values (map (lambda (x) (value-of x env)) (cdr terms)))))
    (if (and (number? a) (number? b) (> a b))
       (proc))))

; implementation of (>= A B)
(define (impl-gte db terms env proc)
  (let-values (((a b) (apply values (map (lambda (x) (value-of x env)) (cdr terms)))))
    (if (and (number? a) (number? b) (>= a b))
       (proc))))

; initialize the data base with its default values
(define (init-db db)
  (db-add-horn! db '((eq X X)))
  (db-add-proc! db 'true     0 (lambda (db terms env proc) (proc)))
  (db-add-proc! db 'false    0 (lambda (db terms env proc) #f))
  (db-add-proc! db '!        0 (lambda (db terms env proc) (proc)(raise 'cut)))
  (db-add-proc! db '!!       0 (lambda (db terms env proc) (raise 'cut)))
  (db-add-proc! db 'print    1 (lambda (db terms env proc) (display (cadr terms)) (proc)))
  (db-add-proc! db 'write    1 (lambda (db terms env proc) (write (cadr terms)) (proc)))
  (db-add-proc! db 'not      1 impl-not)
  (db-add-proc! db 'add      3 impl-add)
  (db-add-proc! db 'mul      3 impl-mul)
  (db-add-horn! db '((sub A B R)(add R B A)))
  (db-add-horn! db '((minus A R)(add A R 0)))
  (db-add-proc! db '>        2 impl-gt)
  (db-add-proc! db '>=       2 impl-gte)
  (db-add-horn! db '((< A B)(> B A)))
  (db-add-horn! db '((<= A B)(>= B A)))
  db
)

; create a new initialized database
(define (create-db)
  (init-db (db-new)))



;------------------------------------------------------
; helpers
;------------------------------------------------------

(define *database* (make-parameter (create-db)))

(define (new-database!)
  (*database* (create-db)))

(define (add-horn! clause)
  (db-add-horn! (*database*) clause))
  
(define (add-proc! name arity proc)
  (db-add-proc! (*database*) name arity proc))

(define (query question kons knil)
  (prove (*database*) question kons knil))

(define (iterator question)
  (prove-iterator (*database*) question))

(define-syntax :
  (syntax-rules ()
    ((_ head clauses ...)
      (add-horn! '(head clauses ...)))))

(define-syntax ?
  (syntax-rules ()
    ((_ q1 qx ...)
      (query '(q1 qx ...) cons '()))))



