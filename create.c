#include "create.h"

#include <string.h>
#include <time.h>

static CreateState create_state;

static int create_padded(const char* field, size_t size, int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int create_type_valid(int type) {
    return type >= CREATE_CODE && type <= CREATE_FILE;
}

void create_init(void* state) {
    CreateState* c = (CreateState*)state;
    if (!c) return;
    /* No invented auto-validation: nothing here validates. */
    memset(c, 0, sizeof(CreateState));
    c->last_type = CREATE_NONE;
}

void create_run(void* state) {
    /* Ticking expires and validates nothing. */
    (void)state;
}

void create_cleanup(void* state) {
    create_init(state);
}

int create_new(CreateState* c, const char* name, CreateType type,
               const char* content) {
    if (!c || !name || !name[0] || strlen(name) >= 64 ||
        !create_type_valid((int)type) || !content ||
        strlen(content) >= 256 ||
        (c->auto_validate != 0 && c->auto_validate != 1) ||
        c->creation_count < 0 || c->creation_count >= MAX_CREATIONS ||
        create_get(c, name) != NULL) {
        return -1; /* never truncates into a collision */
    }
    Creation* cr = &c->creations[c->creation_count++];
    memset(cr, 0, sizeof(*cr));
    memcpy(cr->name, name, strlen(name) + 1);
    cr->type = type;
    memcpy(cr->content, content, strlen(content) + 1);
    cr->created_at = time(NULL);
    cr->valid = c->auto_validate;
    c->last_type = type;
    return 0;
}

int create_from_template(CreateState* c, const char* name,
                         const char* tmpl) {
    if (!c || !tmpl || strlen(tmpl) >= sizeof(c->tmpl)) return -1;
    if (create_new(c, name, CREATE_TEXT, tmpl) != 0) return -1;
    memset(c->tmpl, 0, sizeof(c->tmpl));
    memcpy(c->tmpl, tmpl, strlen(tmpl) + 1);
    return 0;
}

char* create_get(CreateState* c, const char* name) {
    if (!c || !name || c->creation_count < 0 ||
        c->creation_count > MAX_CREATIONS) {
        return NULL;
    }
    for (int i = 0; i < c->creation_count; i++) {
        if (strcmp(c->creations[i].name, name) == 0) {
            return c->creations[i].content;
        }
    }
    return NULL;
}

int create_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CreateReportMsg)) {
        return -1;
    }
    CreateReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!create_padded(payload.name, sizeof(payload.name), 0) ||
        !create_type_valid(payload.type) ||
        !create_padded(payload.content, sizeof(payload.content), 1) ||
        payload.created_at < 0 ||
        (payload.valid != 0 && payload.valid != 1) ||
        create_state.creation_count < 0 ||
        create_state.creation_count >= MAX_CREATIONS ||
        create_get(&create_state, payload.name) != NULL) {
        return -1;
    }
    Creation* cr = &create_state.creations[create_state.creation_count++];
    memset(cr, 0, sizeof(*cr));
    memcpy(cr->name, payload.name, sizeof(cr->name));
    cr->type = (CreateType)payload.type;
    memcpy(cr->content, payload.content, sizeof(payload.content));
    cr->created_at = (time_t)payload.created_at;
    cr->valid = payload.valid;
    create_state.last_type = cr->type;
    return 0;
}

CreateState* create_module_state(void) {
    return &create_state;
}

Module* create_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "create", &create_state, create_init,
                      create_run, create_cleanup);
    }
    return &m;
}
