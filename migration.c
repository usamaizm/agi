#include "migration.h"
#include "protocols.h"
#include "knowledge.h"
#include "memory.h"
#include "memory_safety.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

/* Longest line the audits accept: a KG v2 assertion line is at most
 * ~1500 bytes (18 columns, the longest fields escaped); anything
 * longer is malformed, not truncated. */
#define MIGRATION_MAX_LINE 4096

static MigrationState state = {0};

void migration_init(void* state_ptr) {
    MigrationState* migration = (MigrationState*)state_ptr;
    if (!migration) return;
    memset(migration, 0, sizeof(*migration));
}

void migration_run(void* state_ptr) {
    /* Migration is explicit, never periodic: the `migrate` REPL
     * command (and the audits) run on demand. The run callback is a
     * no-op so the module satisfies the registry contract without
     * doing background work. */
    (void)state_ptr;
}

void migration_cleanup(void* state_ptr) {
    migration_init(state_ptr);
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

static void migration_cmd_reply(const Message* msg, const MigrationCommandReplyMsg* reply) {
    if (msg->from_port >= 0) {
        int self = port_find(get_port_manager(), "migration");
        proto_respond(self, msg, reply, sizeof(*reply));
    }
}

static int migration_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(MigrationCommandMsg))
        return -1;
    MigrationCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (!cmd_str_valid(cmd.subject, sizeof(cmd.subject), 0) ||
        !cmd_str_valid(cmd.predicate, sizeof(cmd.predicate), 0) ||
        !cmd_str_valid(cmd.object, sizeof(cmd.object), 0)) return -1;
    Assertion assertion;
    if (migration_kg_triple_to_assertion(cmd.subject, cmd.predicate,
                                         cmd.object, &assertion) != 0)
        return -1;
    /* Legacy imports enter PROPOSED only, whatever the payload says. */
    assertion.status = ASSERT_PROPOSED;
    MigrationCommandReplyMsg reply;
    memset(&reply, 0, sizeof(reply));
    reply.command = cmd.command;
    reply.result = (int)assertion.status;
    reply.value = -1;
    if (cmd.command == MIGRATION_COMMAND_AUDIT_TRIPLE) {
        migration_cmd_reply(msg, &reply);
        return 0;
    }
    if (cmd.command != MIGRATION_COMMAND_IMPORT_TRIPLE) return -1;
    Assertion found[1];
    int existing = kg_assert_query_all(cmd.subject, cmd.predicate,
                                       cmd.object, -1, found, 1);
    if (existing < 0) return -1;
    state.last_import.total = 1;
    state.last_import.imported = 0;
    state.last_import.skipped = 0;
    state.last_import.malformed = 0;
    state.import_runs++;
    if (existing == 1) { /* duplicate: skipped, never re-imported */
        state.last_import.skipped = 1;
        reply.result = 0;
        reply.value = (int64_t)found[0].id;
        migration_cmd_reply(msg, &reply);
        return 0;
    }
    int64_t id = kg_assert_add(&assertion);
    if (id <= 0) return -1;
    state.last_import.imported = 1;
    Assertion stored;
    if (kg_assert_get((uint64_t)id, &stored) != 0) return -1;
    reply.result = (int)stored.status;
    reply.value = id;
    migration_cmd_reply(msg, &reply);
    return 0;
}

int migration_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return migration_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MigrationReportMsg)) {
        return -1;
    }
    MigrationReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.imported < 0 || payload.skipped < 0 ||
        payload.malformed < 0 || payload.total < 0 ||
        payload.import_runs < 0 ||
        (int64_t)payload.imported + payload.skipped +
                payload.malformed !=
            (int64_t)payload.total ||
        payload.imported != state.last_import.imported ||
        payload.skipped != state.last_import.skipped ||
        payload.malformed != state.last_import.malformed ||
        payload.total != state.last_import.total ||
        payload.import_runs != state.import_runs) {
        return -1;
    }
    return 0;
}

MigrationState* migration_module_state(void) {
    return &state;
}

