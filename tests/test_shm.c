#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <sys/wait.h>
#include "ipc_utils.h"
#include "warehouse.h"

int main()
{
    key_t key = generate_key(PROJ_ID_SHM);
    if (key == -1)
    {
        return EXIT_FAILURE;
    }

    int shmid = create_shared_memory(key);
    if (shmid == -1)
    {
        return EXIT_FAILURE;
    }

    FactoryState *state = attach_shared_memory(shmid);
    if (state == NULL)
    {
        if (remove_shared_memory(shmid) == -1)
        {
            return EXIT_FAILURE;
        }
        return EXIT_FAILURE;
    }

    state->cap_P = 100;
    state->count_p1 = 10;
    state->count_p2 = 5;
    state->count_p3 = 3;
    state->count_p4 = 2;

    state->mag_used_units = calculate_warehouse_usage(state);

    printf("zajetych: %d z %d \n", state->mag_used_units, state->cap_P);
    pid_t pid = fork();
    if (pid == -1)
    {
        perror("fork");
        detach_shared_memory(state);
        remove_shared_memory(shmid);
        return EXIT_FAILURE;
    }

    if (pid == 0)
    {
        state->count_p1 = 50;
        state->mag_used_units = calculate_warehouse_usage(state);
        if (detach_shared_memory(state) == -1)
        {
            _exit(EXIT_FAILURE);
        }
        _exit(EXIT_SUCCESS);
    }

    int status;
    pid_t wait_result;

    do{
        wait_result = waitpid(pid, &status, 0);
    } while (wait_result == -1 && errno == EINTR);

    if(wait_result==-1){
        perror("waitpid");
        detach_shared_memory(state);
        remove_shared_memory(shmid);
        return EXIT_FAILURE;
    }

    if( WIFEXITED(status) == 0 || WEXITSTATUS(status) != EXIT_SUCCESS){
        printf("jest lipa\n");
        detach_shared_memory(state);
        remove_shared_memory(shmid);
        return EXIT_FAILURE;
    }
    printf("%d\n", state->count_p1);
    printf("%d\n", state->mag_used_units);

    if (detach_shared_memory(state) == -1)
    {
        if (remove_shared_memory(shmid) == -1)
        {
            return EXIT_FAILURE;
        }
        return EXIT_FAILURE;
    }

    if (remove_shared_memory(shmid) == -1)
    {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}