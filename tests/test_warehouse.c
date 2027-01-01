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

    FactoryState warehouse = {0};

    warehouse.cap_P = 8;
    warehouse.count_p2 = 1;
    warehouse.count_p4 = 1;

    warehouse.mag_used_units = calculate_warehouse_usage(&warehouse);

    assert(warehouse.mag_used_units == 5);

    assert(!can_accept_delivery(&warehouse, 1));

    assert(!can_accept_delivery(&warehouse, 2));

    assert(can_accept_delivery(&warehouse, 3));

    assert(!can_accept_delivery(&warehouse, 4));

    assert(!can_accept_delivery(&warehouse, 5));

    assert(warehouse.count_p1 == 0);
    assert(warehouse.count_p2 == 1);
    assert(warehouse.count_p3 == 0);
    assert(warehouse.count_p4 == 1);
    assert(warehouse.mag_used_units == 5);

    printf("[OK] Sprawdzanie mozliwosci przyjecia dostawy\n");

    return 0;
}