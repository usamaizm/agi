#ifndef COMPOUND_LITERAL_H
#define COMPOUND_LITERAL_H

#include "module.h"

typedef struct {
    int construction_count;
    int literal_count;
    int last_type;
    char last_value[64];
} CompoundLiteralState;

void compound_literal_init(void* state);
void compound_literal_run(void* state);
void compound_literal_cleanup(void* state);

int compound_literal_demo_int(void);
double compound_literal_demo_double(void);
const char* compound_literal_demo_string(void);

CompoundLiteralState* compound_literal_module_state(void);
Module* compound_literal_module(void);

#endif
