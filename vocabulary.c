#include "vocabulary.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

static VocabularyState vocabulary_state = {0};

static WordType detect_word_type(const char* word) {
    if (!word) return WORD_TYPE_UNKNOWN;
    if (strcmp(word, "I") == 0 || strcmp(word, "you") == 0 ||
        strcmp(word, "he") == 0 || strcmp(word, "she") == 0 ||
        strcmp(word, "it") == 0 || strcmp(word, "we") == 0 ||
        strcmp(word, "they") == 0 || strcmp(word, "me") == 0 ||
        strcmp(word, "him") == 0 || strcmp(word, "her") == 0 ||
        strcmp(word, "us") == 0 || strcmp(word, "them") == 0 ||
        strcmp(word, "my") == 0 || strcmp(word, "your") == 0 ||
        strcmp(word, "his") == 0 || strcmp(word, "her") == 0 ||
        strcmp(word, "our") == 0 || strcmp(word, "their") == 0) {
        return WORD_TYPE_PRONOUN;
    }
    if (strcmp(word, "the") == 0 || strcmp(word, "a") == 0 ||
        strcmp(word, "an") == 0) {
        return WORD_TYPE_ARTICLE;
    }
    if (strcmp(word, "is") == 0 || strcmp(word, "are") == 0 ||
        strcmp(word, "was") == 0 || strcmp(word, "were") == 0 ||
        strcmp(word, "be") == 0 || strcmp(word, "been") == 0 ||
        strcmp(word, "being") == 0) {
        return WORD_TYPE_VERB;
    }
    if (strcmp(word, "and") == 0 || strcmp(word, "or") == 0 ||
        strcmp(word, "but") == 0 || strcmp(word, "if") == 0 ||
        strcmp(word, "because") == 0 || strcmp(word, "so") == 0) {
        return WORD_TYPE_CONJUNCTION;
    }
    if (strcmp(word, "in") == 0 || strcmp(word, "on") == 0 ||
        strcmp(word, "at") == 0 || strcmp(word, "by") == 0 ||
        strcmp(word, "with") == 0 || strcmp(word, "for") == 0 ||
        strcmp(word, "of") == 0 || strcmp(word, "to") == 0 ||
        strcmp(word, "from") == 0 || strcmp(word, "into") == 0 ||
        strcmp(word, "through") == 0 || strcmp(word, "during") == 0) {
        return WORD_TYPE_PREPOSITION;
    }
    if (strcmp(word, "yes") == 0 || strcmp(word, "no") == 0 ||
        strcmp(word, "ok") == 0 || strcmp(word, "okay") == 0 ||
        strcmp(word, "wow") == 0 || strcmp(word, "hey") == 0 ||
        strcmp(word, "please") == 0) {
        return WORD_TYPE_INTERJECTION;
    }
    return WORD_TYPE_UNKNOWN;
}

void vocabulary_init(void* state) {
    VocabularyState* v = (VocabularyState*)state;
    v->word_count = 0;
    v->relation_count = 0;
    v->total_salience = 0.0f;
    v->last_update = time(NULL);

    const char* core_words[] = {
        "I", "you", "he", "she", "it", "we", "they",
        "hello", "hi", "hey", "greeting",
        "good", "bad", "yes", "no",
        "be", "have", "do", "say", "get", "make", "go", "know",
        "see", "think", "take", "want", "come", "use", "find", "give",
        "tell", "try", "call", "need", "feel", "become", "leave", "put",
        "very", "really", "just", "also", "now", "then", "here", "there",
        "what", "who", "where", "when", "why", "how",
        "this", "that", "these", "those",
        "and", "or", "but", "if", "not", "so",
        NULL
    };

    for (int i = 0; core_words[i]; i++) {
        vocabulary_add_word(v, core_words[i], detect_word_type(core_words[i]));
    }
}

void vocabulary_run(void* state) {
    VocabularyState* v = (VocabularyState*)state;
    v->last_update = time(NULL);
}

void vocabulary_cleanup(void* state) {
    (void)state;
}

void vocabulary_add_word(VocabularyState* v, const char* word, WordType type) {
    if (!v || !word || v->word_count >= VOCAB_MAX_WORDS) return;

    char word_lower[VOCAB_WORD_LEN] = {0};
    int j = 0;
    for (int i = 0; word[i] && j < VOCAB_WORD_LEN - 1; i++) {
        word_lower[j++] = (char)tolower((unsigned char)word[i]);
    }

    for (int i = 0; i < v->word_count; i++) {
        if (strcmp(v->words[i].word, word_lower) == 0) return;
    }

    safe_strcpy(v->words[v->word_count].word, word_lower,
                sizeof(v->words[v->word_count].word));
    v->words[v->word_count].type = type;
    v->words[v->word_count].count = 1;
    v->words[v->word_count].salience = 0.0f; /* no invented salience */
    v->words[v->word_count].last_used = time(NULL);
    v->words[v->word_count].example_count = 0;
    v->word_count++;
}

