#ifndef ORGANIZE_H
#define ORGANIZE_H

#include "module.h"
#include <time.h>

#define MAX_ORGANIZERS 16

typedef enum {
    ORG_NONE = 0,
    ORG_SORT_BY_NAME,
    ORG_SORT_BY_DATE,
    ORG_SORT_BY_SIZE,
    ORG_SORT_BY_TYPE,
    ORG_GROUP_BY
} OrganizeType;

typedef struct {
    char item[64];
    char category[32];
    int priority;
    time_t timestamp;
} OrganizeItem;

typedef struct {
    OrganizeItem items[MAX_ORGANIZERS];
    int item_count;
    OrganizeType type;
    char last_operation[32];
    int auto_organize;
} OrganizeState;

void organize_init(void* state);
void organize_run(void* state);
void organize_cleanup(void* state);

int organize_add(OrganizeState* o, const char* item, const char* category, int priority);
void organize_sort(OrganizeState* o, OrganizeType type);
void organize_group(OrganizeState* o, const char* field);

OrganizeState* organize_module_state(void);
Module* organize_module(void);

#endif