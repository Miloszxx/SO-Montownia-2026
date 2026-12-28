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
    if (argc != 4)
    {
        fprintf(stderr, "Uzycie: %s <shmid> <semid> <typ_podzespolu>\n", argv[0]);
        return EXIT_FAILURE;
    }
    int shmid = parse_ipc_id(argv[1]);
    int semid = parse_ipc_id(argv[2]);

    int part_type = parse_ipc_id(argv[3]);

    if (part_type < 1 || part_type > 4)
    {
        fprintf(stderr, "Blad: typ podzespolu musi byc liczba od 1 do 4.\n");
        return EXIT_FAILURE;
    }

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

    int part_mass;
    int *part_count;

    switch (part_type)
    {
    case 1:
        part_mass = MASS_P1;
        part_count = &state->count_p1;
        break;

    case 2:
        part_mass = MASS_P2;
        part_count = &state->count_p2;
        break;

    case 3:
        part_mass = MASS_P3;
        part_count = &state->count_p3;
        break;

    case 4:
        part_mass = MASS_P4;
        part_count = &state->count_p4;
        break;

    default:
        fprintf(stderr, "Blad: nieznany typ podzespolu.\n");
        detach_shared_memory(state);
        return EXIT_FAILURE;
    }

    if (semaphore_operation(semid, SEM_MAG_SPACE, -part_mass) == -1)
    {
        detach_shared_memory(state);
        return EXIT_FAILURE;
    }

    if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
    {
        semaphore_operation(semid, SEM_MAG_SPACE, part_mass);
        detach_shared_memory(state);
        return EXIT_FAILURE;
    }

    (*part_count)++;
    state->mag_used_units = calculate_warehouse_usage(state);
    printf("Dostawca P%d: dostarczono 1 sztuke. Zajetosc magazynu: %d/%d\n",
       part_type, state->mag_used_units, state->cap_P);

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