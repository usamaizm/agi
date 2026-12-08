#include "object_library.h"
#include "world_map.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static ObjectLibrary object_library = {0};

void object_library_init(void) {
    object_library.count = 0;
    tensor3d_init(&object_library.object_tensor, TENSOR_MAX_DIM);
    tensor4d_init(&object_library.object_space, WORLD_SIZE);
    printf("[ObjectLibrary] Initialized with %d max objects\n", MAX_OBJECTS);
}

Object* obj_create(const char* name, const char* category) {
    if (object_library.count >= MAX_OBJECTS || !name) return NULL;

    Object* object = &object_library.objects[object_library.count];
    strncpy(object->name, name, 31);
    object->name[31] = '\0';
    strncpy(object->category, category ? category : "unknown", 15);
    object->category[15] = '\0';
    memset(object->properties, 0, sizeof(object->properties));
    object->relation_count = 0;
    object->object_id = object_library.count;
    object_library.count++;
    return object;
}

void obj_set_property(Object* object, int prop_idx, float value) {
    if (!object || prop_idx < 0 || prop_idx >= OBJECT_PROP_COUNT) return;
    object->properties[prop_idx] = value;
    
    tensor3d_set(&object_library.object_tensor, object->object_id, prop_idx, 0, value);
}

float obj_get_property(Object* object, int prop_idx) {
    if (!object || prop_idx < 0 || prop_idx >= OBJECT_PROP_COUNT) return 0.0f;
    return object->properties[prop_idx];
}

void obj_add_relation(Object* object, int relation_type, float strength) {
    if (!object) return;
    object->relation_count++;
    tensor3d_set(&object_library.object_tensor, object->object_id, relation_type, 0, strength);
}

void obj_tensor_update(int obj_id, int prop_idx, float value) {
    if (obj_id < 0 || obj_id >= MAX_OBJECTS || prop_idx < 0 || prop_idx >= OBJECT_PROP_COUNT) return;
    tensor3d_set(&object_library.object_tensor, obj_id, prop_idx, 0, value);
}

float obj_tensor_get(int obj_id, int prop_idx) {
    if (obj_id < 0 || obj_id >= MAX_OBJECTS || prop_idx < 0 || prop_idx >= OBJECT_PROP_COUNT) return 0.0f;
    return tensor3d_get(&object_library.object_tensor, obj_id, prop_idx, 0);
}

void obj_tensor_print(void) {
    printf("[Object Tensor %dx%dx1]\n", MAX_OBJECTS, OBJECT_PROP_COUNT);
    for (int i = 0; i < object_library.count; i++) {
        printf("%s: ", object_library.objects[i].name);
        for (int j = 0; j < 5; j++) {
            printf("%.1f ", tensor3d_get(&object_library.object_tensor, i, j, 0));
        }
        printf("\n");
    }
}

void obj_spatial_place(int obj_id, int x, int y, int time) {
    if (obj_id < 0 || obj_id >= object_library.count) return;
    tensor4d_set(&object_library.object_space, x, y, obj_id, time, 1.0f);
    world_update(x, y, obj_id % 16, 1.0f);
}

float obj_spatial_query(int x, int y, int obj_id, int time) {
    if (obj_id < 0 || obj_id >= object_library.count) return 0.0f;
    return tensor4d_get(&object_library.object_space, x, y, obj_id, time);
}

void obj_spatial_print(int x, int y) {
    printf("[Object Space at %d,%d]\n", x, y);
    for (int t = 0; t < 3; t++) {
        printf("T%d: ", t);
        for (int object = 0; object < object_library.count; object++) {
            float v = tensor4d_get(&object_library.object_space, x, y, object, t);
            if (v > 0) printf("%s ", object_library.objects[object].name);
        }
        printf("\n");
    }
}

void obj_perceive(const char* observation, int x, int y) {
    if (!observation) return;

    char name[32] = {0};
    if (strstr(observation, "tree") || strstr(observation, "forest")) {
        strncpy(name, "tree", 31);
    } else if (strstr(observation, "water") || strstr(observation, "lake") || strstr(observation, "river")) {
        strncpy(name, "water", 31);
    } else if (strstr(observation, "mountain") || strstr(observation, "hill")) {
        strncpy(name, "mountain", 31);
    } else if (strstr(observation, "house") || strstr(observation, "building")) {
        strncpy(name, "building", 31);
    } else if (strstr(observation, "car") || strstr(observation, "vehicle")) {
        strncpy(name, "vehicle", 31);
    } else {
        return;
    }

    Object* existing = obj_find(name);
    if (!existing) {
        existing = obj_create(name, "physical");
        if (existing) {
            obj_set_property(existing, 0, 1.0f);  
            obj_set_property(existing, 1, (float)x);        
            obj_set_property(existing, 2, (float)y);        
            printf("[ObjectLibrary] Created '%s' at (%d,%d)\n", name, x, y);
        }
    }

    if (existing) {
        obj_spatial_place(existing->object_id, x, y, 0);
    }
}

Object* obj_find(const char* name) {
    if (!name) return NULL;
    for (int i = 0; i < object_library.count; i++) {
        if (strcmp(object_library.objects[i].name, name) == 0) {
            return &object_library.objects[i];
        }
    }
    return NULL;
}

void obj_reason_relations(void) {
    if (object_library.count < 2) return;

    int relations_found = 0;
    for (int i = 0; i < object_library.count; i++) {
        for (int j = i+1; j < object_library.count; j++) {
            float xi = obj_get_property(&object_library.objects[i], 1);
            float yi = obj_get_property(&object_library.objects[i], 2);
            float xj = obj_get_property(&object_library.objects[j], 1);
            float yj = obj_get_property(&object_library.objects[j], 2);

            float dist = (xi - xj) * (xi - xj) + (yi - yj) * (yi - yj);
            if (dist < 10.0f) {
                obj_add_relation(&object_library.objects[i], j, 0.8f);
                relations_found++;
            }
        }
    }
    if (relations_found > 0) {
        printf("[ObjectLibrary] Found %d spatial relations\n", relations_found);
    }
}

void obj_print_library(void) {
    printf("[Object Library - %d objects]\n", object_library.count);
    for (int i = 0; i < object_library.count; i++) {
        printf("  %d: %s (%s)", i, object_library.objects[i].name, object_library.objects[i].category);
        printf(" props: %.1f, %.1f, %.1f",
               object_library.objects[i].properties[0],
               object_library.objects[i].properties[1],
               object_library.objects[i].properties[2]);
        printf(" relations: %d\n", object_library.objects[i].relation_count);
    }
}
