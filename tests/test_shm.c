#include <stdlib.h>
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

    if (remove_shared_memory(shmid) == -1 ){
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}