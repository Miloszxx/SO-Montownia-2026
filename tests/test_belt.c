#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "belt.h"

int main(void)
{
    FactoryState state = {0};
    BeltItem item;

    state.belt_K = 3;
    state.belt_M = 20;

    assert(take_from_belt(&state, &item) == 0);

    printf("[OK] Pusta tasma\n");

    assert(put_on_belt(&state, 2, MASS_S2) == 1);
    assert(put_on_belt(&state, 2, MASS_S2) == 1);

    assert(put_on_belt(&state, 1, MASS_S1) == 0);

    assert(state.belt_count == 2);
    assert(state.belt_current_mass == 16);

    printf("[OK] Ograniczenie masy\n");

    assert(take_from_belt(&state, &item) == 1);

    assert(item.station_id == 2);
    assert(item.mass == MASS_S2);
    assert(state.belt_current_mass == 8);

    printf("[OK] Pobranie produktu\n");

    assert(put_on_belt(&state, 1, MASS_S1) == 1);
    assert(state.belt_tail == 0);

    assert(put_on_belt(&state, 1, MASS_S1) == 1);
    assert(state.belt_current_mass == 20);

    printf("[OK] Zawijanie indeksu tail\n");


    assert(take_from_belt(&state, &item) == 1);
    assert(item.station_id == 2);

    assert(take_from_belt(&state, &item) == 1);
    assert(item.station_id == 1);
    assert(state.belt_head == 0);

    assert(take_from_belt(&state, &item) == 1);
    assert(item.station_id == 1);

    assert(state.belt_count == 0);
    assert(state.belt_current_mass == 0);

    printf("[OK] Kolejnosc FIFO i zawijanie indeksu head\n");

    FactoryState second = {0};

    second.belt_K = 4;
    second.belt_M = 30;

    for (int i = 0; i < 4; i++)
    {
        assert(put_on_belt(&second, 1, MASS_S1) == 1);
    }

    assert(put_on_belt(&second, 1, MASS_S1) == 0);

    assert(second.belt_count == 4);
    assert(second.belt_current_mass == 24);

    printf("[OK] Ograniczenie liczby miejsc\n");

    printf("\nWszystkie testy tasmy zakonczone sukcesem.\n");

    return EXIT_SUCCESS;
}