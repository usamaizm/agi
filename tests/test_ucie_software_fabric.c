#include "interconnect.h"
#include "local_bus.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned calls;
static char seen_source[32], seen_target[32];
static char seen_payload[MAX_MESSAGE_SIZE];
static size_t seen_size;
static MessageType seen_type;
static uintptr_t seen_correlation;

agi_status local_bus_send(const char *source, const char *target, const void *data,
                          size_t size, MessageType type, uint64_t user_data) {
    assert(source && target && data && size <= sizeof(seen_payload));
    ++calls;
    snprintf(seen_source, sizeof(seen_source), "%s", source);
    snprintf(seen_target, sizeof(seen_target), "%s", target);
    memcpy(seen_payload, data, size);
    seen_size = size;
    seen_type = type;
    seen_correlation = user_data;
    return AGI_OK;
}

int main(void) {
    const InterconnectRequirements req = {
        INTERCONNECT_CAP_MESSAGES, 1u, 1u, 0, 1
    };
    InterconnectSelection selected;
    const char payload[] = "ucie software fabric";
    interconnect_reset();

    assert(interconnect_register_ucie_software_provider() == AGI_OK);
    assert(interconnect_register_local_bus_provider() == AGI_OK);
    assert(interconnect_select_provider(&req, &selected) == AGI_OK);
    assert(selected.transport == INTERCONNECT_TRANSPORT_UCIE);
    assert(strcmp(selected.provider_name, "agi-ucie-software-fabric") == 0);
    assert(interconnect_send_auto(&req, "chiplet-a", "chiplet-b", payload,
           sizeof(payload), MSG_NOTIFY, 0x1234u, &selected) == AGI_OK);
    assert(calls == 1);
    assert(strcmp(seen_source, "chiplet-a") == 0);
    assert(strcmp(seen_target, "chiplet-b") == 0);
    assert(seen_type == MSG_NOTIFY);
    assert(seen_size == sizeof(payload));
    assert(memcmp(seen_payload, payload, sizeof(payload)) == 0);
    assert(seen_correlation == (uintptr_t)0x1234u);

    {
        InterconnectRequirements physical_only = req;
        physical_only.allow_software = 0;
        assert(interconnect_select_provider(&physical_only, &selected) ==
               AGI_ERR_NOT_FOUND);
    }
    /* A UCIe-labelled software message adapter is not a substitute for
     * coherent memory, DMA, or remote-host transport. */
    {
        InterconnectRequirements coherent = req;
        coherent.required_flags |= INTERCONNECT_CAP_COHERENT_MEMORY;
        assert(interconnect_select_provider(&coherent, &selected) ==
               AGI_ERR_NOT_FOUND);
    }
    {
        InterconnectRequirements dma = req;
        dma.required_flags |= INTERCONNECT_CAP_DMA;
        assert(interconnect_select_provider(&dma, &selected) ==
               AGI_ERR_NOT_FOUND);
    }
    {
        InterconnectRequirements remote = req;
        remote.required_flags |= INTERCONNECT_CAP_REMOTE;
        assert(interconnect_select_provider(&remote, &selected) ==
               AGI_ERR_NOT_FOUND);
    }
    assert(interconnect_unregister_provider("agi-ucie-software-fabric") == AGI_OK);
    assert(interconnect_unregister_provider("agi-in-process-bus") == AGI_OK);
    interconnect_reset();
    puts("test_ucie_software_fabric: OK");
    return 0;
}
