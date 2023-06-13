(import (scheme list) (scheme inexact) (scheme cxr))

(define (approx x maxnum maxden)
   (define (rfor den)
      (let* ((prod (* x den))
             (upp  (exact (ceiling prod)))
             (dif  (- (/ upp den) x)))
         (values dif upp den)))
   (let loop ((denom 1)
              (delta #f)
              (resu  #f))
      (if (>= denom maxden)
         resu
         (let-values (((dif upp den) (rfor denom)))
            (if (>= upp maxnum)
               resu
               (if (and delta (>= dif delta))
                 (loop (+ denom 1) delta resu)
                 (loop (+ denom 1) dif (list (/ dif x) upp den))))))))

(define MAX 64)

(define (appcvt x)
   (cons (approx (log x 2) MAX MAX) (approx (log 2 x) MAX MAX)))

(define bases (iota 35 2))

(map appcvt bases)

(define (prtcft x)
   (let ((apx2 (approx (log x 2) MAX MAX))
         (ap2x (approx (log 2 x) MAX MAX)))
      (for-each display (list "  "
                              (cadr apx2) ", "
                              (caddr apx2) ", "
                              (cadr ap2x) ", "
                              (caddr ap2x) ",  /* "
                              x "  ~ "
                              (car apx2) " & "
                              (car ap2x) " */\n"))))

(for-each prtcft bases)


