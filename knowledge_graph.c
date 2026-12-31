#define _POSIX_C_SOURCE 200809L

#include "knowledge_graph.h"
#ifndef KG_CORE_ONLY
#include "protocols.h"
#endif
#include "memory_safety.h"

#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
#ifdef _MSC_VER
#include <io.h>
#ifndef _SSIZE_T_DEFINED
typedef ptrdiff_t ssize_t;
#define _SSIZE_T_DEFINED
#endif
static ssize_t kg_getline(char **lineptr, size_t *n, FILE *stream) {
    if (!lineptr || !n || !stream) return -1;
    if (!*lineptr || *n == 0) {
        *n = 128;
        *lineptr = (char *)malloc(*n);
        if (!*lineptr) return -1;
    }
    size_t length = 0;
    int ch = EOF;
    while ((ch = fgetc(stream)) != EOF) {
        if (length + 1 >= *n) {
            size_t next = *n * 2;
            char *grown = (char *)realloc(*lineptr, next);
            if (!grown) return -1;
            *lineptr = grown;
            *n = next;
        }
        (*lineptr)[length++] = (char)ch;
        if (ch == '\n') break;
    }
    if (length == 0 && ch == EOF) return -1;
    (*lineptr)[length] = '\0';
    return (ssize_t)length;
}
#define getline kg_getline
#else
#include <unistd.h>
#endif

#ifndef KG_CORE_ONLY
#include "event_bus.h"
#endif

/* --- canonical assertion store (Milestone C, Stage A) -------------------
 * The store is an array of Assertions by value (fixed-size fields, no
 * per-assertion heap allocation). Ids are monotonic from kg_next_id and
 * never reused; the loader derives kg_next_id from the largest id on
 * disk, so a save/load round-trip preserves monotonicity. Disputes are
 * a bounded in-memory list, persisted as a trailing "# DISPUTES"
 * section in knowledge_graph.dat.
 */

static Assertion *assertions = NULL;
static size_t assertion_count = 0;
static size_t assertion_capacity = 0;
static uint64_t kg_next_id = 1;
static Dispute disputes[KG_MAX_DISPUTES];
static int dispute_count = 0;

#ifndef KG_CORE_ONLY
static void (*kg_retraction_hook_fn)(int64_t assertion_id) = NULL;
#endif

void kg_set_retraction_hook(void (*hook)(int64_t assertion_id)) {
#ifndef KG_CORE_ONLY
    kg_retraction_hook_fn = hook;
#else
    (void)hook;
#endif
}

static void kg_call_retraction_hook(uint64_t id) {
#ifndef KG_CORE_ONLY
    if (kg_retraction_hook_fn) kg_retraction_hook_fn((int64_t)id);
#else
    (void)id;
#endif
}

/* Knowledge-change events (design §11.4): payload "<id>:<OPERATION>".
 * A publish failure must never roll back a committed assertion, so the
 * return value is always ignored. No-op under KG_CORE_ONLY. */
static void kg_publish_knowledge_event(uint64_t id, const char *operation) {
#ifndef KG_CORE_ONLY
    EventBusState *bus = event_bus_module_state();
    if (!bus || !operation) return;
    char payload[EVENT_BUS_MAX_PAYLOAD];
    (void)snprintf(payload, sizeof(payload), "%llu:%s",
                   (unsigned long long)id, operation);
    (void)event_bus_publish(bus, EVENT_BUS_KNOWLEDGE_CHANGED,
                            "knowledge_graph", payload);
#else
    (void)id;
    (void)operation;
#endif
}

static const char *kg_status_operation(AssertionStatus status) {
    switch (status) {
        case ASSERT_PROPOSED: return "ASSERTION_PROPOSED";
        case ASSERT_ACCEPTED: return "ASSERTION_ACCEPTED";
        case ASSERT_DISPUTED: return "CONFLICT_IDENTIFIED";
        case ASSERT_RETRACTED: return "ASSERTION_REVISED";
        default: return "ASSERTION_REVISED";
    }
}

static char *copy_string(const char *value) {
    if (!value) return NULL;
    size_t length = strlen(value);
    char *copy = malloc(length + 1);
    if (copy) memcpy(copy, value, length + 1);
    return copy;
}

/* Copy a reason string, truncating to the field size. Never fails. */
static void copy_reason(char *dst, size_t dst_size, const char *reason) {
    if (!reason) {
        dst[0] = '\0';
        return;
    }
    size_t n = strlen(reason);
    if (n >= dst_size) n = dst_size - 1;
    memcpy(dst, reason, n);
    dst[n] = '\0';
}

int kg_init(void) {
    if (assertions) return 0;
    assertion_capacity = 32;
    assertions = calloc(assertion_capacity, sizeof(*assertions));
    if (!assertions) {
        assertion_capacity = 0;
        return -1;
    }
    assertion_count = 0;
    kg_next_id = 1;
    dispute_count = 0;
    return 0;
}

void kg_cleanup(void) {
    free(assertions);
    assertions = NULL;
    assertion_count = 0;
    assertion_capacity = 0;
    kg_next_id = 1;
    dispute_count = 0;
    /* The retraction hook is process-level, not store state: it survives. */
}

static Assertion *find_assertion(uint64_t id) {
    if (!assertions) return NULL;
    for (size_t i = 0; i < assertion_count; ++i) {
        if (assertions[i].id == id) return &assertions[i];
    }
    return NULL;
}

/* Append an assertion that already carries its id. Updates kg_next_id.
 * Returns 0 / -1 (store uninitialized and init failed, or cap reached). */
static int append_assertion(const Assertion *a) {
    if (!assertions && kg_init() != 0) return -1;
    if (assertion_count >= (size_t)KG_MAX_ASSERTIONS) return -1;
    if (assertion_count == assertion_capacity) {
        size_t next_capacity = assertion_capacity * 2;
        if (next_capacity > (size_t)KG_MAX_ASSERTIONS)
            next_capacity = (size_t)KG_MAX_ASSERTIONS;
        if (next_capacity <= assertion_capacity) return -1;
        Assertion *grown = realloc(assertions, next_capacity * sizeof(*assertions));
        if (!grown) return -1;
        assertions = grown;
        assertion_capacity = next_capacity;
    }
    assertions[assertion_count++] = *a;
    if (a->id == UINT64_MAX) {
        kg_next_id = 0; /* id space exhausted; further adds fail */
    } else if (a->id >= kg_next_id) {
        kg_next_id = a->id + 1;
    }
    return 0;
}

