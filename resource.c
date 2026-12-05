#define _POSIX_C_SOURCE 200809L

#include "resource.h"
#include "memory_safety.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _MSC_VER
#define strdup _strdup
#endif

resource* resource_alloc(uint32_t type) {
    resource* r = (resource*)calloc(1, sizeof(resource));
    if (!r) return NULL;
    r->id = 0;
    r->type = type;
    r->score = 0.5f;
    r->created = (uint64_t)time(NULL);
    r->modified = r->created;
    r->prop_cap = 4;
    r->props = (resource_prop*)calloc((size_t)r->prop_cap, sizeof(resource_prop));
    r->link_cap = 4;
    r->links = (resource_link*)calloc((size_t)r->link_cap, sizeof(resource_link));
    return r;
}

void resource_free(resource* r) {
    if (!r) return;
    for (int i = 0; i < r->prop_count; i++) {
        free(r->props[i].value);
    }
    free(r->props);
    free(r->links);
    free(r);
}

int resource_set_prop(resource* r, const char* key, const char* value) {
    if (!r || !key || !value) return -1;
    for (int i = 0; i < r->prop_count; i++) {
        if (strcmp(r->props[i].key, key) == 0) {
            free(r->props[i].value);
            r->props[i].value = strdup(value);
            r->modified = (uint64_t)time(NULL);
            return 0;
        }
    }
    if (r->prop_count >= r->prop_cap) {
        int new_cap = r->prop_cap * 2;
        resource_prop* np = (resource_prop*)realloc(r->props, (size_t)new_cap * sizeof(resource_prop));
        if (!np) return -1;
        r->props = np;
        r->prop_cap = new_cap;
    }
    int idx = r->prop_count++;
    safe_strcpy(r->props[idx].key, key, sizeof(r->props[idx].key));
    r->props[idx].value = strdup(value);
    r->modified = (uint64_t)time(NULL);
    return 0;
}

const char* resource_get_prop(const resource* r, const char* key) {
    if (!r || !key) return NULL;
    for (int i = 0; i < r->prop_count; i++) {
        if (strcmp(r->props[i].key, key) == 0)
            return r->props[i].value;
    }
    return NULL;
}

int resource_add_link(resource* r, uint32_t target_id, uint32_t link_type, float strength) {
    if (!r) return -1;
    for (int i = 0; i < r->link_count; i++) {
        if (r->links[i].target_id == target_id && r->links[i].link_type == link_type) {
            r->links[i].strength = strength;
            r->modified = (uint64_t)time(NULL);
            return 0;
        }
    }
    if (r->link_count >= r->link_cap) {
        int new_cap = r->link_cap * 2;
        resource_link* nl = (resource_link*)realloc(r->links, (size_t)new_cap * sizeof(resource_link));
        if (!nl) return -1;
        r->links = nl;
        r->link_cap = new_cap;
    }
    int idx = r->link_count++;
    r->links[idx].target_id = target_id;
    r->links[idx].link_type = link_type;
    r->links[idx].strength = strength;
    r->modified = (uint64_t)time(NULL);
    return 0;
}

int resource_del_link(resource* r, uint32_t target_id, uint32_t link_type) {
    if (!r) return -1;
    for (int i = 0; i < r->link_count; i++) {
        if (r->links[i].target_id == target_id && r->links[i].link_type == link_type) {
            r->links[i] = r->links[--r->link_count];
            r->modified = (uint64_t)time(NULL);
            return 1;
        }
    }
    return 0;
}
