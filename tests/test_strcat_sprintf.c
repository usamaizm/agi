/* Strcat/sprintf cleanup: safe_strcat contract and the semantics
 * triple-join regression. The third argument of safe_strcat is the
 * total destination size; semantics.c previously passed the
 * remaining space, which silently dropped the third triple once
 * the buffer was more than half full. */
#include "memory_safety.h"
#include "semantics.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

static void fill_term(char* dst, size_t size, char c, const char* tag)
{
    memset(dst, c, size - 1);
    dst[size - 1] = '\0';
    memcpy(dst, tag, strlen(tag));
}

int main(void)
{
    /* Exact fit and truncation stay NUL-terminated in bounds. */
    char buf[8] = "abc";
    safe_strcat(buf, "defg", sizeof(buf));
    CHECK(strcmp(buf, "abcdefg") == 0);
    safe_strcat(buf, "hij", sizeof(buf));
    CHECK(strcmp(buf, "abcdefg") == 0);

    char small[5] = "ab";
    safe_strcat(small, "cdef", sizeof(small));
    CHECK(strcmp(small, "abcd") == 0);

    /* Unterminated destination: left untouched, never read past
     * dest_size looking for a terminator. */
    char raw[4] = { 'w', 'x', 'y', 'z' };
    safe_strcat(raw, "a", sizeof(raw));
    CHECK(memcmp(raw, "wxyz", 4) == 0);

    /* NULL / zero-size are no-ops. */
    CHECK(safe_strcat(NULL, "a", 4) == NULL);
    char empty[1] = "";
    safe_strcat(empty, "a", 0);
    CHECK(empty[0] == '\0');
    safe_strcat(empty, NULL, sizeof(empty));
    CHECK(empty[0] == '\0');

    /* Regression: three long triples must all survive the join.
     * Each part is ~122 chars; with the remaining-space misuse the
     * third triple was dropped entirely. */
    semantics_init();
    semantic_analysis analysis;
    memset(&analysis, 0, sizeof(analysis));
    analysis.intent = intent_statement;
    analysis.triple_count = 3;
    const char tags[3][4] = { "ONE", "TWO", "SIX" };
    for (int t = 0; t < 3; t++) {
        fill_term(analysis.triples[t].subject,
                  sizeof(analysis.triples[t].subject),
                  (char)('a' + t), tags[t]);
        fill_term(analysis.triples[t].predicate,
                  sizeof(analysis.triples[t].predicate),
                  (char)('p' + t), "");
        fill_term(analysis.triples[t].object,
                  sizeof(analysis.triples[t].object),
                  (char)('x' + t), "");
    }
    char meaning[MAX_MEANING_LEN] = {0};
    semantics_process(&analysis, meaning, (int)sizeof(meaning));
    CHECK(strstr(meaning, "ONE") != NULL);
    CHECK(strstr(meaning, "TWO") != NULL);
    CHECK(strstr(meaning, "SIX") != NULL);
    CHECK(strstr(meaning, "; ") != NULL);

    /* Non-positive meaning size is rejected, not cast to a huge
     * size_t. */
    char guard[4] = "abc";
    semantics_process(&analysis, guard, 0);
    CHECK(strcmp(guard, "abc") == 0);
    semantics_process(&analysis, guard, -8);
    CHECK(strcmp(guard, "abc") == 0);

    if (failures) {
        printf("test_strcat_sprintf: %d failure(s)\n", failures);
        return 1;
    }
    printf("test_strcat_sprintf: OK\n");
    return 0;
}
