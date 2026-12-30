#include "learn.h"
#include "protocols.h"
#include "memory_safety.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static LearnState learn_state = {0};

void learn_init(void* state) {
    LearnState* l = (LearnState*)state;
    if (!l) return;
    memset(l, 0, sizeof(*l));
    l->learned_count = 0;
    l->teacher_count = 0;
    l->learning_rate = 0.5f;
    l->retention_rate = 0.95f;
    l->last_learn = time(NULL);
    printf("[Learn] Module initialized\n");
}

void learn_run(void* state) {
    LearnState* l = (LearnState*)state;
    if (!l || l->learned_count < 0 || l->learned_count > MAX_LEARNED ||
        !isfinite(l->retention_rate) || l->retention_rate < 0.0f ||
        l->retention_rate > 1.0f) return;

    for (int i = 0; i < l->learned_count; i++) {
        l->learned[i].strength *= l->retention_rate;
    }
    l->last_learn = time(NULL);
}

void learn_cleanup(void* state) {
    LearnState* l = (LearnState*)state;
    if (l) {
        printf("[Learn] Learned: %d, Teachers: %d\n", l->learned_count, l->teacher_count);
    }
}

int learn_add(LearnState* l, const char* concept, float strength) {
    if (!l || !concept || !concept[0] ||
        strlen(concept) >= sizeof(l->learned[0].concept) ||
        !isfinite(strength) || strength < 0.0f || strength > 1.0f ||
        l->learned_count < 0 || l->learned_count >= MAX_LEARNED) return -1;
    /* A duplicate concept would shadow the first entry (recall
     * finds the first match); reject instead of appending a
     * second, unreachable record with a different strength. */
    for (int i = 0; i < l->learned_count; i++) {
        if (strcmp(l->learned[i].concept, concept) == 0) return -1;
    }

    LearnedItem* item = &l->learned[l->learned_count++];
    memset(item, 0, sizeof(*item));
    safe_strcpy(item->concept, concept, sizeof(item->concept));
    item->strength = strength;
    item->learned_at = time(NULL);
    item->times_recalled = 0;

    return 0;
}

int learn_recall(LearnState* l, const char* concept) {
    if (!l || !concept || !concept[0] || l->learned_count < 0 ||
        l->learned_count > MAX_LEARNED) return -1;

    for (int i = 0; i < l->learned_count; i++) {
        if (strcmp(l->learned[i].concept, concept) == 0) {
            if (l->learned[i].times_recalled < INT_MAX)
                l->learned[i].times_recalled++;
            return i;
        }
    }
    return -1;
}

int learn_add_teacher(LearnState* l, const char* name, float trust) {
    if (!l || !name || !name[0] ||
        strlen(name) >= sizeof(l->teachers[0].teacher) ||
        !isfinite(trust) || trust < 0.0f || trust > 1.0f ||
        l->teacher_count < 0 || l->teacher_count >= MAX_TEACHERS) return -1;
    for (int i = 0; i < l->teacher_count; i++) {
        if (strcmp(l->teachers[i].teacher, name) == 0) return -1;
    }

    Teacher* t = &l->teachers[l->teacher_count++];
    memset(t, 0, sizeof(*t));
    safe_strcpy(t->teacher, name, sizeof(t->teacher));
    t->trust = trust;
    t->last_lesson = time(NULL);

    return 0;
}

