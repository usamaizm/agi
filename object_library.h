#ifndef OBJECT_LIBRARY_H
#define OBJECT_LIBRARY_H

#include "tensor.h"

#define MAX_OBJECTS 64
#define OBJECT_PROP_COUNT 16

typedef struct {
    char name[32];
    char category[16];
    float properties[OBJECT_PROP_COUNT];
    int relation_count;
    int object_id;
} Object;

typedef struct {
    Object objects[MAX_OBJECTS];
    int count;
    Tensor3D object_tensor;  
    Tensor4D object_space;  
} ObjectLibrary;

void object_library_init(void);
Object* obj_create(const char* name, const char* category);
void obj_set_property(Object* object, int prop_idx, float value);
float obj_get_property(Object* object, int prop_idx);
void obj_add_relation(Object* object, int relation_type, float strength);


void obj_tensor_update(int obj_id, int prop_idx, float value);
float obj_tensor_get(int obj_id, int prop_idx);
void obj_tensor_print(void);

void obj_spatial_place(int obj_id, int x, int y, int time);
float obj_spatial_query(int x, int y, int obj_id, int time);
void obj_spatial_print(int x, int y);


void obj_perceive(const char* observation, int x, int y);
Object* obj_find(const char* name);
void obj_reason_relations(void);
void obj_print_library(void);

#endif
