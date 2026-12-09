#include "shared_memory.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    SharedMemoryHandle writer = {0, 0}, reader = {0, 0};
    const char payload[] = "shared module state";
    char received[sizeof(payload)] = {0};

    assert(shared_memory_create("agi.test.region", 128, &writer) == AGI_OK);
    assert(shared_memory_open("agi.test.region", &reader) == AGI_OK);
    assert(shared_memory_size(writer) == 128);
    assert(shared_memory_write(writer, 8, payload, sizeof(payload)) == AGI_OK);
    assert(shared_memory_read(reader, 8, received, sizeof(received)) == AGI_OK);
    assert(memcmp(received, payload, sizeof(payload)) == 0);
    assert(shared_memory_write(writer, 120, payload, sizeof(payload)) == AGI_ERR_INVALID);
    assert(shared_memory_unlink("agi.test.region") == AGI_OK);
    assert(shared_memory_open("agi.test.region", &reader) == AGI_ERR_NOT_FOUND);
    assert(shared_memory_read(writer, 8, received, sizeof(received)) == AGI_OK);
    assert(shared_memory_close(&writer) == AGI_OK);
    assert(shared_memory_close(&reader) == AGI_OK);
    assert(shared_memory_close(&reader) == AGI_ERR_STATE);

    puts("test_shared_memory: OK");
    return 0;
}
