#include "pqc_quic_transport.h"
#include "pqc_identity_policy.h"
#include "pqc_quic_tls.h"

#include <openssl/err.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <stdatomic.h>
#include <stdio.h>
#include <openssl/quic.h>
#include <openssl/bio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <string.h>

#ifndef _WIN32
#include <poll.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

typedef struct {
    char tenant_id[AGI_PQC_IDENTITY_ID_SIZE];
    unsigned int active_connections;
    unsigned int maximum_connections;
    uint64_t byte_rate_per_second;
    uint64_t byte_burst;
    uint64_t byte_tokens;
    uint64_t byte_refill_ns;
    int configured;
} AgiPqcQuicTenantQuota;

#define AGI_PQC_QUIC_MAX_TENANTS 64u
#define AGI_PQC_QUIC_DEFAULT_TENANT_LIMIT 16u
#define AGI_PQC_QUIC_REPLAY_CAPACITY 1024u
#define AGI_PQC_QUIC_REPLAY_PER_TENANT 64u
#define AGI_PQC_QUIC_REPLAY_TTL_NS 600000000000ULL

typedef struct {
    char tenant_id[AGI_PQC_IDENTITY_ID_SIZE];
    char node_id[AGI_PQC_IDENTITY_ID_SIZE];
    char source[AGI_WIRE_ENDPOINT_ID_SIZE];
    uint64_t sequence;
    unsigned char fingerprint[EVP_MAX_MD_SIZE];
    uint64_t expires_ns;
} AgiPqcQuicReplayEntry;

typedef struct {
    atomic_uint references;
    atomic_uint active_connections;
    atomic_uint maximum_connections;
    atomic_uint draining;
    atomic_uint handshake_timeout_ms;
    CRYPTO_RWLOCK *tenant_lock;
    AgiPqcQuicTenantQuota tenants[AGI_PQC_QUIC_MAX_TENANTS];
    AgiPqcQuicReplayEntry replay[AGI_PQC_QUIC_REPLAY_CAPACITY];
} AgiPqcQuicListenerState;

struct AgiPqcQuicListener {
    SSL *ssl;
    AgiPqcQuicListenerState *state;
};

#define AGI_PQC_QUIC_DEFAULT_STREAM_LIMIT 8u
#define AGI_PQC_QUIC_MAX_STREAM_LIMIT 64u
#define AGI_PQC_QUIC_DEFAULT_IO_TIMEOUT_MS 5000u
#define AGI_PQC_QUIC_DEFAULT_HANDSHAKE_TIMEOUT_MS 5000u
#define AGI_PQC_QUIC_MAX_IO_TIMEOUT_MS 60000u

typedef struct {
    atomic_uint references;
    atomic_uint active_streams;
    atomic_uint maximum_streams;
    atomic_uint io_timeout_ms;
    AgiPqcQuicListenerState *listener_state;
    int tenant_slot;
    char peer_node_id[AGI_PQC_IDENTITY_ID_SIZE];
    char peer_endpoints[AGI_PQC_IDENTITY_MAX_ENDPOINTS]
                       [AGI_PQC_IDENTITY_ID_SIZE];
    size_t peer_endpoint_count;
} AgiPqcQuicConnectionState;

static CRYPTO_ONCE agi_quic_ex_data_once = CRYPTO_ONCE_STATIC_INIT;
static int agi_quic_connection_state_index = -1;
static int agi_quic_stream_state_index = -1;

static void listener_state_release(AgiPqcQuicListenerState *state) {
    if (state && atomic_fetch_sub_explicit(&state->references, 1,
                                            memory_order_acq_rel) == 1) {
        if (state->tenant_lock) CRYPTO_THREAD_lock_free(state->tenant_lock);
        free(state);
    }
}

static void listener_connection_release(AgiPqcQuicListenerState *state) {
    if (!state) return;
    (void)atomic_fetch_sub_explicit(&state->active_connections, 1,
                                    memory_order_acq_rel);
    listener_state_release(state);
}

static int listener_connection_reserve(AgiPqcQuicListenerState *state) {
    unsigned int active, maximum;
    if (!state) return 0;
    active = atomic_load_explicit(&state->active_connections,
                                  memory_order_acquire);
    for (;;) {
        maximum = atomic_load_explicit(&state->maximum_connections,
                                       memory_order_acquire);
        if (active >= maximum || active >= 1024u) return 0;
        if (atomic_compare_exchange_weak_explicit(
                &state->active_connections, &active, active + 1,
                memory_order_acq_rel, memory_order_acquire)) {
            (void)atomic_fetch_add_explicit(&state->references, 1,
                                            memory_order_relaxed);
            return 1;
        }
    }
}

static void tenant_connection_release(AgiPqcQuicListenerState *listener,
                                      int tenant_slot) {
    if (!listener || tenant_slot < 0 ||
        tenant_slot >= (int)AGI_PQC_QUIC_MAX_TENANTS ||
        !CRYPTO_THREAD_write_lock(listener->tenant_lock)) return;
    if (listener->tenants[tenant_slot].active_connections > 0)
        --listener->tenants[tenant_slot].active_connections;
    CRYPTO_THREAD_unlock(listener->tenant_lock);
}

static int tenant_connection_reserve(AgiPqcQuicListenerState *listener,
                                     const char *tenant_id) {
    unsigned int i, free_slot = AGI_PQC_QUIC_MAX_TENANTS;
    int result = -1;
    if (!listener || !tenant_id || !tenant_id[0] ||
        strlen(tenant_id) >= AGI_PQC_IDENTITY_ID_SIZE ||
        !CRYPTO_THREAD_write_lock(listener->tenant_lock)) return -1;
    for (i = 0; i < AGI_PQC_QUIC_MAX_TENANTS; ++i) {
        AgiPqcQuicTenantQuota *slot = &listener->tenants[i];
        if (slot->configured && strcmp(slot->tenant_id, tenant_id) == 0) {
            if (slot->active_connections < slot->maximum_connections) {
                ++slot->active_connections;
                result = (int)i;
            }
            goto done;
        }
        if (!slot->configured && free_slot == AGI_PQC_QUIC_MAX_TENANTS)
            free_slot = i;
    }
    if (free_slot < AGI_PQC_QUIC_MAX_TENANTS) {
        AgiPqcQuicTenantQuota *slot = &listener->tenants[free_slot];
        memcpy(slot->tenant_id, tenant_id, strlen(tenant_id) + 1);
        slot->maximum_connections = AGI_PQC_QUIC_DEFAULT_TENANT_LIMIT;
        slot->active_connections = 1;
        slot->configured = 1;
        result = (int)free_slot;
    }
done:
    CRYPTO_THREAD_unlock(listener->tenant_lock);
    return result;
}

static void connection_state_release(AgiPqcQuicConnectionState *state) {
    if (state && atomic_fetch_sub_explicit(&state->references, 1,
                                            memory_order_acq_rel) == 1) {
        tenant_connection_release(state->listener_state, state->tenant_slot);
        listener_connection_release(state->listener_state);
        free(state);
    }
}

