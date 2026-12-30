#include "module_server.h"

#include <stdio.h>

static int registration_attempted;
static int registration_failures;

int module_server_register_all(void) {
    if (registration_attempted) return registration_failures;
    registration_attempted = 1;
    registration_failures = module_registry_register_all();
    if (registration_failures == 0) {
        printf("[ModuleServer] Registered all modules.\n");
    } else {
        fprintf(stderr,
                "[ModuleServer] Registration incomplete: %d failure(s).\n",
                registration_failures);
    }
    return registration_failures;
}

void module_server_status(ModuleServerStatus *out) {
    if (!out) return;
    out->declared_modules = MOD_COUNT;
    out->registered_modules = kernel_module_count();
    out->registration_attempted = registration_attempted;
    out->registration_failures = registration_failures;
}

void register_all_modules(void) {
    (void)module_server_register_all();
}