Module* migration_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "migration", &state, migration_init,
                      migration_run, migration_cleanup);
    }
    return &m;
}

int migration_kg_triple_to_assertion(const char* subject, const char* predicate,
                                     const char* object, Assertion* out) {
    if (!subject || !predicate || !object || !out) return -1;
    memset(out, 0, sizeof(*out));
    /* Semantics identical to the KG loader's inline v1 upgrade
     * (knowledge_graph.c legacy_triple_to_assertion), including
     * accepting empty fields — the loader does. Only the length caps
     * reject. */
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
     * including v1-triple upgrades. */
    out->status = ASSERT_PROPOSED;
    out->supersedes_id = -1;
    out->retracts_id = -1;
    time_t now = time(NULL);
    out->created_at = now;
    out->updated_at = now;
    return 0;
}

/* Split a legacy "condition = result" fact into trimmed sides:
 * knowledge_split_rule (knowledge.h) is the shared helper. */

/* True when an identical non-retracted taught assertion already
 * exists, so an import (or a teach mirror) must not add a duplicate. */
static int migration_taught_exists(const char* condition, const char* result) {
    Assertion found[4];
    return kg_assert_query_all(condition, "taught", result, -1, found, 4) > 0;
}

static int migration_taught_assertion(const char* condition, const char* result,
                                      Assertion* out) {
    if (!condition || !result || !out) return -1;
    memset(out, 0, sizeof(*out));
    if (condition[0] == '\0' || result[0] == '\0' ||
        strlen(condition) >= sizeof(out->subject) ||
        strlen(result) >= sizeof(out->object)) return -1;
    safe_strcpy(out->subject, condition, sizeof(out->subject));
    safe_strcpy(out->predicate, "taught", sizeof(out->predicate));
    safe_strcpy(out->object, result, sizeof(out->object));
    out->category = ASSERT_TESTIMONIAL;
    out->source_type = SRC_USER_TEACH;
    safe_strcpy(out->source_id, "teach", sizeof(out->source_id));
    safe_strcpy(out->method, "teach", sizeof(out->method));
    out->episode_id = -1;
    out->confidence = 0.5f;
    out->status = ASSERT_PROPOSED;
    out->supersedes_id = -1;
    out->retracts_id = -1;
    time_t now = time(NULL);
    out->created_at = now;
    out->updated_at = now;
    return 0;
}

int migration_import_knowledge_facts(const char* path, MigrationReport* report) {
    if (!path || !report) return -1;
    memset(report, 0, sizeof(*report));
    KnowledgeState candidate;
    memset(&candidate, 0, sizeof(candidate));
    if (knowledge_load_file(path, &candidate) != 0) return -1;

    for (int i = 0; i < candidate.fact_count; ++i) {
        char condition[128] = {0};
        char result[128] = {0};
        ++report->total;
        if (!knowledge_split_rule(candidate.facts[i], condition, sizeof(condition),
                                  result, sizeof(result))) {
            /* Plain fact, not a rule: preserved in knowledge.dat,
             * not imported. */
            ++report->skipped;
            continue;
        }
        Assertion in;
        if (migration_taught_assertion(condition, result, &in) != 0) {
            /* Rule over the assertion field caps: the legacy fact
             * stays in knowledge.dat, the canonical store cannot
             * hold it. */
            ++report->skipped;
            continue;
        }
        if (migration_taught_exists(condition, result)) {
            ++report->skipped;
            continue;
        }
        if (kg_assert_add(&in) < 0) {
            ++report->malformed;
            continue;
        }
        ++report->imported;
    }
    state.last_import = *report;
    ++state.import_runs;
    return 0;
}

/* Read one line with fgets; strip the trailing newline. Returns 1 for
 * a complete line, 0 at EOF with nothing read, -1 for an overlong line
 * (the rest of the line is consumed so the next call stays in sync). */
static int migration_read_line(FILE* file, char* buffer, size_t buffer_size) {
    if (!fgets(buffer, (int)buffer_size, file)) return 0;
    size_t length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
        return 1;
    }
    if (feof(file)) return 1;
    int ch;
    while ((ch = fgetc(file)) != '\n' && ch != EOF) { }
    return -1;
}

