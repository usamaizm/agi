#ifndef JUMP_H
#define JUMP_H

#include "module.h"
#include <setjmp.h>

typedef struct {
    jmp_buf recovery_point;
    int error_count;
    int recovery_count;
    int last_error_code;
    int has_recovery;
} JumpState;

void jump_init(void* state);
void jump_run(void* state);
void jump_cleanup(void* state);

int jump_try(JumpState* js);
void jump_throw(JumpState* js, int error_code);
int jump_error_count(JumpState* js);

JumpState* jump_module_state(void);
Module* jump_module(void);

#endif
