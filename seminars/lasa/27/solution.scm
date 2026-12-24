;1
(define (reverseDup lst)
    ;(append (reverse lst) (reverse lst))
    (let
        ((reversed (reverse lst)))
        (append reversed reversed)
    )
)


; a ^ b -? a^2^(b/2)
; 2
(define (binpow a b)
    (if (= b 0)
        1
        (if (= 0 (remainder b 2))
            (binpow (* a a) (/ b 2))
            (* a (binpow (* a a) (/ (- b 1) 2)))
        )
    )
)

;prev = 0, cur = 1
;for(int i = 0; i < ..; ) {
;    if(i = n) cur
;    prev <- cur
;    cur <- prev + cur
;}

; 3
(define (fib n)
    (let loop
        ((prev 0) (cur 1) (idx 0))
        (if (= idx n)
            prev        
            (loop cur (+ prev cur) (+ idx 1))
        )
    )
)

;4


(define (partition n lst)
    (let loop
        ((less '()) (more '()) (l lst))
        (if (null? l)
            (list less more)
            (if (<= n (car l))
                (loop less (append more (list (car l))) (cdr l))
                (loop (append less (list (car l))) more (cdr l))
            )
        )
    )
)


(define (remove elem lst)
    (if (null? lst)
        '()
        (if (= elem (car lst))
            (cdr lst)
            (cons (car lst) (remove elem (cdr lst)))
        )
    )
)


(define (permutation? lstA lstB)
    (let loop
        ((a lstA) (b lstB))
        (if (not (= (length a) (length b)))
            #f
            (if (null? a)
                #t
                (loop (cdr a) (remove (car a) b))
            )
        )
    )
)

(define (find-neighbors graph s visited)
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


(define (dfs g s f visited)
    (if (= s f)
        #t
        (if (member #t (map (lambda (n) (dfs g n f (cons n visited))) (find-neighbors g s visited)))
            #t
            #f
        )
    )
)


(define (isWay? graph start finish)
    (dfs graph start finish (list start))
)