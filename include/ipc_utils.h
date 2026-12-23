#ifndef IPC_UTILS_H
#define IPC_UTILS_H
#include <sys/ipc.h>
#include <sys/shm.h>

key_t generate_key(int proj_id);

int create_shared_memory(key_t key);

#endif