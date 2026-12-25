#ifndef MODULE_ALIAS_H
#define MODULE_ALIAS_H

/*
 * module_alias.h — keystone prune slice 1: alias descriptors for
 * candidate-merge modules.
 *
 * Direction (Usama, 2026-12-20): the module count is in flux, not
 * a concrete 269. The keystone audit (32 keystone / 28 supporting /
 * 66 candidate-merge / 143 candidate-remove) proposes that
 * candidate-merge modules — plural/synonym overlap groups with
 * thin independent use — eventually fold into a canonical sibling,
 * with the old name preserved as a legacy alias descriptor so
 * anything that learned the old name keeps resolving.
 *
 * This slice is the alias layer only. It deletes nothing, folds
 * no state, and changes no stock wiring: every stock module keeps
 * its handler and port. What it adds is the checked-in, evidence-
 * backed mapping plus a way to build a node-bus descriptor for an
 * alias name (receive-only, report ID in the alias partition,
 * handler supplied by the canonical sibling) so a later slice can
 * retire a stock registration without breaking discovery of the
 * old name.
 *
 * Rules, fail-closed:
 * - An alias resolves to exactly one canonical module; chains are
 *   forbidden (an alias is never another alias's canonical).
 * - Alias descriptors never claim a transmit ID: an alias is a
 *   name, not a producer. It receives on its report ID only.
 * - `error` and `errors` are deliberately absent: both modules
 *   stay, per owner direction; neither aliases the other.
 * - Unknown names resolve to NULL. The table does not guess.
 *
 * Slice-1 groups are the clearest plural/synonym pairs from the
 * audit appendix (both sides candidate-merge, zero production
 * symbol callers at audit base, singular form canonical). Groups
 * needing a judgment call (emotion cluster, awareness cluster,
 * learn/learning, test/tests, x variants, calendar/time) are
 * listed in docs/KEYSTONE_PRUNE.md as later slices, not decided
 * here.
 */

#include "node_bus.h"

#include <stddef.h>
#include <stdint.h>

/* Alias report IDs live in their own partition of the 29-bit
 * space, above the planned stock partition (0x10000) and below
 * dynamic claims, so an alias frame can never collide with a
 * stock report or a legacy 11-bit ID. */
#define MODULE_ALIAS_ID_BASE 0x20000u

typedef struct {
    const char* alias;     /* legacy / merge-candidate name */
    const char* canonical; /* sibling that survives the fold */
    uint32_t report_id;    /* MODULE_ALIAS_ID_BASE + index */
} ModuleAlias;

/* Number of alias entries in the slice-1 table. */
size_t module_alias_count(void);

/* Entry by index, or NULL out of range. */
const ModuleAlias* module_alias_at(size_t index);

/* Canonical name for an alias, or NULL if `name` is not an alias
 * in the table (including when it is a canonical name itself). */
const char* module_alias_resolve(const char* name);

/* Canonical form of any name the table knows: alias -> canonical,
 * canonical -> itself, unknown -> NULL. */
const char* module_alias_canonicalize(const char* name);

int module_alias_is_alias(const char* name);
int module_alias_is_canonical(const char* name);

/* Check the table invariants: unique aliases, unique report IDs
 * in the alias partition, no alias == canonical, no chains, and
 * error/errors absent. Returns 1 when sound, 0 otherwise. */
int module_alias_table_valid(void);

/* Build a receive-only node-bus descriptor for an alias name.
 * `handler` is the canonical sibling's receiver logic (required);
 * `state` is passed through. The descriptor's rx_ids points at
 * `rx_id_storage`, which the caller must keep alive while the
 * node is registered. Returns 0 on success, -1 fail-closed
 * (unknown alias, NULL arguments) with *out untouched. */
int module_alias_descriptor(const char* alias, NodeBusHandler handler,
                            void* state, uint32_t* rx_id_storage,
                            NodeBusDescriptor* out);

#endif /* MODULE_ALIAS_H */