/* --- validation -------------------------------------------------------- */

static int field_fits(const char *value, size_t field_size) {
    /* strnlen == field_size means "not NUL-terminated inside the field". */
    return strnlen(value, field_size) < field_size;
}

/* Validate a caller-supplied assertion (design §3.1 + §5). An
 * out-of-range status is rejected (#295); a valid submitted status is
 * ignored by kg_assert_add, which always stores PROPOSED (truth
 * hardening, 2026-12-29). */
static int assertion_input_valid(const Assertion *in) {
    if (!in) return 0;
    if (strnlen(in->subject, sizeof(in->subject)) == 0 ||
        !field_fits(in->subject, sizeof(in->subject))) return 0;
    if (strnlen(in->predicate, sizeof(in->predicate)) == 0 ||
        !field_fits(in->predicate, sizeof(in->predicate))) return 0;
    if (strnlen(in->object, sizeof(in->object)) == 0 ||
        !field_fits(in->object, sizeof(in->object))) return 0;
    if (!field_fits(in->source_id, sizeof(in->source_id))) return 0;
    if (!field_fits(in->method, sizeof(in->method))) return 0;
    if (!field_fits(in->derivation_method, sizeof(in->derivation_method))) return 0;
    if (!field_fits(in->retraction_reason, sizeof(in->retraction_reason))) return 0;
    if (in->category < ASSERT_FORMAL || in->category > ASSERT_TESTIMONIAL) return 0;
    if (in->source_type < SRC_USER_TEACH || in->source_type > SRC_LEARNING) return 0;
    if (in->status < ASSERT_PROPOSED || in->status > ASSERT_RETRACTED) return 0;
    /* NaN fails the self-comparison; ±Inf fails the range check. */
    if (in->confidence != in->confidence ||
        in->confidence < 0.0f || in->confidence > 1.0f) return 0;
    if (in->premise_count < 0 || in->premise_count > 4) return 0;
    if (in->episode_id < -1 || in->supersedes_id < -1 || in->retracts_id < -1) return 0;
    return 1;
}

/* --- contradiction detection (design §4.1, §4.3) ----------------------- */

static int is_functional_predicate(const char *predicate) {
    return strcmp(predicate, "is_a") == 0 || strcmp(predicate, "means") == 0;
}

/* True when the two objects are linked by is_a themselves (either
 * direction), which resolves an apparent functional conflict. The
 * `skip` index (the assertion being added) is never consulted. */
static int objects_linked_by_is_a(const char *object_a, const char *object_b,
                                  size_t skip) {
    for (size_t i = 0; i < assertion_count; ++i) {
        if (i == skip) continue;
        const Assertion *a = &assertions[i];
        if (a->status == ASSERT_RETRACTED) continue;
        if (strcmp(a->predicate, "is_a") != 0) continue;
        if ((strcmp(a->subject, object_a) == 0 &&
             strcmp(a->object, object_b) == 0) ||
            (strcmp(a->subject, object_b) == 0 &&
             strcmp(a->object, object_a) == 0)) return 1;
    }
    return 0;
}

/* True when `negated` is the "NOT <plain>" form of `plain`. */
static int is_negated_twin(const char *plain, const char *negated) {
    if (strncmp(negated, "NOT ", 4) != 0) return 0;
    return strcmp(negated + 4, plain) == 0;
}

/* --- canonical API ------------------------------------------------------ */

int64_t kg_assert_add(const Assertion *in) {
    if (!assertion_input_valid(in)) return -1;
    if (!assertions && kg_init() != 0) return -1;
    if (assertion_count >= (size_t)KG_MAX_ASSERTIONS) return -1;
    if (kg_next_id == 0) return -1; /* id space exhausted */
    /* A derivation is only auditable when every cited premise resolves
     * to an existing canonical assertion. Zero is reserved for unused
     * premise slots, never for an active premise. */
    for (int i = 0; i < in->premise_count; ++i) {
        if (in->premise_ids[i] == 0 ||
            !find_assertion(in->premise_ids[i])) return -1;
    }

    Assertion a = *in;
    for (int i = a.premise_count; i < 4; ++i) a.premise_ids[i] = 0;
    a.id = kg_next_id;
    time_t now = time(NULL);
    if (a.created_at == 0) a.created_at = now;
    if (a.updated_at == 0) a.updated_at = a.created_at;
    /* Truth hardening (Usama, 2026-12-29: "AGI gains its knowledge
     * through truth"): the store, not caller discipline, enforces
     * PROPOSED entry. A caller-supplied status -- ACCEPTED included --
     * is ignored; assertion enters as a candidate, never as knowledge.
     * The only path that restores ACCEPTED is the internal v2 loader
     * (parse_v2_record appends directly), i.e. a current-format record
     * that was already accepted when written. Conflict detection below
     * may still mark the new assertion DISPUTED. */
    a.status = ASSERT_PROPOSED;

    if (append_assertion(&a) != 0) return -1;
    size_t self = assertion_count - 1;

    /* Add-time contradiction detection (design §4.3). Evidence-class
     * detection is NOT done here; it comes from the reasoning consult
     * (Stage B). Detection is O(assertions for the subject), bounded
     * by the cap. */
    int conflict = 0;
    if (a.status != ASSERT_RETRACTED) {
        for (size_t i = 0; i < assertion_count; ++i) {
            if (i == self) continue;
            Assertion *other = &assertions[i];
            if (other->status == ASSERT_RETRACTED) continue;
            if (strcmp(other->subject, a.subject) != 0) continue;
            DisputeClass conflict_class = DISPUTE_FUNCTIONAL;
            int is_conflict = 0;
            if (is_functional_predicate(a.predicate) &&
                strcmp(other->predicate, a.predicate) == 0 &&
                strcmp(other->object, a.object) != 0 &&
                !objects_linked_by_is_a(a.object, other->object, self)) {
                is_conflict = 1;
                conflict_class = DISPUTE_FUNCTIONAL;
            } else if (strcmp(other->object, a.object) == 0 &&
                       (is_negated_twin(a.predicate, other->predicate) ||
                        is_negated_twin(other->predicate, a.predicate))) {
                is_conflict = 1;
                conflict_class = DISPUTE_POLARITY;
            }
            if (!is_conflict) continue;
            conflict = 1;
            int other_was_disputed = (other->status == ASSERT_DISPUTED);
            other->status = ASSERT_DISPUTED;
            other->updated_at = now;
            assertions[self].status = ASSERT_DISPUTED;
            assertions[self].updated_at = now;
            if (dispute_count < KG_MAX_DISPUTES) {
                disputes[dispute_count].assertion_id_a = other->id;
                disputes[dispute_count].assertion_id_b = a.id;
                disputes[dispute_count].conflict_class = conflict_class;
                disputes[dispute_count].detected_at = now;
                ++dispute_count;
            }
            if (!other_was_disputed)
                kg_publish_knowledge_event(other->id, "CONFLICT_IDENTIFIED");
        }
    }

    kg_publish_knowledge_event(a.id, kg_status_operation(ASSERT_PROPOSED));
    if (conflict) kg_publish_knowledge_event(a.id, "CONFLICT_IDENTIFIED");
    return (int64_t)a.id;
}

