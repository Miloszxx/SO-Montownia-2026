#include <stdio.h>
#include <errno.h>
#include "ipc_utils.h"
#include "common.h"


key_t generate_key(int proj_id){
    key_t key = ftok(FTOK_PATH, proj_id);
    if (key== -1){
        perror("ftok");

    }
    return key;
}