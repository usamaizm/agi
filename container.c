#include "container.h"
#include "memory_safety.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static ContainerState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int container_field(const char* field, size_t size,
                           int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int container_bytes_fit(size_t capacity, size_t element_size) {
    return element_size == 0 || capacity <= SIZE_MAX / element_size;
}

void container_init(void* state_) {
    ContainerState* cs = (ContainerState*)state_;
    if (!cs) return;
    free(cs->c.data);
    memset(cs, 0, sizeof(*cs));
}

void container_run(void* state_) {
    /* Ticking creates, resizes, and prints nothing. */
    (void)state_;
}

void container_cleanup(void* state_) {
    container_init(state_);
}

int container_create(ContainerState* cs, const char* name,
                     size_t element_size, size_t initial_capacity) {
    if (!cs || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(cs->c.name) || element_size == 0 ||
        !container_bytes_fit(initial_capacity, element_size) ||
        cs->container_count < 0 || cs->container_count >= INT_MAX) {
        return -1;
    }
    void* data = NULL;
    if (initial_capacity > 0) {
        data = calloc(initial_capacity, element_size);
        if (!data) return -1;
    }
    free(cs->c.data);
    memset(&cs->c, 0, sizeof(cs->c));
    safe_strcpy(cs->c.name, name, sizeof(cs->c.name));
    cs->c.data = data;
    cs->c.capacity = initial_capacity;
    cs->c.count = 0;
    cs->c.element_size = element_size;
    cs->c.is_dynamic = 1;
    cs->container_count++;
    return 0;
}

int container_destroy(ContainerState* cs) {
    if (!cs) return -1;
    free(cs->c.data);
    memset(&cs->c, 0, sizeof(cs->c));
    return 0;
}

void* container_get(ContainerState* cs, size_t index) {
    if (!cs || !cs->c.data || cs->c.element_size == 0 ||
        index >= cs->c.count) {
        return NULL;
    }
    return (char*)cs->c.data + (index * cs->c.element_size);
}

int container_set(ContainerState* cs, size_t index, const void* element) {
    if (!cs || !cs->c.data || !element || cs->c.element_size == 0 ||
        index >= cs->c.count) {
        return -1;
    }
    memcpy((char*)cs->c.data + (index * cs->c.element_size),
           element, cs->c.element_size);
    return 0;
}

int container_push(ContainerState* cs, const void* element) {
    if (!cs || !element || cs->c.element_size == 0 ||
        cs->c.count > cs->c.capacity) {
        return -1;
    }
    /* A reported descriptor's contents are unreported:
     * appending past them would fabricate the earlier
     * elements. An empty reported container may allocate. */
    if (!cs->c.data && cs->c.count > 0) return -1;
    if (cs->c.count >= cs->c.capacity) {
        if (cs->resize_count < 0 || cs->resize_count >= INT_MAX ||
            cs->c.capacity > SIZE_MAX / 2) {
            return -1;
        }
        size_t new_cap = cs->c.capacity == 0 ? 4 : cs->c.capacity * 2;
        if (!container_bytes_fit(new_cap, cs->c.element_size)) return -1;
        void* new_data = realloc(cs->c.data,
                                 new_cap * cs->c.element_size);
        if (!new_data) return -1;
        cs->c.data = new_data;
        cs->c.capacity = new_cap;
        cs->resize_count++;
    } else if (!cs->c.data) {
        void* new_data = calloc(cs->c.capacity, cs->c.element_size);
        if (!new_data) return -1;
        cs->c.data = new_data;
    }
    memcpy((char*)cs->c.data + (cs->c.count * cs->c.element_size),
           element, cs->c.element_size);
    cs->c.count++;
    return 0;
}

int container_pop(ContainerState* cs, void* out) {
    if (!cs || !cs->c.data || cs->c.element_size == 0 ||
        cs->c.count == 0 || !out) {
        return -1;
    }
    cs->c.count--;
    memcpy(out, (char*)cs->c.data + (cs->c.count * cs->c.element_size),
           cs->c.element_size);
    return 0;
}

int container_resize(ContainerState* cs, size_t new_capacity) {
    if (!cs || new_capacity == 0 || cs->c.element_size == 0 ||
        cs->resize_count < 0 || cs->resize_count >= INT_MAX ||
        !container_bytes_fit(new_capacity, cs->c.element_size)) {
        return -1;
    }
    /* Resizing a reported descriptor would invent its
     * unreported contents; an empty one may allocate. */
    if (!cs->c.data && cs->c.count > 0) return -1;
    void* new_data = realloc(cs->c.data,
                             new_capacity * cs->c.element_size);
    if (!new_data) return -1;
    cs->c.data = new_data;
    cs->c.capacity = new_capacity;
    if (cs->c.count > new_capacity) cs->c.count = new_capacity;
    cs->resize_count++;
    return 0;
}

size_t container_count(ContainerState* cs) {
    return cs ? cs->c.count : SIZE_MAX;
}

const char* container_name(ContainerState* cs) {
    return cs ? cs->c.name : NULL;
}

int container_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ContainerReportMsg)) {
        return -1;
    }
    ContainerReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!container_field(payload.name, sizeof(payload.name), 1) ||
        payload.capacity < 0 || payload.count < 0 ||
        payload.count > payload.capacity ||
        payload.element_size < 0 ||
        (payload.is_dynamic != 0 && payload.is_dynamic != 1) ||
        payload.container_count < 0 || payload.resize_count < 0 ||
        (uint64_t)payload.capacity > (uint64_t)SIZE_MAX ||
        (uint64_t)payload.element_size > (uint64_t)SIZE_MAX ||
        !container_bytes_fit((size_t)payload.capacity,
                             (size_t)payload.element_size)) {
        return -1;
    }
    if (payload.name[0] == '\0') {
        if (payload.capacity != 0 || payload.count != 0 ||
            payload.element_size != 0 || payload.is_dynamic != 0) {
            return -1;
        }
    } else if (payload.element_size == 0 ||
               payload.container_count == 0) {
        return -1;
    }
    free(state.c.data);
    memset(&state.c, 0, sizeof(state.c));
    memcpy(state.c.name, payload.name, sizeof(state.c.name));
    state.c.data = NULL; /* contents unreported */
    state.c.capacity = (size_t)payload.capacity;
    state.c.count = (size_t)payload.count;
    state.c.element_size = (size_t)payload.element_size;
    state.c.is_dynamic = payload.is_dynamic;
    state.container_count = payload.container_count;
    state.resize_count = payload.resize_count;
    return 0;
}

ContainerState* container_module_state(void) {
    return &state;
}

Module* container_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "container", &state, container_init,
                      container_run, container_cleanup);
    }
    return &m;
}
