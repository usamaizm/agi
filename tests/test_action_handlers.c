/* Dummy-handler tranche 31: action-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a creation, build, cleanup, grouping,
 * execution, or construction, and nothing is created, built,
 * cleaned, sorted, grouped, executed, constructed, or
 * destroyed by message. */
#include "create.h"
#include "make.h"
#include "cleanup.h"
#include "organize.h"
#include "run.h"
#include "construct.h"
#include "port.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void reject_all_types(int (*handler)(const Message*),
                             const void* payload, size_t size) {
    Message msg = notify(payload, size);
    msg.type = MSG_REQUEST;
    assert(handler(&msg) == -1);
    msg = notify(payload, size - 1);
    assert(handler(&msg) == -1);
    msg = notify(payload, size);
    msg.size = size + 1;
    assert(handler(&msg) == -1);
    assert(handler(NULL) == -1);
}

static void test_create(void) {
    assert(sizeof(CreateReportMsg) <= MAX_MESSAGE_SIZE);
    CreateState* c = create_module_state();
    create_init(c);
    /* Init invents no auto-validation. */
    assert(c->creation_count == 0 && c->auto_validate == 0);
    assert(c->last_type == CREATE_NONE && c->tmpl[0] == '\0');

    CreateReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "note");
    good.type = CREATE_TEXT;
    strcpy(good.content, "hello");
    good.created_at = 1700000000;
    good.valid = 1; /* producer-asserted, not validated here */
    Message msg = notify(&good, sizeof(good));
    assert(create_handle_message(&msg) == 0);
    assert(c->creation_count == 1 && c->last_type == CREATE_TEXT);
    assert(strcmp(create_get(c, "note"), "hello") == 0);
    assert(c->creations[0].created_at == 1700000000);
    assert(c->creations[0].valid == 1 && c->auto_validate == 0);

    /* Duplicate rejects; state untouched. */
    assert(create_handle_message(&msg) == -1);
    CreateReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.type = CREATE_NONE;
    msg = notify(&bad, sizeof(bad));
    assert(create_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.valid = 2; /* no coercion */
    msg = notify(&bad, sizeof(bad));
    assert(create_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.created_at = -1;
    msg = notify(&bad, sizeof(bad));
    assert(create_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.content[20] = 'x'; /* garbage past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(create_handle_message(&msg) == -1);
    assert(c->creation_count == 1);
    reject_all_types(create_handle_message, &good, sizeof(good));

    /* Explicit API: no truncation, duplicate/invalid reject,
     * valid only from producer-asserted auto_validate. */
    char long_name[80];
    memset(long_name, 'a', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(create_new(c, long_name, CREATE_CODE, "x") == -1);
    assert(create_new(c, "note", CREATE_CODE, "x") == -1);
    assert(create_new(c, "code", CREATE_NONE, "x") == -1);
    assert(create_new(c, "code", CREATE_CODE, NULL) == -1);
    assert(create_new(NULL, "code", CREATE_CODE, "x") == -1);
    assert(create_new(c, "code", CREATE_CODE, "int main;") == 0);
    assert(c->creations[1].valid == 0); /* nothing validated it */
    assert(create_from_template(c, "note", "tmpl") == -1);
    assert(c->tmpl[0] == '\0'); /* failed create records no template */
    assert(create_from_template(c, "from_tmpl", "body") == 0);
    assert(strcmp(c->tmpl, "body") == 0);
    assert(create_get(c, NULL) == NULL);
    assert(create_get(NULL, "note") == NULL);

    for (int i = 0; i < 200; i++) create_run(c);
    assert(c->creation_count == 3 && c->creations[0].valid == 1);
    create_cleanup(c);
    assert(c->creation_count == 0 && c->last_type == CREATE_NONE);
}

static void test_make(void) {
    assert(sizeof(MakeReportMsg) <= MAX_MESSAGE_SIZE);
    MakeState* m = make_module_state();
    make_init(m);
    assert(m->target_count == 0 && m->current_target[0] == '\0');

    MakeReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "agi");
    strcpy(good.recipe, "cc main.c");
    strcpy(good.dependencies, "main.c");
    good.is_built = 1; /* producer-asserted */
    good.last_build = 1700000000;
    Message msg = notify(&good, sizeof(good));
    assert(make_handle_message(&msg) == 0);
    assert(m->target_count == 1 && m->targets[0].is_built == 1);
    assert(m->targets[0].last_build == 1700000000);
    assert(m->current_target[0] == '\0' && m->last_build_time == 0);

    assert(make_handle_message(&msg) == -1); /* duplicate */
    MakeReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.is_built = 2;
    msg = notify(&bad, sizeof(bad));
    assert(make_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.last_build = -1;
    msg = notify(&bad, sizeof(bad));
    assert(make_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.recipe[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(make_handle_message(&msg) == -1);
    assert(m->target_count == 1);
    reject_all_types(make_handle_message, &good, sizeof(good));

    /* Explicit API: empty deps allowed, no truncation, build
     * refused, clean only clears the reported built flag. */
    char long_recipe[200];
    memset(long_recipe, 'r', sizeof(long_recipe) - 1);
    long_recipe[sizeof(long_recipe) - 1] = '\0';
    assert(make_add_target(m, "lib", long_recipe, "") == -1);
    assert(make_add_target(m, "agi", "cc", "") == -1);
    assert(make_add_target(m, "lib", "ar rcs", "") == 0);
    assert(m->targets[1].is_built == 0 && m->targets[1].last_build == 0);
    assert(make_build(m, "lib") == -1);
    assert(m->targets[1].is_built == 0);
    make_clean(m);
    assert(m->targets[0].is_built == 0);
    assert(m->targets[0].last_build == 1700000000); /* history kept */
    make_clean(NULL);

    for (int i = 0; i < 200; i++) make_run(m);
    assert(m->target_count == 2);
    make_cleanup(m);
    assert(m->target_count == 0);
}

static void test_cleanup(void) {
    assert(sizeof(CleanupReportMsg) <= MAX_MESSAGE_SIZE);
    CleanupState* c = cleanup_module_state();
    cleanup_init(c);
    assert(c->target_count == 0 && c->bytes_freed == 0);
    assert(c->last_type == CLEAN_NONE && c->dry_run == 0);

    CleanupReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.path, "/tmp/cache");
    good.size = 4096;
    good.last_cleaned = 1700000000;
    good.auto_clean = 1;
    Message msg = notify(&good, sizeof(good));
    assert(cleanup_handle_message(&msg) == 0);
    assert(c->target_count == 1 && c->targets[0].size == 4096);
    assert(c->bytes_freed == 0 && c->last_type == CLEAN_NONE);

    assert(cleanup_handle_message(&msg) == -1); /* duplicate */
    CleanupReportMsg bad = good;
    strcpy(bad.path, "/tmp/other");
    bad.size = -1;
    msg = notify(&bad, sizeof(bad));
    assert(cleanup_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.path, "/tmp/other");
    bad.auto_clean = 2;
    msg = notify(&bad, sizeof(bad));
    assert(cleanup_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.path, "/tmp/other");
    bad.last_cleaned = -1;
    msg = notify(&bad, sizeof(bad));
    assert(cleanup_handle_message(&msg) == -1);
    assert(c->target_count == 1);
    reject_all_types(cleanup_handle_message, &good, sizeof(good));

    /* Explicit API: execute refused, never claims freed bytes
     * or stamps targets cleaned; dry_run exactly 0/1. */
    assert(cleanup_execute(c, CLEAN_CACHE) == -1);
    assert(c->bytes_freed == 0 && c->last_type == CLEAN_NONE);
    assert(c->targets[0].last_cleaned == 1700000000);
    assert(cleanup_execute(NULL, CLEAN_CACHE) == -1);
    cleanup_set_dry_run(c, 1);
    assert(c->dry_run == 1);
    cleanup_set_dry_run(c, 2);
    assert(c->dry_run == 1);
    cleanup_set_dry_run(NULL, 0);
    char long_path[80];
    memset(long_path, 'p', sizeof(long_path) - 1);
    long_path[sizeof(long_path) - 1] = '\0';
    assert(cleanup_add_target(c, long_path, 0) == -1);
    assert(cleanup_add_target(c, "/tmp/cache", 0) == -1);
    assert(cleanup_add_target(c, "/tmp/logs", 2) == -1);
    assert(cleanup_add_target(c, "/tmp/logs", 0) == 0);
    assert(c->targets[1].size == 0 && c->targets[1].last_cleaned == 0);

    for (int i = 0; i < 200; i++) cleanup_run(c);
    assert(c->target_count == 2 && c->bytes_freed == 0);
    cleanup_cleanup(c);
    assert(c->target_count == 0 && c->dry_run == 0);
}

static void test_organize(void) {
    assert(sizeof(OrganizeReportMsg) <= MAX_MESSAGE_SIZE);
    OrganizeState* o = organize_module_state();
    organize_init(o);
    assert(o->item_count == 0 && o->type == ORG_NONE);
    assert(o->last_operation[0] == '\0' && o->auto_organize == 0);

    OrganizeReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.item, "report");
    strcpy(good.category, "docs");
    good.priority = 5;
    good.timestamp = 1700000000;
    Message msg = notify(&good, sizeof(good));
    assert(organize_handle_message(&msg) == 0);
    assert(o->item_count == 1 && o->items[0].priority == 5);
    assert(o->type == ORG_NONE && o->last_operation[0] == '\0');

    assert(organize_handle_message(&msg) == -1); /* duplicate pair */
    OrganizeReportMsg bad = good;
    bad.timestamp = -1;
    strcpy(bad.item, "other");
    msg = notify(&bad, sizeof(bad));
    assert(organize_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.item, "other");
    bad.category[10] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(organize_handle_message(&msg) == -1);
    /* Same item in another category is a distinct pair. */
    bad = good;
    strcpy(bad.category, "archive");
    msg = notify(&bad, sizeof(bad));
    assert(organize_handle_message(&msg) == 0);
    assert(o->item_count == 2);
    reject_all_types(organize_handle_message, &good, sizeof(good));

    /* Explicit API: add/sort/group are real and bounded. */
    assert(organize_add(o, "photo", "media", 9) == 0);
    assert(organize_add(o, "photo", "media", 1) == -1);
    assert(organize_add(o, "", "media", 1) == -1);
    assert(organize_add(NULL, "x", "y", 1) == -1);
    organize_sort(o, ORG_NONE); /* ignored, claims nothing */
    assert(o->last_operation[0] == '\0' && o->type == ORG_NONE);
    organize_sort(o, ORG_SORT_BY_NAME);
    assert(o->items[0].priority == 9); /* priority descending */
    assert(strcmp(o->last_operation, "sorted") == 0);
    organize_group(o, "size"); /* unsupported: claims nothing */
    assert(strcmp(o->last_operation, "sorted") == 0);
    assert(o->type == ORG_SORT_BY_NAME);
    organize_group(o, "category");
    assert(strcmp(o->items[0].category, "archive") == 0);
    assert(strcmp(o->last_operation, "grouped") == 0);
    assert(o->type == ORG_GROUP_BY);
    organize_sort(NULL, ORG_SORT_BY_NAME);
    organize_group(NULL, "category");

    for (int i = 0; i < 200; i++) organize_run(o);
    assert(o->item_count == 3);
    organize_cleanup(o);
    assert(o->item_count == 0 && o->last_operation[0] == '\0');
}

static void test_run(void) {
    assert(sizeof(RunReportMsg) <= MAX_MESSAGE_SIZE);
    RunState* r = run_module_state();
    run_init(r);
    /* Init invents no demo tasks. */
    assert(r->task_count == 0 && r->current_task == -1);
    assert(r->last_schedule == 0);

    RunReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.task_name, "verify");
    good.module_id = 3;
    good.priority = 5;
    good.status = 2; /* producer-reported completed */
    good.start_time = 1700000000;
    good.duration = 42;
    Message msg = notify(&good, sizeof(good));
    assert(run_handle_message(&msg) == 0);
    assert(r->task_count == 1 && r->tasks[0].status == 2);
    assert(r->tasks[0].duration == 42 && r->current_task == -1);
    assert(r->last_schedule == 0);

    assert(run_handle_message(&msg) == -1); /* duplicate */
    RunReportMsg bad = good;
    strcpy(bad.task_name, "other");
    bad.status = 4;
    msg = notify(&bad, sizeof(bad));
    assert(run_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.task_name, "other");
    bad.status = 0; /* pending carries no start/duration */
    msg = notify(&bad, sizeof(bad));
    assert(run_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.task_name, "other");
    bad.module_id = -1;
    msg = notify(&bad, sizeof(bad));
    assert(run_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.task_name, "other");
    bad.duration = -1;
    msg = notify(&bad, sizeof(bad));
    assert(run_handle_message(&msg) == -1);
    assert(r->task_count == 1);
    reject_all_types(run_handle_message, &good, sizeof(good));

    /* Explicit API: schedule/cancel exact, execute refused,
     * completed tasks cannot be cancelled. */
    assert(run_cancel(r, 0) == -1);
    assert(r->tasks[0].status == 2);
    int id = run_schedule(r, "plan", 1, 10);
    assert(id == 1 && r->tasks[id].status == 0);
    assert(r->last_schedule != 0);
    assert(run_schedule(r, "plan", 1, 10) == -1);
    assert(run_schedule(r, "x", -1, 10) == -1);
    assert(run_schedule(NULL, "x", 1, 10) == -1);
    assert(run_execute(r, id) == -1);
    assert(r->tasks[id].status == 0 && r->tasks[id].duration == 0);
    assert(run_cancel(r, id) == 0);
    assert(r->tasks[id].status == 3);
    assert(run_cancel(r, id) == -1); /* already cancelled */
    assert(run_cancel(r, 99) == -1);

    for (int i = 0; i < 200; i++) run_run(r);
    assert(r->task_count == 2);
    run_cleanup(r);
    assert(r->task_count == 0 && r->current_task == -1);
}

static void test_construct(void) {
    assert(sizeof(ConstructReportMsg) <= MAX_MESSAGE_SIZE);
    ConstructState* cs = construct_module_state();
    construct_init(cs);
    assert(cs->construction_count == 0 && cs->active_objects == 0);
    assert(construct_active_count(cs) == 0);
    assert(construct_active_count(NULL) == -1);
    assert(construct_last_type(NULL) == NULL);

    ConstructReportMsg good;
    memset(&good, 0, sizeof(good));
    good.construction_count = 3;
    good.destruction_count = 1;
    good.active_objects = 2;
    good.last_constructed_id = 3;
    strcpy(good.last_type, "widget");
    Message msg = notify(&good, sizeof(good));
    assert(construct_handle_message(&msg) == 0);
    assert(cs->active_objects == 2 && cs->last_constructed_id == 3);
    assert(strcmp(construct_last_type(cs), "widget") == 0);

    ConstructReportMsg bad = good;
    bad.active_objects = 3; /* incoherent totals */
    msg = notify(&bad, sizeof(bad));
    assert(construct_handle_message(&msg) == -1);
    bad = good;
    bad.last_constructed_id = 2;
    msg = notify(&bad, sizeof(bad));
    assert(construct_handle_message(&msg) == -1);
    bad = good;
    bad.destruction_count = 4;
    bad.active_objects = -1;
    msg = notify(&bad, sizeof(bad));
    assert(construct_handle_message(&msg) == -1);
    bad = good;
    bad.last_type[0] = '\0'; /* type required once constructed */
    msg = notify(&bad, sizeof(bad));
    assert(construct_handle_message(&msg) == -1);
    memset(&bad, 0, sizeof(bad));
    strcpy(bad.last_type, "ghost"); /* type with no construction */
    msg = notify(&bad, sizeof(bad));
    assert(construct_handle_message(&msg) == -1);
    assert(cs->construction_count == 3 && cs->active_objects == 2);
    reject_all_types(construct_handle_message, &good, sizeof(good));

    /* Explicit API: sequential ids, unknown-id destruction
     * rejects, none-active destruction rejects. */
    assert(construct_destroy(cs, 99) == -1);
    assert(cs->destruction_count == 1 && cs->active_objects == 2);
    assert(construct_create(cs, "gadget", 7) == 4);
    assert(cs->active_objects == 3);
    assert(strcmp(construct_last_type(cs), "gadget") == 0);
    char long_type[80];
    memset(long_type, 't', sizeof(long_type) - 1);
    long_type[sizeof(long_type) - 1] = '\0';
    assert(construct_create(cs, long_type, 0) == -1);
    assert(construct_create(cs, "", 0) == -1);
    assert(construct_create(NULL, "x", 0) == -1);
    assert(construct_destroy(cs, 4) == 0);
    assert(construct_destroy(cs, 3) == 0);
    assert(construct_destroy(cs, 2) == 0);
    assert(cs->active_objects == 0);
    assert(construct_destroy(cs, 1) == -1); /* none active */
    assert(cs->destruction_count == 4);

    for (int i = 0; i < 200; i++) construct_run(cs);
    assert(cs->construction_count == 4 && cs->active_objects == 0);
    construct_cleanup(cs);
    assert(cs->construction_count == 0 && cs->last_type[0] == '\0');
    (void)INT_MAX;
}

int main(void) {
    test_create();
    test_make();
    test_cleanup();
    test_organize();
    test_run();
    test_construct();
    puts("action handler tests passed");
    return 0;
}
