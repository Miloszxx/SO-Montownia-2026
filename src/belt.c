#include "belt.h"

bool can_put_on_belt(const FactoryState *state, int mass){
    if (state->belt_count<state->belt_K && state->belt_current_mass+mass<=state->belt_M){
        return true;
    }
    return false;
}

int put_on_belt(FactoryState *state, int station_id, int mass)
{
    if (!can_put_on_belt(state, mass))
    {
        return 0;
    }

    state->belt[state->belt_tail].station_id = station_id;

    state->belt[state->belt_tail].mass = mass;

    state->belt_tail = (state->belt_tail + 1) % state->belt_K;

    state->belt_count++;

    state->belt_current_mass+=mass;

    return 1;
}

int take_from_belt(FactoryState *state, BeltItem *item)
{
    if (state->belt_count == 0)
    {
        return 0;
    }

    *item = state->belt[state->belt_head];

    state->belt_head = (state->belt_head + 1) % state->belt_K;

    state->belt_count--;

    state->belt_current_mass-=item->mass;

    return 1;
}


