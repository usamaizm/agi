#ifndef COMPOUNDS_H
#define COMPOUNDS_H

#include "compound.h"

#define MAX_COMPOUNDS 32

typedef struct {
    char name[32];
    Compound compound;
} NamedCompound;

typedef struct {
    NamedCompound table[MAX_COMPOUNDS];
    int count;
    int last_access;
} CompoundsState;

void compounds_init(void* state);
void compounds_run(void* state);
void compounds_cleanup(void* state);

int compounds_add(CompoundsState* cs, const char* name, int val);
int compounds_add_float(CompoundsState* cs, const char* name, float val);
int compounds_add_str(CompoundsState* cs, const char* name, const char* str);
Compound* compounds_get(CompoundsState* cs, const char* name);
int compounds_remove(CompoundsState* cs, const char* name);
void compounds_clear(CompoundsState* cs);

CompoundsState* compounds_module_state(void);
Module* compounds_module(void);

#endif
