#ifndef COGNITION_PERSISTENCE_H
#define COGNITION_PERSISTENCE_H

#include "cognition.h"

/* Versioned, fixed-width little-endian snapshot. Returns 0 on success. */
int cognition_save(const Cognition *cognition, const char *path);
int cognition_load(Cognition *cognition, const char *path);

#endif
