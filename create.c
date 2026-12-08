#include "create.h"
#include "context.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static CreateState create_state;
static Module create_mod;

void create_init(void* state) {
    CreateState* c = (CreateState*)state;
    c->creation_count = 0;
    c->last_type = CREATE_NONE;
    c->tmpl[0] = '\0';
    c->auto_validate = 1;
    printf("[Create] Initialized\n");
}

void create_run(void* state) {
    CreateState* c = (CreateState*)state;
    SystemContext* ctx = agi_context();
    if (!c || !ctx) return;

    for (int i = 0; i < c->creation_count; i++) {
        time_t age = time(NULL) - c->creations[i].created_at;
        if (age > 300 && c->creations[i].valid) {
            c->creations[i].valid = 0;
            emit_action(ctx, 1, 0.3f, 33);
        }
    }

    emit_action(ctx, 1, 0.05f, 33);
}

void create_cleanup(void* state) {
    (void)state;
    printf("[Create] Cleanup done\n");
}

int create_new(CreateState* c, const char* name, CreateType type, const char* content) {
    if (c->creation_count >= MAX_CREATIONS) return -1;
    Creation* cr = &c->creations[c->creation_count++];
    strncpy(cr->name, name, 63);
    cr->name[63] = '\0';
    cr->type = type;
    strncpy(cr->content, content, 255);
    cr->content[255] = '\0';
    cr->created_at = time(NULL);
    cr->valid = c->auto_validate ? 1 : 0;
    c->last_type = type;
    return 0;
}

int create_from_template(CreateState* c, const char* name, const char* tmpl) {
    strncpy(c->tmpl, tmpl, 127);
    c->tmpl[127] = '\0';
    return create_new(c, name, CREATE_TEXT, tmpl);
}

char* create_get(CreateState* c, const char* name) {
    for (int i = 0; i < c->creation_count; i++) {
        if (strcmp(c->creations[i].name, name) == 0) {
            return c->creations[i].content;
        }
    }
    return NULL;
}

CreateState* create_module_state(void) {
    return &create_state;
}

Module* create_module(void) {
    module_create(&create_mod, "create", &create_state, create_init, create_run, create_cleanup);
    return &create_mod;
}