#include "assembly.h"
#include "memory_safety.h"

#include <string.h>

/* Strength dynamics, milli-strength. Named so the dynamics are
 * auditable rather than tuned invisibly. */
#define STRENGTH_FORM 100
#define STRENGTH_SEED_BONUS 50
#define STRENGTH_NEW_CLASS 150
#define STRENGTH_EXCHANGE_FAIL_PROVISIONAL 60
#define STRENGTH_EXCHANGE_FAIL_STABLE 25
#define STRENGTH_ANNEAL 50
#define STRENGTH_WEAKENING_BELOW 400
#define STRENGTH_DISSOLVE_STABLE_AT 100
#define STABLE_FAILURES_TO_DISSOLVE 3u

static bool valid_name(const char* name) {
    if (!name) return false;
    size_t len = strlen(name);
    return len > 0 && len < ASSEMBLY_NAME_MAX;
}

static int check_tick(const Assembly* assembly, uint64_t tick) {
    if (assembly->tick_seen && tick < assembly->last_tick)
        return ASSEMBLY_ERR_TICK;
    return ASSEMBLY_OK;
}

static void advance_tick(Assembly* assembly, uint64_t tick) {
    assembly->last_tick = tick;
    assembly->tick_seen = true;
}

static AssemblyNode* find_node(Assembly* assembly, const char* name) {
    for (size_t i = 0; i < assembly->node_count; i++) {
        if (strcmp(assembly->nodes[i].name, name) == 0)
            return &assembly->nodes[i];
    }
    return NULL;
}

static const AssemblyNode* find_node_const(const Assembly* assembly,
                                           const char* name) {
    for (size_t i = 0; i < assembly->node_count; i++) {
        if (strcmp(assembly->nodes[i].name, name) == 0)
            return &assembly->nodes[i];
    }
    return NULL;
}

/* Canonical pair order so (a,b) and (b,a) are the same bond. */
static void canonical(const char* a, const char* b, const char** lo,
                      const char** hi) {
    if (strcmp(a, b) < 0) {
        *lo = a;
        *hi = b;
    } else {
        *lo = b;
        *hi = a;
    }
}

static AssemblyBond* find_bond(Assembly* assembly, const char* a,
                               const char* b) {
    const char *lo, *hi;
    canonical(a, b, &lo, &hi);
    for (size_t i = 0; i < assembly->bond_count; i++) {
        if (strcmp(assembly->bonds[i].a, lo) == 0 &&
            strcmp(assembly->bonds[i].b, hi) == 0)
            return &assembly->bonds[i];
    }
    return NULL;
}

static const AssemblyBond* find_bond_const(const Assembly* assembly,
                                           const char* a, const char* b) {
    const char *lo, *hi;
    canonical(a, b, &lo, &hi);
    for (size_t i = 0; i < assembly->bond_count; i++) {
        if (strcmp(assembly->bonds[i].a, lo) == 0 &&
            strcmp(assembly->bonds[i].b, hi) == 0)
            return &assembly->bonds[i];
    }
    return NULL;
}

static unsigned class_count(unsigned mask) {
    unsigned n = 0;
    while (mask) {
        n += mask & 1u;
        mask >>= 1;
    }
    return n;
}

static bool valid_evidence(AssemblyEvidence evidence) {
    return evidence == ASSEMBLY_EVIDENCE_DESCRIPTOR ||
           evidence == ASSEMBLY_EVIDENCE_CAPABILITY ||
           evidence == ASSEMBLY_EVIDENCE_EXCHANGE ||
           evidence == ASSEMBLY_EVIDENCE_SEED;
}

static void clamp_strength(AssemblyBond* bond) {
    if (bond->strength > ASSEMBLY_STRENGTH_MAX)
        bond->strength = ASSEMBLY_STRENGTH_MAX;
    if (bond->strength < 0) bond->strength = 0;
}

