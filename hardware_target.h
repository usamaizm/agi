#ifndef HARDWARE_TARGET_H
#define HARDWARE_TARGET_H

/*
 * hardware_target — named hardware target profiles and honest
 * capability reporting (lane AD).
 *
 * The first real hardware target (board/package) is still an open
 * owner question (docs/INTERCONNECT_ARCHITECTURE.md), and no L1
 * hardware backend exists yet: PCIe/CXL/UCIe are labels over a
 * software fabric, Ethernet is a UDP provider, and the legacy bridge
 * registers only a software loopback. This module makes that state
 * explicit and machine-checkable instead of leaving it in prose:
 *
 *  - a small catalogue of named target profiles (arch + OS family +
 *    pointer width + endianness) AGI is built for today;
 *  - a probe of the current host built on arch.c, the one place that
 *    answers "what machine is this?";
 *  - per-transport capability states that distinguish a software
 *    implementation that exists from hardware that does not, so a
 *    caller can never mistake a provider label for a device.
 *
 * Infrastructure beside arch.c / node_bus.c, not a registered module;
 * no production caller yet. Fail-closed throughout: unknown names,
 * invalid capabilities and NULL outputs are rejected with the output
 * untouched. Nothing here claims hardware, compliance, or measured
 * performance; when a real target is chosen, its profile gains
 * MEASURED states only with evidence.
 */

typedef enum {
    /* No implementation of any kind; requiring it must fail. */
    HARDWARE_CAPABILITY_UNAVAILABLE = 0,
    /* A software implementation exists and is tested (e.g. the
     * in-process bus, the Ethernet/UDP provider, the legacy-bridge
     * loopback). This is not the hardware the name suggests. */
    HARDWARE_CAPABILITY_SOFTWARE = 1,
    /* Real hardware path, verified on a named target. No profile
     * reports this today; it exists so the claim has a place to go
     * only when it becomes true. */
    HARDWARE_CAPABILITY_MEASURED = 2
} HardwareCapabilityState;

typedef enum {
    HARDWARE_TRANSPORT_LOCAL_BUS = 0,   /* in-process kernel ports */
    HARDWARE_TRANSPORT_ETHERNET_UDP,    /* Ethernet/UDP provider */
    HARDWARE_TRANSPORT_PCIE,
    HARDWARE_TRANSPORT_CXL,
    HARDWARE_TRANSPORT_UCIE,
    HARDWARE_TRANSPORT_LEGACY_BRIDGE,   /* ISA/SCSI/serial/PS2/PATA/SATA */
    HARDWARE_TRANSPORT_COUNT
} HardwareTransport;

typedef struct {
    const char* name;          /* "x86_64-posix", "aarch64-posix", ... */
    const char* arch;          /* arch_name() vocabulary */
    const char* os_family;     /* arch_os_family() vocabulary */
    int pointer_bits;          /* 32 or 64 */
    int little_endian;         /* 1 little, 0 big, -1 not fixed by profile */
    HardwareCapabilityState transports[HARDWARE_TRANSPORT_COUNT];
} HardwareTarget;

/* Number of named profiles in the catalogue (>= 1). */
int hardware_target_count(void);

/* Copy profile `index` into *out. Returns 0 on success, -1 on an
 * out-of-range index or NULL out (out untouched). */
int hardware_target_info(int index, HardwareTarget* out);

/* Look a profile up by exact name. Returns 0 on success, -1 on an
 * unknown name or NULL argument (out untouched): no guessing, no
 * nearest match. */
int hardware_target_by_name(const char* name, HardwareTarget* out);

/* Probe the current host via arch.c. The returned profile is named
 * "host", carries the measured arch/OS/pointer-width/endianness, and
 * reports the same honest transport states as the catalogue: local
 * bus and Ethernet/UDP in software, legacy bridge loopback-only
 * (software), PCIe/CXL/UCIe unavailable. Returns 0, or -1 on NULL. */
int hardware_target_current(HardwareTarget* out);

/* Capability state of one transport on a target. Returns
 * HARDWARE_CAPABILITY_UNAVAILABLE for NULL/invalid input, so a bad
 * query can never read as support. */
HardwareCapabilityState hardware_target_transport_state(
    const HardwareTarget* target, HardwareTransport transport);

/* Check requirements: `required` is a bitmask of (1u << transport)
 * bits that must be at least SOFTWARE, `measured` a bitmask that must
 * be MEASURED. Returns 0 when every requirement is met, otherwise
 * the bitmask of unmet transports. Invalid bits in either mask are
 * reported unmet (fail-closed); a NULL target reports every
 * requested bit unmet. */
unsigned hardware_target_unmet(const HardwareTarget* target,
                               unsigned required, unsigned measured);

/* 1 when the profile's arch/OS/pointer-width match the current host
 * (endianness compared only when the profile fixes it), 0 otherwise
 * including NULL. This is a build-host match check, not evidence the
 * binary was run on that hardware. */
int hardware_target_matches_host(const HardwareTarget* target);

/* Stable lowercase name for a transport ("local_bus", "ethernet_udp",
 * "pcie", "cxl", "ucie", "legacy_bridge"), or NULL if invalid. */
const char* hardware_transport_name(HardwareTransport transport);

#endif
