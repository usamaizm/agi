#ifndef AGENT_CARD_H
#define AGENT_CARD_H

/*
 * agent_card — Agent-Card-shaped capability advertisement generated
 * from measured wiring, plus the open-task lifecycle
 * (claim -> work -> review -> merge).
 *
 * Frontier slice 9 (docs/AGENT_CARD.md). The card is derived only
 * from a KnowledgeBase self_map/self_model: node/edge counts are
 * measured from the map, advertised skills are exactly the
 * capabilities recorded VERIFIED with evidence, CLAIMED
 * capabilities are listed separately as claimed (never as skills),
 * and ABSENT capabilities are listed as absent. Nothing is
 * advertised that the self_model does not record.
 *
 * Honest ceiling: this is interop *shape*, not network presence.
 * There is no server, no URL, no discovery transport, and no
 * identity/trust layer: claimant strings are self-declared labels
 * recorded for the claim protocol, not authenticated identities.
 * Owner-blocked tasks are not claimable, first valid claim wins,
 * and merge requires review state plus an exact-head-green record.
 * Fail-closed: invalid input or an invalid transition rejects with
 * the board/card untouched.
 */

#include "knowledge_base.h"

#include <stddef.h>
#include <stdint.h>

#define AGENT_CARD_NAME_MAX 48
#define AGENT_CARD_TEXT_MAX 128
#define AGENT_CARD_MAX_SKILLS 64
#define AGENT_CARD_MAX_LISTED 64
#define AGENT_TASK_MAX 64
#define AGENT_TASK_TITLE_MAX 96
#define AGENT_TASK_CLAIMANT_MAX 48
#define AGENT_TASK_ARTIFACT_MAX 96

typedef enum {
    AGENT_CARD_OK = 0,
    AGENT_CARD_ERR_INVALID = -1,
    AGENT_CARD_ERR_DUPLICATE = -2,
    AGENT_CARD_ERR_NOT_FOUND = -3,
    AGENT_CARD_ERR_FULL = -4,
    AGENT_CARD_ERR_STATE = -5,      /* invalid lifecycle transition */
    AGENT_CARD_ERR_BLOCKED = -6,    /* owner-blocked, not claimable */
    AGENT_CARD_ERR_TOO_SMALL = -7   /* render buffer too small */
} AgentCardResult;

/* One advertised skill: a VERIFIED capability, traceable to its
 * recorded evidence count and stated limit. */
typedef struct {
    char name[KB_NAME_MAX];
    char limit[KB_TEXT_MAX];
    uint32_t evidence;
} AgentCardSkill;

/* A capability listed without advertisement: CLAIMED or ABSENT. */
typedef struct {
    char name[KB_NAME_MAX];
    char limit[KB_TEXT_MAX];
} AgentCardListed;

typedef struct {
    char name[AGENT_CARD_NAME_MAX];
    char description[AGENT_CARD_TEXT_MAX];
    char version[AGENT_CARD_NAME_MAX];
    /* Measured from self_map. */
    size_t nodes_present;
    size_t nodes_absent;
    size_t nodes_unknown;
    size_t edges_declared;
    size_t edges_learned;
    /* Measured from self_model. */
    AgentCardSkill skills[AGENT_CARD_MAX_SKILLS]; /* VERIFIED only */
    size_t skill_count;
    AgentCardListed claimed[AGENT_CARD_MAX_LISTED];
    size_t claimed_count;
    AgentCardListed absent[AGENT_CARD_MAX_LISTED];
    size_t absent_count;
    size_t capabilities_unknown; /* counted, never listed as skill */
    /* Interop ceiling, constant in this slice: no transport. */
    int network_discovery; /* always 0 */
    int authenticated_identity; /* always 0 */
} AgentCard;

/* Build a card from measured self_map/self_model. name/description/
 * version are caller-declared identity text (validated, bounded);
 * every capability/count field comes from kb. Fails closed if kb
 * records more VERIFIED/CLAIMED/ABSENT capabilities than the card
 * can list: a truncated card would misadvertise, so none is made. */
int agent_card_build(const KnowledgeBase* kb, const char* name,
                     const char* description, const char* version,
                     AgentCard* out);

/* Render the card as JSON (Agent-Card-shaped: name, description,
 * version, skills, plus honest-limit fields). Returns bytes written
 * excluding NUL, or a negative AgentCardResult; on
 * AGENT_CARD_ERR_TOO_SMALL the buffer contents are unspecified and
 * nothing is silently truncated into a valid-looking card. */
int agent_card_render_json(const AgentCard* card, char* buf, size_t cap);

/* ---- open-task lifecycle ---- */

typedef enum {
    AGENT_TASK_OPEN = 0,
    AGENT_TASK_CLAIMED,
    AGENT_TASK_WORKING,
    AGENT_TASK_REVIEW,
    AGENT_TASK_MERGED,
    AGENT_TASK_REJECTED,
    AGENT_TASK_WITHDRAWN
} AgentTaskState;

typedef struct {
    char id[AGENT_CARD_NAME_MAX];
    char title[AGENT_TASK_TITLE_MAX];
    int owner_blocked; /* not claimable until the owner rules */
    AgentTaskState state;
    char claimant[AGENT_TASK_CLAIMANT_MAX]; /* self-declared label */
    char artifact[AGENT_TASK_ARTIFACT_MAX]; /* review artifact ref */
    unsigned transitions; /* recorded lifecycle transitions */
} AgentTask;

typedef struct {
    AgentTask tasks[AGENT_TASK_MAX];
    size_t task_count;
} AgentTaskBoard;

void agent_task_board_init(AgentTaskBoard* board);

/* Add an OPEN, unassigned task. No claimant is named at creation. */
int agent_task_add(AgentTaskBoard* board, const char* id,
                   const char* title, int owner_blocked);
const AgentTask* agent_task_find(const AgentTaskBoard* board,
                                 const char* id);

/* OPEN -> CLAIMED. Owner-blocked rejects AGENT_CARD_ERR_BLOCKED;
 * a second claim rejects AGENT_CARD_ERR_STATE (first claim wins). */
int agent_task_claim(AgentTaskBoard* board, const char* id,
                     const char* claimant);
/* CLAIMED -> WORKING, claimant must match the recorded claim. */
int agent_task_start(AgentTaskBoard* board, const char* id,
                     const char* claimant);
/* WORKING -> REVIEW, requires a non-empty artifact reference. */
int agent_task_submit_review(AgentTaskBoard* board, const char* id,
                             const char* claimant,
                             const char* artifact);
/* REVIEW -> WORKING (changes requested). */
int agent_task_request_changes(AgentTaskBoard* board, const char* id);
/* REVIEW -> MERGED, only with exact_head_green recorded true. */
int agent_task_merge(AgentTaskBoard* board, const char* id,
                     int exact_head_green);
/* CLAIMED/WORKING/REVIEW -> REJECTED (review verdict). */
int agent_task_reject(AgentTaskBoard* board, const char* id);
/* CLAIMED/WORKING -> OPEN, releasing the claim (claimant match). */
int agent_task_release(AgentTaskBoard* board, const char* id,
                       const char* claimant);
/* OPEN -> WITHDRAWN (task retired before any claim). */
int agent_task_withdraw(AgentTaskBoard* board, const char* id);

const char* agent_task_state_name(AgentTaskState state);

#endif
