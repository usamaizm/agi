#ifndef MIGRATION_H
#define MIGRATION_H

/*
 * migration.h — v1 → v2 store upgrades (Milestone C, Stage D).
 *
 * The migration module owns format detection and the legacy-triple
 * upgrade semantics for diagnostics and explicit, user-invoked
 * imports. It never runs on load: nothing is auto-migrated. The
 * `migrate` REPL command imports teach: rules from knowledge.dat
 * into the canonical store; the audits below only read files and
 * never touch the live store.
 *
 * Upgrade semantics (design §3.1/§3.4, OQ7): a legacy triple becomes
 * a TESTIMONIAL assertion, SRC_LEGACY, source_id "legacy", method
 * "legacy-import", episode_id -1, confidence 0.5, status PROPOSED
 * (owner decision 2026-12-10: all legacy imports enter as PROPOSED,
 * including v1-triple upgrades), fresh wall timestamps. The KG loader
 * has the same semantics inline
 * (knowledge_graph.c legacy_triple_to_assertion) on purpose: the core
 * must link standalone under KG_CORE_ONLY and cannot call this
 * module, so the duplication is deliberate and documented on both
 * sides. Keep the two in sync.
 */

#include "module.h"
#include "port.h"
#include <stdint.h>
#include "knowledge_graph.h"

typedef struct {
    int imported;  /* records written to the canonical store (import),
                      or records that parse and fit the caps (audit) */
    int skipped;   /* valid records deliberately not imported */
    int malformed; /* records that could not be parsed */
    int total;     /* records seen */
} MigrationReport;

typedef struct {
    MigrationReport last_import; /* report from the most recent import */
    int import_runs;             /* number of import runs this process */
} MigrationState;

/* Build the canonical assertion for one legacy triple, with exactly
 * the semantics of the KG loader's inline v1 upgrade
 * (knowledge_graph.c legacy_triple_to_assertion), including accepting
 * empty fields — the loader does. Returns 0 on success, -1 on a NULL
 * argument or a field over the assertion field caps. The duplication
 * is deliberate and documented on both sides. */
int migration_kg_triple_to_assertion(const char* subject, const char* predicate,
                                     const char* object, Assertion* out);

/* Import rule facts ("condition = result") from a knowledge.dat-format
 * file into the canonical store as taught assertions (TESTIMONIAL,
 * SRC_USER_TEACH, source_id "teach", method "teach", confidence 0.5,
 * status PROPOSED — the project owner's explicit decision 2026-12-10,
 * overriding the design's ACCEPTED position). Plain facts
 * are counted as skipped and left in the file; a rule already present
 * as an identical non-retracted taught assertion is skipped, so
 * re-import is a no-op. Returns 0 on success (report filled), -1 if
 * the file cannot be read. Import goes through kg_assert_add, so a
 * legacy fact that contradicts an existing assertion is stored
 * PROPOSED with both DISPUTED (add-time detection) — unlike kg_load's
 * v1 upgrade, which bypasses detection. */
int migration_import_knowledge_facts(const char* path, MigrationReport* report);

/* Side-effect-free audits: read a store file and report what an
 * import would see, without touching the live store. They never call
 * kg_load (which appends to the live store) or memory_load (which
 * replaces live state). Returns 0 on success (report filled), -1 if
 * the file cannot be read or is not a file of the expected kind.
 * The KG audit validates v1 records through
 * migration_kg_triple_to_assertion; v2 records get a structural check
 * only (17 tabs, numeric id, non-empty subject/predicate/object) —
 * full v2 semantics belong to the KG loader. Dispute-section lines
 * are counted as skipped. */
int migration_audit_kg_v1_file(const char* path, MigrationReport* report);
int migration_audit_memory_v1_file(const char* path, MigrationReport* report);

void migration_init(void* state);
void migration_run(void* state);
void migration_cleanup(void* state);

/* Binary MSG_NOTIFY payload: a totals-only assertion
 * against the last explicit import. Every count must
 * match current state exactly (and sum to total); a
 * report claiming different import results rejects
 * untouched. Nothing imports, audits, or migrates by
 * message: those stay explicit user-invoked actions, and
 * legacy imports still enter PROPOSED only. */
typedef struct {
    int32_t imported;
    int32_t skipped;
    int32_t malformed;
    int32_t total;
    int32_t import_runs;
} MigrationReportMsg;

/* Real handler (dummy-handler tranche 42): MSG_NOTIFY
 * MigrationReportMsg validates the producer-reported
 * totals. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int migration_handle_message(const Message* msg);

/* Handler deepening tranche 2: MSG_REQUEST command envelope.
 * IMPORT_TRIPLE converts one legacy triple through
 * migration_kg_triple_to_assertion and stores it PROPOSED only
 * (exact duplicate counts skipped, never re-imported or
 * promoted); AUDIT_TRIPLE converts without touching the store.
 * No file path is accepted by message: file import/audit stay
 * explicit user-invoked actions. Remote-origin commands reject;
 * MSG_NOTIFY report-sync retained. */
typedef enum { MIGRATION_COMMAND_IMPORT_TRIPLE = 1,
               MIGRATION_COMMAND_AUDIT_TRIPLE } MigrationCommand;
typedef struct {
    int command;
    char subject[64];
    char predicate[32];
    char object[64];
} MigrationCommandMsg;
typedef struct {
    int command;
    int result;        /* assertion status (PROPOSED), 0 = skipped */
    int64_t value;     /* assertion id, -1 = none/skipped */
    float value_f;
    char text[64];
} MigrationCommandReplyMsg;

MigrationState* migration_module_state(void);
Module* migration_module(void);

#endif