int kg_assert_get(uint64_t id, Assertion *out) {
    if (!out) return -1;
    Assertion *found = find_assertion(id);
    if (!found) return -1;
    *out = *found;
    return 0;
}

int kg_assert_query_all(const char *subject, const char *predicate,
                        const char *object, int status_filter,
                        Assertion *out, int max_out) {
    if (!out || max_out <= 0) return -1;
    if (status_filter != -1 &&
        (status_filter < ASSERT_PROPOSED || status_filter > ASSERT_RETRACTED))
        return -1;
    int count = 0;
    for (size_t i = 0; i < assertion_count && count < max_out; ++i) {
        const Assertion *a = &assertions[i];
        if (subject && strcmp(a->subject, subject) != 0) continue;
        if (predicate && strcmp(a->predicate, predicate) != 0) continue;
        if (object && strcmp(a->object, object) != 0) continue;
        if (status_filter == -1) {
            if (a->status == ASSERT_RETRACTED) continue;
        } else if (status_filter == ASSERT_RETRACTED) {
            if (a->status != ASSERT_RETRACTED) continue;
        } else if ((int)a->status != status_filter) {
            continue;
        }
        out[count++] = *a;
    }
    return count;
}

int kg_assert_set_status(uint64_t id, AssertionStatus status, const char *reason) {
    if (status < ASSERT_PROPOSED || status > ASSERT_RETRACTED) return -1;
    /* Truth hardening: no basis-recording promotion path has been
     * ruled on yet (free-being gate), and Assertion cannot record a
     * basis, so promotion to ACCEPTED is fail-closed here rather
     * than representable without one. This removes a bypass; it
     * builds no promotion machinery. Demotion, dispute, retraction
     * and supersession are unchanged. */
    if (status == ASSERT_ACCEPTED) return -1;
    Assertion *a = find_assertion(id);
    if (!a) return -1;
    if (status == ASSERT_RETRACTED && (!reason || reason[0] == '\0')) return -1;
    AssertionStatus old_status = a->status;
    a->status = status;
    a->updated_at = time(NULL);
    if (status == ASSERT_RETRACTED) {
        copy_reason(a->retraction_reason, sizeof(a->retraction_reason), reason);
    } else {
        a->retraction_reason[0] = '\0';
    }
    if (status == ASSERT_RETRACTED && old_status != ASSERT_RETRACTED)
        kg_call_retraction_hook(id);
    kg_publish_knowledge_event(id, kg_status_operation(status));
    return 0;
}

int kg_assert_retract(uint64_t id, const char *reason) {
    if (!reason || reason[0] == '\0') return -1;
    Assertion *a = find_assertion(id);
    if (!a) return -1;
    int was_retracted = (a->status == ASSERT_RETRACTED);
    a->status = ASSERT_RETRACTED;
    copy_reason(a->retraction_reason, sizeof(a->retraction_reason), reason);
    a->updated_at = time(NULL);
    if (!was_retracted) {
        kg_call_retraction_hook(id);
        kg_publish_knowledge_event(id, "ASSERTION_REVISED");
    }
    return 0;
}

int kg_assert_supersede(uint64_t old_id, uint64_t new_id) {
    if (old_id == new_id) return -1;
    Assertion *old_a = find_assertion(old_id);
    Assertion *new_a = find_assertion(new_id);
    if (!old_a || !new_a) return -1;
    if (old_a->status == ASSERT_RETRACTED) return -1;
    /* A replacement must itself be current and must not already be the
     * replacement endpoint of another assertion. Otherwise superseding
     * could revive retracted knowledge or overwrite an existing provenance
     * link, making the revision history ambiguous. */
    if (new_a->status == ASSERT_RETRACTED || new_a->supersedes_id > 0)
        return -1;
    time_t now = time(NULL);
    old_a->status = ASSERT_RETRACTED;
    old_a->supersedes_id = (int64_t)new_id;
    copy_reason(old_a->retraction_reason, sizeof(old_a->retraction_reason),
                "superseded");
    old_a->updated_at = now;
    /* Both directions are recorded deliberately: the retired assertion
     * points at its replacement and the replacement points at what it
     * replaced, so either side resolves without a second lookup. */
    new_a->supersedes_id = (int64_t)old_id;
    new_a->updated_at = now;
    kg_call_retraction_hook(old_id);
    kg_publish_knowledge_event(old_id, "ASSERTION_REVISED");
    return 0;
}

int kg_dispute_count(void) {
    return dispute_count;
}

int kg_dispute_get(int index, Dispute *out) {
    if (!out || index < 0 || index >= dispute_count) return -1;
    *out = disputes[index];
    return 0;
}


/* Tranche 2 command helpers: padded fixed-size strings must be
 * NUL-terminated with zero padding (goal-handler precedent), and
 * replies ride MSG_RESPONSE echoing the correlation id. */
static int cmd_str_valid(const char* s, size_t cap, int allow_empty) {
    const char* end = (const char*)memchr(s, 0, cap);
    if (!end || (!allow_empty && end == s)) return 0;
    for (const char* p = end + 1; p < s + cap; ++p)
        if (*p != 0) return 0;
    return 1;
}

static void kg_cmd_reply(const Message* msg, const KgCommandReplyMsg* reply) {
#ifndef KG_CORE_ONLY
    if (msg->from_port >= 0) {
        int self = port_find(get_port_manager(), "knowledge_graph");
        proto_respond(self, msg, reply, sizeof(*reply));
    }
#else
    (void)msg; (void)reply; /* core-only builds have no port fabric */
#endif
}

