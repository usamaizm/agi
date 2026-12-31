#ifndef PLACEHOLDER_CAPABILITY_H
#define PLACEHOLDER_CAPABILITY_H

#include <stddef.h>

/*
 * placeholder_capability — honest unavailable-with-reason reporting
 * for the 18 placeholder modules (handler audit, main b2fc198):
 * hearing, http, https, i2p, internet, ip, ipv4, ipv6, motor,
 * network, networks, p2p, server, socket, sockets, speech, tcp,
 * vision.
 *
 * None of these modules has the backend its name implies: no
 * microphone, camera, synthesiser, actuator, or network stack is
 * run by this code. What exists is local bookkeeping only —
 * producer-reported descriptors recorded exactly, labels stored,
 * plans advanced in memory. This table is the single place that
 * says so, per module, with the reason and the exact scope of the
 * local bookkeeping, so capability probes, `agi doctor`, and the
 * handlers cannot drift apart: a module listed here must never be
 * reported as available, and its operation APIs (where they exist)
 * return the recorded unsupported status instead of simulating
 * success.
 *
 * This is reporting, not a backend. Adding a real backend means
 * removing the entry here in the same change that wires the
 * backend, its handler, and its tests — never before.
 */

typedef struct {
    const char* module;          /* registered module name */
    const char* capability;      /* the named external capability */
    const char* reason;          /* why it is unavailable */
    const char* local_scope;     /* what the local bookkeeping does */
    int unsupported_status;      /* status operation APIs return;
                                    0 = no operation API exists,
                                    bookkeeping only */
} PlaceholderCapability;

/* Number of placeholder modules reported. */
size_t placeholder_capability_count(void);

/* Entry by index, or NULL when out of range. Entries are sorted
 * by module name and every entry reports unavailable. */
const PlaceholderCapability* placeholder_capability_at(size_t index);

/* Entry by module name, or NULL when the module is not a reported
 * placeholder (NULL/empty names also return NULL). A NULL result
 * makes no availability claim about other modules. */
const PlaceholderCapability* placeholder_capability_find(const char* module);

/* 1 when the named module is a reported placeholder whose named
 * capability is unavailable, else 0. */
int placeholder_capability_unavailable(const char* module);

#endif
