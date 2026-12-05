#include "semantic.h"
#include "semantic_web.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static int is_stop(const char* w) {
    const char* stop[] = {
        "the","a","an","is","are","was","were","be","been","being",
        "have","has","had","do","does","did","will","would","could",
        "should","may","might","shall","can","i","you","he","she",
        "it","we","they","me","him","her","us","them","my","your",
        "his","its","our","their","this","that","these","those",
        "and","or","but","if","because","as","until","while","of",
        "at","by","for","with","about","to","from","in","on","not",
        "no","how","what","why","who","where","when","which","just",
        "very","too","so","also","now","then","than","more","most",
        "some","any","each","every","all","both","few","many","much"
    };
    int n = sizeof(stop)/sizeof(stop[0]);
    char low[48];
    safe_strcpy(low, w, sizeof(low));
    for (int i = 0; low[i]; i++) low[i] = (char)tolower((unsigned char)low[i]);
    for (int i = 0; i < n; i++) {
        if (strcmp(low, stop[i]) == 0) return 1;
    }
    return 0;
}

static void lower_str(char* s) {
    if (!s) return;
    for (; *s; s++) *s = (char)tolower((unsigned char)*s);
}

void semantic_init(void) {
}

utterance_intent semantic_detect_intent(const char* input) {
    if (!input) return intent_unknown;
    char low[512];
    safe_strcpy(low, input, sizeof(low));
    lower_str(low);

    if (strstr(low, "quit") || strstr(low, "exit") || strstr(low, "goodbye") || strstr(low, "bye")) {
        return intent_farewell;
    }
    if (strstr(low, "hello") || strstr(low, "hi ") || strcmp(low, "hi") == 0 ||
        strstr(low, "hey") || strstr(low, "greetings")) {
        return intent_greeting;
    }

    if (strstr(low, " means ") || strstr(low, " is a ") || strstr(low, " is an ") ||
        strstr(low, " similar to ") || strstr(low, " opposite of ") ||
        strstr(low, " causes ") || strstr(low, " leads to ")) {
        return intent_teaching;
    }

    int len = (int)strlen(low);
    if (len > 0 && input[len-1] == '?') return intent_question;
    if (strncmp(low, "what", 4) == 0 || strncmp(low, "who", 3) == 0 ||
        strncmp(low, "why", 3) == 0 || strncmp(low, "how", 3) == 0 ||
        strncmp(low, "when", 4) == 0 || strncmp(low, "where", 5) == 0 ||
        strncmp(low, "which", 5) == 0 || strncmp(low, "do", 2) == 0 ||
        strncmp(low, "does", 4) == 0 || strncmp(low, "can", 3) == 0 ||
        strncmp(low, "could", 5) == 0 || strncmp(low, "will", 4) == 0 ||
        strncmp(low, "would", 5) == 0 || strncmp(low, "are", 3) == 0 ||
        strncmp(low, "is", 2) == 0 || strncmp(low, "tell", 4) == 0) {
        return intent_question;
    }

    if (strncmp(low, "teach", 5) == 0 || strncmp(low, "show", 4) == 0 ||
        strstr(low, "tell me") || strncmp(low, "explain", 7) == 0) {
        return intent_command;
    }

    return intent_statement;
}

