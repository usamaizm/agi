#ifndef TEST_H
#define TEST_H

#include "module.h"
#include <stdbool.h>

#define MAX_TESTS 64
#define MAX_TEST_NAME 64

typedef int (*TestFn)(void);

typedef struct {
    char name[MAX_TEST_NAME];
    TestFn fn;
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

int test_register(TestState* ts, const char* name, TestFn fn);
int test_run_all(TestState* ts);
int test_run_suite(TestState* ts, const char* suite_name);
void test_report(TestState* ts);

int test_assert(TestState* ts, bool condition, const char* msg);

TestState* test_module_state(void);
Module* test_module(void);

#endif
