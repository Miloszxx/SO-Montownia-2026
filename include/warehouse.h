#ifndef WAREHOUSE_H
#define WAREHOUSE_H
#include "common.h"

int calculate_warehouse_usage(const FactoryState* state);
bool can_assemble(const FactoryState *state, int station_id);
int take_components(FactoryState *state, int station_id);
int calculate_missing_units(const FactoryState *state, int station_id);
bool can_accept_delivery(const FactoryState *state, int part_type);

#endif