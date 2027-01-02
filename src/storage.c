#include "storage.h"
#include <unistd.h>
#include "storage.h"
#include "warehouse.h"
#include <unistd.h>
#include <ctype.h>
#include <string.h>

//zapis stanu magazynu
int save_warehouse(const FactoryState *state)
{
    char temp[] = WAREHOUSE_FILE ".XXXXXX";
    int fd = mkstemp(temp);

    if (fd == -1)
    {
        perror("mkstemp");
        return -1;
    }

    int result = 0;

    //zapis liczby podzespolow
    if (dprintf(fd, "%d %d %d %d\n",
                state->count_p1, state->count_p2,
                state->count_p3, state->count_p4) < 0)
    {
        perror("dprintf");
        result = -1;
    }

    if (close(fd) == -1)
    {
        perror("close");
        result = -1;
    }

    //zastapienie poprzedniego zapisu
    if (result == 0 && rename(temp, WAREHOUSE_FILE) == -1)
    {
        perror("rename");
        result = -1;
    }

    //usuniecie pliku tymczasowego przy bledzie
    if (result == -1 && unlink(temp) == -1)
    {
        perror("unlink");
    }

    return result;
}

//odczyt stanu magazynu
int load_warehouse(FactoryState *state)
{
    FILE *file = fopen(WAREHOUSE_FILE, "r");

    if (file == NULL)
    {
        if (errno == ENOENT)
        {
            return 0;
        }

        perror("fopen");
        return -1;
    }

    //odczyt zawartosci pliku
    char buffer[128];
    size_t n = fread(buffer, 1, sizeof(buffer), file);
    int result = 0;

    if (ferror(file))
    {
        perror("fread");
        result = -1;
    }

    if (fclose(file) == EOF)
    {
        perror("fclose");
        result = -1;
    }

    if (result == -1)
    {
        return -1;
    }

    //sprawdzenie formatu pliku
    if (n == sizeof(buffer) || memchr(buffer, '\0', n) != NULL)
    {
        fprintf(stderr, "Blad: nieprawidlowy format magazyn.txt.\n");
        return -1;
    }

    buffer[n] = '\0';

    char *p = buffer;
    int counts[4];

    //odczyt czterech liczb
    for (int i = 0; i < 4; i++)
    {
        while (isspace((unsigned char)*p))
        {
            p++;
        }

        char *end;
        errno = 0;

        long value = strtol(p, &end, 10);

        if (end == p || errno == ERANGE ||
            value < 0 || value > 32767 ||
            (*end != '\0' && !isspace((unsigned char)*end)))
        {
            fprintf(stderr, "Blad: nieprawidlowa liczba P%d w magazyn.txt.\n",
                    i + 1);

            return -1;
        }

        counts[i] = (int)value;
        p = end;
    }

    //pominiecie bialych znakow
    while (isspace((unsigned char)*p))
    {
        p++;
    }

    if (*p != '\0')
    {
        fprintf(stderr, "Blad: dodatkowe dane w magazyn.txt.\n");
        return -1;
    }

    //odtworzenie magazynu na kopii
    FactoryState temp = *state;

    temp.count_p1 = counts[0];
    temp.count_p2 = counts[1];
    temp.count_p3 = counts[2];
    temp.count_p4 = counts[3];

    temp.mag_used_units = calculate_warehouse_usage(&temp);

    //sprawdzenie pojemnosci
    if (temp.mag_used_units > state->cap_P)
    {
        fprintf(stderr, "Blad: zapis wymaga %d jednostek, magazyn ma %d.\n",
                temp.mag_used_units, state->cap_P);

        return -1;
    }

    *state = temp;

    return 1;
}