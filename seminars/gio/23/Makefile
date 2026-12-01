CC = gcc
CFLAGS = -Wall -g -O0 -pthread
FILES = node.c tests.c graph_of_life.h node.h

all: graph_of_life

# the exam's way: gcc graph_of_life.c node.c main.c -pthread (tests.c instead of main.c)
graph_of_life: graph_of_life.c $(FILES)
	$(CC) $(CFLAGS) graph_of_life.c node.c tests.c -o graph_of_life

solution: graph_of_life_solution.c $(FILES)
	$(CC) $(CFLAGS) graph_of_life_solution.c node.c tests.c -o graph_of_life_solution

# ThreadSanitizer: reports two threads using the same memory without a lock,
# and a mutex unlocked by a thread that didn't lock it.
# Linux / WSL only (not MinGW). Run: make tsan && ./graph_of_life_tsan
tsan: graph_of_life.c $(FILES)
	$(CC) $(CFLAGS) -fsanitize=thread graph_of_life.c node.c tests.c -o graph_of_life_tsan

clean:
	rm -f graph_of_life graph_of_life_solution graph_of_life_tsan graph_of_life.exe graph_of_life_solution.exe

.PHONY: all solution tsan clean
