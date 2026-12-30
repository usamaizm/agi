#include "persistence.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#else
#include <io.h>
#endif

/* Durable atomic save: serialize to "<path>.tmp" in the same
 * directory, check every write, fflush + fsync the file, then
 * rename over the destination and fsync the parent directory
 * (POSIX) so the rename itself survives a crash. A failed save
 * removes the temp file and leaves the previous destination
 * byte-for-byte untouched; the old in-place fopen("w") truncated
 * the only copy before a single byte was known good. */
typedef int (*PersistWriter)(FILE* f, const void* state);

static int sync_parent_dir(const char* path) {
#ifdef _WIN32
    (void)path;
    return 0; /* no directory-fsync equivalent; rename is the commit */
#else
    char dir[512];
    size_t len = strlen(path);
    if (len == 0 || len >= sizeof(dir)) return -1;
    memcpy(dir, path, len + 1);
    char* slash = strrchr(dir, '/');
    if (!slash) safe_strcpy(dir, ".", sizeof(dir));
    else if (slash == dir) slash[1] = '\0';
    else *slash = '\0';
    int fd = open(dir, O_RDONLY);
    if (fd < 0) return -1;
    int rc = fsync(fd) == 0 ? 0 : -1;
    if (close(fd) != 0) rc = -1;
    return rc;
#endif
}

static int durable_save(const char* path, PersistWriter write, const void* state) {
    if (!path || !path[0] || !write || !state) return -1;
    size_t len = strlen(path);
    char* tmp = malloc(len + 5);
    if (!tmp) return -1;
    memcpy(tmp, path, len);
    memcpy(tmp + len, ".tmp", 5);
    int rc = -1;
    FILE* f = fopen(tmp, "w");
    if (f) {
        int ok = write(f, state) == 0 && !ferror(f);
        if (ok && fflush(f) != 0) ok = 0;
#ifdef _WIN32
        if (ok && _commit(_fileno(f)) != 0) ok = 0;
#else
        if (ok && fsync(fileno(f)) != 0) ok = 0;
#endif
        if (fclose(f) != 0) ok = 0;
        if (ok && rename(tmp, path) == 0 && sync_parent_dir(path) == 0) rc = 0;
        if (rc != 0) remove(tmp);
    }
    free(tmp);
    return rc;
}

#define WM_FILE "wm.dat"
#define EPISODIC_FILE "episodes.dat"
#define COUNTER_FACTUAL_FILE "counterfactuals.dat"

static int wm_write(FILE* f, const void* state) {
    const WorkingMemory* wm = state;

    fprintf(f, "%d\n", wm->chunk_count);
    for (int i = 0; i < wm->chunk_count; i++) {
        fprintf(f, "%s|%f|%f|%ld|%d|%d|%d\n",
                wm->chunks[i].name,
                wm->chunks[i].activation,
                wm->chunks[i].decay_rate,
                (long)wm->chunks[i].last_accessed,
                wm->chunks[i].access_count,
                (int)wm->chunks[i].rehearsal,
                wm->chunks[i].sub_count);
        for (int j = 0; j < wm->chunks[i].sub_count && j < 3; j++) {
            fprintf(f, "sub:%s\n", wm->chunks[i].sub_chunks[j]);
        }
    }

    fprintf(f, "phono:%d\n", wm->phono_count);
    for (int i = 0; i < wm->phono_count; i++) {
        fprintf(f, "%s\n", wm->phonological_loop[i]);
    }

    fprintf(f, "visuo:%d\n", wm->visuo_count);
    for (int i = 0; i < wm->visuo_count; i++) {
        fprintf(f, "%s\n", wm->visuospatial[i]);
    }

    fprintf(f, "epbuf:%d\n", wm->ep_buf_count);
    for (int i = 0; i < wm->ep_buf_count; i++) {
        fprintf(f, "%s\n", wm->episodic_buffer[i]);
    }

    fprintf(f, "meta:%d|%f|%f\n", wm->central_executive_load, wm->avg_activation, wm->decay_global);
    return ferror(f) ? -1 : 0;
}

int wm_save(const WorkingMemory* wm, const char* filepath) {
    if (!wm || wm->chunk_count < 0 || wm->chunk_count > WM_MAX_CHUNKS ||
        wm->phono_count < 0 || wm->phono_count > WM_PHONO_LOOP_SIZE ||
        wm->visuo_count < 0 || wm->visuo_count > WM_VISUO_SIZE ||
        wm->ep_buf_count < 0 || wm->ep_buf_count > WM_EP_BUF_SIZE) return -1;
    return durable_save(filepath ? filepath : WM_FILE, wm_write, wm);
}

