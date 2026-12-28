#include "warehouse.h"

int calculate_warehouse_usage(const FactoryState* state){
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