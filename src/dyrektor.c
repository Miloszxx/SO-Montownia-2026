#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "ipc_utils.h"
#include "warehouse.h"

static int close_warehouse(FactoryState *state, int semid)
{
    if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
    {
        return -1;
    }

    // zamkniecie magazynu
    state->stop_warehouse = true;

    // obudzenie dostawcow
    int result = notify_waiting_suppliers(state, semid);

    if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
    {
        return -1;
    }

    return result;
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

    FactoryState *state = attach_shared_memory(shmid);

    if (state == NULL)
    {
        return EXIT_FAILURE;
    }

    int result = EXIT_SUCCESS;
    char *command = NULL;
    size_t size = 0;
    bool closed = false;

    printf("Dyrektor | PID: %ld | Wpisz 1 i nacisnij Enter, aby zamknac magazyn.\n",
           (long)getpid());

    // oczekiwanie na polecenia
    while (1)
    {
        if (fflush(stdout) == EOF)
        {
            perror("fflush");
            result = EXIT_FAILURE;
            break;
        }

        ssize_t length = getline(&command, &size, stdin);

        if (length == -1)
        {
            if (!feof(stdin))
            {
                perror("getline");
                result = EXIT_FAILURE;
            }
            else if (!closed && close_warehouse(state, semid) == -1)
            {
                result = EXIT_FAILURE;
            }

            break;
        }

        if (length > 0 && command[length - 1] == '\n')
        {
            length--;
        }

        if (length != 1 || command[0] != '1')
        {
            fprintf(stderr, "Dyrektor: nieprawidlowe polecenie. Wpisz 1.\n");
            continue;
        }

        if (closed)
        {
            printf("Dyrektor: magazyn jest juz zamkniety.\n");
            continue;
        }

        if (close_warehouse(state, semid) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }

        closed = true;

        printf("Dyrektor: zamknieto magazyn.\n");
    }

    free(command);

    if (detach_shared_memory(state) == -1)
    {
        return EXIT_FAILURE;
    }

    return result;
}