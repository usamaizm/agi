#ifndef TEST_H
#define TEST_H

#include "module.h"
#include "port.h"
#include <stdbool.h>
#include <stdint.h>

#define MAX_TESTS 64
#define MAX_TEST_NAME 64

typedef int (*TestFn)(void);

typedef struct {
    char name[MAX_TEST_NAME];
    TestFn fn; /* NULL = reported only, not callable */
    bool passed;
    long duration_ms;
} TestEntry;

typedef struct {
    TestEntry tests[MAX_TESTS];
    int test_count;
    int passed;
    int failed;
    int skipped;
    char current_suite[64];
} TestState;

void test_init(void* state);
void test_run(void* state);
void test_cleanup(void* state);

/* Registers a callable test exactly; a duplicate name
 * rejects, except that registering completes a
 * reported-only entry of the same name. A name that does
 * not fit whole is never truncated into a collision. */
int test_register(TestState* ts, const char* name, TestFn fn);
/* Runs callable entries exactly, printing each actual
 * result; reported-only entries are counted and printed
 * skipped, never claimed passed or failed. Returns the
 * failed count, or -1 on NULL/invalid state. */
int test_run_all(TestState* ts);
int test_run_suite(TestState* ts, const char* suite_name);
void test_report(TestState* ts);

int test_assert(TestState* ts, bool condition, const char* msg);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * entry exactly with totals; an empty name records totals
 * and suite only. Function pointers never travel by
 * message, so a reported entry is not callable until
 * test_register completes it; nothing runs by message. */
typedef struct {
    char name[MAX_TEST_NAME]; /* zero-padded; empty = totals only */
    int32_t passed;           /* exactly 0/1 */
    int64_t duration_ms;      /* >= 0 */
    int32_t passed_total;     /* >= 0 */
    int32_t failed_total;     /* >= 0 */
    int32_t skipped_total;    /* >= 0 */
    char current_suite[64];   /* zero-padded, may be empty */
} TestReportMsg;

/* Real handler (dummy-handler tranche 38): MSG_NOTIFY
 * TestReportMsg appends the producer-reported entry
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */

#define TEST_CMD_MAGIC 0x54453131u
typedef enum { TEST_CMD_ASSERT=1, TEST_CMD_QUERY=2, TEST_CMD_RUN_ALL=3 } TestCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t condition; char name[64]; } TestCmdMsg;
/* Tranche 7: MSG_REQUEST assert/query/run-all (reported-only entries skip, never pass). */
int test_handle_message(const Message* msg);

TestState* test_module_state(void);
Module* test_module(void);

#endif
