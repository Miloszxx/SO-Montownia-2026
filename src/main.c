#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <sys/resource.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include "common.h"
#include "ipc_utils.h"
#include "storage.h"

int parse_positive_int(const char *text, const char *name)
{
    char *endptr;
    errno = 0;
    long value = strtol(text, &endptr, 10);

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

    return (int)value;
}

// sprzatanie zasobow ipc
int cleanup_resources(int semid, int shmid, FactoryState *state)
{
    int result = 0;

    if (remove_semaphores(semid) == -1)
        result = -1;

    if (detach_shared_memory(state) == -1)
        result = -1;

    if (remove_shared_memory(shmid) == -1)
        result = -1;

    return result;
}

// uruchamianie procesu potomnego
static pid_t start_child(const char *path, const char *shm, const char *sem, int id)
{
    pid_t pid = fork();

    if (pid == -1)
    {
        perror("fork");
        return -1;
    }

    if (pid == 0)
    {
        char number[32];

        snprintf(number, sizeof(number), "%d", id);

        // dyrektor nie potrzebuje numeru
        if (id == 0)
        {
            execl(path, path, shm, sem, (char *)NULL);
        }
        else
        {
            execl(path, path, shm, sem, number, (char *)NULL);
        }

        perror(path);
        _exit(EXIT_FAILURE);
    }

    return pid;
}

// zakonczenie dostaw lub produkcji
static int finish_stage(FactoryState *state, int semid, bool production)
{
    if (semaphore_operation(semid, SEM_MUTEX, -1) == -1)
        return -1;

    int result = 0;

    if (production)
    {
        state->production_finished = true;

        // obudzenie kierowcy
        result = semaphore_operation(semid, SEM_BELT_ITEMS, 1);
    }
    else
    {
        state->deliveries_finished = true;

        // obudzenie pracownikow
        if (state->s1_waiting)
        {
            if (semaphore_operation(semid, SEM_S1_READY, 1) == -1)
                result = -1;
            else
                state->s1_waiting = false;
        }

        if (state->s2_waiting)
        {
            if (semaphore_operation(semid, SEM_S2_READY, 1) == -1)
                result = -1;
            else
                state->s2_waiting = false;
        }
    }

    if (semaphore_operation(semid, SEM_MUTEX, 1) == -1)
        return -1;

    return result;
}

// zakonczenie procesu dyrektora
static int stop_director(pid_t pid)
{
    if (kill(pid, SIGTERM) == -1 && errno != ESRCH)
    {
        perror("kill");
        return -1;
    }

    int status;
    pid_t waited;

    do
    {
        waited = waitpid(pid, &status, 0);
    } while (waited == -1 && errno == EINTR);

    if (waited == -1)
    {
        perror("waitpid");
        return -1;
    }

    if (WIFSIGNALED(status) && WTERMSIG(status) == SIGTERM)
    {
        return 0;
    }

    if (WIFEXITED(status) && WEXITSTATUS(status) == EXIT_SUCCESS)
    {
        return 0;
    }

    fprintf(stderr, "Blad procesu dyrektora.\n");

    return -1;
}

