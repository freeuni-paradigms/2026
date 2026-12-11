;; Replace each 'todo with the function's body. Run the tests: kawa tests.scm

;; 1.1 (digits 150) => (1 5 0)                  (digits 5) => (5)
(define (digits n)
  (if (< n 10)
    (list n)
    (append (digits (quotient n 10)) (list (remainder n 10)))))

;; 1.2 (list_power '(1 2 3)) => (1 8 27)        each to the power 3, the length
(define (list_power l)
  (map (lambda (x) (expt x (length l))) l))

;; 1.3 (sum '(1 2 3)) => 6                      (sum '()) => 0
(define (sum l)
  (if (null? l)
    0
    (+ (car l) (sum (cdr l)))))

;; 1. (narcissistic? 153) => #t                 153 = 1^3 + 5^3 + 3^3
(define (narcissistic? n)
  (= (sum (list_power (digits n))) n))

;; 2.1 (count 5 '(1 5 2 5)) => 2                (count 4 '()) => 0
(define (count x l)
  (cond ((null? l) 0)
        ((= (car l) x) (+ 1 (count x (cdr l))))
        (else (count x (cdr l)))))

;; 2.2 (set '(1 1 2 3 3)) => (1 2 3)            any order
(define (set l)
  (cond ((null? l) '())
  ((> (count (car l) (cdr l)) 0) (set (cdr l)))
        (else (cons (car l) (set (cdr l))))))

;; 2. (frequency '(1 2 1 3)) => ((1 2) (2 1) (3 1))     any order
(define (frequency l)
  (map (lambda (x) (list x (count x l))) (set l)))

(define (repeat x n)
  (if (= n 0)
    '()
    (cons x (repeat x (- n 1)))))

;; 3. (multiply 2 '(1 2 3)) => (1 1 2 2 3 3)
(define (multiply n l)
  (if (null? l)
    '()
    (append (repeat (car l) n) (multiply n (cdr l)))))

;; 4. (ksubset 2 '(1 2 3)) => ((1 2) (1 3) (2 3))      any order
(define (ksubset k l)
  (cond ((= k 0) '(()))
        ((null? l) '())
        (else (append (map (lambda (s) (cons (car l) s)) (ksubset (- k 1) (cdr l)))
                      (ksubset k (cdr l))))))
