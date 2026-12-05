#ifndef ERROR_H
#define ERROR_H

#include "module.h"
#include <stdbool.h>

#define MAX_ERROR_MSG 256

typedef struct {
    char message[MAX_ERROR_MSG];
    int code;
    long timestamp;
    bool active;
} ErrorState;

void error_init(void* state);
void error_run(void* state);
void error_cleanup(void* state);

void error_set(ErrorState* e, int code, const char* msg);
void error_clear(ErrorState* e);
const char* error_get_message(ErrorState* e);
int error_get_code(ErrorState* e);
bool error_has_error(ErrorState* e);

ErrorState* error_module_state(void);
Module* error_module(void);

#endif
