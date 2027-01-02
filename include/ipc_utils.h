#ifndef IPC_UTILS_H
#define IPC_UTILS_H
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

#include "common.h"

key_t generate_key(int proj_id);
int create_shared_memory(key_t key);
int detach_shared_memory(FactoryState *state);
int remove_shared_memory(int shmid);
FactoryState *attach_shared_memory(int shmid);
int create_semaphores(key_t key);
int set_semaphore_value(int semid, int semnum, int value);
int semaphore_operation(int semid, unsigned short semnum, short operation);
int remove_semaphores(int semid);
int parse_ipc_id(const char *text);
int reserve_belt_space(int semid, short mass);
int release_belt_space(int semid, short mass);
int simulation_sleep(int seconds, int tick_ms);

#endif