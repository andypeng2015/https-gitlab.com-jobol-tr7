(import (tr7 trace))
(import (tr7 debug))

; grammar is simply defined as below
; management of parenthesis is really special
(define G '(
   (A (E END  -> $1))
   (E (E +  P -> (+  $1 $3))
      (E -  P -> (-  $1 $3))
      (P      -> $1))
   (P (P *  F -> (*  $1 $3))
      (P /  F -> (/  $1 $3))
      (P %  F -> (%  $1 $3))
      (P // F -> (// $1 $3))
      (F      -> $1))
   (F (F ** T -> (** $1 $3))
      (T      -> $1))
   (T (+  T   -> $2)
      (-  T   -> (- $2))
      (( E )  -> ($2))
      (T ANY  -> $1 $2)
      (ANY    -> $1))
))




;---------------------------------------
; specialized version of fold for one list
(define (fold1 kons knil list1)
   (do ((knil  knil  (kons (car list1) knil))
        (list1 list1 (cdr list1)))
      ((null? list1) knil)))

;---------------------------------------
; using record for grammars
(define-record-type GRAMMAR
   (!grammar! root non-terminals rules)
   grammar?
   (root grammar-root)
   (non-terminals grammar-non-terminals)
   (rules grammar-rules))

; make a grammar from a set of rules
(define (make-grammar rules)
   (let* ((nterm  (map car rules))
          (root   (car nterm)))
      (!grammar! root nterm rules)))

;---------------------------------------
; using record for state
(define-record-type STATE-ITEM
   (!state-item! product sequence)
   state-item?
   (product state-item-product)
   (sequence state-item-sequence))

; compare if two state-items 'a' and 'b' are equal
(define (state-item-equal? a b)
   (and (equal? (state-item-product a) (state-item-product b))
        (equal? (state-item-sequence a) (state-item-sequence b))))

; returns head symbol of the state-item 'a'
(define (state-item-head a)
   (car (state-item-sequence a)))

; returns the state-item after consuming its head
(define (state-item-next a)
   (!state-item! (state-item-product a) (cdr (state-item-sequence a))))

