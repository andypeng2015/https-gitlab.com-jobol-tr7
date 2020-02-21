;;; testing of tr7
(gc-verbose #t)
;(tracing 1)

;;; special characters
(for-each (lambda (x) (write x) (newline))
	(list #\alarm #\backspace #\delete #\escape
		#\newline #\null #\return #\space #\tab
		#\x07 #\x08 #\x7f #\x1b #\x0a #\x00 #\x0d #\x20 #\x09
		#\a #\  #\( #\) #\" #\'
	))

;;; integers
(for-each (lambda (x) (write x) (newline))
   (list
      (+ 1 2 3 4 5)
      (* 1 2 3 4 5)
      (* 3.14 5)
   ))

;;; at end
(gc)
