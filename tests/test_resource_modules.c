#include "checked_allocation.h"
#include "resource_governor.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* resource_governor + checked_allocation: global ceilings over
 * per-module quotas, pressure/admission, budgeted owner-
 * accounted allocation charging the governor. Fail-closed:
 * no quota, over-ceiling, over-limit, and foreign pointers
 * all refuse with accounting untouched or denial counted. */

static void test_governor_budgets(void) {
    ResourceGovernorState governor = {0};
    resource_governor_init(&governor);
    ResourceGovernorSnapshot snap;
    assert(resource_governor_snapshot(&governor, &snap) == 0);
    assert(snap.ceiling[RESOURCE_GOVERNOR_BYTE] ==
           RESOURCE_GOVERNOR_DEFAULT_BYTE_CEILING);
    assert(snap.pressure == RESOURCE_GOVERNOR_PRESSURE_NORMAL);

    /* No quota set: denied, never unlimited. */
    assert(resource_governor_consume(&governor, "cognition",
                                     RESOURCE_GOVERNOR_TICK, 1) == -1);
    assert(resource_governor_snapshot(&governor, &snap) == 0);
    assert(snap.denied[RESOURCE_GOVERNOR_TICK] == 1);
    assert(snap.used[RESOURCE_GOVERNOR_TICK] == 0);

    /* Quota fits, global ceiling is the tighter bound. */
    assert(resource_governor_set_module_quota(
               &governor, "cognition", 10, 4, 2) == 0);
    assert(resource_governor_set_ceiling(
               &governor, RESOURCE_GOVERNOR_TICK, 3) == 0);
    assert(resource_governor_consume(&governor, "cognition",
                                     RESOURCE_GOVERNOR_TICK, 3) == 0);
    /* Next tick would break the ceiling: nothing consumed. */
    assert(resource_governor_consume(&governor, "cognition",
                                     RESOURCE_GOVERNOR_TICK, 1) == -1);
    assert(resource_governor_snapshot(&governor, &snap) == 0);
    assert(snap.used[RESOURCE_GOVERNOR_TICK] == 3);
    assert(snap.admitted[RESOURCE_GOVERNOR_TICK] == 3);
    /* Module quota still has 7 left: ceiling denial spent none. */
    assert(resource_governor_set_ceiling(
               &governor, RESOURCE_GOVERNOR_TICK, 100) == 0);
    assert(resource_governor_consume(&governor, "cognition",
                                     RESOURCE_GOVERNOR_TICK, 7) == 0);
    assert(resource_governor_consume(&governor, "cognition",
                                     RESOURCE_GOVERNOR_TICK, 1) == -1);

    /* Byte kind is not consumable; zero amount denies. */
    assert(resource_governor_consume(&governor, "cognition",
                                     RESOURCE_GOVERNOR_BYTE, 1) == -1);
    assert(resource_governor_consume(&governor, "cognition",
                                     RESOURCE_GOVERNOR_MESSAGE, 0) == -1);
    assert(resource_governor_set_ceiling(
               &governor, RESOURCE_GOVERNOR_TICK,
               RESOURCE_GOVERNOR_MAX_CEILING + 1) == -1);

    /* Cycle reset clears per-cycle use, keeps live bytes. */
    assert(resource_governor_charge_bytes(&governor, 500) == 0);
    resource_governor_run(&governor);
    assert(resource_governor_snapshot(&governor, &snap) == 0);
    assert(snap.used[RESOURCE_GOVERNOR_TICK] == 0);
    assert(snap.used[RESOURCE_GOVERNOR_BYTE] == 500);
    assert(snap.cycles == 1);
    assert(resource_governor_consume(&governor, "cognition",
                                     RESOURCE_GOVERNOR_TICK, 10) == 0);
    /* Over-release rejects untouched. */
    assert(resource_governor_release_bytes(&governor, 501) == -1);
    assert(resource_governor_release_bytes(&governor, 500) == 0);
    resource_governor_cleanup(&governor);
}

