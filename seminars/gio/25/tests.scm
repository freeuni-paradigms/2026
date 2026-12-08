;; Tests for examples.scm. Don't change this file.
;;
;;   kawa tests.scm                          tests examples.scm
;;   kawa tests.scm examples_solution.scm    tests another file
;;
;; For each function, the calls below are made one by one. The first call that
;; doesn't give the expected value is shown, with what it gave instead.

(module-compile-options warn-undefined-variable: #f)   ; the functions come from load

(define file (if (null? (cdr (command-line))) "examples.scm" (cadr (command-line))))
(display "Scheme examples: ") (display file) (newline)
(try-catch (load file)
           (e java.lang.Throwable (display (e:getMessage)) (newline)))

(define (run-tests)
  (check "reverse_"
    ((reverse_ '(1 2 3)) '(3 2 1))
    ((reverse_ '(7)) '(7))
    ((reverse_ '(a b a c)) '(c a b a))
    ((reverse_ '((1 2) (3 4))) '((3 4) (1 2)))
    ((reverse_ '()) '()))

  (check "sorted?"
    ((sorted? '(1 2 3)) #t)
    ((sorted? '(5 3 6)) #f)
    ((sorted? '(1 2 4 3)) #f)
    ((sorted? '(3 2 1)) #f)
    ((sorted? '(1 2 2 5)) #t)
    ((sorted? '(5)) #t)
    ((sorted? '()) #t))

  (check "max_"
    ((max_ '(4 5 3)) 5)
    ((max_ '(7)) 7)
    ((max_ '(9 2 1)) 9)
    ((max_ '(1 2 9)) 9)
    ((max_ '(3 9 2 9)) 9)
    ((max_ '()) 0)
    ((max_ '(1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32)) 32))

  (check "filter_"
    ((filter_ odd? '(4 5 3)) '(5 3))
    ((filter_ positive? '(1 -2 45 -10 -20)) '(1 45))
    ((filter_ even? '(1 3 5)) '())
    ((filter_ odd? '()) '())
    ((filter_ null? '((1) () (2 3) ())) '(() ())))

  (check "max_divisible3"
    ((max_divisible3 '(4 9 3)) 9)
    ((max_divisible3 '(33 48 22 102)) 102)
    ((max_divisible3 '(4 8)) 0)
    ((max_divisible3 '(3)) 3)
    ((max_divisible3 '()) 0))

  (check "range"
    ((range 5) '(1 2 3 4 5))
    ((range 1) '(1))
    ((range 0) '()))

  (check "pow"
    ((pow 2 5) 32)
    ((pow 7 1) 7)
    ((pow 7 0) 1)
    ((pow 10 3) 1000)
    ((pow 2 100) 1267650600228229401496703205376))

  (check "generate_powers"
    ((generate_powers 2 4) '(2 4 8 16))
    ((generate_powers 10 3) '(10 100 1000))
    ((generate_powers 3 1) '(3))
    ((generate_powers 5 0) '())))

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
