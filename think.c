#include "think.h"
#include "cognition.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

int think_process(ThinkState* t, const char* input, char* output, int output_size) {
    if (!t || !input || !output || output_size <= 0) return -1;
    if (t->result_count >= MAX_THINK_RESULTS) return -1;

    ThinkResult* r = &t->results[t->result_count];
    strncpy(r->input, input, THINK_INPUT_SIZE - 1);
    r->input[THINK_INPUT_SIZE - 1] = '\0';
    r->timestamp = time(NULL);
    Cognition* cognition = cognition_module_state();
    if (!cognition) return -1;

    r->steps = 1;
    r->confidence = 0.0f; /* No calibrated confidence is exposed by Cognition. */
    r->complete = true;
    r->output[0] = '\0';

    t->processing = true;
    cognition_perceive(cognition, input);
    cognition_cycle(cognition);

    const char* prediction = cognition_get_prediction(cognition);
    if (prediction && prediction[0] != '\0') {
        strncpy(r->output, prediction, THINK_OUTPUT_SIZE - 1);
        r->output[THINK_OUTPUT_SIZE - 1] = '\0';
    } else {
        snprintf(r->output, THINK_OUTPUT_SIZE, "No prediction available.");
    }

    strncpy(output, r->output, output_size - 1);
    output[output_size - 1] = '\0';

    t->result_count++;
    t->processing = false;
    return 0;
}

bool think_is_busy(ThinkState* t) {
    return t && t->processing;
}

void think_clear(ThinkState* t) {
    if (t) {
        t->result_count = 0;
        t->processing = false;
    }
}

