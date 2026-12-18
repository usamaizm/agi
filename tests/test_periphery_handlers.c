/* Dummy-handler tranche 1: periphery handlers (vision, hearing,
 * speech, motor, spatial, io). Pins each handler's contract:
 * accepted signal mutates exactly the documented state; unknown
 * type, malformed payload, and full-table cases are rejected (-1)
 * with state untouched — fail-closed, never absorbed. No device
 * behavior is claimed by any of these modules. */

#include "vision.h"
#include "hearing.h"
#include "speech.h"
#include "motor.h"
#include "spatial.h"
#include "io.h"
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

int main(void) {
    /* vision: MSG_NOTIFY label records; everything else rejected. */
    vision_init(vision_module_state());
    Message m = text_msg(MSG_NOTIFY, "chair");
    assert(vision_handle_message(&m) == 0);
    assert(vision_count(vision_module_state()) == 1);
    assert(strcmp(vision_module_state()->objects[0], "chair") == 0);
    m = text_msg(MSG_REQUEST, "table");
    assert(vision_handle_message(&m) == -1);
    assert(vision_count(vision_module_state()) == 1);
    m = text_msg(MSG_NOTIFY, "lamp");
    m.data[m.size - 1] = 'x'; /* unterminated */
    assert(vision_handle_message(&m) == -1);
    assert(vision_count(vision_module_state()) == 1);
    assert(vision_handle_message(NULL) == -1);
    /* Full table rejects instead of silently dropping. */
    for (int i = vision_count(vision_module_state()); i < MAX_OBJECTS; i++) {
        vision_detect(vision_module_state(), "fill");
    }
    m = text_msg(MSG_NOTIFY, "overflow");
    assert(vision_handle_message(&m) == -1);
    assert(vision_count(vision_module_state()) == MAX_OBJECTS);

    /* hearing: same contract, sound labels. */
    hearing_init(hearing_module_state());
    m = text_msg(MSG_NOTIFY, "doorbell");
    assert(hearing_handle_message(&m) == 0);
    assert(hearing_count(hearing_module_state()) == 1);
    m = text_msg(MSG_TIMER, "doorbell");
    assert(hearing_handle_message(&m) == -1);
    assert(hearing_count(hearing_module_state()) == 1);
    m = text_msg(MSG_NOTIFY, "");
    assert(hearing_handle_message(&m) == -1);
    assert(hearing_count(hearing_module_state()) == 1);

    /* speech: MSG_REQUEST stores text; speaking never claimed. */
    speech_init(speech_module_state());
    m = text_msg(MSG_REQUEST, "hello");
    assert(speech_handle_message(&m) == 0);
    assert(strcmp(speech_module_state()->output, "hello") == 0);
    assert(speech_module_state()->speaking == 0);
    m = text_msg(MSG_NOTIFY, "hello");
    assert(speech_handle_message(&m) == -1);

    /* motor: exact "advance" only; no plan is a rejection. */
    motor_init(motor_module_state());
    m = text_msg(MSG_NOTIFY, "advance");
    assert(motor_handle_message(&m) == -1); /* no plan yet */
    int steps[] = {1, 2, 3};
    motor_add_plan(motor_module_state(), "walk", 0.5f, steps, 3);
    assert(motor_handle_message(&m) == 0);
    assert(motor_module_state()->plans[0].current_step == 1);
    m = text_msg(MSG_NOTIFY, "retreat");
    assert(motor_handle_message(&m) == -1);
    assert(motor_module_state()->plans[0].current_step == 1);
    m = text_msg(MSG_REQUEST, "advance");
    assert(motor_handle_message(&m) == -1);
    assert(motor_module_state()->plans[0].current_step == 1);

    /* spatial: exact binary payload, confidence validated. */
    spatial_init(spatial_module_state());
    SpatialLandmarkMsg payload = {3, 4, 7, 0.9f};
    memset(&m, 0, sizeof(m));
    m.type = MSG_NOTIFY;
    m.from_port = -1;
    m.size = sizeof(payload);
    memcpy(m.data, &payload, sizeof(payload));
    assert(spatial_handle_message(&m) == 0);
    assert(spatial_module_state()->count == 1);
    float dist = 0.0f;
    assert(spatial_find_nearest(0, 0, 7, 10, NULL, NULL, &dist));
    assert(fabsf(dist - 5.0f) < 0.001f);
    payload.confidence = 1.5f;
    memcpy(m.data, &payload, sizeof(payload));
    assert(spatial_handle_message(&m) == -1);
    assert(spatial_module_state()->count == 1);
    payload.confidence = NAN;
    memcpy(m.data, &payload, sizeof(payload));
    assert(spatial_handle_message(&m) == -1);
    assert(spatial_module_state()->count == 1);
    m.size = sizeof(payload) - 1; /* truncated */
    assert(spatial_handle_message(&m) == -1);
    assert(spatial_module_state()->count == 1);

    /* io: NOTIFY is ingress, REQUEST queues output. */
    io_init(io_module_state());
    m = text_msg(MSG_NOTIFY, "user line");
    assert(io_handle_message(&m) == 0);
    assert(io_module_state()->input_ready == 1);
    const char* line = io_read(io_module_state());
    assert(line && strcmp(line, "user line") == 0);
    assert(io_module_state()->input_ready == 0);
    m = text_msg(MSG_REQUEST, "reply text");
    assert(io_handle_message(&m) == 0);
    assert(strcmp(io_module_state()->output, "reply text") == 0);
    m = text_msg(MSG_BROADCAST, "noise");
    assert(io_handle_message(&m) == -1);
    assert(strcmp(io_module_state()->output, "reply text") == 0);

    printf("test_periphery_handlers: all assertions passed\n");
    return 0;
}
