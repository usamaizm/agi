#ifndef SEMANTIC_H
#define SEMANTIC_H

#define MAX_TRIPLES 16
#define MAX_TERM_LEN 64
#define MAX_ANALYSIS_WORDS 64

typedef enum {
    intent_unknown,
    intent_statement,
    intent_question,
    intent_command,
    intent_teaching,
    intent_greeting,
    intent_farewell
} utterance_intent;

typedef struct {
    char subject[MAX_TERM_LEN];
    char predicate[MAX_TERM_LEN];
    char object[MAX_TERM_LEN];
    float confidence;
    int negated; /* 1 when the input negated this triple ("not"/"n't"/"never") */
} semantic_triple;

typedef struct {
    semantic_triple triples[MAX_TRIPLES];
    int triple_count;
    utterance_intent intent;
    char topic[MAX_TERM_LEN];
    char focus[MAX_TERM_LEN];
    char words[MAX_ANALYSIS_WORDS][MAX_TERM_LEN];
    int word_count;
    int is_question;
    int has_negation;
} semantic_analysis;

void semantic_init(void);
void semantic_analyze(const char* input, semantic_analysis* out);
int  semantic_extract_triples(const char* input, semantic_triple* out, int max);
utterance_intent semantic_detect_intent(const char* input);
void semantic_feed_web(const semantic_analysis* analysis);

#endif
