#ifndef MODULE_SERVER_H
#define MODULE_SERVER_H

#include "kernel.h"
#include "module_registry.h"

/*
 * module_server — the production registration entry point.
 *
 * init.c registers every compiled module through
 * module_server_register_all() exactly once; `agi doctor` reports
 * module_server_status() without registering anything (doctor is a
 * read-only process). Registration is idempotent: a second call
 * returns the recorded failure count instead of registering the
 * same modules again.
 */

#define MSEND(to_module, data, size) kernel_send(0, to_module, data, size, MSG_REQUEST)
#define MBROADCAST(data, size) kernel_broadcast(0, data, size)

typedef struct {
    int declared_modules;      /* MOD_COUNT compiled into this build */
    int registered_modules;    /* modules currently in the kernel table */
    int registration_attempted; /* module_server_register_all() ran */
    int registration_failures; /* failures recorded by that attempt */
} ModuleServerStatus;

/* Register all modules once. Returns the number of registration
 * failures (0 = every declared module registered). Later calls
 * return the recorded count without re-registering. */
int module_server_register_all(void);

/* Fill *out with the measured registration state. NULL is ignored. */
void module_server_status(ModuleServerStatus *out);

/* Legacy void wrapper kept for source compatibility. */
void register_all_modules(void);

#endif
