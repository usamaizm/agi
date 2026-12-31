#include "hardware_target.h"

#include <string.h>

#include "arch.h"

/*
 * Transport states shared by every profile today. The local bus and
 * the Ethernet/UDP provider are real, tested software; the legacy
 * bridge registers only its software loopback; PCIe, CXL and UCIe
 * have no hardware path at all (the "UCIe" route is a labelled
 * software fabric over the local bus). A profile may only diverge
 * from this table with measured evidence on named hardware.
 */
#define HW_TRANSPORTS_TODAY                                                    \
    {                                                                          \
        HARDWARE_CAPABILITY_SOFTWARE,    /* local bus */                       \
        HARDWARE_CAPABILITY_SOFTWARE,    /* ethernet/udp provider */           \
        HARDWARE_CAPABILITY_UNAVAILABLE, /* pcie: no device path */            \
        HARDWARE_CAPABILITY_UNAVAILABLE, /* cxl: no coherency path */          \
        HARDWARE_CAPABILITY_UNAVAILABLE, /* ucie: no package target */         \
        HARDWARE_CAPABILITY_SOFTWARE     /* legacy bridge: loopback only */    \
    }

static const HardwareTarget kProfiles[] = {
    { "x86_64-posix",   "x86_64",  "posix",   64, 1, HW_TRANSPORTS_TODAY },
    { "x86_64-windows", "x86_64",  "windows", 64, 1, HW_TRANSPORTS_TODAY },
    { "aarch64-posix",  "aarch64", "posix",   64, 1, HW_TRANSPORTS_TODAY },
    { "aarch64-windows","aarch64", "windows", 64, 1, HW_TRANSPORTS_TODAY },
    { "x86-posix",      "x86",     "posix",   32, 1, HW_TRANSPORTS_TODAY },
    { "arm-posix",      "arm",     "posix",   32, -1, HW_TRANSPORTS_TODAY },
};

int hardware_target_count(void) {
    return (int)(sizeof(kProfiles) / sizeof(kProfiles[0]));
}

int hardware_target_info(int index, HardwareTarget* out) {
    if (!out || index < 0 || index >= hardware_target_count()) return -1;
    *out = kProfiles[index];
    return 0;
}

int hardware_target_by_name(const char* name, HardwareTarget* out) {
    int i;
    if (!name || !out) return -1;
    for (i = 0; i < hardware_target_count(); i++) {
        if (strcmp(name, kProfiles[i].name) == 0) {
            *out = kProfiles[i];
            return 0;
        }
    }
    return -1;
}

int hardware_target_current(HardwareTarget* out) {
    static const HardwareCapabilityState today[HARDWARE_TRANSPORT_COUNT] =
        HW_TRANSPORTS_TODAY;
    if (!out) return -1;
    out->name = "host";
    out->arch = arch_name();
    out->os_family = arch_os_family();
    out->pointer_bits = arch_pointer_bits();
    out->little_endian = arch_is_little_endian();
    memcpy(out->transports, today, sizeof(today));
    return 0;
}

HardwareCapabilityState hardware_target_transport_state(
    const HardwareTarget* target, HardwareTransport transport) {
    if (!target || transport < 0 || transport >= HARDWARE_TRANSPORT_COUNT)
        return HARDWARE_CAPABILITY_UNAVAILABLE;
    return target->transports[transport];
}

unsigned hardware_target_unmet(const HardwareTarget* target,
                               unsigned required, unsigned measured) {
    unsigned unmet = 0;
    int t;
    /* Bits naming no transport can never be satisfied. */
    unmet |= (required | measured) &
             ~((HARDWARE_TRANSPORT_COUNT >= 32)
                   ? ~0u
                   : ((1u << HARDWARE_TRANSPORT_COUNT) - 1u));
    for (t = 0; t < HARDWARE_TRANSPORT_COUNT; t++) {
        HardwareCapabilityState state =
            hardware_target_transport_state(target, (HardwareTransport)t);
        if ((required & (1u << t)) && state < HARDWARE_CAPABILITY_SOFTWARE)
            unmet |= (1u << t);
        if ((measured & (1u << t)) && state < HARDWARE_CAPABILITY_MEASURED)
            unmet |= (1u << t);
    }
    return unmet;
}

int hardware_target_matches_host(const HardwareTarget* target) {
    if (!target || !target->arch || !target->os_family) return 0;
    if (strcmp(target->arch, arch_name()) != 0) return 0;
    if (strcmp(target->os_family, arch_os_family()) != 0) return 0;
    if (target->pointer_bits != arch_pointer_bits()) return 0;
    if (target->little_endian >= 0 &&
        target->little_endian != arch_is_little_endian())
        return 0;
    return 1;
}

const char* hardware_transport_name(HardwareTransport transport) {
    switch (transport) {
        case HARDWARE_TRANSPORT_LOCAL_BUS: return "local_bus";
        case HARDWARE_TRANSPORT_ETHERNET_UDP: return "ethernet_udp";
        case HARDWARE_TRANSPORT_PCIE: return "pcie";
        case HARDWARE_TRANSPORT_CXL: return "cxl";
        case HARDWARE_TRANSPORT_UCIE: return "ucie";
        case HARDWARE_TRANSPORT_LEGACY_BRIDGE: return "legacy_bridge";
        default: return NULL;
    }
}
