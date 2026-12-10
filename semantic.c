#include "semantic.h"
#include "semantic_web.h"
#include "knowledge_graph.h"
#include "memory_safety.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>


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

/* Finding (6) — word-boundary, per-clause negation. The old whole-string
 * strstr("not") matched "notable" and negated every extracted triple.
 * A negation word only negates its own clause: the clause is the span
 * between separators (",;.!?" or " and "/" but "/" or ") around the
 * pattern match, and only a standalone "not"/"never" or a word ending
 * in "n't" ("don't", "isn't") counts. The extractor works on a
 * lowercased copy, so these comparisons are lowercase-only. */
static int token_is_negation(const char* tok, size_t len) {
    if (len == 3 && (strncmp(tok, "not", 3) == 0 ||
                     strncmp(tok, "n't", 3) == 0)) return 1;
    if (len == 5 && strncmp(tok, "never", 5) == 0) return 1;
    if (len > 3 && strncmp(tok + len - 3, "n't", 3) == 0) return 1;
    return 0;
}

static int span_has_negation(const char* start, const char* end) {
    const char* p = start;
    while (p < end) {
        while (p < end && !isalnum((unsigned char)*p) && *p != '\'') ++p;
        const char* w = p;
        while (p < end && (isalnum((unsigned char)*p) || *p == '\'')) ++p;
        if (p > w && token_is_negation(w, (size_t)(p - w))) return 1;
    }
    return 0;
}

/* Start of the clause containing `pos`: just after the previous clause
 * separator, or the string start. */
static const char* clause_start(const char* begin, const char* pos) {
    const char* start = begin;
    for (const char* p = begin; p < pos; ++p) {
        if (*p == ',' || *p == ';' || *p == '.' || *p == '!' || *p == '?')
            start = p + 1;
        else if (p + 5 <= pos && strncmp(p, " and ", 5) == 0)
            start = p + 5;
        else if (p + 5 <= pos && strncmp(p, " but ", 5) == 0)
            start = p + 5;
        else if (p + 4 <= pos && strncmp(p, " or ", 4) == 0)
            start = p + 4;
    }
    return start;
}

/* End of the clause containing `pos`: the next clause separator at or
 * after `pos`, or the string end. */
static const char* clause_end(const char* pos) {
    for (const char* p = pos; *p; ++p) {
        if (*p == ',' || *p == ';' || *p == '.' || *p == '!' || *p == '?')
            return p;
        if (strncmp(p, " and ", 5) == 0) return p;
        if (strncmp(p, " but ", 5) == 0) return p;
        if (strncmp(p, " or ", 4) == 0) return p;
    }
    return pos + strlen(pos);
}

