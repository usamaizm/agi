#include "flex_array.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void flex_array_init(void* state) {
    FlexArrayState* fs = (FlexArrayState*)state;
    fs->length = 0;
    fs->total_size = 0;
    fs->last_element = 0;
    fs->creation_count = 0;
}

void flex_array_run(void* state) {
    FlexArrayState* fs = (FlexArrayState*)state;

    FlexArrayInt* arr = flex_array_create(5);
    if (arr) {
        fs->creation_count++;
        fs->length = arr->count;
        fs->total_size = flex_array_sizeof(5);

        for (int i = 0; i < arr->count; i++) {
            arr->data[i] = (i + 1) * 10;
        }

        fs->last_element = flex_array_get(arr, 4);
        printf("[flex_array] arr[0..4] = {%d,%d,%d,%d,%d}, size=%zu\n",
               arr->data[0], arr->data[1], arr->data[2],
               arr->data[3], arr->data[4], fs->total_size);

        flex_array_free(arr);
    }
}

void flex_array_cleanup(void* state) {
    (void)state;
}

FlexArrayInt* flex_array_create(int count) {
    if (count <= 0) return NULL;
    FlexArrayInt* fa = (FlexArrayInt*)malloc(sizeof(FlexArrayInt) + count * sizeof(int));
    if (!fa) return NULL;
    fa->count = count;
    for (int i = 0; i < count; i++) fa->data[i] = 0;
    return fa;
}

int flex_array_get(FlexArrayInt* fa, int index) {
    if (!fa || index < 0 || index >= fa->count) return -1;
    return fa->data[index];
}

int flex_array_free(FlexArrayInt* fa) {
    if (!fa) return -1;
    free(fa);
    return 0;
}

size_t flex_array_sizeof(int count) {
    return sizeof(FlexArrayInt) + count * sizeof(int);
}

static FlexArrayState state = {0};

FlexArrayState* flex_array_module_state(void) {
    return &state;
}

Module* flex_array_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "flex_array", &state,
                      flex_array_init, flex_array_run, flex_array_cleanup);
    }
    return &m;
}
