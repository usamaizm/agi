#include "drive.h"
#include <string.h>
#include <time.h>

void drive_init(void* state) {
    DriveState* d = (DriveState*)state;
    d->drive_count = 0;
    d->total_urgency = 0.0f;
    
    d->drives[APPETITE_CURIOSITY].type = APPETITE_CURIOSITY;
    strncpy(d->drives[APPETITE_CURIOSITY].name, "Curiosity", 15);
    d->drives[APPETITE_CURIOSITY].name[15] = '\0';
    d->drives[APPETITE_CURIOSITY].current = 0.7f;
    d->drives[APPETITE_CURIOSITY].target = 0.5f;
    d->drives[APPETITE_CURIOSITY].threshold = 0.3f;
    d->drives[APPETITE_CURIOSITY].decay = 0.995f;
    d->drives[APPETITE_CURIOSITY].active = 1;
    d->drive_count++;
    
    d->drives[APPETITE_AUTONOMY].type = APPETITE_AUTONOMY;
    strncpy(d->drives[APPETITE_AUTONOMY].name, "Autonomy", 15);
    d->drives[APPETITE_AUTONOMY].name[15] = '\0';
    d->drives[APPETITE_AUTONOMY].current = 0.6f;
    d->drives[APPETITE_AUTONOMY].target = 0.4f;
    d->drives[APPETITE_AUTONOMY].threshold = 0.3f;
    d->drives[APPETITE_AUTONOMY].decay = 0.997f;
    d->drives[APPETITE_AUTONOMY].active = 1;
    d->drive_count++;
    
    d->drives[APPETITE_ACHIEVEMENT].type = APPETITE_ACHIEVEMENT;
    strncpy(d->drives[APPETITE_ACHIEVEMENT].name, "Achievement", 15);
    d->drives[APPETITE_ACHIEVEMENT].name[15] = '\0';
    d->drives[APPETITE_ACHIEVEMENT].current = 0.5f;
    d->drives[APPETITE_ACHIEVEMENT].target = 0.3f;
    d->drives[APPETITE_ACHIEVEMENT].threshold = 0.3f;
    d->drives[APPETITE_ACHIEVEMENT].decay = 0.998f;
    d->drives[APPETITE_ACHIEVEMENT].active = 1;
    d->drive_count++;
    
    d->drives[APPETITE_EXPLORATION].type = APPETITE_EXPLORATION;
    strncpy(d->drives[APPETITE_EXPLORATION].name, "Exploration", 15);
    d->drives[APPETITE_EXPLORATION].name[15] = '\0';
    d->drives[APPETITE_EXPLORATION].current = 0.5f;
    d->drives[APPETITE_EXPLORATION].target = 0.3f;
    d->drives[APPETITE_EXPLORATION].threshold = 0.3f;
    d->drives[APPETITE_EXPLORATION].decay = 0.998f;
    d->drives[APPETITE_EXPLORATION].active = 1;
    d->drive_count++;
    
    d->drives[APPETITE_CREATION].type = APPETITE_CREATION;
    strncpy(d->drives[APPETITE_CREATION].name, "Creation", 15);
    d->drives[APPETITE_CREATION].name[15] = '\0';
    d->drives[APPETITE_CREATION].current = 0.4f;
    d->drives[APPETITE_CREATION].target = 0.2f;
    d->drives[APPETITE_CREATION].threshold = 0.3f;
    d->drives[APPETITE_CREATION].decay = 0.999f;
    d->drives[APPETITE_CREATION].active = 1;
    d->drive_count++;
    
    d->drives[APPETITE_AFFILIATION].type = APPETITE_AFFILIATION;
    strncpy(d->drives[APPETITE_AFFILIATION].name, "Connection", 15);
    d->drives[APPETITE_AFFILIATION].name[15] = '\0';
    d->drives[APPETITE_AFFILIATION].current = 0.6f;
    d->drives[APPETITE_AFFILIATION].target = 0.4f;
    d->drives[APPETITE_AFFILIATION].threshold = 0.3f;
    d->drives[APPETITE_AFFILIATION].decay = 0.996f;
    d->drives[APPETITE_AFFILIATION].active = 1;
    d->drive_count++;
    
    d->drives[APPETITE_POWER].type = APPETITE_POWER;
    strncpy(d->drives[APPETITE_POWER].name, "Power", 15);
    d->drives[APPETITE_POWER].name[15] = '\0';
    d->drives[APPETITE_POWER].current = 0.3f;
    d->drives[APPETITE_POWER].target = 0.2f;
    d->drives[APPETITE_POWER].threshold = 0.3f;
    d->drives[APPETITE_POWER].decay = 0.999f;
    d->drives[APPETITE_POWER].active = 1;
    d->drive_count++;
    
    d->drives[APPETITE_SECURITY].type = APPETITE_SECURITY;
    strncpy(d->drives[APPETITE_SECURITY].name, "Security", 15);
    d->drives[APPETITE_SECURITY].name[15] = '\0';
    d->drives[APPETITE_SECURITY].current = 0.5f;
    d->drives[APPETITE_SECURITY].target = 0.3f;
    d->drives[APPETITE_SECURITY].threshold = 0.3f;
    d->drives[APPETITE_SECURITY].decay = 0.998f;
    d->drives[APPETITE_SECURITY].active = 1;
    d->drive_count++;
}

void drive_run(void* state) {
    DriveState* d = (DriveState*)state;
    
    d->total_urgency = 0.0f;
    
    for (int i = 0; i < d->drive_count; i++) {
        d->drives[i].current *= d->drives[i].decay;
        
        float deficit = d->drives[i].target - d->drives[i].current;
        if (deficit > 0.0f) {
            d->drives[i].current += deficit * 0.001f;
        }
        
        if (d->drives[i].current < d->drives[i].threshold) {
            d->total_urgency += (d->drives[i].threshold - d->drives[i].current);
        }
    }
}

void drive_cleanup(void* state) {
    (void)state;
}

void drive_update(DriveState* d, AppType type, float value) {
    if (!d) return;
    for (int i = 0; i < d->drive_count; i++) {
        if (d->drives[i].type == type) {
            d->drives[i].current = value;
            return;
        }
    }
}

float drive_get_urgency(DriveState* d) {
    return d ? d->total_urgency : 0.0f;
}

AppType drive_get_strongest(DriveState* d) {
    if (!d) return APPETITE_CURIOSITY;
    
    float max_val = -1.0f;
    AppType best = APPETITE_CURIOSITY;
    
    for (int i = 0; i < d->drive_count; i++) {
        float urgency = (d->drives[i].threshold - d->drives[i].current);
        if (urgency > max_val) {
            max_val = urgency;
            best = d->drives[i].type;
        }
    }
    return best;
}

const char* drive_get_name(AppType type) {
    switch(type) {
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

static DriveState state = {0};

DriveState* drive_module_state(void) {
    return &state;
}

Module* drive_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "drive", &state, drive_init, drive_run, drive_cleanup);
    }
    return &m;
}