#ifndef LEARNING_PERSISTENCE_H
#define LEARNING_PERSISTENCE_H

/*
 * learning_persistence.h -- Milestone D (D2): the learning.dat v1
 * snapshot format.
 *
 * A sectioned binary file: a 19-byte header (magic "AGILRN1",
 * version 1, payload length, FNV-1a checksum over the payload)
 * followed by sections, each (tag, length, payload):
 *   tag 1: LearningState (fixed layout, see learning_persistence.c)
 *   tag 2: curiosity UCB state (drive, options, c parameter)
 *   tag 3: metacognition counters (predictions_observed,
 *          outcomes_observed, orphan_outcomes, expired_predictions)
 * Unknown section tags are skipped on load, so later stages can add
 * sections (e.g. D3's experiment section) without breaking v1
 * readers. The metacognition open-prediction table is transient
 * and is never persisted. The abstain policy fields are likewise
 * not persisted (they reset to their init defaults on load); a
 * later stage may add them as a section.
 *
 * Saves are atomic (temp file + fsync + rename). Loads are strict:
 * the whole file is validated (magic, version, length, checksum)
 * and decoded into a candidate before the live state is replaced,
 * so a corrupt file leaves the live state untouched.
 */

#include "learning.h"
#include "curiosity.h"
#include "metacognition.h"

#define LEARNING_SNAPSHOT_VERSION 1
#define LEARNING_SNAPSHOT_MAGIC "AGILRN1"

int learning_save(const LearningState* l, const curiosity_state* curiosity,
                  const MetacognitionState* meta, const char* path);
int learning_load(LearningState* l, curiosity_state* curiosity,
                  MetacognitionState* meta, const char* path);

/*
 * Milestone D (D4): rollback snapshots. A snapshot is the same v1
 * sectioned format as learning.dat, written to a caller-chosen
 * path (conventionally rollback-<experiment_id>.dat, per the D
 * design section 5.3) so a later promotion can be undone by
 * reading it back. Writes are atomic (temp + fsync + rename, via
 * learning_save); reads validate magic, version, length and the
 * payload checksum and decode into a candidate first, so a
 * corrupt or truncated snapshot returns -1 and leaves the live
 * state untouched (via learning_load). The integrity check is the
 * format's FNV-1a payload checksum; the design's SHA-256 snapshot
 * digest is not implemented here and no digest is claimed.
 * Snapshot scope is the learning store only (patterns, skills,
 * experiences, curiosity, metacognition counters); it never
 * contains or restores knowledge-graph assertions.
 */
int learning_snapshot_write(const LearningState* l,
                            const curiosity_state* curiosity,
                            const MetacognitionState* meta,
                            const char* path);
int learning_snapshot_read(LearningState* l, curiosity_state* curiosity,
                           MetacognitionState* meta, const char* path);

#endif
