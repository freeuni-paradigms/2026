;; Replace each 'todo with the function's body. Run the tests: kawa tests.scm

;; 1. (reverse_ '(1 2 3)) => (3 2 1)          (reverse_ '()) => ()
(define (reverse_ l)
  (if (null? l)
    '()
    (append (reverse_ (cdr l)) (list (car l)))))

;; 2. (sorted? '(1 2 2 5)) => #t              (sorted? '(5 3 6)) => #f
(define (sorted? l)
  (cond ((or (null? l) (null? (cdr l))) #t)
    ((> (car l) (cadr l)) #f)
    (else (sorted? (cdr l)))))

;; 3.1 (max_ '(4 5 3)) => 5                   (max_ '()) => 0
(define (max_ l)
  (if (null? l)
    0
    (max (car l) (max_ (cdr l)))))

;; 3.2 (filter_ odd? '(4 5 3)) => (5 3)       (filter_ positive? '(1 -2 45)) => (1 45)
(define (filter_ keep? l)
  (cond ((null? l) '())
    ((keep? (car l)) (cons (car l) (filter_ keep? (cdr l))))
    (else (filter_ keep? (cdr l)))))


(define (divisible-by-3? n)
  (= (remainder n 3) 0))

;; 3. (max_divisible3 '(4 9 3)) => 9          (max_divisible3 '(4 8)) => 0
(define (max_divisible3 l)
  (max_ (filter_ divisible-by-3? l)))

;; 4.1 (range 5) => (1 2 3 4 5)               (range 0) => ()
(define (range k)
  (if (= k 0)
    '()
    (append (range (- k 1)) (list k))))

;; 4.2 (pow 2 5) => 32                        (pow 7 0) => 1
(define (pow a n)
  (if (= n 0)
    1
    (* a (pow a (- n 1)))))

;; 4. (generate_powers 2 4) => (2 4 8 16)
(define (generate_powers a k)
  (map (lambda (n) (pow a n)) (range k)))
