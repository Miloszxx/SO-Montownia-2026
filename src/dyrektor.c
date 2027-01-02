#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "ipc_utils.h"
#include "warehouse.h"

// zamkniecie magazynu
static int close_warehouse(FactoryState *state, int semid)
{
    if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
    {
        return -1;
    }

    state->stop_warehouse = true;

    int result = notify_waiting_suppliers(state, semid);

    if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
    {
        return -1;
    }

    return result;
}

// zakonczenie pracy stanowisk
static int stop_stations(FactoryState *state, int semid,
                         int station, bool save)
{
    if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
    {
        return -1;
    }

    int result = 0;

    // polecenie 3
    if (save)
    {
        state->stop_warehouse = true;
        state->save_requested = true;
    }

    // zatrzymanie stanowiska s1
    if (station == 0 || station == 1)
    {
        state->stop_s1 = true;

        if (state->s1_waiting)
        {
            if (semaphore_operation(semid, SEM_S1_READY, +1) == -1)
            {
                result = -1;
            }
            else
            {
                state->s1_waiting = false;
            }
        }
    }

    // zatrzymanie stanowiska s2
    if (station == 0 || station == 2)
    {
        state->stop_s2 = true;

        if (state->s2_waiting)
        {
            if (semaphore_operation(semid, SEM_S2_READY, +1) == -1)
            {
                result = -1;
            }
            else
            {
                state->s2_waiting = false;
            }
        }
    }

    // zwolnienie miejsca dla aktywnego stanowiska
    if (!state->stop_warehouse)
    {
        if (state->stop_s1 && !state->stop_s2)
        {
            make_room_for_station(state, 2);
        }
        else if (state->stop_s2 && !state->stop_s1)
        {
            make_room_for_station(state, 1);
        }
    }

    // obudzenie dostawcow
    if (notify_waiting_suppliers(state, semid) == -1)
    {
        result = -1;
    }

    if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
    {
        return -1;
    }

    return result;
}

// wymuszenie odjazdu ciezarowki
static int send_truck(FactoryState *state, int semid)
{
    if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
    {
        return -1;
    }

    int result = 0;

    if (state->partial_truck == 0)
    {
        printf("Dyrektor: brak czesciowo zaladowanej ciezarowki przy rampie.\n");
    }
    else if (state->force_truck_leave)
    {
        printf("Dyrektor: polecenie odjazdu juz wyslane.\n");
    }
    else
    {
        state->force_truck_leave = true;

        // obudzenie kierowcy
        if (semaphore_operation(semid, SEM_BELT_ITEMS, +1) == -1)
        {
            state->force_truck_leave = false;
            result = -1;
        }
        else
        {
            printf("Dyrektor: polecenie odjazdu dla kierowcy %d.\n",
                   state->partial_truck);
        }
    }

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

    printf("Dyrektor | PID: %ld\n", (long)getpid());
    printf("1 - zamkniecie magazynu\n");
    printf("2 - zatrzymanie obu stanowisk\n");
    printf("3 - zakonczenie pracy i zapis magazynu\n");
    printf("4 - odjazd niepelnej ciezarowki\n");
    printf("5 1 - zatrzymanie stanowiska S1\n");
    printf("5 2 - zatrzymanie stanowiska S2\n");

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

        int station = -1;

        // polecenie 3
        if (length == 1 && command[0] == '3')
        {
            if (stop_stations(state, semid, 0, true) == -1)
            {
                result = EXIT_FAILURE;
            }
            else
            {
                printf("Dyrektor: zatrzymano dostawy i pobieranie czesci. Zlecono zapis.\n");
            }

            break;
        }

        // polecenie 2
        if (length == 1 && command[0] == '2')
        {
            station = 0;
        }

        // polecenie 5
        else if (length == 3 && command[0] == '5' &&
                 command[1] == ' ' &&
                 (command[2] == '1' || command[2] == '2'))
        {
            station = command[2] - '0';
        }

        // polecenie 4
        if (length == 1 && command[0] == '4')
        {
            if (send_truck(state, semid) == -1)
            {
                result = EXIT_FAILURE;
                break;
            }

            continue;
        }

        // zakonczenie pracy stanowisk
        if (station != -1)
        {
            if (stop_stations(state, semid, station, false) == -1)
            {
                result = EXIT_FAILURE;
                break;
            }

            if (station == 0)
            {
                printf("Dyrektor: zatrzymano pobieranie czesci na S1 i S2.\n");
            }
            else
            {
                printf("Dyrektor: zatrzymano pobieranie czesci na S%d.\n",
                       station);
            }

            continue;
        }

        // polecenie 1
        if (length != 1 || command[0] != '1')
        {
            fprintf(stderr, "Dyrektor: wpisz 1, 2, 3, 4, 5 1 lub 5 2.\n");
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