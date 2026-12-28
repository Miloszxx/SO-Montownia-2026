#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(stderr, "Uzycie: %s <shmid> <semid>\n", argv[0]);
        return EXIT_FAILURE;
    }

    printf("Dostawca PID: %ld | SHMID: %s | SEMID: %s\n",
           (long)getpid(), argv[1], argv[2]);

    return EXIT_SUCCESS;
}