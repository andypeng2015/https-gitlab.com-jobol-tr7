;;; testing of tr7
(tr7-gc-verbose #t)
(tr7-gc)
;(tr7-tracing 1)

;;; special characters
(for-each
   (lambda (x)
      (let ((v (eval x)))
         (write x)
         (newline)
         (display " => ")
         (write v)
         (newline)
         (newline)
         (tr7-gc)
         (newline)
      )
   )
   '(
	#\alarm #\backspace #\delete #\escape
	#\newline #\null #\return #\space #\tab
	#\x07 #\x08 #\x7f #\x1b #\x0a #\x00 #\x0d #\x20 #\x09
	#\a #\  #\( #\) #\" #\'

	(+ 1 2 3 4 5)
	(* 1 2 3 4 5)
	(* 3.14 5)

	(memq 'a '(a b c))
	(memq 'b '(a b c))
	(memq 'a '(b c d))
	(memq (list 'a) '(b (a) c))
	(member (list 'a) '(b (a) c))
	(member "B" '("a" "b" "c") string-ci=?)
	(memq 101 '(100 101 102))
	(memv 101 '(100 101 102))

	(if #t 1)
	(if #f 1)
	(if #f 1 2)
	(if #f 1 2)
   ))

;;; at end
