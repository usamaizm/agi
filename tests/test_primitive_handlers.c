/* Dummy-handler tranche 33: primitive-cluster handler
 * contracts. Accept records exactly; unknown types and
 * malformed payloads reject (-1) with state untouched;
 * nothing fabricates a zeroing, constant, link, list
 * node, or compound value, and nothing is zeroed,
 * defined, linked, listed, or compounded by message. */
#include "memset.h"
#include "consts.h"
#include "link.h"
#include "links.h"
#include "compound.h"
#include "compounds.h"
#include "port.h"

#include <assert.h>
#include <math.h>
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

static void test_memset(void) {
    assert(sizeof(MemsetReportMsg) <= MAX_MESSAGE_SIZE);
    MemsetState* s = memset_module_state();
    memset_init(s);
    assert(s->zero_count == 0 && s->bytes_zeroed == 0);

    MemsetReportMsg good;
    memset(&good, 0, sizeof(good));
    good.zero_count = 3;
    good.last_size = 8;
    good.bytes_zeroed = 20;
    Message msg = notify(&good, sizeof(good));
    assert(memset_handle_message(&msg) == 0);
    assert(s->zero_count == 3 && s->last_size == 8);
    assert(s->bytes_zeroed == 20);

    MemsetReportMsg bad = good;
    bad.zero_count = 0; /* sizes must then be 0 */
    msg = notify(&bad, sizeof(bad));
    assert(memset_handle_message(&msg) == -1);
    bad = good;
    bad.last_size = 0;
    msg = notify(&bad, sizeof(bad));
    assert(memset_handle_message(&msg) == -1);
    bad = good;
    bad.bytes_zeroed = 7; /* less than last_size */
    msg = notify(&bad, sizeof(bad));
    assert(memset_handle_message(&msg) == -1);
    bad = good;
    bad.zero_count = 1; /* bytes must then equal last_size */
    msg = notify(&bad, sizeof(bad));
    assert(memset_handle_message(&msg) == -1);
    bad = good;
    bad.bytes_zeroed = -1;
    msg = notify(&bad, sizeof(bad));
    assert(memset_handle_message(&msg) == -1);
    assert(s->zero_count == 3 && s->bytes_zeroed == 20);
    reject_all_types(memset_handle_message, &good, sizeof(good));

    /* Explicit zeroing is exact and counted once. */
    char buf[8];
    memset(buf, 'x', sizeof(buf));
    assert(memset_zero(buf, sizeof(buf)) == buf);
    assert(buf[0] == '\0' && buf[7] == '\0');
    assert(s->zero_count == 4 && s->last_size == 8);
    assert(s->bytes_zeroed == 28);
    assert(memset_zero(NULL, 8) == NULL);
    assert(memset_zero(buf, 0) == buf);
    assert(s->zero_count == 4);
    memset_init(NULL);
    memset_cleanup(s);
    assert(s->zero_count == 0 && s->last_size == 0);
}

