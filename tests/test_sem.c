#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <sys/wait.h>
#include "ipc_utils.h"
#include <signal.h>
#define _POSIX_C_SOURCE 200809L

int main()
{
    key_t key = generate_key(PROJ_ID_SEM);
    if (key == -1)
    {
        return EXIT_FAILURE;
    }

    int semid = create_semaphores(key);
    if (semid == -1)
    {
        return EXIT_FAILURE;
    }
    int operation = set_semaphore_value(semid, SEM_MUTEX, 0);
    if (operation == -1)
    {
        remove_semaphores(semid);
        return EXIT_FAILURE;
    }
    pid_t pid = fork();
    if (pid == -1)
    {
        perror("fork");
        remove_semaphores(semid);
        return EXIT_FAILURE;
    }
    if (pid == 0)
    {
        printf("dziecko czeka na semafor\n");
        int operationPid = semaphore_operation(semid, SEM_MUTEX, -1);
        if (operationPid == -1)
        {
            _exit(EXIT_FAILURE);
        }
        printf("dziecko uzyskalo dostep\n");
        _exit(EXIT_SUCCESS);
    }
    printf("rodzic zasypia na 5s\n");
    sleep(5);
    printf("rodzic zwalnia semafor\n");
    int operationPar = semaphore_operation(semid, SEM_MUTEX, +1);

    if (operationPar == -1)
    {
        if (remove_semaphores(semid) == -1)
        {
            if (kill(pid, SIGKILL) == -1 && errno != ESRCH)
            {
                perror("kill");
                return EXIT_FAILURE;
            }
        }
    }

    int status;
    pid_t wait_result;

    do
    {
        wait_result = waitpid(pid, &status, 0);
    } while (wait_result == -1 && errno == EINTR);

    if (wait_result == -1)
    {
        perror("waitpid");

        if (operationPar != -1)
        {
            remove_semaphores(semid);
        }

        return EXIT_FAILURE;
    }

    if (operationPar == -1)
    {
        return EXIT_FAILURE;
    }

    if (remove_semaphores(semid) == -1)
    {
        return EXIT_FAILURE;
    }

    if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS)
    {
        printf("Proces potomny zakonczyl sie niepowodzeniem\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}