static int kg_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(KgCommandMsg)) return -1;
    KgCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (!cmd_str_valid(cmd.subject, sizeof(cmd.subject), 0) ||
        !cmd_str_valid(cmd.predicate, sizeof(cmd.predicate), 1) ||
        !cmd_str_valid(cmd.object, sizeof(cmd.object), 1)) return -1;

    if (cmd.command == KG_COMMAND_ADD_PROPOSED) {
        if (cmd.status_filter != 0 || !cmd.predicate[0] || !cmd.object[0])
            return -1;
        Assertion found[1];
        int existing = kg_assert_query_all(cmd.subject, cmd.predicate,
                                           cmd.object, -1, found, 1);
        if (existing < 0) return -1;
        KgCommandReplyMsg reply;
        memset(&reply, 0, sizeof(reply));
        reply.command = cmd.command;
        if (existing == 1) { /* exact duplicate: report, never re-add */
            reply.result = (int)found[0].status;
            reply.id = (int64_t)found[0].id;
            reply.count = 1;
            safe_strcpy(reply.object, found[0].object, sizeof(reply.object));
            kg_cmd_reply(msg, &reply);
            return 0;
        }
        Assertion in;
        memset(&in, 0, sizeof(in));
        safe_strcpy(in.subject, cmd.subject, sizeof(in.subject));
        safe_strcpy(in.predicate, cmd.predicate, sizeof(in.predicate));
        safe_strcpy(in.object, cmd.object, sizeof(in.object));
        in.category = ASSERT_TESTIMONIAL;
        in.source_type = SRC_USER_TEACH;
        safe_strcpy(in.source_id, "bus-command", sizeof(in.source_id));
        safe_strcpy(in.method, "bus-teach", sizeof(in.method));
        in.episode_id = -1;
        in.confidence = 0.5f;
        /* PROPOSED only: no message accepts or promotes knowledge;
         * promotion stays gated on the free-being ruling. */
        in.status = ASSERT_PROPOSED;
        in.supersedes_id = -1;
        in.retracts_id = -1;
        int64_t id = kg_assert_add(&in);
        if (id <= 0) return -1;
        Assertion stored;
        if (kg_assert_get((uint64_t)id, &stored) != 0) return -1;
        reply.result = (int)stored.status; /* PROPOSED, or DISPUTED on conflict */
        reply.id = id;
        reply.count = 1;
        safe_strcpy(reply.object, stored.object, sizeof(reply.object));
        kg_cmd_reply(msg, &reply);
        return 0;
    }

    if (cmd.command == KG_COMMAND_QUERY) {
        if (cmd.status_filter != -1 &&
            (cmd.status_filter < ASSERT_PROPOSED ||
             cmd.status_filter > ASSERT_RETRACTED)) return -1;
        Assertion found[16];
        int n = kg_assert_query_all(cmd.subject,
                                    cmd.predicate[0] ? cmd.predicate : NULL,
                                    cmd.object[0] ? cmd.object : NULL,
                                    cmd.status_filter, found, 16);
        if (n < 0) return -1;
        KgCommandReplyMsg reply;
        memset(&reply, 0, sizeof(reply));
        reply.command = cmd.command;
        reply.count = n;
        reply.id = n > 0 ? (int64_t)found[0].id : -1;
        reply.result = n > 0 ? (int)found[0].status : 0;
        if (n > 0) safe_strcpy(reply.object, found[0].object, sizeof(reply.object));
        kg_cmd_reply(msg, &reply);
        return n > 0 ? 0 : -1;
    }
    return -1;
}

int knowledge_graph_handle_message(const Message *msg) {
    if (msg && msg->type == MSG_REQUEST) return kg_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(KnowledgeGraphReportMsg)) {
        return -1;
    }
    KnowledgeGraphReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int64_t proposed = 0, accepted = 0, disputed = 0, retracted = 0;
    for (size_t i = 0; i < assertion_count; ++i) {
        switch (assertions[i].status) {
            case ASSERT_PROPOSED: proposed++; break;
            case ASSERT_ACCEPTED: accepted++; break;
            case ASSERT_DISPUTED: disputed++; break;
            case ASSERT_RETRACTED: retracted++; break;
            default: return -1; /* corrupt store: fail closed */
        }
    }
    if (payload.assertion_count != (int64_t)assertion_count ||
        payload.proposed_count != proposed ||
        payload.accepted_count != accepted ||
        payload.disputed_count != disputed ||
        payload.retracted_count != retracted ||
        payload.dispute_count != (int64_t)dispute_count ||
        payload.next_id != kg_next_id) {
        return -1;
    }
    return 0;
}

/* --- legacy triple adapter ---------------------------------------------- */

int kg_add(const char *subject, const char *predicate, const char *object) {
    if (!subject || !predicate || !object) return -1;
    Assertion in;
    memset(&in, 0, sizeof(in));
    if (strlen(subject) >= sizeof(in.subject) ||
        strlen(predicate) >= sizeof(in.predicate) ||
        strlen(object) >= sizeof(in.object)) return -1;
    safe_strcpy(in.subject, subject, sizeof(in.subject));
    safe_strcpy(in.predicate, predicate, sizeof(in.predicate));
    safe_strcpy(in.object, object, sizeof(in.object));
    in.category = ASSERT_TESTIMONIAL;
    in.source_type = SRC_LEGACY;
    safe_strcpy(in.source_id, "legacy", sizeof(in.source_id));
    safe_strcpy(in.method, "legacy", sizeof(in.method));
    in.episode_id = -1;
    in.confidence = 0.5f;
    /* Owner decision 2026-12-10: the live triple API follows the
     * same rule as every legacy import — bare triples enter as
     * PROPOSED candidates, not accepted evidence. Runtime graph
     * additions (add_node/add_edge) are therefore candidates until
     * promoted; the reasoning consult still counts ACCEPTED only. */
    in.status = ASSERT_PROPOSED;
    in.supersedes_id = -1;
    in.retracts_id = -1;
    return kg_assert_add(&in) < 0 ? -1 : 0;
}

char *kg_query(const char *subject, const char *predicate, const char *object) {
    if (!assertions || !subject) return NULL;
    for (size_t i = 0; i < assertion_count; ++i) {
        const Assertion *item = &assertions[i];
        if (strcmp(item->subject, subject) == 0 &&
            (!predicate || strcmp(item->predicate, predicate) == 0) &&
            (!object || strcmp(item->object, object) == 0)) {
            return copy_string(item->object);
        }
    }
    return NULL;
}

