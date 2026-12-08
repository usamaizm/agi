#ifndef CREATIVITY_H
#define CREATIVITY_H

#include "module.h"
#include <time.h>

#define MAX_IDEAS 32
#define MAX_CREATIVE_ASSOCIATIONS 16

typedef enum {
    CREATIVE_NONE = 0,
    CREATIVE_DIVERGENT,
    CREATIVE_CONVERGENT,
    CREATIVE_TRANSFORMATIONAL
} CreativeMode;

typedef struct {
    char idea[64];
    float quality;
    float novelty;
    int developed;
    time_t created_at;
} Idea;

typedef struct {
    char from[32];
    char to[32];
    float strength;
} Association;

typedef struct {
    Idea ideas[MAX_IDEAS];
    int idea_count;
    Association associations[MAX_CREATIVE_ASSOCIATIONS];
    int association_count;
    CreativeMode mode;
    float creativity_level;
    int brainstorming;
} CreativityState;

void creativity_init(void* state);
void creativity_run(void* state);
void creativity_cleanup(void* state);

int creativity_add_idea(CreativityState* c, const char* idea);
int creativity_associate(CreativityState* c, const char* from, const char* to, float strength);
void creativity_set_mode(CreativityState* c, CreativeMode mode);
char* creativity_develop(CreativityState* c, const char* idea);

CreativityState* creativity_module_state(void);
Module* creativity_module(void);

#endif