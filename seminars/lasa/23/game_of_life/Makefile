CC      = gcc
CFLAGS  = -Wall -Wextra -g -pthread
TSAN    = -fsanitize=thread

.PHONY: test clean

test: tests
	./tests

tests: tests.c life.c
	$(CC) $(CFLAGS) $(TSAN) tests.c -o $@

clean:
	rm -f tests
