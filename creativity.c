#include "creativity.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static CreativityState creativity_state;
static Module creativity_mod;

void creativity_init(void* state) {
    CreativityState* c = (CreativityState*)state;
    c->idea_count = 0;
    c->association_count = 0;
    c->mode = CREATIVE_NONE;
    c->creativity_level = 0.5f;
    c->brainstorming = 0;
    printf("[Creativity] Initialized\n");
}

void creativity_run(void* state) {
    CreativityState* c = (CreativityState*)state;
    if (c->brainstorming && c->idea_count > 0) {
        c->creativity_level = (c->creativity_level * 0.99f) + (rand() % 100 / 200.0f);
    }
}

void creativity_cleanup(void* state) {
    (void)state;
    printf("[Creativity] Ideas: %d, Level: %.2f\n", creativity_state.idea_count, creativity_state.creativity_level);
}

int creativity_add_idea(CreativityState* c, const char* idea) {
    if (c->idea_count >= MAX_IDEAS) return -1;
    Idea* i = &c->ideas[c->idea_count++];
    strncpy(i->idea, idea, 63);
    i->idea[63] = '\0';
    i->quality = 0.5f;
    i->novelty = 0.5f;
    i->developed = 0;
    i->created_at = time(NULL);
    return 0;
}

int creativity_associate(CreativityState* c, const char* from, const char* to, float strength) {
    if (c->association_count >= MAX_CREATIVE_ASSOCIATIONS) return -1;
    Association* a = &c->associations[c->association_count++];
    strncpy(a->from, from, 31);
    a->from[31] = '\0';
    strncpy(a->to, to, 31);
    a->to[31] = '\0';
    a->strength = strength;
    return 0;
}

void creativity_set_mode(CreativityState* c, CreativeMode mode) {
    c->mode = mode;
}

char* creativity_develop(CreativityState* c, const char* idea) {
    for (int i = 0; i < c->idea_count; i++) {
        if (strcmp(c->ideas[i].idea, idea) == 0) {
            c->ideas[i].developed = 1;
            c->ideas[i].quality = c->creativity_level;
            return c->ideas[i].idea;
        }
    }
    return NULL;
}

CreativityState* creativity_module_state(void) {
    return &creativity_state;
}

Module* creativity_module(void) {
    module_create(&creativity_mod, "creativity", &creativity_state, creativity_init, creativity_run, creativity_cleanup);
    return &creativity_mod;
}