int wm_load(WorkingMemory* wm, const char* filepath) {
    if (!wm) return -1;
    const char* path = filepath ? filepath : WM_FILE;
    FILE* f = fopen(path, "r");
    if (!f) return -1;

    working_memory_init(wm);

    char line[128];
    if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
    int count = atoi(line);
    if (count > WM_MAX_CHUNKS) count = WM_MAX_CHUNKS;

    for (int i = 0; i < count; i++) {
        WMChunk* c = &wm->chunks[i];
        if (!fgets(line, sizeof(line), f)) break;
        char* tok = strtok(line, "|\n");
        if (tok) safe_strcpy(c->name, tok, sizeof(c->name));
        tok = strtok(NULL, "|\n");
        if (tok) c->activation = (float)atof(tok);
        tok = strtok(NULL, "|\n");
        if (tok) c->decay_rate = (float)atof(tok);
        tok = strtok(NULL, "|\n");
        if (tok) c->last_accessed = atol(tok);
        tok = strtok(NULL, "|\n");
        if (tok) c->access_count = atoi(tok);
        tok = strtok(NULL, "|\n");
        if (tok) c->rehearsal = (WMRehearsalType)atoi(tok);
        tok = strtok(NULL, "|\n");
        if (tok) c->sub_count = atoi(tok);
        if (c->sub_count > 3) c->sub_count = 3;

        for (int j = 0; j < c->sub_count; j++) {
            if (!fgets(line, sizeof(line), f)) break;
            if (strncmp(line, "sub:", 4) == 0) {
                safe_strcpy(c->sub_chunks[j], line + 4, sizeof(c->sub_chunks[j]));
                size_t sl = strlen(c->sub_chunks[j]);
                if (sl > 0 && c->sub_chunks[j][sl-1] == '\n') c->sub_chunks[j][sl-1] = '\0';
            }
        }
        wm->chunk_count = i + 1;
    }

    if (fgets(line, sizeof(line), f) && sscanf(line, "phono:%d", &wm->phono_count) == 1) {
        for (int i = 0; i < wm->phono_count && i < WM_PHONO_LOOP_SIZE; i++) {
            if (fgets(line, sizeof(line), f)) {
                line[strcspn(line, "\n")] = '\0';
                safe_strcpy(wm->phonological_loop[i], line, sizeof(wm->phonological_loop[i]));
            }
        }
    }

    if (fgets(line, sizeof(line), f) && sscanf(line, "visuo:%d", &wm->visuo_count) == 1) {
        for (int i = 0; i < wm->visuo_count && i < WM_VISUO_SIZE; i++) {
            if (fgets(line, sizeof(line), f)) {
                line[strcspn(line, "\n")] = '\0';
                safe_strcpy(wm->visuospatial[i], line, sizeof(wm->visuospatial[i]));
            }
        }
    }

    if (fgets(line, sizeof(line), f) && sscanf(line, "epbuf:%d", &wm->ep_buf_count) == 1) {
        for (int i = 0; i < wm->ep_buf_count && i < WM_EP_BUF_SIZE; i++) {
            if (fgets(line, sizeof(line), f)) {
                line[strcspn(line, "\n")] = '\0';
                safe_strcpy(wm->episodic_buffer[i], line, sizeof(wm->episodic_buffer[i]));
            }
        }
    }

    if (fgets(line, sizeof(line), f)) {
        sscanf(line, "meta:%d|%f|%f", &wm->central_executive_load, &wm->avg_activation, &wm->decay_global);
    }

    fclose(f);
    return 0;
}

static int episodic_write(FILE* f, const void* state) {
    const EpisodicMemoryState* em = state;

    fprintf(f, "%d\n", em->episode_count);
    for (int i = 0; i < em->episode_count; i++) {
        fprintf(f, "%d|%s|%s|%f|%ld|%d|%ld\n",
                em->episodes[i].id,
                em->episodes[i].source,
                em->episodes[i].event,
                em->episodes[i].significance,
                (long)em->episodes[i].timestamp,
                em->episodes[i].recall_count,
                (long)em->episodes[i].last_recalled);
    }

    fprintf(f, "meta:%d|%d|%d\n", em->next_id, em->total_recalls, em->consolidated_count);
    return ferror(f) ? -1 : 0;
}

int episodic_save(const EpisodicMemoryState* em, const char* filepath) {
    if (!em || em->episode_count < 0 ||
        em->episode_count > EPISODIC_MEMORY_MAX_EPISODES) return -1;
    return durable_save(filepath ? filepath : EPISODIC_FILE, episodic_write, em);
}

