#include "plan_persistence.h"
#include "semantic_web.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int semantic_web_find(const char *word) { (void)word; return -1; }
const web_node *semantic_web_node(int idx) { (void)idx; return NULL; }

static const char *PATH = "tests/test_plan_persistence_state.dat";

static void corrupt_byte(long offset) {
    FILE *f = fopen(PATH, "r+b");
    assert(f);
    assert(fseek(f, offset, SEEK_SET) == 0);
    int ch = fgetc(f);
    assert(ch != EOF);
    assert(fseek(f, offset, SEEK_SET) == 0);
    assert(fputc(ch ^ 0xFF, f) != EOF);
    assert(fclose(f) == 0);
}

int main(void) {
    remove(PATH);

    /* Missing file: first use, live state untouched. */
    planning_init();
    PlanningExecutor executor;
    planning_executor_init(&executor);
    assert(plan_persistence_load(&executor, PATH) == 1);
    assert(planning_get()->plan_count == 0 && !executor.outstanding);

    /* Create + offer, then save: the one-shot `plan <word>` process. */
    assert(planning_create("quokka") == 0);
    int task_id = planning_executor_offer_next(&executor, 0);
    assert(task_id > 0 && executor.outstanding);
    unsigned long long token = executor.offer_token;
    unsigned long long next_token = planning_next_offer_token();
    assert(token != 0 && next_token > token);
    const ExecTask *task = planning_executor_get(&executor, (uint32_t)task_id);
    assert(task && task->status == EXEC_TASK_QUEUED);
    char payload[TASK_EXECUTOR_TEXT];
    strcpy(payload, task->payload);
    assert(plan_persistence_save(&executor, PATH) == 0);

    /* Fresh process: exact restore, offer still outstanding and
     * unexecuted, token counter not rewound. */
    planning_init();
    PlanningExecutor restored;
    planning_executor_init(&restored);
    assert(plan_persistence_load(&restored, PATH) == 0);
    planning_state *ps = planning_get();
    assert(ps->plan_count == 1 && ps->plans_completed == 0);
    assert(strcmp(ps->plans[0].target_word, "quokka") == 0);
    assert(ps->plans[0].status == PLAN_ACTIVE && ps->plans[0].active);
    assert(ps->plans[0].current_step == 0 && ps->plans[0].step_offered);
    assert(ps->plans[0].offer_token == token);
    assert(restored.outstanding && restored.plan_index == 0);
    assert(restored.task_id == (uint32_t)task_id);
    assert(restored.offer_token == token);
    const ExecTask *rtask =
        planning_executor_get(&restored, restored.task_id);
    assert(rtask && rtask->status == EXEC_TASK_QUEUED);
    assert(strcmp(rtask->payload, payload) == 0);
    assert(planning_next_offer_token() == next_token);

    /* Cancel in a later process persists too. */
    assert(planning_executor_cancel(&restored));
    assert(plan_persistence_save(&restored, PATH) == 0);
    planning_init();
    PlanningExecutor after_cancel;
    planning_executor_init(&after_cancel);
    assert(plan_persistence_load(&after_cancel, PATH) == 0);
    assert(!after_cancel.outstanding);
    assert(planning_get()->plans[0].status == PLAN_CANCELLED);
    assert(planning_get()->plans_completed == 0);

    /* Corrupt payload: rejected, live state untouched. */
    corrupt_byte(40);
    planning_init();
    assert(planning_create("sentinel") == 0);
    PlanningExecutor live;
    planning_executor_init(&live);
    assert(plan_persistence_load(&live, PATH) == -1);
    assert(planning_get()->plan_count == 1);
    assert(strcmp(planning_get()->plans[0].target_word, "sentinel") == 0);
    assert(!live.outstanding);

    /* Truncated file: rejected, live state untouched. */
    assert(plan_persistence_save(&live, PATH) == 0);
    FILE *f = fopen(PATH, "wb");
    assert(f);
    assert(fwrite("AGIPLN1", 1, 7, f) == 7);
    assert(fclose(f) == 0);
    assert(plan_persistence_load(&live, PATH) == -1);
    assert(strcmp(planning_get()->plans[0].target_word, "sentinel") == 0);

    /* Bad arguments fail closed. */
    assert(plan_persistence_save(NULL, PATH) == -1);
    assert(plan_persistence_save(&live, NULL) == -1);
    assert(plan_persistence_load(NULL, PATH) == -1);
    assert(plan_persistence_load(&live, "") == -1);

    remove(PATH);
    printf("test_plan_persistence: OK\n");
    return 0;
}
