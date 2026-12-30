#include "logic.h"
#include "memory_safety.h"

#include <limits.h>
#include <math.h>
#include <string.h>
#include <time.h>

static LogicState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int logic_field(const char* field, size_t size,
                       int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int logic_unit(float value) {
    return isfinite(value) && value >= 0.0f && value <= 1.0f;
}

static int logic_counts_valid(const LogicState* l) {
    return l->premise_count >= 0 && l->premise_count <= MAX_PREMISES &&
           l->syllogism_count >= 0 &&
           l->syllogism_count <= MAX_SYLLOGISMS &&
           l->fallacy_count >= 0 && l->fallacy_count <= MAX_FALLACIES;
}

void logic_init(void* state_) {
    LogicState* l = (LogicState*)state_;
    if (!l) return;
    memset(l, 0, sizeof(*l));
    l->logical_consistency = -1.0f; /* unreported */
}

void logic_run(void* state_) {
    /* Ticking derives no consistency from syllogism counts. */
    (void)state_;
}

void logic_cleanup(void* state_) {
    logic_init(state_);
}

int logic_add_premise(LogicState* l, const char* premise, float truth) {
    if (!l || !premise || premise[0] == '\0' ||
        strlen(premise) >= sizeof(l->premises[0].premise) ||
        !logic_unit(truth) || !logic_counts_valid(l) ||
        l->premise_count >= MAX_PREMISES) {
        return -1;
    }
    for (int i = 0; i < l->premise_count; i++) {
        if (strcmp(l->premises[i].premise, premise) == 0) return -1;
    }
    Premise* entry = &l->premises[l->premise_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->premise, premise, sizeof(entry->premise));
    entry->truth_value = truth;
    entry->asserted = time(NULL);
    l->premise_count++;
    return l->premise_count - 1;
}

int logic_form_syllogism(LogicState* l, const char* conclusion) {
    if (!l || !conclusion || conclusion[0] == '\0' ||
        strlen(conclusion) >= sizeof(l->syllogisms[0].conclusion) ||
        !logic_counts_valid(l) || l->premise_count == 0 ||
        l->syllogism_count >= MAX_SYLLOGISMS) {
        return -1;
    }
    for (int i = 0; i < l->syllogism_count; i++) {
        if (strcmp(l->syllogisms[i].conclusion, conclusion) == 0) {
            return -1;
        }
    }
    Syllogism* s = &l->syllogisms[l->syllogism_count];
    memset(s, 0, sizeof(*s));
    s->premise_count = l->premise_count;
    float total = 0.0f;
    for (int i = 0; i < l->premise_count; i++) {
        s->premises[i] = l->premises[i];
        total += l->premises[i].truth_value;
    }
    safe_strcpy(s->conclusion, conclusion, sizeof(s->conclusion));
    s->confidence = total / (float)l->premise_count;
    s->validity = LOGIC_UNDETERMINED;
    s->formed = time(NULL);
    l->syllogism_count++;
    return l->syllogism_count - 1;
}

LogicValidity logic_validate(LogicState* l, int syllogism_index) {
    if (!l || !logic_counts_valid(l) || syllogism_index < 0 ||
        syllogism_index >= l->syllogism_count) {
        return LOGIC_UNDETERMINED;
    }
    return l->syllogisms[syllogism_index].validity;
}

int logic_detect_fallacy(LogicState* l, const char* fallacy) {
    if (!l || !fallacy || fallacy[0] == '\0' ||
        strlen(fallacy) >= sizeof(l->fallacies[0].fallacy) ||
        !logic_counts_valid(l)) {
        return -1;
    }
    for (int i = 0; i < l->fallacy_count; i++) {
        if (strcmp(l->fallacies[i].fallacy, fallacy) == 0) {
            if (l->fallacies[i].detected_count >= INT_MAX) return -1;
            l->fallacies[i].detected_count++;
            return i;
        }
    }
    if (l->fallacy_count >= MAX_FALLACIES) return -1;
    Fallacy* entry = &l->fallacies[l->fallacy_count];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->fallacy, fallacy, sizeof(entry->fallacy));
    entry->detected_count = 1;
    l->fallacy_count++;
    return l->fallacy_count - 1;
}

float logic_get_consistency(LogicState* l) {
    return l ? l->logical_consistency : -1.0f;
}

int logic_infer(LogicState* l, const char* antecedent,
                const char* consequent) {
    (void)l;
    (void)antecedent;
    (void)consequent;
    return -1; /* refused: no inference engine exists */
}

int logic_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(LogicReportMsg)) {
        return -1;
    }
    LogicReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!logic_field(payload.premise, sizeof(payload.premise), 1) ||
        !logic_unit(payload.truth_value) || payload.asserted < 0 ||
        !(payload.logical_consistency == -1.0f ||
          logic_unit(payload.logical_consistency)) ||
        payload.last_reasoning < 0 || !logic_counts_valid(&state)) {
        return -1;
    }
    if (payload.premise[0] == '\0') {
        if (payload.truth_value != 0.0f || payload.asserted != 0) {
            return -1;
        }
    } else {
        if (state.premise_count >= MAX_PREMISES) return -1;
        for (int i = 0; i < state.premise_count; i++) {
            if (strcmp(state.premises[i].premise, payload.premise) == 0) {
                return -1;
            }
        }
        Premise* entry = &state.premises[state.premise_count];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->premise, payload.premise, sizeof(entry->premise));
        entry->truth_value = payload.truth_value;
        entry->asserted = (time_t)payload.asserted;
        state.premise_count++;
    }
    state.logical_consistency = payload.logical_consistency;
    state.last_reasoning = (time_t)payload.last_reasoning;
    return 0;
}

LogicState* logic_module_state(void) {
    return &state;
}

Module* logic_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "logic", &state, logic_init, logic_run,
                      logic_cleanup);
    }
    return &m;
}
