#define _POSIX_C_SOURCE 200809L

#include "resource.h"

#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _MSC_VER
#define strdup _strdup
#endif

static int resource_props_valid(const resource* r) {
    return r && r->prop_count >= 0 && r->prop_cap >= 0 &&
           r->prop_count <= r->prop_cap &&
           (r->prop_cap == 0 ? r->props == NULL : r->props != NULL);
}

static int resource_links_valid(const resource* r) {
    return r && r->link_count >= 0 && r->link_cap >= 0 &&
           r->link_count <= r->link_cap &&
           (r->link_cap == 0 ? r->links == NULL : r->links != NULL);
}

static int resource_grow_props(resource* r) {
    if (!resource_props_valid(r)) return -1;
    int new_cap;
    if (r->prop_cap == 0) {
        new_cap = 4;
    } else {
        if (r->prop_cap > INT_MAX / 2) return -1;
        new_cap = r->prop_cap * 2;
    }
    if ((size_t)new_cap > SIZE_MAX / sizeof(*r->props)) return -1;

    resource_prop* props = (resource_prop*)realloc(
        r->props, (size_t)new_cap * sizeof(*r->props));
    if (!props) return -1;
    memset(props + r->prop_cap, 0,
           (size_t)(new_cap - r->prop_cap) * sizeof(*props));
    r->props = props;
    r->prop_cap = new_cap;
    return 0;
}

static int resource_grow_links(resource* r) {
    if (!resource_links_valid(r)) return -1;
    int new_cap;
    if (r->link_cap == 0) {
        new_cap = 4;
    } else {
        if (r->link_cap > INT_MAX / 2) return -1;
        new_cap = r->link_cap * 2;
    }
    if ((size_t)new_cap > SIZE_MAX / sizeof(*r->links)) return -1;

    resource_link* links = (resource_link*)realloc(
        r->links, (size_t)new_cap * sizeof(*r->links));
    if (!links) return -1;
    memset(links + r->link_cap, 0,
           (size_t)(new_cap - r->link_cap) * sizeof(*links));
    r->links = links;
    r->link_cap = new_cap;
    return 0;
}

resource* resource_alloc(uint32_t type) {
    resource* r = (resource*)calloc(1, sizeof(resource));
    if (!r) return NULL;
    r->type = type;
    r->score = 0.5f;
    r->created = (uint64_t)time(NULL);
    r->modified = r->created;
    r->prop_cap = 4;
    r->props = (resource_prop*)calloc((size_t)r->prop_cap,
                                      sizeof(*r->props));
    r->link_cap = 4;
    r->links = (resource_link*)calloc((size_t)r->link_cap,
                                      sizeof(*r->links));
    if (!r->props || !r->links) {
        resource_free(r);
        return NULL;
    }
    return r;
}

void resource_free(resource* r) {
    if (!r) return;
    if (r->props && r->prop_count >= 0 &&
        r->prop_count <= r->prop_cap) {
        for (int i = 0; i < r->prop_count; i++)
            free(r->props[i].value);
    }
    free(r->props);
    free(r->links);
    free(r);
}

int resource_set_prop(resource* r, const char* key, const char* value) {
    if (!resource_props_valid(r) || !key || !key[0] || !value)
        return -1;
    size_t key_len = strlen(key);
    if (key_len >= sizeof(r->props[0].key)) return -1;

    char* new_value = strdup(value);
    if (!new_value) return -1;

    for (int i = 0; i < r->prop_count; i++) {
        if (strncmp(r->props[i].key, key, sizeof(r->props[i].key)) == 0) {
            free(r->props[i].value);
            r->props[i].value = new_value;
            r->modified = (uint64_t)time(NULL);
            return 0;
        }
    }

    if (r->prop_count == r->prop_cap && resource_grow_props(r) != 0) {
        free(new_value);
        return -1;
    }

    int idx = r->prop_count;
    memcpy(r->props[idx].key, key, key_len + 1);
    r->props[idx].value = new_value;
    r->prop_count++;
    r->modified = (uint64_t)time(NULL);
    return 0;
}

const char* resource_get_prop(const resource* r, const char* key) {
    if (!resource_props_valid(r) || !key || !key[0] ||
        strlen(key) >= sizeof(r->props[0].key)) return NULL;
    for (int i = 0; i < r->prop_count; i++) {
        if (strncmp(r->props[i].key, key, sizeof(r->props[i].key)) == 0)
            return r->props[i].value;
    }
    return NULL;
}

int resource_add_link(resource* r, uint32_t target_id, uint32_t link_type,
                      float strength) {
    if (!resource_links_valid(r) || target_id == 0 ||
        link_type < LINK_SYNONYM || link_type > LINK_REFERS_TO ||
        !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return -1;

    for (int i = 0; i < r->link_count; i++) {
        if (r->links[i].target_id == target_id &&
            r->links[i].link_type == link_type) {
            r->links[i].strength = strength;
            r->modified = (uint64_t)time(NULL);
            return 0;
        }
    }

    if (r->link_count == r->link_cap && resource_grow_links(r) != 0)
        return -1;

    int idx = r->link_count;
    r->links[idx].target_id = target_id;
    r->links[idx].link_type = link_type;
    r->links[idx].strength = strength;
    r->link_count++;
    r->modified = (uint64_t)time(NULL);
    return 0;
}

int resource_del_link(resource* r, uint32_t target_id, uint32_t link_type) {
    if (!resource_links_valid(r)) return -1;
    for (int i = 0; i < r->link_count; i++) {
        if (r->links[i].target_id == target_id &&
            r->links[i].link_type == link_type) {
            r->links[i] = r->links[--r->link_count];
            r->modified = (uint64_t)time(NULL);
            return 1;
        }
    }
    return 0;
}
