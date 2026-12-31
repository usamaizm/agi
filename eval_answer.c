#include "eval_answer.h"
#include "memory_safety.h"

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define EVAL_ANSWER_MAX_TOKENS 16
#define EVAL_ANSWER_TOKEN_MAX 64

int eval_answer_init(EvalAnswerContext* ctx, ReasoningState* reasoning) {
    if (!ctx) return -1;
    memset(ctx, 0, sizeof(*ctx));
    ctx->reasoning = reasoning;
    if (reasoning && reasoning->deduction_threshold == 0.0f &&
        reasoning->hypothesis_count == 0 &&
        reasoning->total_reasonings == 0)
        reasoning_init(reasoning);
    return 0;
}

/* Split the prompt into whitespace tokens with surrounding
 * punctuation stripped. Returns the token count, or -1 when the
 * prompt is empty/oversize (caller abstains). The yes/no marker
 * token itself is kept so the parser can require it. */
static int tokenize(const char* prompt,
                    char tokens[][EVAL_ANSWER_TOKEN_MAX]) {
    int count = 0;
    const char* p = prompt;
    if (!prompt || strlen(prompt) >= 512) return -1;
    while (*p) {
        const char* start;
        size_t len;
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;
        start = p;
        while (*p && !isspace((unsigned char)*p)) p++;
        len = (size_t)(p - start);
        while (len > 0 && strchr("?.,;:!\"'()[]", start[len - 1])) len--;
        while (len > 0 && strchr("\"'([", start[0])) {
            start++;
            len--;
        }
        if (len == 0) continue;
        if (count >= EVAL_ANSWER_MAX_TOKENS ||
            len >= EVAL_ANSWER_TOKEN_MAX)
            return -1;
        memcpy(tokens[count], start, len);
        tokens[count][len] = '\0';
        count++;
    }
    return count;
}

static int token_is(const char* token, const char* word) {
    size_t i;
    if (strlen(token) != strlen(word)) return 0;
    for (i = 0; word[i]; i++) {
        if (tolower((unsigned char)token[i]) != word[i]) return 0;
    }
    return 1;
}

static int is_article(const char* token) {
    return token_is(token, "a") || token_is(token, "an") ||
           token_is(token, "the");
}

/* Parse a structured yes/no claim. On success fills subject /
 * predicate / object and returns 1; otherwise 0 (abstain).
 * A trailing "yes/no" marker token is required and removed
 * before matching, so open questions never parse. */
static int parse_claim_text(const char* prompt, char* subject, char* predicate,
                       char* object) {
    char tokens[EVAL_ANSWER_MAX_TOKENS][EVAL_ANSWER_TOKEN_MAX];
    int n = tokenize(prompt, tokens);
    const char* s = NULL;
    const char* pred = NULL;
    const char* o = NULL;

    if (n < 4) return 0;
    if (!token_is(tokens[n - 1], "yes/no")) return 0;
    n--; /* drop the marker; match the claim proper */

    if (n == 4 && token_is(tokens[0], "is") && is_article(tokens[2])) {
        s = tokens[1]; pred = "is_a"; o = tokens[3];
    } else if (n == 4 && token_is(tokens[0], "is")) {
        s = tokens[1]; pred = tokens[2]; o = tokens[3];
    } else if (n == 4 && token_is(tokens[0], "are") &&
               token_is(tokens[1], "all")) {
        s = tokens[2]; pred = "is_a"; o = tokens[3];
    } else if (n == 6 && token_is(tokens[0], "can") &&
               is_article(tokens[1]) && token_is(tokens[3], "be") &&
               is_article(tokens[4])) {
        s = tokens[2]; pred = "is_a"; o = tokens[5];
    } else if (n == 3 && token_is(tokens[0], "is")) {
        s = tokens[1]; pred = "is_a"; o = tokens[2];
    } else if (n == 4 && token_is(tokens[0], "does")) {
        s = tokens[1]; pred = tokens[2]; o = tokens[3];
    } else if (n == 3) {
        s = tokens[0]; pred = tokens[1]; o = tokens[2];
    } else {
        return 0;
    }
    if (strlen(s) >= EVAL_ANSWER_TOKEN_MAX ||
        strlen(pred) >= 32 || strlen(o) >= EVAL_ANSWER_TOKEN_MAX)
        return 0;
    safe_strcpy(subject, s, sizeof(subject));
    safe_strcpy(predicate, pred, sizeof(predicate));
    safe_strcpy(object, o, sizeof(object));
    return 1;
}


/* A prompt may state premises before the question ("... . Is X
 * before Z? yes/no"). Premises are never entered into the store;
 * only the final question sentence is parsed and consulted. */
static int parse_claim(const char* prompt, char* subject, char* predicate,
                       char* object) {
    const char* tail;
    const char* scan;
    if (parse_claim_text(prompt, subject, predicate, object)) return 1;
    tail = NULL;
    for (scan = prompt; scan[0] && scan[1]; scan++) {
        if (scan[0] == '.' && scan[1] == ' ') tail = scan + 2;
    }
    if (!tail || tail == prompt) return 0;
    return parse_claim_text(tail, subject, predicate, object);
}

const char* eval_answer_reasoning(void* ctx_ptr, const char* family,
                                  const char* prompt) {
    EvalAnswerContext* ctx = (EvalAnswerContext*)ctx_ptr;
    char subject[EVAL_ANSWER_TOKEN_MAX];
    char predicate[32];
    char object[EVAL_ANSWER_TOKEN_MAX];
    char negated[40];
    ReasoningAnswer answer;
    (void)family;

    if (!ctx) return NULL;
    ctx->prompts++;
    if (!ctx->reasoning || !prompt ||
        !parse_claim(prompt, subject, predicate, object)) {
        ctx->abstained++;
        return NULL;
    }
    ctx->parsed++;

    /* Claim first: direct ACCEPTED consult, then an ACCEPTED-only
     * transitive chain for is_a/causes. Verified means support
     * from ACCEPTED assertions met the deduction threshold with
     * no material contradiction; premise_count > 0 is required
     * so a verdict never rests on no premises. */
    ctx->consulted++;
    if (reasoning_consult_query(ctx->reasoning, subject, predicate,
                                object, &answer) == 0 &&
        answer.verified && answer.premise_count > 0) {
        ctx->answered_yes++;
        return "yes";
    }
    if (strcmp(predicate, "is_a") == 0 ||
        strcmp(predicate, "causes") == 0) {
        ReasoningChainAnswer chain;
        ctx->consulted++;
        if (reasoning_consult_chain(ctx->reasoning, subject, predicate,
                                    object, REASONING_CHAIN_MAX_HOPS,
                                    &chain) == 0 &&
            chain.found && chain.verified && chain.hop_count > 0) {
            ctx->answered_yes++;
            return "yes";
        }
    }

    /* "No" only from a verified explicit negation in ACCEPTED
     * assertions -- never from absence of support. */
    snprintf(negated, sizeof(negated), "NOT %s", predicate);
    ctx->consulted++;
    if (reasoning_consult_query(ctx->reasoning, subject, negated,
                                object, &answer) == 0 &&
        answer.verified && answer.premise_count > 0) {
        ctx->answered_no++;
        return "no";
    }

    ctx->abstained++;
    return NULL;
}