/* Record and remove the bond at index i. Caller iterates carefully. */
static void dissolve_at(Assembly* assembly, size_t i,
                        AssemblyDissolveReason reason, uint64_t tick) {
    AssemblyDissolution* rec;
    if (assembly->dissolution_count < ASSEMBLY_MAX_BONDS) {
        rec = &assembly->dissolutions[assembly->dissolution_count++];
    } else {
        /* Retain the most recent records; counters stay exact. */
        memmove(&assembly->dissolutions[0], &assembly->dissolutions[1],
                (ASSEMBLY_MAX_BONDS - 1) * sizeof(AssemblyDissolution));
        rec = &assembly->dissolutions[ASSEMBLY_MAX_BONDS - 1];
    }
    memset(rec, 0, sizeof(*rec));
    safe_strcpy(rec->a, assembly->bonds[i].a, sizeof(rec->a));
    safe_strcpy(rec->b, assembly->bonds[i].b, sizeof(rec->b));
    rec->reason = reason;
    rec->tick = tick;
    if (reason == ASSEMBLY_DISSOLVE_FAILURE)
        assembly->dissolved_failure++;
    else
        assembly->dissolved_stale++;
    assembly->bond_count--;
    if (i < assembly->bond_count)
        assembly->bonds[i] = assembly->bonds[assembly->bond_count];
}

/* After weakening, decide whether the bond dissolves. Provisional
 * bonds dissolve at zero. Bonds that reached STABLE dissolve only
 * at low strength under sustained failure (hysteresis), or at zero
 * under annealing staleness. Returns true if dissolved. */
static bool maybe_dissolve(Assembly* assembly, AssemblyBond* bond,
                           AssemblyDissolveReason reason, uint64_t tick) {
    bool dissolve = false;
    if (bond->state == ASSEMBLY_BOND_PROVISIONAL) {
        dissolve = bond->strength <= 0;
    } else if (reason == ASSEMBLY_DISSOLVE_STALE) {
        dissolve = bond->strength <= 0;
    } else {
        dissolve = bond->strength <= STRENGTH_DISSOLVE_STABLE_AT &&
                   bond->failures_since_stable >= STABLE_FAILURES_TO_DISSOLVE;
    }
    if (!dissolve) {
        if (bond->state == ASSEMBLY_BOND_STABLE &&
            bond->strength < STRENGTH_WEAKENING_BELOW)
            bond->state = ASSEMBLY_BOND_WEAKENING;
        return false;
    }
    size_t index = (size_t)(bond - assembly->bonds);
    dissolve_at(assembly, index, reason, tick);
    return true;
}

static void maybe_stabilize(AssemblyBond* bond) {
    if (bond->state == ASSEMBLY_BOND_PROVISIONAL &&
        class_count(bond->evidence_mask) >= ASSEMBLY_TAU) {
        bond->state = ASSEMBLY_BOND_STABLE;
        bond->failures_since_stable = 0;
    }
}

int assembly_init(Assembly* assembly) {
    if (!assembly) return ASSEMBLY_ERR_INVALID;
    memset(assembly, 0, sizeof(*assembly));
    return ASSEMBLY_OK;
}

int assembly_add_node(Assembly* assembly, const char* name, bool seed) {
    if (!assembly || !valid_name(name)) return ASSEMBLY_ERR_INVALID;
    if (find_node(assembly, name)) return ASSEMBLY_ERR_DUPLICATE;
    if (assembly->node_count >= ASSEMBLY_MAX_NODES) return ASSEMBLY_ERR_FULL;
    AssemblyNode* node = &assembly->nodes[assembly->node_count++];
    memset(node, 0, sizeof(*node));
    safe_strcpy(node->name, name, sizeof(node->name));
    node->seed = seed;
    return ASSEMBLY_OK;
}

