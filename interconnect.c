#include "interconnect.h"

#include <string.h>

static InterconnectBackend backends[INTERCONNECT_MAX_BACKENDS];
static size_t backend_count;

static InterconnectProvider providers[INTERCONNECT_MAX_PROVIDERS];
static uint64_t provider_attempts[INTERCONNECT_MAX_PROVIDERS];
static uint64_t provider_successes[INTERCONNECT_MAX_PROVIDERS];
static uint64_t provider_fallbacks[INTERCONNECT_MAX_PROVIDERS];
static size_t provider_count;

static int path_valid(InterconnectPath path) {
    if (path.link == INTERCONNECT_LINK_UCIE ||
        path.link == INTERCONNECT_LINK_PCIE) {
        return path.protocol == INTERCONNECT_PROTOCOL_PCIE ||
               path.protocol == INTERCONNECT_PROTOCOL_CXL;
    }

    return path.link == INTERCONNECT_LINK_ETHERNET &&
           path.protocol == INTERCONNECT_PROTOCOL_ETHERNET;
}

static int path_equal(InterconnectPath left, InterconnectPath right) {
    return left.link == right.link && left.protocol == right.protocol;
}

static size_t find_backend(InterconnectPath path) {
    for (size_t i = 0; i < backend_count; ++i) {
        if (path_equal(backends[i].path, path)) {
            return i;
        }
    }

    return backend_count;
}

static int transport_valid(InterconnectTransport transport) {
    return transport >= INTERCONNECT_TRANSPORT_UCIE &&
           transport <= INTERCONNECT_TRANSPORT_LEGACY_STORAGE;
}

static size_t find_provider(const char *name) {
    for (size_t i = 0; i < provider_count; ++i) {
        if (strcmp(providers[i].name, name) == 0) {
            return i;
        }
    }

    return provider_count;
}

static int provider_matches(const InterconnectProvider *provider,
                            const InterconnectRequirements *requirements,
                            size_t payload_size) {
    const InterconnectCapabilities *capabilities = &provider->capabilities;

    if ((capabilities->flags & requirements->required_flags) !=
        requirements->required_flags) {
        return 0;
    }

    if (requirements->minimum_payload_bytes != 0 &&
        capabilities->max_payload_bytes != 0 &&
        capabilities->max_payload_bytes < requirements->minimum_payload_bytes) {
        return 0;
    }

    if (payload_size != 0 && capabilities->max_payload_bytes != 0 &&
        (uint64_t)payload_size > capabilities->max_payload_bytes) {
        return 0;
    }

    if (capabilities->protocol_revision <
        requirements->minimum_protocol_revision) {
        return 0;
    }

    if (!requirements->allow_legacy &&
        (capabilities->flags & INTERCONNECT_CAP_LEGACY) != 0) {
        return 0;
    }

    if (!requirements->allow_software &&
        (capabilities->flags & INTERCONNECT_CAP_SOFTWARE) != 0) {
        return 0;
    }

    return 1;
}

static size_t best_provider(const InterconnectRequirements *requirements,
                            size_t payload_size,
                            uint32_t tried_mask) {
    size_t best_index = provider_count;

    for (size_t i = 0; i < provider_count; ++i) {
        if ((tried_mask & (UINT32_C(1) << i)) != 0) {
            continue;
        }
        if (!provider_matches(&providers[i], requirements, payload_size)) {
            continue;
        }

        if (best_index == provider_count ||
            providers[i].priority > providers[best_index].priority) {
            best_index = i;
        }
    }

    return best_index;
}

static void copy_selection(InterconnectSelection *selection,
                           const InterconnectProvider *provider) {
    if (!selection || !provider) {
        return;
    }

    memset(selection, 0, sizeof(*selection));
    memcpy(selection->provider_name, provider->name,
           strlen(provider->name) + 1);
    selection->transport = provider->transport;
    selection->capabilities = provider->capabilities;
}

