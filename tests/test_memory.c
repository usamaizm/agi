#include "memory.h"

#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <limits.h>
#include <string.h>

int main(void) {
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
    assert(memory_save(&memory, path) == 0);
    MemoryState restored;
    memory_init(&restored);
    assert(memory_load(&restored, path) == 0);
    assert(restored.current_time == memory.current_time);
    assert(restored.stm_count == memory.stm_count);
    assert(restored.ltm_count == memory.ltm_count);
    assert(strcmp(restored.items[0].content, memory.items[0].content) == 0);

    /* Replacing an existing snapshot must leave a complete readable file. */
    MemoryState replacement;
    memory_init(&replacement);
    assert(memory_store(&replacement, "replacement snapshot", MEMORY_LTM, 0.9f));
    assert(memory_save(&replacement, path) == 0);
    memory_init(&restored);
    assert(memory_load(&restored, path) == 0);
    assert(restored.stm_count == 0 && restored.ltm_count == 1);
    assert(strcmp(restored.items[0].content, "replacement snapshot") == 0);

    assert(memory_load(&restored, "tests/.missing_memory_file") == -1);
    remove(path);
    return 0;
}