char *kg_query_status(const char *subject, const char *predicate,
                      const char *object, int status_filter) {
    if (!assertions || !subject) return NULL;
    if (status_filter != -1 &&
        (status_filter < ASSERT_PROPOSED || status_filter > ASSERT_RETRACTED))
        return NULL;
    for (size_t i = 0; i < assertion_count; ++i) {
        const Assertion *item = &assertions[i];
        if (strcmp(item->subject, subject) != 0) continue;
        if (predicate && strcmp(item->predicate, predicate) != 0) continue;
        if (object && strcmp(item->object, object) != 0) continue;
        if (status_filter == -1) {
            if (item->status == ASSERT_RETRACTED) continue;
        } else if ((int)item->status != status_filter) {
            continue;
        }
        return copy_string(item->object);
    }
    return NULL;
}

/* --- persistence: KG v2 + v1 migration ---------------------------------- */

static int decode_field(char *field) {
    char *read_pos = field;
    char *write_pos = field;
    while (*read_pos) {
        if (*read_pos != '\\') {
            *write_pos++ = *read_pos++;
            continue;
        }
        ++read_pos;
        if (!*read_pos) return -1;
        switch (*read_pos++) {
            case '\\': *write_pos++ = '\\'; break;
            case 't': *write_pos++ = '\t'; break;
            case 'n': *write_pos++ = '\n'; break;
            case 'r': *write_pos++ = '\r'; break;
            default: return -1;
        }
    }
    *write_pos = '\0';
    return 0;
}

/* Strict numeric parsers: the whole field must be one number, no
 * leading sign for unsigned, no trailing junk. */
static int parse_u64(const char *s, uint64_t *out) {
    if (!s || !*s || *s == '-' || *s == '+') return -1;
    errno = 0;
    char *end = NULL;
    unsigned long long value = strtoull(s, &end, 10);
    if (errno != 0 || !end || *end != '\0') return -1;
    *out = (uint64_t)value;
    return 0;
}

static int parse_i64(const char *s, int64_t *out) {
    if (!s || !*s) return -1;
    errno = 0;
    char *end = NULL;
    long long value = strtoll(s, &end, 10);
    if (errno != 0 || !end || *end != '\0') return -1;
    *out = (int64_t)value;
    return 0;
}

static int parse_confidence(const char *s, float *out) {
    if (!s || !*s) return -1;
    errno = 0;
    char *end = NULL;
    float value = strtof(s, &end);
    if (errno != 0 || !end || *end != '\0') return -1;
    /* NaN fails the self-comparison; ±Inf fails the range check. */
    if (value != value || value < 0.0f || value > 1.0f) return -1;
    *out = value;
    return 0;
}

/* Split a line on tabs into at most max_fields fields. Returns the field
 * count, or -1 when there are more than max_fields fields. */
static int split_tabs(char *line, char **fields, int max_fields) {
    int count = 0;
    char *p = line;
    fields[count++] = p;
    while (count < max_fields) {
        char *tab = strchr(p, '\t');
        if (!tab) break;
        *tab = '\0';
        p = tab + 1;
        fields[count++] = p;
    }
    if (strchr(p, '\t')) return -1;
    return count;
}

/* The v1 -> assertion upgrade (design §3.1 legacy provenance). This is
 * implemented inline here on purpose: the KG core must keep linking
 * with knowledge_graph.c alone (KG_CORE_ONLY), so it cannot call the
 * migration module's migration_kg_triple_to_assertion. The migration
 * module owns format *detection* and the same upgrade semantics for
 * its own diagnostics; the duplication is deliberate and documented. */
static int legacy_triple_to_assertion(const char *subject,
                                      const char *predicate,
                                      const char *object, Assertion *out) {
    memset(out, 0, sizeof(*out));
    if (strlen(subject) >= sizeof(out->subject) ||
        strlen(predicate) >= sizeof(out->predicate) ||
        strlen(object) >= sizeof(out->object)) return -1;
    safe_strcpy(out->subject, subject, sizeof(out->subject));
    safe_strcpy(out->predicate, predicate, sizeof(out->predicate));
    safe_strcpy(out->object, object, sizeof(out->object));
    out->category = ASSERT_TESTIMONIAL;
    out->source_type = SRC_LEGACY;
    safe_strcpy(out->source_id, "legacy", sizeof(out->source_id));
    safe_strcpy(out->method, "legacy-import", sizeof(out->method));
    out->episode_id = -1;
    out->confidence = 0.5f;
    /* Owner decision 2026-12-10: all legacy imports enter as PROPOSED,
     * including v1-triple upgrades. Keep the SRC_LEGACY provenance so a
     * legacy-origin candidate stays distinguishable from a newly taught
     * one, even though both are PROPOSED. */
    out->status = ASSERT_PROPOSED;
    out->supersedes_id = -1;
    out->retracts_id = -1;
    time_t now = time(NULL);
    out->created_at = now;
    out->updated_at = now;
    return 0;
}

/* Parse one v1 triple line and store it as a legacy assertion. The
 * upgrade path deliberately bypasses add-time contradiction detection
 * and event publication: the old format records no acceptance state,
 * so the upgraded triple enters as a PROPOSED candidate, not as
 * accepted evidence. */
static int parse_v1_record(char *line, bool escaped) {
    char *first = strchr(line, '\t');
    if (!first) return -1;
    *first++ = '\0';
    char *second = strchr(first, '\t');
    if (!second) return -1;
    *second++ = '\0';
    if (strchr(second, '\t')) return -1;
    if (escaped && (decode_field(line) != 0 ||
                    decode_field(first) != 0 ||
                    decode_field(second) != 0)) return -1;
    Assertion a;
    if (legacy_triple_to_assertion(line, first, second, &a) != 0) return -1;
    if (assertion_count >= (size_t)KG_MAX_ASSERTIONS) return -1;
    a.id = kg_next_id;
    return append_assertion(&a);
}

/* Parse the premise_ids column: 1-4 comma-separated ids, 0 = unused.
 * premise_count is the number of non-zero ids. */
