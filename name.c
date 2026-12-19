/*
 * name.c — one recorded name, exact. Over-long names reject
 * instead of truncating into a different name.
 */
#include "name.h"
#include <string.h>

static NameState name_state = {0};

void name_init(void* state) {
    NameState* n = (NameState*)state;
    if (!n) return;
    memset(n, 0, sizeof(NameState));
}

void name_run(void* state) {
    (void)state;
}

void name_cleanup(void* state) {
    (void)state;
}

void name_set(NameState* n, const char* text) {
    if (!n || !text || !text[0] ||
        strlen(text) >= sizeof(n->text)) {
        return;
    }
    size_t len = strlen(text);
    memset(n->text, 0, sizeof(n->text));
    memcpy(n->text, text, len);
    n->length = (int)len;
    int h = 0;
    for (size_t i = 0; i < len; i++) {
        h = h * 31 + (unsigned char)n->text[i];
    }
    n->hash = h;
}

void name_get(NameState* n, char* out, int max) {
    if (!n || !out || max <= 0) return;
    int len = n->length;
    if (len < 0) len = 0;
    if (len > max - 1) len = max - 1;
    memcpy(out, n->text, (size_t)len);
    out[len] = '\0';
}

int name_compare(NameState* a, NameState* b) {
    if (!a && !b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    if (a->length != b->length) return a->length - b->length;
    return strcmp(a->text, b->text);
}

int name_hash(NameState* n) {
    return n ? n->hash : 0;
}

static int name_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int name_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NameMsg)) {
        return -1;
    }
    NameMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.flags < 0 ||
        !name_padded_field(payload.text, sizeof(payload.text))) {
        return -1;
    }
    name_set(&name_state, payload.text);
    if (strcmp(name_state.text, payload.text) != 0) return -1;
    name_state.flags = payload.flags;
    return 0;
}

NameState* name_module_state(void) {
    return &name_state;
}

Module* name_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "name", &name_state, name_init, name_run,
                      name_cleanup);
    }
    return &m;
}
