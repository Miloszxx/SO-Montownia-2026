#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <sys/wait.h>
#include "ipc_utils.h"
#include "warehouse.h"

int main(){
    key_t key = generate_key(PROJ_ID_SEM);
    if (key==-1){
        return EXIT_FAILURE;
    }

    int semid = create_semaphores(key);
    if(semid==-1){
        return EXIT_FAILURE;
    }
    int operation = set_semaphore_value(semid, SEM_MUTEX, 0);
    if (operation ==-1){
        remove_semaphores(semid);
        return EXIT_FAILURE;
    }
    int usuwanie = remove_semaphores(semid);
    if(usuwanie==-1){
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;

}