static void connection_state_free(void *parent, void *ptr,
                                  CRYPTO_EX_DATA *data, int index,
                                  long argl, void *argp) {
    (void)parent; (void)data; (void)index; (void)argl; (void)argp;
    connection_state_release((AgiPqcQuicConnectionState *)ptr);
}

static void stream_state_free(void *parent, void *ptr,
                              CRYPTO_EX_DATA *data, int index,
                              long argl, void *argp) {
    AgiPqcQuicConnectionState *state = (AgiPqcQuicConnectionState *)ptr;
    (void)parent; (void)data; (void)index; (void)argl; (void)argp;
    if (state) {
        (void)atomic_fetch_sub_explicit(&state->active_streams, 1,
                                        memory_order_acq_rel);
        connection_state_release(state);
    }
}

static void initialize_quic_ex_data(void) {
    agi_quic_connection_state_index =
        SSL_get_ex_new_index(0, NULL, NULL, NULL, connection_state_free);
    agi_quic_stream_state_index =
        SSL_get_ex_new_index(0, NULL, NULL, NULL, stream_state_free);
}

static int connection_state_indices_ready(void) {
    return CRYPTO_THREAD_run_once(&agi_quic_ex_data_once,
                                  initialize_quic_ex_data) == 1 &&
           agi_quic_connection_state_index >= 0 &&
           agi_quic_stream_state_index >= 0;
}

static int connection_state_attach(SSL *connection,
                                   AgiPqcQuicListenerState *listener_state,
                                   const AgiPqcPeerIdentity *peer_identity) {
    AgiPqcQuicConnectionState *state;
    if (!connection || !connection_state_indices_ready() ||
        SSL_get_ex_data(connection, agi_quic_connection_state_index))
        return 0;
    state = (AgiPqcQuicConnectionState *)calloc(1, sizeof(*state));
    if (!state) return 0;
    state->tenant_slot = -1;
    if (listener_state) {
        if (!peer_identity || !peer_identity->node_id[0] ||
            peer_identity->endpoint_count == 0 ||
            peer_identity->endpoint_count > AGI_PQC_IDENTITY_MAX_ENDPOINTS) {
            free(state);
            return 0;
        }
        state->tenant_slot = tenant_connection_reserve(
            listener_state, peer_identity->tenant_id);
        if (state->tenant_slot < 0) { free(state); return 0; }
    }
    atomic_init(&state->references, 1);
    atomic_init(&state->active_streams, 0);
    atomic_init(&state->maximum_streams, AGI_PQC_QUIC_DEFAULT_STREAM_LIMIT);
    atomic_init(&state->io_timeout_ms, AGI_PQC_QUIC_DEFAULT_IO_TIMEOUT_MS);
    state->listener_state = listener_state;
    if (peer_identity) {
        size_t i;
        if (strlen(peer_identity->node_id) >= sizeof(state->peer_node_id)) {
            tenant_connection_release(listener_state, state->tenant_slot);
            free(state);
            return 0;
        }
        memcpy(state->peer_node_id, peer_identity->node_id,
               strlen(peer_identity->node_id) + 1);
        state->peer_endpoint_count = peer_identity->endpoint_count;
        for (i = 0; i < peer_identity->endpoint_count; ++i) {
            if (strlen(peer_identity->endpoint_ids[i]) >=
                sizeof(state->peer_endpoints[i])) {
                tenant_connection_release(listener_state, state->tenant_slot);
                free(state);
                return 0;
            }
            memcpy(state->peer_endpoints[i], peer_identity->endpoint_ids[i],
                   strlen(peer_identity->endpoint_ids[i]) + 1);
        }
    }
    if (SSL_set_ex_data(connection, agi_quic_connection_state_index,
                        state) != 1) {
        tenant_connection_release(listener_state, state->tenant_slot);
        free(state);
        return 0;
    }
    return 1;
}

static AgiPqcQuicConnectionState *connection_state_get(SSL *connection) {
    if (!connection || !connection_state_indices_ready()) return NULL;
    return (AgiPqcQuicConnectionState *)SSL_get_ex_data(
        connection, agi_quic_connection_state_index);
}

static int connection_stream_reserve(SSL *connection, SSL *stream) {
    AgiPqcQuicConnectionState *state = connection_state_get(connection);
    unsigned int active, maximum;
    if (!state || !stream) return 0;
    active = atomic_load_explicit(&state->active_streams, memory_order_acquire);
    for (;;) {
        maximum = atomic_load_explicit(&state->maximum_streams,
                                       memory_order_acquire);
        if (active >= maximum || active >= AGI_PQC_QUIC_MAX_STREAM_LIMIT)
            return 0;
        if (atomic_compare_exchange_weak_explicit(
                &state->active_streams, &active, active + 1,
                memory_order_acq_rel, memory_order_acquire))
            break;
    }
    (void)atomic_fetch_add_explicit(&state->references, 1,
                                    memory_order_relaxed);
    if (SSL_set_ex_data(stream, agi_quic_stream_state_index, state) != 1) {
        (void)atomic_fetch_sub_explicit(&state->active_streams, 1,
                                        memory_order_acq_rel);
        connection_state_release(state);
        return 0;
    }
    return 1;
}

typedef struct {
    struct timespec expires;
} AgiPqcHandshakeDeadline;

static int handshake_deadline_start(AgiPqcHandshakeDeadline *deadline,
                                    unsigned int timeout_ms) {
    if (!deadline || timeout_ms == 0 || timeout_ms > 60000u ||
        clock_gettime(CLOCK_MONOTONIC, &deadline->expires) != 0)
        return 0;
    deadline->expires.tv_sec += (time_t)(timeout_ms / 1000u);
    deadline->expires.tv_nsec += (long)(timeout_ms % 1000u) * 1000000L;
    if (deadline->expires.tv_nsec >= 1000000000L) {
        ++deadline->expires.tv_sec;
        deadline->expires.tv_nsec -= 1000000000L;
    }
    return 1;
}

