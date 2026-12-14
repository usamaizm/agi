#ifndef AGI_PQC_REPLAY_WINDOW_H
#define AGI_PQC_REPLAY_WINDOW_H

#include "pqc_identity_policy.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AgiPqcReplayWindow AgiPqcReplayWindow;

/* Bounded, listener-generation replay detection. The window is process-local,
 * expires entries after ten minutes, and fails closed when capacity is full. */
AgiPqcReplayWindow *agi_pqc_replay_window_new(void);
void agi_pqc_replay_window_free(AgiPqcReplayWindow *window);
agi_status agi_pqc_replay_window_check_and_record(
    AgiPqcReplayWindow *window, const AgiPqcPeerIdentity *peer,
    const AgiWireMessage *message, const unsigned char *encoded,
    size_t encoded_size);

#ifdef __cplusplus
}
#endif
#endif
