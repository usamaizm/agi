#include "translate.h"
#include "memory_safety.h"
#include "language.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

static int strcasecmp_custom(const char* s1, const char* s2) {
    while (*s1 && *s2) {
        if (tolower((unsigned char)*s1) != tolower((unsigned char)*s2)) {
            return tolower((unsigned char)*s1) - tolower((unsigned char)*s2);
        }
        s1++;
        s2++;
    }
    return *s1 - *s2;
}

static TranslateState translate_state = {0};

static const char* arabic_to_english[][2] = {
    {"مرحبا", "Hello"},
    {"اهلا", "Hi"},
    {"شكرا", "Thank you"},
    {"نعم", "Yes"},
    {"لا", "No"},
    {"كيف حالك", "How are you"},
    {"ال再见", "Goodbye"},
    {"صباح الخير", "Good morning"},
    {"مساء الخير", "Good evening"},
    {"ما اسمك", "What is your name"},
    {"انا بخير", "I am fine"},
    {"احبك", "I love you"},
    {"ماذا تفعل", "What are you doing"},
    {"من انت", "Who are you"},
    {"اغني", "Sing"},
    {"لغه", "Language"},
    {"ترجمه", "Translation"},
    {"تعلم", "Learn"},
    {"معرفه", "Knowledge"},
    {"ذكاء", "Intelligence"},
};

static const char* english_to_arabic[][2] = {
    {"hello", "مرحبا"},
    {"hi", "اهلا"},
    {"thank you", "شكرا"},
    {"thanks", "شكرا"},
    {"yes", "نعم"},
    {"no", "لا"},
    {"how are you", "كيف حالك"},
    {"goodbye", "再见"},
    {"good morning", "صباح الخير"},
    {"good evening", "مساء الخير"},
    {"what is your name", "ما اسمك"},
    {"i am fine", "انا بخير"},
    {"i love you", "احبك"},
    {"what are you doing", "ماذا تفعل"},
    {"who are you", "من انت"},
    {"sing", "اغني"},
    {"language", "لغه"},
    {"translation", "ترجمه"},
    {"learn", "تعلم"},
    {"knowledge", "معرفه"},
    {"intelligence", "ذكاء"},
};

void translate_init(void* state) {
    TranslateState* t = (TranslateState*)state;
    t->language_count = 0;
    t->active_language = 0;
    safe_strcpy(t->current_source, "en", sizeof(t->current_source));
    safe_strcpy(t->current_target, "ar", sizeof(t->current_target));
    t->translation_count = 0;
    t->avg_confidence = 0.0f;
    t->failed_translations = 0;

    translate_add_language(t, "en", "English");
    translate_add_language(t, "ar", "العربية");
    translate_add_language(t, "zh", "中文");
    translate_add_language(t, "es", "Español");
    translate_add_language(t, "fr", "Français");
    translate_add_language(t, "de", "Deutsch");
    translate_add_language(t, "ja", "日本語");
    translate_add_language(t, "ko", "한국어");

    printf("[Translate] Module initialized with %d languages\n", t->language_count);
}

void translate_add_language(TranslateState* t, const char* code, const char* name) {
    if (!t || !code || !name || t->language_count >= MAX_LANGUAGES) return;

    Language* lang = &t->languages[t->language_count++];
    strncpy(lang->code, code, 7);
    lang->code[7] = '\0';
    strncpy(lang->name, name, 31);
    lang->name[31] = '\0';
    lang->fluency = 0.0f; /* no invented fluency */
}

void translate_set_direction(TranslateState* t, const char* source, const char* target) {
    if (!t || !source || !target) return;
    strncpy(t->current_source, source, 7);
    strncpy(t->current_target, target, 7);
}

int translate_arabic_to_english(TranslateState* t, const char* input, char* output, int output_size) {
    if (!t || !input || !output || output_size <= 0) return -1;

    for (size_t i = 0; i < sizeof(arabic_to_english) / sizeof(arabic_to_english[0]); i++) {
        if (strcmp(input, arabic_to_english[i][0]) == 0) {
            strncpy(output, arabic_to_english[i][1], (size_t)(output_size - 1));
            output[output_size - 1] = '\0';
            return 1;
        }
    }

    snprintf(output, (size_t)output_size, "[EN: %s]", input);
    return 0;
}

int translate_english_to_arabic(TranslateState* t, const char* input, char* output, int output_size) {
    if (!t || !input || !output || output_size <= 0) return -1;

    for (size_t i = 0; i < sizeof(english_to_arabic) / sizeof(english_to_arabic[0]); i++) {
        if (strcasecmp_custom(input, english_to_arabic[i][0]) == 0) {
            strncpy(output, english_to_arabic[i][1], (size_t)(output_size - 1));
            output[output_size - 1] = '\0';
            return 1;
        }
    }

    snprintf(output, (size_t)output_size, "[AR: %s]", input);
    return 0;
}

int translate_text(TranslateState* t, const char* input, char* output, int output_size) {
    if (!t || !input || !output || output_size <= 0) return -1;

    int success = 0;
    const char* src = t->current_source;
    const char* tgt = t->current_target;

    if (strcmp(src, "ar") == 0 && strcmp(tgt, "en") == 0) {
        success = translate_arabic_to_english(t, input, output, output_size);
    } else if (strcmp(src, "en") == 0 && strcmp(tgt, "ar") == 0) {
        success = translate_english_to_arabic(t, input, output, output_size);
    } else {
        snprintf(output, (size_t)output_size, "[%s: %s]", tgt, input);
        success = 0;
    }

    t->translation_count++;

    if (!success) {
        t->failed_translations++;
    }
    /* avg_confidence is producer evidence only; a dictionary hit
     * or miss here does not move it. */

    return success;
}

float translate_get_confidence(TranslateState* t, const char* text) {
    if (!t || !text) return 0.0f;

    (void)text;
    /* No length-based fabrication: report recorded evidence only. */
    return t->avg_confidence;
}

void translate_run(void* state) {
    /* Translation quality and language fluency change only on explicit evidence. */
    (void)state;
}

void translate_cleanup(void* state) {
    TranslateState* t = (TranslateState*)state;
    if (t) {
        printf("[Translate] Total translations: %ld\n", t->translation_count);
        printf("[Translate] Failed translations: %d\n", t->failed_translations);
        printf("[Translate] Average confidence: %.2f%%\n", t->avg_confidence * 100.0f);
        printf("[Translate] Languages supported: %d\n", t->language_count);
        for (int i = 0; i < t->language_count; i++) {
            printf("  - %s (%s): fluency %.2f\n",
                   t->languages[i].name, t->languages[i].code, t->languages[i].fluency);
        }
    }
}

TranslateState* translate_module_state(void) {
    return &translate_state;
}

Module* translate_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "translate", &translate_state, translate_init, translate_run, translate_cleanup);
    }
    return &m;
}

/* Zero-padded fixed field: nonempty, NUL-terminated, all padding
 * after the terminator is zero. */
static int translate_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int translate_registered(const char* code) {
    for (int i = 0; i < translate_state.language_count; i++) {
        if (strcmp(translate_state.languages[i].code, code) == 0) {
            return 1;
        }
    }
    return 0;
}

int translate_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TranslateDirectionMsg)) {
        return -1;
    }
    TranslateDirectionMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!translate_padded_field(payload.source, sizeof(payload.source)) ||
        !translate_padded_field(payload.target, sizeof(payload.target)) ||
        !translate_registered(payload.source) ||
        !translate_registered(payload.target)) {
        return -1;
    }
    translate_set_direction(&translate_state, payload.source,
                            payload.target);
    return 0;
}
