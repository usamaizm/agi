/* Regression test for fix 3 (ltm_init header checks).
 *
 * DRAFT — prepared 2026-12-05, not yet compiled or run (build/test paused
 * pending Usama's go-ahead). Expected compile line once unblocked:
 *   cc -I. -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2 \
 *      tests/test_ltm_truncated.c long_term_memory.c resource.c \
 *      -o tests/test_ltm_truncated -lm -pthread
 * If resource.c pulls in more symbols, extend the link line until it builds;
 * that discovery is part of the first verification run.
 *
 * Cases (each starts from no ltm.dat; pool state only grows via successful
 * loads, and every case here loads zero records):
 *   A. No file            -> ltm_count() == 0
 *   B. 2-byte file        -> ltm_count() == 0   (the regression: old code read
 *                                                garbage header values)
 *   C. Header count=2, no records -> ltm_count() == 0
 *   D. Store one resource, save, file exists and is non-empty
 */
#include "long_term_memory.h"
#include "resource.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

static void write_bytes(const char* path, const void* data, size_t n) {
    FILE* f = fopen(path, "wb");
    if (!f) { perror("fopen"); exit(2); }
    if (n > 0 && fwrite(data, 1, n, f) != n) { perror("fwrite"); exit(2); }
    fclose(f);
}

int main(void) {
    /* A: no file */
    remove(LTM_FILE);
    ltm_init();
    CHECK(ltm_count() == 0);

    /* B: truncated header (2 bytes of the next_id int) */
    const unsigned char two_bytes[2] = {0x2A, 0x00};
    write_bytes(LTM_FILE, two_bytes, sizeof(two_bytes));
    ltm_init();
    CHECK(ltm_count() == 0);

    /* C: full header claiming 2 records, then EOF */
    int hdr[2] = {7, 2}; /* next_id, count */
    write_bytes(LTM_FILE, hdr, sizeof(hdr));
    ltm_init();
    CHECK(ltm_count() == 0);

    /* D: a malicious property count must be rejected before it can
     * drive an unbounded allocation or record-read loop. */
    {
        FILE* f = fopen(LTM_FILE, "wb");
        CHECK(f != NULL);
        if (f) {
            int next_id = 2, count = 1, ref_count = 0;
            int prop_count = INT_MAX, link_count = 0;
            uint32_t id = 1, type = RESOURCE_TYPE_FACT;
            float score = 0.5f;
            uint64_t created = 1, modified = 1;
            CHECK(fwrite(&next_id, sizeof(next_id), 1, f) == 1);
            CHECK(fwrite(&count, sizeof(count), 1, f) == 1);
            CHECK(fwrite(&id, sizeof(id), 1, f) == 1);
            CHECK(fwrite(&type, sizeof(type), 1, f) == 1);
            CHECK(fwrite(&score, sizeof(score), 1, f) == 1);
            CHECK(fwrite(&created, sizeof(created), 1, f) == 1);
            CHECK(fwrite(&modified, sizeof(modified), 1, f) == 1);
            CHECK(fwrite(&ref_count, sizeof(ref_count), 1, f) == 1);
            CHECK(fwrite(&prop_count, sizeof(prop_count), 1, f) == 1);
            CHECK(fwrite(&link_count, sizeof(link_count), 1, f) == 1);
            CHECK(fclose(f) == 0);
        }
        CHECK(ltm_reload() == AGI_ERR_IO);
        CHECK(ltm_count() == 0);
    }

    /* E: reject ID-counter exhaustion without signed overflow. */
    {
        int exhausted_header[2] = {INT_MAX, 0};
        write_bytes(LTM_FILE, exhausted_header, sizeof(exhausted_header));
        CHECK(ltm_reload() == AGI_OK);
        CHECK(ltm_next_id() == INT_MAX);
        resource* exhausted = resource_alloc(RESOURCE_TYPE_FACT);
        CHECK(exhausted != NULL);
        if (exhausted) {
            CHECK(ltm_store(exhausted) == -1);
            CHECK(ltm_count() == 0);
            resource_free(exhausted);
        }
    }

    /* F: store + save round-trip produces a non-empty file */
    remove(LTM_FILE);
    resource* r = resource_alloc(RESOURCE_TYPE_FACT);
    CHECK(r != NULL);
    if (r) {
        CHECK(resource_set_prop(r, "subject", "test") == 0 ||
              resource_get_prop(r, "subject") != NULL);
        int stored_id = ltm_store(r);
        CHECK(stored_id > 0);
        CHECK(ltm_store(ltm_load((uint32_t)stored_id)) == stored_id);
        ltm_save();
        FILE* f = fopen(LTM_FILE, "rb");
        CHECK(f != NULL);
        if (f) {
            fseek(f, 0, SEEK_END);
            CHECK(ftell(f) > (long)sizeof(hdr));
            fclose(f);
        }
    }
    remove(LTM_FILE);

    if (failures) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    printf("test_ltm_truncated: all checks passed\n");
    return 0;
}
