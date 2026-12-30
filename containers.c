#include "containers.h"
#include "memory_safety.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static ContainersState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int containers_field(const char* field, size_t size,
                            int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int containers_count_valid(const ContainersState* cs) {
    return cs->count >= 0 && cs->count <= MAX_CONTAINERS;
}

static int containers_find(const ContainersState* cs, const char* name) {
    for (int i = 0; i < cs->count; i++) {
        if (strcmp(cs->containers[i].name, name) == 0) return i;
    }
    return -1;
}

void containers_init(void* state_) {
    ContainersState* cs = (ContainersState*)state_;
    if (!cs) return;
    if (containers_count_valid(cs)) {
        for (int i = 0; i < cs->count; i++) {
            free(cs->containers[i].data);
        }
    }
    memset(cs, 0, sizeof(*cs));
    cs->active_index = -1;
}

void containers_run(void* state_) {
    /* Ticking creates, selects, and prints nothing. */
    (void)state_;
}

void containers_cleanup(void* state_) {
    containers_init(state_);
}

int containers_add(ContainersState* cs, const char* name,
                   size_t element_size, size_t initial_capacity) {
    if (!cs || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(cs->containers[0].name) ||
        !containers_count_valid(cs) ||
        cs->count >= MAX_CONTAINERS || element_size == 0 ||
        (element_size != 0 &&
         initial_capacity > SIZE_MAX / element_size) ||
        containers_find(cs, name) >= 0) {
        return -1;
    }
    void* data = NULL;
    if (initial_capacity > 0) {
        data = calloc(initial_capacity, element_size);
        if (!data) return -1;
    }
    Container* c = &cs->containers[cs->count];
    memset(c, 0, sizeof(*c));
    safe_strcpy(c->name, name, sizeof(c->name));
    c->data = data;
    c->capacity = initial_capacity;
    c->count = 0;
    c->element_size = element_size;
    c->is_dynamic = 1;
    cs->active_index = cs->count;
    cs->count++;
    return 0;
}

Container* containers_get(ContainersState* cs, const char* name) {
    if (!cs || !name || !containers_count_valid(cs)) return NULL;
    int i = containers_find(cs, name);
    if (i < 0) return NULL;
    cs->active_index = i;
    return &cs->containers[i];
}

Container* containers_get_by_index(ContainersState* cs, int index) {
    if (!cs || !containers_count_valid(cs) ||
        index < 0 || index >= cs->count) {
        return NULL;
    }
    cs->active_index = index;
    return &cs->containers[index];
}

int containers_remove(ContainersState* cs, const char* name) {
    if (!cs || !name || !containers_count_valid(cs)) return -1;
    int i = containers_find(cs, name);
    if (i < 0) return -1;
    int was_active = cs->active_index == i;
    int active_was_last = cs->active_index == cs->count - 1;
    free(cs->containers[i].data);
    cs->count--;
    if (i != cs->count) {
        cs->containers[i] = cs->containers[cs->count];
    }
    /* Keep the selection on the same container: the last
     * entry moved into slot i; a removed selection is
     * cleared instead of pointing at the moved entry. */
    if (was_active) {
        cs->active_index = -1;
    } else if (active_was_last && i != cs->count) {
        cs->active_index = i;
    } else if (cs->active_index < -1 ||
               cs->active_index >= cs->count) {
        cs->active_index = -1;
    }
    memset(&cs->containers[cs->count], 0, sizeof(Container));
    return 0;
}

int containers_count(ContainersState* cs) {
    return cs ? cs->count : -1;
}

int containers_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ContainersReportMsg)) {
        return -1;
    }
    ContainersReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!containers_field(payload.name, sizeof(payload.name), 0) ||
        payload.capacity < 0 || payload.count < 0 ||
        payload.count > payload.capacity ||
        payload.element_size <= 0 ||
        (payload.is_dynamic != 0 && payload.is_dynamic != 1) ||
        (uint64_t)payload.capacity > (uint64_t)SIZE_MAX ||
        (uint64_t)payload.element_size > (uint64_t)SIZE_MAX ||
        (size_t)payload.capacity >
            SIZE_MAX / (size_t)payload.element_size ||
        !containers_count_valid(&state) ||
        state.count >= MAX_CONTAINERS ||
        containers_find(&state, payload.name) >= 0) {
        return -1;
    }
    Container* c = &state.containers[state.count];
    memset(c, 0, sizeof(*c));
    memcpy(c->name, payload.name, sizeof(c->name));
    c->data = NULL; /* contents unreported */
    c->capacity = (size_t)payload.capacity;
    c->count = (size_t)payload.count;
    c->element_size = (size_t)payload.element_size;
    c->is_dynamic = payload.is_dynamic;
    state.active_index = state.count;
    state.count++;
    return 0;
}

ContainersState* containers_module_state(void) {
    return &state;
}

Module* containers_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "containers", &state, containers_init,
                      containers_run, containers_cleanup);
    }
    return &m;
}
