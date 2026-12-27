#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <sys/resource.h>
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

    key_t key = generate_key(PROJ_ID_SHM);
    if (key == -1)
    {
        return EXIT_FAILURE;
    }

    int shmid = create_shared_memory(key);
    if (shmid == -1)
    {
        return EXIT_FAILURE;
    }

    FactoryState *state = attach_shared_memory(shmid);
    if (state == NULL)
    {
        if (remove_shared_memory(shmid) == -1)
        {
            return EXIT_FAILURE;
        }
        return EXIT_FAILURE;
    }

    state->cap_P = P;
    state->belt_K = K;
    state->belt_M = M;
    state->truck_L = L;
    state->trucks_N = N;

    printf("=== MONTOWNIA ===\n");
    printf("Pojemnosc magazynu: %d\n", state->cap_P);
    printf("Pojemnosc tasmy: %d sztuk\n", state->belt_K);
    printf("Udzwig tasmy: %d\n", state->belt_M);
    printf("Ladownosc ciezarowki: %d\n", state->truck_L);
    printf("Liczba ciezarowek: %d\n", state->trucks_N);

    if (detach_shared_memory(state) == -1)
    {
        if (remove_shared_memory(shmid) == -1)
        {
            return EXIT_FAILURE;
        }
        return EXIT_FAILURE;
    }

    if (remove_shared_memory(shmid) == -1)
    {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}