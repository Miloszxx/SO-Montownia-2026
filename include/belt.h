#ifndef BELT_H
#define BELT_H

#include "common.h"

bool can_put_on_belt(const FactoryState *state, int mass);
int put_on_belt(FactoryState *state, int station_id, int mass);
int take_from_belt(FactoryState *state, BeltItem *item);

#endif