static void test_governor_pressure_admission(void) {
    ResourceGovernorState governor = {0};
    resource_governor_init(&governor);
    assert(resource_governor_set_ceiling(
               &governor, RESOURCE_GOVERNOR_BYTE, 1000) == 0);
    assert(resource_governor_admit(
               &governor, RESOURCE_GOVERNOR_PRIORITY_LOW) == 0);
    assert(resource_governor_charge_bytes(&governor, 750) == 0);
    assert(resource_governor_pressure_per_mille(&governor) == 750);
    assert(resource_governor_pressure(&governor) ==
           RESOURCE_GOVERNOR_PRESSURE_WARN);
    assert(resource_governor_admit(
               &governor, RESOURCE_GOVERNOR_PRIORITY_LOW) == 0);
    assert(resource_governor_charge_bytes(&governor, 200) == 0);
    assert(resource_governor_pressure(&governor) ==
           RESOURCE_GOVERNOR_PRESSURE_CRITICAL);
    assert(resource_governor_admit(
               &governor, RESOURCE_GOVERNOR_PRIORITY_LOW) == -1);
    assert(resource_governor_admit(
               &governor, RESOURCE_GOVERNOR_PRIORITY_NORMAL) == -1);
    assert(resource_governor_admit(
               &governor, RESOURCE_GOVERNOR_PRIORITY_HIGH) == 0);
    assert(resource_governor_charge_bytes(&governor, 50) == 0);
    assert(resource_governor_pressure(&governor) ==
           RESOURCE_GOVERNOR_PRESSURE_EXHAUSTED);
    assert(resource_governor_admit(
               &governor, RESOURCE_GOVERNOR_PRIORITY_CRITICAL) == -1);
    /* Over-ceiling charge denied and counted. */
    assert(resource_governor_charge_bytes(&governor, 1) == -1);
    ResourceGovernorSnapshot snap;
    assert(resource_governor_snapshot(&governor, &snap) == 0);
    assert(snap.denied[RESOURCE_GOVERNOR_BYTE] == 1);
    assert(snap.used[RESOURCE_GOVERNOR_BYTE] == 1000);
    /* Cleanup with live charge leaves accounting visible. */
    resource_governor_cleanup(&governor);
    assert(resource_governor_snapshot(&governor, &snap) == 0);
    assert(resource_governor_release_bytes(&governor, 1000) == 0);
    resource_governor_cleanup(&governor);
    assert(resource_governor_snapshot(&governor, &snap) == -1);
}

static void test_checked_allocation(void) {
    ResourceGovernorState governor = {0};
    CheckedAllocationState alloc = {0};
    resource_governor_init(&governor);
    checked_allocation_init(&alloc);
    assert(checked_allocation_set_limits(&alloc, 1024, 2048) == 0);
    assert(checked_allocation_set_limits(&alloc, 4096, 2048) == -1);
    assert(checked_allocation_attach_governor(&alloc, &governor) == 0);
    assert(resource_governor_set_ceiling(
               &governor, RESOURCE_GOVERNOR_BYTE, 1500) == 0);

    char* block = (char*)checked_allocation_alloc(&alloc, "memory", 512);
    assert(block != NULL);
    memset(block, 'a', 512);
    int* zeroed = (int*)checked_allocation_calloc(&alloc, "memory", 16,
                                                  sizeof(int));
    assert(zeroed != NULL);
    for (int i = 0; i < 16; i++) assert(zeroed[i] == 0);

    CheckedAllocationSnapshot snap;
    assert(checked_allocation_snapshot(&alloc, &snap) == 0);
    assert(snap.live_allocations == 2);
    assert(snap.live_bytes == 512 + 16 * sizeof(int));
    assert(snap.governor_attached == 1);
    ResourceGovernorSnapshot gsnap;
    assert(resource_governor_snapshot(&governor, &gsnap) == 0);
    assert(gsnap.used[RESOURCE_GOVERNOR_BYTE] == snap.live_bytes);

    /* Over max-single and over governor ceiling both refuse. */
    assert(checked_allocation_alloc(&alloc, "memory", 1025) == NULL);
    assert(checked_allocation_alloc(&alloc, "memory", 1024) == NULL);
    assert(checked_allocation_alloc(&alloc, "memory", 0) == NULL);
    assert(checked_allocation_alloc(&alloc, "", 16) == NULL);
    assert(checked_allocation_calloc(&alloc, "memory",
                                     SIZE_MAX / 2, 4) == NULL);
    assert(checked_allocation_snapshot(&alloc, &snap) == 0);
    assert(snap.live_allocations == 2);
    assert(snap.failures >= 5);

    /* Realloc grows within budgets, contents preserved. */
    block = (char*)checked_allocation_realloc(&alloc, "memory", block,
                                              900);
    assert(block != NULL);
    assert(block[0] == 'a' && block[511] == 'a');
    /* Wrong owner and over-limit growth leave block untouched. */
    assert(checked_allocation_realloc(&alloc, "other", block,
                                      1000) == NULL);
    assert(resource_governor_set_ceiling(
               &governor, RESOURCE_GOVERNOR_BYTE, 1000) == 0);
    assert(checked_allocation_realloc(&alloc, "memory", block,
                                      1024) == NULL);
    assert(block[0] == 'a');
    assert(resource_governor_set_ceiling(
               &governor, RESOURCE_GOVERNOR_BYTE, 1500) == 0);
    block = (char*)checked_allocation_realloc(&alloc, "memory", block,
                                              128);
    assert(block != NULL);

    char* text = checked_allocation_strdup(&alloc, "language", "truth");
    assert(text != NULL && strcmp(text, "truth") == 0);
    CheckedAllocationOwner owner;
    assert(checked_allocation_owner_snapshot(&alloc, "language",
                                             &owner) == 0);
    assert(owner.live_bytes == 6);
    assert(checked_allocation_owner_snapshot(&alloc, "nobody",
                                             &owner) == -1);

    /* Foreign-state free rejects and frees nothing. */
    CheckedAllocationState other = {0};
    checked_allocation_init(&other);
    assert(checked_allocation_free(&other, text) == -1);
    assert(strcmp(text, "truth") == 0);
    checked_allocation_cleanup(&other);

    assert(checked_allocation_free(&alloc, NULL) == 0);
    assert(checked_allocation_free(&alloc, text) == 0);
    assert(checked_allocation_free(&alloc, block) == 0);
    assert(checked_allocation_free(&alloc, zeroed) == 0);
    assert(checked_allocation_snapshot(&alloc, &snap) == 0);
    assert(snap.live_allocations == 0 && snap.live_bytes == 0);
    assert(snap.invalid_frees == 0);
    assert(resource_governor_snapshot(&governor, &gsnap) == 0);
    assert(gsnap.used[RESOURCE_GOVERNOR_BYTE] == 0);
    checked_allocation_cleanup(&alloc);
    resource_governor_cleanup(&governor);
}