agi_status interconnect_register_backend(InterconnectPath path,
                                          const char *name,
                                          InterconnectSendFn send,
                                          void *context) {
    InterconnectBackend *backend;
    size_t name_length;

    if (!path_valid(path) || !name || !name[0] || !send) {
        return AGI_ERR_INVALID;
    }

    name_length = strlen(name);
    if (name_length >= sizeof(backends[0].name)) {
        return AGI_ERR_INVALID;
    }

    if (find_backend(path) != backend_count) {
        return AGI_ERR_STATE;
    }

    if (backend_count >= INTERCONNECT_MAX_BACKENDS) {
        return AGI_ERR_FULL;
    }

    backend = &backends[backend_count++];
    memset(backend, 0, sizeof(*backend));
    backend->path = path;
    backend->send = send;
    backend->context = context;
    memcpy(backend->name, name, name_length + 1);

    return AGI_OK;
}

agi_status interconnect_unregister_backend(InterconnectPath path) {
    size_t index = find_backend(path);

    if (index == backend_count) {
        return AGI_ERR_NOT_FOUND;
    }

    if (index + 1 < backend_count) {
        memmove(&backends[index], &backends[index + 1],
                (backend_count - index - 1) * sizeof(backends[0]));
    }

    --backend_count;
    memset(&backends[backend_count], 0, sizeof(backends[0]));

    return AGI_OK;
}

agi_status interconnect_send(InterconnectPath path,
                             const char *source,
                             const char *target,
                             const void *payload,
                             size_t payload_size,
                             uint64_t correlation_id) {
    size_t index;

    if (!path_valid(path) || !source || !source[0] ||
        !target || !target[0] || (payload_size != 0 && !payload)) {
        return AGI_ERR_INVALID;
    }

    index = find_backend(path);
    if (index == backend_count) {
        return AGI_ERR_NOT_FOUND;
    }

    return backends[index].send(backends[index].context, source, target,
                                payload, payload_size, MSG_NOTIFY, correlation_id);
}

int interconnect_backend_registered(InterconnectPath path) {
    return path_valid(path) && find_backend(path) != backend_count;
}

agi_status interconnect_register_provider(const char *name,
                                          InterconnectTransport transport,
                                          int priority,
                                          InterconnectCapabilities capabilities,
                                          InterconnectSendFn send,
                                          void *context) {
    InterconnectProvider *provider;
    size_t name_length;

    if (!name || !name[0] || !transport_valid(transport) || !send) {
        return AGI_ERR_INVALID;
    }

    name_length = strlen(name);
    if (name_length >= sizeof(providers[0].name)) {
        return AGI_ERR_INVALID;
    }

    if (find_provider(name) != provider_count) {
        return AGI_ERR_STATE;
    }

    if (provider_count >= INTERCONNECT_MAX_PROVIDERS) {
        return AGI_ERR_FULL;
    }

    provider = &providers[provider_count++];
    memset(provider, 0, sizeof(*provider));
    provider->transport = transport;
    provider->priority = priority;
    provider->capabilities = capabilities;
    provider->send = send;
    provider->context = context;
    memcpy(provider->name, name, name_length + 1);

    return AGI_OK;
}

agi_status interconnect_unregister_provider(const char *name) {
    size_t index;

    if (!name || !name[0]) {
        return AGI_ERR_INVALID;
    }

    index = find_provider(name);
    if (index == provider_count) {
        return AGI_ERR_NOT_FOUND;
    }

    if (index + 1 < provider_count) {
        size_t tail = provider_count - index - 1;
        memmove(&providers[index], &providers[index + 1], tail * sizeof(providers[0]));
        memmove(&provider_attempts[index], &provider_attempts[index + 1], tail * sizeof(provider_attempts[0]));
        memmove(&provider_successes[index], &provider_successes[index + 1], tail * sizeof(provider_successes[0]));
        memmove(&provider_fallbacks[index], &provider_fallbacks[index + 1], tail * sizeof(provider_fallbacks[0]));
    }

    --provider_count;
    memset(&providers[provider_count], 0, sizeof(providers[0]));
    provider_attempts[provider_count] = 0;
    provider_successes[provider_count] = 0;
    provider_fallbacks[provider_count] = 0;

    return AGI_OK;
}

