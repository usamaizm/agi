#include "tool_use.h"

#include <math.h>
#include <string.h>

static ToolUseState state = {0};

void tool_use_init(void* state_ptr) {
    ToolUseState* s = (ToolUseState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->next_sequence = 1;
}

void tool_use_cleanup(void* state_ptr) {
    tool_use_init(state_ptr);
}

void tool_use_run(void* state_ptr) {
    /* Tools run only when invoked; nothing executes on a tick. */
    (void)state_ptr;
}

static bool valid_name(const char* name) {
    if (!name || name[0] < 'a' || name[0] > 'z') return false;
    size_t len = strlen(name);
    if (len >= TOOL_USE_NAME_MAX) return false;
    for (size_t i = 1; i < len; i++) {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
              c == '_')) {
            return false;
        }
    }
    return true;
}

static ToolDescriptor* find_tool(const char* name) {
    if (!name) return NULL;
    for (size_t i = 0; i < state.tool_count; i++) {
        if (state.tools[i].active &&
            strcmp(state.tools[i].name, name) == 0) {
            return &state.tools[i];
        }
    }
    return NULL;
}

int tool_use_declare(const char* name, ToolEffect effect,
                     size_t arg_count, const double* arg_min,
                     const double* arg_max) {
    if (!valid_name(name) ||
        (effect != TOOL_EFFECT_READ && effect != TOOL_EFFECT_WRITE &&
         effect != TOOL_EFFECT_EXECUTE) ||
        arg_count > TOOL_USE_MAX_ARGS ||
        (arg_count > 0 && (!arg_min || !arg_max))) {
        return TOOL_USE_ERR_INVALID;
    }
    for (size_t i = 0; i < arg_count; i++) {
        if (!isfinite(arg_min[i]) || !isfinite(arg_max[i]) ||
            arg_min[i] > arg_max[i]) {
            return TOOL_USE_ERR_INVALID;
        }
    }
    if (find_tool(name)) return TOOL_USE_ERR_INVALID;
    if (state.tool_count >= TOOL_USE_MAX_TOOLS) {
        return TOOL_USE_ERR_FULL;
    }
    ToolDescriptor* tool = &state.tools[state.tool_count++];
    memset(tool, 0, sizeof(*tool));
    memcpy(tool->name, name, strlen(name) + 1);
    tool->effect = effect;
    tool->arg_count = arg_count;
    for (size_t i = 0; i < arg_count; i++) {
        tool->arg_min[i] = arg_min[i];
        tool->arg_max[i] = arg_max[i];
    }
    tool->active = true;
    return TOOL_USE_OK;
}

int tool_use_set_executor(const char* name, ToolExecutor executor,
                          void* user) {
    ToolDescriptor* tool = find_tool(name);
    if (!tool) return TOOL_USE_ERR_NOT_FOUND;
    tool->executor = executor;
    tool->executor_user = executor ? user : NULL;
    return TOOL_USE_OK;
}

static void audit_append(const char* name, ToolOutcome outcome,
                         double result) {
    ToolAuditEntry entry;
    memset(&entry, 0, sizeof(entry));
    size_t len = strlen(name);
    if (len >= sizeof(entry.tool)) len = sizeof(entry.tool) - 1;
    memcpy(entry.tool, name, len);
    entry.outcome = outcome;
    entry.sequence = state.next_sequence++;
    entry.result = outcome == TOOL_OUTCOME_EXECUTED ? result : 0.0;
    if (state.audit_count < TOOL_USE_AUDIT_MAX) {
        state.audit[state.audit_count++] = entry;
    } else {
        memmove(&state.audit[0], &state.audit[1],
                sizeof(state.audit[0]) * (TOOL_USE_AUDIT_MAX - 1));
        state.audit[TOOL_USE_AUDIT_MAX - 1] = entry;
    }
}

static int reject(ToolDescriptor* tool, const char* name, int status) {
    state.rejected++;
    if (tool) tool->rejected++;
    audit_append(name, TOOL_OUTCOME_REJECTED, 0.0);
    return status;
}

