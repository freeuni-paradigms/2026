;; the decreasing runs of l: (9 7 8 6 4 5 2 3 1) => ((9 7) (8 6 4) (5 2) (3 1))
(define (runs l)
  (if (null? (cdr l))
      (list l)
      (let ((rest (runs (cdr l))))
        (if (> (car l) (cadr l))
            (cons (cons (car l) (car rest)) (cdr rest))
            (cons (list (car l)) rest)))))

;; is a bigger than b, comparing from the first element
(define (bigger? a b)
  (cond ((null? a) #f)
        ((= (car a) (car b)) (bigger? (cdr a) (cdr b)))
        (else (> (car a) (car b)))))

;; the better run: the longer one, or the bigger one if they're as long
(define (better a b)
  (cond ((> (length a) (length b)) a)
        ((< (length a) (length b)) b)
        ((bigger? b a) b)
        (else a)))

;; the best run of a list of runs
(define (best rs)
  (if (null? (cdr rs))
      (car rs)
      (better (car rs) (best (cdr rs)))))

(define (max-decreasing-subsegment sequence)
  (best (runs sequence)))
