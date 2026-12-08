#ifndef ERRORS_H
#define ERRORS_H

#include "module.h"
#include <time.h>
#include <stdbool.h>

#define MAX_ERROR_LOG 64
#define ERR_MSG_SIZE 128

typedef struct {
    char message[ERR_MSG_SIZE];
    int code;
    time_t timestamp;
} ErrorEntry;

typedef struct {
    ErrorEntry errors[MAX_ERROR_LOG];
    int count;
    int head;
} ErrorsState;

void errors_init(void* state);
void errors_run(void* state);
void errors_cleanup(void* state);

void errors_log(ErrorsState* es, int code, const char* msg);
const ErrorEntry* errors_get(ErrorsState* es, int index);
int errors_count(ErrorsState* es);
void errors_clear(ErrorsState* es);

ErrorsState* errors_module_state(void);
Module* errors_module(void);

#endif
