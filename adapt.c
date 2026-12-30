#include "adapt.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>
#include <time.h>

static AdaptState adapt_state = {0};

static int adapt_field(const char* field, size_t size,
                       int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int adapt_learning_rate_valid(float value) {
    return value == -1.0f ||
           (isfinite(value) && value >= MIN_LEARNING_RATE &&
            value <= MAX_LEARNING_RATE);
}

static int adapt_rate_valid(float value, float max) {
    return value == -1.0f ||
           (isfinite(value) && value >= 0.0f && value <= max);
}

static int adapt_counts_valid(const AdaptState* a) {
    return a->adaptation_count >= 0 &&
           a->adaptation_count <= MAX_ADAPTATIONS &&
           a->failed_attempts >= 0;
}

void adapt_init(void* state_) {
    AdaptState* a = (AdaptState*)state_;
    if (!a) return;
    memset(a, 0, sizeof(*a));
    a->learning_rate = -1.0f;        /* unreported */
    a->adaptation_rate = -1.0f;      /* unreported */
    a->success_rate = -1.0f;         /* unreported */
    a->convergence_threshold = -1.0f; /* unreported */
}

void adapt_run(void* state_) {
    /* Ticking tunes nothing and derives no rate. */
    (void)state_;
}

void adapt_cleanup(void* state_) {
    adapt_init(state_);
}

void adapt_record(AdaptState* a, const char* parameter,
                  float old_val, float new_val, float improvement) {
    if (!a || !parameter || parameter[0] == '\0' ||
        strlen(parameter) >= sizeof(a->adaptations[0].parameter) ||
        !isfinite(old_val) || !isfinite(new_val) ||
        !isfinite(improvement) || !adapt_counts_valid(a) ||
        a->adaptation_count >= MAX_ADAPTATIONS) {
        return;
    }
    Adaptation* ad = &a->adaptations[a->adaptation_count];
    memset(ad, 0, sizeof(*ad));
    safe_strcpy(ad->parameter, parameter, sizeof(ad->parameter));
    ad->old_value = old_val;
    ad->new_value = new_val;
    ad->improvement = improvement;
    ad->timestamp = time(NULL);
    a->adaptation_count++;
    a->last_adaptation = ad->timestamp;
    if (improvement <= 0.0f) {
        a->failed_attempts++;
    }
    /* success_rate stays exactly as reported; it is never
     * derived by formula from recorded entries. */
}

int adapt_auto_tune(AdaptState* a, const char* parameter,
                    float current, float target) {
    /* Improvement cannot be measured here; refuse instead
     * of inventing it by construction. */
    (void)a;
    (void)parameter;
    (void)current;
    (void)target;
    return -1;
}

float adapt_get_learning_rate(AdaptState* a) {
    return a ? a->learning_rate : -1.0f;
}

void adapt_adjust_learning_rate(AdaptState* a, float success) {
    if (!a || !isfinite(success) || success < 0.0f ||
        success > 1.0f || a->learning_rate < 0.0f) {
        return;
    }
    if (success > 0.5f) {
        a->learning_rate *= 1.1f;
    } else if (success < 0.3f) {
        a->learning_rate *= 0.9f;
    }
    if (a->learning_rate > MAX_LEARNING_RATE) {
        a->learning_rate = MAX_LEARNING_RATE;
    }
    if (a->learning_rate < MIN_LEARNING_RATE) {
        a->learning_rate = MIN_LEARNING_RATE;
    }
}

int adapt_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(AdaptReportMsg)) {
        return -1;
    }
    AdaptReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    AdaptState* a = &adapt_state;
    if (!adapt_field(payload.parameter, sizeof(payload.parameter),
                     1) ||
        !adapt_learning_rate_valid(payload.learning_rate) ||
        !adapt_rate_valid(payload.adaptation_rate, INFINITY) ||
        !adapt_rate_valid(payload.success_rate, 1.0f) ||
        payload.failed_attempts < 0 ||
        !adapt_rate_valid(payload.convergence_threshold,
                          INFINITY) ||
        !adapt_counts_valid(a)) {
        return -1;
    }
    int append = payload.parameter[0] != '\0';
    if (append) {
        if (!isfinite(payload.old_value) ||
            !isfinite(payload.new_value) ||
            !isfinite(payload.improvement) ||
            payload.timestamp < 0 ||
            a->adaptation_count >= MAX_ADAPTATIONS) {
            return -1;
        }
    } else if (payload.old_value != 0.0f ||
               payload.new_value != 0.0f ||
               payload.improvement != 0.0f ||
               payload.timestamp != 0) {
        return -1;
    }
    if (append) {
        Adaptation* ad = &a->adaptations[a->adaptation_count];
        memset(ad, 0, sizeof(*ad));
        memcpy(ad->parameter, payload.parameter,
               sizeof(ad->parameter));
        ad->old_value = payload.old_value;
        ad->new_value = payload.new_value;
        ad->improvement = payload.improvement;
        ad->timestamp = (time_t)payload.timestamp;
        a->adaptation_count++;
        if (ad->timestamp > a->last_adaptation) {
            a->last_adaptation = ad->timestamp;
        }
    }
    a->learning_rate = payload.learning_rate;
    a->adaptation_rate = payload.adaptation_rate;
    a->success_rate = payload.success_rate;
    a->failed_attempts = payload.failed_attempts;
    a->convergence_threshold = payload.convergence_threshold;
    return 0;
}

AdaptState* adapt_module_state(void) {
    return &adapt_state;
}

Module* adapt_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "adapt", &adapt_state, adapt_init,
                      adapt_run, adapt_cleanup);
    }
    return &m;
}
