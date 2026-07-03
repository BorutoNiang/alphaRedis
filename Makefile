CC      = gcc
CFLAGS  = -Wall -Wextra -g
SRC     = src/structures.c src/hashtable.c src/interpreter.c

all: alpha_redis test_structures test_hashtable test_interpreter test_memory

alpha_redis: src/main.c $(SRC)
	$(CC) $(CFLAGS) -o $@ $^

test_structures: tests/test_structures.c src/structures.c
	$(CC) $(CFLAGS) -o $@ $^

test_hashtable: tests/test_hashtable.c $(SRC)
	$(CC) $(CFLAGS) -o $@ $^

test_interpreter: tests/test_interpreter.c $(SRC)
	$(CC) $(CFLAGS) -o $@ $^

test_memory: tests/test_memory.c $(SRC)
	$(CC) $(CFLAGS) -o $@ $^

test: test_structures test_hashtable test_interpreter test_memory
	./test_structures
	./test_hashtable
	./test_interpreter
	./test_memory

clean:
	rm -f alpha_redis test_structures test_hashtable test_interpreter test_memory *.exe

.PHONY: all test clean