void vocabulary_add_definition(VocabularyState* v, const char* word, const char* definition) {
    if (!v || !word || !definition) return;

    char word_lower[VOCAB_WORD_LEN] = {0};
    int j = 0;
    for (int i = 0; word[i] && j < VOCAB_WORD_LEN - 1; i++) {
        word_lower[j++] = (char)tolower((unsigned char)word[i]);
    }

    for (int i = 0; i < v->word_count; i++) {
        if (strcmp(v->words[i].word, word_lower) == 0) {
            strncpy(v->words[i].definition, definition, VOCAB_DEF_LEN - 1);
            v->words[i].definition[VOCAB_DEF_LEN - 1] = '\0';
            return;
        }
    }

    vocabulary_add_word(v, word_lower, WORD_TYPE_UNKNOWN);
    return;
}

void vocabulary_add_example(VocabularyState* v, const char* word, const char* example) {
    if (!v || !word || !example) return;

    char word_lower[VOCAB_WORD_LEN] = {0};
    int j = 0;
    for (int i = 0; word[i] && j < VOCAB_WORD_LEN - 1; i++) {
        word_lower[j++] = (char)tolower((unsigned char)word[i]);
    }

    for (int i = 0; i < v->word_count; i++) {
        if (strcmp(v->words[i].word, word_lower) == 0) {
            if (v->words[i].example_count < 4) {
                strncpy(v->words[i].examples[v->words[i].example_count],
                       example, VOCAB_EXAMPLE_LEN - 1);
                v->words[i].examples[v->words[i].example_count][VOCAB_EXAMPLE_LEN - 1] = '\0';
                v->words[i].example_count++;
            }
            return;
        }
    }
}

void vocabulary_use_word(VocabularyState* v, const char* word) {
    if (!v || !word) return;

    char word_lower[VOCAB_WORD_LEN] = {0};
    int j = 0;
    for (int i = 0; word[i] && j < VOCAB_WORD_LEN - 1; i++) {
        word_lower[j++] = (char)tolower((unsigned char)word[i]);
    }

    for (int i = 0; i < v->word_count; i++) {
        if (strcmp(v->words[i].word, word_lower) == 0) {
            v->words[i].count++;
            v->words[i].last_used = time(NULL);
            /* Use counts; it does not boost salience. */
            return;
        }
    }

    vocabulary_add_word(v, word_lower, detect_word_type(word_lower));
    return;
}

const char* vocabulary_lookup(VocabularyState* v, const char* word) {
    if (!v || !word) return NULL;

    char word_lower[VOCAB_WORD_LEN] = {0};
    int j = 0;
    for (int i = 0; word[i] && j < VOCAB_WORD_LEN - 1; i++) {
        word_lower[j++] = (char)tolower((unsigned char)word[i]);
    }

    for (int i = 0; i < v->word_count; i++) {
        if (strcmp(v->words[i].word, word_lower) == 0) {
            return v->words[i].word;
        }
    }
    return NULL;
}

const char* vocabulary_get_definition(VocabularyState* v, const char* word) {
    if (!v || !word) return NULL;

    char word_lower[VOCAB_WORD_LEN] = {0};
    int j = 0;
    for (int i = 0; word[i] && j < VOCAB_WORD_LEN - 1; i++) {
        word_lower[j++] = (char)tolower((unsigned char)word[i]);
    }

    for (int i = 0; i < v->word_count; i++) {
        if (strcmp(v->words[i].word, word_lower) == 0 &&
            v->words[i].definition[0] != '\0') {
            return v->words[i].definition;
        }
    }
    return NULL;
}


void vocabulary_relate(VocabularyState* v, const char* from, const char* to, RelationType type) {
    if (!v || !from || !to || v->relation_count >= VOCAB_MAX_WORDS * 2) return;

    for (int i = 0; i < v->relation_count; i++) {
        if (strcmp(v->relations[i].from, from) == 0 &&
            strcmp(v->relations[i].to, to) == 0) {
            /* Re-relating invents no strength. */
            return;
        }
    }

    strncpy(v->relations[v->relation_count].from, from, VOCAB_WORD_LEN - 1);
    strncpy(v->relations[v->relation_count].to, to, VOCAB_WORD_LEN - 1);
    v->relations[v->relation_count].type = type;
    v->relations[v->relation_count].strength = 0.0f; /* unmeasured */
    v->relation_count++;
}

float vocabulary_similarity(VocabularyState* v, const char* w1, const char* w2) {
    if (!v || !w1 || !w2) return 0.0f;

    if (strcmp(w1, w2) == 0) return 1.0f;

    /* Same type is not similarity evidence; only a recorded
     * synonym relation carries a (producer-set) strength. */

    for (int i = 0; i < v->relation_count; i++) {
        if ((strcmp(v->relations[i].from, w1) == 0 &&
             strcmp(v->relations[i].to, w2) == 0) ||
            (strcmp(v->relations[i].from, w2) == 0 &&
             strcmp(v->relations[i].to, w1) == 0)) {
            if (v->relations[i].type == REL_SYNONYM) {
                return v->relations[i].strength;
            }
        }
    }

    return 0.0f;
}

