
;1
(define (reverse_ lst)
    (if (null? lst)
        '()
        (append (reverse_ (cdr lst)) (list (car lst)))
    )
)


;2
(define (sorted? lst)
    (if (< (length lst) 2)
        #t
        (if (> (car lst) (cadr lst))
            #f
            (sorted? (cdr lst))        
        )
    )
)

(define (max_ lst)
    (if (null? lst)
        0
        (if (> (car lst) (max_ (cdr lst)))
            (car lst)
            (max_ (cdr lst))
        )
    )
)


(define (filter_ func lst)
    (if (null? lst)
        '()
        (if (func (car lst))
            (cons (car lst) (filter_ func (cdr lst)))
            (filter_ func (cdr lst))
        )
    )
)

(define (divisible3 x)
    (= (remainder x 3) 0)
)


(define (max_divisible3 lst)
    (max_ (filter_ divisible3 lst))
)

(define (maxdiv3 lst)
    (if (null? lst)
        0
        (if (not (= (remainder (car lst) 3) 0))
            (maxdiv3 (cdr lst))
            (max (car lst) (maxdiv3 (cdr lst)))
        )
    )
)


(define (range k)
    (if (= k 0)
        '()
        (append (range (- k 1)) (list k))
    )
)

(define (pow a n)
    (if (= n 0)
        1
        (* a (pow a (- n 1)))
    )
)

(define (generate_powers a k)
    (if (= k 0)
        '()
        (append (generate_powers a (- k 1)) (list (pow a k)))
    )
)


(define (mult a k)
    (if (= k 0)
        '()
        (cons a (mult a (- k 1)))
    )
)

(define (generate_powers_map a k)
    ;(map pow (mult a k) (range k))
    (map (lambda (x) (pow a x) ) (range k))    
)
