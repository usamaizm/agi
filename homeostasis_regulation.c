#include "homeostasis_regulation.h"

#include <math.h>
#include <string.h>

static int name_valid(const char* name) {
    if (!name || name[0] == '\0') return 0;
    size_t len = strlen(name);
    return len < HOMEOSTASIS_REGULATION_NAME_MAX;
}

static HomeostasisRegulationVariable* find_mutable(
    HomeostasisRegulationState* state, const char* name) {
    if (!state || !name_valid(name)) return NULL;
    for (int i = 0; i < HOMEOSTASIS_REGULATION_MAX_VARIABLES; i++) {
        HomeostasisRegulationVariable* v = &state->variables[i];
        if (v->active && strcmp(v->name, name) == 0) return v;
    }
    return NULL;
}

static void recount(HomeostasisRegulationState* state) {
    state->count = 0;
    state->in_band_count = 0;
    state->out_of_band_count = 0;
    state->unobserved_count = 0;
    state->worst_normalized_deviation = 0.0;
    for (int i = 0; i < HOMEOSTASIS_REGULATION_MAX_VARIABLES; i++) {
        const HomeostasisRegulationVariable* v = &state->variables[i];
        if (!v->active) continue;
        state->count++;
        switch (v->status) {
            case HOMEOSTASIS_REGULATION_IN_BAND:
                state->in_band_count++;
                break;
            case HOMEOSTASIS_REGULATION_LOW:
            case HOMEOSTASIS_REGULATION_HIGH: {
                state->out_of_band_count++;
                double span = v->high - v->low;
                double deviation = v->status == HOMEOSTASIS_REGULATION_LOW
                                       ? (v->low - v->value) / span
                                       : (v->value - v->high) / span;
                if (deviation > state->worst_normalized_deviation)
                    state->worst_normalized_deviation = deviation;
                break;
            }
            case HOMEOSTASIS_REGULATION_UNOBSERVED:
            default:
                state->unobserved_count++;
                break;
        }
    }
}

void homeostasis_regulation_init(void* state_ptr) {
    HomeostasisRegulationState* state =
        (HomeostasisRegulationState*)state_ptr;
    if (!state) return;
    memset(state, 0, sizeof(*state));
}

void homeostasis_regulation_run(void* state_ptr) {
    /* Ticking invents no readings; summaries are recomputed exactly
     * from recorded variables. */
    HomeostasisRegulationState* state =
        (HomeostasisRegulationState*)state_ptr;
    if (!state) return;
    recount(state);
}

void homeostasis_regulation_cleanup(void* state_ptr) {
    homeostasis_regulation_init(state_ptr);
}

int homeostasis_regulation_configure(HomeostasisRegulationState* state,
                                     const char* name, double setpoint,
                                     double low, double high,
                                     double proportional_gain,
                                     double integral_gain, double max_step,
                                     double integral_limit) {
    if (!state || !name_valid(name) || !isfinite(setpoint) ||
        !isfinite(low) || !isfinite(high) ||
        !isfinite(proportional_gain) || !isfinite(integral_gain) ||
        !isfinite(max_step) || !isfinite(integral_limit) || low >= high ||
        setpoint < low || setpoint > high || proportional_gain < 0.0 ||
        integral_gain < 0.0 ||
        (proportional_gain == 0.0 && integral_gain == 0.0) ||
        max_step <= 0.0 || integral_limit < 0.0) {
        return -1;
    }
    HomeostasisRegulationVariable* v = find_mutable(state, name);
    if (!v) {
        for (int i = 0; i < HOMEOSTASIS_REGULATION_MAX_VARIABLES; i++) {
            if (!state->variables[i].active) {
                v = &state->variables[i];
                break;
            }
        }
        if (!v) return -1;
    }
    memset(v, 0, sizeof(*v));
    memcpy(v->name, name, strlen(name) + 1);
    v->active = 1;
    v->setpoint = setpoint;
    v->low = low;
    v->high = high;
    v->proportional_gain = proportional_gain;
    v->integral_gain = integral_gain;
    v->max_step = max_step;
    v->integral_limit = integral_limit;
    v->status = HOMEOSTASIS_REGULATION_UNOBSERVED;
    recount(state);
    return 0;
}

