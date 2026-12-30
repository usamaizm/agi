#include "working_memory.h"
#include "memory_safety.h"
#include "protocols.h"
#include "event_bus.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define WM_DECAY_GLOBAL 0.03f
#define WM_REHEARSAL_BOOST 0.15f
#define WM_LOAD_THRESHOLD 80.0f

static WorkingMemory wm_state = {0};

void working_memory_init(void* state) {
    WorkingMemory* wm = (WorkingMemory*)state;
    if (!wm) return;
    memset(wm, 0, sizeof(WorkingMemory));
    wm->decay_global = WM_DECAY_GLOBAL;
    wm->avg_activation = 0.5f;
}

void working_memory_run(void* state) {
    WorkingMemory* wm = (WorkingMemory*)state;
    if (!wm) return;
    wm_decay(wm);
    if (wm->chunk_count > 0 && rand() % 100 < 20) {
        wm_rehearse(wm);
    }
    float total = 0;
    for (int i = 0; i < wm->chunk_count; i++) {
        total += wm->chunks[i].activation;
    }
    wm->avg_activation = wm->chunk_count > 0 ? total / (float)wm->chunk_count : 0;
    /* Milestone D (DQ2): the scalar penalty formerly emitted here is
     * replaced by a typed load event. A load excursion is a
     * measurement, not a punishment; the event bus carries it (the
     * payload is "load=<n>") and any consumer can score it. */
    if (wm->central_executive_load > WM_LOAD_THRESHOLD) {
        char payload[EVENT_BUS_MAX_PAYLOAD];
        snprintf(payload, sizeof(payload), "load=%d", wm->central_executive_load);
        event_bus_publish(event_bus_module_state(), EVENT_BUS_LOAD_HIGH,
                          "working_memory", payload);
    }
}

void working_memory_cleanup(void* state) {
    (void)state;
}

static int find_chunk(WorkingMemory* wm, const char* name) {
    for (int i = 0; i < wm->chunk_count; i++) {
        if (strcmp(wm->chunks[i].name, name) == 0) return i;
    }
    return -1;
}

int wm_add_chunk(WorkingMemory* wm, const char* name, float initial_activation) {
    if (!wm || !name) return -1;
    int idx = find_chunk(wm, name);
    if (idx >= 0) {
        wm->chunks[idx].activation = fminf(1.0f, wm->chunks[idx].activation + 0.1f);
        wm->chunks[idx].last_accessed = time(NULL);
        wm->chunks[idx].access_count++;
        return idx;
    }
    if (wm->chunk_count >= WM_MAX_CHUNKS) {
        int lowest = 0;
        for (int i = 1; i < wm->chunk_count; i++) {
            if (wm->chunks[i].activation < wm->chunks[lowest].activation) {
                lowest = i;
            }
        }
        if (wm->chunks[lowest].activation < initial_activation) {
            safe_strcpy(wm->chunks[lowest].name, name, WM_CHUNK_NAME_MAX);
            wm->chunks[lowest].activation = initial_activation;
            wm->chunks[lowest].decay_rate = WM_DECAY_GLOBAL;
            wm->chunks[lowest].last_accessed = time(NULL);
            wm->chunks[lowest].access_count = 1;
            wm->chunks[lowest].rehearsal = WM_REHEARSAL_NONE;
            wm->chunks[lowest].sub_count = 0;
            return lowest;
        }
        return -1;
    }
    WMChunk* c = &wm->chunks[wm->chunk_count++];
    safe_strcpy(c->name, name, WM_CHUNK_NAME_MAX);
    c->activation = initial_activation;
    c->decay_rate = WM_DECAY_GLOBAL;
    c->last_accessed = time(NULL);
    c->access_count = 1;
    c->rehearsal = WM_REHEARSAL_NONE;
    c->sub_count = 0;
    return wm->chunk_count - 1;
}

int wm_add_phonological(WorkingMemory* wm, const char* item) {
    if (!wm || !item) return -1;
    if (wm->phono_count >= WM_PHONO_LOOP_SIZE) {
        for (int i = 1; i < WM_PHONO_LOOP_SIZE; i++) {
            safe_strcpy(wm->phonological_loop[i - 1], wm->phonological_loop[i], 32);
        }
        wm->phono_count = WM_PHONO_LOOP_SIZE - 1;
    }
    safe_strcpy(wm->phonological_loop[wm->phono_count], item, 32);
    wm->phono_count++;
    return wm->phono_count - 1;
}

int wm_add_visuospatial(WorkingMemory* wm, const char* item) {
    if (!wm || !item) return -1;
    if (wm->visuo_count >= WM_VISUO_SIZE) {
        for (int i = 1; i < WM_VISUO_SIZE; i++) {
            safe_strcpy(wm->visuospatial[i - 1], wm->visuospatial[i], 32);
        }
        wm->visuo_count = WM_VISUO_SIZE - 1;
    }
    safe_strcpy(wm->visuospatial[wm->visuo_count], item, 32);
    wm->visuo_count++;
    return wm->visuo_count - 1;
}

