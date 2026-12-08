#include "shared_memory_os.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#ifndef _WIN32
#include <sys/wait.h>
#include <unistd.h>
#endif

int main(void) {
    SharedMemoryOsHandle owner = {0}, peer = {0};
    const char *name = "agi_test_cross_process";
    const char payload[] = "written by another process";
    char received[sizeof(payload)] = {0};

    (void)shared_memory_os_unlink(name);
    assert(shared_memory_os_create(name, 256, &owner) == AGI_OK);
    assert(shared_memory_os_size(&owner) == 256);
    assert(shared_memory_os_create(name, 16, &peer) == AGI_ERR_STATE);

#ifndef _WIN32
    {
        pid_t child = fork();
        int status = 0;
        assert(child >= 0);
        if (child == 0) {
            SharedMemoryOsHandle child_handle = {0};
            agi_status result = shared_memory_os_open(name, &child_handle);
            if (result != AGI_OK) _exit(10);
            memcpy(shared_memory_os_data(&child_handle), payload, sizeof(payload));
            if (shared_memory_os_close(&child_handle) != AGI_OK) _exit(11);
            _exit(0);
        }
        assert(waitpid(child, &status, 0) == child);
        assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    }
#else
    assert(shared_memory_os_open(name, &peer) == AGI_OK);
    memcpy(shared_memory_os_data(&peer), payload, sizeof(payload));
    assert(shared_memory_os_close(&peer) == AGI_OK);
#endif

    memcpy(received, shared_memory_os_data(&owner), sizeof(received));
    assert(memcmp(received, payload, sizeof(payload)) == 0);
#ifdef _WIN32
    /* Named Windows mappings disappear when the final handle closes. */
    assert(shared_memory_os_unlink(name) == AGI_ERR_STATE);
#else
    assert(shared_memory_os_unlink(name) == AGI_OK);
    assert(shared_memory_os_open(name, &peer) == AGI_ERR_NOT_FOUND);
#endif
    assert(shared_memory_os_close(&owner) == AGI_OK);
    assert(shared_memory_os_close(&owner) == AGI_ERR_STATE);
    puts("test_shared_memory_os: OK");
    return 0;
}
