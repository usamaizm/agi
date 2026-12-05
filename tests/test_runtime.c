#include "port.h"

#include <assert.h>
#include <string.h>

static PortManager manager;

int main(void) {
    port_manager_init(&manager);
    assert(port_wait(&manager, -1, NULL, 5) == -1);
    int sender = port_create(&manager, "sender");
    int receiver = port_create(&manager, "receiver");
    assert(sender == 0);
    assert(receiver == 1);
    assert(port_create(&manager, "receiver") == -1);

    const char payload[] = "persistent wakeup";
    assert(port_send(&manager, sender, receiver, payload, sizeof(payload), MSG_REQUEST) == 0);

    /* A notification sent before waiting must not be lost. */
    Message message;
    assert(port_wait(&manager, receiver, &message, 100) == 0);
    assert(message.from_port == sender);
    assert(message.to_port == receiver);
    assert(message.type == MSG_REQUEST);
    assert(message.size == sizeof(payload));
    assert(strcmp(message.data, payload) == 0);

    /* The global wait handle must also retain an early notification. */
    assert(port_send(&manager, sender, receiver, payload, sizeof(payload), MSG_BROADCAST) == 0);
    assert(port_wait(&manager, -1, NULL, 100) == 0);
    assert(port_receive(&manager, receiver, &message) == 0);
    assert(message.type == MSG_BROADCAST);

    assert(port_send(&manager, sender, receiver, NULL, 1, MSG_REQUEST) == -1);
    assert(port_send(&manager, sender, receiver, payload, MAX_MESSAGE_SIZE + 1, MSG_REQUEST) == -1);

    for (int i = 0; i < MAX_MESSAGES; i++) {
        assert(port_send(&manager, sender, receiver, payload, sizeof(payload), MSG_REQUEST) == 0);
    }
    assert(port_send(&manager, sender, receiver, payload, sizeof(payload), MSG_REQUEST) == -1);
    for (int i = 0; i < MAX_MESSAGES; i++) {
        assert(port_receive(&manager, receiver, &message) == 0);
    }
    assert(port_receive(&manager, receiver, &message) == -1);

    port_manager_destroy(&manager);
    return 0;
}