static int migration_is_all_digits(const char* s) {
    if (!s || *s == '\0') return 0;
    for (const char* p = s; *p; ++p) {
        if (!isdigit((unsigned char)*p)) return 0;
    }
    return 1;
}

int migration_audit_kg_v1_file(const char* path, MigrationReport* report) {
    if (!path || !report) return -1;
    memset(report, 0, sizeof(*report));
    FILE* file = fopen(path, "r");
    if (!file) return -1;

    char line[MIGRATION_MAX_LINE];
    int format = 1; /* 1 = v1 triples, 2 = v2 assertions */
    int in_disputes = 0;
    int first_line = 1;
    int read_status = 0;
    while ((read_status = migration_read_line(file, line, sizeof(line))) != 0) {
        if (read_status < 0) {
            ++report->total;
            ++report->malformed;
            continue;
        }
        if (first_line) {
            first_line = 0;
            if (strcmp(line, "# AGI-KG 2") == 0) {
                format = 2;
                continue;
            }
            if (strcmp(line, "# AGI-KG 1") == 0) {
                format = 1;
                continue;
            }
            /* No header: a v1 file. Fall through and audit the line. */
        }
        if (strcmp(line, "# DISPUTES") == 0) {
            in_disputes = 1;
            continue;
        }
        ++report->total;
        if (in_disputes) {
            ++report->skipped;
            continue;
        }
        if (line[0] == '\0') {
            ++report->malformed;
            continue;
        }
        if (format == 1) {
            char* first_tab = strchr(line, '\t');
            char* second_tab = first_tab ? strchr(first_tab + 1, '\t') : NULL;
            if (!first_tab || !second_tab || strchr(second_tab + 1, '\t')) {
                ++report->malformed;
                continue;
            }
            *first_tab = '\0';
            *second_tab = '\0';
            Assertion a;
            if (migration_kg_triple_to_assertion(line, first_tab + 1,
                                                 second_tab + 1, &a) != 0) {
                ++report->malformed;
                continue;
            }
            ++report->imported;
        } else {
            /* v2 structural check only: 17 tabs, numeric id, and
             * non-empty subject/predicate/object. Full v2 semantics
             * belong to the KG loader. */
            int tabs = 0;
            for (char* p = line; *p; ++p) {
                if (*p == '\t') ++tabs;
            }
            char* first_tab = strchr(line, '\t');
            if (tabs != 17 || !first_tab) {
                ++report->malformed;
                continue;
            }
            *first_tab = '\0';
            if (!migration_is_all_digits(line)) {
                ++report->malformed;
                continue;
            }
            /* An empty field means two adjacent tabs: compare the
             * pointers, not the first char (the field is not
             * NUL-terminated until its closing tab is replaced). */
            char* subject = first_tab + 1;
            char* second_tab = strchr(subject, '\t');
            if (!second_tab || second_tab == subject) {
                ++report->malformed;
                continue;
            }
            char* predicate = second_tab + 1;
            char* third_tab = strchr(predicate, '\t');
            if (!third_tab || third_tab == predicate) {
                ++report->malformed;
                continue;
            }
            char* object = third_tab + 1;
            char* fourth_tab = strchr(object, '\t');
            if (!fourth_tab || fourth_tab == object) {
                ++report->malformed;
                continue;
            }
            ++report->imported;
        }
    }
    fclose(file);
    return 0;
}