static int parse_premise_ids(char *s, uint64_t ids[4], int *count_out) {
    if (!s || !*s) return -1;
    int n = 0;
    char *p = s;
    for (;;) {
        char *comma = strchr(p, ',');
        if (comma) *comma = '\0';
        if (n >= 4) return -1;
        if (parse_u64(p, &ids[n]) != 0) return -1;
        ++n;
        if (!comma) break;
        p = comma + 1;
        if (!*p) return -1;
    }
    int count = 0;
    for (int i = 0; i < n; ++i) {
        if (ids[i] != 0) ++count;
    }
    for (int i = n; i < 4; ++i) ids[i] = 0;
    *count_out = count;
    return 0;
}

/* Parse one v2 assertion line (18 escaped-TSV columns). Columns:
 * id, subject, predicate, object, category, source_type, source_id,
 * method, episode_id, confidence, status, created_at, updated_at,
 * supersedes_id, retracts_id, premise_ids, derivation_method,
 * retraction_reason. */
static int parse_v2_record(char *line) {
    char *f[18];
    if (split_tabs(line, f, 18) != 18) return -1;

    uint64_t id, tmp;
    int category, source_type, status;
    int64_t episode_id, supersedes_id, retracts_id, created_at, updated_at;
    float confidence;
    if (parse_u64(f[0], &id) != 0 || id == 0 || id == UINT64_MAX) return -1;
    if (find_assertion(id)) return -1; /* duplicate id */
    if (parse_u64(f[4], &tmp) != 0 ||
        tmp < ASSERT_FORMAL || tmp > ASSERT_TESTIMONIAL) return -1;
    category = (int)tmp;
    if (parse_u64(f[5], &tmp) != 0 ||
        tmp < SRC_USER_TEACH || tmp > SRC_LEARNING) return -1;
    source_type = (int)tmp;
    if (parse_i64(f[8], &episode_id) != 0 || episode_id < -1) return -1;
    if (parse_confidence(f[9], &confidence) != 0) return -1;
    if (parse_u64(f[10], &tmp) != 0 ||
        tmp < ASSERT_PROPOSED || tmp > ASSERT_RETRACTED) return -1;
    status = (int)tmp;
    if (parse_i64(f[11], &created_at) != 0 || created_at < 0) return -1;
    if (parse_i64(f[12], &updated_at) != 0 || updated_at < 0) return -1;
    if (parse_i64(f[13], &supersedes_id) != 0 || supersedes_id < -1) return -1;
    if (parse_i64(f[14], &retracts_id) != 0 || retracts_id < -1) return -1;

    uint64_t premise_ids[4];
    int premise_count;
    if (parse_premise_ids(f[15], premise_ids, &premise_count) != 0) return -1;

    if (decode_field(f[1]) != 0 || decode_field(f[2]) != 0 ||
        decode_field(f[3]) != 0 || decode_field(f[6]) != 0 ||
        decode_field(f[7]) != 0 || decode_field(f[16]) != 0 ||
        decode_field(f[17]) != 0) return -1;

    Assertion a;
    memset(&a, 0, sizeof(a));
    if (strnlen(f[1], sizeof(a.subject)) == 0 ||
        !field_fits(f[1], sizeof(a.subject))) return -1;
    if (strnlen(f[2], sizeof(a.predicate)) == 0 ||
        !field_fits(f[2], sizeof(a.predicate))) return -1;
    if (strnlen(f[3], sizeof(a.object)) == 0 ||
        !field_fits(f[3], sizeof(a.object))) return -1;
    if (!field_fits(f[6], sizeof(a.source_id))) return -1;
    if (!field_fits(f[7], sizeof(a.method))) return -1;
    if (!field_fits(f[16], sizeof(a.derivation_method))) return -1;
    if (!field_fits(f[17], sizeof(a.retraction_reason))) return -1;
    a.id = id;
    safe_strcpy(a.subject, f[1], sizeof(a.subject));
    safe_strcpy(a.predicate, f[2], sizeof(a.predicate));
    safe_strcpy(a.object, f[3], sizeof(a.object));
    a.category = (AssertionCategory)category;
    a.source_type = (AssertionSourceType)source_type;
    safe_strcpy(a.source_id, f[6], sizeof(a.source_id));
    safe_strcpy(a.method, f[7], sizeof(a.method));
    a.episode_id = episode_id;
    a.confidence = confidence;
    a.status = (AssertionStatus)status;
    a.created_at = (time_t)created_at;
    a.updated_at = (time_t)updated_at;
    a.supersedes_id = supersedes_id;
    a.retracts_id = retracts_id;
    memcpy(a.premise_ids, premise_ids, sizeof(a.premise_ids));
    a.premise_count = premise_count;
    safe_strcpy(a.derivation_method, f[16], sizeof(a.derivation_method));
    safe_strcpy(a.retraction_reason, f[17], sizeof(a.retraction_reason));
    if (assertion_count >= (size_t)KG_MAX_ASSERTIONS) return -1;
    return append_assertion(&a);
}

/* Portable space-delimited tokenizer for the persisted dispute record.
 * Unlike strtok_r, this needs no POSIX extension and is available to MSVC. */
static char *kg_next_space_token(char **cursor) {
    if (!cursor || !*cursor) return NULL;
    char *p = *cursor;
    while (*p == ' ') ++p;
    if (*p == '\0') {
        *cursor = NULL;
        return NULL;
    }
    char *token = p;
    while (*p && *p != ' ') ++p;
    if (*p) {
        *p++ = '\0';
        *cursor = p;
    } else {
        *cursor = NULL;
    }
    return token;
}

/* Parse one "# DISPUTE <a> <b> <class> <detected_at>" line. Both ids
 * must already be loaded assertions; a dispute with itself is invalid. */
static int parse_dispute_line(char *line) {
    char *cursor = line;
    char *tok = kg_next_space_token(&cursor);
    if (!tok || strcmp(tok, "#") != 0) return -1;
    tok = kg_next_space_token(&cursor);
    if (!tok || strcmp(tok, "DISPUTE") != 0) return -1;
    uint64_t a, b;
    int64_t conflict_class, detected_at;
    tok = kg_next_space_token(&cursor);
    if (!tok || parse_u64(tok, &a) != 0 || a == 0) return -1;
    tok = kg_next_space_token(&cursor);
    if (!tok || parse_u64(tok, &b) != 0 || b == 0) return -1;
    tok = kg_next_space_token(&cursor);
    if (!tok || parse_i64(tok, &conflict_class) != 0 ||
        conflict_class < DISPUTE_FUNCTIONAL || conflict_class > DISPUTE_EVIDENCE)
        return -1;
    tok = kg_next_space_token(&cursor);
    if (!tok || parse_i64(tok, &detected_at) != 0 || detected_at < 0) return -1;
    if (kg_next_space_token(&cursor) != NULL) return -1; /* trailing junk */
    if (a == b) return -1;
    if (!find_assertion(a) || !find_assertion(b)) return -1;
    if (dispute_count >= KG_MAX_DISPUTES) return -1;
    disputes[dispute_count].assertion_id_a = a;
    disputes[dispute_count].assertion_id_b = b;
    disputes[dispute_count].conflict_class = (DisputeClass)conflict_class;
    disputes[dispute_count].detected_at = (time_t)detected_at;
    ++dispute_count;
    return 0;
}

