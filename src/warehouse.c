#include "warehouse.h"
#include "ipc_utils.h"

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

int calculate_missing_units(const FactoryState *state, int station_id)
{
    int missing = 0;

    if (station_id == 1)
    {
        if (state->count_p1 == 0)
            missing += MASS_P1;

        if (state->count_p2 == 0)
            missing += MASS_P2;

        if (state->count_p3 == 0)
            missing += MASS_P3;
    }
    else if (station_id == 2)
    {
        if (state->count_p2 == 0)
            missing += MASS_P2;

        if (state->count_p3 == 0)
            missing += MASS_P3;

        if (state->count_p4 == 0)
            missing += MASS_P4;
    }
    else
    {
        return -1;
    }

    return missing;
}

bool can_accept_delivery(const FactoryState *state, int part_type)
{
    if (state->stop_warehouse)
    {
        return false;
    }

    //symulacja dostawy
    FactoryState temp = *state;

    switch (part_type)
    {
    case 1:
        temp.count_p1++;
        break;

    case 2:
        temp.count_p2++;
        break;

    case 3:
        temp.count_p3++;
        break;

    case 4:
        temp.count_p4++;
        break;

    default:
        return false;
    }

    temp.mag_used_units = calculate_warehouse_usage(&temp);

    int free_space = temp.cap_P - temp.mag_used_units;

    if (free_space < 0)
    {
        return false;
    }

    //oba stanowiska zamkniete
    if (state->stop_s1 && state->stop_s2)
    {
        return true;
    }

    //pracuje tylko s2
    if (state->stop_s1)
    {
        return part_type != 1 &&
               calculate_missing_units(&temp, 2) <= free_space;
    }

    //pracuje tylko s1
    if (state->stop_s2)
    {
        return part_type != 4 &&
               calculate_missing_units(&temp, 1) <= free_space;
    }

    //oba stanowiska pracuja
    int needed_s1 = calculate_missing_units(&temp, 1);
    int needed_s2 = calculate_missing_units(&temp, 2);

    return needed_s1 <= free_space || needed_s2 <= free_space;
}

int notify_waiting_suppliers(FactoryState *state, int semid)
{
    for (int i = 0; i < SUPPLIER_COUNT; i++)
    {
        if (!state->supplier_waiting[i])
            continue;

        int part_type = i + 1;

        if (!state->stop_warehouse && !can_accept_delivery(state, part_type))
            continue;

        int ready_sem = SEM_P1_READY + i;

        if (semaphore_operation(semid, ready_sem, +1) == -1)
            return -1;

        state->supplier_waiting[i] = false;
    }

    return 0;
}

//zwalnianie miejsca dla aktywnego stanowiska
void make_room_for_station(FactoryState *state, int station)
{
    while (state->cap_P - state->mag_used_units <
           calculate_missing_units(state, station))
    {
        int part;

        //zwrot niepotrzebnych czesci
        if (station == 1 && state->count_p4 > 0)
            part = 4;
        else if (station == 2 && state->count_p1 > 0)
            part = 1;

        //zwrot nadmiarowych czesci
        else if (state->count_p2 > 1)
            part = 2;
        else if (state->count_p3 > 1)
            part = 3;
        else if (station == 1 && state->count_p1 > 1)
            part = 1;
        else if (station == 2 && state->count_p4 > 1)
            part = 4;
        else
            break;

        switch (part)
        {
        case 1:
            state->count_p1--;
            break;

        case 2:
            state->count_p2--;
            break;

        case 3:
            state->count_p3--;
            break;

        case 4:
            state->count_p4--;
            break;
        }

        state->mag_used_units = calculate_warehouse_usage(state);

        printf("Magazyn: zwrot 1 sztuki P%d. Zajetosc: %d/%d\n",
               part, state->mag_used_units, state->cap_P);
    }
}