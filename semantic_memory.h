#ifndef SEMANTIC_MEMORY_H
#define SEMANTIC_MEMORY_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define SEMANTIC_MEMORY_MAX_CONCEPTS 128
#define SEMANTIC_MEMORY_MAX_RELATIONS 128

typedef struct {
    char concept[48];
    char category[32];
    float confidence;
} SemanticConcept;

typedef struct {
    char from[48];
    char relation[32];
    char to[48];
    float strength;
} SemanticRelation;

typedef struct {
    SemanticConcept concepts[SEMANTIC_MEMORY_MAX_CONCEPTS];
    SemanticRelation relations[SEMANTIC_MEMORY_MAX_RELATIONS];
    int concept_count;
    int relation_count;
} SemanticMemoryState;

void semantic_memory_init(void* state);
void semantic_memory_run(void* state);
void semantic_memory_cleanup(void* state);

int semantic_memory_add_concept(SemanticMemoryState* sm, const char* concept, const char* category, float confidence);
int semantic_memory_add_relation(SemanticMemoryState* sm, const char* from, const char* relation, const char* to, float strength);
const SemanticConcept* semantic_memory_find_concept(SemanticMemoryState* sm, const char* concept);

SemanticMemoryState* semantic_memory_module_state(void);
Module* semantic_memory_module(void);

/* Binary MSG_NOTIFY payload for semantic_memory_handle_message.
 * Text fields are NUL-terminated and zero-padded; confidence is
 * finite, 0..1. */
typedef struct {
    char concept[48];
    char category[32];
    float confidence;
} SemanticConceptMsg;

/* Real handler (dummy-handler tranche 2): MSG_NOTIFY with an exact
 * SemanticConceptMsg payload adds the concept via
 * semantic_memory_add_concept — a canonical PROPOSED assertion
 * first, mirrored into the cache only on success; nothing is
 * accepted. Any other type/size, malformed text field,
 * non-finite or out-of-range confidence, or a full cache is
 * rejected (-1) with state untouched. */
#define SEMANTIC_MEMORY_CMD_MAGIC 0x53454d31u
typedef enum { SEMANTIC_MEMORY_CMD_ADD_RELATION=1, SEMANTIC_MEMORY_CMD_FIND_CONCEPT=2 } SemanticMemoryCmdOp;
typedef struct { uint32_t magic; int32_t op; char from[48]; char relation[32]; char to[48]; float strength; } SemanticMemoryCmdMsg;
/* MSG_REQUEST (handler tranche 4): ADD_RELATION writes PROPOSED-only via
 * semantic_memory_add_relation; FIND_CONCEPT returns 0 only if found.
 * Fail-closed, state untouched on reject. */
int semantic_memory_handle_message(const Message* msg);

#endif
