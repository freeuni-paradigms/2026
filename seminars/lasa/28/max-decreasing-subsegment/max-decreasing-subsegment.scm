(define (bigger? a b)
    (if (null? a)
        (null? b)
        (if (> (length a ) (length b))
            #t
            (if (< (length a) (length b))
                #f
                (if (= (car a) (car b))
                    (bigger? (cdr a) (cdr b))
                    (> (car a) (car b))
                )
            )    
        )
    )
)



(define (max-decreasing-subsegment lst)
    (let loop
        ((max-sub '()) (cur-sub '()) (l lst) (last -1))    
        (cond
            ((null? l) (if (bigger? max-sub cur-sub) max-sub cur-sub))
            ((>= (car l) last) (if (bigger? max-sub cur-sub)
                                    (loop max-sub (list (car l)) (cdr l) (car l))
                                    (loop cur-sub (list (car l)) (cdr l) (car l))
                                )
            )
            (else (loop max-sub (append cur-sub (list (car l))) (cdr l) (car l)))
        )
    )
)