int assembly_propose(Assembly* assembly, const char* a, const char* b,
                     AssemblyEvidence evidence, uint64_t tick) {
    if (!assembly || !valid_name(a) || !valid_name(b))
        return ASSEMBLY_ERR_INVALID;
    if (strcmp(a, b) == 0) return ASSEMBLY_ERR_INVALID;
    /* A provisional bond forms on affinity alone; exchange or seed
     * evidence cannot conjure a bond from nothing. */
    if (evidence != ASSEMBLY_EVIDENCE_DESCRIPTOR &&
        evidence != ASSEMBLY_EVIDENCE_CAPABILITY)
        return ASSEMBLY_ERR_EVIDENCE;
    int status = check_tick(assembly, tick);
    if (status != ASSEMBLY_OK) return status;
    AssemblyNode* na = find_node(assembly, a);
    AssemblyNode* nb = find_node(assembly, b);
    if (!na || !nb) return ASSEMBLY_ERR_NOT_FOUND;
    if (find_bond(assembly, a, b)) return ASSEMBLY_ERR_DUPLICATE;
    if (assembly->bond_count >= ASSEMBLY_MAX_BONDS) return ASSEMBLY_ERR_FULL;

    const char *lo, *hi;
    canonical(a, b, &lo, &hi);
    AssemblyBond* bond = &assembly->bonds[assembly->bond_count++];
    memset(bond, 0, sizeof(*bond));
    safe_strcpy(bond->a, lo, sizeof(bond->a));
    safe_strcpy(bond->b, hi, sizeof(bond->b));
    bond->strength = STRENGTH_FORM +
                     ((na->seed || nb->seed) ? STRENGTH_SEED_BONUS : 0);
    bond->state = ASSEMBLY_BOND_PROVISIONAL;
    bond->evidence_mask = (unsigned)evidence;
    bond->formed_tick = tick;
    bond->last_evidence_tick = tick;
    assembly->formed++;
    advance_tick(assembly, tick);
    return ASSEMBLY_OK;
}

int assembly_corroborate(Assembly* assembly, const char* a, const char* b,
                         AssemblyEvidence evidence, uint64_t tick) {
    if (!assembly || !valid_name(a) || !valid_name(b))
        return ASSEMBLY_ERR_INVALID;
    if (!valid_evidence(evidence)) return ASSEMBLY_ERR_EVIDENCE;
    int status = check_tick(assembly, tick);
    if (status != ASSEMBLY_OK) return status;
    AssemblyNode* na = find_node(assembly, a);
    AssemblyNode* nb = find_node(assembly, b);
    if (!na || !nb) return ASSEMBLY_ERR_NOT_FOUND;
    if (evidence == ASSEMBLY_EVIDENCE_SEED && !na->seed && !nb->seed)
        return ASSEMBLY_ERR_EVIDENCE;
    AssemblyBond* bond = find_bond(assembly, a, b);
    if (!bond) return ASSEMBLY_ERR_NOT_FOUND;

    if (!(bond->evidence_mask & (unsigned)evidence)) {
        bond->evidence_mask |= (unsigned)evidence;
        bond->strength += STRENGTH_NEW_CLASS;
        clamp_strength(bond);
    }
    bond->last_evidence_tick = tick;
    maybe_stabilize(bond);
    advance_tick(assembly, tick);
    return ASSEMBLY_OK;
}

int assembly_record_exchange(Assembly* assembly, const char* a, const char* b,
                             bool success, uint64_t tick) {
    if (!assembly || !valid_name(a) || !valid_name(b))
        return ASSEMBLY_ERR_INVALID;
    int status = check_tick(assembly, tick);
    if (status != ASSEMBLY_OK) return status;
    if (!find_node(assembly, a) || !find_node(assembly, b))
        return ASSEMBLY_ERR_NOT_FOUND;
    AssemblyBond* bond = find_bond(assembly, a, b);
    if (!bond) return ASSEMBLY_ERR_NOT_FOUND;

    bond->last_evidence_tick = tick;
    if (success) {
        bond->successes++;
        if (!(bond->evidence_mask & ASSEMBLY_EVIDENCE_EXCHANGE)) {
            bond->evidence_mask |= ASSEMBLY_EVIDENCE_EXCHANGE;
            bond->strength += STRENGTH_NEW_CLASS;
        }
        /* Diminishing strengthening: bounded, never saturates in
         * one step, always at least one milli-strength. */
        bond->strength += (ASSEMBLY_STRENGTH_MAX - bond->strength) / 20 + 1;
        clamp_strength(bond);
        maybe_stabilize(bond);
        if (bond->state == ASSEMBLY_BOND_WEAKENING &&
            bond->strength >= STRENGTH_WEAKENING_BELOW) {
            bond->state = ASSEMBLY_BOND_STABLE;
            bond->failures_since_stable = 0;
        }
    } else {
        bond->failures++;
        if (bond->state == ASSEMBLY_BOND_PROVISIONAL) {
            bond->strength -= STRENGTH_EXCHANGE_FAIL_PROVISIONAL;
        } else {
            bond->failures_since_stable++;
            bond->strength -= STRENGTH_EXCHANGE_FAIL_STABLE;
        }
        clamp_strength(bond);
        maybe_dissolve(assembly, bond, ASSEMBLY_DISSOLVE_FAILURE, tick);
    }
    advance_tick(assembly, tick);
    return ASSEMBLY_OK;
}

