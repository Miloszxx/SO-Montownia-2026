#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include "ipc_utils.h"
#include "belt.h"

#define MAX_TRAVEL_TIME 3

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

    while (1)
    {
        printf("Kierowca %d: oczekiwanie na wolna rampe.\n", truck_id);
        loaded = 0;

        if (semaphore_operation(semid, SEM_RAMP, -1) == -1)
        {
            detach_shared_memory(state);
            return EXIT_FAILURE;
        }

        printf("Kierowca %d: zajeto rampe zaladunkowa.\n", truck_id);

        while (loaded < state->truck_L)
        {
            BeltItem product;

            if (semaphore_operation(semid, SEM_BELT_ITEMS, -1) == -1)
            {
                result = EXIT_FAILURE;
                break;
            }

            if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
            {
                semaphore_operation(semid, SEM_BELT_ITEMS, +1);
                result = EXIT_FAILURE;
                break;
            }

            // odjazd na polecenie dyrektora
            if (state->force_truck_leave)
            {
                state->force_truck_leave = false;
                state->partial_truck = 0;

                printf("Kierowca %d: odjazd na polecenie dyrektora.\n",
                       truck_id);

                if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
                {
                    result = EXIT_FAILURE;
                }

                break;
            }

            if (state->production_finished && state->belt_count == 0)
            {
                state->partial_truck = 0;
                printf("Kierowca %d: koniec produkcji i pusta tasma.\n",
                       truck_id);

                if (semaphore_operation(semid, SEM_BELT_ITEMS, +1) == -1)
                {
                    result = EXIT_FAILURE;
                }

                if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
                {
                    result = EXIT_FAILURE;
                }

                break;
            }

            if (take_from_belt(state, &product))
            {
                // informacja o czesciowym zaladunku
                state->partial_truck = (loaded < state->truck_L) ? truck_id : 0;

                loaded++;

                printf("Kierowca %d: zaladowano produkt S%d o masie %d. Ladunek: %d/%d\n",
                       truck_id, product.station_id, product.mass,
                       loaded, state->truck_L);

                if (release_belt_space(semid, product.mass) == -1)
                {
                    result = EXIT_FAILURE;
                }
            }
            else
            {
                fprintf(stderr, "Blad: niespojnosc stanu tasmy i semafora.\n");
                result = EXIT_FAILURE;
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
        }

        unsigned int travel_time = 0;

        // przygotowanie do odjazdu
        if (loaded > 0 && result == EXIT_SUCCESS)
        {
            travel_time = rand() % MAX_TRAVEL_TIME + 1;

            printf("Kierowca %d: odjazd z ladunkiem %d/%d. Czas trasy: %u s.\n",
                   truck_id, loaded, state->truck_L, travel_time);

            if (fflush(stdout) == EOF)
            {
                perror("fflush");
                result = EXIT_FAILURE;
            }
        }

        //zwolnienie rampy
        if (semaphore_operation(semid, SEM_RAMP, +1) == -1)
        {
            result = EXIT_FAILURE;
        }

        if (loaded == 0 || result == EXIT_FAILURE)
        {
            break;
        }

        // transport produktow
        if (simulation_sleep(travel_time, state->tick_ms) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }

        printf("Kierowca %d: powrot do montowni.\n", truck_id);

        if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }

        bool finished = state->production_finished && state->belt_count == 0;

        if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
        {
            result = EXIT_FAILURE;
            break;
        }

        if (finished)
        {
            break;
        }
    }

    if (detach_shared_memory(state) == -1)
    {
        return EXIT_FAILURE;
    }

    return result;
}