static void test_consts(void) {
    assert(sizeof(ConstsReportMsg) <= MAX_MESSAGE_SIZE);
    ConstsState* s = consts_module_state();
    consts_init(s);
    assert(s->count == 0);

    ConstsReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "answer");
    good.type = CONSTS_TYPE_INT;
    good.value_int = 42;
    Message msg = notify(&good, sizeof(good));
    assert(consts_handle_message(&msg) == 0);
    assert(s->count == 1);
    int out_i = 0;
    float out_f = 0.0f;
    assert(consts_get_int(s, "answer", &out_i) == 0 && out_i == 42);
    assert(consts_get_float(s, "answer", &out_f) == -1);
    assert(consts_handle_message(&msg) == -1); /* duplicate */

    ConstsReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.type = 2;
    msg = notify(&bad, sizeof(bad));
    assert(consts_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.value_float = 1.5f; /* unused field must be zero */
    msg = notify(&bad, sizeof(bad));
    assert(consts_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.name[20] = 'x'; /* garbage past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(consts_handle_message(&msg) == -1);
    bad = good;
    bad.name[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(consts_handle_message(&msg) == -1);
    assert(s->count == 1);
    reject_all_types(consts_handle_message, &good, sizeof(good));

    /* Explicit define exact; no truncation or duplicates. */
    consts_define_float(s, "pi", 3.25f);
    assert(s->count == 2);
    assert(consts_get_float(s, "pi", &out_f) == 0 && out_f == 3.25f);
    consts_define_int(s, "answer", 1);
    consts_define_int(s, "", 1);
    consts_define_int(s, "01234567890123456789012345678901", 1);
    consts_define_float(s, "nan", NAN);
    consts_define_float(s, "inf", INFINITY);
    consts_define_int(NULL, "x", 1);
    assert(s->count == 2);
    assert(consts_get_int(s, "answer", NULL) == -1);
    assert(consts_get_int(NULL, "answer", &out_i) == -1);
    assert(consts_get_int(s, "missing", &out_i) == -1);
    consts_list(s);
    consts_list(NULL);

    /* Full table rejects. */
    char name[16];
    for (int i = s->count; i < MAX_CONSTANTS; i++) {
        snprintf(name, sizeof(name), "c%d", i);
        consts_define_int(s, name, i);
    }
    assert(s->count == MAX_CONSTANTS);
    consts_define_int(s, "overflow", 1);
    assert(s->count == MAX_CONSTANTS);
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "overflow");
    good.type = CONSTS_TYPE_INT;
    msg = notify(&good, sizeof(good));
    assert(consts_handle_message(&msg) == -1);
    consts_init(NULL);
    consts_cleanup(s);
    assert(s->count == 0);
}

static void test_link(void) {
    assert(sizeof(LinkReportMsg) <= MAX_MESSAGE_SIZE);
    LinkState* s = link_module_state();
    link_init_module(s);
    assert(s->node_count == 0 && s->last_op == LINK_OP_NONE);

    LinkReportMsg good;
    memset(&good, 0, sizeof(good));
    good.node_count = 2;
    good.last_op = LINK_OP_INSERT_AFTER;
    Message msg = notify(&good, sizeof(good));
    assert(link_handle_message(&msg) == 0);
    assert(s->node_count == 2 && s->last_op == LINK_OP_INSERT_AFTER);

    LinkReportMsg bad = good;
    bad.node_count = 0; /* last_op must then be none/remove */
    msg = notify(&bad, sizeof(bad));
    assert(link_handle_message(&msg) == -1);
    bad = good;
    bad.last_op = LINK_OP_NONE;
    msg = notify(&bad, sizeof(bad));
    assert(link_handle_message(&msg) == -1);
    bad = good;
    bad.last_op = LINK_OP_REMOVE + 1;
    msg = notify(&bad, sizeof(bad));
    assert(link_handle_message(&msg) == -1);
    bad = good;
    bad.node_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(link_handle_message(&msg) == -1);
    assert(s->node_count == 2);
    reject_all_types(link_handle_message, &good, sizeof(good));

    /* Explicit ops count each node once, exactly. */
    link_init_module(s);
    int a = 1, b = 2, c = 3;
    Link na = {0}, nb = {0}, nc = {0};
    link_init(&na, &a);
    link_init(&na, &a); /* already registered: no double count */
    link_init(&nb, &b);
    assert(s->node_count == 2 && s->last_op == LINK_OP_INIT);
    link_insert_after(&na, &nb);
    assert(s->node_count == 2);
    assert(s->last_op == LINK_OP_INSERT_AFTER);
    assert(na.next == &nb && nb.prev == &na);
    link_insert_after(&na, &nb); /* already linked: no-op */
    link_insert_before(&na, &na); /* self-insert: no-op */
    link_init(&nc, &c);
    link_insert_before(&nb, &nc);
    assert(s->node_count == 3);
    assert(s->last_op == LINK_OP_INSERT_BEFORE);
    assert(na.next == &nc && nc.next == &nb);
    link_remove(&nc);
    assert(s->node_count == 2 && s->last_op == LINK_OP_REMOVE);
    assert(na.next == &nb && nc.next == NULL && nc.data == NULL);
    link_remove(&nc); /* unregistered: no-op, never negative */
    assert(s->node_count == 2);
    link_remove(NULL);
    link_init(NULL, &a);
    link_insert_after(NULL, &na);
    link_insert_after(&na, NULL);
    assert(s->node_count == 2);
    link_init_module(NULL);
    link_cleanup(s);
    assert(s->node_count == 0 && s->last_op == LINK_OP_NONE);
}

