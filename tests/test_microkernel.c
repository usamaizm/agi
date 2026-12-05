#include "microkernel.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int handled_messages = 0;

static int handle_message(const Message* message) {
    assert(message != NULL);
    assert(message->type == MSG_REQUEST);
    assert(message->size == sizeof("hello"));
    assert(strcmp(message->data, "hello") == 0);
    handled_messages++;
    return 0;
}

int main(void) {
    assert(microkernel_init() == 0);

    MicrokernelModule module = {0};
    module.handle_message = handle_message;
    assert(microkernel_register_module("receiver", &module) >= 0);
    assert(microkernel_register_module("receiver", &module) == -1);

    assert(microkernel_send(-1, "receiver", "hello", sizeof("hello"), MSG_REQUEST) == 0);
    assert(microkernel_poll_once(0) == 0);
    assert(handled_messages == 1);

    assert(microkernel_unregister_module("receiver") == 0);
    assert(microkernel_module_count() == 0);
    assert(microkernel_get_port("receiver") == -1);
    assert(microkernel_unregister_module("receiver") == -1);
    assert(microkernel_register_module("receiver", &module) >= 0);
    assert(microkernel_module_count() == 1);
    assert(microkernel_send(-1, "receiver", "hello", sizeof("hello"), MSG_REQUEST) == 0);
    assert(microkernel_poll_once(0) == 0);
    assert(handled_messages == 2);

    for (int i = 0; i < 280; i++) {
        char name[32];
        snprintf(name, sizeof(name), "inventory_%03d", i);
        assert(microkernel_register_module(name, &module) >= 0);
    }

    assert(microkernel_module_count() == 281);
    assert(strcmp(microkernel_module_name(280), "inventory_279") == 0);
    assert(microkernel_module_name(281) == NULL);

    /* Reinitialization must release the old port wait handles and reset state. */
    assert(microkernel_init() == 0);
    assert(microkernel_module_count() == 0);
    microkernel_shutdown();
    return 0;
}
