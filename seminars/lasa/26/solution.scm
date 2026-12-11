
; 1.1
(define (digits n)
    (if (< n 10)
        (list n)
        (append (digits (div n 10)) (list (remainder n 10)))
    )
)

; 1.2
(define (list_power lst)
    (map (lambda (x) (expt x (length lst))) lst)
)

; 1.3
(define (sum lst)
    (apply + lst)
)

;1

(define (narcisisstic? n)
    (= n (sum (list_power (digits n))))
)

; 2.1
(define (count n lst)
    (if (null? lst)
        0
        (if (equal? n (car lst))
            (+ 1 (count n (cdr lst)))
            (count n (cdr lst))
        )
    )
)

; 2.2

(define (set-helper lst visited)
    (if (null? lst)
        visited
        (if (= 0 (count (car lst) visited))
            (set-helper (cdr lst) (cons (car lst) visited))
            (set-helper (cdr lst) visited)
        )
    )
)

(define (set lst)
    (set-helper lst '())
)

(define (set lst)
    (if (null? lst)
        '()
        (if (= 0 (count (car lst) (cdr lst)))
            (cons (car lst) (set (cdr lst)))
            (set (cdr lst))
        )
    )
)

;2
(define (frequency lst)
    (set (map (lambda (x) (list x (count x lst)) ) lst))
)

;3
(define (mult k n)
    (if (= k 0)
        '()
        (cons n (mult (- k 1) n))
    )
)

(define (multiply k lst)
    (apply append (map (lambda (x) (mult k x)) lst))
)

;4
(define (ksubset k lst)
    (if (= k 0)
        '(())
        (if (null? lst)
            '()
            (append 
                (map (lambda (subset) (cons (car lst) subset))(ksubset (- k 1) (cdr lst)))
                (ksubset k (cdr lst))
            )
        )
    )
)



(display (multiply 2 '(1 3 2 4 )))(newline)