#include "jump.h"

#include <limits.h>
#include <string.h>

static JumpState jump_state = {0};

void jump_init(void* state) {
    JumpState* js = (JumpState*)state;
    if (js) memset(js, 0, sizeof(*js));
}

void jump_run(void* state) {
    /* Ticking throws, recovers, and prints nothing; the
     * old tick simulated an error 42 and longjmped to
     * itself on every sweep. */
    (void)state;
}

void jump_cleanup(void* state) {
    jump_init(state);
}

int jump_try(JumpState* js) {
    /* setjmp must run in the recovering frame; a callee
     * cannot establish one for its caller, so refuse
     * instead of claiming a try block. */
    (void)js;
    return -1;
}

void jump_throw(JumpState* js, int error_code) {
    if (!js || error_code == 0 || js->error_count < 0 ||
        js->error_count >= INT_MAX) {
        return;
    }
    /* Record the reported error exactly; jump nowhere. A
     * reported recovery point is not a usable jmp_buf in
     * this process. */
    js->error_count++;
    js->last_error_code = error_code;
}

int jump_error_count(JumpState* js) {
    return js ? js->error_count : -1;
}

int jump_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(JumpReportMsg)) {
        return -1;
    }
    JumpReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.error_count < 0 || payload.recovery_count < 0 ||
        payload.recovery_count > payload.error_count ||
        (payload.has_recovery != 0 && payload.has_recovery != 1) ||
        (payload.error_count == 0 &&
         payload.last_error_code != 0) ||
        (payload.error_count > 0 &&
         payload.last_error_code == 0)) {
        return -1;
    }
    jump_state.error_count = payload.error_count;
    jump_state.recovery_count = payload.recovery_count;
    jump_state.last_error_code = payload.last_error_code;
    jump_state.has_recovery = payload.has_recovery;
    return 0;
}

JumpState* jump_module_state(void) {
    return &jump_state;
}

Module* jump_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "jump", &jump_state, jump_init, jump_run,
                      jump_cleanup);
    }
    return &m;
}
