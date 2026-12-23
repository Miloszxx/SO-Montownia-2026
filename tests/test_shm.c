#include <stdlib.h>
#include <stdio.h>
#include "ipc_utils.h"

int main(){
    key_t key = generate_key(PROJ_ID_SHM);
    if(key==-1){
        return EXIT_FAILURE;
    }

    int shmid = create_shared_memory(key);
    if (shmid==-1){
        return EXIT_FAILURE;
    }

    FactoryState* state = attach_shared_memory(shmid);
    if(state==NULL){
        if (remove_shared_memory(shmid) == -1 ){
        return EXIT_FAILURE;
        }
        return EXIT_FAILURE;
    }

    state->cap_P=100;
    state->count_p1=10;
    state->count_p2=5;
    state->count_p3=3;
    state->count_p4=2;

    state->mag_used_units = MASS_P1 * state->count_p1 + MASS_P2 * state->count_p2 + MASS_P3 * state->count_p3 + MASS_P4 * state->count_p4;

    printf("zajetych: %d z %d \n", state->mag_used_units, state->cap_P);

    if(detach_shared_memory(state)==-1){
        if (remove_shared_memory(shmid) == -1 ){
        return EXIT_FAILURE;
        }
        return EXIT_FAILURE;
    }

    if (remove_shared_memory(shmid) == -1 ){
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}