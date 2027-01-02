#ifndef COMMON_H
#define COMMON_H
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>

#define IPC_PERMS 0600

#define MASS_P1 1
#define MASS_P2 2
#define MASS_P3 3
#define MASS_P4 3

// masa gotowych produktow z stanowisk
#define MASS_S1 (MASS_P1 + MASS_P2 + MASS_P3)
#define MASS_S2 (MASS_P2 + MASS_P3 + MASS_P4)

#define SUPPLIER_COUNT 4
#define WORKER_COUNT 2

#define MAX_BELT_SIZE 1000
#define FTOK_PATH "."
#define PROJ_ID_SHM 10
#define PROJ_ID_SEM 20

#define MAX_DELIVERY_DELAY 3

enum SemIndex
{
    SEM_MUTEX,
    SEM_S1_READY,
    SEM_S2_READY,
    SEM_BELT_SPACE,
    SEM_BELT_MASS,
    SEM_BELT_ITEMS,
    SEM_RAMP,
    SEM_P1_READY,
    SEM_P2_READY,
    SEM_P3_READY,
    SEM_P4_READY,
    SEM_COUNT
};

typedef struct
{
    int station_id;
    int mass;
} BeltItem;

typedef struct
{
    int cap_P;
    int belt_K;
    int belt_M;

    int truck_L;
    int trucks_N;

    int tick_ms;

    int count_p1;
    int count_p2;
    int count_p3;
    int count_p4;
    int mag_used_units;

    BeltItem belt[MAX_BELT_SIZE];
    int belt_count;
    int belt_current_mass;
    int belt_head;
    int belt_tail;

    bool stop_warehouse;
    bool stop_s1;
    bool stop_s2;
    bool save_requested;

    int partial_truck;
    bool force_truck_leave;

    bool s1_waiting;
    bool s2_waiting;
    bool deliveries_finished;

    bool production_finished;

    int total_produced;

    bool supplier_waiting[SUPPLIER_COUNT];

} FactoryState;

#endif