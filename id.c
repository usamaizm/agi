/*
 * id.c — sequential id issuance and a producer-reported prefix.
 * Exhaustion is explicit; ids never wrap or repeat.
 */
#include "id.h"
#include "memory_safety.h"
#include <string.h>

static IdState id_state = {0};

void id_init(void* state) {
    IdState* is = (IdState*)state;
    if (!is) return;
    memset(is, 0, sizeof(IdState));
    is->next_id = 1;
}

void id_run(void* state) {
    (void)state;
}

void id_cleanup(void* state) {
    (void)state;
}

int id_next(IdState* is) {
    if (!is || is->next_id < 1 || is->next_id > MAX_ID) return -1;
    int id = is->next_id;
    /* 0 marks exhaustion after MAX_ID instead of overflowing. */
    is->next_id = id == MAX_ID ? 0 : id + 1;
    is->last_issued = id;
    is->issued_count++;
    return id;
}

int id_peek(IdState* is) {
    if (!is || is->next_id < 1 || is->next_id > MAX_ID) return -1;
    return is->next_id;
}

void id_reset(IdState* is) {
    if (!is) return;
    is->next_id = 1;
    is->last_issued = 0;
    is->issued_count = 0;
}

void id_set_prefix(IdState* is, const char* prefix) {
    if (!is || !prefix || !prefix[0] ||
        strlen(prefix) >= sizeof(is->prefix)) {
        return;
    }
    memset(is->prefix, 0, sizeof(is->prefix));
    safe_strcpy(is->prefix, prefix, sizeof(is->prefix));
}

/* Zero-padded fixed field: nonempty, NUL-terminated, all padding
 * after the terminator is zero. */
static int id_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int id_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(IdCmdMsg)) return -1;
    IdCmdMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != ID_CMD_MAGIC) return -1;
    int prefix_empty = cmd.prefix[0] == '\0';
    if (cmd.op == ID_CMD_SET_PREFIX) {
        if (cmd.expected != 0 ||
            !id_padded_field(cmd.prefix, sizeof(cmd.prefix)))
            return -1;
        id_set_prefix(&id_state, cmd.prefix);
        return strcmp(id_state.prefix, cmd.prefix) == 0 ? 0 : -1;
    }
    if (!prefix_empty) return -1;
    for (size_t i = 0; i < sizeof(cmd.prefix); i++)
        if (cmd.prefix[i] != '\0') return -1;
    if (cmd.op == ID_CMD_PEEK) {
        if (cmd.expected < 1) return -1;
        return id_peek(&id_state) == cmd.expected ? 0 : -1;
    }
    if (cmd.op != ID_CMD_ISSUE || cmd.expected != 0) return -1;
    return id_next(&id_state) > 0 ? 0 : -1;
}

int id_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST)
        return id_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IdPrefixMsg)) {
        return -1;
    }
    IdPrefixMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!id_padded_field(payload.prefix, sizeof(payload.prefix))) {
        return -1;
    }
    id_set_prefix(&id_state, payload.prefix);
    return strcmp(id_state.prefix, payload.prefix) == 0 ? 0 : -1;
}

IdState* id_module_state(void) {
    return &id_state;
}

Module* id_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "id", &id_state, id_init, id_run, id_cleanup);
    }
    return &m;
}