static int handshake_remaining_ms(const AgiPqcHandshakeDeadline *deadline,
                                  int *remaining_ms) {
    struct timespec now;
    int64_t ns;
    if (!deadline || !remaining_ms ||
        clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        return 0;
    ns = (int64_t)(deadline->expires.tv_sec - now.tv_sec) * 1000000000LL +
         (int64_t)deadline->expires.tv_nsec - (int64_t)now.tv_nsec;
    if (ns <= 0) return 0;
    *remaining_ms = (int)((ns + 999999LL) / 1000000LL);
    return 1;
}

static int quic_handshake_wait(SSL *ssl,
                               const AgiPqcHandshakeDeadline *deadline) {
    BIO_POLL_DESCRIPTOR rd, wd;
    struct pollfd fds[2];
    struct timeval event_timeout;
    int event_infinite = 1, timeout_ms, count = 0, result;
    int want_read, want_write;
    memset(&rd, 0, sizeof(rd));
    memset(&wd, 0, sizeof(wd));
    want_read = SSL_net_read_desired(ssl);
    want_write = SSL_net_write_desired(ssl);
    if (want_read) {
        if (!SSL_get_rpoll_descriptor(ssl, &rd) ||
            rd.type != BIO_POLL_DESCRIPTOR_TYPE_SOCK_FD ||
            rd.value.fd < 0) return 0;
        fds[count].fd = rd.value.fd;
        fds[count].events = POLLIN;
        fds[count].revents = 0;
        ++count;
    }
    if (want_write) {
        int index = -1;
        if (!SSL_get_wpoll_descriptor(ssl, &wd) ||
            wd.type != BIO_POLL_DESCRIPTOR_TYPE_SOCK_FD ||
            wd.value.fd < 0) return 0;
        if (count > 0 && fds[0].fd == wd.value.fd) index = 0;
        if (index >= 0) fds[index].events |= POLLOUT;
        else {
            fds[count].fd = wd.value.fd;
            fds[count].events = POLLOUT;
            fds[count].revents = 0;
            ++count;
        }
    }
    if (!handshake_remaining_ms(deadline, &timeout_ms)) return 0;
    if (SSL_get_event_timeout(ssl, &event_timeout, &event_infinite) != 1)
        return 0;
    if (!event_infinite) {
        int timer_ms = (int)(event_timeout.tv_sec * 1000 +
                             (event_timeout.tv_usec + 999) / 1000);
        if (timer_ms < timeout_ms) timeout_ms = timer_ms;
    }
    do {
        result = poll(fds, (nfds_t)count, timeout_ms);
    } while (result < 0 && errno == EINTR);
    if (result < 0) return 0;
    if (!handshake_remaining_ms(deadline, &timeout_ms)) return 0;
    return SSL_handle_events(ssl) == 1;
}

static int quic_handshake_until(SSL *ssl, int client,
                                unsigned int timeout_ms) {
    AgiPqcHandshakeDeadline deadline;
    if (!ssl || !handshake_deadline_start(&deadline, timeout_ms) ||
        SSL_set_blocking_mode(ssl, 0) != 1)
        return 0;
    for (;;) {
        int result = client ? SSL_connect(ssl) : SSL_do_handshake(ssl);
        int error;
        if (result == 1) return 1;
        error = SSL_get_error(ssl, result);
        if (error != SSL_ERROR_WANT_READ && error != SSL_ERROR_WANT_WRITE)
            return 0;
        if (!quic_handshake_wait(ssl, &deadline)) return 0;
    }
}

static int make_udp_socket(const char *host, const char *service, int passive) {
    struct addrinfo hints, *results = NULL, *it;
    int fd = -1, gai;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;
    if (passive) hints.ai_flags = AI_PASSIVE;
    gai = getaddrinfo(host, service, &hints, &results);
    if (gai != 0) return -1;
    for (it = results; it; it = it->ai_next) {
        int flags;
        fd = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
        if (fd < 0) continue;
        flags = fcntl(fd, F_GETFL, 0);
        if (flags < 0 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
            close(fd);
            fd = -1;
            continue;
        }
        if (passive) {
            int one = 1;
            (void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
            if (bind(fd, it->ai_addr, it->ai_addrlen) == 0) break;
        } else if (connect(fd, it->ai_addr, it->ai_addrlen) == 0) {
            break;
        }
        close(fd);
        fd = -1;
    }
    freeaddrinfo(results);
    return fd;
}

AgiPqcQuicListener *agi_pqc_quic_listener_open(SSL_CTX *ctx,
                                                const char *host,
                                                const char *service) {
    AgiPqcQuicListener *listener;
    int fd;
    if (!ctx || !service || !service[0] || !agi_pqc_quic_tls_supported() ||
        !agi_pqc_quic_tls_has_crl_policy(ctx))
        return NULL;
    fd = make_udp_socket(host, service, 1);
    if (fd < 0) return NULL;
    listener = (AgiPqcQuicListener *)calloc(1, sizeof(*listener));
    if (!listener) {
        close(fd);
        return NULL;
    }
    listener->state = (AgiPqcQuicListenerState *)calloc(1,
                                                         sizeof(*listener->state));
    if (!listener->state) {
        close(fd);
        free(listener);
        return NULL;
    }
    atomic_init(&listener->state->references, 1);
    atomic_init(&listener->state->active_connections, 0);
    atomic_init(&listener->state->maximum_connections, 64u);
    atomic_init(&listener->state->draining, 0u);
    atomic_init(&listener->state->handshake_timeout_ms,
                AGI_PQC_QUIC_DEFAULT_HANDSHAKE_TIMEOUT_MS);
    listener->state->tenant_lock = CRYPTO_THREAD_lock_new();
    if (!listener->state->tenant_lock) {
        listener_state_release(listener->state);
        close(fd);
        free(listener);
        return NULL;
    }
    listener->ssl = SSL_new_listener(ctx, 0);
    if (!listener->ssl || SSL_set_fd(listener->ssl, fd) != 1 ||
        SSL_set_blocking_mode(listener->ssl, 0) != 1 ||
        SSL_listen(listener->ssl) != 1) {
        if (listener->ssl) SSL_free(listener->ssl);
        else close(fd);
        listener_state_release(listener->state);
        free(listener);
        return NULL;
    }
    return listener;
}

SSL *agi_pqc_quic_listener_accept(AgiPqcQuicListener *listener) {
    SSL *connection = NULL;
    AgiPqcHandshakeDeadline deadline;
    unsigned int timeout_ms;
    int reserved;
    if (!listener || !listener->ssl ||
        atomic_load_explicit(&listener->state->draining,
                             memory_order_acquire)) return NULL;
    timeout_ms = atomic_load_explicit(&listener->state->handshake_timeout_ms,
                                      memory_order_acquire);
    if (!handshake_deadline_start(&deadline, timeout_ms)) return NULL;
    for (;;) {
        SSL_POLL_ITEM item;
        struct timeval timeout;
        size_t ready = 0;
        int remaining_ms;
        ERR_clear_error();
        connection = SSL_accept_connection(listener->ssl,
                                             SSL_ACCEPT_CONNECTION_NO_BLOCK);
        if (connection) break;
        if (!handshake_remaining_ms(&deadline, &remaining_ms)) return NULL;
        timeout.tv_sec = remaining_ms / 1000;
        timeout.tv_usec = (remaining_ms % 1000) * 1000;
        memset(&item, 0, sizeof(item));
        item.desc = SSL_as_poll_descriptor(listener->ssl);
        item.events = SSL_POLL_EVENT_IC | SSL_POLL_EVENT_EL;
        if (SSL_poll(&item, 1, sizeof(item), &timeout, 0, &ready) != 1 ||
            ready == 0 || (item.revents & SSL_POLL_EVENT_EL) != 0)
            return NULL;
    }
    reserved = listener_connection_reserve(listener->state);
    if (!reserved ||
        atomic_load_explicit(&listener->state->draining,
                             memory_order_acquire)) {
        if (reserved) listener_connection_release(listener->state);
        SSL_free(connection);
        return NULL;
    }
    {
        AgiPqcPeerIdentity peer_identity;
        if (SSL_set_incoming_stream_policy(connection,
                                           SSL_INCOMING_STREAM_POLICY_ACCEPT, 0) != 1 ||
            !quic_handshake_until(connection, 0, timeout_ms) ||
            !agi_pqc_quic_tls_verify_peer(connection) ||
            !agi_pqc_quic_connection_identity(connection, &peer_identity) ||
            !connection_state_attach(connection, listener->state,
                                     &peer_identity)) {
            fprintf(stderr, "AGI QUIC server handshake/profile failed\\n");
            ERR_print_errors_fp(stderr);
            listener_connection_release(listener->state);
            SSL_free(connection);
            return NULL;
        }
    }
    return connection;
}

int agi_pqc_quic_listener_set_handshake_timeout(
    AgiPqcQuicListener *listener, unsigned int timeout_ms) {
    if (!listener || !listener->state || timeout_ms == 0 ||
        timeout_ms > 60000u) return 0;
    atomic_store_explicit(&listener->state->handshake_timeout_ms, timeout_ms,
                          memory_order_release);
    return 1;
}

int agi_pqc_quic_listener_set_connection_limit(
    AgiPqcQuicListener *listener, unsigned int maximum) {
    if (!listener || !listener->state || maximum == 0 || maximum > 1024u ||
        atomic_load_explicit(&listener->state->active_connections,
                             memory_order_acquire) > maximum)
        return 0;
    atomic_store_explicit(&listener->state->maximum_connections, maximum,
                          memory_order_release);
    return 1;
}

unsigned int agi_pqc_quic_listener_active_connections(
    AgiPqcQuicListener *listener) {
    return listener && listener->state ?
        atomic_load_explicit(&listener->state->active_connections,
                             memory_order_acquire) : 0;
}

int agi_pqc_quic_listener_set_tenant_byte_rate_limit(
    AgiPqcQuicListener *listener, const char *tenant_id,
    uint64_t bytes_per_second, uint64_t burst_bytes) {
    unsigned int i, free_slot = AGI_PQC_QUIC_MAX_TENANTS;
    struct timespec now;
    uint64_t now_ns;
    if (!listener || !listener->state || !tenant_id || !tenant_id[0] ||
        strlen(tenant_id) >= AGI_PQC_IDENTITY_ID_SIZE ||
        bytes_per_second > 1073741824ULL ||
        (bytes_per_second == 0 && burst_bytes != 0) ||
        (bytes_per_second != 0 &&
         (burst_bytes == 0 || burst_bytes > 16777216ULL)) ||
        clock_gettime(CLOCK_MONOTONIC, &now) != 0 ||
        !CRYPTO_THREAD_write_lock(listener->state->tenant_lock)) return 0;
    now_ns = (uint64_t)now.tv_sec * 1000000000ULL + (uint64_t)now.tv_nsec;
    for (i = 0; i < AGI_PQC_QUIC_MAX_TENANTS; ++i) {
        AgiPqcQuicTenantQuota *slot = &listener->state->tenants[i];
        if (slot->configured && strcmp(slot->tenant_id, tenant_id) == 0)
            break;
        if (!slot->configured && free_slot == AGI_PQC_QUIC_MAX_TENANTS)
            free_slot = i;
    }
    if (i == AGI_PQC_QUIC_MAX_TENANTS) {
        if (free_slot == AGI_PQC_QUIC_MAX_TENANTS) goto fail;
        i = free_slot;
        memset(&listener->state->tenants[i], 0,
               sizeof(listener->state->tenants[i]));
        memcpy(listener->state->tenants[i].tenant_id, tenant_id,
               strlen(tenant_id) + 1);
        listener->state->tenants[i].maximum_connections =
            AGI_PQC_QUIC_DEFAULT_TENANT_LIMIT;
        listener->state->tenants[i].configured = 1;
    }
    listener->state->tenants[i].byte_rate_per_second = bytes_per_second;
    listener->state->tenants[i].byte_burst = burst_bytes;
    listener->state->tenants[i].byte_tokens = burst_bytes;
    listener->state->tenants[i].byte_refill_ns = now_ns;
    CRYPTO_THREAD_unlock(listener->state->tenant_lock);
    return 1;
fail:
    CRYPTO_THREAD_unlock(listener->state->tenant_lock);
    return 0;
}

int agi_pqc_quic_listener_set_tenant_connection_limit(
    AgiPqcQuicListener *listener, const char *tenant_id,
    unsigned int maximum) {
    unsigned int i, free_slot = AGI_PQC_QUIC_MAX_TENANTS;
    if (!listener || !listener->state || !tenant_id || !tenant_id[0] ||
        strlen(tenant_id) >= AGI_PQC_IDENTITY_ID_SIZE || maximum == 0 ||
        maximum > 1024u ||
        !CRYPTO_THREAD_write_lock(listener->state->tenant_lock)) return 0;
    for (i = 0; i < AGI_PQC_QUIC_MAX_TENANTS; ++i) {
        AgiPqcQuicTenantQuota *slot = &listener->state->tenants[i];
        if (slot->configured && strcmp(slot->tenant_id, tenant_id) == 0) {
            if (slot->active_connections > maximum) goto fail;
            slot->maximum_connections = maximum;
            CRYPTO_THREAD_unlock(listener->state->tenant_lock);
            return 1;
        }
        if (!slot->configured && free_slot == AGI_PQC_QUIC_MAX_TENANTS)
            free_slot = i;
    }
    if (free_slot == AGI_PQC_QUIC_MAX_TENANTS) goto fail;
    memcpy(listener->state->tenants[free_slot].tenant_id, tenant_id,
           strlen(tenant_id) + 1);
    listener->state->tenants[free_slot].maximum_connections = maximum;
    listener->state->tenants[free_slot].active_connections = 0;
    listener->state->tenants[free_slot].configured = 1;
    CRYPTO_THREAD_unlock(listener->state->tenant_lock);
    return 1;
fail:
    CRYPTO_THREAD_unlock(listener->state->tenant_lock);
    return 0;
}

unsigned int agi_pqc_quic_listener_active_tenant_connections(
    AgiPqcQuicListener *listener, const char *tenant_id) {
    unsigned int i, active = 0;
    if (!listener || !listener->state || !tenant_id || !tenant_id[0] ||
        !CRYPTO_THREAD_read_lock(listener->state->tenant_lock)) return 0;
    for (i = 0; i < AGI_PQC_QUIC_MAX_TENANTS; ++i) {
        AgiPqcQuicTenantQuota *slot = &listener->state->tenants[i];
        if (slot->configured && strcmp(slot->tenant_id, tenant_id) == 0) {
            active = slot->active_connections;
            break;
        }
    }
    CRYPTO_THREAD_unlock(listener->state->tenant_lock);
    return active;
}

int agi_pqc_quic_listener_begin_drain(AgiPqcQuicListener *listener) {
    if (!listener || !listener->state) return 0;
    atomic_store_explicit(&listener->state->draining, 1u,
                          memory_order_release);
    return 1;
}

int agi_pqc_quic_listener_is_draining(AgiPqcQuicListener *listener) {
    return listener && listener->state &&
        atomic_load_explicit(&listener->state->draining,
                             memory_order_acquire) != 0;
}

void agi_pqc_quic_listener_close(AgiPqcQuicListener *listener) {
    if (!listener) return;
    SSL_free(listener->ssl);
    listener_state_release(listener->state);
    free(listener);
}

static BIO_ADDR *connected_peer_bio_addr(int fd) {
    struct sockaddr_storage address;
    socklen_t length = (socklen_t)sizeof(address);
    BIO_ADDR *peer;
    if (getpeername(fd, (struct sockaddr *)&address, &length) != 0)
        return NULL;
    peer = BIO_ADDR_new();
    if (!peer) return NULL;
    if (address.ss_family == AF_INET) {
        const struct sockaddr_in *v4 = (const struct sockaddr_in *)&address;
        if (!BIO_ADDR_rawmake(peer, AF_INET, &v4->sin_addr,
                              sizeof(v4->sin_addr), v4->sin_port)) {
            BIO_ADDR_free(peer);
            return NULL;
        }
    } else if (address.ss_family == AF_INET6) {
        const struct sockaddr_in6 *v6 = (const struct sockaddr_in6 *)&address;
        if (v6->sin6_scope_id != 0 ||
            !BIO_ADDR_rawmake(peer, AF_INET6, &v6->sin6_addr,
                              sizeof(v6->sin6_addr), v6->sin6_port)) {
            BIO_ADDR_free(peer);
            return NULL;
        }
    } else {
        BIO_ADDR_free(peer);
        return NULL;
    }
    return peer;
}

SSL *agi_pqc_quic_client_connect_with_timeout(
    SSL_CTX *ctx, const char *host, const char *service,
    const char *peer_name, unsigned int timeout_ms) {
    SSL *connection;
    BIO_ADDR *peer_addr = NULL;
    int fd, connect_result;
    if (!ctx || !host || !host[0] || !service || !service[0] ||
        !peer_name || !peer_name[0] || timeout_ms == 0 || timeout_ms > 60000u ||
        !agi_pqc_quic_tls_supported() ||
        !agi_pqc_quic_tls_has_crl_policy(ctx))
        return NULL;
    fd = make_udp_socket(host, service, 0);
    if (fd < 0) return NULL;
    peer_addr = connected_peer_bio_addr(fd);
    if (!peer_addr) {
        close(fd);
        return NULL;
    }
    connection = SSL_new(ctx);
    if (!connection) {
        BIO_ADDR_free(peer_addr);
        close(fd);
        return NULL;
    }
    if (SSL_set_fd(connection, fd) != 1 ||
        SSL_set1_initial_peer_addr(connection, peer_addr) != 1 ||
        SSL_set_blocking_mode(connection, 0) != 1 ||
        SSL_set_default_stream_mode(connection, SSL_DEFAULT_STREAM_MODE_NONE) != 1 ||
        !agi_pqc_quic_tls_set_client_alpn(connection) ||
        !agi_pqc_quic_tls_set_peer_name(connection, peer_name)) {
        fprintf(stderr, "AGI QUIC client setup failed\\n");
        ERR_print_errors_fp(stderr);
        BIO_ADDR_free(peer_addr);
        SSL_free(connection);
        return NULL;
    }
    BIO_ADDR_free(peer_addr);
    connect_result = quic_handshake_until(connection, 1, timeout_ms);
    if (connect_result != 1) {
        fprintf(stderr, "AGI QUIC client handshake timed out or failed (verify=%ld)\\n",
                SSL_get_verify_result(connection));
        ERR_print_errors_fp(stderr);
        SSL_free(connection);
        return NULL;
    }
    if (!agi_pqc_quic_tls_verify_peer(connection) ||
        !connection_state_attach(connection, NULL, NULL) ||
        SSL_set_blocking_mode(connection, 0) != 1) {
        fprintf(stderr, "AGI QUIC negotiated profile verification failed\\n");
        ERR_print_errors_fp(stderr);
        SSL_free(connection);
        return NULL;
    }
    return connection;
}

SSL *agi_pqc_quic_client_connect(SSL_CTX *ctx, const char *host,
                                const char *service, const char *peer_name) {
    return agi_pqc_quic_client_connect_with_timeout(
        ctx, host, service, peer_name,
        AGI_PQC_QUIC_DEFAULT_HANDSHAKE_TIMEOUT_MS);
}

void agi_pqc_quic_connection_close(SSL *connection) {
    if (!connection) return;
    SSL_free(connection);
}

int agi_pqc_quic_connection_identity(SSL *connection,
                                     AgiPqcPeerIdentity *identity) {
    X509 *peer_certificate;
    int ok;
    if (!connection || !identity ||
        !agi_pqc_quic_tls_verify_peer(connection))
        return 0;
    peer_certificate = SSL_get1_peer_certificate(connection);
    if (!peer_certificate) return 0;
    ok = agi_pqc_identity_from_certificate(peer_certificate, identity);
    X509_free(peer_certificate);
    return ok;
}

typedef struct {
    struct timespec expires;
} AgiPqcDeadline;

static int deadline_start(AgiPqcDeadline *deadline, unsigned int timeout_ms) {
    if (!deadline || clock_gettime(CLOCK_MONOTONIC, &deadline->expires) != 0)
        return 0;
    deadline->expires.tv_sec += (time_t)(timeout_ms / 1000u);
    deadline->expires.tv_nsec += (long)(timeout_ms % 1000u) * 1000000L;
    if (deadline->expires.tv_nsec >= 1000000000L) {
        ++deadline->expires.tv_sec;
        deadline->expires.tv_nsec -= 1000000000L;
    }
    return 1;
}

static int deadline_remaining(const AgiPqcDeadline *deadline,
                              struct timeval *timeout) {
    struct timespec now;
    int64_t ns;
    if (!deadline || !timeout || clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        return 0;
    ns = (int64_t)(deadline->expires.tv_sec - now.tv_sec) * 1000000000LL +
         (int64_t)deadline->expires.tv_nsec - (int64_t)now.tv_nsec;
    if (ns <= 0) return 0;
    timeout->tv_sec = (time_t)(ns / 1000000000LL);
    timeout->tv_usec = (suseconds_t)((ns % 1000000000LL + 999LL) / 1000LL);
    if (timeout->tv_usec >= 1000000) {
        ++timeout->tv_sec;
        timeout->tv_usec -= 1000000;
    }
    return 1;
}

static int stream_wait(SSL *ssl, uint64_t events,
                       const AgiPqcDeadline *deadline) {
    SSL_POLL_ITEM item;
    struct timeval timeout;
    size_t ready = 0;
    memset(&item, 0, sizeof(item));
    item.desc = SSL_as_poll_descriptor(ssl);
    item.events = events;
    if (!deadline_remaining(deadline, &timeout) ||
        SSL_poll(&item, 1, sizeof(item), &timeout, 0, &ready) != 1 ||
        ready == 0 || (item.revents & (SSL_POLL_EVENT_EC |
                                      SSL_POLL_EVENT_ER |
                                      SSL_POLL_EVENT_EW)) != 0)
        return 0;
    return (item.revents & events) != 0;
}

static int tenant_bytes_consume(AgiPqcQuicConnectionState *state,
                                 uint64_t bytes,
                                 const AgiPqcDeadline *deadline) {
    AgiPqcQuicTenantQuota *quota;
    if (!state || !state->listener_state || state->tenant_slot < 0)
        return 1;
    quota = &state->listener_state->tenants[state->tenant_slot];
    for (;;) {
        struct timespec now;
        uint64_t now_ns, elapsed, refill, deficit, wait_ns;
        struct timeval remaining;
        struct timespec pause;
        if (clock_gettime(CLOCK_MONOTONIC, &now) != 0 ||
            !deadline_remaining(deadline, &remaining) ||
            !CRYPTO_THREAD_write_lock(state->listener_state->tenant_lock))
            return 0;
        now_ns = (uint64_t)now.tv_sec * 1000000000ULL +
                 (uint64_t)now.tv_nsec;
        if (quota->byte_rate_per_second == 0) {
            CRYPTO_THREAD_unlock(state->listener_state->tenant_lock);
            return 1;
        }
        if (bytes > quota->byte_burst) {
            CRYPTO_THREAD_unlock(state->listener_state->tenant_lock);
            return 0;
        }
        elapsed = now_ns > quota->byte_refill_ns ?
                  now_ns - quota->byte_refill_ns : 0;
        if (elapsed > UINT64_MAX / quota->byte_rate_per_second)
            refill = quota->byte_burst;
        else
            refill = (elapsed * quota->byte_rate_per_second) / 1000000000ULL;
        if (refill >= quota->byte_burst -
                      (quota->byte_tokens > quota->byte_burst ?
                       quota->byte_burst : quota->byte_tokens))
            quota->byte_tokens = quota->byte_burst;
        else
            quota->byte_tokens += refill;
        quota->byte_refill_ns = now_ns;
        if (quota->byte_tokens >= bytes) {
            quota->byte_tokens -= bytes;
            CRYPTO_THREAD_unlock(state->listener_state->tenant_lock);
            return 1;
        }
        deficit = bytes - quota->byte_tokens;
        wait_ns = (deficit * 1000000000ULL +
                   quota->byte_rate_per_second - 1) /
                  quota->byte_rate_per_second;
        CRYPTO_THREAD_unlock(state->listener_state->tenant_lock);
        {
            uint64_t remaining_ns =
                (uint64_t)remaining.tv_sec * 1000000000ULL +
                (uint64_t)remaining.tv_usec * 1000ULL;
            if (wait_ns >= remaining_ns) return 0;
        }
        if (wait_ns > 10000000ULL) wait_ns = 10000000ULL;
        pause.tv_sec = (time_t)(wait_ns / 1000000000ULL);
        pause.tv_nsec = (long)(wait_ns % 1000000000ULL);
        {
            int sleep_result = nanosleep(&pause, &pause);
            if (sleep_result != 0) {
                if (errno != EINTR ||
                    !deadline_remaining(deadline, &remaining))
                    return 0;
            }
        }
    }
}

static AgiPqcQuicConnectionState *stream_connection_state(SSL *stream) {
    if (!stream || !connection_state_indices_ready()) return NULL;
    return (AgiPqcQuicConnectionState *)SSL_get_ex_data(
        stream, agi_quic_stream_state_index);
}

static agi_status replay_window_check_and_record(
    AgiPqcQuicConnectionState *state, const AgiWireMessage *message,
    const unsigned char *encoded, size_t encoded_size) {
    unsigned char fingerprint[EVP_MAX_MD_SIZE];
    unsigned int fingerprint_size = 0;
    struct timespec now;
    uint64_t now_ns, expires_ns;
    unsigned int i, free_slot = AGI_PQC_QUIC_REPLAY_CAPACITY;
    unsigned int tenant_entries = 0;
    const char *tenant_id;
    if (!state || !message || !encoded || encoded_size == 0)
        return AGI_ERR_INVALID;
    if (!state->listener_state) return AGI_OK;
    if (message->sequence == 0) return AGI_ERR_INVALID;
    if (state->tenant_slot < 0 ||
        state->tenant_slot >= (int)AGI_PQC_QUIC_MAX_TENANTS ||
        state->peer_node_id[0] == '\0')
        return AGI_ERR_STATE;
    {
        size_t i;
        int source_authorized = 0;
        for (i = 0; i < state->peer_endpoint_count; ++i) {
            if (strcmp(state->peer_endpoints[i], message->source) == 0) {
                source_authorized = 1;
                break;
            }
        }
        if (!source_authorized) return AGI_ERR_INVALID;
    }
    if (EVP_Digest(encoded, encoded_size, fingerprint, &fingerprint_size,
                   EVP_sha256(), NULL) != 1 ||
        fingerprint_size != 32u ||
        clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        return AGI_ERR_STATE;
    now_ns = (uint64_t)now.tv_sec * 1000000000ULL +
             (uint64_t)now.tv_nsec;
    if (now_ns > UINT64_MAX - AGI_PQC_QUIC_REPLAY_TTL_NS)
        return AGI_ERR_STATE;
    expires_ns = now_ns + AGI_PQC_QUIC_REPLAY_TTL_NS;
    if (!CRYPTO_THREAD_write_lock(state->listener_state->tenant_lock))
        return AGI_ERR_STATE;
    tenant_id = state->listener_state->tenants[state->tenant_slot].tenant_id;
    for (i = 0; i < AGI_PQC_QUIC_REPLAY_CAPACITY; ++i) {
        AgiPqcQuicReplayEntry *entry =
            &state->listener_state->replay[i];
        if (entry->expires_ns != 0 && entry->expires_ns <= now_ns)
            memset(entry, 0, sizeof(*entry));
        if (entry->expires_ns == 0) {
            if (free_slot == AGI_PQC_QUIC_REPLAY_CAPACITY)
                free_slot = i;
            continue;
        }
        if (strcmp(entry->tenant_id, tenant_id) == 0)
            ++tenant_entries;
        if (entry->sequence == message->sequence &&
            strcmp(entry->tenant_id, tenant_id) == 0 &&
            strcmp(entry->node_id, state->peer_node_id) == 0 &&
            strcmp(entry->source, message->source) == 0) {
            agi_status result =
                CRYPTO_memcmp(entry->fingerprint, fingerprint, 32u) == 0 ?
                AGI_ERR_STATE : AGI_ERR_INVALID;
            CRYPTO_THREAD_unlock(state->listener_state->tenant_lock);
            OPENSSL_cleanse(fingerprint, sizeof(fingerprint));
            return result;
        }
    }
    if (free_slot == AGI_PQC_QUIC_REPLAY_CAPACITY ||
        tenant_entries >= AGI_PQC_QUIC_REPLAY_PER_TENANT) {
        CRYPTO_THREAD_unlock(state->listener_state->tenant_lock);
        OPENSSL_cleanse(fingerprint, sizeof(fingerprint));
        return AGI_ERR_FULL;
    }
    {
        AgiPqcQuicReplayEntry *entry =
            &state->listener_state->replay[free_slot];
        memcpy(entry->tenant_id, tenant_id, strlen(tenant_id) + 1);
        memcpy(entry->node_id, state->peer_node_id,
               strlen(state->peer_node_id) + 1);
        memcpy(entry->source, message->source, strlen(message->source) + 1);
        entry->sequence = message->sequence;
        memcpy(entry->fingerprint, fingerprint, 32u);
        entry->expires_ns = expires_ns;
    }
    CRYPTO_THREAD_unlock(state->listener_state->tenant_lock);
    OPENSSL_cleanse(fingerprint, sizeof(fingerprint));
    return AGI_OK;
}

static unsigned int stream_timeout_ms(SSL *stream) {
    AgiPqcQuicConnectionState *state;
    if (!connection_state_indices_ready()) return 0;
    state = (AgiPqcQuicConnectionState *)SSL_get_ex_data(
        stream, agi_quic_stream_state_index);
    return state ? atomic_load_explicit(&state->io_timeout_ms,
                                        memory_order_acquire) : 0;
}

static int ssl_write_all_deadline(SSL *ssl, const unsigned char *data,
                                    size_t size,
                                    const AgiPqcDeadline *deadline) {
    size_t offset = 0;
    if (!deadline) return 0;
    while (offset < size) {
        size_t written = 0;
        int result = SSL_write_ex(ssl, data + offset, size - offset, &written);
        if (result == 1 && written != 0) {
            offset += written;
            continue;
        }
        {
            int error = SSL_get_error(ssl, result);
            uint64_t events = error == SSL_ERROR_WANT_READ ? SSL_POLL_EVENT_R :
                              error == SSL_ERROR_WANT_WRITE ? SSL_POLL_EVENT_W : 0;
            if (!events || !stream_wait(ssl, events, deadline)) return 0;
        }
    }
    return 1;
}

static int ssl_read_all_deadline(SSL *ssl, unsigned char *data,
                                   size_t size,
                                   const AgiPqcDeadline *deadline) {
    size_t offset = 0;
    if (!deadline) return 0;
    while (offset < size) {
        size_t received = 0;
        int result = SSL_read_ex(ssl, data + offset, size - offset, &received);
        if (result == 1 && received != 0) {
            offset += received;
            continue;
        }
        {
            int error = SSL_get_error(ssl, result);
            uint64_t events = error == SSL_ERROR_WANT_READ ? SSL_POLL_EVENT_R :
                              error == SSL_ERROR_WANT_WRITE ? SSL_POLL_EVENT_W : 0;
            if (!events || !stream_wait(ssl, events, deadline)) return 0;
        }
    }
    return 1;
}

int agi_pqc_quic_connection_set_stream_limit(SSL *connection,
                                              unsigned int maximum) {
    AgiPqcQuicConnectionState *state = connection_state_get(connection);
    if (!state || maximum == 0 || maximum > AGI_PQC_QUIC_MAX_STREAM_LIMIT ||
        atomic_load_explicit(&state->active_streams, memory_order_acquire) >
            maximum)
        return 0;
    atomic_store_explicit(&state->maximum_streams, maximum,
                          memory_order_release);
    return 1;
}

unsigned int agi_pqc_quic_connection_active_streams(SSL *connection) {
    AgiPqcQuicConnectionState *state = connection_state_get(connection);
    return state ? atomic_load_explicit(&state->active_streams,
                                        memory_order_acquire) : 0;
}

int agi_pqc_quic_connection_set_io_timeout(SSL *connection,
                                            unsigned int timeout_ms) {
    AgiPqcQuicConnectionState *state = connection_state_get(connection);
    if (!state || timeout_ms == 0 ||
        timeout_ms > AGI_PQC_QUIC_MAX_IO_TIMEOUT_MS) return 0;
    atomic_store_explicit(&state->io_timeout_ms, timeout_ms,
                          memory_order_release);
    return 1;
}

SSL *agi_pqc_quic_stream_open(SSL *connection) {
    SSL *stream;
    if (!connection || !SSL_is_init_finished(connection) ||
        !agi_pqc_quic_tls_verify_peer(connection))
        return NULL;
    stream = SSL_new_stream(connection, 0);
    if (!stream) return NULL;
    if (SSL_set_blocking_mode(stream, 0) != 1 ||
        !connection_stream_reserve(connection, stream)) {
        SSL_free(stream);
        return NULL;
    }
    return stream;
}

SSL *agi_pqc_quic_stream_accept(SSL *connection) {
    SSL *stream;
    AgiPqcQuicConnectionState *connection_state;
    if (!connection || !SSL_is_init_finished(connection) ||
        !agi_pqc_quic_tls_verify_peer(connection))
        return NULL;
    connection_state = connection_state_get(connection);
    if (!connection_state) return NULL;
    {
        AgiPqcDeadline deadline;
        unsigned int timeout_ms = atomic_load_explicit(
            &connection_state->io_timeout_ms, memory_order_acquire);
        if (!deadline_start(&deadline, timeout_ms)) return NULL;
        for (;;) {
            stream = SSL_accept_stream(connection, 0);
            if (stream) break;
            if (!stream_wait(connection, SSL_POLL_EVENT_ISB, &deadline))
                return NULL;
        }
    }
    if (SSL_set_blocking_mode(stream, 0) != 1 ||
        SSL_get_stream_type(stream) != SSL_STREAM_TYPE_BIDI ||
        !connection_stream_reserve(connection, stream)) {
        (void)SSL_stream_reset(stream, NULL, 0);
        SSL_free(stream);
        return NULL;
    }
    return stream;
}

agi_status agi_pqc_quic_stream_send(SSL *stream,
                                    const AgiWireMessage *message) {
    unsigned char frame[4 + AGI_WIRE_MAX_DATAGRAM];
    size_t encoded = 0;
    AgiPqcDeadline deadline;
    AgiPqcQuicConnectionState *state;
    unsigned int timeout_ms;
    if (!stream || !message) return AGI_ERR_INVALID;
    state = stream_connection_state(stream);
    timeout_ms = stream_timeout_ms(stream);
    if (!state || !timeout_ms || !deadline_start(&deadline, timeout_ms))
        return AGI_ERR_IO;
    if (agi_wire_encode(message, frame + 4, AGI_WIRE_MAX_DATAGRAM,
                        &encoded) != AGI_OK)
        return AGI_ERR_INVALID;
    frame[0] = (unsigned char)(encoded >> 24);
    frame[1] = (unsigned char)(encoded >> 16);
    frame[2] = (unsigned char)(encoded >> 8);
    frame[3] = (unsigned char)encoded;
    if (!tenant_bytes_consume(state, encoded, &deadline) ||
        !ssl_write_all_deadline(stream, frame, encoded + 4, &deadline) ||
        SSL_stream_conclude(stream, 0) != 1)
        return AGI_ERR_IO;
    return AGI_OK;
}

agi_status agi_pqc_quic_stream_receive(SSL *stream,
                                       AgiWireMessage *message,
                                       void *payload_buffer,
                                       size_t payload_capacity) {
    unsigned char frame[4 + AGI_WIRE_MAX_DATAGRAM];
    uint32_t encoded;
    AgiWireMessage decoded;
    AgiPqcDeadline deadline;
    AgiPqcQuicConnectionState *state;
    unsigned int timeout_ms;
    if (!stream || !message || (!payload_buffer && payload_capacity))
        return AGI_ERR_INVALID;
    state = stream_connection_state(stream);
    timeout_ms = stream_timeout_ms(stream);
    if (!state || !timeout_ms || !deadline_start(&deadline, timeout_ms))
        return AGI_ERR_IO;
    if (!ssl_read_all_deadline(stream, frame, 4, &deadline)) {
        fprintf(stderr, "QUIC receive failed reading frame prefix\\n");
        return AGI_ERR_IO;
    }
    encoded = ((uint32_t)frame[0] << 24) | ((uint32_t)frame[1] << 16) |
              ((uint32_t)frame[2] << 8) | (uint32_t)frame[3];
    if (encoded < AGI_WIRE_HEADER_SIZE || encoded > AGI_WIRE_MAX_DATAGRAM)
        return AGI_ERR_INVALID;
    if (!tenant_bytes_consume(state, encoded, &deadline)) {
        fprintf(stderr, "QUIC receive failed tenant byte budget (%u bytes)\\n",
                (unsigned)encoded);
        return AGI_ERR_IO;
    }
    if (!ssl_read_all_deadline(stream, frame + 4, encoded, &deadline)) {
        fprintf(stderr, "QUIC receive failed reading %u-byte frame\\n",
                (unsigned)encoded);
        return AGI_ERR_IO;
    }
    if (agi_wire_decode(frame + 4, encoded, &decoded) != AGI_OK) {
        fprintf(stderr, "QUIC receive failed wire decode\\n");
        return AGI_ERR_IO;
    }
    if (decoded.payload_size > payload_capacity) return AGI_ERR_FULL;
    {
        agi_status replay_status = replay_window_check_and_record(
            state, &decoded, frame + 4, encoded);
        if (replay_status != AGI_OK) return replay_status;
    }
    if (decoded.payload_size)
        memcpy(payload_buffer, decoded.payload, decoded.payload_size);
    *message = decoded;
    message->payload = payload_buffer;
    return AGI_OK;
}

void agi_pqc_quic_stream_close(SSL *stream) {
    SSL_free(stream);
}

#else

struct AgiPqcQuicListener { int unavailable; };
AgiPqcQuicListener *agi_pqc_quic_listener_open(SSL_CTX *ctx, const char *host,
                                                const char *service) {
    (void)ctx; (void)host; (void)service; return NULL;
}
SSL *agi_pqc_quic_listener_accept(AgiPqcQuicListener *listener) {
    (void)listener; return NULL;
}
int agi_pqc_quic_connection_set_io_timeout(SSL *connection, unsigned int timeout_ms) { (void)connection; (void)timeout_ms; return 0; }
int agi_pqc_quic_listener_set_handshake_timeout(
    AgiPqcQuicListener *listener, unsigned int timeout_ms) {
    (void)listener; (void)timeout_ms; return 0;
}
int agi_pqc_quic_listener_begin_drain(AgiPqcQuicListener *listener) { (void)listener; return 0; }
int agi_pqc_quic_listener_set_tenant_connection_limit(AgiPqcQuicListener *listener, const char *tenant_id, unsigned int maximum) { (void)listener; (void)tenant_id; (void)maximum; return 0; }
unsigned int agi_pqc_quic_listener_active_tenant_connections(AgiPqcQuicListener *listener, const char *tenant_id) { (void)listener; (void)tenant_id; return 0; }
int agi_pqc_quic_listener_set_tenant_byte_rate_limit(
    AgiPqcQuicListener *listener, const char *tenant_id,
    uint64_t bytes_per_second, uint64_t burst_bytes) {
    (void)listener; (void)tenant_id; (void)bytes_per_second;
    (void)burst_bytes; return 0;
}

int agi_pqc_quic_listener_is_draining(AgiPqcQuicListener *listener) { (void)listener; return 0; }
void agi_pqc_quic_listener_close(AgiPqcQuicListener *listener) { (void)listener; }
int agi_pqc_quic_listener_set_connection_limit(
    AgiPqcQuicListener *listener, unsigned int maximum) {
    (void)listener; (void)maximum; return 0;
}
unsigned int agi_pqc_quic_listener_active_connections(
    AgiPqcQuicListener *listener) {
    (void)listener; return 0;
}
SSL *agi_pqc_quic_client_connect_with_timeout(
    SSL_CTX *ctx, const char *host, const char *service,
    const char *peer_name, unsigned int timeout_ms) {
    (void)ctx; (void)host; (void)service; (void)peer_name;
    (void)timeout_ms; return NULL;
}
SSL *agi_pqc_quic_client_connect(SSL_CTX *ctx, const char *host,
                                  const char *service, const char *peer_name) {
    (void)ctx; (void)host; (void)service; (void)peer_name; return NULL;
}
void agi_pqc_quic_connection_close(SSL *connection) { (void)connection; }
int agi_pqc_quic_connection_identity(SSL *connection,
                                     AgiPqcPeerIdentity *identity) {
    (void)connection; (void)identity; return 0;
}
int agi_pqc_quic_connection_set_stream_limit(SSL *connection,
                                              unsigned int maximum) {
    (void)connection; (void)maximum; return 0;
}
unsigned int agi_pqc_quic_connection_active_streams(SSL *connection) {
    (void)connection; return 0;
}
SSL *agi_pqc_quic_stream_open(SSL *connection) { (void)connection; return NULL; }
SSL *agi_pqc_quic_stream_accept(SSL *connection) { (void)connection; return NULL; }
agi_status agi_pqc_quic_stream_send(SSL *stream, const AgiWireMessage *message) {
    (void)stream; (void)message; return AGI_ERR_STATE;
}
agi_status agi_pqc_quic_stream_receive(SSL *stream, AgiWireMessage *message,
                                       void *payload_buffer, size_t payload_capacity) {
    (void)stream; (void)message; (void)payload_buffer; (void)payload_capacity;
    return AGI_ERR_STATE;
}
void agi_pqc_quic_stream_close(SSL *stream) { (void)stream; }
#endif