int homeostasis_regulation_observe(HomeostasisRegulationState* state,
                                   const char* name, double value,
                                   int64_t now_ms,
                                   double* correction_out) {
    HomeostasisRegulationVariable* v = find_mutable(state, name);
    if (!v || !isfinite(value) || now_ms < 0 ||
        (v->observations > 0 && now_ms < v->last_observed_ms)) {
        if (state) state->rejected_observations++;
        return -1;
    }
    double error = v->setpoint - value;
    double correction = 0.0;
    if (value < v->low) {
        v->status = HOMEOSTASIS_REGULATION_LOW;
    } else if (value > v->high) {
        v->status = HOMEOSTASIS_REGULATION_HIGH;
    } else {
        v->status = HOMEOSTASIS_REGULATION_IN_BAND;
    }
    if (v->status != HOMEOSTASIS_REGULATION_IN_BAND) {
        /* Anti-windup: the integral is clamped to its limit before
         * use, so a long excursion cannot store an unbounded kick. */
        v->integral += error;
        if (v->integral > v->integral_limit)
            v->integral = v->integral_limit;
        if (v->integral < -v->integral_limit)
            v->integral = -v->integral_limit;
        correction = v->proportional_gain * error +
                     v->integral_gain * v->integral;
        if (correction > v->max_step) correction = v->max_step;
        if (correction < -v->max_step) correction = -v->max_step;
    } else {
        /* In band: no correction, and the integral bleeds to zero so
         * recovery does not overshoot on stale history. */
        v->integral = 0.0;
    }
    v->value = value;
    v->correction = correction;
    v->last_observed_ms = now_ms;
    v->observations++;
    state->total_observations++;
    if (correction_out) *correction_out = correction;
    recount(state);
    return 0;
}

const HomeostasisRegulationVariable* homeostasis_regulation_find(
    const HomeostasisRegulationState* state, const char* name) {
    if (!state || !name_valid(name)) return NULL;
    for (int i = 0; i < HOMEOSTASIS_REGULATION_MAX_VARIABLES; i++) {
        const HomeostasisRegulationVariable* v = &state->variables[i];
        if (v->active && strcmp(v->name, name) == 0) return v;
    }
    return NULL;
}

int64_t homeostasis_regulation_age_ms(const HomeostasisRegulationState* state,
                                      const char* name, int64_t now_ms) {
    const HomeostasisRegulationVariable* v =
        homeostasis_regulation_find(state, name);
    if (!v || v->observations == 0 || now_ms < v->last_observed_ms)
        return -1;
    return now_ms - v->last_observed_ms;
}

static HomeostasisRegulationState module_state = {0};

int homeostasis_regulation_handle_message(const Message* msg) {
    if (!msg || msg->is_remote || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(HomeostasisRegulationCommandMsg)) {
        return -1;
    }
    HomeostasisRegulationCommandMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.magic != HOMEOSTASIS_REGULATION_MAGIC) return -1;
    /* Name must be NUL-terminated with zero padding after it. */
    size_t i = 0;
    while (i < sizeof(payload.name) && payload.name[i] != '\0') i++;
    if (i == 0 || i >= sizeof(payload.name)) return -1;
    for (size_t j = i + 1; j < sizeof(payload.name); j++) {
        if (payload.name[j] != '\0') return -1;
    }
    if (payload.op == HOMEOSTASIS_REGULATION_OP_CONFIGURE) {
        return homeostasis_regulation_configure(
            &module_state, payload.name, payload.setpoint, payload.low,
            payload.high, payload.proportional_gain, payload.integral_gain,
            payload.max_step, payload.integral_limit);
    }
    if (payload.op == HOMEOSTASIS_REGULATION_OP_OBSERVE) {
        return homeostasis_regulation_observe(&module_state, payload.name,
                                              payload.value, payload.now_ms,
                                              NULL);
    }
    return -1;
}

HomeostasisRegulationState* homeostasis_regulation_module_state(void) {
    return &module_state;
}

Module* homeostasis_regulation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "homeostasis_regulation", &module_state,
                      homeostasis_regulation_init,
                      homeostasis_regulation_run,
                      homeostasis_regulation_cleanup);
    }
    return &m;
}
