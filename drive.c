#include "drive.h"

#include <math.h>
#include <string.h>

static int drive_unit_or_unreported(float value) {
    return value == -1.0f ||
           (isfinite(value) && value >= 0.0f && value <= 1.0f);
}

/* Drive count and total urgency are exact after every
 * recorded change, not only after a tick. */
static void drive_recount(DriveState* d) {
    d->drive_count = 0;
    d->total_urgency = 0.0f;
    for (int i = 0; i < MAX_DRIVES; i++) {
        const AppDrive* drive = &d->drives[i];
        if (!drive->active) continue;
        d->drive_count++;
        if (drive->threshold > drive->current) {
            d->total_urgency += drive->threshold - drive->current;
        }
    }
}

void drive_init(void* state) {
    DriveState* d = (DriveState*)state;
    if (!d) return;

    /* Declared appetite classification only: every slot is
     * named, none is active, and no current/target/
     * threshold/decay value is invented. */
    memset(d, 0, sizeof(*d));
    for (int i = 0; i < MAX_DRIVES; i++) {
        AppDrive* drive = &d->drives[i];
        drive->type = (AppType)i;
        strcpy(drive->name, drive_get_name((AppType)i));
        drive->current = -1.0f;
        drive->target = -1.0f;
        drive->threshold = -1.0f;
        drive->decay = -1.0f;
        drive->active = 0;
    }
    drive_recount(d);
}

void drive_run(void* state) {
    /* Ticking decays nothing and satisfies nothing; total
     * urgency is recomputed exactly from recorded slots. */
    DriveState* d = (DriveState*)state;
    if (!d) return;
    drive_recount(d);
}

void drive_cleanup(void* state) {
    drive_init(state);
}

void drive_update(DriveState* d, AppType type, float value) {
    if (!d || type < 0 || type >= MAX_DRIVES ||
        !isfinite(value) || value < 0.0f || value > 1.0f) {
        return;
    }
    AppDrive* drive = &d->drives[type];
    if (!drive->active) return;
    drive->current = value;
    drive_recount(d);
}

float drive_get_urgency(DriveState* d) {
    return d ? d->total_urgency : -1.0f;
}

AppType drive_get_strongest(DriveState* d) {
    if (!d) return (AppType)-1;

    float max_val = -1.0f;
    AppType best = (AppType)-1;

    for (int i = 0; i < MAX_DRIVES; i++) {
        const AppDrive* drive = &d->drives[i];
        if (!drive->active) continue;

        float urgency = drive->threshold - drive->current;
        if (urgency > max_val) {
            max_val = urgency;
            best = drive->type;
        }
    }
    return best;
}

const char* drive_get_name(AppType type) {
    switch (type) {
        case APPETITE_HUNGER: return "Hunger";
        case APPETITE_THIRST: return "Thirst";
        case APPETITE_SLEEP: return "Sleep";
        case APPETITE_CURIOSITY: return "Curiosity";
        case APPETITE_AFFILIATION: return "Connection";
        case APPETITE_ACHIEVEMENT: return "Achievement";
        case APPETITE_POWER: return "Power";
        case APPETITE_SECURITY: return "Security";
        case APPETITE_EXPLORATION: return "Exploration";
        case APPETITE_CREATION: return "Creation";
        case APPETITE_REDUCTION: return "Reduction";
        case APPETITE_AUTONOMY: return "Autonomy";
        default: return "Unknown";
    }
}

static DriveState drive_state = {0};

int drive_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(DriveReportMsg)) {
        return -1;
    }
    DriveReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    size_t i = 0;
    while (i < sizeof(payload.name) && payload.name[i] != '\0') i++;
    int name_ok = i > 0 && i < sizeof(payload.name);
    if (name_ok) {
        for (i++; i < sizeof(payload.name); i++) {
            if (payload.name[i] != '\0') name_ok = 0;
        }
    }
    if (!name_ok || payload.type < 0 || payload.type >= MAX_DRIVES ||
        !drive_unit_or_unreported(payload.current) ||
        !drive_unit_or_unreported(payload.target) ||
        !drive_unit_or_unreported(payload.threshold) ||
        !drive_unit_or_unreported(payload.decay) ||
        (payload.active != 0 && payload.active != 1) ||
        (payload.active &&
         (payload.current < 0.0f || payload.target < 0.0f ||
          payload.threshold < 0.0f || payload.decay < 0.0f))) {
        return -1;
    }
    AppDrive* drive = &drive_state.drives[payload.type];
    memset(drive, 0, sizeof(*drive));
    drive->type = (AppType)payload.type;
    memcpy(drive->name, payload.name, sizeof(drive->name));
    drive->current = payload.current;
    drive->target = payload.target;
    drive->threshold = payload.threshold;
    drive->decay = payload.decay;
    drive->active = payload.active;
    drive_recount(&drive_state);
    return 0;
}

DriveState* drive_module_state(void) {
    return &drive_state;
}

Module* drive_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "drive", &drive_state, drive_init, drive_run, drive_cleanup);
    }
    return &m;
}
