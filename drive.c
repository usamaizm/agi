#include "drive.h"

#include <stdio.h>
#include <string.h>

static void configure_drive(DriveState* d, AppType type, const char* name,
                            float current, float target, float threshold, float decay) {
    if (!d || (unsigned)type >= MAX_DRIVES || !name) return;

    AppDrive* drive = &d->drives[type];
    if (!drive->active) d->drive_count++;

    drive->type = type;
    snprintf(drive->name, sizeof(drive->name), "%s", name);
    drive->current = current;
    drive->target = target;
    drive->threshold = threshold;
    drive->decay = decay;
    drive->active = 1;
}

void drive_init(void* state) {
    DriveState* d = (DriveState*)state;
    if (!d) return;

    memset(d, 0, sizeof(*d));
    configure_drive(d, APPETITE_CURIOSITY, "Curiosity", 0.7f, 0.5f, 0.3f, 0.995f);
    configure_drive(d, APPETITE_AUTONOMY, "Autonomy", 0.6f, 0.4f, 0.3f, 0.997f);
    configure_drive(d, APPETITE_ACHIEVEMENT, "Achievement", 0.5f, 0.3f, 0.3f, 0.998f);
    configure_drive(d, APPETITE_EXPLORATION, "Exploration", 0.5f, 0.3f, 0.3f, 0.998f);
    configure_drive(d, APPETITE_CREATION, "Creation", 0.4f, 0.2f, 0.3f, 0.999f);
    configure_drive(d, APPETITE_AFFILIATION, "Connection", 0.6f, 0.4f, 0.3f, 0.996f);
    configure_drive(d, APPETITE_POWER, "Power", 0.3f, 0.2f, 0.3f, 0.999f);
    configure_drive(d, APPETITE_SECURITY, "Security", 0.5f, 0.3f, 0.3f, 0.998f);
}

void drive_run(void* state) {
    DriveState* d = (DriveState*)state;
    if (!d) return;

    d->total_urgency = 0.0f;

    for (int i = 0; i < MAX_DRIVES; i++) {
        AppDrive* drive = &d->drives[i];
        if (!drive->active) continue;

        drive->current *= drive->decay;

        float deficit = drive->target - drive->current;
        if (deficit > 0.0f) {
            drive->current += deficit * 0.001f;
        }

        if (drive->current < drive->threshold) {
            d->total_urgency += drive->threshold - drive->current;
        }
    }
}

void drive_cleanup(void* state) {
    (void)state;
}

void drive_update(DriveState* d, AppType type, float value) {
    if (!d || type < 0 || type >= MAX_DRIVES) return;

    AppDrive* drive = &d->drives[type];
    if (drive->active) {
        drive->current = value;
    }
}

float drive_get_urgency(DriveState* d) {
    return d ? d->total_urgency : 0.0f;
}

AppType drive_get_strongest(DriveState* d) {
    if (!d) return APPETITE_CURIOSITY;

    float max_val = -1.0f;
    AppType best = APPETITE_CURIOSITY;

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
