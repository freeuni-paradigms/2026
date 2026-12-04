;; Replace each 'todo with the function's body. Run the tests: kawa tests.scm

;; 1. (first-elem '(1 2 3)) => 1        (first-elem '()) => "None"
(define (first-elem l)
  (if (null? l)
    "None"
    (car l)))

;; 2. (abs_ -8) => 8                    (abs_ 10) => 10
(define (abs_ x)
  (if (< x 0)
    (* x -1)
    x))

;; 3. (right-triangle '(3 4 5)) => #t   (right-triangle '(1 2 3)) => #f
(define (right-triangle sides)
  (= (+ (* (car sides) (car sides))
        (* (cadr sides) (cadr sides)))
      (* (caddr sides) (caddr sides))))

;; 4. (last-elem '(1 2 3)) => 3         (last-elem '()) => "None"
(define (last-elem l)
  (cond ((null? l) "None")
        ((null? (cdr l)) (car l))
        (else (last-elem (cdr l)))))

;; 5. (length_ '(1 2 3 4 5)) => 5       (length_ '()) => 0
(define (length_ l)
  (if (null? l)
    0
    (+ 1 (length_ (cdr l)))))

;; 6. (k-th-element '(1 2 3) 2) => 3    (k-th-element '(1 2 3) 3) => "None"
(define (k-th-element l k)
  (cond ((null? l) "None")
        ((= k 0) (car l))
        (else (k-th-element (cdr l) (- k 1)))))

;; 7. (filter-range '(1 2 3 4) 2 4) => (2 3 4)     (filter-range '(1 2 3 4) 4 1) => (1 2 3 4)
(define (filter-range l a b)
  (cond ((null? l) '())
        ((<= (min a b) (car l) (max a b))
         (cons (car l) (filter-range (cdr l) a b)))
        (else (filter-range (cdr l) a b))))


(define (has-divisor? n d)
  (cond ((> (* d d) n) #f)
        ((= (remainder n d) 0) #t)
        (else (has-divisor? n (+ d 1)))))

;; 8. (prime? 2) => #t                  (prime? 12) => #f
(define (prime? n)
  (if (< n  2)
    #f
    (not (has-divisor? n 2))))

;; 9. (primes? '(1 2 3 4)) => (#f #t #t #f)
(define (primes? l)
  (if (null? l)
      '()
      (cons (prime? (car l)) (primes? (cdr l)))))







