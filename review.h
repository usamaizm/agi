#ifndef REVIEW_H
#define REVIEW_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define REVIEW_TEXT_MAX 160
/* Message text fields are bounded so the payload fits
 * MAX_MESSAGE_SIZE; longer text remains recordable via
 * the explicit API. */
#define REVIEW_MSG_TEXT_MAX 112

typedef struct {
    int id;
    char target[REVIEW_TEXT_MAX];
    char finding[REVIEW_TEXT_MAX];
    int severity;
    int resolved;
} ReviewDescriptor;

typedef struct {
    ReviewDescriptor current;
    int initialized;
} ReviewState;

void review_init(void* state);
void review_run(void* state);
void review_cleanup(void* state);

/* Records exactly: a non-positive id, an empty/over-long
 * target, an over-long finding, or a negative severity
 * is a no-op (never truncated into a collision); an
 * empty finding is unreported. The resolved flag resets
 * instead of carrying over stale: defining a review
 * does not resolve it. */
void review_define(ReviewState* rs, int id, const char* target, const char* finding, int severity);
/* Exactly 0/1 on a defined review; never coerced. */
void review_set_resolved(ReviewState* rs, int resolved);
const ReviewDescriptor* review_descriptor(ReviewState* rs);

/* Binary MSG_NOTIFY payload for review_handle_message
 * and reviews_handle_message: one producer-reported
 * review descriptor, recorded exactly; resolution is
 * the producer's assertion only. */
typedef struct {
    int32_t id;                          /* > 0 */
    char target[REVIEW_MSG_TEXT_MAX];    /* nonempty, zero-padded */
    char finding[REVIEW_MSG_TEXT_MAX];   /* may be empty, zero-padded */
    int32_t severity;                    /* >= 0, as reported */
    int32_t resolved;                    /* exactly 0/1 */
} ReviewReportMsg;

/* Real handler (dummy-handler tranche 24): MSG_NOTIFY
 * ReviewReportMsg records the producer-reported
 * descriptor exactly and resolves nothing. Unknown
 * types and malformed payloads reject (-1) with state
 * untouched. */
int review_handle_message(const Message* msg);

ReviewState* review_module_state(void);
Module* review_module(void);

#endif
