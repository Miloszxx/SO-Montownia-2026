#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include "ipc_utils.h"
#include "belt.h"

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr, "Uzycie: %s <shmid> <semid> <numer_ciezarowki>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int shmid = parse_ipc_id(argv[1]);
    int semid = parse_ipc_id(argv[2]);
    int truck_id = parse_ipc_id(argv[3]);

    if (shmid == -1 || semid == -1 || truck_id < 1)
    {
        return EXIT_FAILURE;
    }

    FactoryState *state = attach_shared_memory(shmid);
    if (state == NULL)
    {
        return EXIT_FAILURE;
    }

    if (truck_id > state->trucks_N)
    {
        fprintf(stderr, "Blad: nieprawidlowy numer ciezarowki.\n");
        detach_shared_memory(state);
        return EXIT_FAILURE;
    }

    int loaded = 0;
    int result = EXIT_SUCCESS;

    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());

    printf("Kierowca %d | PID: %ld | Ladownosc: %d | Zaladowano: %d\n",
           truck_id, (long)getpid(), state->truck_L, loaded);

        /////

    if (detach_shared_memory(state) == -1)
    {
        return EXIT_FAILURE;
    }

    return result;
}