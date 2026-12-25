(define (unique a b)
    (let loop
        ((set '()) (l (append a b)))
        (if (null? l)
            set
            (if (member (car l) set)
                (loop set (cdr l))
                (loop (cons (car l) set) (cdr l))
            )
        )
    )
)


(define (unique-sums-helper lst)
    (if (null? lst)
        '(0)
        (let
            ((others (unique-sums-helper (cdr lst))))
            (unique (map (lambda (s) (+ (car lst) s)) others) others)
        )
    )

)

(define (unique-sums lst)
    (length (unique-sums-helper lst))
)