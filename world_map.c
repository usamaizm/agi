#include "world_map.h"
#include "spatial.h"
#include "awareness.h"
#include "awareness.h"
#include "cognition.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

Tensor2D world_terrain;
Tensor3D world_objects;
Tensor4D world_history;

static int world_time = 0;

void world_init(void) {
    tensor2d_init(&world_terrain, WORLD_SIZE);
    tensor3d_init(&world_objects, WORLD_SIZE);
    tensor4d_init(&world_history, WORLD_SIZE);
    world_time = 0;
    printf("[World] Initialized %dx%d terrain, %dx%dx%d objects, %dx%dx%dx%d history\n",
           WORLD_SIZE, WORLD_SIZE, WORLD_SIZE, WORLD_SIZE, WORLD_SIZE,
           WORLD_SIZE, WORLD_SIZE, WORLD_SIZE, WORLD_SIZE);
}

void world_update(int x, int y, int object_type, float value) {
    if (x < 0 || x >= WORLD_SIZE || y < 0 || y >= WORLD_SIZE) return;
    tensor2d_set(&world_terrain, x, y, value);
    if (object_type >= 0 && object_type < WORLD_SIZE) {
        tensor3d_set(&world_objects, x, y, object_type, value);
    }
    if (world_time < WORLD_SIZE) {
        tensor4d_set(&world_history, x, y, object_type, world_time, value);
    }
}

void world_update_3d(int x, int y, int z, float value) {
    if (x < 0 || x >= WORLD_SIZE || y < 0 || y >= WORLD_SIZE || z < 0 || z >= WORLD_SIZE) return;
    tensor3d_set(&world_objects, x, y, z, value);
}

void world_update_4d(int x, int y, int z, int t, float value) {
    if (x < 0 || x >= WORLD_SIZE || y < 0 || y >= WORLD_SIZE ||
        z < 0 || z >= WORLD_SIZE || t < 0 || t >= WORLD_SIZE) return;
    tensor4d_set(&world_history, x, y, z, t, value);
}

float world_get_terrain(int x, int y) {
    return tensor2d_get(&world_terrain, x, y);
}

float world_get_object(int x, int y, int object_type) {
    return tensor3d_get(&world_objects, x, y, object_type);
}

float world_get_history(int x, int y, int object_type, int time) {
    return tensor4d_get(&world_history, x, y, object_type, time);
}

void world_print_terrain(void) {
    printf("[World Terrain %dx%d]\n", WORLD_SIZE, WORLD_SIZE);
    for (int y = 0; y < WORLD_SIZE; y++) {
        for (int x = 0; x < WORLD_SIZE; x++) {
            float v = tensor2d_get(&world_terrain, x, y);
            if (v > 0) printf("%4.1f ", v);
            else printf("  .  ");
        }
        printf("\n");
    }
}

void world_print_objects(int layer) {
    if (layer < 0 || layer >= WORLD_SIZE) return;
    printf("[World Objects layer %d]\n", layer);
    for (int y = 0; y < WORLD_SIZE; y++) {
        for (int x = 0; x < WORLD_SIZE; x++) {
            float v = tensor3d_get(&world_objects, x, y, layer);
            if (v > 0) printf("%4.1f ", v);
            else printf("  .  ");
        }
        printf("\n");
    }
}

void world_print_history(int x, int y) {
    if (x < 0 || x >= WORLD_SIZE || y < 0 || y >= WORLD_SIZE) return;
    printf("[World History at %d,%d over time]\n", x, y);
    for (int t = 0; t < 5 && t < WORLD_SIZE; t++) {
        printf("T%d: ", t);
        for (int obj = 0; obj < 3 && obj < WORLD_SIZE; obj++) {
            float v = tensor4d_get(&world_history, x, y, obj, t);
            printf("%5.2f ", v);
        }
        printf("\n");
    }
}

void world_perceive(int x, int y, const char* observation) {
    if (!observation) return;

    
    if (strstr(observation, "tree") || strstr(observation, "forest")) {
        world_update(x, y, 1, 1.0f);
    } else if (strstr(observation, "water") || strstr(observation, "lake") || strstr(observation, "river")) {
        world_update(x, y, 2, 1.0f);
    } else if (strstr(observation, "mountain") || strstr(observation, "hill")) {
        world_update(x, y, 3, 1.0f);
    } else if (strstr(observation, "building") || strstr(observation, "house")) {
        world_update(x, y, 4, 1.0f);
    } else {
        world_update(x, y, 0, 0.5f);  
    }

    world_time++;
    printf("[World] Perceived '%s' at (%d,%d)\n", observation, x, y);

    
    spatial_log_landmark(x, y, 0, 1.0f);
    
    awareness_feed_sense(0, 0.6f);
}

void world_reason(void) {
    
    int clusters = 0;
    for (int x = 1; x < WORLD_SIZE - 1; x++) {
        for (int y = 1; y < WORLD_SIZE - 1; y++) {
            float center = tensor2d_get(&world_terrain, x, y);
            if (center > 0) {
                float neighbors = 0;
                neighbors += tensor2d_get(&world_terrain, x-1, y);
                neighbors += tensor2d_get(&world_terrain, x+1, y);
                neighbors += tensor2d_get(&world_terrain, x, y-1);
                neighbors += tensor2d_get(&world_terrain, x, y+1);
                if (neighbors >= 2.0f) clusters++;
            }
        }
    }
    if (clusters > 0) {
        printf("[World] Detected %d terrain clusters\n", clusters);
    }
}

void world_predict(int x, int y, int steps) {
    if (x < 0 || x >= WORLD_SIZE || y < 0 || y >= WORLD_SIZE) return;
    printf("[World] Predicting %d steps from (%d,%d):\n", steps, x, y);
    for (int t = 1; t <= steps && t < WORLD_SIZE; t++) {
        float current = tensor2d_get(&world_terrain, x, y);
        float predicted = current * (1.0f + 0.1f * t);  
        if (predicted > 1.0f) predicted = 1.0f;
        printf("  T+%d: %.2f\n", t, predicted);
    }
}
