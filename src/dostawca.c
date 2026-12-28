#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    printf("Uruchomiono dostawce. PID: %ld\n", (long)getpid());

    return EXIT_SUCCESS;
}