VocabularyState* vocabulary_module_state(void) {
    return &vocabulary_state;
}

Module* vocabulary_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "vocabulary", &vocabulary_state, vocabulary_init, vocabulary_run, vocabulary_cleanup);
    }
    return &m;
}
/* Zero-padded fixed field: nonempty, NUL-terminated, all padding
 * after the terminator is zero. */
static int vocabulary_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int vocabulary_empty_field(const char* field, size_t size) {
    for (size_t i = 0; i < size; i++) if (field[i] != '\0') return 0;
    return 1;
}

static int vocabulary_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(VocabularyCmdMsg)) return -1;
    VocabularyCmdMsg p;
    memcpy(&p, msg->data, sizeof(p));
    if (p.magic != VOCABULARY_CMD_MAGIC ||
        !vocabulary_padded_field(p.word, sizeof(p.word))) return -1;
    VocabularyState* v = &vocabulary_state;
    if (v->word_count < 0 || v->word_count > VOCAB_MAX_WORDS ||
        v->relation_count < 0 ||
        v->relation_count > VOCAB_MAX_WORDS * 2) return -1;
    /* Locate the recorded word (stored lowercased). */
    char lower[VOCAB_WORD_LEN] = {0};
    for (int i = 0; p.word[i] && i < VOCAB_WORD_LEN - 1; i++)
        lower[i] = (char)tolower((unsigned char)p.word[i]);
    VocabWord* found = NULL;
    for (int i = 0; i < v->word_count; i++) {
        if (strcmp(v->words[i].word, lower) == 0) found = &v->words[i];
    }
    switch (p.op) {
    case VOCABULARY_CMD_QUERY:
        if (p.relation != 0 || !vocabulary_empty_field(p.text, sizeof(p.text))) return -1;
        return found ? 0 : -1;
    case VOCABULARY_CMD_QUERY_DEFINITION:
        if (p.relation != 0 || !vocabulary_empty_field(p.text, sizeof(p.text))) return -1;
        return (found && found->definition[0] != '\0') ? 0 : -1;
    case VOCABULARY_CMD_USE: {
        if (p.relation != 0 || !vocabulary_empty_field(p.text, sizeof(p.text)) || !found) return -1;
        int before = found->count;
        vocabulary_use_word(v, p.word);
        return found->count == before + 1 ? 0 : -1;
    }
    case VOCABULARY_CMD_DEFINE:
        if (p.relation != 0 || !found ||
            !vocabulary_padded_field(p.text, sizeof(p.text))) return -1;
        vocabulary_add_definition(v, p.word, p.text);
        return found->definition[0] != '\0' ? 0 : -1;
    case VOCABULARY_CMD_EXAMPLE:
        if (p.relation != 0 || !found || found->example_count >= 4 ||
            !vocabulary_padded_field(p.text, sizeof(p.text))) return -1;
        {
            int before = found->example_count;
            vocabulary_add_example(v, p.word, p.text);
            return found->example_count == before + 1 ? 0 : -1;
        }
    case VOCABULARY_CMD_RELATE: {
        if (p.relation < REL_SYNONYM || p.relation > REL_ASSOCIATED ||
            !found || !vocabulary_padded_field(p.text, VOCAB_WORD_LEN) ||
            strcmp(p.text, lower) == 0 ||
            v->relation_count >= VOCAB_MAX_WORDS * 2) return -1;
        /* Target must be recorded too; relations store the
         * producer spelling, so require the recorded form. */
        int target_known = 0;
        for (int i = 0; i < v->word_count; i++) {
            if (strcmp(v->words[i].word, p.text) == 0) target_known = 1;
        }
        if (!target_known) return -1;
        for (int i = 0; i < v->relation_count; i++) {
            if (strcmp(v->relations[i].from, lower) == 0 &&
                strcmp(v->relations[i].to, p.text) == 0) return -1;
        }
        int before = v->relation_count;
        vocabulary_relate(v, lower, p.text, (RelationType)p.relation);
        return v->relation_count == before + 1 ? 0 : -1;
    }
    default:
        return -1;
    }
}

int vocabulary_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return vocabulary_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(VocabWordMsg)) {
        return -1;
    }
    VocabWordMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!vocabulary_padded_field(payload.word, sizeof(payload.word)) ||
        payload.type < WORD_TYPE_UNKNOWN ||
        payload.type > WORD_TYPE_INTERJECTION ||
        vocabulary_state.word_count >= VOCAB_MAX_WORDS ||
        vocabulary_lookup(&vocabulary_state, payload.word) != NULL) {
        return -1;
    }
    vocabulary_add_word(&vocabulary_state, payload.word,
                        (WordType)payload.type);
    return vocabulary_lookup(&vocabulary_state, payload.word) ? 0 : -1;
}
