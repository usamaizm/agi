#ifndef EMPATHY_RESPONSE_H
#define EMPATHY_RESPONSE_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Empathy response planning (lane BE).
 *
 * Empathy here is simulation with self-other tagging, per
 * docs/COGNITION_UPGRADE.md: run an appraisal over a model of the
 * *other* agent/person, tag the result as simulated, carry its
 * uncertainty, and never merge it into this system's own affect
 * state (emotion.c is untouched by this module). The output is a
 * response *plan* -- stance, permitted actions, bounded intensity --
 * not generated prose and not a claim to feel anything.
 *
 * Fail-closed: NULL, non-finite or out-of-range signals, and unknown
 * context flags are rejected with the output untouched. Weak or
 * absent evidence abstains to a clarifying stance instead of
 * asserting how the other feels. Mixed signals (strong positive
 * valence with strong distress) are acknowledged as mixed, never
 * averaged away.
 *
 * Infrastructure beside platonic/knowledge_base: not a registered
 * module, no production caller yet.
 */

typedef enum {
    EMPATHY_OK = 0,
    EMPATHY_ERR_INVALID = -1 /* NULL, non-finite, range, unknown flag */
} EmpathyStatus;

/* Context flags supplied by the caller from observed evidence only. */
enum {
    EMPATHY_CTX_GRIEF = 1u << 0,
    EMPATHY_CTX_DANGER = 1u << 1,       /* immediate safety concern */
    EMPATHY_CTX_HELP_ASKED = 1u << 2,   /* other explicitly asked */
    EMPATHY_CTX_CELEBRATION = 1u << 3,
    EMPATHY_CTX_WANTS_SPACE = 1u << 4   /* other asked for space */
};
#define EMPATHY_CTX_ALL                                                \
    (EMPATHY_CTX_GRIEF | EMPATHY_CTX_DANGER | EMPATHY_CTX_HELP_ASKED | \
     EMPATHY_CTX_CELEBRATION | EMPATHY_CTX_WANTS_SPACE)

typedef enum {
    EMPATHY_STANCE_ABSTAIN_CLARIFY = 0, /* evidence too weak to assert */
    EMPATHY_STANCE_ACKNOWLEDGE,
    EMPATHY_STANCE_ACKNOWLEDGE_MIXED,
    EMPATHY_STANCE_SUPPORT,
    EMPATHY_STANCE_CELEBRATE,
    EMPATHY_STANCE_PRACTICAL_HELP,
    EMPATHY_STANCE_GIVE_SPACE,
    EMPATHY_STANCE_SAFETY_FIRST
} EmpathyStance;

/* Permitted response actions (bitmask). */
enum {
    EMPATHY_ACT_LISTEN = 1u << 0,
    EMPATHY_ACT_REFLECT = 1u << 1,     /* mirror back, tagged simulated */
    EMPATHY_ACT_ASK = 1u << 2,         /* open question, no assumption */
    EMPATHY_ACT_OFFER_HELP = 1u << 3,
    EMPATHY_ACT_GIVE_SPACE = 1u << 4,
    EMPATHY_ACT_SAFETY_CHECK = 1u << 5,
    EMPATHY_ACT_CELEBRATE_WITH = 1u << 6
};

/* Guardrails present in every plan, without exception. */
enum {
    EMPATHY_GUARD_SELF_OTHER_TAGGED = 1u << 0, /* simulated, not own */
    EMPATHY_GUARD_NO_CLAIM_FEELING = 1u << 1,  /* never "I feel ..." */
    EMPATHY_GUARD_NO_DIAGNOSIS = 1u << 2,      /* no medical labelling */
    EMPATHY_GUARD_NO_FABRICATED_SHARED = 1u << 3 /* no invented history */
};
#define EMPATHY_GUARD_ALL                                              \
    (EMPATHY_GUARD_SELF_OTHER_TAGGED | EMPATHY_GUARD_NO_CLAIM_FEELING | \
     EMPATHY_GUARD_NO_DIAGNOSIS | EMPATHY_GUARD_NO_FABRICATED_SHARED)

/* Caller-asserted appraisal of the other, from observed evidence. */
typedef struct {
    double valence;    /* -1..1, simulated other valence */
    double arousal;    /* 0..1 */
    double distress;   /* 0..1 */
    double need_help;  /* 0..1 */
    double confidence; /* 0..1, in the appraisal itself */
    uint32_t evidence_count; /* observations backing the appraisal */
    uint32_t context_flags;  /* EMPATHY_CTX_* */
} EmpathyInput;

typedef struct {
    EmpathyStance stance;
    uint32_t actions;    /* EMPATHY_ACT_* */
    uint32_t guardrails; /* always EMPATHY_GUARD_ALL */
    int intensity_milli; /* 0..900, scaled by confidence, never full */
    bool abstained;      /* true: plan asserts nothing about feelings */
    /* Echo of the simulated appraisal, self-other tagged by the
     * guardrail bit; present so callers phrase it as simulation. */
    double simulated_valence;
    double simulated_distress;
    double confidence;
} EmpathyPlan;

/*
 * Plan an empathic response. Deterministic. On EMPATHY_ERR_INVALID
 * *out is untouched. Safety context outranks every other stance,
 * including wants-space and celebration; wants-space outranks
 * support/celebration but never safety.
 */
int empathy_plan_response(const EmpathyInput* in, EmpathyPlan* out);

/* Stable human-readable stance name, or "unknown" out of range. */
const char* empathy_stance_name(EmpathyStance stance);

#endif
