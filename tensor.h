#ifndef TENSOR_H
#define TENSOR_H

#include <stdbool.h>

#define TENSOR_MAX_DIM 32

typedef struct {
    float data[TENSOR_MAX_DIM][TENSOR_MAX_DIM];
    int n;
} Tensor2D;

typedef struct {
    float data[TENSOR_MAX_DIM][TENSOR_MAX_DIM][TENSOR_MAX_DIM];
    int n;
} Tensor3D;

typedef struct {
    float data[TENSOR_MAX_DIM][TENSOR_MAX_DIM][TENSOR_MAX_DIM][TENSOR_MAX_DIM];
    int n;
} Tensor4D;

void tensor2d_init(Tensor2D* t, int n);
float tensor2d_get(Tensor2D* t, int i, int j);
void tensor2d_set(Tensor2D* t, int i, int j, float v);
void tensor2d_multiply(Tensor2D* a, Tensor2D* b, Tensor2D* r);
float tensor2d_dot(Tensor2D* a, Tensor2D* b);
void tensor2d_print(Tensor2D* t, const char* name);

void tensor3d_init(Tensor3D* t, int n);
float tensor3d_get(Tensor3D* t, int i, int j, int k);
void tensor3d_set(Tensor3D* t, int i, int j, int k, float v);
float tensor3d_dot(Tensor3D* a, Tensor3D* b);
void tensor3d_print(Tensor3D* t, const char* name);

void tensor4d_init(Tensor4D* t, int n);
float tensor4d_get(Tensor4D* t, int i, int j, int k, int l);
void tensor4d_set(Tensor4D* t, int i, int j, int k, int l, float v);
float tensor4d_dot(Tensor4D* a, Tensor4D* b);
void tensor4d_print(Tensor4D* t, const char* name);

#endif
