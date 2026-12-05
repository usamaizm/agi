#ifndef REFLEXES_H
#define REFLEXES_H

#define MAX_REFLEX_PATTERN 128
#define MAX_REFLEX_RESPONSE 256

typedef struct {
    char pattern[MAX_REFLEX_PATTERN];
    char response[MAX_REFLEX_RESPONSE];
    int  is_exact;       // 1 = exact match, 0 = substring
    int  use_count;
} reflex;

void   reflexes_init(void);
void   reflexes_add(const char* pattern, const char* response, int is_exact);
int    reflexes_fire(const char* input, char* output, int max_output);
int    reflexes_learn(const char* pattern, const char* response);
int    reflexes_count(void);
void   reflexes_clear(void);

#endif
