#include "episodic_memory.h"
#include "context.h"
#include "memory_safety.h"
#include "port.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <math.h>

#define CONSOLIDATION_INTERVAL 30
#define FORGET_THRESHOLD 0.05f
#define SIGNIFICANCE_DECAY 0.98f
#define RECALL_BOOST 0.15f

static EpisodicMemoryState state = {0};

void episodic_memory_init(void* state_ptr) {
    EpisodicMemoryState* em = (EpisodicMemoryState*)state_ptr;
    if (!em) return;
    memset(em, 0, sizeof(EpisodicMemoryState));
    em->next_id = 1;
}

void episodic_memory_run(void* state_ptr) {
    EpisodicMemoryState* em = (EpisodicMemoryState*)state_ptr;
    if (!em) return;

    /* Milestone D (DQ2): the 10% random +0.02 reward formerly
     * emitted here is removed. A scalar reward that is not a scored
     * outcome is theater; nothing in this module scores an outcome,
     * so it emits no reward at all now. */

    if (em->episode_count > 0 && (time(NULL) - em->last_consolidation) > CONSOLIDATION_INTERVAL) {
        episodic_memory_consolidate(em);
        episodic_memory_forget(em, FORGET_THRESHOLD);
        em->last_consolidation = time(NULL);
    }

    for (int i = 0; i < em->episode_count; i++) {
        em->episodes[i].significance *= SIGNIFICANCE_DECAY;
        if (em->episodes[i].significance < 0.01f) {
            em->episodes[i].significance = 0.01f;
        }
    }
}

void episodic_memory_cleanup(void* state_ptr) {
    (void)state_ptr;
}

/* Consume bounded event-bus notifications as episodes. */
int episodic_memory_handle_message(const Message* msg) {
    if (!msg) return -1;
    if (msg->type != MSG_NOTIFY) return 0;
    if (msg->size < 2 || msg->size > EPISODIC_MEMORY_TEXT_MAX ||
        msg->data[msg->size - 1] != '\0' ||
        memchr(msg->data, '\0', msg->size) != msg->data + msg->size - 1) {
        return -1;
    }
    const char* source = "event_bus";
    PortManager* pm = get_port_manager();
    if (pm && msg->from_port >= 0 && msg->from_port < MAX_PORTS &&
        pm->ports[msg->from_port].name[0] != '\0') {
        source = pm->ports[msg->from_port].name;
    }
    return episodic_memory_record(episodic_memory_module_state(),
                                  source, msg->data, 0.5f) < 0 ? -1 : 0;
}

int episodic_memory_record(EpisodicMemoryState* em, const char* source, const char* event, float significance) {
    if (!em || !source || !event) return -1;
    if (em->episode_count >= EPISODIC_MEMORY_MAX_EPISODES) return -1;

    EpisodicMemoryEntry* e = &em->episodes[em->episode_count++];
    e->id = em->next_id++;
    safe_strcpy(e->source, source, sizeof(e->source));
    safe_strcpy(e->event, event, sizeof(e->event));
    e->significance = significance;
    e->base_significance = significance;
    e->timestamp = time(NULL);
    e->recall_count = 0;
    e->last_recalled = 0;
    return e->id;
}

const EpisodicMemoryEntry* episodic_memory_latest(EpisodicMemoryState* em) {
    if (!em || em->episode_count == 0) return NULL;
    return &em->episodes[em->episode_count - 1];
}

int episodic_memory_count(EpisodicMemoryState* em) {
    return em ? em->episode_count : 0;
}

int episodic_memory_recall_by_similarity(EpisodicMemoryState* em, const char* query, int* out_ids, int max_results) {
    if (!em || !query || !out_ids || max_results <= 0) return 0;
    int count = 0;
    float scores[EPISODIC_MEMORY_MAX_EPISODES] = {0};
    int indices[EPISODIC_MEMORY_MAX_EPISODES];

    for (int i = 0; i < em->episode_count; i++) {
        float score = 0;
        if (strstr(em->episodes[i].event, query)) score += 0.8f;
        if (strstr(em->episodes[i].source, query)) score += 0.5f;
        score *= em->episodes[i].significance;
        scores[i] = score;
        indices[i] = i;
    }

    for (int i = 0; i < em->episode_count && count < max_results; i++) {
        for (int j = i + 1; j < em->episode_count; j++) {
            if (scores[j] > scores[i]) {
                float ts = scores[i]; scores[i] = scores[j]; scores[j] = ts;
                int ti = indices[i]; indices[i] = indices[j]; indices[j] = ti;
            }
        }
        if (scores[i] > 0.1f) {
            out_ids[count++] = em->episodes[indices[i]].id;
            em->episodes[indices[i]].recall_count++;
            em->episodes[indices[i]].last_recalled = time(NULL);
            em->episodes[indices[i]].significance = fminf(1.0f, em->episodes[indices[i]].significance + RECALL_BOOST);
            em->total_recalls++;
        }
    }

    return count;
}

int episodic_memory_recall_temporal_cluster(EpisodicMemoryState* em, long time_window, int* out_ids, int max_results) {
    if (!em || !out_ids || max_results <= 0) return 0;
    if (em->episode_count == 0) return 0;

    int ref = em->episode_count - 1;
    time_t ref_time = em->episodes[ref].timestamp;
    int count = 0;

    for (int i = em->episode_count - 1; i >= 0 && count < max_results; i--) {
        double diff = difftime(em->episodes[i].timestamp, ref_time);
        if (diff >= -(double)time_window && diff <= (double)time_window) {
            out_ids[count++] = em->episodes[i].id;
        }
    }

    return count;
}

void episodic_memory_consolidate(EpisodicMemoryState* em) {
    if (!em) return;
    int consolidated = 0;
    for (int i = 0; i < em->episode_count; i++) {
        if (em->episodes[i].recall_count > 2 && em->episodes[i].significance > 0.3f) {
            em->episodes[i].significance = fminf(1.0f, em->episodes[i].significance + 0.1f);
            consolidated++;
        }
    }
    em->consolidated_count = consolidated;
}

void episodic_memory_forget(EpisodicMemoryState* em, float threshold) {
    if (!em) return;
    for (int i = 0; i < em->episode_count; i++) {
        if (em->episodes[i].significance < threshold && em->episodes[i].recall_count == 0) {
            for (int j = i; j < em->episode_count - 1; j++) {
                em->episodes[j] = em->episodes[j + 1];
            }
            em->episode_count--;
            i--;
        }
    }
}

int episodic_memory_replay(EpisodicMemoryState* em, char* out_text, int out_size) {
    if (!em || !out_text || out_size <= 0) return 0;
    if (em->episode_count == 0) return 0;

    int idx = rand() % em->episode_count;
    em->episodes[idx].recall_count++;
    em->episodes[idx].last_recalled = time(NULL);
    em->episodes[idx].significance = fminf(1.0f, em->episodes[idx].significance + RECALL_BOOST);
    em->total_recalls++;

    safe_snprintf(out_text, (size_t)out_size, "I recall: [%s] %s",
                  em->episodes[idx].source, em->episodes[idx].event);
    return 1;
}

const EpisodicMemoryEntry* episodic_memory_get(EpisodicMemoryState* em, int id) {
    if (!em) return NULL;
    for (int i = 0; i < em->episode_count; i++) {
        if (em->episodes[i].id == id) return &em->episodes[i];
    }
    return NULL;
}

EpisodicMemoryState* episodic_memory_module_state(void) {
    return &state;
}

Module* episodic_memory_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "episodic_memory", &state, episodic_memory_init, episodic_memory_run, episodic_memory_cleanup);
    }
    return &m;
}
