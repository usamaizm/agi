#ifndef PATH_HINT_H
#define PATH_HINT_H

#include "module.h"

#ifdef __GNUC__
#define HOT_PATH __attribute__((hot))
#define COLD_PATH __attribute__((cold))
#define ALWAYS_INLINE __attribute__((always_inline))
#define NO_INLINE __attribute__((noinline))
#else
#define HOT_PATH
#define COLD_PATH
#define ALWAYS_INLINE
#define NO_INLINE
#endif

typedef struct {
    int hot_calls;
    int cold_calls;
    int inline_calls;
    int noinline_calls;
    int last_value;
} PathHintState;

void path_hint_init(void* state);
void path_hint_run(void* state);
void path_hint_cleanup(void* state);

HOT_PATH int path_hot_compute(int x);
COLD_PATH int path_cold_error(const char* msg);
ALWAYS_INLINE int path_inline_add(int a, int b);
NO_INLINE int path_noinline_slow(int x);

PathHintState* path_hint_module_state(void);
Module* path_hint_module(void);

#endif
