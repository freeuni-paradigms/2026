CC = gcc
CFLAGS = -Wall -g -O0 -pthread
# count_threads.h goes in first: then tests.c counts transform.c's threads
COUNT = -include count_threads.h
FILES = tests.c transform.h count_threads.h

all: transform

# the exam's way: gcc *.c -lpthread (here with count_threads.h)
transform: transform.c $(FILES)
	$(CC) $(CFLAGS) $(COUNT) transform.c tests.c -o transform

solution: transform_solution.c $(FILES)
	$(CC) $(CFLAGS) $(COUNT) transform_solution.c tests.c -o transform_solution

# ThreadSanitizer: reports two threads using the same memory without a lock,
# and a mutex unlocked by a thread that didn't lock it.
# Linux / WSL only (not MinGW). Run: make tsan && ./transform_tsan
tsan: transform.c $(FILES)
	$(CC) $(CFLAGS) $(COUNT) -fsanitize=thread transform.c tests.c -o transform_tsan

clean:
	rm -f transform transform_solution transform_tsan transform.exe transform_solution.exe

.PHONY: all solution tsan clean
