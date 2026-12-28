#include "warehouse.h"

int calculate_warehouse_usage(const FactoryState *state)
{
    return MASS_P1 * state->count_p1 + MASS_P2 * state->count_p2 + MASS_P3 * state->count_p3 + MASS_P4 * state->count_p4;
}

bool can_assemble(const FactoryState *state, int station_id)
{
    switch (station_id)
    {
    case 1:
        return state->count_p1 > 0 &&
               state->count_p2 > 0 &&
               state->count_p3 > 0;

    case 2:
        return state->count_p2 > 0 &&
               state->count_p3 > 0 &&
               state->count_p4 > 0;

    default:
        return false;
    }
}

int take_components(FactoryState *state, int station_id)
{
    if (!can_assemble(state, station_id))
    {
        return 0;
    }

    int mass;

    switch (station_id)
    {
    case 1:

        state->count_p1--;
        state->count_p2--;
        state->count_p3--;
        mass = MASS_S1;
        break;

    case 2:
        state->count_p2--;
        state->count_p3--;
        state->count_p4--;
        mass = MASS_S2;
        break;

    default:
        return -1;
    }

    state->mag_used_units = calculate_warehouse_usage(state);

    return mass;
}