int learn_from_teacher(LearnState* l, const char* teacher, const char* concept) {
    if (!l || !teacher || !concept || !teacher[0] || !concept[0] ||
        l->teacher_count < 0 || l->teacher_count > MAX_TEACHERS) return -1;

    for (int i = 0; i < l->teacher_count; i++) {
        if (strcmp(l->teachers[i].teacher, teacher) == 0) {
            float strength = l->teachers[i].trust * l->learning_rate;
            return learn_add(l, concept, strength);
        }
    }
    return -1;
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

static void learn_cmd_reply(const Message* msg, const LearnCommandReplyMsg* reply) {
    if (msg->from_port >= 0) {
        int self = port_find(get_port_manager(), "learn");
        proto_respond(self, msg, reply, sizeof(*reply));
    }
}

static int learn_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(LearnCommandMsg)) return -1;
    LearnCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (!cmd_str_valid(cmd.text, sizeof(cmd.text), 1) ||
        !cmd_str_valid(cmd.text2, sizeof(cmd.text2), 1)) return -1;
    LearnState* l = learn_module_state();
    LearnCommandReplyMsg reply;
    memset(&reply, 0, sizeof(reply));
    reply.command = cmd.command;
    int rc = -1;
    switch ((LearnCommand)cmd.command) {
        case LEARN_COMMAND_ADD_CONCEPT:
            if (cmd.text2[0] || !isfinite(cmd.value)) return -1;
            rc = learn_add(l, cmd.text, cmd.value);
            reply.result = rc == 0 ? 1 : 0;
            reply.value = l->learned_count;
            break;
        case LEARN_COMMAND_RECALL: {
            if (cmd.text2[0] || cmd.value != 0.0f) return -1;
            int idx = learn_recall(l, cmd.text);
            reply.result = idx;
            reply.value = idx >= 0 ? l->learned[idx].times_recalled : 0;
            rc = idx >= 0 ? 0 : -1;
            break;
        }
        case LEARN_COMMAND_ADD_TEACHER:
            if (cmd.text[0] || !isfinite(cmd.value)) return -1;
            rc = learn_add_teacher(l, cmd.text2, cmd.value);
            reply.result = rc == 0 ? 1 : 0;
            reply.value = l->teacher_count;
            break;
        case LEARN_COMMAND_FROM_TEACHER:
            if (cmd.value != 0.0f) return -1;
            rc = learn_from_teacher(l, cmd.text2, cmd.text);
            reply.result = rc == 0 ? 1 : 0;
            reply.value = l->learned_count;
            break;
        default:
            return -1;
    }
    learn_cmd_reply(msg, &reply);
    return rc;
}

int learn_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return learn_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(LearnReportMsg)) {
        return -1;
    }
    LearnReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    const LearnState* l = learn_module_state();
    if (l->learned_count < 0 || l->learned_count > MAX_LEARNED ||
        l->teacher_count < 0 || l->teacher_count > MAX_TEACHERS) {
        return -1;
    }
    int64_t total_recalls = 0;
    for (int i = 0; i < l->learned_count; i++) {
        if (l->learned[i].times_recalled < 0) return -1;
        total_recalls += l->learned[i].times_recalled;
    }
    char last_concept[sizeof(payload.last_concept)] = {0};
    char last_teacher[sizeof(payload.last_teacher)] = {0};
    if (l->learned_count > 0) {
        const char* concept = l->learned[l->learned_count - 1].concept;
        if (strnlen(concept, sizeof(last_concept)) >= sizeof(last_concept))
            return -1;
        safe_strcpy(last_concept, concept, sizeof(last_concept));
    }
    if (l->teacher_count > 0) {
        const char* teacher = l->teachers[l->teacher_count - 1].teacher;
        if (strnlen(teacher, sizeof(last_teacher)) >= sizeof(last_teacher))
            return -1;
        safe_strcpy(last_teacher, teacher, sizeof(last_teacher));
    }
    if (payload.learned_count != (int64_t)l->learned_count ||
        payload.teacher_count != (int64_t)l->teacher_count ||
        payload.total_recalls != total_recalls ||
        payload.learning_rate != l->learning_rate ||
        payload.retention_rate != l->retention_rate ||
        memcmp(payload.last_concept, last_concept,
               sizeof(last_concept)) != 0 ||
        memcmp(payload.last_teacher, last_teacher,
               sizeof(last_teacher)) != 0) {
        return -1;
    }
    return 0;
}

LearnState* learn_module_state(void) {
    return &learn_state;
}

Module* learn_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "learn", &learn_state, learn_init, learn_run, learn_cleanup);
    }
    return &m;
}
