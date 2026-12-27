/* test_persistence_durability.c — BG lane: wm/episodic/counterfactual
 * saves are atomic and durable: temp file + checked writes + fsync +
 * rename + parent-dir fsync. A rejected save leaves the previous
 * file byte-for-byte untouched and no temp file behind. */
#include "../persistence.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Init stubs: load paths call these; zeroing is the contract the
 * round-trip assertions rely on. Avoids dragging the fabric in. */
void working_memory_init(void* s) { memset(s, 0, sizeof(WorkingMemory)); }
void episodic_memory_init(void* s) { memset(s, 0, sizeof(EpisodicMemoryState)); }
void counter_factual_init(void* s) { memset(s, 0, sizeof(CounterFactualState)); }

static char* slurp(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* buf = malloc((size_t)n + 1);
    assert(buf);
    assert(fread(buf, 1, (size_t)n, f) == (size_t)n);
    buf[n] = '\0';
    fclose(f);
    return buf;
}

static int exists(const char* path) {
    FILE* f = fopen(path, "rb");
    if (f) fclose(f);
    return f != NULL;
}

int main(void) {
    const char* wm_path = "test_bg_wm.dat";
    const char* em_path = "test_bg_episodes.dat";
    const char* cf_path = "test_bg_counterfactuals.dat";
    remove(wm_path); remove(em_path); remove(cf_path);

    WorkingMemory wm;
    memset(&wm, 0, sizeof(wm));
    wm.chunk_count = 1;
    strcpy(wm.chunks[0].name, "alpha");
    wm.chunks[0].activation = 0.5f;
    assert(wm_save(&wm, wm_path) == 0);
    assert(!exists("test_bg_wm.dat.tmp"));
    char* before = slurp(wm_path);
    assert(before && strstr(before, "alpha"));

    WorkingMemory back;
    memset(&back, 0, sizeof(back));
    assert(wm_load(&back, wm_path) == 0);
    assert(back.chunk_count == 1 && strcmp(back.chunks[0].name, "alpha") == 0);

    /* Invalid count: rejected before touching the destination. */
    wm.chunk_count = WM_MAX_CHUNKS + 1;
    assert(wm_save(&wm, wm_path) == -1);
    char* after = slurp(wm_path);
    assert(after && strcmp(before, after) == 0);
    assert(!exists("test_bg_wm.dat.tmp"));
    free(before); free(after);

    /* Save into a nonexistent directory fails, creates nothing. */
    wm.chunk_count = 1;
    assert(wm_save(&wm, "test_bg_no_such_dir/wm.dat") == -1);
    assert(!exists("test_bg_no_such_dir/wm.dat.tmp"));

    EpisodicMemoryState em;
    memset(&em, 0, sizeof(em));
    em.episode_count = 1;
    em.episodes[0].id = 7;
    strcpy(em.episodes[0].source, "test");
    strcpy(em.episodes[0].event, "durable");
    em.next_id = 8;
    assert(episodic_save(&em, em_path) == 0);
    assert(!exists("test_bg_episodes.dat.tmp"));
    EpisodicMemoryState em_back;
    memset(&em_back, 0, sizeof(em_back));
    assert(episodic_load(&em_back, em_path) == 0);
    assert(em_back.episode_count == 1 && em_back.episodes[0].id == 7);
    em.episode_count = -1;
    assert(episodic_save(&em, em_path) == -1);

    CounterFactualState cs;
    memset(&cs, 0, sizeof(cs));
    cs.scenario_count = 1;
    strcpy(cs.scenarios[0].antecedent, "a");
    strcpy(cs.scenarios[0].actual, "b");
    strcpy(cs.scenarios[0].imagined, "c");
    assert(counter_factual_save(&cs, cf_path) == 0);
    assert(!exists("test_bg_counterfactuals.dat.tmp"));
    CounterFactualState cs_back;
    memset(&cs_back, 0, sizeof(cs_back));
    assert(counter_factual_load(&cs_back, cf_path) == 0);
    assert(cs_back.scenario_count == 1 &&
           strcmp(cs_back.scenarios[0].imagined, "c") == 0);
    cs.scenario_count = COUNTER_FACTUAL_MAX_SCENARIOS + 1;
    assert(counter_factual_save(&cs, cf_path) == -1);

    /* Overwrite an existing destination (rename-over) works. */
    wm.chunk_count = 0;
    assert(wm_save(&wm, wm_path) == 0);
    memset(&back, 0, sizeof(back));
    assert(wm_load(&back, wm_path) == 0 && back.chunk_count == 0);

    remove(wm_path); remove(em_path); remove(cf_path);
    printf("test_persistence_durability: OK\n");
    return 0;
}
