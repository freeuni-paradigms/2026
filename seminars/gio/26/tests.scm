;; Tests for mapping.scm. Don't change this file.
;;
;;   kawa tests.scm                         tests mapping.scm
;;   kawa tests.scm mapping_solution.scm    tests another file
;;
;; For each function, the calls below are made one by one. The first call that
;; doesn't give the expected value is shown, with what it gave instead.
;; (any-order '(...)): the elements may come in any order.

(module-compile-options warn-undefined-variable: #f)   ; the functions come from load

(define file (if (null? (cdr (command-line))) "mapping.scm" (cadr (command-line))))
(display "Scheme mapping: ") (display file) (newline)
(try-catch (load file)
           (e java.lang.Throwable (display (e:getMessage)) (newline)))

(define (run-tests)
  (check "digits"
    ((digits 150) '(1 5 0))
    ((digits 5) '(5))
    ((digits 9474) '(9 4 7 4))
    ((digits 1000) '(1 0 0 0))
    ((digits 0) '(0)))

  (check "list_power"
    ((list_power '(1 2 3)) '(1 8 27))
    ((list_power '(5)) '(5))
    ((list_power '(9 4 7 4)) '(6561 256 2401 256))
    ((list_power '()) '()))

  (check "sum"
    ((sum '(1 2 3)) 6)
    ((sum '(9)) 9)
    ((sum '()) 0))

  (check "narcissistic?"
    ((narcissistic? 153) #t)
    ((narcissistic? 1025) #f)
    ((narcissistic? 1634) #t)
    ((narcissistic? 9474) #t)
    ((narcissistic? 370) #t)
    ((narcissistic? 7) #t)
    ((narcissistic? 10) #f)
    ((narcissistic? 100) #f))

  (check "count"
    ((count 5 '(1 2 3 5 1 5 1 5)) 3)
    ((count 1 '(1 1 1)) 3)
    ((count 7 '(1 2)) 0)
    ((count 4 '()) 0))

  (check "set"
    ((set '(1 1 2 2 3 3 4)) (any-order '(1 2 3 4)))
    ((set '(5 1 5 1 5)) (any-order '(1 5)))
    ((set '(7)) '(7))
    ((set '()) '()))

  (check "frequency"
    ((frequency '(1 2 1 3)) (any-order '((1 2) (2 1) (3 1))))
    ((frequency '(1 1 2 2 3 3 4)) (any-order '((1 2) (2 2) (3 2) (4 1))))
    ((frequency '(5 1 5 1 5)) (any-order '((1 2) (5 3))))
    ((frequency '()) '()))

  (check "multiply"
    ((multiply 2 '(1 1 2 2 3)) '(1 1 1 1 2 2 2 2 3 3))
    ((multiply 4 '(5 1)) '(5 5 5 5 1 1 1 1))
    ((multiply 1 '(1 2 3)) '(1 2 3))
    ((multiply 0 '(1 2)) '())
    ((multiply 3 '()) '()))

  (check "ksubset"
    ((ksubset 2 '(1 2 3)) (any-order '((1 2) (1 3) (2 3))))
    ((ksubset 1 '(a b)) (any-order '((a) (b))))
    ((ksubset 3 '(1 2 3)) '((1 2 3)))
    ((ksubset 2 '(1 2 3 4)) (any-order '((1 2) (1 3) (1 4) (2 3) (2 4) (3 4))))
    ((ksubset 0 '(1 2)) '(()))
    ((ksubset 4 '(1 2 3)) '())
    ((ksubset 2 '()) '())))

;; ---- how a check works ----

(define functions 0)
(define passed 0)

;; (check "name" (call expected) ...) makes a list of (call-as-data (lambda () call) expected)
(define-syntax check
  (syntax-rules ()
    ((_ name (call expected) ...)
     (check-calls name (list (list 'call (lambda () call) expected) ...)))))

(define (check-calls name calls)
  (set! functions (+ functions 1))
  (if (not (defined? name))
      (begin (display "  [FAIL] ") (display name) (newline)
             (display "         not defined: did ") (display file)
             (display " load? Look for an error above") (newline))
      (let ((failed (first-failed calls)))
        (if (null? failed)
            (begin (set! passed (+ passed 1))
                   (display "  [ OK ] ") (display name) (newline))
            (begin (display "  [FAIL] ") (display name) (newline)
                   (display "         ") (show (car failed)) (display (cadr failed)) (newline)
                   (if (pair? (cddr failed))
                       (show-expected (caddr failed))))))))

(define (show-expected expected)
  (if (any-order? expected)
      (begin (display "         expected, in any order: ") (show (cadr expected)) (newline))
      (begin (display "         expected: ") (show expected) (newline))))

(define (defined? name)
  (try-catch (begin (eval (string->symbol name)) #t)
             (e java.lang.Throwable #f)))

;; '() if every call gave the expected value, else (call text expected) or (call text)
(define (first-failed calls)
  (if (null? calls)
      '()
      (let* ((call (car calls))
             (result (run (cadr call)))
             (expected (caddr call)))
        (cond ((not (eq? (car result) 'value))
               (list (car call) (string-append " " (cadr result))))
              ((matches? (cadr result) expected)
               (first-failed (cdr calls)))
              (else
               (list (car call) (string-append " => " (to-string (cadr result))) expected))))))

;; (any-order '(a b c)): the answer may list these elements in any order
(define (any-order l) (list 'any-order l))
(define (any-order? x) (and (pair? x) (eq? (car x) 'any-order)))

(define (matches? result expected)
  (if (any-order? expected)
      (and (list? result) (same-elements? result (cadr expected)))
      (equal? result expected)))

;; is a the same as b, maybe in another order
(define (same-elements? a b)
  (cond ((null? a) (null? b))
        ((member (car a) b) (same-elements? (cdr a) (remove-one (car a) b)))
        (else #f)))

;; l without the first x in it
(define (remove-one x l)
  (cond ((null? l) '())
        ((equal? x (car l)) (cdr l))
        (else (cons (car l) (remove-one x (cdr l))))))

;; calls (thunk) in a thread of its own and waits for it at most 2 seconds:
;; (value v), (error "text") or (hangs "text")
(define (run thunk)
  (let* ((result (list 'hangs "hangs: no answer in 2 seconds (the recursion never stops, or makes far too many calls?)"))
         (thread (java.lang.Thread
                  (runnable (lambda ()
                              (set! result
                                    (try-catch (list 'value (thunk))
                                               (e java.lang.Throwable (list 'error (error-text e))))))))))
    (thread:setDaemon #t)   ; a call that hangs doesn't keep the program running
    (thread:start)
    (thread:join 2000)
    result))

(define (error-text (e ::java.lang.Throwable))
  (let ((message ::String (e:getMessage)))
    (cond ((java.lang.StackOverflowError? e)
           "fails: stack overflow (the recursion never reaches a base case?)")
          ((eq? message #!null)
           (string-append "fails: " ((e:getClass):getSimpleName)))
          ((message:contains "EmptyList cannot be cast")
           "fails: car or cdr of an empty list '()")
          (else
           (string-append "fails: " (short message))))))

;; the message without Kawa's Java details at the end: " (class ..." or " (gnu.lists..."
(define (short (message ::String))
  (cut-at (cut-at message " (class ") " (gnu."))

(define (cut-at (message ::String) (text ::String))
  (let ((i (message:indexOf text)))
    (if (< i 0) message (message:substring 0 i))))

(define (to-string x)
  (let ((port (open-output-string)))
    (write x port)
    (get-output-string port)))

;; like write, but '(1 2) instead of (quote (1 2))
(define (show x)
  (cond ((and (pair? x) (eq? (car x) 'quote) (pair? (cdr x)) (null? (cddr x)))
         (display "'") (show (cadr x)))
        ((pair? x)
         (display "(") (show-items x) (display ")"))
        (else (write x))))

(define (show-items x)
  (show (car x))
  (cond ((null? (cdr x)))
        ((pair? (cdr x)) (display " ") (show-items (cdr x)))
        (else (display " . ") (show (cdr x)))))

(run-tests)
(display passed) (display " / ") (display functions) (display " functions pass") (newline)
