;; a leaf: its own value. Otherwise: its value + the smallest answer of its children
(define (closest-node tree)
  (if (null? (cadr tree))
      (car tree)
      (+ (car tree) (apply min (map closest-node (cadr tree))))))
