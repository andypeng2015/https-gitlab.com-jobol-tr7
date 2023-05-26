;;;; Implementation of list-queue SRFI
;;;; from John Cowan adapted for tr7

(import (scheme base) (scheme case-lambda))

;; last pair of the list lis
(define (last-pair lis)
   (if (pair? lis)
      (let loop ((lis lis))
         (if (pair? (cdr lis))
            (loop (cdr lis))
            lis))
      #f))

(define (list-has? lis ele)
   (or (eq? lis ele)
       (and (pair? lis)
            (list-has? (cdr lis) ele))))

;;; The list-queue record
;;; The invariant is that either first is (the first pair of) a list
;;; and last is the last pair, or both of them are the empty list.

(define-record-type <list-queue>
  (!list-queue! first last) list-queue?
  (first get-first set-first!)
  (last  get-last  set-last!))

;;; Constructors

(define make-list-queue
  (case-lambda
    ((lis)
     (unless (list? lis)
        (error "make-list-queue: invalid list" 'list lis))
     (if (null? lis)
       (!list-queue! '() #f)
       (!list-queue! lis (last-pair lis))))
    ((lis last)
     (unless (list? lis)
        (error "make-list-queue: invalid list" 'list lis))
     (unless (list-has? lis last)
        (error "make-list-queue: last not part of list" 'list lis 'last last))
     (!list-queue! lis (if (null? last) (last-pair lis) last)))))

(define (list-queue . objs)
  (make-list-queue objs))

(define (list-queue-copy list-queue)
  (make-list-queue (list-copy (get-first list-queue))))

;;; Predicates

(define (not-empty? list-queue)
  (get-last list-queue))

(define (list-queue-empty? list-queue)
  (not (get-last list-queue)))

;;; Accessors

(define (list-queue-front list-queue)
  (let ((first (get-first list-queue)))
    (when (null? first)
       (error "Empty list-queue"))
    (car first)))

(define (list-queue-back list-queue)
  (let ((last (get-last list-queue)))
    (unless last
       (error "Empty list-queue"))
    (car last)))

;;; Mutators (which carefully maintain the invariant)

(define (list-queue-add-front! list-queue elem)
  (let ((new-first (cons elem (get-first list-queue)))
        (tail (get-last list-queue)))
    (unless last
      (set-last! list-queue new-first))
    (set-first! list-queue new-first)))

(define (list-queue-add-back! list-queue elem)
  (let ((new-last (list elem))
        (tail (get-last list-queue)))
    (if last
      (set-cdr! last new-last)
      (set-first! list-queue new-last))
    (set-last! list-queue new-last)))

(define (list-queue-remove-front! list-queue)
  (let ((first (get-first list-queue)))
    (when (null? first)
       (error "Empty list-queue"))
    (let* ((next (cdr first)))
       (unless (pair? next)
          (set-last! list-queue #f))
       (set-first! list-queue next)
       (car first))))

(define (list-queue-remove-back! list-queue)
  (let ((first (get-first list-queue))
        (last  (get-last  list-queue)))
     (unless last
        (error "Empty list-queue"))
     (if (eq? first last)
        (begin
           (set-first! list-queue '())
           (set-last! list-queue #f))
        (do ((it first (cdr it)))
           ((eq? (cdr it) last)
              (begin
                 (set-cdr! it '())
                 (set-last! list-queue it)))))
    (car last)))

(define (list-queue-remove-all! list-queue)
   (let ((result (get-first list-queue)))
      (set-first! list-queue '())
      (set-last! list-queue #f)
      result))

;;; The whole list-queue


;; Because append does not copy its back argument, we cannot use it
(define (list-queue-append . queues)
  (list-queue-concatenate queues))

(define (list-queue-concatenate queues)
  (let ((result (list-queue)))
    (for-each
      (lambda (lis-q)
        (list-queue-for-each (lambda (elem) (list-queue-add-back! result elem)) lis-q))
      queues)
     result))

(define (list-queue-append! . queues)
  (let ((first #f) (last #f))
     (for-each (lambda (list-q)
                     (let ((ilast (get-last list-q)))
                        (when ilast
                           (if last
                              (set-cdr! last (get-first list-q))
                              (set! first (get-first list-q)))
                           (set! last ilast))))
               queues)
     (!list-queue! first last)))

(define (list-queue-map proc list-queue)
  (make-list-queue (map proc (get-first list-queue))))



(define (unfold stop? mapper successor seed queue adder)
  (do ((seed seed (successor seed)))
    ((stop? seed))
    (adder queue (mapper seed)))
  queue)

(define list-queue-unfold
  (case-lambda
    ((stop? mapper successor seed queue)
     (unfold stop? mapper successor seed queue list-queue-add-front!))
    ((stop? mapper successor seed)
     (unfold stop? mapper successor seed (list-queue) list-queue-add-front!))))

(define list-queue-unfold-right
  (case-lambda
    ((stop? mapper successor seed queue)
     (unfold stop? mapper successor seed queue list-queue-add-back!))
    ((stop? mapper successor seed)
     (unfold stop? mapper successor seed (list-queue) list-queue-add-back!))))

(define (list-queue-map! proc list-queue)
  (do ((iter (get-first list-queue) (cdr iter)))
     ((null? iter))
     (set-car! iter (proc (car iter)))))

(define (list-queue-for-each proc list-queue)
  (for-each proc (get-first list-queue)))

;;; Conversion

(define (list-queue-list list-queue)
  (get-first list-queue))

(define (list-queue-first-last list-queue)
  (values (get-first list-queue) (or (get-last list-queue) '())))

(define list-queue-set-list!
  (case-lambda
    ((list-queue first)
      (set-first! list-queue first)
      (set-last! list-queue (last-pair first)))
    ((list-queue first last)
      (unless (list-has? lis ele)
         (error "list-queue-set-list!: invalid last" 'first first 'last last))
      (set-first! list-queue first)
      (set-last! list-queue last))))

