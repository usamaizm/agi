#ifndef DRIVE_H
#define DRIVE_H

#include "module.h"

#define MAX_DRIVES 12

typedef enum {
    APPETITE_HUNGER,
    APPETITE_THIRST,
    APPETITE_SLEEP,
    APPETITE_CURIOSITY,
    APPETITE_AFFILIATION,
    APPETITE_ACHIEVEMENT,
    APPETITE_POWER,
    APPETITE_SECURITY,
    APPETITE_EXPLORATION,
    APPETITE_CREATION,
    APPETITE_REDUCTION,
    APPETITE_AUTONOMY
} AppType;

typedef struct {
    AppType type;
    char name[32];
    float current;
    float target;
    float threshold;
    float decay;
    int active;
} AppDrive;

/* Slots are indexed by AppType; drive_count counts active slots, not a prefix. */
typedef struct {
    AppDrive drives[MAX_DRIVES];
    int drive_count;
    float total_urgency;
} DriveState;

void drive_init(void* state);
void drive_run(void* state);
void drive_cleanup(void* state);

/* Update an active drive slot; inactive or out-of-range types are ignored. */
void drive_update(DriveState* d, AppType type, float value);
float drive_get_urgency(DriveState* d);
AppType drive_get_strongest(DriveState* d);
const char* drive_get_name(AppType type);

DriveState* drive_module_state(void);
Module* drive_module(void);

#endif