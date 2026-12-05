#ifndef AGI_H
#define AGI_H

#include "module.h"
#include <time.h>
#include <stdbool.h>

#define AGI_VERSION "0.1.0"
#define AGI_NAME "Modular AGI"

typedef struct {
    const char* name;
    const char* version;
    time_t start_time;
    int tick_count;
    float total_score;
    int module_count;
    bool running;
} AGIConfig;

int agi_entry_point(int argc, char* argv[]);
void agi_init(AGIConfig* cfg);
void agi_shutdown(AGIConfig* cfg);
const char* agi_get_version(void);
const char* agi_get_name(void);
double agi_get_uptime(AGIConfig* cfg);

#endif
