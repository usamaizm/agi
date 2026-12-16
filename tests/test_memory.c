#include "memory.h"

#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <limits.h>
#include <string.h>

int main(void) {
    assert(memory_save(NULL, "tests/.invalid") == AGI_ERR_INVALID);
    assert(memory_save(NULL, "") == AGI_ERR_INVALID);
    assert(memory_load(NULL, "tests/.invalid") == AGI_ERR_INVALID);
    MemoryState memory;
    memory_init(NULL);
    memory_init(&memory);

    assert(!memory_store(NULL, "fact", MEMORY_STM, 0.5f));
    assert(!memory_store(&memory, NULL, MEMORY_STM, 0.5f));
    assert(!memory_store(&memory, "", MEMORY_STM, 0.5f));
    assert(!memory_store(&memory, "bad type", (MemoryType)99, 0.5f));
    assert(!memory_store(&memory, "nan", MEMORY_STM, NAN));

    assert(memory_store(&memory, "the sky is blue", MEMORY_STM, 0.8f));
    assert(memory.stm_count == 1 && memory.ltm_count == 0);
    MemoryItem* item = memory_retrieve(&memory, "sky");
    assert(item != NULL);
    assert(strcmp(item->content, "the sky is blue") == 0);
    assert(item->access_count == 1);
    assert(memory_retrieve(&memory, NULL) == NULL);

    /* Retrieval ranks all matches, preferring an exact match over a
       longer substring match regardless of insertion order. */
    assert(memory_store(&memory, "sky", MEMORY_STM, 0.1f));
    memory.items[0].importance = 1.0f;
    memory.items[0].type = MEMORY_LTM;
    memory.stm_count--;
    memory.ltm_count++;
    memory.items[0].access_count = INT_MAX;
    MemoryItem* exact = memory_retrieve(&memory, "sky");
    assert(exact != NULL && strcmp(exact->content, "sky") == 0);

    /* A more important, durable matching memory outranks a weak one. */
    memory_init(&memory);
    assert(memory_store(&memory, "blue sky observed", MEMORY_STM, 0.1f));
    assert(memory_store(&memory, "blue sky observed twice", MEMORY_LTM, 0.95f));
    MemoryItem* ranked = memory_retrieve(&memory, "blue sky");
    assert(ranked != NULL);
    assert(strcmp(ranked->content, "blue sky observed twice") == 0);

    memory_init(&memory);
    assert(memory_store(&memory, "the sky is blue", MEMORY_STM, 0.8f));
    item = memory_retrieve(&memory, "sky");
    assert(item != NULL);
    assert(strcmp(item->content, "the sky is blue") == 0);
    assert(item->access_count == 1);

    /* Re-storing an existing item updates it rather than duplicating it. */
    memory_update_time(&memory, 42);
    assert(memory_store(&memory, "the sky is blue", MEMORY_LTM, 1.5f));
    assert(memory.stm_count == 0 && memory.ltm_count == 1);
    assert(memory.items[0].importance == 1.0f);
    assert(memory.items[0].timestamp == 42);
    assert(memory_retrieve(&memory, "the sky")->access_count == 2);

    assert(memory_store(&memory, "short-term low importance", MEMORY_STM, 0.2f));
    assert(memory_store(&memory, "short-term high importance", MEMORY_STM, 0.9f));
    memory_consolidate(&memory);
    assert(memory.stm_count == 1);
    assert(memory.ltm_count == 2);

    memory_forget(&memory, 0);
    assert(memory.stm_count == 1 && memory.ltm_count == 1);
    memory_forget(&memory, 0);
    memory_forget(NULL, 0);
    memory_forget(&memory, -1);
    memory_forget(&memory, MAX_MEMORIES);
    assert(memory.stm_count == 1 && memory.ltm_count == 1);

    memory_init(&memory);
    for (int i = 0; i < MAX_MEMORIES; ++i) {
        char value[32];
        snprintf(value, sizeof(value), "fact-%d", i);
        assert(memory_store(&memory, value, MEMORY_STM, 0.5f));
    }
    assert(memory.stm_count == MAX_MEMORIES);
    assert(!memory_store(&memory, "capacity exceeded", MEMORY_STM, 0.5f));

    const char* path = "tests/.memory_test.dat";
    assert(memory_save(&memory, path) == AGI_OK);
    MemoryState restored;
    memory_init(&restored);
    assert(memory_load(&restored, path) == AGI_OK);
    assert(restored.current_time == memory.current_time);
    assert(restored.stm_count == memory.stm_count);
    assert(restored.ltm_count == memory.ltm_count);
    assert(strcmp(restored.items[0].content, memory.items[0].content) == 0);

    /* Replacing an existing snapshot must leave a complete readable file. */
    MemoryState replacement;
    memory_init(&replacement);
    assert(memory_store(&replacement, "replacement snapshot", MEMORY_LTM, 0.9f));
    assert(memory_save(&replacement, path) == AGI_OK);
    memory_init(&restored);
    assert(memory_load(&restored, path) == AGI_OK);
    assert(restored.stm_count == 0 && restored.ltm_count == 1);
    assert(strcmp(restored.items[0].content, "replacement snapshot") == 0);

    /* Memory v2: wall_time + source_assertion_id round-trip, and a v1
     * file still loads with the new fields defaulted. */
    memory_init(&memory);
    assert(memory_store_with_assertion(&memory, "linked fact", MEMORY_STM, 0.7f, 42));
    assert(memory_store(&memory, "plain fact", MEMORY_LTM, 0.5f));
    assert(memory.items[0].source_assertion_id == 42);
    assert(memory.items[0].wall_time > 0);
    assert(memory.items[1].source_assertion_id == -1);
    assert(memory.items[1].wall_time > 0);
    memory_update_time(&memory, 7);
    assert(memory_store(&memory, "plain fact", MEMORY_LTM, 0.5f));
    assert(memory.items[1].timestamp == 7);
    assert(memory.items[1].wall_time > 0);
    assert(memory_save(&memory, path) == AGI_OK);
    memory_init(&restored);
    assert(memory_load(&restored, path) == AGI_OK);
    assert(restored.stm_count == 1 && restored.ltm_count == 1);
    assert(restored.items[0].source_assertion_id == 42);
    assert(restored.items[0].wall_time == memory.items[0].wall_time);
    assert(restored.items[1].source_assertion_id == -1);
    assert(restored.items[1].wall_time == memory.items[1].wall_time);

    /* The cycle timestamp and the wall clock are different clocks:
     * timestamp is the memory_run cycle count, wall_time is time(). */
    assert(restored.items[1].timestamp == 7);
    assert(restored.items[1].wall_time > 1000000000);

    /* Forgetting by assertion removes only the linked items. */
    assert(memory_forget_by_assertion(&restored, 42) == 1);
    assert(restored.stm_count == 0 && restored.ltm_count == 1);
    assert(memory_retrieve(&restored, "linked fact") == NULL);
    assert(memory_retrieve(&restored, "plain fact") != NULL);
    assert(memory_forget_by_assertion(&restored, 42) == 0);
    assert(memory_forget_by_assertion(NULL, 42) == 0);
    assert(memory_forget_by_assertion(&restored, 0) == 0);
    assert(!memory_store_with_assertion(&restored, "x", MEMORY_STM, 0.5f, -1));
    assert(!memory_store_with_assertion(&restored, "x", MEMORY_STM, 0.5f, 0));

    /* A v1 file loads: wall_time defaults to 0, link to -1. */
    const char* v1_path = "tests/.memory_v1_test.dat";
    FILE* v1_file = fopen(v1_path, "w");
    assert(v1_file != NULL);
    assert(fputs("AGI_MEMORY 1\n0\n1\n0 0.5 0 0 4\ntest\n", v1_file) >= 0);
    assert(fclose(v1_file) == 0);
    memory_init(&restored);
    assert(memory_load(&restored, v1_path) == AGI_OK);
    assert(restored.stm_count == 1 && restored.ltm_count == 0);
    assert(strcmp(restored.items[0].content, "test") == 0);
    assert(restored.items[0].wall_time == 0);
    assert(restored.items[0].source_assertion_id == -1);
    remove(v1_path);

    assert(memory_load(&restored, "") == AGI_ERR_INVALID);

    const char* corrupt_path = "tests/.memory_corrupt_test.dat";
    FILE* corrupt_file = fopen(corrupt_path, "wb");
    assert(corrupt_file != NULL);
    assert(fputs("not a memory snapshot\\n", corrupt_file) >= 0);
    assert(fclose(corrupt_file) == 0);
    assert(memory_load(&restored, corrupt_path) == AGI_ERR_IO);
    remove(corrupt_path);

    assert(memory_load(&restored, "tests/.missing_memory_file") == AGI_ERR_NOT_FOUND);
    remove(path);
    return 0;
}
