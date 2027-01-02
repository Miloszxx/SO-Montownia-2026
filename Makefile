CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11 -D_POSIX_C_SOURCE=200809L -Iinclude

all: main dyrektor dostawca pracownik kierowca test_shm test_sem test_belt test_warehouse test_storage

main: main.o ipc_utils.o warehouse.o storage.o
	$(CC) main.o ipc_utils.o warehouse.o storage.o -o main

main.o: src/main.c include/common.h include/ipc_utils.h include/storage.h
	$(CC) $(CFLAGS) -c src/main.c -o main.o

dostawca: dostawca.o ipc_utils.o warehouse.o
	$(CC) dostawca.o ipc_utils.o warehouse.o -o dostawca

dostawca.o: src/dostawca.c include/common.h include/ipc_utils.h include/warehouse.h
	$(CC) $(CFLAGS) -c src/dostawca.c -o dostawca.o

pracownik: pracownik.o ipc_utils.o warehouse.o belt.o
	$(CC) pracownik.o ipc_utils.o warehouse.o belt.o -o pracownik

pracownik.o: src/pracownik.c include/common.h include/ipc_utils.h include/warehouse.h include/belt.h
	$(CC) $(CFLAGS) -c src/pracownik.c -o pracownik.o

ipc_utils.o: src/ipc_utils.c include/ipc_utils.h include/common.h
	$(CC) $(CFLAGS) -c src/ipc_utils.c -o ipc_utils.o

warehouse.o: src/warehouse.c include/warehouse.h include/common.h include/ipc_utils.h
	$(CC) $(CFLAGS) -c src/warehouse.c -o warehouse.o

belt.o: src/belt.c include/belt.h include/common.h
	$(CC) $(CFLAGS) -c src/belt.c -o belt.o

test_shm: test_shm.o ipc_utils.o warehouse.o
	$(CC) test_shm.o ipc_utils.o warehouse.o -o test_shm

test_shm.o: tests/test_shm.c include/ipc_utils.h include/common.h include/warehouse.h
	$(CC) $(CFLAGS) -c tests/test_shm.c -o test_shm.o

test_sem: test_sem.o ipc_utils.o
	$(CC) test_sem.o ipc_utils.o -o test_sem

test_sem.o: tests/test_sem.c include/ipc_utils.h include/common.h
	$(CC) $(CFLAGS) -c tests/test_sem.c -o test_sem.o

test_belt: test_belt.o belt.o
	$(CC) test_belt.o belt.o -o test_belt

test_belt.o: tests/test_belt.c include/belt.h include/common.h
	$(CC) $(CFLAGS) -c tests/test_belt.c -o test_belt.o

kierowca: kierowca.o ipc_utils.o belt.o
	$(CC) kierowca.o ipc_utils.o belt.o -o kierowca

kierowca.o: src/kierowca.c include/common.h include/ipc_utils.h include/belt.h
	$(CC) $(CFLAGS) -c src/kierowca.c -o kierowca.o

test_warehouse: tests/test_warehouse.c warehouse.o ipc_utils.o include/warehouse.h include/common.h
	$(CC) $(CFLAGS) tests/test_warehouse.c warehouse.o ipc_utils.o -o test_warehouse

dyrektor: dyrektor.o ipc_utils.o warehouse.o
	$(CC) dyrektor.o ipc_utils.o warehouse.o -o dyrektor

dyrektor.o: src/dyrektor.c include/common.h include/ipc_utils.h include/warehouse.h
	$(CC) $(CFLAGS) -c src/dyrektor.c -o dyrektor.o

storage.o: src/storage.c include/storage.h include/common.h include/warehouse.h
	$(CC) $(CFLAGS) -c src/storage.c -o storage.o

test_storage: tests/test_storage.c storage.o warehouse.o ipc_utils.o include/storage.h include/common.h
	$(CC) $(CFLAGS) tests/test_storage.c storage.o warehouse.o ipc_utils.o -o test_storage

clean:
	rm -f *.o main dyrektor dostawca pracownik kierowca test_shm test_sem test_belt test_warehouse test_storage *.log


.PHONY: all clean