static void test_links(void) {
    assert(sizeof(LinksReportMsg) <= MAX_MESSAGE_SIZE);
    LinksState* s = links_module_state();
    LinkState* link = link_module_state();
    links_init(s);
    link_init_module(link);
    assert(s->count == 0 && s->head == NULL && s->tail == NULL);
    assert(links_pop_front(s) == NULL);
    assert(links_find(s, 0) == NULL);

    LinksReportMsg good;
    memset(&good, 0, sizeof(good));
    good.id = 7;
    Message msg = notify(&good, sizeof(good));
    assert(links_handle_message(&msg) == 0);
    assert(s->count == 1 && link->node_count == 1);
    assert(links_find(s, 7) == s->head);
    assert(s->head->data == NULL); /* data was not reported */
    assert(links_handle_message(&msg) == -1); /* duplicate id */

    LinksReportMsg bad = good;
    bad.id = 0;
    msg = notify(&bad, sizeof(bad));
    assert(links_handle_message(&msg) == -1);
    bad = good;
    bad.id = -3;
    msg = notify(&bad, sizeof(bad));
    assert(links_handle_message(&msg) == -1);
    assert(s->count == 1);
    reject_all_types(links_handle_message, &good, sizeof(good));

    /* Explicit push/pop exact, counted once per node. */
    int a = 1, b = 2;
    assert(links_push_back(s, &a) != NULL);
    assert(links_push_front(s, &b) != NULL);
    assert(s->count == 3 && link->node_count == 3);
    assert(links_push_back(s, NULL) == NULL);
    assert(links_push_back(NULL, &a) == NULL);
    assert(s->count == 3);
    assert(links_find(s, 0) == NULL); /* no fabricated id match */
    assert(links_pop_front(s) == &b);
    assert(s->count == 2 && link->node_count == 2);
    assert(links_pop_back(s) == &a);
    assert(s->count == 1 && link->node_count == 1);
    assert(links_pop_front(s) == NULL); /* reported node, no data */
    assert(s->count == 0 && s->head == NULL && s->tail == NULL);
    assert(link->node_count == 0);
    assert(links_pop_back(s) == NULL);

    /* Clear frees and unregisters every node. */
    assert(links_push_back(s, &a) != NULL);
    assert(links_push_back(s, &b) != NULL);
    links_clear(s);
    assert(s->count == 0 && link->node_count == 0);
    links_clear(NULL);
    links_init(NULL);
    links_cleanup(s);
    assert(s->count == 0);
}