int kg_load(const char *filename) {
    if (!filename || (!assertions && kg_init() != 0)) return -1;
    FILE *file = fopen(filename, "r");
    if (!file) return errno == ENOENT ? 0 : -1;

    char *line = NULL;
    size_t line_capacity = 0;
    size_t starting_count = assertion_count;
    uint64_t starting_next_id = kg_next_id;
    int starting_disputes = dispute_count;
    bool success = true;
    bool first_line = true;
    int format = 0; /* 0 = v1 unescaped, 1 = v1 escaped, 2 = v2 */
    bool in_disputes = false;
    bool saw_disputes_header = false;
    ssize_t length;

    while ((length = getline(&line, &line_capacity, file)) != -1) {
        while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r'))
            line[--length] = '\0';
        if (first_line) {
            first_line = false;
            if (strcmp(line, "# AGI-KG 2") == 0) {
                format = 2;
                continue;
            }
            if (strcmp(line, "# AGI-KG 1") == 0) {
                format = 1;
                continue;
            }
            /* No header: legacy v1, unescaped. */
        }
        if (format == 2) {
            if (!in_disputes && strcmp(line, "# DISPUTES") == 0) {
                if (saw_disputes_header) {
                    success = false;
                    break;
                }
                saw_disputes_header = true;
                in_disputes = true;
                continue;
            }
            if (in_disputes) {
                if (parse_dispute_line(line) != 0) {
                    success = false;
                    break;
                }
                continue;
            }
            if (strncmp(line, "# DISPUTE ", 10) == 0 ||
                strcmp(line, "# DISPUTE") == 0) {
                /* Dispute line outside the disputes section. */
                success = false;
                break;
            }
            if (parse_v2_record(line) != 0) {
                success = false;
                break;
            }
        } else {
            if (parse_v1_record(line, format == 1) != 0) {
                success = false;
                break;
            }
        }
    }
    if (ferror(file)) success = false;
    free(line);
    if (fclose(file) != 0) success = false;

    if (!success) {
        assertion_count = starting_count;
        kg_next_id = starting_next_id;
        dispute_count = starting_disputes;
        return -1;
    }
    return 1;
}

static int write_escaped(FILE *file, const char *value) {
    for (const unsigned char *p = (const unsigned char *)value; *p; ++p) {
        const char *escape = NULL;
        switch (*p) {
            case '\\': escape = "\\\\"; break;
            case '\t': escape = "\\t"; break;
            case '\n': escape = "\\n"; break;
            case '\r': escape = "\\r"; break;
            default:
                if (fputc(*p, file) == EOF) return -1;
                continue;
        }
        if (fputs(escape, file) == EOF) return -1;
    }
    return 0;
}

/* One v2 assertion line: 18 escaped-TSV columns. Confidence uses %.9g,
 * which round-trips a float exactly. */
static int write_assertion_line(FILE *file, const Assertion *a) {
    if (fprintf(file, "%llu\t", (unsigned long long)a->id) < 0) return -1;
    if (write_escaped(file, a->subject) != 0 ||
        fputc('\t', file) == EOF) return -1;
    if (write_escaped(file, a->predicate) != 0 ||
        fputc('\t', file) == EOF) return -1;
    if (write_escaped(file, a->object) != 0 ||
        fputc('\t', file) == EOF) return -1;
    if (fprintf(file, "%d\t%d\t", (int)a->category, (int)a->source_type) < 0)
        return -1;
    if (write_escaped(file, a->source_id) != 0 ||
        fputc('\t', file) == EOF) return -1;
    if (write_escaped(file, a->method) != 0 ||
        fputc('\t', file) == EOF) return -1;
    if (fprintf(file, "%lld\t%.9g\t%d\t%lld\t%lld\t%lld\t%lld\t",
                (long long)a->episode_id, (double)a->confidence,
                (int)a->status, (long long)a->created_at,
                (long long)a->updated_at, (long long)a->supersedes_id,
                (long long)a->retracts_id) < 0) return -1;
    if (fprintf(file, "%llu,%llu,%llu,%llu\t",
                (unsigned long long)a->premise_ids[0],
                (unsigned long long)a->premise_ids[1],
                (unsigned long long)a->premise_ids[2],
                (unsigned long long)a->premise_ids[3]) < 0) return -1;
    if (write_escaped(file, a->derivation_method) != 0 ||
        fputc('\t', file) == EOF) return -1;
    if (write_escaped(file, a->retraction_reason) != 0) return -1;
    if (fputc('\n', file) == EOF) return -1;
    return 0;
}

