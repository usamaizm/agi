#include "memory.h"
#include "error.h"
#include "kernel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <ctype.h>
#include <errno.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <process.h>
#include <io.h>
#define memory_getpid _getpid
#else
#include <unistd.h>
#define memory_getpid getpid
#endif

static MemoryState memory_state;

static int contains_case_insensitive(const char* text, const char* query) {
    if (!text || !query || query[0] == '\0') return 0;
    size_t query_length = strlen(query);
    for (const char* p = text; *p; ++p) {
        size_t i = 0;
        while (i < query_length && p[i] &&
               tolower((unsigned char)p[i]) == tolower((unsigned char)query[i])) {
            ++i;
        }
        if (i == query_length) return 1;
    }
    return 0;
}

void memory_init(void* state) {
    MemoryState* mem = (MemoryState*)state;
    if (!mem) return;
    memset(mem, 0, sizeof(*mem));
    mem->consolidation_threshold = 100;
    mem->current_time = 0;
}

void memory_run(void* state) {
    MemoryState* mem = (MemoryState*)state;
    if (!mem || mem->consolidation_threshold <= 0) return;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    ++mem->current_time;
    if (mem->current_time % (uint32_t)mem->consolidation_threshold == 0) {
        memory_consolidate(mem);
    }
}

void memory_cleanup(void* state) {
    (void)state;
    printf("[Memory] Module cleaned up\n");
}

MemoryState* memory_module_state(void) {
    return &memory_state;
}

Module* memory_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "memory", &memory_state, memory_init, memory_run, memory_cleanup);
    }
    return &m;
}

static bool memory_store_impl(MemoryState* mem, const char* content, MemoryType type,
                              float importance, int64_t assertion_id) {
    if (!mem || !content || content[0] == '\0' ||
        strlen(content) >= MAX_MEMORY_SIZE ||
        (type != MEMORY_STM && type != MEMORY_LTM) || !isfinite(importance) ||
        mem->stm_count < 0 || mem->ltm_count < 0 ||
        mem->stm_count + mem->ltm_count > MAX_MEMORIES) {
        return false;
    }

    if (importance < 0.0f) importance = 0.0f;
    if (importance > 1.0f) importance = 1.0f;

    char normalized[MAX_MEMORY_SIZE];
    memcpy(normalized, content, strlen(content) + 1);

    for (int i = 0; i < MAX_MEMORIES; ++i) {
        MemoryItem* item = &mem->items[i];
        if (!item->active || strcmp(item->content, normalized) != 0) continue;

        if (item->type != type) {
            if (item->type == MEMORY_STM) --mem->stm_count;
            else --mem->ltm_count;
            if (type == MEMORY_STM) ++mem->stm_count;
            else ++mem->ltm_count;
        }
        item->type = type;
        item->importance = importance;
        item->timestamp = mem->current_time;
        item->wall_time = time(NULL);
        /* A re-store only changes the link when the caller passed a
         * real assertion id; a plain re-store preserves it. */
        if (assertion_id > 0) item->source_assertion_id = assertion_id;
        return true;
    }

    for (int i = 0; i < MAX_MEMORIES; ++i) {
        MemoryItem* item = &mem->items[i];
        if (item->active) continue;

        memcpy(item->content, normalized, sizeof(item->content));
        item->type = type;
        item->importance = importance;
        item->timestamp = mem->current_time;
        item->access_count = 0;
        item->active = true;
        item->wall_time = time(NULL);
        item->source_assertion_id = assertion_id;

        if (type == MEMORY_STM) ++mem->stm_count;
        else ++mem->ltm_count;
        return true;
    }
    return false;
}

bool memory_store(MemoryState* mem, const char* content, MemoryType type, float importance) {
    return memory_store_impl(mem, content, type, importance, -1);
}

bool memory_store_with_assertion(MemoryState* mem, const char* content,
                                MemoryType type, float importance,
                                int64_t assertion_id) {
    if (assertion_id <= 0) return false;
    return memory_store_impl(mem, content, type, importance, assertion_id);
}

