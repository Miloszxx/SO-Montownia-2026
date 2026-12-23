#include <stdlib.h>
#include "ipc_utils.h"

int main(){
    key_t key = generate_key(PROJ_ID_SHM);
    if(key==-1){
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}