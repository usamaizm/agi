#ifndef TRANSLATE_H
#define TRANSLATE_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_LANGUAGES 16
#define MAX_TRANSLATIONS 256
#define MAX_PHRASE_LENGTH 128

typedef struct {
    char code[8];
    char name[32];
    float fluency;
} Language;

typedef struct {
    char source_lang[8];
    char target_lang[8];
    char original[MAX_PHRASE_LENGTH];
    char translated[MAX_PHRASE_LENGTH];
    float confidence;
    time_t timestamp;
} Translation;

typedef struct {
    Language languages[MAX_LANGUAGES];
    int language_count;
    int active_language;
    char current_source[8];
    char current_target[8];
    long translation_count;
    float avg_confidence;
    int failed_translations;
} TranslateState;

void translate_init(void* state);
void translate_run(void* state);
void translate_cleanup(void* state);

void translate_add_language(TranslateState* t, const char* code, const char* name);
void translate_set_direction(TranslateState* t, const char* source, const char* target);
int translate_text(TranslateState* t, const char* input, char* output, int output_size);
float translate_get_confidence(TranslateState* t, const char* text);

/* Binary MSG_NOTIFY payload for translate_handle_message. */
typedef struct {
    char source[8]; /* nonempty, zero-padded, registered code */
    char target[8]; /* nonempty, zero-padded, registered code */
} TranslateDirectionMsg;

/* Real handler (dummy-handler tranche 7): MSG_NOTIFY
 * TranslateDirectionMsg sets the translation direction only
 * when both codes are already-registered languages; anything
 * else rejects (-1) with state untouched. No fluency or
 * confidence is invented. */
int translate_handle_message(const Message* msg);

TranslateState* translate_module_state(void);
Module* translate_module(void);

#endif
