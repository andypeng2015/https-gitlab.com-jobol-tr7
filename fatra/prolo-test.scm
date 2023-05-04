
(include "prolo.scm")

(define-syntax ??
  (syntax-rules ()
    ((_ q1 qx ...)
      (query '(q1 qx ...) (lambda (s x)(display s)(newline)) #f))))

(new-database!)      ; set up fresh database

(: (female cathy))   ; add some facts
(: (female denise))


(: (female fanny))
(: (male anthony))
(: (male bertram))
(: (male eric))

(: (parent bertram eric))
(: (parent cathy eric))
(: (parent anthony cathy))
(: (parent eric denise))
(: (parent anthony fanny))

(: (wife cathy bertram))

(: (husband X Y) (wife Y X))  ; define some predicates

(: (mother X Y) (female X)
                   (parent X Y))

(: (father X Y) (male X)
                   (parent X Y))

(: (child X Y) (parent Y X))

(: (descendant X Y) (child X Y))

(: (descendant X Y) (child X Z)
                       (descendant Z Y))


(db-fold
  (lambda (r s) 
     (display "=> ")
     (display (rule->horn (car r)))
     (newline)
     s)
  #f
  (*database*))

(db-search-name-arity (*database*) 'parent 3
  (lambda (r) 
     (display "++ ")
     (display (rule->horn (car r)))
     (newline)
     #t))

(db-search-arity (*database*) 3
  (lambda (r) 
     (display "** ")
     (display (rule->horn (car r)))
     (newline)
     #t))

(display "Which females are there?\n")
(?? (female X))
(display "Which parent?\n")
(?? (parent A B))
(display "Which child?\n")
(?? (child A B))
(display "Which descendant?\n")
(?? (descendant A B))

(display "Which relatives does Eric have?\n")
(?? (_ eric Who))
(display "Cathy is related to whom in which way?\n")
(?? (Relation cathy Who))

(display "arithmetic..\n")
(?? (add X 2 5))
(?? (minus 4 Z))
(?? (sub 8 Y 9))
(?? (sub U 8 9))
(?? (> 5 2)(print "5 > 2\n"))
(?? (>= 5 5)(print "5 >= 5\n"))

(display "investigation..\n")
(: (suspect X) (present X L J) (vol L J V) (apuvoler X V))
(: (apuvoler X _) (sansargent X))
(: (apuvoler X Y) (jaloux X Y))

(: (vol hipp lundi marie))
(: (vol bar mardi jean))
(: (vol stade jeudi luc))
(: (sansargent max))
(: (jaloux eve marie))
(: (present max bar mercredi))
(: (present eric bar mardi))
(: (present eve hipp lundi))
(?? (suspect X))

(display "investigation..\n")
; hero oedipe hercule jason persee thesee
(: (hero oedipe))
(: (hero hercule))
(: (hero jason))
(: (hero persee))
(: (hero thesee))

; spouse jocaste creuse phedre dejanire andromede
(: (spouse jocaste))
(: (spouse creuse))
(: (spouse phedre))
(: (spouse dejanire))
(: (spouse andromede))

; fact-1  kill-meduse  gold-fleece     kill-lion  exit-maze  solve-sphynx
(: (fact-1 kill-meduse))
(: (fact-1 gold-fleece))
(: (fact-1 kill-lion))
(: (fact-1 exit-maze))
(: (fact-1 solve-sphynx))

; fact-2  kill-father  kill-dragon  in-fire    suicide    kill-minotaure
(: (fact-2 kill-father))
(: (fact-2 kill-dragon))
(: (fact-2 in-fire))
(: (fact-2 suicide))
(: (fact-2 kill-minotaure))

;Oedipe qui tua son père, ne trancha pas la tête de la méduse ni conquit la toison d'or, et il n'épousa ni Déjanire, ni Andromède.

(: (allow  oedipe _ _ kill-father))

(: (forbid oedipe _ kill-meduse _))
(: (forbid oedipe _ gold-fleece _))
(: (forbid oedipe dejanire _ _))
(: (forbid oedipe andromede _ _))

;Hercule qui tua le lion de Némée mais pas le dragon n'épousa ni Andromède ni Phèdre.

(: (allow  hercule _ kill-lion _))

(: (forbid hercule _ _ kill-dragon))
(: (forbid hercule phedre _ _))
(: (forbid hercule andromede _ _))

; Celui qui tua le minotaure et dont l'épouse fut Phèdre n'est pas Persée. Il ne trancha pas la tête de la méduse et ne résolut pas l'énigme du sphinx.

(: (allow   _ phedre _ kill-minotaure))

(: (forbid  persee phedre _ _))
(: (forbid  _ phedre solve-sphynx _))
(: (forbid  _ phedre kill-meduse _))

; Celui qui épousa Creüse et conquit la toison d'or n'est ni Persée ni Thésée ne se jeta pas dans un bûcher pas plus qu'il tua pas de dragon. 

(: (allow _ creuse gold-fleece _))

(: (forbid persee creuse _ _))
(: (forbid thesee creuse _ _))
(: (forbid _ creuse _ in-fire))
(: (forbid _ creuse _ kill-dragon))

(: (match H S X Y) (allow H S X Y) (not (forbid H S X Y)))

(: (in X X))
(: (in X _ X))
(: (in _ X X))
(: (in X _ _ X))
(: (in _ X _ X))
(: (in _ _ X X))
(: (in X _ _ _ X))
(: (in _ X _ _ X))
(: (in _ _ X _ X))
(: (in _ _ _ X X))

(: (extend A B)(not (in A B)))
(: (extend A B C )(not (in A B C)))
(: (extend A B C D)(not (in A B C D)))
(: (extend A B C D E)(not (in A B C D E)))

(display "in..\n")
(?? (in a b)(print "ko"))
(?? (in a a)(print "ok"))
(?? (extend a b)(print "ok"))
(?? (extend a a)(print "ko"))

(??
 (eq H1 oedipe)
 (spouse S1)
 (fact-1 X1)
 (fact-2 Y1)
 (match H1 S1 X1 Y1)

 (eq H2 hercule)
 (spouse S2) (extend S1 S2)
 (fact-1 X2)(extend X1 X2)
 (fact-2 Y2)(extend Y1 Y2)
 (match H2 S2 X2 Y2)

 (eq H3 jason)
 (spouse S3)(extend S1 S2 S3)
 (fact-1 X3)(extend X1 X2 X3)
 (fact-2 Y3)(extend Y1 Y2 Y3)
 (match H3 S3 X3 Y3)

; (spouse S4)(extend S1 S2 S3 S4)
; (fact-1 X4)(extend X1 X2 X3 X4)
; (fact-2 Y4)(extend Y1 Y2 Y3 Y4)
; (match persee S4 X4 Y4)

; (spouse S5)(extend S1 S2 S3 S4 S5)
; (fact-1 X5)(extend X1 X2 X3 X4 X5)
; (fact-2 Y5)(extend Y1 Y2 Y3 Y4 Y5)
; (match thesee S5 X5 Y5)



; (not (forbid hercule S2 X2 Y2))
; (not (forbid jason S3 X3 Y3))
; (not (forbid persee S4 X4 Y4))
; (not (forbid oedipe S1 X1 Y1))
; (not (forbid thesee S5 X5 Y5))

)
;(display "---------2-------\n")
;(?? (allow H S X Y)(hero H)(spouse S)(fact-1 X)(fact-2 Y)(not (forbid H S X Y)))
;(display "---------3-------\n")
;(?? (hero H)(spouse S)(fact-1 X)(fact-2 Y)(allow H S X Y)(not (forbid H S X Y)))


(define it (iterator '(
 (eq H1 oedipe)
 (spouse S1)
 (fact-1 X1)
 (fact-2 Y1)
 (match H1 S1 X1 Y1)

 (eq H2 hercule)
 (spouse S2)(extend S1 S2)
 (fact-1 X2)(extend X1 X2)
 (fact-2 Y2)(extend Y1 Y2)
 (match H2 S2 X2 Y2)

 (eq H3 jason)
 (spouse S3)(extend S1 S2 S3)
 (fact-1 X3)(extend X1 X2 X3)
 (fact-2 Y3)(extend Y1 Y2 Y3)
 (match H3 S3 X3 Y3)
)))

(do ((sol (it) (it)))
   ((eof-object? sol))
   (newline)
   (for-each (lambda (l)
                 (for-each (lambda (i)
                               (display (cdr (or (assoc i sol) '("?"."?"))))
                               (display " "))
                           l)
                 (newline))
             '((H1 S1 X1 Y1) (H2 S2 X2 X2) (H3 S3 X3 Y3)))
)

