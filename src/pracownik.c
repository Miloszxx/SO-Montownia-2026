#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "ipc_utils.h"
#include "warehouse.h"
#include "belt.h"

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

    int ready_sem = (station_id == 1) ? SEM_S1_READY : SEM_S2_READY;

    bool *waiting = (station_id == 1)
                        ? &state->s1_waiting
                        : &state->s2_waiting;

    int result = EXIT_SUCCESS;

    while (1)
    {
        if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }
        // sprawdzenie polecenia dyrektora
        bool stop = (station_id == 1) ? state->stop_s1 : state->stop_s2;

        if (stop)
        {
            printf("Pracownik S%d: koniec pracy na polecenie dyrektora.\n",
                   station_id);

            if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
            {
                result = EXIT_FAILURE;
            }

            break;
        }

        int mass = take_components(state, station_id);

        if (mass > 0)
        {
            if (notify_waiting_suppliers(state, semid) == -1)
            {
                result = EXIT_FAILURE;
            }

            printf("Pracownik S%d: pobrano podzespoly o masie %d. Zajetosc: %d/%d\n",
                   station_id, mass, state->mag_used_units, state->cap_P);

            if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
            {
                result = EXIT_FAILURE;
                break;
            }

            if (result == EXIT_FAILURE)
            {
                break;
            }

            if (simulation_sleep(2, state->tick_ms) == -1)
            {
                result = EXIT_FAILURE;
                break;
            }

            printf("Pracownik S%d: zmontowano produkt o masie %d.\n",
                   station_id, mass);

            if (reserve_belt_space(semid, mass) == -1)
            {
                result = EXIT_FAILURE;
                break;
            }

            if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
            {
                release_belt_space(semid, mass);
                result = EXIT_FAILURE;
                break;
            }

            if (!put_on_belt(state, station_id, mass))
            {
                fprintf(stderr, "Blad: nie mozna umiescic produktu na tasmie mimo rezerwacji.\n");

                release_belt_space(semid, mass);
                result = EXIT_FAILURE;
            }
            else
            {
                state->total_produced++;

                printf("Pracownik S%d: polozono produkt na tasmie. "
                       "Sztuk: %d/%d | Masa: %d/%d\n",
                       station_id,
                       state->belt_count,
                       state->belt_K,
                       state->belt_current_mass,
                       state->belt_M);

                if (semaphore_operation(semid, SEM_BELT_ITEMS, +1) == -1)
                {
                    result = EXIT_FAILURE;
                }
            }

            if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
            {
                result = EXIT_FAILURE;
                break;
            }

            if (result == EXIT_FAILURE)
            {
                break;
            }

            continue;
        }

        if (state->deliveries_finished)
        {
            printf("Pracownik S%d: koniec dostaw i brak kompletu czesci.\n",
                   station_id);

            if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
            {
                result = EXIT_FAILURE;
            }

            break;
        }

        *waiting = true;

        printf("Pracownik S%d: oczekiwanie na podzespoly.\n",
               station_id);

        if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }

        if (semaphore_operation(semid, ready_sem, -1) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }
    }

    if (detach_shared_memory(state) == -1)
    {
        return EXIT_FAILURE;
    }

    return result;
}