int assembly_anneal(Assembly* assembly, uint64_t tick, uint64_t stale_after) {
    if (!assembly) return ASSEMBLY_ERR_INVALID;
    int status = check_tick(assembly, tick);
    if (status != ASSEMBLY_OK) return status;
    int weakened = 0;
    size_t i = 0;
    while (i < assembly->bond_count) {
        AssemblyBond* bond = &assembly->bonds[i];
        if (tick - bond->last_evidence_tick <= stale_after) {
            i++;
            continue;
        }
        const AssemblyNode* na = find_node_const(assembly, bond->a);
        const AssemblyNode* nb = find_node_const(assembly, bond->b);
        int rate = STRENGTH_ANNEAL;
        if ((na && na->seed) || (nb && nb->seed)) rate /= 2;
        bond->strength -= rate;
        clamp_strength(bond);
        weakened++;
        if (!maybe_dissolve(assembly, bond, ASSEMBLY_DISSOLVE_STALE, tick))
            i++;
        /* On dissolution the last bond swapped into slot i; examine
         * it too rather than skipping it. */
    }
    advance_tick(assembly, tick);
    return weakened;
}

int assembly_bond(const Assembly* assembly, const char* a, const char* b,
                  AssemblyBond* out) {
    if (!assembly || !valid_name(a) || !valid_name(b) || !out)
        return ASSEMBLY_ERR_INVALID;
    const AssemblyBond* bond = find_bond_const(assembly, a, b);
    if (!bond) return ASSEMBLY_ERR_NOT_FOUND;
    *out = *bond;
    return ASSEMBLY_OK;
}

bool assembly_bond_authoritative(const Assembly* assembly, const char* a,
                                 const char* b) {
    if (!assembly || !valid_name(a) || !valid_name(b)) return false;
    const AssemblyBond* bond = find_bond_const(assembly, a, b);
    return bond && bond->state == ASSEMBLY_BOND_STABLE;
}

void assembly_stats(const Assembly* assembly, AssemblyStats* out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!assembly) return;
    out->nodes = assembly->node_count;
    for (size_t i = 0; i < assembly->node_count; i++) {
        if (assembly->nodes[i].seed) out->seeds++;
    }
    unsigned long good_stable = 0;
    for (size_t i = 0; i < assembly->bond_count; i++) {
        const AssemblyBond* bond = &assembly->bonds[i];
        switch (bond->state) {
            case ASSEMBLY_BOND_PROVISIONAL: out->provisional++; break;
            case ASSEMBLY_BOND_STABLE: {
                out->stable++;
                unsigned long total =
                    (unsigned long)bond->successes + bond->failures;
                /* Failure rate at most 10%; no exchanges is not a
                 * failure, but such a bond is stable only via two
                 * non-exchange classes, which is legitimate. */
                if (total == 0 || (unsigned long)bond->failures * 10 <= total)
                    good_stable++;
                break;
            }
            case ASSEMBLY_BOND_WEAKENING: out->weakening++; break;
        }
    }
    out->formed = assembly->formed;
    out->dissolved_failure = assembly->dissolved_failure;
    out->dissolved_stale = assembly->dissolved_stale;
    out->dissolved = assembly->dissolved_failure + assembly->dissolved_stale;
    if (assembly->formed > 0)
        out->yield_per_mille =
            (unsigned)(good_stable * 1000ul / assembly->formed);
}

int assembly_dissolution(const Assembly* assembly, size_t i,
                         AssemblyDissolution* out) {
    if (!assembly || !out) return ASSEMBLY_ERR_INVALID;
    if (i >= assembly->dissolution_count) return ASSEMBLY_ERR_NOT_FOUND;
    *out = assembly->dissolutions[i];
    return ASSEMBLY_OK;
}
