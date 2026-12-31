#ifndef TOOL_USE_H
#define TOOL_USE_H

/*
 * tool_use.h — bounded tool registry and invocation discipline.
 *
 * A tool is a declared capability: a name, an effect class (read,
 * write, or execute), a bounded numeric argument schema, and —
 * only when a caller registers one — an in-process executor
 * callback. Invocation validates argument count, finiteness, and
 * per-argument range before anything runs; write/execute tools
 * additionally require explicit confirmation from the caller.
 * With no executor registered, invocation is UNAVAILABLE and
 * counted: no result is fabricated, no success is claimed, and
 * the audit log records the refusal. Every invocation outcome
 * (executed, failed, unavailable, rejected) is appended to a
 * bounded audit ring so tool use is always accountable after
 * the fact.
 *
 * Registering an executor is the caller's assertion that it
 * really performs the tool's effect; this module validates and
 * records, it does not vouch for the executor.
 */

#include "error.h"
#include "module.h"
#include "port.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TOOL_USE_MAX_TOOLS 32
#define TOOL_USE_NAME_MAX 32
#define TOOL_USE_MAX_ARGS 4
#define TOOL_USE_AUDIT_MAX 64
#define TOOL_USE_OUTPUT_MAX 128

typedef enum {
    TOOL_USE_OK = 0,
    TOOL_USE_ERR_INVALID = -1,
    TOOL_USE_ERR_NOT_FOUND = -2,
    TOOL_USE_ERR_FULL = -3,
    TOOL_USE_ERR_RANGE = -4,
    TOOL_USE_ERR_UNAVAILABLE = -5,
    TOOL_USE_ERR_EXECUTOR = -6,
    TOOL_USE_ERR_UNCONFIRMED = -7
} ToolUseStatus;

typedef enum {
    TOOL_EFFECT_READ = 1,
    TOOL_EFFECT_WRITE = 2,
    TOOL_EFFECT_EXECUTE = 3
} ToolEffect;

/* Executor: perform the tool with validated args. On success
 * return 0 and optionally write a bounded result value and a
 * NUL-terminated output string. Nonzero is recorded as failure. */
typedef int (*ToolExecutor)(const char* tool, const double* args,
                            size_t arg_count, double* result_out,
                            char* output, size_t output_cap,
                            void* user);

typedef struct {
    char name[TOOL_USE_NAME_MAX];
    ToolEffect effect;
    size_t arg_count;
    double arg_min[TOOL_USE_MAX_ARGS];
    double arg_max[TOOL_USE_MAX_ARGS];
    bool active;
    ToolExecutor executor;
    void* executor_user;
    uint64_t invocations;
    uint64_t executed;
    uint64_t failed;
    uint64_t unavailable;
    uint64_t rejected;
} ToolDescriptor;

typedef enum {
    TOOL_OUTCOME_EXECUTED = 1,
    TOOL_OUTCOME_FAILED = 2,
    TOOL_OUTCOME_UNAVAILABLE = 3,
    TOOL_OUTCOME_REJECTED = 4
} ToolOutcome;

typedef struct {
    char tool[TOOL_USE_NAME_MAX];
    ToolOutcome outcome;
    uint64_t sequence;
    double result; /* valid only for TOOL_OUTCOME_EXECUTED */
} ToolAuditEntry;

typedef struct {
    ToolDescriptor tools[TOOL_USE_MAX_TOOLS];
    size_t tool_count;
    ToolAuditEntry audit[TOOL_USE_AUDIT_MAX];
    size_t audit_count; /* entries valid, oldest first */
    uint64_t next_sequence;
    uint64_t invocations;
    uint64_t executed;
    uint64_t failed;
    uint64_t unavailable;
    uint64_t rejected;
} ToolUseState;

void tool_use_init(void* state);
void tool_use_run(void* state);
void tool_use_cleanup(void* state);

/* Declare a tool. Name: [a-z][a-z0-9_]*, unique. arg_count
 * 0..TOOL_USE_MAX_ARGS; each range finite with min <= max.
 * A freshly declared tool has no executor: invoking it is
 * UNAVAILABLE until tool_use_set_executor attaches one. */
int tool_use_declare(const char* name, ToolEffect effect,
                     size_t arg_count, const double* arg_min,
                     const double* arg_max);

int tool_use_set_executor(const char* name, ToolExecutor executor,
                          void* user);

/* Invoke a tool. Write/execute tools require confirmed=true.
 * Arguments are validated (count, finite, in range) before the
 * executor is consulted. result_out/output may be NULL. */
int tool_use_invoke(const char* name, const double* args,
                    size_t arg_count, bool confirmed,
                    double* result_out, char* output,
                    size_t output_cap);

const ToolDescriptor* tool_use_tool(const char* name);
size_t tool_use_audit(ToolAuditEntry* out, size_t cap);

/* MSG_NOTIFY: totals-only exact-match report (accumulators
 * precedent). MSG_REQUEST: ToolUseCommand invokes with up to
 * TOOL_USE_MAX_ARGS numeric arguments; remote-origin commands
 * reject, and unconfirmed write/execute commands reject. */
typedef struct {
    int64_t tool_count;
    int64_t invocations;
    int64_t executed;
    int64_t unavailable;
    int64_t rejected;
} ToolUseReportMsg;

#define TOOL_USE_COMMAND_MAGIC 0x544f4f4cu /* "TOOL" */
typedef struct {
    uint32_t magic;
    uint32_t arg_count;
    uint32_t confirmed;
    char tool[TOOL_USE_NAME_MAX];
    double args[TOOL_USE_MAX_ARGS];
} ToolUseCommand;

int tool_use_handle_message(const Message* msg);

ToolUseState* tool_use_module_state(void);
Module* tool_use_module(void);

#endif /* TOOL_USE_H */
