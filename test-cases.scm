;;; testing of tr7
;(tracing 1)

;;; special characters
(for-each (lambda (x) (write x) (newline))
	(list #\alarm #\backspace #\delete #\escape
		#\newline #\null #\return #\space #\tab
		#\x07 #\x08 #\x7f #\x1b #\x0a #\x00 #\x0d #\x20 #\x09
		#\a #\  #\( #\) #\" #\'
	))

