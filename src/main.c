#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <sys/resource.h>
#include "common.h"
#include "ipc_utils.h"
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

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

    if (P < MASS_S2)
    {
        fprintf(stderr, "Blad: magazyn musi pomiescic minimum %d jednostek.\n", MASS_S2);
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

    // ustawianie wartosci semaforu
    int set_sem_mutex = set_semaphore_value(semid, SEM_MUTEX, 1);
    int set_sem_mag_space = set_semaphore_value(semid, SEM_MAG_SPACE, P);
    if (set_sem_mutex == -1 || set_sem_mag_space == -1)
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

    pid_t dostawcaF = fork();
    if (dostawcaF == -1)
    {
        perror("fork");
        cleanup_resources(semid, shmid, state);
        return EXIT_FAILURE;
    }
    if (dostawcaF == 0)
    {
        char shmid_str[32];
        char semid_str[32];
        snprintf(shmid_str, sizeof(shmid_str), "%d", shmid);
        snprintf(semid_str, sizeof(semid_str), "%d", semid);
        execl("./dostawca", "dostawca", shmid_str, semid_str, "3", (char *)NULL);
        perror("execl");
        _exit(EXIT_FAILURE);
    }

    int status;
    pid_t wait_result;

    do
    {
        wait_result = waitpid(dostawcaF, &status, 0);
    } while (wait_result == -1 && errno == EINTR);

    if (wait_result == -1)
    {
        perror("waitpid");
        cleanup_resources(semid, shmid, state);
        return EXIT_FAILURE;
    }

    if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS)
    {
        fprintf(stderr, "Blad: dostawca zakonczyl prace niepoprawnie.\n");
        cleanup_resources(semid, shmid, state);
        return EXIT_FAILURE;
    }

    printf("\n=== STAN MAGAZYNU ===\n");
    printf("P1: %d sztuk\n", state->count_p1);
    printf("P2: %d sztuk\n", state->count_p2);
    printf("P3: %d sztuk\n", state->count_p3);
    printf("P4: %d sztuk\n", state->count_p4);
    printf("Zajetosc: %d/%d\n", state->mag_used_units, state->cap_P);

    if (cleanup_resources(semid, shmid, state) == -1)
    {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}