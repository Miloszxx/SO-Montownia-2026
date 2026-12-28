#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "ipc_utils.h"
#include <errno.h>
#include <limits.h>
#include "warehouse.h"

int parse_ipc_id(const char *text)
{
    char *endptr;
    errno = 0;
    long value = strtol(text, &endptr, 10);

    if (errno == ERANGE || endptr == text || *endptr != '\0' || value < 0 || value > INT_MAX)
    {
        fprintf(stderr, "Blad: nieprawidlowy identyfikator IPC.\n");
        return -1;
    }

    return (int)value;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(stderr, "Uzycie: %s <shmid> <semid>\n", argv[0]);
        return EXIT_FAILURE;
    }
    int shmid = parse_ipc_id(argv[1]);
    int semid = parse_ipc_id(argv[2]);

    if (shmid == -1 || semid == -1)
    {
        return EXIT_FAILURE;
    }

    printf("Dostawca PID: %ld | SHMID: %s | SEMID: %s\n",
           (long)getpid(), argv[1], argv[2]);

    FactoryState *state = attach_shared_memory(shmid);
    if (state == NULL)
    {
        return EXIT_FAILURE;
    }
    printf("Dostawca odczytal pojemnosc magazynu: %d\n", state->cap_P);

    if (semaphore_operation(semid, SEM_MAG_SPACE, -MASS_P1) == -1)
    {
        detach_shared_memory(state);
        return EXIT_FAILURE;
    }

    if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
    {
        semaphore_operation(semid, SEM_MAG_SPACE, MASS_P1);
        detach_shared_memory(state);
        return EXIT_FAILURE;
    }

    state->count_p1 += 1;
    state->mag_used_units = calculate_warehouse_usage(state);
    printf("Dostawca P1: dostarczono 1 sztuke. Zajetosc magazynu: %d/%d\n", state->mag_used_units, state->cap_P);

    if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
    {
        detach_shared_memory(state);
        return EXIT_FAILURE;
    }

    if (detach_shared_memory(state) == -1)
    {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}