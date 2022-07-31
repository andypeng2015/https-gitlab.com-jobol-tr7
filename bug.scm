(tr7-tracing 1)
(tr7-show-eval #t)
(tr7-show-compile #t)
(tr7-show-result #t)
(tr7-show-prompt #t)

(define-syntax be-like-begin
   (syntax-rules ()
      ((be-like-begin name)
         (define-syntax name
            (syntax-rules ()
               ((name expr (... ...))
                   (begin expr (... ...))))))))

(be-like-begin sequence)
(sequence 1 2 3 4)