MemoryItem* memory_retrieve(MemoryState* mem, const char* content) {
    if (!mem || !content || content[0] == '\0' ||
        mem->stm_count < 0 || mem->ltm_count < 0 ||
        mem->stm_count + mem->ltm_count > MAX_MEMORIES) return NULL;

    /* Prefer exact matches, then importance, durability, recency and use. */
    MemoryItem* best = NULL;
    int best_exact = -1;
    for (int i = 0; i < MAX_MEMORIES; ++i) {
        MemoryItem* item = &mem->items[i];
        if (!item->active || !contains_case_insensitive(item->content, content)) continue;

        int exact = strcmp(item->content, content) == 0;
        uint32_t age = mem->current_time >= item->timestamp
            ? mem->current_time - item->timestamp : UINT32_MAX;

        /* Lexicographic ranking makes exactness absolute: no amount of
         * importance, durability, recency, or popularity can outrank it. */
        int better = !best || exact > best_exact;
        if (!better && exact == best_exact) {
            if (item->importance > best->importance) better = 1;
            else if (item->importance == best->importance) {
                if (item->type == MEMORY_LTM && best->type != MEMORY_LTM) better = 1;
                else if (item->type == best->type) {
                    uint32_t best_age = mem->current_time >= best->timestamp
                        ? mem->current_time - best->timestamp : UINT32_MAX;
                    if (age < best_age) better = 1;
                    else if (age == best_age && item->access_count > best->access_count)
                        better = 1;
                }
            }
        }
        if (better) {
            best = item;
            best_exact = exact;
        }
    }

    if (best && best->access_count < INT_MAX) ++best->access_count;
    return best;
}

void memory_consolidate(MemoryState* mem) {
    if (!mem) return;
    for (int i = 0; i < MAX_MEMORIES; ++i) {
        MemoryItem* item = &mem->items[i];
        if (item->active && item->type == MEMORY_STM && item->importance > 0.7f) {
            item->type = MEMORY_LTM;
            if (mem->stm_count > 0) --mem->stm_count;
            ++mem->ltm_count;
        }
    }
}

void memory_forget(MemoryState* mem, int index) {
    if (!mem || index < 0 || index >= MAX_MEMORIES || !mem->items[index].active) return;
    if (mem->items[index].type == MEMORY_STM) {
        if (mem->stm_count > 0) --mem->stm_count;
    } else if (mem->ltm_count > 0) {
        --mem->ltm_count;
    }
    memset(&mem->items[index], 0, sizeof(MemoryItem));
}

int memory_forget_by_assertion(MemoryState* mem, int64_t assertion_id) {
    if (!mem || assertion_id <= 0) return 0;
    int forgotten = 0;
    for (int i = 0; i < MAX_MEMORIES; ++i) {
        if (mem->items[i].active &&
            mem->items[i].source_assertion_id == assertion_id) {
            memory_forget(mem, i);
            ++forgotten;
        }
    }
    return forgotten;
}

void memory_retraction_forget(int64_t assertion_id) {
    (void)memory_forget_by_assertion(&memory_state, assertion_id);
}

void memory_update_time(MemoryState* mem, uint32_t time_value) {
    if (mem) mem->current_time = time_value;
}


#define MEMORY_FILE "memory.dat"

/* Save beside the destination so replacement stays on one filesystem. */
static unsigned long memory_temp_counter;

static FILE* memory_open_temp(const char* path, char** temp_path) {
    size_t path_length = strlen(path);
    if (path_length > SIZE_MAX - 80) return NULL;

    size_t allocation = path_length + 80;
    char* candidate = (char*)malloc(allocation);
    if (!candidate) return NULL;

    for (unsigned int attempt = 0; attempt < 100; ++attempt) {
        unsigned long counter = ++memory_temp_counter;
        int written = snprintf(candidate, allocation, "%s.tmp.%ld.%lu",
                               path, (long)memory_getpid(), counter);
        if (written < 0 || (size_t)written >= allocation) break;

        FILE* file = fopen(candidate, "wbx");
        if (file) {
            *temp_path = candidate;
            return file;
        }
        if (errno != EEXIST) break;
    }

    free(candidate);
    return NULL;
}

