#include "tensor.h"
#include <stdio.h>
#include <string.h>

void tensor2d_init(Tensor2D* t, int n) {
    if (!t || n <= 0 || n > TENSOR_MAX_DIM) return;
    t->n = n;
    memset(t->data, 0, sizeof(t->data));
}

float tensor2d_get(Tensor2D* t, int i, int j) {
    if (!t || i < 0 || i >= t->n || j < 0 || j >= t->n) return 0.0f;
    return t->data[i][j];
}

void tensor2d_set(Tensor2D* t, int i, int j, float v) {
    if (!t || i < 0 || i >= t->n || j < 0 || j >= t->n) return;
    t->data[i][j] = v;
}

void tensor2d_multiply(Tensor2D* a, Tensor2D* b, Tensor2D* r) {
    if (!a || !b || !r || a->n != b->n) return;
    int n = a->n;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            float sum = 0.0f;
            for (int k = 0; k < n; k++) {
                sum += a->data[i][k] * b->data[k][j];
            }
            r->data[i][j] = sum;
        }
    }
    r->n = n;
}

float tensor2d_dot(Tensor2D* a, Tensor2D* b) {
    if (!a || !b || a->n != b->n) return 0.0f;
    int n = a->n;
    float sum = 0.0f;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            sum += a->data[i][j] * b->data[i][j];
        }
    }
    return sum;
}

void tensor2d_print(Tensor2D* t, const char* name) {
    if (!t) return;
    printf("[Tensor2D %s %dx%d]\n", name, t->n, t->n);
    for (int i = 0; i < t->n; i++) {
        for (int j = 0; j < t->n; j++) {
            printf("%6.2f ", t->data[i][j]);
        }
        printf("\n");
    }
}

void tensor3d_init(Tensor3D* t, int n) {
    if (!t || n <= 0 || n > TENSOR_MAX_DIM) return;
    t->n = n;
    memset(t->data, 0, sizeof(t->data));
}

float tensor3d_get(Tensor3D* t, int i, int j, int k) {
    if (!t || i < 0 || i >= t->n || j < 0 || j >= t->n || k < 0 || k >= t->n) return 0.0f;
    return t->data[i][j][k];
}

void tensor3d_set(Tensor3D* t, int i, int j, int k, float v) {
    if (!t || i < 0 || i >= t->n || j < 0 || j >= t->n || k < 0 || k >= t->n) return;
    t->data[i][j][k] = v;
}

float tensor3d_dot(Tensor3D* a, Tensor3D* b) {
    if (!a || !b || a->n != b->n) return 0.0f;
    int n = a->n;
    float sum = 0.0f;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            for (int k = 0; k < n; k++) {
                sum += a->data[i][j][k] * b->data[i][j][k];
            }
        }
    }
    return sum;
}

void tensor3d_print(Tensor3D* t, const char* name) {
    if (!t) return;
    printf("[Tensor3D %s %dx%dx%d]\n", name, t->n, t->n, t->n);
    for (int i = 0; i < t->n; i++) {
        printf("Layer %d:\n", i);
        for (int j = 0; j < t->n; j++) {
            for (int k = 0; k < t->n; k++) {
                printf("%6.2f ", t->data[i][j][k]);
            }
            printf("\n");
        }
    }
}

void tensor4d_init(Tensor4D* t, int n) {
    if (!t || n <= 0 || n > TENSOR_MAX_DIM) return;
    t->n = n;
    memset(t->data, 0, sizeof(t->data));
}

float tensor4d_get(Tensor4D* t, int i, int j, int k, int l) {
    if (!t || i < 0 || i >= t->n || j < 0 || j >= t->n || k < 0 || k >= t->n || l < 0 || l >= t->n) return 0.0f;
    return t->data[i][j][k][l];
}

void tensor4d_set(Tensor4D* t, int i, int j, int k, int l, float v) {
    if (!t || i < 0 || i >= t->n || j < 0 || j >= t->n || k < 0 || k >= t->n || l < 0 || l >= t->n) return;
    t->data[i][j][k][l] = v;
}

float tensor4d_dot(Tensor4D* a, Tensor4D* b) {
    if (!a || !b || a->n != b->n) return 0.0f;
    int n = a->n;
    float sum = 0.0f;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            for (int k = 0; k < n; k++) {
                for (int l = 0; l < n; l++) {
                    sum += a->data[i][j][k][l] * b->data[i][j][k][l];
                }
            }
        }
    }
    return sum;
}

void tensor4d_print(Tensor4D* t, const char* name) {
    if (!t) return;
    printf("[Tensor4D %s %dx%dx%dx%d]\n", name, t->n, t->n, t->n, t->n);
    for (int i = 0; i < t->n; i++) {
        for (int j = 0; j < t->n; j++) {
            printf("Layer %d-%d:\n", i, j);
            for (int k = 0; k < t->n; k++) {
                for (int l = 0; l < t->n; l++) {
                    printf("%6.2f ", t->data[i][j][k][l]);
                }
                printf("\n");
            }
        }
    }
}
