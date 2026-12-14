#include "port.h"

#include <assert.h>
#include <string.h>
#include <sched.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>

#define PRODUCER_COUNT 4
#define MESSAGES_PER_PRODUCER 1000
#define TOTAL_MESSAGES (PRODUCER_COUNT * MESSAGES_PER_PRODUCER)
#define CONSUMER_COUNT 2

typedef struct {
    PortManager* manager;
    int port;
    int producer_id;
} ProducerArgs;

typedef struct {
    PortManager* manager;
    int port;
    _Atomic int* received;
    _Atomic int* seen;
} ConsumerArgs;

static void* produce_messages(void* opaque) {
    ProducerArgs* args = (ProducerArgs*)opaque;
    for (int i = 0; i < MESSAGES_PER_PRODUCER; ++i) {
        int value = args->producer_id * MESSAGES_PER_PRODUCER + i;
        while (port_send(args->manager, -1, args->port, &value, sizeof(value), MSG_REQUEST) != 0) {
            sched_yield();
        }
    }
    return NULL;
}

static void* consume_messages(void* opaque) {
    ConsumerArgs* args = (ConsumerArgs*)opaque;
    for (;;) {
        Message message;
        assert(port_wait(args->manager, args->port, &message, -1) == 0);
        if (message.type == MSG_SHUTDOWN) break;
        assert(message.size == sizeof(int));
        int value = -1;
        memcpy(&value, message.data, sizeof(value));
        assert(value >= 0 && value < TOTAL_MESSAGES);
        assert(atomic_fetch_add(&args->seen[value], 1) == 0);
        atomic_fetch_add(args->received, 1);
    }
    return NULL;
}

static void test_concurrent_producers_consumers(void) {
    PortManager* concurrent_manager = (PortManager*)calloc(1, sizeof(*concurrent_manager));
    assert(concurrent_manager != NULL);
    port_manager_init(concurrent_manager);
    int port = port_create(concurrent_manager, "concurrent");
    assert(port >= 0);

    pthread_t producers[PRODUCER_COUNT];
    pthread_t consumers[CONSUMER_COUNT];
    ProducerArgs producer_args[PRODUCER_COUNT];
    _Atomic int received = 0;
    _Atomic int seen[TOTAL_MESSAGES];
    for (int i = 0; i < TOTAL_MESSAGES; ++i) atomic_init(&seen[i], 0);

    ConsumerArgs consumer_args = {concurrent_manager, port, &received, seen};
    for (int i = 0; i < CONSUMER_COUNT; ++i) {
        assert(pthread_create(&consumers[i], NULL, consume_messages, &consumer_args) == 0);
    }
    for (int i = 0; i < PRODUCER_COUNT; ++i) {
        producer_args[i] = (ProducerArgs){concurrent_manager, port, i};
        assert(pthread_create(&producers[i], NULL, produce_messages, &producer_args[i]) == 0);
    }
    for (int i = 0; i < PRODUCER_COUNT; ++i) assert(pthread_join(producers[i], NULL) == 0);
    for (int i = 0; i < CONSUMER_COUNT; ++i) {
        while (port_send(concurrent_manager, -1, port, NULL, 0, MSG_SHUTDOWN) != 0) sched_yield();
    }
    for (int i = 0; i < CONSUMER_COUNT; ++i) assert(pthread_join(consumers[i], NULL) == 0);
    assert(atomic_load(&received) == TOTAL_MESSAGES);
    for (int i = 0; i < TOTAL_MESSAGES; ++i) assert(atomic_load(&seen[i]) == 1);
    port_manager_destroy(concurrent_manager);
    free(concurrent_manager);
}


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

    int temporary = port_create(&manager, "temporary");
    assert(temporary == 2);
    assert(port_send(&manager, sender, temporary, payload, sizeof(payload), MSG_REQUEST) == 0);
    assert(port_destroy(&manager, temporary) == 0);
    assert(port_find(&manager, "temporary") == -1);
    assert(port_available(&manager, temporary) == 0);
    assert(port_receive(&manager, temporary, &message) == -1);
    int replacement = port_create(&manager, "replacement");
    assert(replacement == temporary);

    port_manager_destroy(&manager);
    test_concurrent_producers_consumers();
    return 0;
}
