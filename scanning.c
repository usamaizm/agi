#include "scanning.h"
#include "memory_safety.h"
#include <limits.h>
#include <string.h>

static ScanningState state = {0};

static int scanning_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int scanning_count_valid(const ScanningState* ss) {
    return ss->pattern_count >= 0 &&
           ss->pattern_count <= MAX_SCAN_PATTERNS;
}

void scanning_init(void* state_ptr) {
    /* scan_speed records as unreported (0); no speed is
     * invented. */
    if (state_ptr) memset(state_ptr, 0, sizeof(ScanningState));
}

void scanning_run(void* state_ptr) {
    /* Ticking scans nothing. */
    (void)state_ptr;
}

void scanning_cleanup(void* state_ptr) {
    ScanningState* ss = (ScanningState*)state_ptr;
    if (ss) ss->continuous_mode = 0;
}

int scanning_add_pattern(ScanningState* ss, const char* pattern) {
    if (!ss || !pattern || pattern[0] == '\0' ||
        strlen(pattern) >= MAX_PATTERN_TEXT ||
        !scanning_count_valid(ss) ||
        ss->pattern_count >= MAX_SCAN_PATTERNS) {
        return -1;
    }
    for (int i = 0; i < ss->pattern_count; i++) {
        if (strcmp(ss->patterns[i].pattern, pattern) == 0) return -1;
    }
    ScanPattern* p = &ss->patterns[ss->pattern_count];
    memset(p, 0, sizeof(*p));
    safe_strcpy(p->pattern, pattern, sizeof(p->pattern));
    return ss->pattern_count++;
}

int scanning_scan_once(ScanningState* ss) {
    /* No scanner exists: refuse rather than fabricate hits. */
    (void)ss;
    return -1;
}

int scanning_scan_continuous(ScanningState* ss, int duration_secs) {
    (void)ss;
    (void)duration_secs;
    return -1;
}

int scanning_hit_count(ScanningState* ss, const char* pattern) {
    if (!ss || !pattern || !scanning_count_valid(ss)) return -1;
    for (int i = 0; i < ss->pattern_count; i++) {
        if (strcmp(ss->patterns[i].pattern, pattern) == 0) {
            return ss->patterns[i].hit_count;
        }
    }
    return -1;
}

int scanning_total_hits(ScanningState* ss) {
    return ss ? ss->total_hits : 0;
}

int scanning_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ScanningReportMsg)) {
        return -1;
    }
    ScanningReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!scanning_padded_field(payload.pattern,
                               sizeof(payload.pattern)) ||
        payload.hit_count < 0 ||
        (payload.last_result != 0 && payload.last_result != 1) ||
        (payload.hit_count == 0 && payload.last_result != 0) ||
        !scanning_count_valid(&state) ||
        state.pattern_count >= MAX_SCAN_PATTERNS ||
        state.total_hits < 0 ||
        payload.hit_count > INT_MAX - state.total_hits) {
        return -1;
    }
    for (int i = 0; i < state.pattern_count; i++) {
        if (strcmp(state.patterns[i].pattern, payload.pattern) == 0) {
            return -1;
        }
    }
    ScanPattern* p = &state.patterns[state.pattern_count];
    memset(p, 0, sizeof(*p));
    safe_strcpy(p->pattern, payload.pattern, sizeof(p->pattern));
    p->hit_count = payload.hit_count;
    p->last_result = payload.last_result;
    state.pattern_count++;
    state.total_hits += payload.hit_count;
    return 0;
}

ScanningState* scanning_module_state(void) {
    return &state;
}

Module* scanning_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "scanning", &state, scanning_init, scanning_run, scanning_cleanup);
    }
    return &m;
}
