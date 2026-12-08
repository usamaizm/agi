#include "jump.h"
#include <stdio.h>

void jump_init(void* state) {
    JumpState* js = (JumpState*)state;
    js->error_count = 0;
    js->recovery_count = 0;
    js->last_error_code = 0;
    js->has_recovery = 0;
}

void jump_run(void* state) {
    JumpState* js = (JumpState*)state;

    js->has_recovery = 1;
    int ret = setjmp(js->recovery_point);

    if (ret == 0) {
        printf("[jump] normal path, simulating work...\n");
        if (1) {
            js->error_count++;
            js->last_error_code = 42;
            longjmp(js->recovery_point, 42);
        }
        printf("[jump] this should not print\n");
    } else {
        js->recovery_count++;
        js->last_error_code = ret;
        printf("[jump] recovered from error code %d (recovery #%d)\n",
               ret, js->recovery_count);
    }
}

void jump_cleanup(void* state) {
    (void)state;
}

int jump_try(JumpState* js) {
    (void)js;
    return -1;
}

void jump_throw(JumpState* js, int error_code) {
    (void)js;
    (void)error_code;
}

int jump_error_count(JumpState* js) {
    return js ? js->error_count : 0;
}

static JumpState jump_state = {0};

JumpState* jump_module_state(void) {
    return &jump_state;
}

Module* jump_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "jump", &jump_state,
                      jump_init, jump_run, jump_cleanup);
    }
    return &m;
}
