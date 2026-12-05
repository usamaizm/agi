#include "kernel.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static KernelState kernel_state;
static Module kernel_mod;

void kernel_init(void* state) {
    KernelState* k = (KernelState*)state;
    k->tick = 0;
    k->uptime = time(NULL);
    k->active_modules = 0;
    k->message_count = 0;
    k->cpu_usage = 0.0f;
    k->last_error[0] = '\0';
    k->shutdown_requested = 0;
    printf("[Kernel] Initialized\n");
}

void kernel_run(void* state) {
    KernelState* k = (KernelState*)state;
    k->tick++;
    if (k->tick % 100 == 0) {
        k->cpu_usage = (float)(rand() % 30 + 10) / 100.0f;
    }
}

void kernel_cleanup(void* state) {
    (void)state;
    printf("[Kernel] Shutdown complete\n");
}

int kernel_register_module(KernelState* k, const char* name, int priority) {
    (void)k; (void)name; (void)priority;
    return 0;
}

int kernel_send_message(KernelState* k, const char* from, const char* to, const void* data, size_t size) {
    if (!k) return -1;
    (void)from; (void)to; (void)data; (void)size;
    k->message_count++;
    return 0;
}

void kernel_shutdown(KernelState* k) {
    k->shutdown_requested = 1;
}

KernelState* kernel_module_state(void) {
    return &kernel_state;
}

Module* kernel_get_module(void) {
    module_create(&kernel_mod, "kernel", &kernel_state, kernel_init, kernel_run, kernel_cleanup);
    return &kernel_mod;
}