;---------------------------------------
; states are lists of state-items
; here how to compare
(define (equal-state? st1 st2)
   (and (= (length st1) (length st2))
      (let lp ((st1 st1))
         (if (null? st1) #t (and (member (car st1) st2 state-item-equal?) (lp (cdr st1)))))))

; compute the initial state
(define (add-state-items grammar name knil)
   (let ((r (assoc name (grammar-rules grammar))))
      (if r
         (fold1 (lambda (seq knil) (cons (!state-item! (car r) seq) knil)) knil (cdr r))
         knil)))

; return transitive closure of state for the grmmar
(define (close-state grammar state)
   (let lp ((sv  '()) ; symbols viewed
            (res '()) ; result
            (lat state)) ; states to add
      (if (null? lat)
         res
         (let ((si (car lat))
               (nl (cdr lat)))
           (if (member si res state-item-equal?)
              (lp sv res nl)
              (let ((sym (state-item-head si))
                    (res (cons si res)))
                 (if (member sym sv)
                    (lp sv res nl)
                    (lp (cons sym sv) res (add-state-items grammar sym nl)))))))))

; compute the initial state
(define (initial-state grammar)
   (close-state grammar (add-state-items grammar (grammar-root grammar) '())))

; get the head symbols of the state
(define (heads-of-state state)
   (define (kons x knil)
      (let ((head (state-item-head x)))
         (if (or (member head knil) (equal? head '->)) knil (cons head knil))))
   (fold1 kons '() state))

; select state-items whose head is symbol
(define (select-state state symbol)
   (define (kons x knil)
      (if (equal? (state-item-head x) symbol)
         (cons x knil)
         knil))
   (fold1 kons '() state))

; split state in two set: shift and reduce
(define (split-state state)
   (define (kons x knil)
      (if (equal? '-> (state-item-head x))
         (cons (car knil) (cons (state-item-next x) (cdr knil)))
         (cons (cons x (car knil)) (cdr knil))))
   (let ((r (fold1 kons '(() . ()) state)))
      (values (car r) (cdr r))))

; nexts of a state for a symbol
(define (nexts-of-state grammar state symbol)
   (let*-values (((befsym)         (select-state state symbol))
                 ((aftsym)         (map state-item-next befsym))
                 ((shifts reduces) (split-state aftsym))
                 ((nexsta)         (close-state grammar shifts)))
      (values nexsta reduces)))

; build the automate for the grammar
; return a vector of: (STATE NUM TRANS ...)
; where TRANS is (SYM STATE (REDUCE ...))
(define (get-raw-automaton grammar)
   ; recursive build of result by scanning nxt states to compute
   ; the result is a list of (state number (symbol state reduce) ...)
   (define (build res nxt)
      ; some more states to be computed?
      (if (null? nxt)
         ; no, deliver the final result
         (reverse res)
         ; some more state, get it in sta and update nxt
         (let ((sta (car nxt))
               (nxt (cdr nxt)))
            ; empty state or already processed state?
            (if (or (null? sta) (assoc sta res equal-state?))
               ; nothing to do build remaining states
               (build res nxt)
               ; process the state: get its heads
               (let* ((heads  (heads-of-state sta))
                      ; function for computing transition effect of a symbol on a state -> (symbol shift-state reduce)
                      (appsym (lambda (sym) (let-values (((s r) (nexts-of-state grammar sta sym))) (list sym s r))))
                      ; get all transitions for all symbols
                      (trans  (map appsym heads))
                      ; function for extracting list of states from list of transitions
                      (gsta   (lambda (trans knil) (cons (cadr trans) knil)))
                      ; prepend next states with states to list of states to check
                      (nxt    (fold1 gsta nxt trans))
                      ; prepend the result with the found new state
                      (res    (cons `(,sta ,(length res) . ,trans) res)))
                  (build res nxt))))))
   ; translate the states of the transitions to the states of the list of states
   ; and then return the states as a vector
   (define (resolve-trans states)
      (for-each (lambda (state)
                   (for-each (lambda (trans)
                                 (list-set! trans 1 (assoc (list-ref trans 1) states)))
                      (cddr state)))
         states)
      (list->vector states))
   ; compute the result
   (resolve-trans (build '() (list (initial-state grammar)))))

(define (buildsmth grammar)
   ; the raw automaton
   (define raw (get-raw-automaton grammar))
 
   ; recursive build of result by scanning nxt states to compute
   ; the result is a list of (state number (symbol state reduce) ...)
   (define (build res nxt)
      ; some more states to be computed?
      (if (null? nxt)
         ; no, deliver t-he final result
         (reverse res)
         ; some more state, get it in sta and update nxt
         (let ((sta (car nxt))
               (nxt (cdr nxt)))
            ; empty state or already processed state?
            (if (or (null? sta) (assoc sta res equal?))
               ; nothing to do build remaining states
               (build res nxt)
               ; process the state: get its head's raw state
               (let* ((head   (car sta))
                      ; gets the transitions of the head
                      (trans  (cddr head))
                      ; function for computing transition effect of a symbol on a state -> (symbol shift-state reduce)
                      (appsym (lambda (sym) (let-values (((s r) (nexts-of-state grammar sta sym))) (list sym s r))))
                      ; get all transitions for all symbols
                      (trans  (map appsym heads))
                      ; function for extracting list of states from list of transitions
                      (gsta   (lambda (trans knil) (cons (cadr trans) knil)))
                      ; prepend next states with states to list of states to check
                      (nxt    (fold1 gsta nxt trans))
                      ; prepend the result with the found new state
                      (res    (cons `(,sta ,(length res) . ,trans) res)))
                  (build res nxt))))))


   (build '() `((,(vector-ref raw 0))))
)


;---------------------------------------
; create the grammar
(define expr-grammar (make-grammar G))

; show the result

(display "grammar-root:  ")
(display (grammar-root expr-grammar))
(newline)

(display "grammar-nt:    ")
(display (grammar-non-terminals expr-grammar))
(newline)

(display "grammar-rules: ")
(display (grammar-rules expr-grammar))
(newline)

(display "initial-state: ")
(display (initial-state expr-grammar))
(newline)

(display "full-states: ")
(write-shared (get-raw-automaton expr-grammar))
(newline)

(define auto (get-raw-automaton expr-grammar))

; return a list of: (STATE NUM TRANS ...)
; where TRANS is (SYM STATE (REDUCE ...))
(define (print-raw-auto-state a-state grammar)
   ;
   (define (endseq? seq)
      (or (null? seq) (equal? (car seq) '->)))
   ; 
   (define (pr rule si name knil)
      (define (pnxt rule si knil)
         (if (endseq? rule)
            (cons "\n" knil)
            (pnxt (cdr rule) si
               (cons (car rule)
                  (cons  " "
                     (if (equal? rule si)
                        (cons " ." knil)
                        knil))))))
      (pnxt rule si (cons ":" (cons name (cons "  " knil)))))
   ; 
   (define (match? rule stati)
      (if (equal? rule stati)
         #t
         (if (endseq? rule)
            #f
            (match? (cdr rule) stati))))
   ;
   (define (prl-rule rule)
      (define name (car rule))
      (define (prt rule knil)
         (define (select-state stati knil)
            (if (and (equal? name (state-item-product stati))
                     (match? rule (state-item-sequence stati)))
               (pr rule (state-item-sequence stati) name knil)
               knil))
         (fold1 select-state knil (car a-state)))
      (reverse (fold1 prt '() (cdr rule))))
   ;
   (define (prl-trans trans)
      (define sym (car trans))
      (define sft (cadr trans))
      (define red (car (cddr trans)))
      (define act0 (if (null? red) '("\n")
                      (cons " REDUCE" (fold1 (lambda (x k) (cons " " (cons (state-item-sequence x) (cons " AS " (cons (state-item-product x) k))))) '("\n") red))))
      (define act (if (not (pair? sft)) act0
                      (cons " SHITF " (cons (cadr sft) act0))))
      (cons " on " (cons sym act)))


   (for-each display `(
              "\nSTATE " ,(cadr a-state) ":\n"
              ,@(apply append (map prl-rule (grammar-rules grammar)))
              ,@(apply append (map prl-trans (cddr a-state)))
)))

(vector-for-each (lambda (s) (print-raw-auto-state s expr-grammar)) auto)

(exit)