int semantic_extract_triples(const char* input, semantic_triple* out, int max) {
    if (!input || !out || max < 1) return 0;
    char copy[512];
    safe_strcpy(copy, input, sizeof(copy));
    lower_str(copy);

    int count = 0;

    /* "cause" (plural) as well as "causes": "dogs do not cause floods"
     * is a real causes claim, and the negation test expects the triple
     * (subject "not", per the extractor's last-word rule). The pattern
     * stays word-bounded by its leading and trailing spaces, so
     * "because" does not match. */
    char* cause = strstr(copy, " causes ");
    int cause_len = 8;
    if (!cause) {
        cause = strstr(copy, " cause ");
        cause_len = 7;
    }
    if (cause && count < max) {
        int pre_len = (int)(cause - copy);
        char before[48] = {0};
        strncpy(before, copy, (size_t)(pre_len < 48 ? pre_len : 47));
        before[47] = '\0';
        char* last_space = strrchr(before, ' ');
        if (last_space) safe_strcpy(before, last_space + 1, sizeof(before));

        char after[48] = {0};
        safe_strcpy(after, cause + cause_len, sizeof(after));
        char* space = strchr(after, ' ');
        if (space) *space = '\0';
        char* punct = strchr(after, '.');
        if (punct) *punct = '\0';

        if (strlen(before) > 0 && strlen(after) > 0) {
            safe_strcpy(out[count].subject, before, sizeof(out[count].subject));
            safe_strcpy(out[count].predicate, "causes", sizeof(out[count].predicate));
            safe_strcpy(out[count].object, after, sizeof(out[count].object));
            out[count].confidence = 0.9f;
            out[count].negated = span_has_negation(clause_start(copy, cause),
                                                   clause_end(cause));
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
            out[count].negated = span_has_negation(clause_start(copy, leads),
                                                   clause_end(leads));
            count++;
        }
    }

    /* Finding (6) follow-up: "is not a/an" is a negated is_a claim and
     * must be extracted as a negated triple, not skipped. The extractor
     * previously matched only " is a " / " is an ", so "snow is not a
     * precipitation" produced no triple at all. Prefer the earliest
     * is_a occurrence in the string, affirmed or negated. */
    char* is_a = strstr(copy, " is a ");
    if (!is_a) is_a = strstr(copy, " is an ");
    char* is_not_a = strstr(copy, " is not a ");
    if (!is_not_a) is_not_a = strstr(copy, " is not an ");
    int is_a_negated = 0;
    if (is_not_a && (!is_a || is_not_a < is_a)) {
        is_a = is_not_a;
        is_a_negated = 1;
    }
    if (is_a && count < max) {
        int pre_len = (int)(is_a - copy);
        char before[48] = {0};
        strncpy(before, copy, (size_t)(pre_len < 48 ? pre_len : 47));
        before[47] = '\0';
        char* last_space = strrchr(before, ' ');
        if (last_space) safe_strcpy(before, last_space + 1, sizeof(before));

        const char* after_src;
        if (is_a_negated)
            after_src = is_a + (is_a[9] == 'n' ? 11 : 10);
        else
            after_src = is_a + (is_a[5] == 'n' ? 7 : 6);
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
            out[count].negated = is_a_negated ||
                span_has_negation(clause_start(copy, is_a),
                                  clause_end(is_a));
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
            out[count].negated = span_has_negation(clause_start(copy, means),
                                                   clause_end(means));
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

    /* Negation is recorded per triple by the extractor: only a
     * standalone "not"/"n't"/"never" negates, and only its own clause.
     * A negated claim is submitted to the canonical store as
     * "NOT <predicate>" and never becomes a web association (see
     * semantic_feed_web). has_negation summarizes whether any
     * extracted triple was negated. */
    for (int t = 0; t < out->triple_count; t++) {
        if (out->triples[t].negated) out->has_negation = 1;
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

/* Epistemic category for an extracted predicate (design §2.4):
 * is_a is formal, means is testimonial, causes/leads_to (and anything
 * else the extractor produces) is interpretive. The category is taken
 * from the base predicate, so a negated "NOT is_a" keeps its category. */
static AssertionCategory category_for_predicate(const char* predicate) {
    if (strcmp(predicate, "is_a") == 0) return ASSERT_FORMAL;
    if (strcmp(predicate, "means") == 0) return ASSERT_TESTIMONIAL;
    return ASSERT_INTERPRETIVE;
}

/* Submit one extracted triple to the canonical store as a PROPOSED
 * assertion with the extraction confidence. source_id is "terminal":
 * neither semantic_feed_web call site (language_run, semantics.c)
 * carries an origin string for the input line. Returns 0 on success,
 * -1 when the proposal was rejected. A failed proposal is reported on
 * stderr and never breaks the live language path: the caller still
 * writes the web link. */
static int submit_triple_proposal(const semantic_triple* tr) {
    char predicate[32];
    if (tr->negated) {
        safe_snprintf(predicate, sizeof(predicate), "NOT %s", tr->predicate);
    } else {
        safe_strcpy(predicate, tr->predicate, sizeof(predicate));
    }

    Assertion a;
    memset(&a, 0, sizeof(a));
    safe_strcpy(a.subject, tr->subject, sizeof(a.subject));
    safe_strcpy(a.predicate, predicate, sizeof(a.predicate));
    safe_strcpy(a.object, tr->object, sizeof(a.object));
    a.category = category_for_predicate(tr->predicate);
    a.source_type = SRC_TEXT_PARSE;
    safe_strcpy(a.source_id, "terminal", sizeof(a.source_id));
    safe_snprintf(a.method, sizeof(a.method), "pattern:%s", predicate);
    a.episode_id = -1;
    a.confidence = tr->confidence;
    a.status = ASSERT_PROPOSED;
    a.created_at = time(NULL);
    a.updated_at = a.created_at;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    a.premise_count = 0;
    a.derivation_method[0] = '\0';
    a.retraction_reason[0] = '\0';

    int64_t id = kg_assert_add(&a);
    if (id < 0) {
        fprintf(stderr,
                "[semantic] kg_assert_add failed for '%s %s %s' "
                "(confidence %.2f); canonical proposal dropped, web link kept.\n",
                tr->subject, predicate, tr->object, (double)tr->confidence);
        return -1;
    }
    return 0;
}

void semantic_feed_web(const semantic_analysis* analysis) {
    if (!analysis) return;
    for (int t = 0; t < analysis->triple_count; t++) {
        const semantic_triple* tr = &analysis->triples[t];

        /* Canonical mirror first: every extracted triple is proposed to
         * the canonical store with its extraction confidence. */
        (void)submit_triple_proposal(tr);

        /* A negated claim is not a learned association: no web link,
         * no definition, no nodes created for it. */
        if (tr->negated) continue;

        int si = semantic_web_get_or_create(tr->subject);
        int oi = semantic_web_get_or_create(tr->object);
        if (si < 0 || oi < 0) continue;
        if (strcmp(tr->predicate, "causes") == 0 || strcmp(tr->predicate, "leads_to") == 0) {
            /* Asymmetric: one direction only. The reverse edge is never
             * created (the old bidirectional link fed the closure a
             * reverse causal link for every extraction). */
            semantic_web_link(si, oi, link_causes);
        } else if (strcmp(tr->predicate, "is_a") == 0) {
            semantic_web_link(si, oi, link_is_a);
        } else if (strcmp(tr->predicate, "means") == 0) {
            semantic_web_add_definition(si, tr->object);
        } else {
            semantic_web_link(si, oi, link_related);
            semantic_web_link(oi, si, link_related);
        }
    }
}
