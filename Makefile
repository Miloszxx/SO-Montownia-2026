CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11 -Iinclude

all: test_shm

test_shm: test_shm.o ipc_utils.o warehouse.o
	$(CC) test_shm.o ipc_utils.o warehouse.o -o test_shm

test_shm.o: tests/test_shm.c include/ipc_utils.h include/common.h include/warehouse.h
	$(CC) $(CFLAGS) -c tests/test_shm.c -o test_shm.o

ipc_utils.o: src/ipc_utils.c include/ipc_utils.h include/common.h
	$(CC) $(CFLAGS) -c src/ipc_utils.c -o ipc_utils.o

warehouse.o: src/warehouse.c include/warehouse.h include/common.h
	$(CC) $(CFLAGS) -c src/warehouse.c -o warehouse.o

clean:
	rm -f *.o main dyrektor dostawca pracownik kierowca test_shm *.log

.PHONY: all clean