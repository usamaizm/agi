#ifndef MAIN_H
#define MAIN_H

/*
 * main.h — legacy header; nothing includes it.
 *
 * Declares initialize_modules()/process_input()/cleanup_modules()
 * for an old module lifecycle main.c no longer uses. Kept for
 * reference; do not build on it.
 */

// Include necessary header files
#include "ai.h"
#include "text2speech.h"
#include "speech2text.h"

// Function prototypes
void initialize_modules();
void process_input();
void cleanup_modules();

#endif // MAIN_H
