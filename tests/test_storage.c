#include <assert.h>
#include <unistd.h>
#include "storage.h"

#ifdef NDEBUG
#error "Test wymaga aktywnych asercji"
#endif

int main(void)
{
    //osobny katalog testowy
    char dir[] = "test_storage_XXXXXX";

    if (mkdtemp(dir) == NULL || chdir(dir) == -1)
    {
        perror("katalog testowy");
        return EXIT_FAILURE;
    }

    FactoryState state = {0};
    state.cap_P = 27;

    //brak pliku
    assert(load_warehouse(&state) == 0);

    printf("[OK] Brak zapisu\n");

    //przygotowanie magazynu
    state.count_p1 = 3;
    state.count_p4 = 6;
    state.mag_used_units = 21;

    assert(save_warehouse(&state) == 0);

    //odczyt do nowego magazynu
    FactoryState copy = {0};
    copy.cap_P = 27;

    assert(load_warehouse(&copy) == 1);

    assert(copy.count_p1 == 3);
    assert(copy.count_p2 == 0);
    assert(copy.count_p3 == 0);
    assert(copy.count_p4 == 6);
    assert(copy.mag_used_units == 21);

    printf("[OK] Zapis i odczyt 21/27\n");

    //za maly magazyn
    FactoryState small = {0};

    small.cap_P = 8;
    small.count_p1 = 1;
    small.mag_used_units = 1;

    assert(load_warehouse(&small) == -1);

    assert(small.count_p1 == 1);
    assert(small.count_p4 == 0);
    assert(small.mag_used_units == 1);

    printf("[OK] Odrzucono zbyt duzy zapis\n");

    //uszkodzone zapisy
    const char *bad[] = {
        "3 0",
        "1 -2 0 0",
        "abc",
        "1 0 0 0 5"
    };

    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        FILE *file = fopen(WAREHOUSE_FILE, "w");

        assert(file != NULL);
        assert(fputs(bad[i], file) >= 0);
        assert(fclose(file) == 0);

        assert(load_warehouse(&copy) == -1);

        assert(copy.count_p1 == 3);
        assert(copy.count_p2 == 0);
        assert(copy.count_p3 == 0);
        assert(copy.count_p4 == 6);
        assert(copy.mag_used_units == 21);
    }

    printf("[OK] Odrzucono 4 bledne zapisy bez zmiany magazynu\n");

    //sprzatanie
    assert(unlink(WAREHOUSE_FILE) == 0);
    assert(chdir("..") == 0);
    assert(rmdir(dir) == 0);

    return EXIT_SUCCESS;
}