int tool_use_invoke(const char* name, const double* args,
                    size_t arg_count, bool confirmed,
                    double* result_out, char* output,
                    size_t output_cap) {
    if (!valid_name(name)) return TOOL_USE_ERR_INVALID;
    ToolDescriptor* tool = find_tool(name);
    state.invocations++;
    if (!tool) return reject(NULL, name, TOOL_USE_ERR_NOT_FOUND);
    tool->invocations++;
    if (arg_count != tool->arg_count ||
        (arg_count > 0 && !args)) {
        return reject(tool, name, TOOL_USE_ERR_INVALID);
    }
    for (size_t i = 0; i < arg_count; i++) {
        if (!isfinite(args[i]) || args[i] < tool->arg_min[i] ||
            args[i] > tool->arg_max[i]) {
            return reject(tool, name, TOOL_USE_ERR_RANGE);
        }
    }
    if (tool->effect != TOOL_EFFECT_READ && !confirmed) {
        return reject(tool, name, TOOL_USE_ERR_UNCONFIRMED);
    }
    if (!tool->executor) {
        state.unavailable++;
        tool->unavailable++;
        audit_append(name, TOOL_OUTCOME_UNAVAILABLE, 0.0);
        return TOOL_USE_ERR_UNAVAILABLE;
    }
    double result = 0.0;
    char scratch[TOOL_USE_OUTPUT_MAX];
    scratch[0] = '\0';
    char* out_buf = output && output_cap > 0 ? output : scratch;
    size_t out_cap = output && output_cap > 0
                         ? (output_cap < sizeof(scratch)
                                ? output_cap
                                : sizeof(scratch))
                         : sizeof(scratch);
    if (tool->executor(tool->name, args, arg_count, &result, out_buf,
                       out_cap, tool->executor_user) != 0 ||
        !isfinite(result)) {
        state.failed++;
        tool->failed++;
        audit_append(name, TOOL_OUTCOME_FAILED, 0.0);
        return TOOL_USE_ERR_EXECUTOR;
    }
    out_buf[out_cap - 1] = '\0';
    if (result_out) *result_out = result;
    state.executed++;
    tool->executed++;
    audit_append(name, TOOL_OUTCOME_EXECUTED, result);
    return TOOL_USE_OK;
}

const ToolDescriptor* tool_use_tool(const char* name) {
    return find_tool(name);
}

size_t tool_use_audit(ToolAuditEntry* out, size_t cap) {
    if (!out || cap == 0) return 0;
    size_t n = state.audit_count < cap ? state.audit_count : cap;
    memcpy(out, state.audit, sizeof(*out) * n);
    return n;
}

int tool_use_handle_message(const Message* msg) {
    if (!msg || msg->is_remote) return -1;
    if (msg->type == MSG_NOTIFY) {
        if (msg->size != sizeof(ToolUseReportMsg)) return -1;
        ToolUseReportMsg payload;
        memcpy(&payload, msg->data, sizeof(payload));
        if (payload.tool_count != (int64_t)state.tool_count ||
            payload.invocations != (int64_t)state.invocations ||
            payload.executed != (int64_t)state.executed ||
            payload.unavailable != (int64_t)state.unavailable ||
            payload.rejected != (int64_t)state.rejected) {
            return -1;
        }
        return 0;
    }
    if (msg->type == MSG_REQUEST) {
        if (msg->size != sizeof(ToolUseCommand)) return -1;
        ToolUseCommand cmd;
        memcpy(&cmd, msg->data, sizeof(cmd));
        if (cmd.magic != TOOL_USE_COMMAND_MAGIC ||
            cmd.arg_count > TOOL_USE_MAX_ARGS ||
            cmd.confirmed > 1 ||
            !memchr(cmd.tool, '\0', sizeof(cmd.tool))) {
            return -1;
        }
        return tool_use_invoke(cmd.tool, cmd.args, cmd.arg_count,
                               cmd.confirmed == 1, NULL, NULL, 0) == 0
                   ? 0
                   : -1;
    }
    return -1;
}

ToolUseState* tool_use_module_state(void) {
    return &state;
}

Module* tool_use_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "tool_use", &state, tool_use_init,
                      tool_use_run, tool_use_cleanup);
    }
    return &m;
}
