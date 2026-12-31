#ifndef VOCABULARY_H
#define VOCABULARY_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Binary MSG_NOTIFY payload for vocabulary_handle_message. */
typedef struct {
    char word[VOCAB_WORD_LEN]; /* nonempty, zero-padded */
    int32_t type;              /* WordType range */
} VocabWordMsg;

/* Real handler (dummy-handler tranche 7): MSG_NOTIFY VocabWordMsg
 * records a producer-reported word exactly (lowercased, as
 * vocabulary_add_word stores it). Duplicates and a full table
 * reject (-1) with state untouched. No salience is invented:
 * new words start at 0 and use no longer boosts it. */
int vocabulary_handle_message(const Message* msg);

/* Handler tranche 8: typed MSG_REQUEST commands. DEFINE/EXAMPLE/
 * USE/RELATE require already-recorded words (the APIs' implicit
 * creation is not used); EXAMPLE abstains when the example table
 * is full; RELATE rejects duplicates and self-relations;
 * QUERY/QUERY_DEFINITION return 0 only on actual presence.
 * No salience or similarity strength is invented. */
#define VOCABULARY_CMD_MAGIC 0x564f4331u /* "VOC1" */
typedef enum {
    VOCABULARY_CMD_DEFINE = 1,
    VOCABULARY_CMD_EXAMPLE,
    VOCABULARY_CMD_USE,
    VOCABULARY_CMD_RELATE,
    VOCABULARY_CMD_QUERY,
    VOCABULARY_CMD_QUERY_DEFINITION
} VocabularyCmdOp;
typedef struct {
    uint32_t magic;
    int32_t op;                    /* VocabularyCmdOp */
    char word[VOCAB_WORD_LEN];     /* zero-padded */
    char text[128];                /* definition/example/target word */
    int32_t relation;              /* RelationType, RELATE only; else 0 */
} VocabularyCmdMsg;

VocabularyState* vocabulary_module_state(void);
Module* vocabulary_module(void);

#endif
