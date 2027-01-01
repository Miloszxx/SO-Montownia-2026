#include <assert.h>
#include <stdio.h>
#include "warehouse.h"

int main(void)
{
    FactoryState state = {0};

    assert(calculate_missing_units(&state, 1) == 6);
    assert(calculate_missing_units(&state, 2) == 8);


    state.count_p2 = 1;
    state.count_p4 = 1;

    assert(calculate_missing_units(&state, 1) == 4);
    assert(calculate_missing_units(&state, 2) == 3);


    state.count_p3 = 1;

    assert(calculate_missing_units(&state, 1) == 1);
    assert(calculate_missing_units(&state, 2) == 0);


    state.count_p1 = 2;
    state.count_p4 = 0;

    assert(calculate_missing_units(&state, 1) == 0);
    assert(calculate_missing_units(&state, 2) == 3);


    assert(calculate_missing_units(&state, 3) == -1);

    printf("[OK] Obliczanie brakujacych jednostek magazynowych\n");

    return 0;
}