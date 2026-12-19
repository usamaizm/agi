#include "organize.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

static OrganizeState organize_state;

static int organize_padded(const char* field, size_t size,
                           int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int organize_find(OrganizeState* o, const char* item,
                         const char* category) {
    if (!o || !item || !category || o->item_count < 0 ||
        o->item_count > MAX_ORGANIZERS) {
        return 0;
    }
    for (int i = 0; i < o->item_count; i++) {
        if (strcmp(o->items[i].item, item) == 0 &&
            strcmp(o->items[i].category, category) == 0) {
            return 1;
        }
    }
    return 0;
}

static int organize_count_valid(OrganizeState* o) {
    return o && o->item_count >= 0 && o->item_count <= MAX_ORGANIZERS;
}

void organize_init(void* state) {
    OrganizeState* o = (OrganizeState*)state;
    if (!o) return;
    memset(o, 0, sizeof(OrganizeState));
    o->type = ORG_NONE;
}

void organize_run(void* state) {
    /* Ticking sorts and groups nothing. */
    (void)state;
}

void organize_cleanup(void* state) {
    organize_init(state);
}

int organize_add(OrganizeState* o, const char* item,
                 const char* category, int priority) {
    if (!o || !item || !item[0] || strlen(item) >= 64 || !category ||
        strlen(category) >= 32 || o->item_count < 0 ||
        o->item_count >= MAX_ORGANIZERS ||
        organize_find(o, item, category)) {
        return -1; /* never truncates into a collision */
    }
    OrganizeItem* it = &o->items[o->item_count++];
    memset(it, 0, sizeof(*it));
    memcpy(it->item, item, strlen(item) + 1);
    memcpy(it->category, category, strlen(category) + 1);
    it->priority = priority;
    it->timestamp = time(NULL);
    return 0;
}

static int compare_priority(const void* a, const void* b) {
    const OrganizeItem* ia = (const OrganizeItem*)a;
    const OrganizeItem* ib = (const OrganizeItem*)b;
    if (ia->priority != ib->priority) {
        return ia->priority < ib->priority ? 1 : -1;
    }
    return strcmp(ia->item, ib->item);
}

void organize_sort(OrganizeState* o, OrganizeType type) {
    if (!organize_count_valid(o) || type < ORG_SORT_BY_NAME ||
        type > ORG_SORT_BY_TYPE) {
        return;
    }
    qsort(o->items, (size_t)o->item_count, sizeof(OrganizeItem),
          compare_priority);
    o->type = type;
    memset(o->last_operation, 0, sizeof(o->last_operation));
    memcpy(o->last_operation, "sorted", sizeof("sorted"));
}

static int compare_category(const void* a, const void* b) {
    const OrganizeItem* ia = (const OrganizeItem*)a;
    const OrganizeItem* ib = (const OrganizeItem*)b;
    int by_category = strcmp(ia->category, ib->category);
    return by_category != 0 ? by_category : strcmp(ia->item, ib->item);
}

void organize_group(OrganizeState* o, const char* field) {
    if (!organize_count_valid(o) || !field ||
        strcmp(field, "category") != 0) {
        return; /* never claims a grouping it did not do */
    }
    qsort(o->items, (size_t)o->item_count, sizeof(OrganizeItem),
          compare_category);
    o->type = ORG_GROUP_BY;
    memset(o->last_operation, 0, sizeof(o->last_operation));
    memcpy(o->last_operation, "grouped", sizeof("grouped"));
}

int organize_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(OrganizeReportMsg)) {
        return -1;
    }
    OrganizeReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!organize_padded(payload.item, sizeof(payload.item), 0) ||
        !organize_padded(payload.category, sizeof(payload.category), 1) ||
        payload.timestamp < 0 ||
        organize_state.item_count < 0 ||
        organize_state.item_count >= MAX_ORGANIZERS ||
        organize_find(&organize_state, payload.item, payload.category)) {
        return -1;
    }
    OrganizeItem* it = &organize_state.items[organize_state.item_count++];
    memset(it, 0, sizeof(*it));
    memcpy(it->item, payload.item, sizeof(it->item));
    memcpy(it->category, payload.category, sizeof(it->category));
    it->priority = payload.priority;
    it->timestamp = (time_t)payload.timestamp;
    return 0;
}

OrganizeState* organize_module_state(void) {
    return &organize_state;
}

Module* organize_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "organize", &organize_state, organize_init,
                      organize_run, organize_cleanup);
    }
    return &m;
}
