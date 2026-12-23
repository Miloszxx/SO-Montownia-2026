#include <stdio.h>
#include <errno.h>
#include "ipc_utils.h"
#include "common.h"
#include <sys/shm.h>

key_t generate_key(int proj_id){
    key_t key = ftok(FTOK_PATH, proj_id);
    if (key== -1){
        perror("ftok");

    }
    return key;
}

int create_shared_memory(key_t key){
    size_t size = sizeof(FactoryState);
    int shmid = shmget(key, size, IPC_CREAT | IPC_EXCL | IPC_PERMS);
    if (shmid == -1){
        perror("shmget");
    }
    return shmid;

}