int kg_save(const char *filename) {
    if (!filename || !assertions) return -1;
    size_t filename_length = strlen(filename);
#ifdef _WIN32
    static const char suffix[] = ".tmp";
#else
    static const char suffix[] = ".tmp.XXXXXX";
#endif
    if (filename_length > SIZE_MAX - sizeof(suffix)) return -1;
    char *temporary = malloc(filename_length + sizeof(suffix));
    if (!temporary) return -1;
    (void)snprintf(temporary, filename_length + sizeof(suffix),
                   "%s%s", filename, suffix);

    FILE *file = NULL;
#ifndef _WIN32
    int fd = -1;
#endif

#ifdef _WIN32
    file = fopen(temporary, "w");
    if (!file) {
        free(temporary);
        return -1;
    }
#else
    fd = mkstemp(temporary);
    if (fd < 0) {
        free(temporary);
        return -1;
    }
    file = fdopen(fd, "w");
    if (!file) {
        (void)close(fd);
        (void)unlink(temporary);
        free(temporary);
        return -1;
    }
#endif

    int status = fputs("# AGI-KG 2\n", file) == EOF ? -1 : 0;
    for (size_t i = 0; status == 0 && i < assertion_count; ++i) {
        if (write_assertion_line(file, &assertions[i]) != 0) status = -1;
    }
    if (status == 0 && dispute_count > 0) {
        if (fputs("# DISPUTES\n", file) == EOF) status = -1;
        for (int i = 0; status == 0 && i < dispute_count; ++i) {
            if (fprintf(file, "# DISPUTE %llu %llu %d %lld\n",
                        (unsigned long long)disputes[i].assertion_id_a,
                        (unsigned long long)disputes[i].assertion_id_b,
                        (int)disputes[i].conflict_class,
                        (long long)disputes[i].detected_at) < 0) status = -1;
        }
    }
    if (status == 0 && fflush(file) != 0) status = -1;
#ifdef _WIN32
    if (status == 0 && _commit(_fileno(file)) != 0) status = -1;
    if (fclose(file) != 0) status = -1;
    if (status == 0 &&
        !MoveFileExA(temporary, filename,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) status = -1;
    if (status != 0) (void)remove(temporary);
#else
    if (status == 0 && fsync(fd) != 0) status = -1;
    if (fclose(file) != 0) status = -1;
    if (status == 0 && rename(temporary, filename) != 0) status = -1;
    if (status != 0) (void)unlink(temporary);
#endif
    free(temporary);
    return status;
}

/* --- knowledge_graph module wrapper -------------------------------------
 * Folded in from the former knowledge_graph_module (2026-12-05 checkup,
 * issue #11). The module API is implemented on the kg_* assertion core
 * above; the old Node/Edge arrays are gone. Guarded by KG_CORE_ONLY so
 * tests/test_knowledge_graph.c can link the core standalone.
 */
#ifndef KG_CORE_ONLY

#include <time.h>

static KnowledgeGraphState kg_module_state = {0};
static bool kg_store_loaded = false;
static int kg_store_load_status = 0;

void knowledge_graph_add_node(KnowledgeGraphState* kg, const char* id, const char* label) {
    if (!kg || !id || !label || kg->node_count < 0 ||
        kg->node_count > KG_MAX_ASSERTIONS) return;

    char* existing = kg_query(id, "label", NULL);
    if (existing) {
        free(existing);
        return;
    }
    if (kg_add(id, "label", label) == 0) {
        kg->node_count++;
        kg->last_update = time(NULL);
    }
}

void knowledge_graph_add_edge(KnowledgeGraphState* kg, const char* from, const char* to, const char* relation) {
    if (!kg || !from || !to || !relation || kg->edge_count < 0 ||
        kg->edge_count > KG_MAX_ASSERTIONS) return;

    char* existing = kg_query(from, relation, to);
    if (existing) {
        free(existing);
        return;
    }
    if (kg_add(from, relation, to) == 0) {
        kg->edge_count++;
        kg->last_update = time(NULL);
    }
}

const char** knowledge_graph_query(KnowledgeGraphState* kg, const char* node_id, int* result_count) {
    if (!kg || !node_id || !result_count) return NULL;

    static char results[10][64];
    static const char* result_ptrs[10];
    *result_count = 0;

    for (size_t i = 0; i < assertion_count && *result_count < 10; i++) {
        if (strcmp(assertions[i].subject, node_id) == 0 &&
            strcmp(assertions[i].predicate, "label") != 0) {
            size_t len = strnlen(assertions[i].object,
                                 sizeof(assertions[i].object));
            if (len > 63) len = 63;
            memcpy(results[*result_count], assertions[i].object, len);
            results[*result_count][len] = '\0';
            result_ptrs[*result_count] = results[*result_count];
            (*result_count)++;
        }
    }

    return result_ptrs;
}

void knowledge_graph_init(void* state) {
    KnowledgeGraphState* kg = (KnowledgeGraphState*)state;
    if (!kg) return;
    kg->node_count = 0;
    kg->edge_count = 0;
    kg->last_update = time(NULL);

    if (kg_init() != 0) {
        kg_store_load_status = -1;
        fprintf(stderr, "[Knowledge Graph] Failed to initialize triple storage.\n");
        return;
    }

    if (!kg_store_loaded) {
        int load_result = kg_load("knowledge_graph.dat");
        kg_store_load_status = load_result;
        if (load_result < 0) {
            fprintf(stderr, "[Knowledge Graph] Could not load knowledge_graph.dat; starting with an empty graph.\n");
        }
        kg_store_loaded = true;
    }
    for (size_t i = 0; i < assertion_count; ++i) {
        if (strcmp(assertions[i].predicate, "label") == 0) {
            kg->node_count++;
        } else {
            kg->edge_count++;
        }
    }

    knowledge_graph_add_node(kg, "self", "I");
    knowledge_graph_add_node(kg, "learn", "learning");
    knowledge_graph_add_node(kg, "know", "knowledge");
    knowledge_graph_add_node(kg, "exist", "existence");

    knowledge_graph_add_edge(kg, "self", "learn", "enables");
    knowledge_graph_add_edge(kg, "learn", "know", "produces");
    knowledge_graph_add_edge(kg, "self", "exist", "is");
}

int knowledge_graph_reload(void) {
    kg_cleanup();
    kg_store_loaded = false;
    kg_store_load_status = -1;
    knowledge_graph_init(&kg_module_state);
    return kg_store_load_status < 0 ? -1 : 0;
}

int knowledge_graph_load_status(void) {
    return kg_store_load_status;
}

void knowledge_graph_run(void* state) {
    KnowledgeGraphState* kg = (KnowledgeGraphState*)state;
    if (!kg) return;
    kg->last_update = time(NULL);
}

void knowledge_graph_cleanup(void* state) {
    KnowledgeGraphState* kg = (KnowledgeGraphState*)state;
    if (kg) {
        if (kg_save("knowledge_graph.dat") != 0) {
            fprintf(stderr, "[Knowledge Graph] Failed to save knowledge_graph.dat.\n");
        }
        printf("[Knowledge Graph] Nodes: %d, Edges: %d\n", kg->node_count, kg->edge_count);
    }
}

KnowledgeGraphState* knowledge_graph_module_state(void) {
    return &kg_module_state;
}

Module* knowledge_graph_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "knowledge_graph", &kg_module_state,
                      knowledge_graph_init, knowledge_graph_run, knowledge_graph_cleanup);
    }
    return &m;
}

#endif /* KG_CORE_ONLY */
