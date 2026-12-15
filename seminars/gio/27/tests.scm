;; Tests for let.scm. Don't change this file.
;;
;;   kawa tests.scm                     tests let.scm
;;   kawa tests.scm let_solution.scm    tests another file
;;
;; For each function, the calls below are made one by one. The first call that
;; doesn't give the expected value is shown, with what it gave instead.
;; The last calls of binpow, fib and partition are big on purpose: a function
;; that makes the same recursive call twice doesn't finish them.

(module-compile-options warn-undefined-variable: #f)   ; the functions come from load

(define file (if (null? (cdr (command-line))) "let.scm" (cadr (command-line))))
(display "Scheme let: ") (display file) (newline)
(try-catch (load file)
           (e java.lang.Throwable (display (e:getMessage)) (newline)))

(define (run-tests)
  (check "reverseDup"
    ((reverseDup '(1 2 3)) '(3 2 1 3 2 1))
    ((reverseDup '(1)) '(1 1))
    ((reverseDup '(a b)) '(b a b a))
    ((reverseDup '()) '()))

  (check "binpow"
    ((binpow 2 3) 8)
    ((binpow 2 10) 1024)
    ((binpow 15 7) 170859375)
    ((binpow 5 1) 5)
    ((binpow 2 0) 1)
    ((binpow 2 101) 2535301200456458802993406410752)
    ((binpow 1 1000000000) 1))

  (check "fib"
    ((fib 7) 13)
    ((fib 10) 55)
    ((fib 2) 1)
    ((fib 1) 1)
    ((fib 0) 0)
    ((fib 50) 12586269025)
    ((fib 100) 354224848179261915075))

  (check "partition"
    ((partition 5 '(6 3 2 7 8 4 1 10 2 9 8)) '((3 2 4 1 2) (6 7 8 10 9 8)))
    ((partition 4 '(3 7 1 10 4 8)) '((3 1) (7 10 4 8)))
    ((partition 5 '(1 2)) '((1 2) ()))
    ((partition 5 '(9 5)) '(() (9 5)))
    ((partition 0 '()) '(() ()))
    ((partition 17 '(1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32))
     '((1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16) (17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32))))

  (check "permutation?"
    ((permutation? '(1 3 4 5) '(5 3 1 4)) #t)
    ((permutation? '(1 1) '(1 2)) #f)
    ((permutation? '(1 2 2) '(2 1 2)) #t)
    ((permutation? '(1 1 2) '(1 2 2)) #f)
    ((permutation? '(1 2) '(1 2 3)) #f)
    ((permutation? '(1 2 3) '(1 2)) #f)
    ((permutation? '() '()) #t))

  (check "isWay?"
    ((isWay? '((1 2) (2 3) (1 3) (2 4)) 1 4) #t)
    ((isWay? '((1 2) (2 3) (1 3) (4 5)) 1 5) #f)
    ((isWay? '((1 2)) 2 1) #t)
    ((isWay? '((2 1) (3 2)) 1 3) #t)
    ((isWay? '((1 2) (3 4) (2 3)) 1 4) #t)
    ((isWay? '((1 2) (3 4)) 1 4) #f)
    ((isWay? '((1 2)) 1 1) #t)
    ((isWay? '() 1 2) #f)))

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
                       (begin (display "         expected: ") (show (caddr failed)) (newline))))))))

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
              ((equal? (cadr result) expected)
               (first-failed (cdr calls)))
              (else
               (list (car call) (string-append " => " (to-string (cadr result))) expected))))))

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
           "fails: stack overflow (the recursion never reaches a base case, or goes far too deep?)")
          ((eq? message #!null)
           (string-append "fails: " ((e:getClass):getSimpleName)))
          ((message:contains "EmptyList cannot be cast")
           "fails: car or cdr of an empty list '()")
          ((message:contains "cannot be cast to class gnu.lists.Pair")
           "fails: car or cdr of something that isn't a list (a number?)")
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
