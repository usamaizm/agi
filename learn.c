#include "learn.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static LearnState learn_state = {0};
static Module learn_mod;

void learn_init(void* state) {
    LearnState* l = (LearnState*)state;
    l->learned_count = 0;
    l->teacher_count = 0;
    l->learning_rate = 0.5f;
    l->retention_rate = 0.95f;
    l->last_learn = time(NULL);
    printf("[Learn] Module initialized\n");
}

void learn_run(void* state) {
    LearnState* l = (LearnState*)state;
    if (!l) return;

    for (int i = 0; i < l->learned_count; i++) {
        l->learned[i].strength *= l->retention_rate;
    }
    l->last_learn = time(NULL);
}

void learn_cleanup(void* state) {
    LearnState* l = (LearnState*)state;
    if (l) {
        printf("[Learn] Learned: %d, Teachers: %d\n", l->learned_count, l->teacher_count);
    }
}

int learn_add(LearnState* l, const char* concept, float strength) {
    if (!l || !concept || l->learned_count >= MAX_LEARNED) return -1;

    LearnedItem* item = &l->learned[l->learned_count++];
    strncpy(item->concept, concept, 47);
    item->strength = strength;
    item->learned_at = time(NULL);
    item->times_recalled = 0;

    return 0;
}

int learn_recall(LearnState* l, const char* concept) {
    if (!l || !concept) return -1;

    for (int i = 0; i < l->learned_count; i++) {
        if (strcmp(l->learned[i].concept, concept) == 0) {
            l->learned[i].times_recalled++;
            return i;
        }
    }
    return -1;
}

int learn_add_teacher(LearnState* l, const char* name, float trust) {
    if (!l || !name || l->teacher_count >= MAX_TEACHERS) return -1;

    Teacher* t = &l->teachers[l->teacher_count++];
    strncpy(t->teacher, name, 31);
    t->trust = trust;
    t->last_lesson = time(NULL);

    return 0;
}

int learn_from_teacher(LearnState* l, const char* teacher, const char* concept) {
    if (!l || !teacher || !concept) return -1;

    for (int i = 0; i < l->teacher_count; i++) {
        if (strcmp(l->teachers[i].teacher, teacher) == 0) {
            float strength = l->teachers[i].trust * l->learning_rate;
            return learn_add(l, concept, strength);
        }
    }
    return -1;
}

LearnState* learn_module_state(void) {
    return &learn_state;
}

Module* learn_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "learn", &learn_state, learn_init, learn_run, learn_cleanup);
    }
    return &m;
}