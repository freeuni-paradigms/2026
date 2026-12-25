(define (closest-node lst)
    (if (null? lst)
        0
        (if (null? (cadr lst))
            (car lst)
            (+ (car lst) (apply min (map closest-node (cadr lst))))
        )
    )
)



(define (find-neighbors s graph visited)
    (let loop
        ((neighbors '()) (g graph))
        (cond
            ((null? g) neighbors)
            ((and (not (member (cadr (car g)) visited)) (= s (car (car g)))) (loop (cons (cadr (car g)) neighbors) (cdr g)))
            ((and (not (member (car (car g)) visited)) (= s (cadr (car g)))) (loop (cons (car (car g)) neighbors) (cdr g)))
            (else (loop neighbors (cdr g)))
        )

    )


)


(define (dfs s f g visited)
    (if (= s f)
        #t
        (if (member #t (map (lambda (n) (dfs n f g (cons n visited))) (find-neighbors s g visited)))
            #t
            #f
        )
    )

)


(define (isWay? g s f )
    (dfs s f g (list s))
)

(define (unique lstA lstB)
    (let loop
        ((set '()) (l (append lstA lstB)))
        (if (null? l)
            set
            (if (member (car l) set)
                (loop set (cdr l))
                (loop (cons (car l) set) (cdr l))
            )
        )
    )

)

(define (helper lst)
    (if (null? lst)
        '(0)
        (let
            ((others (helper (cdr lst))))
            (unique (map (lambda (s) (+ (car lst) s)) others) others)
        )
    )
)

(define (unique-sums lst)
    (length (helper lst))
)


(define (bigger? a b)
    (if (null? a)
        (null? b)
        (if (> (length a ) (length b))
            #t
            (if (< (length a ) (length b))
                #f
                (if (= (car a) (car b))
                    (bigger? (cdr a) (cdr b))
                    (> (car a ) (car b))
                )
            )
        )
    )
)

(define (max-decreasing-subsegment lst)
    (reverse
        (let loop
            ((max-sub '()) (cur-sub '()) (l lst))
            (cond
                ((null? l) (if (bigger? (reverse max-sub) (reverse cur-sub)) max-sub cur-sub))
                ((null? cur-sub) (loop max-sub (list (car l)) (cdr l)))
                ((>= (car l) (car cur-sub))
                    (if (bigger? (reverse max-sub) (reverse cur-sub))
                        (loop max-sub (list (car l)) (cdr l))
                        (loop cur-sub (list (car l)) (cdr l))
                    )
                )
                (else (loop max-sub (cons (car l) cur-sub) (cdr l)))
            )
        )
    )
)
