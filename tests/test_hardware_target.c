#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../arch.h"
#include "../hardware_target.h"

int main(void) {
    HardwareTarget target;
    HardwareTarget host;
    int i;

    /* Catalogue: non-empty, every profile well-formed, names unique. */
    assert(hardware_target_count() >= 1);
    for (i = 0; i < hardware_target_count(); i++) {
        int j;
        assert(hardware_target_info(i, &target) == 0);
        assert(target.name && target.name[0]);
        assert(target.arch && target.arch[0]);
        assert(target.os_family && target.os_family[0]);
        assert(target.pointer_bits == 32 || target.pointer_bits == 64);
        for (j = i + 1; j < hardware_target_count(); j++) {
            HardwareTarget other;
            assert(hardware_target_info(j, &other) == 0);
            assert(strcmp(target.name, other.name) != 0);
        }
        /* Round-trip by exact name. */
        {
            HardwareTarget found;
            assert(hardware_target_by_name(target.name, &found) == 0);
            assert(strcmp(found.name, target.name) == 0);
            assert(found.pointer_bits == target.pointer_bits);
        }
    }

    /* Honest states today: software where software exists, hardware
     * transports unavailable, nothing MEASURED anywhere. */
    for (i = 0; i < hardware_target_count(); i++) {
        int t;
        assert(hardware_target_info(i, &target) == 0);
        assert(hardware_target_transport_state(
                   &target, HARDWARE_TRANSPORT_LOCAL_BUS) ==
               HARDWARE_CAPABILITY_SOFTWARE);
        assert(hardware_target_transport_state(
                   &target, HARDWARE_TRANSPORT_ETHERNET_UDP) ==
               HARDWARE_CAPABILITY_SOFTWARE);
        assert(hardware_target_transport_state(
                   &target, HARDWARE_TRANSPORT_LEGACY_BRIDGE) ==
               HARDWARE_CAPABILITY_SOFTWARE);
        assert(hardware_target_transport_state(
                   &target, HARDWARE_TRANSPORT_PCIE) ==
               HARDWARE_CAPABILITY_UNAVAILABLE);
        assert(hardware_target_transport_state(
                   &target, HARDWARE_TRANSPORT_CXL) ==
               HARDWARE_CAPABILITY_UNAVAILABLE);
        assert(hardware_target_transport_state(
                   &target, HARDWARE_TRANSPORT_UCIE) ==
               HARDWARE_CAPABILITY_UNAVAILABLE);
        for (t = 0; t < HARDWARE_TRANSPORT_COUNT; t++)
            assert(hardware_target_transport_state(
                       &target, (HardwareTransport)t) <
                   HARDWARE_CAPABILITY_MEASURED);
    }

    /* Fail-closed lookups leave the output untouched. */
    memset(&target, 0xA5, sizeof(target));
    assert(hardware_target_by_name("no-such-board", &target) == -1);
    assert(hardware_target_by_name(NULL, &target) == -1);
    assert(hardware_target_by_name("x86_64-posix", NULL) == -1);
    assert(hardware_target_info(-1, &target) == -1);
    assert(hardware_target_info(hardware_target_count(), &target) == -1);
    assert(hardware_target_info(0, NULL) == -1);
    assert(hardware_target_current(NULL) == -1);
    {
        unsigned char bytes[sizeof(target)];
        memset(bytes, 0xA5, sizeof(bytes));
        assert(memcmp(&target, bytes, sizeof(target)) == 0);
    }

    /* Host probe mirrors arch.c exactly and matches itself. */
    assert(hardware_target_current(&host) == 0);
    assert(strcmp(host.name, "host") == 0);
    assert(strcmp(host.arch, arch_name()) == 0);
    assert(strcmp(host.os_family, arch_os_family()) == 0);
    assert(host.pointer_bits == arch_pointer_bits());
    assert(host.little_endian == arch_is_little_endian());
    assert(hardware_target_matches_host(&host) == 1);
    assert(hardware_target_matches_host(NULL) == 0);

    /* Exactly the catalogue profile for this host (if any) matches;
     * a profile with a different arch never does. */
    for (i = 0; i < hardware_target_count(); i++) {
        assert(hardware_target_info(i, &target) == 0);
        if (strcmp(target.arch, arch_name()) != 0)
            assert(hardware_target_matches_host(&target) == 0);
    }

    /* Requirements: software requirements met, hardware ones unmet,
     * measured requirements unmet everywhere today, invalid bits and
     * NULL targets fail closed. */
    assert(hardware_target_unmet(&host,
                                 (1u << HARDWARE_TRANSPORT_LOCAL_BUS) |
                                     (1u << HARDWARE_TRANSPORT_ETHERNET_UDP),
                                 0) == 0);
    assert(hardware_target_unmet(&host, (1u << HARDWARE_TRANSPORT_PCIE), 0) ==
           (1u << HARDWARE_TRANSPORT_PCIE));
    assert(hardware_target_unmet(&host, 0,
                                 (1u << HARDWARE_TRANSPORT_LOCAL_BUS)) ==
           (1u << HARDWARE_TRANSPORT_LOCAL_BUS));
    assert(hardware_target_unmet(&host, (1u << 20), 0) == (1u << 20));
    assert(hardware_target_unmet(NULL, (1u << HARDWARE_TRANSPORT_LOCAL_BUS),
                                 0) ==
           (1u << HARDWARE_TRANSPORT_LOCAL_BUS));
    assert(hardware_target_unmet(&host, 0, 0) == 0);

    /* Invalid transport queries read as unavailable, never support. */
    assert(hardware_target_transport_state(&host, HARDWARE_TRANSPORT_COUNT) ==
           HARDWARE_CAPABILITY_UNAVAILABLE);
    assert(hardware_target_transport_state(NULL, HARDWARE_TRANSPORT_LOCAL_BUS) ==
           HARDWARE_CAPABILITY_UNAVAILABLE);
    assert(hardware_transport_name(HARDWARE_TRANSPORT_PCIE) != NULL);
    assert(strcmp(hardware_transport_name(HARDWARE_TRANSPORT_UCIE), "ucie") == 0);
    assert(hardware_transport_name(HARDWARE_TRANSPORT_COUNT) == NULL);

    printf("test_hardware_target: OK\n");
    return 0;
}
