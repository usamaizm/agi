#ifndef KERNEL_H
#define KERNEL_H

#include "module.h"
#include <stddef.h>

typedef struct {
    long tick;
    long uptime;
    int active_modules;
    int message_count;
    float cpu_usage;
    char last_error[64];
    int shutdown_requested;
} KernelState;

void kernel_init(void* state);
void kernel_run(void* state);
void kernel_cleanup(void* state);

int kernel_register_module(KernelState* k, const char* name, int priority);
int kernel_send_message(KernelState* k, const char* from, const char* to, const void* data, size_t size);
void kernel_shutdown(KernelState* k);

KernelState* kernel_module_state(void);
Module* kernel_get_module(void);

#endif