int episodic_load(EpisodicMemoryState* em, const char* filepath) {
    if (!em) return -1;
    const char* path = filepath ? filepath : EPISODIC_FILE;
    FILE* f = fopen(path, "r");
    if (!f) return -1;

    episodic_memory_init(em);

    char line[256];
    if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
    int count = atoi(line);
    if (count > EPISODIC_MEMORY_MAX_EPISODES) count = EPISODIC_MEMORY_MAX_EPISODES;

    for (int i = 0; i < count; i++) {
        if (!fgets(line, sizeof(line), f)) break;
        EpisodicMemoryEntry* e = &em->episodes[i];
        char* tok = strtok(line, "|\n");
        if (tok) e->id = atoi(tok);
        tok = strtok(NULL, "|\n");
        if (tok) safe_strcpy(e->source, tok, sizeof(e->source));
        tok = strtok(NULL, "|\n");
        if (tok) safe_strcpy(e->event, tok, sizeof(e->event));
        tok = strtok(NULL, "|\n");
        if (tok) e->significance = (float)atof(tok);
        tok = strtok(NULL, "|\n");
        if (tok) e->timestamp = atol(tok);
        tok = strtok(NULL, "|\n");
        if (tok) e->recall_count = atoi(tok);
        tok = strtok(NULL, "|\n");
        if (tok) e->last_recalled = atol(tok);
        e->base_significance = e->significance;
        em->episode_count = i + 1;
    }

    if (fgets(line, sizeof(line), f)) {
        sscanf(line, "meta:%d|%d|%d", &em->next_id, &em->total_recalls, &em->consolidated_count);
    }

    fclose(f);
    return 0;
}

static int counter_factual_write(FILE* f, const void* state) {
    const CounterFactualState* cs = state;

    fprintf(f, "%d\n", cs->scenario_count);
    for (int i = 0; i < cs->scenario_count; i++) {
        fprintf(f, "%s|%s|%s|%f|%f|%ld|%d\n",
                cs->scenarios[i].antecedent,
                cs->scenarios[i].actual,
                cs->scenarios[i].imagined,
                cs->scenarios[i].confidence,
                cs->scenarios[i].utility,
                (long)cs->scenarios[i].generated,
                cs->scenarios[i].times_used);
    }

    fprintf(f, "meta:%d|%d|%f|%f\n", cs->total_generated, cs->useful_count,
           cs->imagination_depth, cs->learning_rate);
    return ferror(f) ? -1 : 0;
}

int counter_factual_save(const CounterFactualState* cs, const char* filepath) {
    if (!cs || cs->scenario_count < 0 ||
        cs->scenario_count > COUNTER_FACTUAL_MAX_SCENARIOS) return -1;
    return durable_save(filepath ? filepath : COUNTER_FACTUAL_FILE,
                        counter_factual_write, cs);
}

int counter_factual_load(CounterFactualState* cs, const char* filepath) {
    if (!cs) return -1;
    const char* path = filepath ? filepath : COUNTER_FACTUAL_FILE;
    FILE* f = fopen(path, "r");
    if (!f) return -1;

    counter_factual_init(cs);

    char line[256];
    if (!fgets(line, sizeof(line), f)) { fclose(f); return -1; }
    int count = atoi(line);
    if (count > COUNTER_FACTUAL_MAX_SCENARIOS) count = COUNTER_FACTUAL_MAX_SCENARIOS;

    for (int i = 0; i < count; i++) {
        if (!fgets(line, sizeof(line), f)) break;
        CounterFactual* cf = &cs->scenarios[i];
        char* tok = strtok(line, "|\n");
        if (tok) safe_strcpy(cf->antecedent, tok, sizeof(cf->antecedent));
        tok = strtok(NULL, "|\n");
        if (tok) safe_strcpy(cf->actual, tok, sizeof(cf->actual));
        tok = strtok(NULL, "|\n");
        if (tok) safe_strcpy(cf->imagined, tok, sizeof(cf->imagined));
        tok = strtok(NULL, "|\n");
        if (tok) cf->confidence = (float)atof(tok);
        tok = strtok(NULL, "|\n");
        if (tok) cf->utility = (float)atof(tok);
        tok = strtok(NULL, "|\n");
        if (tok) cf->generated = atol(tok);
        tok = strtok(NULL, "|\n");
        if (tok) cf->times_used = atoi(tok);
        cs->scenario_count = i + 1;
    }

    if (fgets(line, sizeof(line), f)) {
        sscanf(line, "meta:%d|%d|%f|%f", &cs->total_generated, &cs->useful_count,
               &cs->imagination_depth, &cs->learning_rate);
    }

    fclose(f);
    return 0;
}
