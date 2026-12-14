#ifndef THINK_H
#define THINK_H

#include <time.h>
#include <stdbool.h>

#define MAX_THINK_RESULTS 64
#define THINK_INPUT_SIZE 256
#define THINK_OUTPUT_SIZE 512

typedef struct {
    char input[THINK_INPUT_SIZE];
    char output[THINK_OUTPUT_SIZE];
    float confidence;
    int steps;
    time_t timestamp;
    bool complete;
} ThinkResult;

typedef struct {
    ThinkResult results[MAX_THINK_RESULTS];
    int result_count;
    bool processing;
    int depth;
    float focus_level;
} ThinkState;

int think_process(ThinkState* t, const char* input, char* output, int output_size);
bool think_is_busy(ThinkState* t);
void think_clear(ThinkState* t);


#endif