int semantic_extract_triples(const char* input, semantic_triple* out, int max) {
    if (!input || !out || max < 1) return 0;
    char copy[512];
    safe_strcpy(copy, input, sizeof(copy));
    lower_str(copy);

    int count = 0;

    char* cause = strstr(copy, " causes ");
    if (cause && count < max) {
        int pre_len = (int)(cause - copy);
        char before[48] = {0};
        strncpy(before, copy, (size_t)(pre_len < 48 ? pre_len : 47));
        before[47] = '\0';
        char* last_space = strrchr(before, ' ');
        if (last_space) safe_strcpy(before, last_space + 1, sizeof(before));

        char after[48] = {0};
        safe_strcpy(after, cause + 8, sizeof(after));
        char* space = strchr(after, ' ');
        if (space) *space = '\0';
        char* punct = strchr(after, '.');
        if (punct) *punct = '\0';

        if (strlen(before) > 0 && strlen(after) > 0) {
            safe_strcpy(out[count].subject, before, sizeof(out[count].subject));
            safe_strcpy(out[count].predicate, "causes", sizeof(out[count].predicate));
            safe_strcpy(out[count].object, after, sizeof(out[count].object));
            out[count].confidence = 0.9f;
            count++;
        }
    }

    char* leads = strstr(copy, " leads to ");
    if (leads && count < max) {
        int pre_len = (int)(leads - copy);
        char before[48] = {0};
        strncpy(before, copy, (size_t)(pre_len < 48 ? pre_len : 47));
        before[47] = '\0';
        char* last_space = strrchr(before, ' ');
        if (last_space) safe_strcpy(before, last_space + 1, sizeof(before));

        char after[48] = {0};
        safe_strcpy(after, leads + 10, sizeof(after));
        char* space = strchr(after, ' ');
        if (space) *space = '\0';
        char* punct = strchr(after, '.');
        if (punct) *punct = '\0';

        if (strlen(before) > 0 && strlen(after) > 0) {
            safe_strcpy(out[count].subject, before, sizeof(out[count].subject));
            safe_strcpy(out[count].predicate, "leads_to", sizeof(out[count].predicate));
            safe_strcpy(out[count].object, after, sizeof(out[count].object));
            out[count].confidence = 0.85f;
            count++;
        }
    }

    char* is_a = strstr(copy, " is a ");
    if (!is_a) is_a = strstr(copy, " is an ");
    if (is_a && count < max) {
        int pre_len = (int)(is_a - copy);
        char before[48] = {0};
        strncpy(before, copy, (size_t)(pre_len < 48 ? pre_len : 47));
        before[47] = '\0';
        char* last_space = strrchr(before, ' ');
        if (last_space) safe_strcpy(before, last_space + 1, sizeof(before));

        const char* after_src = is_a + (is_a[5] == 'n' ? 7 : 6);
        char after[48] = {0};
        safe_strcpy(after, after_src, sizeof(after));
        char* space = strchr(after, ' ');
        if (space) *space = '\0';
        char* punct = strchr(after, '.');
        if (punct) *punct = '\0';

        if (strlen(before) > 0 && strlen(after) > 0) {
            safe_strcpy(out[count].subject, before, sizeof(out[count].subject));
            safe_strcpy(out[count].predicate, "is_a", sizeof(out[count].predicate));
            safe_strcpy(out[count].object, after, sizeof(out[count].object));
            out[count].confidence = 0.9f;
            count++;
        }
    }

    char* means = strstr(copy, " means ");
    if (means && count < max) {
        int pre_len = (int)(means - copy);
        char before[48] = {0};
        strncpy(before, copy, (size_t)(pre_len < 48 ? pre_len : 47));
        before[47] = '\0';
        char* last_space = strrchr(before, ' ');
        if (last_space) safe_strcpy(before, last_space + 1, sizeof(before));

        if (strlen(before) > 0) {
            safe_strcpy(out[count].subject, before, sizeof(out[count].subject));
            safe_strcpy(out[count].predicate, "means", sizeof(out[count].predicate));
            safe_strcpy(out[count].object, means + 7, sizeof(out[count].object));
            out[count].confidence = 0.8f;
            count++;
        }
    }

    return count;
}

void semantic_analyze(const char* input, semantic_analysis* out) {
    if (!input || !out) return;
    memset(out, 0, sizeof(*out));

    out->intent = semantic_detect_intent(input);
    out->triple_count = semantic_extract_triples(input, out->triples, MAX_TRIPLES);

    int len = (int)strlen(input);
    if (len > 0 && input[len-1] == '?') out->is_question = 1;

    char low[512];
    safe_strcpy(low, input, sizeof(low));
    lower_str(low);

    if (strstr(low, "not") || strstr(low, "n't") || strstr(low, "never")) {
        out->has_negation = 1;
    }

    char copy[512];
    safe_strcpy(copy, input, sizeof(copy));
    char* tok = strtok(copy, " \t\n.,!?;:\"'()");
    while (tok && out->word_count < MAX_ANALYSIS_WORDS) {
        lower_str(tok);
        safe_strcpy(out->words[out->word_count], tok, MAX_TERM_LEN);
        out->word_count++;
        tok = strtok(NULL, " \t\n.,!?;:\"'()");
    }

    for (int w = 0; w < out->word_count; w++) {
        if (!is_stop(out->words[w]) && strlen(out->words[w]) > 1) {
            safe_strcpy(out->focus, out->words[w], sizeof(out->focus));
            break;
        }
    }

    if (out->triple_count > 0) {
        safe_strcpy(out->topic, out->triples[0].subject, sizeof(out->topic));
    }
}

void semantic_feed_web(const semantic_analysis* analysis) {
    if (!analysis) return;
    for (int t = 0; t < analysis->triple_count; t++) {
        const semantic_triple* tr = &analysis->triples[t];
        int si = semantic_web_get_or_create(tr->subject);
        int oi = semantic_web_get_or_create(tr->object);
        if (strcmp(tr->predicate, "causes") == 0 || strcmp(tr->predicate, "leads_to") == 0) {
            semantic_web_link(si, oi, link_causes);
            semantic_web_link(oi, si, link_causes);
        } else if (strcmp(tr->predicate, "is_a") == 0) {
            semantic_web_link(si, oi, link_is_a);
            semantic_web_link(oi, si, link_is_a);
        } else if (strcmp(tr->predicate, "means") == 0) {
            semantic_web_add_definition(si, tr->object);
        } else {
            semantic_web_link(si, oi, link_related);
            semantic_web_link(oi, si, link_related);
        }
    }
}
