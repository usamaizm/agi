#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "module_registry.h"
#include "microkernel.h"


#define MODULE_ENTRY(ptok, runfn) #ptok,
static const char* const token_names[] = {
    #include "x_macros.h"
};
#undef MODULE_ENTRY

int test_main_main(void) {
    printf("=========================================\n");
    printf("  AGI Module Registry Test Harness\n");
    printf("=========================================\n\n");

    
    microkernel_init();
    module_registry_register_all();
    printf("\n");

    
    printf("[Test] module_port_names contains %d entries (expected MOD_COUNT=%d)\n",
           MOD_COUNT, MOD_COUNT);
    for (int i = 0; i < MOD_COUNT; i++) {
        const char* name = module_port_names[i];
        if (!name || name[0] == '\0') {
            printf("[FAIL] module_port_names[%d] is NULL or empty!\n", i);
            return 1;
        }
    }
    printf("[PASS] All %d port names are non-empty.\n\n", MOD_COUNT);

    
    int found = 0;
    int missing = 0;
    #define MODULE_ENTRY(ptok, runfn) do { \
        int port = microkernel_get_port(PORT_##ptok); \
        if (port >= 0) { \
            found++; \
        } else { \
            printf("[WARN] Module '%s' (PORT_%s) not found in microkernel\n", \
                   PORT_##ptok, #ptok); \
            missing++; \
        } \
    } while(0);
    #include "x_macros.h"
    #undef MODULE_ENTRY

    printf("\n[Test] Microkernel: %d modules registered, %d missing\n\n", found, missing);

    
    printf("[Test] Spot-checking key module IDs:\n");

    #define CHECK_ID(tok) do { \
        int pid = microkernel_get_port(PORT_##tok); \
        printf("  PORT_%-20s port=%-3d %s\n", #tok, pid, pid >= 0 ? "[OK]" : "[MISSING]"); \
        if (pid < 0) missing++; \
    } while(0)

    CHECK_ID(KERNEL);
    CHECK_ID(BRAIN);
    CHECK_ID(MEMORY);
    CHECK_ID(ALERT);
    CHECK_ID(BRANCH);
    CHECK_ID(NORETURN);
    CHECK_ID(ALIGNMENT);
    CHECK_ID(PACK);
    CHECK_ID(OFFSET);
    CHECK_ID(SCOPE);
    CHECK_ID(FORMAT);
    CHECK_ID(WEAK);
    CHECK_ID(WALK);
    CHECK_ID(SLEEP);
    CHECK_ID(DREAM);
    CHECK_ID(NETWORKS);
    CHECK_ID(MESSAGE);
    CHECK_ID(RESTRICT);
    CHECK_ID(CONSTRUCTOR);
    CHECK_ID(DISPATCH);
    CHECK_ID(CALENDAR);
    CHECK_ID(COUNTER);
    CHECK_ID(COMPILE);
    CHECK_ID(LOGGING);
    CHECK_ID(ENUM);
    CHECK_ID(SELF);
    CHECK_ID(MORALS);
    CHECK_ID(SAFETY);

    printf("\n");

    
    printf("[Test] MOD_COUNT = %d\n\n", MOD_COUNT);

    
    printf("=========================================\n");
    if (missing == 0) {
        printf("  ALL %d MODULES PASSED\n", found);
        printf("=========================================\n");
        return 0;
    } else {
        printf("  %d modules missing, %d registered\n", missing, found);
        printf("=========================================\n");
        return 1;
    }
}