static int run_processes(FactoryState *state, int shmid, int semid, pid_t *director)
{
    char shm[32], sem[32];

    snprintf(shm, sizeof(shm), "%d", shmid);
    snprintf(sem, sizeof(sem), "%d", semid);

    pid_t suppliers[SUPPLIER_COUNT];
    pid_t workers[WORKER_COUNT];

    int suppliers_left = SUPPLIER_COUNT;
    int workers_left = WORKER_COUNT;
    int drivers_left = state->trucks_N;

    // uruchomienie dostawcow
    for (int i = 0; i < SUPPLIER_COUNT; i++)
    {
        suppliers[i] = start_child("./dostawca", shm, sem, i + 1);

        if (suppliers[i] == -1)
            return -1;
    }

    // uruchomienie pracownikow
    for (int i = 0; i < WORKER_COUNT; i++)
    {
        workers[i] = start_child("./pracownik", shm, sem, i + 1);

        if (workers[i] == -1)
            return -1;
    }

    // uruchomienie kierowcow
    for (int i = 0; i < drivers_left; i++)
    {
        if (start_child("./kierowca", shm, sem, i + 1) == -1)
            return -1;
    }

    // uruchomienie dyrektora
    *director = start_child("./dyrektor", shm, sem, 0);

    if (*director == -1)
    {
        return -1;
    }

    // oczekiwanie na zakonczenie procesow
    while (suppliers_left || workers_left || drivers_left)
    {
        int status;
        pid_t pid = waitpid(-1, &status, 0);

        if (pid == -1)
        {
            if (errno == EINTR)
                continue;

            perror("waitpid");
            return -1;
        }

        bool is_director = pid == *director;

        if (is_director)
        {
            *director = -1;
        }

        if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS)
        {
            fprintf(stderr, "Blad procesu PID %ld.\n", (long)pid);
            return -1;
        }

        // dyrektor nie jest kierowca
        if (is_director)
        {
            continue;
        }

        bool driver = true;

        // sprawdzenie dostawcow
        for (int i = 0; i < SUPPLIER_COUNT; i++)
        {
            if (pid == suppliers[i])
            {
                driver = false;
                suppliers_left--;

                if (suppliers_left == 0 && finish_stage(state, semid, false) == -1)
                    return -1;
            }
        }

        // sprawdzenie pracownikow
        for (int i = 0; i < WORKER_COUNT; i++)
        {
            if (pid == workers[i])
            {
                driver = false;
                workers_left--;

                if (workers_left == 0 && finish_stage(state, semid, true) == -1)
                    return -1;
            }
        }

        if (driver)
            drivers_left--;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 6 && argc != 7)
    {
        fprintf(stderr, "Uzycie: %s <P> <K> <M> <L> <N> [tick_ms]\n",
                argv[0]);

        return EXIT_FAILURE;
    }

    // walidacja parametrow
    int P = parse_positive_int(argv[1], "P");
    int K = parse_positive_int(argv[2], "K");
    int M = parse_positive_int(argv[3], "M");
    int L = parse_positive_int(argv[4], "L");
    int N = parse_positive_int(argv[5], "N");

    int tick_ms = (argc == 7) ? parse_positive_int(argv[6], "tick_ms") : 1000;

    if (tick_ms == -1)
    {
        return EXIT_FAILURE;
    }

    if (tick_ms < 100 || tick_ms > 5000)
    {
        fprintf(stderr, "Blad: tick_ms musi wynosic od 100 do 5000.\n");
        return EXIT_FAILURE;
    }

    if (P == -1 || K == -1 || M == -1 || L == -1 || N == -1)
        return EXIT_FAILURE;

    int min_space = MASS_S2;

    if (P < min_space || P > 32767)
    {
        fprintf(stderr, "Blad: Montownia wymaga pojemnosci magazynu od %d do 32767.\n", min_space);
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

    // sprawdzenie limitu procesow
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

    // generowanie kluczy ipc
    key_t shm_key = generate_key(PROJ_ID_SHM);

    if (shm_key == -1)
        return EXIT_FAILURE;

    key_t sem_key = generate_key(PROJ_ID_SEM);

    if (sem_key == -1)
        return EXIT_FAILURE;

    // tworzenie pamieci wspoldzielonej
    int shmid = create_shared_memory(shm_key);

    if (shmid == -1)
        return EXIT_FAILURE;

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
    state->tick_ms = tick_ms;

    // odtworzenie stanu magazynu
    int loaded = load_warehouse(state);

    if (loaded == -1)
    {
        detach_shared_memory(state);
        remove_shared_memory(shmid);
        return EXIT_FAILURE;
    }

    if (loaded == 1)
    {
        printf("Odtworzono magazyn: P1=%d P2=%d P3=%d P4=%d | %d/%d\n",
               state->count_p1, state->count_p2,
               state->count_p3, state->count_p4,
               state->mag_used_units, state->cap_P);
    }

    // tworzenie semaforow
    int semid = create_semaphores(sem_key);

    if (semid == -1)
    {
        detach_shared_memory(state);
        remove_shared_memory(shmid);
        return EXIT_FAILURE;
    }

    // inicjalizacja semaforow
    if (set_semaphore_value(semid, SEM_MUTEX, 1) == -1 ||
        set_semaphore_value(semid, SEM_S1_READY, 0) == -1 ||
        set_semaphore_value(semid, SEM_S2_READY, 0) == -1 ||
        set_semaphore_value(semid, SEM_BELT_SPACE, K) == -1 ||
        set_semaphore_value(semid, SEM_BELT_MASS, M) == -1 ||
        set_semaphore_value(semid, SEM_BELT_ITEMS, 0) == -1 ||
        set_semaphore_value(semid, SEM_RAMP, 1) == -1 ||
        set_semaphore_value(semid, SEM_P1_READY, 0) == -1 ||
        set_semaphore_value(semid, SEM_P2_READY, 0) == -1 ||
        set_semaphore_value(semid, SEM_P3_READY, 0) == -1 ||
        set_semaphore_value(semid, SEM_P4_READY, 0) == -1)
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
    printf("Czas sekundy symulacji: %d ms\n", state->tick_ms);

    if (fflush(stdout) == EOF)
    {
        perror("fflush");
        cleanup_resources(semid, shmid, state);
        return EXIT_FAILURE;
    }

    // uruchomienie symulacji
    pid_t director = -1;

    int run_result = run_processes(state, shmid, semid, &director);

    // zakonczenie dyrektora
    if (director > 0 && stop_director(director) == -1)
    {
        run_result = -1;
    }

    if (run_result == -1)
    {
        cleanup_resources(semid, shmid, state);

        // odebranie pozostalych procesow potomnych
        for (;;)
        {
            if (waitpid(-1, NULL, 0) > 0)
                continue;

            if (errno == EINTR)
                continue;

            if (errno != ECHILD)
                perror("waitpid");

            break;
        }

        return EXIT_FAILURE;
    }

    int result = EXIT_SUCCESS;

    if (state->belt_count != 0 || state->belt_current_mass != 0)
    {
        fprintf(stderr, "Blad: tasma nie zostala oprozniona.\n");
        result = EXIT_FAILURE;
    }

    // podsumowanie symulacji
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

    // zapis magazynu na polecenie dyrektora
    if (state->save_requested && result == EXIT_SUCCESS)
    {
        if (save_warehouse(state) == -1)
        {
            result = EXIT_FAILURE;
        }
        else
        {
            printf("Zapisano stan magazynu do %s.\n", WAREHOUSE_FILE);
        }
    }

    if (cleanup_resources(semid, shmid, state) == -1)
        return EXIT_FAILURE;

    return result;
}