static void test_handlers(void) {
    resource_governor_init(resource_governor_module_state());
    checked_allocation_init(checked_allocation_module_state());

    Message msg = {0};
    ResourceGovernorCommandMsg command = {0};
    command.magic = RESOURCE_GOVERNOR_COMMAND_MAGIC;
    command.command = RESOURCE_GOVERNOR_COMMAND_SET_MODULE_QUOTA;
    strcpy(command.module_name, "planner");
    command.amount = 5;
    command.amount2 = 5;
    command.amount3 = 5;
    msg.type = MSG_REQUEST;
    msg.size = sizeof(command);
    memcpy(msg.data, &command, sizeof(command));
    assert(resource_governor_handle_message(&msg) == 0);

    memset(&command, 0, sizeof(command));
    command.magic = RESOURCE_GOVERNOR_COMMAND_MAGIC;
    command.command = RESOURCE_GOVERNOR_COMMAND_CONSUME;
    command.kind = RESOURCE_GOVERNOR_MESSAGE;
    strcpy(command.module_name, "planner");
    command.amount = 2;
    memcpy(msg.data, &command, sizeof(command));
    assert(resource_governor_handle_message(&msg) == 0);
    /* Remote origin rejects. */
    msg.is_remote = 1;
    assert(resource_governor_handle_message(&msg) == -1);
    msg.is_remote = 0;
    /* Wrong type and bad magic reject. */
    msg.type = MSG_NOTIFY;
    assert(resource_governor_handle_message(&msg) == -1);
    msg.type = MSG_REQUEST;
    command.magic = 0;
    memcpy(msg.data, &command, sizeof(command));
    assert(resource_governor_handle_message(&msg) == -1);

    CheckedAllocationCommandMsg limits = {0};
    limits.magic = CHECKED_ALLOCATION_COMMAND_MAGIC;
    limits.command = CHECKED_ALLOCATION_COMMAND_SET_LIMITS;
    limits.max_single_bytes = 4096;
    limits.ceiling_bytes = 8192;
    msg.size = sizeof(limits);
    memcpy(msg.data, &limits, sizeof(limits));
    assert(checked_allocation_handle_message(&msg) == 0);
    CheckedAllocationSnapshot snap;
    assert(checked_allocation_snapshot(
               checked_allocation_module_state(), &snap) == 0);
    assert(snap.ceiling_bytes == 8192);
    assert(snap.governor_attached == 1);

    checked_allocation_cleanup(checked_allocation_module_state());
    resource_governor_cleanup(resource_governor_module_state());
}

int main(void) {
    test_governor_budgets();
    test_governor_pressure_admission();
    test_checked_allocation();
    test_handlers();
    printf("test_resource_modules: OK\n");
    return 0;
}
