(define-record-type <box>
   (box value)
   box?
   (value unbox set-box!))
