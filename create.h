#ifndef CREATE_H
#define CREATE_H

#include "module.h"
#include <time.h>

#define MAX_CREATIONS 16

typedef enum {
    CREATE_NONE = 0,
    CREATE_CODE,
    CREATE_TEXT,
    CREATE_DATA,
    CREATE_FILE
} CreateType;

typedef struct {
    char name[64];
    CreateType type;
    char content[256];
    time_t created_at;
    int valid;
} Creation;

typedef struct {
    Creation creations[MAX_CREATIONS];
    int creation_count;
    CreateType last_type;
    char tmpl[128];
    int auto_validate;
} CreateState;

void create_init(void* state);
void create_run(void* state);
void create_cleanup(void* state);

int create_new(CreateState* c, const char* name, CreateType type, const char* content);
int create_from_template(CreateState* c, const char* name, const char* tmpl);
char* create_get(CreateState* c, const char* name);

CreateState* create_module_state(void);
Module* create_module(void);

#endif