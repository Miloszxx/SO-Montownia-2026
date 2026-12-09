CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11 -Iinclude

all: ipc_utils.o

ipc_utils.o: src/ipc_utils.c include/ipc_utils.h include/common.h
	$(CC) $(CFLAGS) -c src/ipc_utils.c -o ipc_utils.o

clean:
	rm -f *.o main dyrektor dostawca pracownik kierowca *.log

.PHONY: all clean