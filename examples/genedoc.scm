;;; generation of the documentation

(write-string "<meta charset='utf-8' emacsmode='-*- markdown -*-'>\n")
(write-string "<link rel='stylesheet' href='https://casual-effects.com/markdeep/latest/apidoc.css?'>\n")

(define auto '(
   (init #f
      (#\/  init-slash)
      (else init))
   (init-slash #f
      (#\*  doc-start)
      (else init))
   (doc-start #f
      (#\newline doc0)
      (else      doc-start))
   (doc0 #f
      (#\*       doc1)
      (else      doc #f))
   (doc1 #f
      (#\/       doc-end "~~~~~~~~~~~~~~~ C\n")
      (#\space   doc)
      (#\newline doc0 "\n")
      (else      doc "*" #f))
   (doc #t
      (#\newline doc0)
      (else      doc))
   (doc-end #f
      (#\newline code0)
      (else      doc-end))
   (code0 #f
      (#\/       uncode)
      (else      code #f))
   (code #t
      (#\newline code0)
      (else      code))
   (uncode #f
      (#\*       doc-start "~~~~~~~~~~~~~~~~~\n")
      (else      code "/" #f))
))

(define (print-state? state)
   (cadr (assq state auto)))

(define (next-state char state)
   (let* ((item (assq state auto))
          (inst (or (assq char item) (assq 'else item)))
          (next (cadr inst))
          (prin (cddr inst)))
      (for-each (lambda (x) (write-string (or x (string char)))) prin)
      next))
      
(do ((char  (read-char) (read-char))
     (state 'init       (next-state char state)))
   ((eof-object? char))
   (if (print-state? state)
      (write-char char)))

(write-string "<script>markdeepOptions={tocStyle:'medium'};</script>\n")
(write-string "<!-- Markdeep: --><script src='https://casual-effects.com/markdeep/latest/markdeep.min.js?'></script>\n")
