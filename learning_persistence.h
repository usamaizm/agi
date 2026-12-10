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

#endif
