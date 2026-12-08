#include "interconnect.h"

#include <string.h>

static InterconnectBackend backends[INTERCONNECT_MAX_BACKENDS];
static size_t backend_count;

static InterconnectProvider providers[INTERCONNECT_MAX_PROVIDERS];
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
                            int below_priority,
                            int enforce_priority_limit) {
    size_t best_index = provider_count;

    for (size_t i = 0; i < provider_count; ++i) {
        if (!provider_matches(&providers[i], requirements, payload_size)) {
            continue;
        }

        if (enforce_priority_limit &&
            providers[i].priority >= below_priority) {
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
        memmove(&providers[index], &providers[index + 1],
                (provider_count - index - 1) * sizeof(providers[0]));
    }

    --provider_count;
    memset(&providers[provider_count], 0, sizeof(providers[0]));

    return AGI_OK;
}

agi_status interconnect_select_provider(
    const InterconnectRequirements *requirements,
    InterconnectSelection *selection) {
    size_t index;

    if (!requirements || !selection) {
        return AGI_ERR_INVALID;
    }

    index = best_provider(requirements, 0, 0, 0);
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

    index = best_provider(requirements, payload_size, 0, 0);
    while (index != provider_count && attempts++ < provider_count) {
        status = providers[index].send(providers[index].context,
                                       source, target, payload,
                                       payload_size, message_type, correlation_id);
        if (status == AGI_OK) {
            copy_selection(selection, &providers[index]);
            return AGI_OK;
        }

        if (status != AGI_ERR_NOT_FOUND && status != AGI_ERR_STATE) {
            return status;
        }

        index = best_provider(requirements, payload_size,
                              providers[index].priority, 1);
    }

    return status;
}

void interconnect_reset(void) {
    memset(backends, 0, sizeof(backends));
    backend_count = 0;
    memset(providers, 0, sizeof(providers));
    provider_count = 0;
}