static void test_compound(void) {
    assert(sizeof(CompoundReportMsg) <= MAX_MESSAGE_SIZE);
    CompoundState* s = compound_module_state();
    compound_init(s);
    assert(s->compound_count == 0);
    assert(compound_get_type(s) == COMPOUND_NONE);
    assert(compound_get_str(s) == NULL);

    CompoundReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.value_str, "hello");
    good.type = COMPOUND_STR;
    good.compound_count = 4;
    Message msg = notify(&good, sizeof(good));
    assert(compound_handle_message(&msg) == 0);
    assert(s->compound_count == 4 && s->last_type == COMPOUND_STR);
    assert(strcmp(compound_get_str(s), "hello") == 0);
    assert(compound_get_int(s) == 0); /* no union reinterpretation */
    assert(compound_get_float(s) == 0.0f);

    CompoundReportMsg bad = good;
    bad.type = COMPOUND_NONE;
    msg = notify(&bad, sizeof(bad));
    assert(compound_handle_message(&msg) == -1);
    bad = good;
    bad.compound_count = 0;
    msg = notify(&bad, sizeof(bad));
    assert(compound_handle_message(&msg) == -1);
    bad = good;
    bad.value_int = 1; /* unused field must be zero */
    msg = notify(&bad, sizeof(bad));
    assert(compound_handle_message(&msg) == -1);
    bad = good;
    bad.value_str[20] = 'x'; /* garbage past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(compound_handle_message(&msg) == -1);
    bad = good;
    memset(bad.value_str, 0, sizeof(bad.value_str));
    bad.type = COMPOUND_FLOAT;
    bad.value_float = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(compound_handle_message(&msg) == -1);
    assert(s->compound_count == 4);
    assert(strcmp(compound_get_str(s), "hello") == 0);
    reject_all_types(compound_handle_message, &good, sizeof(good));

    /* Explicit make exact; invalid values refused. */
    Compound made = compound_make_int(s, 42);
    assert(made.type == COMPOUND_INT && made.data.i == 42);
    assert(s->compound_count == 5 && compound_get_int(s) == 42);
    assert(compound_get_str(s) == NULL);
    made = compound_make_float(s, 2.5f);
    assert(made.type == COMPOUND_FLOAT);
    assert(compound_get_float(s) == 2.5f && compound_get_int(s) == 0);
    made = compound_make_float(s, NAN);
    assert(made.type == COMPOUND_NONE);
    made = compound_make_str(s, NULL);
    assert(made.type == COMPOUND_NONE);
    made = compound_make_str(s, "");
    assert(made.type == COMPOUND_NONE);
    char big[COMPOUND_STR_MAX + 1];
    memset(big, 'y', sizeof(big) - 1);
    big[sizeof(big) - 1] = '\0';
    made = compound_make_str(s, big); /* 64 chars: no truncation */
    assert(made.type == COMPOUND_NONE);
    assert(s->compound_count == 6);
    assert(compound_get_float(s) == 2.5f);
    made = compound_make_str(NULL, "free");
    assert(made.type == COMPOUND_STR);
    assert(strcmp(made.data.s, "free") == 0);
    assert(compound_get_int(NULL) == 0);
    assert(compound_get_type(NULL) == COMPOUND_NONE);
    compound_init(NULL);
    compound_cleanup(s);
    assert(s->compound_count == 0);
    assert(compound_get_type(s) == COMPOUND_NONE);
}

