#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <sys/resource.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "common.h"
#include "ipc_utils.h"

int parse_positive_int(const char *text, const char *name)
{
    char *endptr;
    long value;

    errno = 0;
    value = strtol(text, &endptr, 10);

    if (endptr == text || *endptr != '\0')
    {
        fprintf(stderr, "Blad: parametr %s musi byc liczba calkowita. Podano: %s\n", name, text);
        return -1;
    }

    if (errno == ERANGE || value <= 0 || value > INT_MAX)
    {
        fprintf(stderr, "Blad: parametr %s musi byc liczba z zakresu 1-%d.\n", name, INT_MAX);
        return -1;
    }

    return value;
}

int cleanup_resources(int semid, int shmid, FactoryState *state)
{
    int result = 0;

    if (remove_semaphores(semid) == -1)
    {
        result = -1;
    }

    if (detach_shared_memory(state) == -1)
    {
        result = -1;
    }

    if (remove_shared_memory(shmid) == -1)
    {
        result = -1;
    }

    return result;
}

int main(int argc, char *argv[])
{

    if (argc != 6)
    {
        fprintf(stderr, "Uzycie: %s <P> <K> <M> <L> <N>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int P = parse_positive_int(argv[1], "P");
    int K = parse_positive_int(argv[2], "K");
    int M = parse_positive_int(argv[3], "M");
    int L = parse_positive_int(argv[4], "L");
    int N = parse_positive_int(argv[5], "N");

    if (P == -1 || K == -1 || M == -1 || L == -1 || N == -1)
    {
        return EXIT_FAILURE;
    }

    int min_space = DELIVERY_COUNT * (MASS_P1 + MASS_P2 + MASS_P3 + MASS_P4);

    if (P < min_space)
    {
        fprintf(stderr, "Blad: test czterech dostaw wymaga minimum %d jednostek.\n", min_space);
        return EXIT_FAILURE;
    }

    if (K > MAX_BELT_SIZE)
    {
        fprintf(stderr, "Blad: maksymalna liczba miejsc na tasmie wynosi %d.\n", MAX_BELT_SIZE);
        return EXIT_FAILURE;
    }

    if (M < MASS_S2)
    {
        fprintf(stderr, "Blad: udzwig tasmy musi wynosic minimum %d jednostek.\n", MASS_S2);
        return EXIT_FAILURE;
    }

    if (M >= MASS_S2 * K)
    {
        fprintf(stderr, "Blad: nie zostal spelniony warunek 8*K > M.\n");
        return EXIT_FAILURE;
    }

    struct rlimit limit;

    if (getrlimit(RLIMIT_NPROC, &limit) == -1)
    {
        perror("getrlimit");
        return EXIT_FAILURE;
    }

    if (limit.rlim_cur != RLIM_INFINITY &&
        (rlim_t)N + 8 > limit.rlim_cur)
    {
        fprintf(stderr, "Blad: liczba procesow montowni przekracza limit uzytkownika.\n");
        return EXIT_FAILURE;
    }

    key_t shm_key = generate_key(PROJ_ID_SHM);
    if (shm_key == -1)
    {
        return EXIT_FAILURE;
    }

    key_t sem_key = generate_key(PROJ_ID_SEM);
    if (sem_key == -1)
    {
        return EXIT_FAILURE;
    }

    int shmid = create_shared_memory(shm_key);
    if (shmid == -1)
    {
        return EXIT_FAILURE;
    }

    FactoryState *state = attach_shared_memory(shmid);
    if (state == NULL)
    {
        remove_shared_memory(shmid);
        return EXIT_FAILURE;
    }

    state->cap_P = P;
    state->belt_K = K;
    state->belt_M = M;
    state->truck_L = L;
    state->trucks_N = N;

    int semid = create_semaphores(sem_key);
    if (semid == -1)
    {
        detach_shared_memory(state);
        remove_shared_memory(shmid);
        return EXIT_FAILURE;
    }

    int set_sem_mutex = set_semaphore_value(semid, SEM_MUTEX, 1);
    int set_sem_mag_space = set_semaphore_value(semid, SEM_MAG_SPACE, P);
    int set_sem_s1 = set_semaphore_value(semid, SEM_S1_READY, 0);
    int set_sem_s2 = set_semaphore_value(semid, SEM_S2_READY, 0);

    int set_belt_space = set_semaphore_value(semid, SEM_BELT_SPACE, K);
    int set_belt_mass = set_semaphore_value(semid, SEM_BELT_MASS, M);
    int set_belt_items = set_semaphore_value(semid, SEM_BELT_ITEMS, 0);
    int set_ramp = set_semaphore_value(semid, SEM_RAMP, 1);

    if (set_sem_mutex == -1 || set_sem_mag_space == -1 ||
        set_sem_s1 == -1 || set_sem_s2 == -1 ||
        set_belt_space == -1 || set_belt_mass == -1 ||
        set_belt_items == -1 || set_ramp == -1)
    {
        cleanup_resources(semid, shmid, state);
        return EXIT_FAILURE;
    }

    printf("=== MONTOWNIA ===\n");
    printf("Pojemnosc magazynu: %d\n", state->cap_P);
    printf("Pojemnosc tasmy: %d sztuk\n", state->belt_K);
    printf("Udzwig tasmy: %d\n", state->belt_M);
    printf("Ladownosc ciezarowki: %d\n", state->truck_L);
    printf("Liczba ciezarowek: %d\n", state->trucks_N);

    if (fflush(stdout) == EOF)
    {
        perror("fflush");
        cleanup_resources(semid, shmid, state);
        return EXIT_FAILURE;
    }

    pid_t suppliers[SUPPLIER_COUNT];
    int suppliers_created = 0;

    char shmid_str[32];
    char semid_str[32];

    snprintf(shmid_str, sizeof(shmid_str), "%d", shmid);
    snprintf(semid_str, sizeof(semid_str), "%d", semid);

    for (int i = 0; i < SUPPLIER_COUNT; i++)
    {
        pid_t pid = fork();

        if (pid == -1)
        {
            perror("fork");
            break;
        }

        if (pid == 0)
        {
            char part_type_str[32];

            snprintf(part_type_str, sizeof(part_type_str), "%d", i + 1);

            execl("./dostawca", "dostawca",
                  shmid_str, semid_str, part_type_str, (char *)NULL);

            perror("execl");
            _exit(EXIT_FAILURE);
        }

        suppliers[i] = pid;
        suppliers_created++;
    }

    int result = EXIT_SUCCESS;

    if (suppliers_created != SUPPLIER_COUNT)
    {
        result = EXIT_FAILURE;
    }

    pid_t workers[WORKER_COUNT];
    int workers_created = 0;

    if (result == EXIT_SUCCESS)
    {
        for (int i = 0; i < WORKER_COUNT; i++)
        {
            pid_t pid = fork();

            if (pid == -1)
            {
                perror("fork");
                result = EXIT_FAILURE;
                break;
            }

            if (pid == 0)
            {
                char station_str[32];

                snprintf(station_str, sizeof(station_str), "%d", i + 1);

                execl("./pracownik", "pracownik",
                      shmid_str, semid_str, station_str, (char *)NULL);

                perror("execl");
                _exit(EXIT_FAILURE);
            }

            workers[i] = pid;
            workers_created++;
        }
    }

    for (int i = 0; i < suppliers_created; i++)
    {
        int status;
        pid_t wait_result;

        do
        {
            wait_result = waitpid(suppliers[i], &status, 0);
        } while (wait_result == -1 && errno == EINTR);

        if (wait_result == -1)
        {
            perror("waitpid");
            result = EXIT_FAILURE;
            continue;
        }

        if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS)
        {
            fprintf(stderr, "Blad: dostawca P%d zakonczyl prace niepoprawnie.\n", i + 1);
            result = EXIT_FAILURE;
        }
    }

    if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
    {
        result = EXIT_FAILURE;
    }
    else
    {
        state->deliveries_finished = true;

        if (state->s1_waiting)
        {
            if (semaphore_operation(semid, SEM_S1_READY, +1) == -1)
            {
                result = EXIT_FAILURE;
            }
            else
            {
                state->s1_waiting = false;
            }
        }

        if (state->s2_waiting)
        {
            if (semaphore_operation(semid, SEM_S2_READY, +1) == -1)
            {
                result = EXIT_FAILURE;
            }
            else
            {
                state->s2_waiting = false;
            }
        }

        if (semaphore_operation(semid, SEM_MUTEX, +1) == -1)
        {
            result = EXIT_FAILURE;
        }
    }

    for (int i = 0; i < workers_created; i++)
    {
        int status;
        pid_t wait_result;

        do
        {
            wait_result = waitpid(workers[i], &status, 0);
        } while (wait_result == -1 && errno == EINTR);

        if (wait_result == -1)
        {
            perror("waitpid");
            result = EXIT_FAILURE;
            continue;
        }

        if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS)
        {
            fprintf(stderr, "Blad: pracownik S%d zakonczyl prace niepoprawnie.\n", i + 1);
            result = EXIT_FAILURE;
        }
    }

    printf("\n=== STAN MAGAZYNU ===\n");
    printf("P1: %d sztuk\n", state->count_p1);
    printf("P2: %d sztuk\n", state->count_p2);
    printf("P3: %d sztuk\n", state->count_p3);
    printf("P4: %d sztuk\n", state->count_p4);
    printf("Zajetosc: %d/%d\n", state->mag_used_units, state->cap_P);

    printf("\n=== STAN TASMY ===\n");
    printf("Liczba produktow: %d/%d\n", state->belt_count, state->belt_K);
    printf("Masa produktow: %d/%d\n", state->belt_current_mass, state->belt_M);
    printf("Indeks HEAD: %d\n", state->belt_head);
    printf("Indeks TAIL: %d\n", state->belt_tail);
    printf("Lacznie wyprodukowano: %d\n", state->total_produced);

    if (cleanup_resources(semid, shmid, state) == -1)
    {
        return EXIT_FAILURE;
    }

    return result;
}