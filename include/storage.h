#ifndef STORAGE_H
#define STORAGE_H

#include "common.h"

#define WAREHOUSE_FILE "magazyn.txt"

int save_warehouse(const FactoryState *state);
int load_warehouse(FactoryState *state);

#endif