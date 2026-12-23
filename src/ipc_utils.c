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

FactoryState* attach_shared_memory(int shmid){
    FactoryState* state = shmat(shmid, NULL, 0);
    if (state == ((void *)-1)){
        perror("shmat");
        return NULL;
    }
    return state;

}

int detach_shared_memory(FactoryState* state){
    int detach = shmdt(state);
    if (detach == -1){
        perror("shmdt");
    }
    return detach;
}

int remove_shared_memory(int shmid){
    int result = shmctl(shmid, IPC_RMID, NULL);
    if(result==-1){
        perror("shmctl");
    }
    return result;
}

