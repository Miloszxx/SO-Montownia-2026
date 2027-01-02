#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include "ipc_utils.h"
#include "warehouse.h"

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

    // podlaczenie pamieci dzielonej
    FactoryState *state = attach_shared_memory(shmid);

    if (state == NULL)
    {
        return EXIT_FAILURE;
    }

    printf("Dostawca odczytal pojemnosc magazynu: %d\n", state->cap_P);

    // wybor semafora dostawcy
    int ready_sem = SEM_P1_READY + (part_type - 1);
    int *part_count;

    // wybor licznika podzespolu
    switch (part_type)
    {
    case 1:
        part_count = &state->count_p1;
        break;

    case 2:
        part_count = &state->count_p2;
        break;

    case 3:
        part_count = &state->count_p3;
        break;

    case 4:
        part_count = &state->count_p4;
        break;

    default:
        fprintf(stderr, "Blad: nieznany typ podzespolu.\n");
        detach_shared_memory(state);
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL) ^ (unsigned int)getpid());

    int result = EXIT_SUCCESS;

    while (1)
    {
        // losowanie czasu dostawy
        int delay = rand() % MAX_DELIVERY_DELAY + 1;

        printf("Dostawca P%d: kolejna dostawa za %d s.\n",
               part_type, delay);

        if (simulation_sleep(delay, state->tick_ms) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }

        // ochrona magazynu
        if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }

        // oczekiwanie na mozliwosc dostawy
        while (!state->stop_warehouse && !can_accept_delivery(state, part_type))
        {
            state->supplier_waiting[part_type - 1] = true;

            printf("Dostawca P%d: czekam na mozliwosc dostawy.\n",
                   part_type);

            // zwolnienie mutexu i oczekiwanie na powiadomienie
            if (semaphore_operation(semid, SEM_MUTEX, +1) == -1 ||
                semaphore_operation(semid, ready_sem, -1) == -1 ||
                semaphore_operation(semid, SEM_MUTEX, -1) == -1)
            {
                result = EXIT_FAILURE;
                break;
            }
        }

        if (result == EXIT_FAILURE)
        {
            break;
        }

        // zamkniecie magazynu
        if (state->stop_warehouse)
        {
            if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
                result = EXIT_FAILURE;

            printf("Dostawca P%d: koniec pracy magazynu.\n",
                   part_type);

            break;
        }

        // dostarczenie podzespolu
        (*part_count)++;

        state->mag_used_units = calculate_warehouse_usage(state);

        printf("Dostawca P%d: dostarczono 1 sztuke. Zajetosc magazynu: %d/%d\n",
               part_type, state->mag_used_units, state->cap_P);

        // powiadomienie stanowiska s1
        if (state->s1_waiting && can_assemble(state, 1))
        {
            if (semaphore_operation(semid, SEM_S1_READY, +1) == -1)
            {
                result = EXIT_FAILURE;
            }
            else
            {
                state->s1_waiting = false;

                printf("Dostawca P%d: powiadomiono stanowisko S1.\n",
                       part_type);
            }
        }

        // powiadomienie stanowiska s2
        if (state->s2_waiting && can_assemble(state, 2))
        {
            if (semaphore_operation(semid, SEM_S2_READY, +1) == -1)
            {
                result = EXIT_FAILURE;
            }
            else
            {
                state->s2_waiting = false;

                printf("Dostawca P%d: powiadomiono stanowisko S2.\n",
                       part_type);
            }
        }

        // zwolnienie mutexu
        if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }

        if (result == EXIT_FAILURE)
        {
            break;
        }
    }

    // odlaczenie pamieci
    if (detach_shared_memory(state) == -1)
    {
        return EXIT_FAILURE;
    }

    return result;
}