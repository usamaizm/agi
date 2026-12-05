#include "reflexes.h"
#include "memory_safety.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static reflex* pool = NULL;
static int count = 0;
static int cap = 0;

static void trim_lower(char* out, const char* in, int max) {
    int i = 0;
    while (*in && i < max - 1) {
        out[i++] = (char)tolower((unsigned char)*in);
        in++;
    }
    out[i] = '\0';
}

void reflexes_init(void) {
    pool = NULL;
    count = 0;
    cap = 0;
    reflexes_add("hello", "Hello! How are you?", 0);
    reflexes_add("hi", "Hi there!", 0);
    reflexes_add("hey", "Hey! What's up?", 0);
    reflexes_add("thanks", "You're welcome!", 0);
    reflexes_add("goodbye", "Goodbye! Talk to you later.", 0);
    reflexes_add("bye", "See you!", 0);
    reflexes_add("what is your name", "I am AGI.", 1);
    reflexes_add("who are you", "I am an artificial general intelligence.", 1);
    reflexes_add("help", "I can learn and remember things. Try teaching me about a topic!", 0);
}

void reflexes_add(const char* pattern, const char* response, int is_exact) {
    if (!pattern || !response) return;
    if (count >= cap) {
        int new_cap = cap ? cap * 2 : 16;
        reflex* np = (reflex*)realloc(pool, (size_t)new_cap * sizeof(reflex));
        if (!np) return;
        pool = np;
        cap = new_cap;
    }
    int idx = count++;
    safe_strcpy(pool[idx].pattern, pattern, sizeof(pool[idx].pattern));
    safe_strcpy(pool[idx].response, response, sizeof(pool[idx].response));
    pool[idx].is_exact = is_exact;
    pool[idx].use_count = 0;
}

int reflexes_fire(const char* input, char* output, int max_output) {
    if (!input || !output || max_output < 1) return 0;
    char low_in[256];
    trim_lower(low_in, input, (int)sizeof(low_in));

    for (int i = 0; i < count; i++) {
        char low_pat[128];
        trim_lower(low_pat, pool[i].pattern, (int)sizeof(low_pat));

        int match = 0;
        if (pool[i].is_exact) {
            match = (strcmp(low_in, low_pat) == 0);
        } else {
            match = (strstr(low_in, low_pat) != NULL);
        }

        if (match) {
            pool[i].use_count++;
            safe_strcpy(output, pool[i].response, (size_t)max_output);
            return 1;
        }
    }
    return 0;
}

int reflexes_learn(const char* pattern, const char* response) {
    if (!pattern || !response) return -1;
    reflexes_add(pattern, response, 0);
    return count;
}

int reflexes_count(void) {
    return count;
}

void reflexes_clear(void) {
    free(pool);
    pool = NULL;
    count = 0;
    cap = 0;
}