static void test_compounds(void) {
    assert(sizeof(CompoundsReportMsg) <= MAX_MESSAGE_SIZE);
    CompoundsState* s = compounds_module_state();
    compounds_init(s);
    assert(s->count == 0 && s->last_access == -1);

    CompoundsReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "answer");
    good.type = COMPOUND_INT;
    good.value_int = 42;
    Message msg = notify(&good, sizeof(good));
    assert(compounds_handle_message(&msg) == 0);
    assert(s->count == 1 && s->last_access == 0);
    Compound* got = compounds_get(s, "answer");
    assert(got != NULL && got->type == COMPOUND_INT);
    assert(got->data.i == 42);
    assert(compounds_handle_message(&msg) == -1); /* duplicate */

    CompoundsReportMsg bad = good;
    strcpy(bad.name, "other");
    bad.type = COMPOUND_NONE;
    msg = notify(&bad, sizeof(bad));
    assert(compounds_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    bad.name[20] = 'x'; /* garbage past the NUL */
    msg = notify(&bad, sizeof(bad));
    assert(compounds_handle_message(&msg) == -1);
    bad = good;
    strcpy(bad.name, "other");
    memset(bad.value_str, 0, sizeof(bad.value_str));
    bad.type = COMPOUND_STR; /* string must be nonempty */
    bad.value_int = 0;
    msg = notify(&bad, sizeof(bad));
    assert(compounds_handle_message(&msg) == -1);
    assert(s->count == 1);
    reject_all_types(compounds_handle_message, &good, sizeof(good));

    /* Explicit add exact; same name replaces in place. */
    assert(compounds_add_str(s, "greeting", "hi") == 0);
    assert(compounds_add_float(s, "pi", 3.25f) == 0);
    assert(s->count == 3 && s->last_access == 2);
    assert(compounds_add(s, "answer", 43) == 0);
    assert(s->count == 3 && s->last_access == 0);
    got = compounds_get(s, "answer");
    assert(got != NULL && got->data.i == 43);
    assert(compounds_add(s, "", 1) == -1);
    assert(compounds_add(s, "01234567890123456789012345678901",
                         1) == -1); /* 32 chars: no truncation */
    assert(compounds_add_str(s, "x", NULL) == -1);
    assert(compounds_add_str(s, "x", "") == -1);
    assert(compounds_add_float(s, "x", INFINITY) == -1);
    assert(compounds_add(NULL, "x", 1) == -1);
    assert(s->count == 3);
    assert(compounds_get(s, "missing") == NULL);
    assert(compounds_get(s, NULL) == NULL);

    /* Remove keeps last_access exact, clears the tail. */
    got = compounds_get(s, "pi");
    assert(got != NULL && s->last_access == 2);
    assert(compounds_remove(s, "greeting") == 0);
    assert(s->count == 2 && s->last_access == 1);
    assert(s->table[2].name[0] == '\0');
    assert(compounds_remove(s, "pi") == 0);
    assert(s->count == 1 && s->last_access == -1);
    assert(compounds_remove(s, "pi") == -1);
    assert(compounds_remove(s, NULL) == -1);

    /* Full table rejects a new name, replaces an old one. */
    char name[16];
    for (int i = s->count; i < MAX_COMPOUNDS; i++) {
        snprintf(name, sizeof(name), "n%d", i);
        assert(compounds_add(s, name, i) == 0);
    }
    assert(s->count == MAX_COMPOUNDS);
    assert(compounds_add(s, "overflow", 1) == -1);
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "overflow");
    good.type = COMPOUND_INT;
    msg = notify(&good, sizeof(good));
    assert(compounds_handle_message(&msg) == -1);
    assert(compounds_add(s, "answer", 44) == 0);
    compounds_clear(s);
    assert(s->count == 0 && s->last_access == -1);
    compounds_clear(NULL);
    compounds_init(NULL);
    compounds_cleanup(s);
    assert(s->count == 0 && s->last_access == -1);
}

static void test_no_drift(void) {
    MemsetState* memset_s = memset_module_state();
    ConstsState* consts = consts_module_state();
    LinkState* link = link_module_state();
    LinksState* links = links_module_state();
    CompoundState* compound = compound_module_state();
    CompoundsState* compounds = compounds_module_state();
    memset_init(memset_s);
    consts_init(consts);
    link_init_module(link);
    links_init(links);
    compound_init(compound);
    compounds_init(compounds);
    for (int i = 0; i < 200; i++) {
        memset_run(memset_s);
        consts_run(consts);
        link_run(link);
        links_run(links);
        compound_run(compound);
        compounds_run(compounds);
    }
    assert(memset_s->zero_count == 0 && consts->count == 0);
    assert(link->node_count == 0 && links->count == 0);
    assert(compound->compound_count == 0 && compounds->count == 0);
    assert(compounds->last_access == -1);
}

int main(void) {
    test_memset();
    test_consts();
    test_link();
    test_links();
    test_compound();
    test_compounds();
    test_no_drift();
    printf("test_primitive_handlers: ok\n");
    return 0;
}
