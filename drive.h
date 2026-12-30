#ifndef DRIVE_H
#define DRIVE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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
    float current;    /* -1 = unreported */
    float target;     /* -1 = unreported */
    float threshold;  /* -1 = unreported */
    float decay;      /* -1 = unreported */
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

/* Update an active drive slot with exactly a finite 0..1
 * value; inactive/out-of-range types and any other value
 * record nothing. Total urgency stays exact. */
void drive_update(DriveState* d, AppType type, float value);
/* Exact total urgency; -1 on NULL. */
float drive_get_urgency(DriveState* d);
/* Strongest active drive, or (AppType)-1 when none is
 * active instead of inventing curiosity. */
AppType drive_get_strongest(DriveState* d);
const char* drive_get_name(AppType type);

/* Binary MSG_NOTIFY payload: records the producer-reported
 * drive slot exactly. Type is an AppType, name zero-padded
 * and non-empty, current/target/threshold/decay each -1
 * (unreported) or finite 0..1, active exactly 0 or 1; an
 * active slot must report all four values. Drive count
 * and total urgency stay exact; nothing decays or is
 * satisfied by message. */
typedef struct {
    int32_t type;
    char name[32];
    float current;
    float target;
    float threshold;
    float decay;
    int32_t active;
} DriveReportMsg;

/* Real handler (dummy-handler tranche 39): MSG_NOTIFY
 * DriveReportMsg records the producer-reported slot
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
#define DRIVE_CMD_MAGIC 0x44525631u
typedef enum { DRIVE_CMD_UPDATE=1 } DriveCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t type; float value; } DriveCmdMsg;
/* Tranche 5: MSG_REQUEST update of an active drive slot, finite 0..1;
 * urgency recomputed exactly by drive_update. Remote rejects. */
int drive_handle_message(const Message* msg);

DriveState* drive_module_state(void);
Module* drive_module(void);

#endif
