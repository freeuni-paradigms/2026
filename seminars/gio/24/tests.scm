;; Tests for basics.scm. Don't change this file.
;;
;;   kawa tests.scm                        tests basics.scm
;;   kawa tests.scm basics_solution.scm    tests another file
;;
;; For each function, the calls below are made one by one. The first call that
;; doesn't give the expected value is shown, with what it gave instead.

(module-compile-options warn-undefined-variable: #f)   ; the functions come from load

(define file (if (null? (cdr (command-line))) "basics.scm" (cadr (command-line))))
(display "Scheme basics: ") (display file) (newline)
(try-catch (load file)
           (e java.lang.Throwable (display (e:getMessage)) (newline)))

(define (run-tests)
  (check "first-elem"
    ((first-elem '(1 2 3)) 1)
    ((first-elem '(5)) 5)
    ((first-elem '((1 2) 3)) '(1 2))
    ((first-elem '()) "None"))

  (check "abs_"
    ((abs_ 10) 10)
    ((abs_ 0) 0)
    ((abs_ -8) 8)
    ((abs_ -2.5) 2.5))

  (check "right-triangle"
    ((right-triangle '(3 4 5)) #t)
    ((right-triangle '(1 2 3)) #f)
    ((right-triangle '(5 12 13)) #t)
    ((right-triangle '(6 8 10)) #t)
    ((right-triangle '(2 3 4)) #f)
    ((right-triangle '(1 1 1)) #f))

  (check "last-elem"
    ((last-elem '(1 2 3)) 3)
    ((last-elem '(5)) 5)
    ((last-elem '(1 (2 3))) '(2 3))
    ((last-elem '()) "None"))

  (check "length_"
    ((length_ '(1 2 3 4 5)) 5)
    ((length_ '(a)) 1)
    ((length_ '((1 2) (3 4))) 2)
    ((length_ '()) 0))

  (check "k-th-element"
    ((k-th-element '(1 2 3) 0) 1)
    ((k-th-element '(1 2 3) 2) 3)
    ((k-th-element '(a b c) 1) 'b)
    ((k-th-element '(1 2 3) 3) "None")
    ((k-th-element '() 0) "None")
    ((k-th-element '(1 2 3) -1) "None"))

  (check "filter-range"
    ((filter-range '(1 2 3 4) 2 4) '(2 3 4))
    ((filter-range '(5 1 4 2 3) 2 4) '(4 2 3))
    ((filter-range '(1 2 3 4) 9 14) '())
    ((filter-range '(1 2 3 4) 4 1) '(1 2 3 4))
    ((filter-range '() 1 5) '()))

  (check "prime?"
    ((prime? 2) #t)
    ((prime? 3) #t)
    ((prime? 12) #f)
    ((prime? 97) #t)
    ((prime? 9) #f)
    ((prime? 25) #f)
    ((prime? 1) #f)
    ((prime? 0) #f)
    ((prime? 1000003) #t))

  (check "primes?"
    ((primes? '(1 2 3 4)) '(#f #t #t #f))
    ((primes? '(10 12 23 33)) '(#f #f #t #f))
    ((primes? '()) '())))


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
  (let* ((result (list 'hangs "hangs: no answer in 2 seconds (the recursion never stops?)"))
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

;; the message without Kawa's " (class ...)" part at the end
(define (short (message ::String))
  (let ((i (message:indexOf " (class ")))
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
