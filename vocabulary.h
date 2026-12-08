#ifndef VOCABULARY_H
#define VOCABULARY_H

#include "module.h"
#include <time.h>

#define VOCAB_MAX_WORDS 512
#define VOCAB_MAX_DEFINITIONS 256
#define VOCAB_MAX_EXAMPLES 128
#define VOCAB_WORD_LEN 32
#define VOCAB_DEF_LEN 128
#define VOCAB_EXAMPLE_LEN 256

typedef enum {
    WORD_TYPE_UNKNOWN,
    WORD_TYPE_NOUN,
    WORD_TYPE_VERB,
    WORD_TYPE_ADJECTIVE,
    WORD_TYPE_ADVERB,
    WORD_TYPE_PRONOUN,
    WORD_TYPE_PREPOSITION,
    WORD_TYPE_CONJUNCTION,
    WORD_TYPE_ARTICLE,
    WORD_TYPE_NUMBER,
    WORD_TYPE_INTERJECTION
} WordType;

typedef struct {
    char word[VOCAB_WORD_LEN];
    WordType type;
    int count;
    float salience;
    time_t last_used;
    char definition[VOCAB_DEF_LEN];
    char examples[4][VOCAB_EXAMPLE_LEN];
    int example_count;
} VocabWord;

typedef struct {
    char synonym[32];
    float similarity;
} Synonym;

typedef enum {
    REL_SYNONYM,
    REL_ANTONYM,
    REL_HYPERNYM,
    REL_HYPONYM,
    REL_MERONYM,
    REL_HOLONYM,
    REL_ASSOCIATED
} RelationType;

typedef struct {
    char from[VOCAB_WORD_LEN];
    char to[VOCAB_WORD_LEN];
    RelationType type;
    float strength;
} VocabRelation;

typedef struct {
    int word_count;
    VocabWord words[VOCAB_MAX_WORDS];
    int relation_count;
    VocabRelation relations[VOCAB_MAX_WORDS * 2];
    float total_salience;
    time_t last_update;
} VocabularyState;

void vocabulary_init(void* state);
void vocabulary_run(void* state);
void vocabulary_cleanup(void* state);

void vocabulary_add_word(VocabularyState* v, const char* word, WordType type);
void vocabulary_add_definition(VocabularyState* v, const char* word, const char* definition);
void vocabulary_add_example(VocabularyState* v, const char* word, const char* example);
void vocabulary_use_word(VocabularyState* v, const char* word);
const char* vocabulary_lookup(VocabularyState* v, const char* word);
const char* vocabulary_get_definition(VocabularyState* v, const char* word);
const char** vocabulary_find_synonyms(VocabularyState* v, const char* word, int* count);
const char** vocabulary_find_antonyms(VocabularyState* v, const char* word, int* count);
void vocabulary_relate(VocabularyState* v, const char* from, const char* to, RelationType type);
float vocabulary_similarity(VocabularyState* v, const char* w1, const char* w2);

VocabularyState* vocabulary_module_state(void);
Module* vocabulary_module(void);

#endif