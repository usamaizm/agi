#include "organize.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static OrganizeState organize_state;
static Module organize_mod;

void organize_init(void* state) {
    OrganizeState* o = (OrganizeState*)state;
    o->item_count = 0;
    o->type = ORG_NONE;
    o->last_operation[0] = '\0';
    o->auto_organize = 0;
    printf("[Organize] Initialized\n");
}

void organize_run(void* state) {
    OrganizeState* o = (OrganizeState*)state;
    if (o->auto_organize && o->item_count > 1) {
        organize_sort(o, o->type);
    }
}

void organize_cleanup(void* state) {
    (void)state;
    printf("[Organize] Cleanup done\n");
}

int organize_add(OrganizeState* o, const char* item, const char* category, int priority) {
    if (o->item_count >= MAX_ORGANIZERS) return -1;
    OrganizeItem* it = &o->items[o->item_count++];
    strncpy(it->item, item, 63);
    strncpy(it->category, category, 31);
    it->priority = priority;
    it->timestamp = time(NULL);
    return 0;
}

static int compare_items(const void* a, const void* b) {
    OrganizeItem* ia = (OrganizeItem*)a;
    OrganizeItem* ib = (OrganizeItem*)b;
    return ib->priority - ia->priority;
}

void organize_sort(OrganizeState* o, OrganizeType type) {
    o->type = type;
    qsort(o->items, o->item_count, sizeof(OrganizeItem), compare_items);
    strncpy(o->last_operation, "sorted", 31);
}

void organize_group(OrganizeState* o, const char* field) {
    (void)o; (void)field;
    strncpy(o->last_operation, "grouped", 31);
}

OrganizeState* organize_module_state(void) {
    return &organize_state;
}

Module* organize_module(void) {
    module_create(&organize_mod, "organize", &organize_state, organize_init, organize_run, organize_cleanup);
    return &organize_mod;
}