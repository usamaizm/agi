#include "cleanup.h"
#include "context.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static CleanupState cleanup_state;
static Module cleanup_mod;

void cleanup_init(void* state) {
    CleanupState* c = (CleanupState*)state;
    c->target_count = 0;
    c->last_type = CLEAN_NONE;
    c->bytes_freed = 0;
    c->dry_run = 0;
    printf("[Cleanup] Initialized\n");
}

void cleanup_run(void* state) {
    CleanupState* c = (CleanupState*)state;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;

    for (int i = 0; i < c->target_count; i++) {
        if (c->targets[i].auto_clean) {
            time_t age = time(NULL) - c->targets[i].last_cleaned;
            if (age > 600) {
                cleanup_execute(c, c->last_type);
                emit_action(ctx, 1, 0.15f, 37);
                break;
            }
        }
    }
}

void cleanup_cleanup(void* state) {
    (void)state;
    printf("[Cleanup] Freed %ld bytes\n", cleanup_state.bytes_freed);
}

int cleanup_add_target(CleanupState* c, const char* path, int auto_clean) {
    if (c->target_count >= MAX_CLEANUP_TASKS) return -1;
    CleanupTarget* t = &c->targets[c->target_count++];
    strncpy(t->path, path, 63);
    t->path[63] = '\0';
    t->size = 0;
    t->last_cleaned = 0;
    t->auto_clean = auto_clean;
    return 0;
}

int cleanup_execute(CleanupState* c, CleanupType type) {
    c->last_type = type;
    long freed = 0;
    for (int i = 0; i < c->target_count; i++) {
        if (!c->dry_run) {
            freed += c->targets[i].size;
            c->targets[i].last_cleaned = time(NULL);
        }
    }
    c->bytes_freed += freed;
    printf("[Cleanup] Executed type %d, freed %ld bytes\n", type, freed);
    return 0;
}

void cleanup_set_dry_run(CleanupState* c, int dry_run) {
    c->dry_run = dry_run;
}

CleanupState* cleanup_module_state(void) {
    return &cleanup_state;
}

Module* cleanup_module(void) {
    module_create(&cleanup_mod, "cleanup", &cleanup_state, cleanup_init, cleanup_run, cleanup_cleanup);
    return &cleanup_mod;
}