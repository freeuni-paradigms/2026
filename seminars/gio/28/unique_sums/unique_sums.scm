;; the sums of all subsets of l, with repeats: the ones without (car l), then the ones with it
(define (all-sums l)
  (if (null? l)
      '(0)
      (let ((rest (all-sums (cdr l))))
        (append rest (map (lambda (s) (+ s (car l))) rest)))))

;; l without repeats (seminar 26)
(define (set l)
  (cond ((null? l) '())
        ((member (car l) (cdr l)) (set (cdr l)))
        (else (cons (car l) (set (cdr l))))))

(define (unique-sums seq)
  (length (set (all-sums seq))))
