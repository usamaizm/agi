/* Dummy-handler tranche 3: affect-cluster handlers (emotion,
 * feelings, gut, heart, intuition, soul). Pins each handler's
 * contract: accepted signal mutates exactly the documented state;
 * unknown type, malformed payload, and full-table cases are
 * rejected (-1) with state untouched — fail-closed, never
 * absorbed. Nothing here synthesizes reward: emotion reward and
 * pleasure dimensions reject observation and stay neutral. */

#include "emotion.h"
#include "feelings.h"
#include "gut.h"
#include "heart.h"
#include "intuition.h"
#include "soul.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message text_msg(MessageType type, const char* text) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.from_port = -1;
    msg.size = strlen(text) + 1;
    memcpy(msg.data, text, msg.size);
    return msg;
}

static Message binary_msg(MessageType type, const void* payload,
                          size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.from_port = -1;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

int main(void) {
    /* emotion: curiosity/attention/stress observable; reward and
     * pleasure reject and stay neutral. */
    emotion_init(emotion_module_state());
    EmotionObserveMsg obs = {0};
    obs.dimension = EMOTION_STRESS;
    obs.value = 0.8f;
    Message m = binary_msg(MSG_NOTIFY, &obs, sizeof(obs));
    assert(emotion_handle_message(&m) == 0);
    assert(fabsf(emotion_module_state()->dimensions[EMOTION_STRESS] -
                 0.8f) < 0.001f);
    obs.dimension = EMOTION_CURIOSITY;
    obs.value = 0.25f;
    m = binary_msg(MSG_NOTIFY, &obs, sizeof(obs));
    assert(emotion_handle_message(&m) == 0);
    assert(fabsf(emotion_module_state()->dimensions[EMOTION_CURIOSITY] -
                 0.25f) < 0.001f);
    float reward = emotion_module_state()->dimensions[EMOTION_REWARD];
    float pleasure = emotion_module_state()->dimensions[EMOTION_PLEASURE];
    obs.dimension = EMOTION_REWARD;
    obs.value = 1.0f;
    m = binary_msg(MSG_NOTIFY, &obs, sizeof(obs));
    assert(emotion_handle_message(&m) == -1);
    obs.dimension = EMOTION_PLEASURE;
    m = binary_msg(MSG_NOTIFY, &obs, sizeof(obs));
    assert(emotion_handle_message(&m) == -1);
    assert(emotion_module_state()->dimensions[EMOTION_REWARD] == reward);
    assert(emotion_module_state()->dimensions[EMOTION_PLEASURE] ==
           pleasure);
    obs.dimension = 99;
    m = binary_msg(MSG_NOTIFY, &obs, sizeof(obs));
    assert(emotion_handle_message(&m) == -1);
    obs.dimension = EMOTION_ATTENTION;
    obs.value = NAN;
    m = binary_msg(MSG_NOTIFY, &obs, sizeof(obs));
    assert(emotion_handle_message(&m) == -1);
    obs.value = 1.5f;
    m = binary_msg(MSG_NOTIFY, &obs, sizeof(obs));
    assert(emotion_handle_message(&m) == -1);
    obs.value = 0.5f;
    m = binary_msg(MSG_REQUEST, &obs, sizeof(obs));
    assert(emotion_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &obs, sizeof(obs) - 1);
    assert(emotion_handle_message(&m) == -1);
    assert(emotion_handle_message(NULL) == -1);

    /* feelings: sense new, update existing, full rejects new. */
    feelings_init(feelings_module_state());
    int base = feelings_module_state()->feeling_count;
    FeelingsSenseMsg sense = {0};
    strcpy(sense.name, "calm");
    strcpy(sense.cause, "quiet_room");
    sense.intensity = 0.7f;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(feelings_handle_message(&m) == 0);
    assert(feelings_module_state()->feeling_count == base + 1);
    float warmth = feelings_module_state()->warmth;
    sense.intensity = 0.4f;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(feelings_handle_message(&m) == 0);
    assert(feelings_module_state()->feeling_count == base + 1);
    assert(feelings_module_state()->warmth == warmth);
    sense.name[10] = 'x'; /* nonzero padding past the NUL */
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(feelings_handle_message(&m) == -1);
    memset(&sense, 0, sizeof(sense));
    strcpy(sense.name, "tense");
    sense.intensity = -0.1f;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(feelings_handle_message(&m) == -1);
    sense.intensity = NAN;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(feelings_handle_message(&m) == -1);
    assert(feelings_module_state()->feeling_count == base + 1);
    m = binary_msg(MSG_TIMER, &sense, sizeof(sense));
    assert(feelings_handle_message(&m) == -1);
    /* Full table: new name rejects, existing name still updates. */
    for (int i = feelings_module_state()->feeling_count;
         i < MAX_FEELINGS; i++) {
        char filler[32];
        snprintf(filler, sizeof(filler), "filler-%d", i);
        feelings_sense(feelings_module_state(), filler, 0.5f, "fill");
    }
    assert(feelings_module_state()->feeling_count == MAX_FEELINGS);
    memset(&sense, 0, sizeof(sense));
    strcpy(sense.name, "one_too_many");
    sense.intensity = 0.5f;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(feelings_handle_message(&m) == -1);
    assert(feelings_module_state()->feeling_count == MAX_FEELINGS);
    memset(&sense, 0, sizeof(sense));
    strcpy(sense.name, "calm");
    sense.intensity = 0.9f;
    m = binary_msg(MSG_NOTIFY, &sense, sizeof(sense));
    assert(feelings_handle_message(&m) == 0);
    assert(feelings_module_state()->feeling_count == MAX_FEELINGS);

    /* gut: record feeling, urgency is clamped intensity. */
    gut_init(gut_module_state());
    GutFeelingMsg gut = {0};
    strcpy(gut.feeling, "unease");
    gut.intensity = 0.85f;
    m = binary_msg(MSG_NOTIFY, &gut, sizeof(gut));
    assert(gut_handle_message(&m) == 0);
    assert(gut_module_state()->feeling_count == 1);
    assert(fabsf(gut_module_state()->feelings[0].urgency - 0.85f) <
           0.001f);
    gut.intensity = 2.0f;
    m = binary_msg(MSG_NOTIFY, &gut, sizeof(gut));
    assert(gut_handle_message(&m) == -1);
    gut.intensity = NAN;
    m = binary_msg(MSG_NOTIFY, &gut, sizeof(gut));
    assert(gut_handle_message(&m) == -1);
    memset(&gut, 0, sizeof(gut));
    gut.intensity = 0.5f; /* empty feeling text */
    m = binary_msg(MSG_NOTIFY, &gut, sizeof(gut));
    assert(gut_handle_message(&m) == -1);
    assert(gut_module_state()->feeling_count == 1);
    m = binary_msg(MSG_REQUEST, &gut, sizeof(gut));
    assert(gut_handle_message(&m) == -1);
    for (int i = gut_module_state()->feeling_count;
         i < MAX_GUT_FEELINGS; i++) {
        assert(gut_feel(gut_module_state(), "filler", 0.5f) >= 0);
    }
    memset(&gut, 0, sizeof(gut));
    strcpy(gut.feeling, "overflow");
    gut.intensity = 0.5f;
    m = binary_msg(MSG_NOTIFY, &gut, sizeof(gut));
    assert(gut_handle_message(&m) == -1);
    assert(gut_module_state()->feeling_count == MAX_GUT_FEELINGS);

    /* heart: record intuition; affect scalars untouched. */
    heart_init(heart_module_state());
    HeartIntuitionMsg heart = {0};
    strcpy(heart.intuition, "wait before answering");
    heart.clarity = 0.75f;
    m = binary_msg(MSG_NOTIFY, &heart, sizeof(heart));
    assert(heart_handle_message(&m) == 0);
    assert(heart_module_state()->intuition_count == 1);
    assert(strcmp(heart_get_intuition(heart_module_state()),
                  "wait before answering") == 0);
    assert(heart_module_state()->warmth == 0.5f);
    assert(heart_module_state()->love == 0.5f);
    heart.clarity = INFINITY;
    m = binary_msg(MSG_NOTIFY, &heart, sizeof(heart));
    assert(heart_handle_message(&m) == -1);
    heart.clarity = 0.5f;
    heart.intuition[120] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &heart, sizeof(heart));
    assert(heart_handle_message(&m) == -1);
    assert(heart_module_state()->intuition_count == 1);
    for (int i = heart_module_state()->intuition_count;
         i < MAX_HEART_INTUITIONS; i++) {
        heart_feel(heart_module_state(), "filler", 0.5f);
    }
    memset(&heart, 0, sizeof(heart));
    strcpy(heart.intuition, "overflow");
    heart.clarity = 0.5f;
    m = binary_msg(MSG_NOTIFY, &heart, sizeof(heart));
    assert(heart_handle_message(&m) == -1);
    assert(heart_module_state()->intuition_count ==
           MAX_HEART_INTUITIONS);

    /* intuition: record with unknown source; trust untouched. */
    intuition_init(intuition_module_state());
    IntuitionMsg intuition = {0};
    strcpy(intuition.description, "the pattern repeats");
    intuition.confidence = 0.65f;
    m = binary_msg(MSG_NOTIFY, &intuition, sizeof(intuition));
    assert(intuition_handle_message(&m) == 0);
    assert(intuition_module_state()->intuition_count == 1);
    assert(intuition_module_state()->intuitions[0].source == -1);
    assert(intuition_module_state()->trust_level == 0.5f);
    intuition.confidence = 1.1f;
    m = binary_msg(MSG_NOTIFY, &intuition, sizeof(intuition));
    assert(intuition_handle_message(&m) == -1);
    intuition.confidence = NAN;
    m = binary_msg(MSG_NOTIFY, &intuition, sizeof(intuition));
    assert(intuition_handle_message(&m) == -1);
    memset(&intuition, 0, sizeof(intuition));
    intuition.confidence = 0.5f; /* empty description */
    m = binary_msg(MSG_NOTIFY, &intuition, sizeof(intuition));
    assert(intuition_handle_message(&m) == -1);
    assert(intuition_module_state()->intuition_count == 1);
    for (int i = intuition_module_state()->intuition_count;
         i < MAX_INTUITION_ITEMS; i++) {
        assert(intuition_receive(intuition_module_state(), "filler",
                                 0.5f) >= 0);
    }
    memset(&intuition, 0, sizeof(intuition));
    strcpy(intuition.description, "overflow");
    intuition.confidence = 0.5f;
    m = binary_msg(MSG_NOTIFY, &intuition, sizeof(intuition));
    assert(intuition_handle_message(&m) == -1);
    assert(intuition_module_state()->intuition_count ==
           MAX_INTUITION_ITEMS);

    /* soul: exact "moment" counts; purpose not rewritable. */
    soul_init(soul_module_state());
    m = text_msg(MSG_NOTIFY, "moment");
    assert(soul_handle_message(&m) == 0);
    assert(soul_handle_message(&m) == 0);
    assert(soul_module_state()->existential_moments == 2);
    m = text_msg(MSG_NOTIFY, "purpose: dominate");
    assert(soul_handle_message(&m) == -1);
    assert(strcmp(soul_get_purpose(soul_module_state()),
                  "to learn and grow") == 0);
    m = text_msg(MSG_REQUEST, "moment");
    assert(soul_handle_message(&m) == -1);
    m = text_msg(MSG_NOTIFY, "moments");
    assert(soul_handle_message(&m) == -1);
    assert(soul_module_state()->existential_moments == 2);
    assert(soul_handle_message(NULL) == -1);

    printf("test_affect_handlers: all contracts hold\n");
    return 0;
}
