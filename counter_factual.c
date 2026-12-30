#include "counter_factual.h"
#include "memory_safety.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static CounterFactualState cf_state = {0};

static int cf_unit_or_unreported(float value) {
    return value == -1.0f ||
           (isfinite(value) && value >= 0.0f && value <= 1.0f);
}

static int cf_text_ok(const char* text) {
    if (!text || text[0] == '\0' ||
        strlen(text) >= COUNTER_FACTUAL_TEXT_MAX) {
        return 0;
    }
    /* '|' and '\n' would corrupt the persistence format. */
    return strchr(text, '|') == NULL && strchr(text, '\n') == NULL;
}

static int cf_field(const char* field, size_t size, int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int cf_counts_valid(const CounterFactualState* cs) {
    return cs->scenario_count >= 0 &&
           cs->scenario_count <= COUNTER_FACTUAL_MAX_SCENARIOS &&
           cs->total_generated >= 0 && cs->useful_count >= 0;
}

void counter_factual_init(void* state) {
    CounterFactualState* cs = (CounterFactualState*)state;
    if (!cs) return;
    memset(cs, 0, sizeof(CounterFactualState));
    cs->imagination_depth = 0.3f;
    cs->learning_rate = 0.1f;
}

void counter_factual_run(void* state) {
    /* Ticking drifts no imagination depth and emits no
     * reward: depth changes only when reported. The
     * learning_rate field stays inert (Milestone D D2;
     * removing it would change the persistence format). */
    (void)state;
}

void counter_factual_cleanup(void* state) {
    counter_factual_init(state);
}

int counter_factual_generate(CounterFactualState* cs, const char* antecedent, const char* actual, const char* imagined) {
    if (!cs || !cf_text_ok(antecedent) || !cf_text_ok(actual) ||
        !cf_text_ok(imagined) || !cf_counts_valid(cs)) {
        return -1;
    }

    for (int i = 0; i < cs->scenario_count; i++) {
        if (strcmp(cs->scenarios[i].antecedent, antecedent) == 0) {
            return i;
        }
    }

    if (cs->scenario_count >= COUNTER_FACTUAL_MAX_SCENARIOS) return -1;

    CounterFactual* cf = &cs->scenarios[cs->scenario_count];
    memset(cf, 0, sizeof(*cf));
    safe_strcpy(cf->antecedent, antecedent, sizeof(cf->antecedent));
    safe_strcpy(cf->actual, actual, sizeof(cf->actual));
    safe_strcpy(cf->imagined, imagined, sizeof(cf->imagined));
    cf->confidence = -1.0f;
    cf->utility = -1.0f;
    cf->generated = time(NULL);
    cf->times_used = 0;
    cs->scenario_count++;
    cs->total_generated++;
    cs->last_generated = cf->generated;
    return cs->scenario_count - 1;
}

int counter_factual_generate_from_relation(CounterFactualState* cs, const char* cause, const char* effect) {
    if (!cs || !cause || !effect || cause[0] == '\0' ||
        effect[0] == '\0') {
        return -1;
    }
    char antecedent[COUNTER_FACTUAL_TEXT_MAX];
    char actual[COUNTER_FACTUAL_TEXT_MAX];
    char imagined[COUNTER_FACTUAL_TEXT_MAX];
    if (snprintf(antecedent, sizeof(antecedent),
                 "What if %s was different?", cause) >=
            (int)sizeof(antecedent) ||
        snprintf(actual, sizeof(actual), "%s leads to %s",
                 cause, effect) >= (int)sizeof(actual) ||
        snprintf(imagined, sizeof(imagined), "If no %s then no %s",
                 cause, effect) >= (int)sizeof(imagined)) {
        return -1;
    }
    return counter_factual_generate(cs, antecedent, actual, imagined);
}

const CounterFactual* counter_factual_get_best(CounterFactualState* cs) {
    if (!cs || !cf_counts_valid(cs) || cs->scenario_count == 0) {
        return NULL;
    }
    int best = 0;
    for (int i = 1; i < cs->scenario_count; i++) {
        float best_score =
            (cs->scenarios[best].confidence > 0.0f
                 ? cs->scenarios[best].confidence : 0.0f) +
            (cs->scenarios[best].utility > 0.0f
                 ? cs->scenarios[best].utility : 0.0f);
        float curr_score =
            (cs->scenarios[i].confidence > 0.0f
                 ? cs->scenarios[i].confidence : 0.0f) +
            (cs->scenarios[i].utility > 0.0f
                 ? cs->scenarios[i].utility : 0.0f);
        if (curr_score > best_score) best = i;
    }
    return &cs->scenarios[best];
}

void counter_factual_mark_useful(CounterFactualState* cs, int index) {
    if (!cs || !cf_counts_valid(cs) || index < 0 ||
        index >= cs->scenario_count) {
        return;
    }
    cs->scenarios[index].times_used++;
    cs->useful_count++;
}

int counter_factual_count(CounterFactualState* cs) {
    /* NULL-safe count (established contract: no state, no
     * scenarios); -1 only for incoherent recorded counts. */
    if (!cs) return 0;
    return cf_counts_valid(cs) ? cs->scenario_count : -1;
}

float counter_factual_get_utility(CounterFactualState* cs) {
    if (!cs || !cf_counts_valid(cs) || cs->total_generated == 0) {
        return -1.0f;
    }
    return (float)cs->useful_count / (float)cs->total_generated;
}

void counter_factual_imagine_alternatives(CounterFactualState* cs, const char* situation) {
    if (!cs || !situation || situation[0] == '\0') return;
    char antecedent[COUNTER_FACTUAL_TEXT_MAX];
    char actual[COUNTER_FACTUAL_TEXT_MAX];
    char imagined[COUNTER_FACTUAL_TEXT_MAX];
    if (snprintf(antecedent, sizeof(antecedent),
                 "What if %s was different", situation) >=
            (int)sizeof(antecedent) ||
        snprintf(actual, sizeof(actual), "Actually %s happened",
                 situation) >= (int)sizeof(actual) ||
        snprintf(imagined, sizeof(imagined), "%s would differ",
                 situation) >= (int)sizeof(imagined)) {
        return;
    }
    counter_factual_generate(cs, antecedent, actual, imagined);
}


static int counter_factual_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(CounterFactualCmdMsg)) return -1;
    CounterFactualCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != COUNTER_FACTUAL_CMD_MAGIC || !cf_counts_valid(&cf_state)) return -1;
    if (p.op == COUNTER_FACTUAL_CMD_GENERATE) {
        if (!cf_field(p.antecedent,sizeof(p.antecedent),0) || !cf_field(p.actual,sizeof(p.actual),0) || !cf_field(p.imagined,sizeof(p.imagined),0)) return -1;
        for (int i=0;i<cf_state.scenario_count;i++) if (!strcmp(cf_state.scenarios[i].antecedent,p.antecedent)) return -1;
        return counter_factual_generate(&cf_state,p.antecedent,p.actual,p.imagined) >= 0 ? 0 : -1;
    }
    if (p.op == COUNTER_FACTUAL_CMD_MARK_USEFUL) {
        if (p.index < 0 || p.index >= cf_state.scenario_count) return -1;
        counter_factual_mark_useful(&cf_state,p.index); return 0;
    }
    if (p.op == COUNTER_FACTUAL_CMD_QUERY_BEST) return counter_factual_get_best(&cf_state) ? 0 : -1;
    return -1;
}
int counter_factual_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return counter_factual_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CounterFactualReportMsg)) {
        return -1;
    }
    CounterFactualReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    CounterFactualState* cs = &cf_state;
    if (!cf_field(payload.antecedent, sizeof(payload.antecedent), 1) ||
        !cf_field(payload.actual, sizeof(payload.actual), 1) ||
        !cf_field(payload.imagined, sizeof(payload.imagined), 1) ||
        !cf_unit_or_unreported(payload.confidence) ||
        !cf_unit_or_unreported(payload.utility) ||
        payload.generated < 0 || payload.times_used < 0 ||
        payload.useful_count < 0 ||
        !isfinite(payload.imagination_depth) ||
        payload.imagination_depth < 0.0f ||
        payload.imagination_depth > 1.0f ||
        !isfinite(payload.learning_rate) ||
        payload.learning_rate < 0.0f || payload.learning_rate > 1.0f ||
        payload.last_generated < 0 || !cf_counts_valid(cs)) {
        return -1;
    }
    int append = payload.antecedent[0] != '\0';
    if (append) {
        if (!cf_text_ok(payload.antecedent) ||
            !cf_text_ok(payload.actual) ||
            !cf_text_ok(payload.imagined) ||
            cs->scenario_count >= COUNTER_FACTUAL_MAX_SCENARIOS ||
            payload.total_generated < cs->scenario_count + 1 ||
            payload.last_generated < payload.generated) {
            return -1;
        }
        for (int i = 0; i < cs->scenario_count; i++) {
            if (strcmp(cs->scenarios[i].antecedent,
                       payload.antecedent) == 0) {
                return -1;
            }
        }
    } else if (payload.actual[0] != '\0' ||
               payload.imagined[0] != '\0' ||
               payload.confidence != -1.0f ||
               payload.utility != -1.0f || payload.generated != 0 ||
               payload.times_used != 0 ||
               payload.total_generated < cs->scenario_count) {
        return -1;
    }
    if (append) {
        CounterFactual* cf = &cs->scenarios[cs->scenario_count];
        memset(cf, 0, sizeof(*cf));
        memcpy(cf->antecedent, payload.antecedent,
               sizeof(cf->antecedent));
        memcpy(cf->actual, payload.actual, sizeof(cf->actual));
        memcpy(cf->imagined, payload.imagined, sizeof(cf->imagined));
        cf->confidence = payload.confidence;
        cf->utility = payload.utility;
        cf->generated = (time_t)payload.generated;
        cf->times_used = payload.times_used;
        cs->scenario_count++;
    }
    cs->total_generated = payload.total_generated;
    cs->useful_count = payload.useful_count;
    cs->imagination_depth = payload.imagination_depth;
    cs->learning_rate = payload.learning_rate;
    cs->last_generated = (time_t)payload.last_generated;
    return 0;
}

CounterFactualState* counter_factual_module_state(void) {
    return &cf_state;
}

Module* counter_factual_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        /* Keep the internal identity aligned with the generated registry port. */
        module_create(&m, "counter_factual", &cf_state, counter_factual_init, counter_factual_run, counter_factual_cleanup);
    }
    return &m;
}