static int memory_commit_temp(FILE* file, const char* temporary,
                              const char* destination, int write_ok) {
    int ok = write_ok;
    if (ok && fflush(file) != 0) ok = 0;
#ifdef _WIN32
    if (ok && _commit(_fileno(file)) != 0) ok = 0;
#else
    if (ok && fsync(fileno(file)) != 0) ok = 0;
#endif
    if (fclose(file) != 0) ok = 0;

    if (ok) {
#ifdef _WIN32
        if (!MoveFileExA(temporary, destination,
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            ok = 0;
        }
#else
        if (rename(temporary, destination) != 0) ok = 0;
#endif
    }

    if (!ok) (void)remove(temporary);
    return ok ? 0 : -1;
}

agi_status memory_save(const MemoryState* mem, const char* filepath) {
    if (!mem || mem->stm_count < 0 || mem->ltm_count < 0 ||
        mem->stm_count > MAX_MEMORIES || mem->ltm_count > MAX_MEMORIES ||
        mem->stm_count > MAX_MEMORIES - mem->ltm_count) return AGI_ERR_INVALID;
    const char* path = filepath ? filepath : MEMORY_FILE;
    if (path[0] == '\0') return AGI_ERR_INVALID;

    int active_count = 0;
    int stm_count = 0;
    int ltm_count = 0;
    for (int i = 0; i < MAX_MEMORIES; ++i) {
        const MemoryItem* item = &mem->items[i];
        if (!item->active) continue;
        if (item->type == MEMORY_STM) ++stm_count;
        else if (item->type == MEMORY_LTM) ++ltm_count;
        else return AGI_ERR_INVALID;
        if (!memchr(item->content, '\0', sizeof(item->content))) return AGI_ERR_INVALID;
        if (!isfinite(item->importance) || item->importance < 0.0f ||
            item->importance > 1.0f || item->timestamp > mem->current_time ||
            item->access_count < 0 || item->wall_time < 0 ||
            item->source_assertion_id < -1) return AGI_ERR_INVALID;
        ++active_count;
    }
    if (stm_count != mem->stm_count || ltm_count != mem->ltm_count) return AGI_ERR_INVALID;

    char* temporary = NULL;
    errno = 0;
    FILE* file = memory_open_temp(path, &temporary);
    if (!file) return errno == ENOMEM ? AGI_ERR_NOMEM : AGI_ERR_IO;

    int ok = fprintf(file, "AGI_MEMORY 2\n%u\n%d\n",
                     mem->current_time, active_count) >= 0;
    for (int i = 0; ok && i < MAX_MEMORIES; ++i) {
        const MemoryItem* item = &mem->items[i];
        if (!item->active) continue;
        size_t length = strlen(item->content);
        if (fprintf(file, "%d %.9g %u %d %zu %lld %lld\n", (int)item->type,
                    item->importance, item->timestamp, item->access_count,
                    length, (long long)item->wall_time,
                    (long long)item->source_assertion_id) < 0 ||
            fwrite(item->content, 1, length, file) != length ||
            fputc('\n', file) == EOF) ok = 0;
    }

    int result = memory_commit_temp(file, temporary, path, ok);
    free(temporary);
    return result == 0 ? AGI_OK : AGI_ERR_IO;
}

agi_status memory_load(MemoryState* mem, const char* filepath) {
    if (!mem) return AGI_ERR_INVALID;
    const char* path = filepath ? filepath : MEMORY_FILE;
    if (path[0] == '\0') return AGI_ERR_INVALID;
    FILE* file = fopen(path, "rb");
    if (!file) return errno == ENOENT ? AGI_ERR_NOT_FOUND : AGI_ERR_IO;

    MemoryState candidate = {0};
    candidate.consolidation_threshold = 100;

    char header[32];
    unsigned long long current_time = 0;
    int item_count = 0;
    int version = 0;
    int ok = fgets(header, sizeof(header), file) != NULL;
    if (ok) {
        if (strcmp(header, "AGI_MEMORY 1\n") == 0) version = 1;
        else if (strcmp(header, "AGI_MEMORY 2\n") == 0) version = 2;
        else ok = 0;
    }
    ok = ok && fscanf(file, "%llu", &current_time) == 1 &&
         fscanf(file, "%d", &item_count) == 1 &&
         current_time <= UINT32_MAX &&
         item_count >= 0 && item_count <= MAX_MEMORIES;

    int ch;
    if (ok) {
        while ((ch = fgetc(file)) != '\n' && ch != EOF) { }
        candidate.current_time = (uint32_t)current_time;
    }

    for (int i = 0; ok && i < item_count; ++i) {
        int type = -1;
        float importance = 0.0f;
        unsigned long long timestamp = 0;
        int access_count = 0;
        size_t length = 0;
        long long wall_time = 0;
        long long source_assertion_id = -1;

        if (version == 1) {
            if (fscanf(file, "%d %f %llu %d %zu", &type, &importance,
                       &timestamp, &access_count, &length) != 5 ||
                (ch = fgetc(file)) != '\n' ||
                (type != MEMORY_STM && type != MEMORY_LTM) ||
                !isfinite(importance) || importance < 0.0f || importance > 1.0f ||
                timestamp > UINT32_MAX || access_count < 0 ||
                length >= MAX_MEMORY_SIZE) {
                ok = 0;
                break;
            }
        } else if (fscanf(file, "%d %f %llu %d %zu %lld %lld",
                          &type, &importance, &timestamp, &access_count,
                          &length, &wall_time, &source_assertion_id) != 7 ||
                   (ch = fgetc(file)) != '\n' ||
                   (type != MEMORY_STM && type != MEMORY_LTM) ||
                   !isfinite(importance) || importance < 0.0f || importance > 1.0f ||
                   timestamp > UINT32_MAX || access_count < 0 ||
                   length >= MAX_MEMORY_SIZE || wall_time < 0 ||
                   source_assertion_id < -1) {
            ok = 0;
            break;
        }

        MemoryItem* item = &candidate.items[i];
        if (fread(item->content, 1, length, file) != length ||
            fgetc(file) != '\n') {
            ok = 0;
            break;
        }
        item->content[length] = '\0';
        item->type = (MemoryType)type;
        item->importance = importance;
        item->timestamp = (uint32_t)timestamp;
        item->access_count = access_count;
        item->wall_time = (time_t)wall_time;
        item->source_assertion_id = (int64_t)source_assertion_id;
        item->active = true;
        if (item->type == MEMORY_STM) ++candidate.stm_count;
        else ++candidate.ltm_count;
    }

    if (ok) {
        while ((ch = fgetc(file)) != EOF) {
            if (!isspace((unsigned char)ch)) {
                ok = 0;
                break;
            }
        }
    }
    if (fclose(file) != 0) ok = 0;
    if (!ok) return AGI_ERR_IO;

    *mem = candidate;
    return AGI_OK;
}

/* Shared text-payload contract (episodic_memory pattern): nonempty,
 * NUL-terminated, no interior NUL, bounded by the destination. */
static int memory_text_payload(const Message* msg, size_t max) {
    return msg && msg->size >= 2 && msg->size <= max &&
           msg->data[msg->size - 1] == '\0' &&
           memchr(msg->data, '\0', msg->size) == msg->data + msg->size - 1;
}

int memory_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        !memory_text_payload(msg, MAX_MEMORY_SIZE)) {
        return -1;
    }
    return memory_store(&memory_state, msg->data, MEMORY_STM, 0.5f)
               ? 0 : -1;
}
