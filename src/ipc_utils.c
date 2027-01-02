#include <stdio.h>
#include <errno.h>
#include "ipc_utils.h"
#include "common.h"
#include <sys/shm.h>
#include <limits.h>
#include <time.h>

union semun
{
    int val;
    struct semid_ds *buf;
    unsigned short *array;
    struct seminfo *__buf;
};

int set_semaphore_value(int semid, int semnum, int value)
{
    union semun arg;
    arg.val = value;
    int result = semctl(semid, semnum, SETVAL, arg);
    if (result == -1)
    {
        perror("semctl");
    }
    return result;
}

key_t generate_key(int proj_id)
{
    key_t key = ftok(FTOK_PATH, proj_id);
    if (key == -1)
    {
        perror("ftok");
    }
    return key;
}

int create_shared_memory(key_t key)
{
    size_t size = sizeof(FactoryState);
    int shmid = shmget(key, size, IPC_CREAT | IPC_EXCL | IPC_PERMS);
    if (shmid == -1)
    {
        perror("shmget");
    }
    return shmid;
}

FactoryState *attach_shared_memory(int shmid)
{
    FactoryState *state = shmat(shmid, NULL, 0);
    if (state == ((void *)-1))
    {
        perror("shmat");
        return NULL;
    }
    return state;
}

int detach_shared_memory(FactoryState *state)
{
    int detach = shmdt(state);
    if (detach == -1)
    {
        perror("shmdt");
    }
    return detach;
}

int remove_shared_memory(int shmid)
{
    int result = shmctl(shmid, IPC_RMID, NULL);
    if (result == -1)
    {
        perror("shmctl");
    }
    return result;
}

int create_semaphores(key_t key)
{
    int semid = semget(key, SEM_COUNT, IPC_CREAT | IPC_EXCL | IPC_PERMS);
    if (semid == -1)
    {
        perror("semget");
        return -1;
    }
    return semid;
}

int semaphore_operation(int semid, unsigned short semnum, short operation)
{
    struct sembuf op;
    op.sem_num = semnum;
    op.sem_op = operation;
    op.sem_flg = 0;

    int result;
    do
    {
        result = semop(semid, &op, 1);
    } while (result == -1 && errno == EINTR);
    if (result==-1){
        perror("semop");
    }
    return result;
}

int reserve_belt_space(int semid, short mass)
{
    struct sembuf ops[2];

    ops[0].sem_num = SEM_BELT_SPACE;
    ops[0].sem_op = -1;
    ops[0].sem_flg = 0;

    ops[1].sem_num = SEM_BELT_MASS;
    ops[1].sem_op = -mass;
    ops[1].sem_flg = 0;

    int result;
    do
    {
        result = semop(semid, ops, 2);
    } while (result == -1 && errno == EINTR);
    if (result==-1){
        perror("semop");
    }
    return result;
}

int release_belt_space(int semid, short mass)
{
    struct sembuf ops[2];

    ops[0].sem_num = SEM_BELT_SPACE;
    ops[0].sem_op = 1;
    ops[0].sem_flg = 0;

    ops[1].sem_num = SEM_BELT_MASS;
    ops[1].sem_op = mass;
    ops[1].sem_flg = 0;

    int result;

    do
    {
        result = semop(semid, ops, 2);
    } while (result == -1 && errno == EINTR);

    if (result == -1)
    {
        perror("semop");
    }

    return result;
}

int remove_semaphores(int semid){
    int result = semctl(semid, 0, IPC_RMID);
    if(result==-1){
        perror("semctl");
    }
    return result;
}

int parse_ipc_id(const char *text)
{
    char *endptr;
    errno = 0;
    long value = strtol(text, &endptr, 10);

    if (errno == ERANGE || endptr == text || *endptr != '\0' || value < 0 || value > INT_MAX)
    {
        fprintf(stderr, "Blad: nieprawidlowy identyfikator IPC.\n");
        return -1;
    }

    return (int)value;
}

//odmierzanie czasu symulacji
int simulation_sleep(int seconds, int tick_ms)
{
    long ms = (long)seconds * tick_ms;

    struct timespec delay = {
        ms / 1000,
        (ms % 1000) * 1000000L
    };

    while (nanosleep(&delay, &delay) == -1)
    {
        if (errno != EINTR)
        {
            perror("nanosleep");
            return -1;
        }
    }

    return 0;
}