int migration_audit_memory_v1_file(const char* path, MigrationReport* report) {
    if (!path || !report) return -1;
    memset(report, 0, sizeof(*report));
    FILE* file = fopen(path, "r");
    if (!file) return -1;

    char line[MIGRATION_MAX_LINE];
    if (migration_read_line(file, line, sizeof(line)) <= 0 ||
        (strcmp(line, "AGI_MEMORY 1") != 0 && strcmp(line, "AGI_MEMORY 2") != 0)) {
        fclose(file);
        return -1;
    }
    int version = line[11] - '0';
    /* Header, current_time, declared item count. */
    if (migration_read_line(file, line, sizeof(line)) <= 0) {
        fclose(file);
        return -1;
    }
    unsigned long long current_time = 0;
    if (sscanf(line, "%llu", &current_time) != 1 ||
        current_time > UINT32_MAX) {
        fclose(file);
        return -1;
    }
    if (migration_read_line(file, line, sizeof(line)) <= 0) {
        fclose(file);
        return -1;
    }
    int declared = -1;
    if (sscanf(line, "%d", &declared) != 1 || declared < 0 ||
        declared > MAX_MEMORIES) {
        fclose(file);
        return -1;
    }
    report->total = declared;
    for (int i = 0; i < declared; ++i) {
        int meta_status = migration_read_line(file, line, sizeof(line));
        if (meta_status == 0) {
            /* Truncated file: this record and every remaining
             * declared record are unreadable. */
            report->malformed += (declared - i);
            break;
        }
        if (meta_status < 0) {
            /* Overlong meta line: its content line still follows,
             * so consume it to stay aligned. */
            (void)migration_read_line(file, line, sizeof(line));
            ++report->malformed;
            continue;
        }
        int type = -1;
        float importance = 0.0f;
        unsigned long long timestamp = 0;
        int access_count = 0;
        size_t length = 0;
        long long wall_time = 0;
        long long source_assertion_id = 0;
        int consumed = 0;
        int fields = 0;
        if (version == 1) {
            fields = sscanf(line, "%d %f %llu %d %zu %n",
                            &type, &importance, &timestamp, &access_count,
                            &length, &consumed);
            if (fields != 5) {
                /* A malformed meta line still has its content line
                 * after it; consume it so later records stay aligned. */
                (void)migration_read_line(file, line, sizeof(line));
                ++report->malformed;
                continue;
            }
        } else {
            fields = sscanf(line, "%d %f %llu %d %zu %lld %lld %n",
                            &type, &importance, &timestamp, &access_count,
                            &length, &wall_time, &source_assertion_id,
                            &consumed);
            if (fields != 7 || wall_time < 0 || source_assertion_id < -1) {
                (void)migration_read_line(file, line, sizeof(line));
                ++report->malformed;
                continue;
            }
        }
        /* Nothing but whitespace may follow the last field. */
        int trailing_ok = 1;
        for (char* p = line + consumed; *p; ++p) {
            if (!isspace((unsigned char)*p)) {
                trailing_ok = 0;
                break;
            }
        }
        if (!trailing_ok) {
            /* Trailing junk after the meta line: the content line
             * still follows; consume it to stay aligned. */
            (void)migration_read_line(file, line, sizeof(line));
            ++report->malformed;
            continue;
        }
        if ((type != MEMORY_STM && type != MEMORY_LTM) ||
            !isfinite(importance) || importance < 0.0f || importance > 1.0f ||
            timestamp > UINT32_MAX || access_count < 0 ||
            length >= MAX_MEMORY_SIZE) {
            /* Bad field values: the content line still follows;
             * consume it to stay aligned. */
            (void)migration_read_line(file, line, sizeof(line));
            ++report->malformed;
            continue;
        }
        int content_status = migration_read_line(file, line, sizeof(line));
        if (content_status == 0) {
            /* Truncated file: this record and every remaining
             * declared record are unreadable. */
            report->malformed += (declared - i);
            break;
        }
        if (content_status < 0 || strlen(line) != length) {
            ++report->malformed;
            continue;
        }
        ++report->imported;
    }
    /* Trailing non-blank lines after the declared items are malformed,
     * like the loader's trailing-content check. */
    int trailing_status = 0;
    while ((trailing_status = migration_read_line(file, line, sizeof(line))) != 0) {
        if (trailing_status < 0) {
            ++report->malformed;
            continue;
        }
        int blank = 1;
        for (char* p = line; *p; ++p) {
            if (!isspace((unsigned char)*p)) {
                blank = 0;
                break;
            }
        }
        if (!blank) ++report->malformed;
    }
    fclose(file);
    return 0;
}
