#include "episodic_memory.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    EpisodicMemoryState memory = {0};
    int ids[4] = {0};

    episodic_memory_init(&memory);
    int retired_id = episodic_memory_record(
        &memory, "history", "obsolete memory", 0.01f);
    int retained_id = episodic_memory_record(
        &memory, "science", "gravity event", 0.9f);
    assert(retired_id > 0 && retained_id > retired_id);
    assert(memory.episode_count == 2);

    /* Compaction makes the retained entry's array index differ from its ID. */
    episodic_memory_forget(&memory, 0.05f);
    assert(memory.episode_count == 1);
    assert(memory.episodes[0].id == retained_id);
    assert(retained_id != 0);

    int count = episodic_memory_recall_by_similarity(
        &memory, "gravity", ids, 4);
    assert(count == 1);
    assert(ids[0] == retained_id);

    const EpisodicMemoryEntry* recalled = episodic_memory_get(&memory, ids[0]);
    assert(recalled != NULL);
    assert(strcmp(recalled->event, "gravity event") == 0);

    count = episodic_memory_recall_temporal_cluster(
        &memory, 3600, ids, 4);
    assert(count == 1);
    assert(ids[0] == retained_id);
    assert(episodic_memory_get(&memory, ids[0]) != NULL);

    puts("test_episodic_recall: OK");
    return 0;
}