int wm_add_episodic_buffer(WorkingMemory* wm, const char* item) {
    if (!wm || !item) return -1;
    if (wm->ep_buf_count >= WM_EP_BUF_SIZE) {
        wm->ep_buf_count = 0;
    }
    safe_strcpy(wm->episodic_buffer[wm->ep_buf_count], item, 64);
    wm->ep_buf_count++;
    return wm->ep_buf_count - 1;
}

int wm_focus(WorkingMemory* wm, const char* name) {
    if (!wm || !name) return -1;
    int idx = wm_add_chunk(wm, name, 0.7f);
    if (idx >= 0) {
        wm->chunks[idx].activation = fminf(1.0f, wm->chunks[idx].activation + 0.3f);
    }
    wm->central_executive_load = (int)((float)wm->chunk_count * 12.5f);
    return idx;
}

void wm_rehearse(WorkingMemory* wm) {
    if (!wm) return;
    for (int i = 0; i < wm->chunk_count; i++) {
        wm->chunks[i].activation = fminf(1.0f, wm->chunks[i].activation + WM_REHEARSAL_BOOST);
        wm->chunks[i].rehearsal = WM_REHEARSAL_ARTICULATORY;
        wm->chunks[i].last_accessed = time(NULL);
    }
    wm->last_rehearsal = time(NULL);
    wm->central_executive_load = (int)((float)wm->chunk_count * 10.0f);
}

void wm_decay(WorkingMemory* wm) {
    if (!wm) return;
    for (int i = 0; i < wm->chunk_count; i++) {
        wm->chunks[i].activation -= wm->chunks[i].decay_rate;
        if (wm->chunks[i].activation < 0.0f) {
            wm->chunks[i].activation = 0.0f;
        }
    }
}

void wm_chunk_items(WorkingMemory* wm, const char* name, const char* sub1, const char* sub2, const char* sub3) {
    if (!wm || !name) return;
    int idx = wm_add_chunk(wm, name, 0.8f);
    if (idx < 0) return;
    WMChunk* c = &wm->chunks[idx];
    if (sub1) {
        safe_strcpy(c->sub_chunks[c->sub_count], sub1, WM_CHUNK_NAME_MAX);
        c->sub_count++;
    }
    if (sub2 && c->sub_count < 3) {
        safe_strcpy(c->sub_chunks[c->sub_count], sub2, WM_CHUNK_NAME_MAX);
        c->sub_count++;
    }
    if (sub3 && c->sub_count < 3) {
        safe_strcpy(c->sub_chunks[c->sub_count], sub3, WM_CHUNK_NAME_MAX);
        c->sub_count++;
    }
}

const char* wm_get_most_active(WorkingMemory* wm) {
    if (!wm || wm->chunk_count == 0) return NULL;
    int best = 0;
    for (int i = 1; i < wm->chunk_count; i++) {
        if (wm->chunks[i].activation > wm->chunks[best].activation) {
            best = i;
        }
    }
    return wm->chunks[best].name;
}

int wm_count(WorkingMemory* wm) {
    return wm ? wm->chunk_count : 0;
}

float wm_get_load(WorkingMemory* wm) {
    if (!wm) return 0.0f;
    return (float)wm->central_executive_load / 100.0f;
}

WorkingMemory* working_memory_module_state(void) {
    return &wm_state;
}

Module* working_memory_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "working_memory", &wm_state, working_memory_init, working_memory_run, working_memory_cleanup);
    }
    return &m;
}

int working_memory_handle_message(const Message* msg) {
    if (!msg) return -1;
    WorkingMemory* wm = working_memory_module_state();

    if (msg->type == MSG_NOTIFY && msg->size >= sizeof(float)) {
        float v;
        memcpy(&v, msg->data, sizeof(v));
        const char* from = "unknown";
        PortManager* pm = get_port_manager();
        if (pm && msg->from_port >= 0 && msg->from_port < MAX_PORTS &&
            pm->ports[msg->from_port].name[0] != '\0') {
            from = pm->ports[msg->from_port].name;
        }
        char chunk_name[WM_CHUNK_NAME_MAX];
        snprintf(chunk_name, sizeof(chunk_name), "sensor:%s", from);
        float activation = (v > 0.0f) ? v / (1.0f + v) : 0.1f;
        wm_add_chunk(wm, chunk_name, activation);
        event_bus_publish(event_bus_module_state(), EVENT_BUS_MEMORY_STORED,
                          "working_memory", chunk_name);
        return 0;
    }

    if (msg->type == MSG_REQUEST && msg->size > 0) {
        char chunk_name[WM_CHUNK_NAME_MAX];
        size_t n = msg->size < sizeof(chunk_name) - 1 ? msg->size : sizeof(chunk_name) - 1;
        memcpy(chunk_name, msg->data, n);
        chunk_name[n] = '\0';
        if (chunk_name[0] != '\0') {
            wm_add_chunk(wm, chunk_name, 0.7f);
            event_bus_publish(event_bus_module_state(), EVENT_BUS_MEMORY_STORED,
                              "working_memory", chunk_name);
            /* Acknowledge with the stored name, echoing the
             * request's correlation id (docs/PROTOCOLS.md). */
            int self_port = port_find(get_port_manager(), "working_memory");
            proto_respond(self_port, msg, chunk_name, strlen(chunk_name) + 1);
        }
        return 0;
    }

    return 0;   /* absorbed: unknown traffic is not a handler failure */
}
