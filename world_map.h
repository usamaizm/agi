#ifndef WORLD_MAP_H
#define WORLD_MAP_H

#include "tensor.h"

#define WORLD_SIZE 16


extern Tensor2D world_terrain;


extern Tensor3D world_objects;


extern Tensor4D world_history;

void world_init(void);
void world_update(int x, int y, int object_type, float value);
void world_update_3d(int x, int y, int z, float value);
void world_update_4d(int x, int y, int z, int t, float value);

float world_get_terrain(int x, int y);
float world_get_object(int x, int y, int object_type);
float world_get_history(int x, int y, int object_type, int time);

void world_print_terrain(void);
void world_print_objects(int layer);
void world_print_history(int x, int y);


void world_perceive(int x, int y, const char* observation);
void world_reason(void);
void world_predict(int x, int y, int steps);

#endif