agi_status interconnect_select_provider(
    const InterconnectRequirements *requirements,
    InterconnectSelection *selection) {
    size_t index;

    if (!requirements || !selection) {
        return AGI_ERR_INVALID;
    }

    index = best_provider(requirements, 0, 0);
    if (index == provider_count) {
        return AGI_ERR_NOT_FOUND;
    }

    copy_selection(selection, &providers[index]);
    return AGI_OK;
}

agi_status interconnect_send_auto(const InterconnectRequirements *requirements,
                                  const char *source,
                                  const char *target,
                                  const void *payload,
                                  size_t payload_size,
                                  MessageType message_type,
                                  uint64_t correlation_id,
                                  InterconnectSelection *selection) {
    size_t index;
    size_t attempts = 0;
    agi_status status = AGI_ERR_NOT_FOUND;

    if (!requirements || !source || !source[0] ||
        !target || !target[0] || (payload_size != 0 && !payload)) {
        return AGI_ERR_INVALID;
    }

    {
        uint32_t tried_mask = 0;
        index = best_provider(requirements, payload_size, tried_mask);
        while (index != provider_count && attempts++ < provider_count) {
            tried_mask |= UINT32_C(1) << index;
            ++provider_attempts[index];
            status = providers[index].send(providers[index].context,
                                           source, target, payload,
                                           payload_size, message_type, correlation_id);
            if (status == AGI_OK) {
                ++provider_successes[index];
                copy_selection(selection, &providers[index]);
                return AGI_OK;
            }
            if (status != AGI_ERR_NOT_FOUND && status != AGI_ERR_STATE) {
                return status;
            }
            ++provider_fallbacks[index];
            index = best_provider(requirements, payload_size, tried_mask);
        }
    }

    return status;
}

size_t interconnect_provider_count(void) { return provider_count; }

static void copy_info(InterconnectProviderInfo *info, size_t index) {
    memset(info, 0, sizeof(*info));
    memcpy(info->provider_name, providers[index].name, strlen(providers[index].name) + 1);
    info->transport = providers[index].transport;
    info->priority = providers[index].priority;
    info->capabilities = providers[index].capabilities;
    info->attempts = provider_attempts[index];
    info->successes = provider_successes[index];
    info->fallbacks = provider_fallbacks[index];
}

agi_status interconnect_provider_info(size_t index, InterconnectProviderInfo *info) {
    if (!info) return AGI_ERR_INVALID;
    if (index >= provider_count) return AGI_ERR_NOT_FOUND;
    copy_info(info, index);
    return AGI_OK;
}

agi_status interconnect_find_provider(const char *name, InterconnectProviderInfo *info) {
    size_t index;
    if (!name || !name[0] || !info) return AGI_ERR_INVALID;
    index = find_provider(name);
    if (index == provider_count) return AGI_ERR_NOT_FOUND;
    copy_info(info, index);
    return AGI_OK;
}

const char *interconnect_transport_name(InterconnectTransport transport) {
    switch (transport) {
    case INTERCONNECT_TRANSPORT_UCIE: return "ucie";
    case INTERCONNECT_TRANSPORT_CXL: return "cxl";
    case INTERCONNECT_TRANSPORT_PCIE: return "pcie";
    case INTERCONNECT_TRANSPORT_ETHERNET: return "ethernet";
    case INTERCONNECT_TRANSPORT_SHARED_MEMORY: return "shared_memory";
    case INTERCONNECT_TRANSPORT_SOCKET: return "socket";
    case INTERCONNECT_TRANSPORT_IN_PROCESS: return "in_process";
    case INTERCONNECT_TRANSPORT_LEGACY_BUS: return "legacy_bus";
    case INTERCONNECT_TRANSPORT_LEGACY_STORAGE: return "legacy_storage";
    default: return "unknown";
    }
}

void interconnect_reset(void) {
    memset(backends, 0, sizeof(backends));
    backend_count = 0;
    memset(providers, 0, sizeof(providers));
    memset(provider_attempts, 0, sizeof(provider_attempts));
    memset(provider_successes, 0, sizeof(provider_successes));
    memset(provider_fallbacks, 0, sizeof(provider_fallbacks));
    provider_count = 0;
}
