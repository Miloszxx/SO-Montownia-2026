#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "ipc_utils.h"
#include "warehouse.h"

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr, "Uzycie: %s <shmid> <semid> <stanowisko>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int shmid = parse_ipc_id(argv[1]);
    int semid = parse_ipc_id(argv[2]);
    int station_id = parse_ipc_id(argv[3]);

    if (shmid == -1 || semid == -1)
    {
        return EXIT_FAILURE;
    }

    if (station_id != 1 && station_id != 2)
    {
        fprintf(stderr, "Blad: numer stanowiska musi wynosic 1 lub 2.\n");
        return EXIT_FAILURE;
    }

    FactoryState *state = attach_shared_memory(shmid);
    if (state == NULL)
    {
        return EXIT_FAILURE;
    }

    printf("Pracownik S%d | PID: %ld | Rozpoczecie pracy\n",
           station_id, (long)getpid());

        

    if (detach_shared_memory(state) == -1)
    {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}