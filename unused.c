#include "unused.h"
#include <stdio.h>
#include <string.h>

int unused_referenced_fn(int x) {
    return x * 2;
}

UNUSED static int unused_static_fn(int x) {
    return x * 3;
}

USED static int used_in_linker_fn(int x) {
    return x * 4;
}

void unused_init(void* state) {
    UnusedState* us = (UnusedState*)state;
    us->unreferenced_count = 0;
    us->referenced_count = 0;
    us->total_decls = 0;
    us->last_label[0] = '\0';
}

void unused_run(void* state) {
    UnusedState* us = (UnusedState*)state;

    int r1 = unused_referenced_fn(5);
    us->referenced_count++;
    us->total_decls = 3;

    int r2 = used_in_linker_fn(10);
    us->referenced_count++;

    strncpy(us->last_label, "referenced_fn", sizeof(us->last_label) - 1);
    us->last_label[sizeof(us->last_label) - 1] = '\0';

    printf("[unused] referenced_fn(5)=%d used_in_linker_fn(10)=%d\n", r1, r2);
    printf("[unused] %d decls: %d referenced, %d unreferenced\n",
           us->total_decls, us->referenced_count,
           us->total_decls - us->referenced_count);
    printf("[unused] note: unused_static_fn won't warn due to UNUSED attr\n");
}

void unused_cleanup(void* state) {
    (void)state;
}

static UnusedState unused_state = {0};

UnusedState* unused_module_state(void) {
    return &unused_state;
}

Module* unused_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "unused", &unused_state,
                      unused_init, unused_run, unused_cleanup);
    }
    return &m;
}
