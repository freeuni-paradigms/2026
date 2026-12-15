;; Replace each 'todo with the function's body. Run the tests: kawa tests.scm

;; 1. (reverseDup '(1 2 3)) => (3 2 1 3 2 1)
(define (reverseDup l)
  (let ((r (reverse l)))
    (append r r)))

;; 2. (binpow 2 10) => 1024                     a to the power b, with let
(define (binpow a b)
  (if (= b 0)
    1
    (let ((half (binpow a (quotient b 2))))
      (if (even? b)
        (* half half)
        (* a half half)))))


;; 3. (fib 7) => 13                             0 1 1 2 3 5 8 13 ..., with a named let
(define (fib n)
  (let loop ((a 0) (b 1) (i n))
    (if (= i 0)
      a
      (loop b (+ a b) (- i 1)))))


;; 4. (partition 5 '(6 3 2 7 8 4 1 10 2 9 8)) => ((3 2 4 1 2) (6 7 8 10 9 8))
(define (partition n l)
  (if (null? l)
    '(() ())
    (let ((split (partition n (cdr l))))
      (if (< (car l) n)
        (list (cons (car l) (car split)) (cadr split))
        (list (car split) (cons (car l) (cadr split)))))))


(define (remove-one x l)
  (cond ((null? l) '())
        ((= (car l) x) (cdr l))
        (else (cons (car l) (remove-one x (cdr l))))))

;; 5. (permutation? '(1 3 4 5) '(5 3 1 4)) => #t      (permutation? '(1 1) '(1 2)) => #f
(define (permutation? l1 l2)
  (cond  ((null? l1) (null? l2))
         ((member (car l1) l2) (permutation? (cdr l1) (remove-one (car l1) l2)))
         (else #f)))

;; 6. the other end of every edge that touches x
(define (neighbors x edges)
  (if (null? edges)
      '()
      (let ((e (car edges))
            (others (neighbors x (cdr edges))))
        (cond ((= (car e) x) (cons (cadr e) others))
              ((= (cadr e) x) (cons (car e) others))
              (else others)))))

;; todo: the nodes still to look at, seen: the nodes already looked at
(define (isWay? edges a b)
  (let search ((todo (list a)) (seen '()))
    (cond ((null? todo) #f)
          ((= (car todo) b) #t)
          ((member (car todo) seen) (search (cdr todo) seen))
          (else (search (append (neighbors (car todo) edges) (cdr todo))
                        (cons (car todo) seen))))))
