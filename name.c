#include "name.h"
#include <string.h>
#include "context.h"

void name_init(void* state) {
    NameState* n = (NameState*)state;
    n->text[0] = '\0';
    n->length = 0;
    n->hash = 0;
    n->flags = 0;
}

void name_run(void* state) {
    NameState* n = (NameState*)state;
    if (!n) return;
    if (n->length > 0) {
        context_add_reward(0.1f, 0);
    }
}

void name_cleanup(void* state) {
    (void)state;
}

void name_set(NameState* n, const char* text) {
    if (!n || !text) return;
    size_t len = strlen(text);
    if (len >= sizeof(n->text)) len = sizeof(n->text) - 1;
    memcpy(n->text, text, len);
    n->text[len] = '\0';
    n->length = (int)len;
    int h = 0;
    for (size_t i = 0; i < len; i++) {
        h = h * 31 + (unsigned char)n->text[i];
    }
    n->hash = h;
}

void name_get(NameState* n, char* out, int max) {
    if (!n || !out || max <= 0) return;
    int len = n->length < max - 1 ? n->length : max - 1;
    memcpy(out, n->text, len);
    out[len] = '\0';
}

int name_compare(NameState* a, NameState* b) {
    if (!a && !b) return 0;
    if (!a || !b) return -1;
    if (a->length != b->length) return a->length - b->length;
    return strcmp(a->text, b->text);
}

int name_hash(NameState* n) {
    return n ? n->hash : 0;
}

static NameState name_state = {0};

NameState* name_module_state(void) {
    return &name_state;
}

Module* name_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "name", &name_state, name_init, name_run, name_cleanup);
    }
    return &m;
}
