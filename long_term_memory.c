#include "long_term_memory.h"
#include "memory_safety.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <limits.h>
#include <string.h>

static resource** pool = NULL;
static int pool_count = 0;
static int pool_cap = 0;
static int next_id = 1;

/* Bound allocations made from the legacy native-layout snapshot. */
#define LTM_MAX_RECORDS 100000
#define LTM_MAX_PROPERTIES 4096
#define LTM_MAX_LINKS 4096
#define LTM_MAX_VALUE_BYTES (1024 * 1024)

/* Read one resource record. Returns AGI_OK with *out owned by the
 * caller, or an error with nothing allocated. The fread sequence is
 * the ltm.dat record layout ltm_save writes. */
static agi_status ltm_read_resource(FILE* f, resource** out) {
    uint32_t id, type;
    float score;
    uint64_t created, modified;
    int ref_count, prop_count, link_count;
    if (fread(&id, sizeof(id), 1, f) != 1) return AGI_ERR_IO;
    if (fread(&type, sizeof(type), 1, f) != 1) return AGI_ERR_IO;
    if (fread(&score, sizeof(score), 1, f) != 1) return AGI_ERR_IO;
    if (fread(&created, sizeof(created), 1, f) != 1) return AGI_ERR_IO;
    if (fread(&modified, sizeof(modified), 1, f) != 1) return AGI_ERR_IO;
    if (fread(&ref_count, sizeof(ref_count), 1, f) != 1) return AGI_ERR_IO;
    if (fread(&prop_count, sizeof(prop_count), 1, f) != 1) return AGI_ERR_IO;
    if (fread(&link_count, sizeof(link_count), 1, f) != 1) return AGI_ERR_IO;
    if (id == 0 || type < RESOURCE_TYPE_WORD || type > RESOURCE_TYPE_REFLEX ||
        !isfinite(score) || score < 0.0f || score > 1.0f ||
        ref_count < 0 || prop_count < 0 || prop_count > LTM_MAX_PROPERTIES ||
        link_count < 0 || link_count > LTM_MAX_LINKS) return AGI_ERR_IO;
    resource* r = resource_alloc(type);
    if (!r) return AGI_ERR_NOMEM;
    size_t total_value_bytes = 0;
    if (!r->props || !r->links) {
        resource_free(r);
        return AGI_ERR_NOMEM;
    }
    r->id = id;
    r->score = score;
    r->created = created;
    r->modified = modified;
    r->ref_count = ref_count;
    for (int p = 0; p < prop_count; p++) {
        int klen = 0, vlen = 0;
        if (fread(&klen, sizeof(klen), 1, f) != 1) {
            resource_free(r);
            return AGI_ERR_IO;
        }
        char key_buf[65];
        if (klen <= 0 || klen >= 64) {
            resource_free(r);
            return AGI_ERR_IO;
        }
        if (fread(key_buf, 1, (size_t)klen, f) != (size_t)klen) {
            resource_free(r);
            return AGI_ERR_IO;
        }
        key_buf[klen] = '\0';
        if (fread(&vlen, sizeof(vlen), 1, f) != 1) {
            resource_free(r);
            return AGI_ERR_IO;
        }
        if (vlen < 0 || vlen > LTM_MAX_VALUE_BYTES ||
            (size_t)vlen > (4u * 1024u * 1024u) - total_value_bytes) {
            resource_free(r);
            return AGI_ERR_IO;
        }
        total_value_bytes += (size_t)vlen;
        char* val = (char*)malloc((size_t)vlen + 1);
        if (!val) {
            resource_free(r);
            return AGI_ERR_NOMEM;
        }
        if (fread(val, 1, (size_t)vlen, f) != (size_t)vlen) {
            free(val);
            resource_free(r);
            return AGI_ERR_IO;
        }
        val[vlen] = '\0';
        int prop_rc = resource_set_prop(r, key_buf, val);
        free(val);
        if (prop_rc != 0) {
            resource_free(r);
            return AGI_ERR_NOMEM;
        }
    }
    for (int l = 0; l < link_count; l++) {
        uint32_t tid, lt;
        float st;
        if (fread(&tid, sizeof(tid), 1, f) != 1 ||
            fread(&lt, sizeof(lt), 1, f) != 1 ||
            fread(&st, sizeof(st), 1, f) != 1) {
            resource_free(r);
            return AGI_ERR_IO;
        }
        if (tid == 0 || !isfinite(st) || st < 0.0f || st > 1.0f ||
            resource_add_link(r, tid, lt, st) != 0) {
            resource_free(r);
            return AGI_ERR_IO;
        }
    }
    *out = r;
    return AGI_OK;
}

/* Read a whole ltm.dat into a fresh pool. Strict: the first bad
 * record fails the whole load and frees what was read, so a failed
 * load never leaves a partial pool behind. The caller adopts the pool
 * only on success. */
static agi_status ltm_read_pool(FILE* f, resource*** pool_out, int* count_out,
                                int* cap_out, int* next_id_out) {
    int file_next_id = 1;
    int count = 0;
    if (fread(&file_next_id, sizeof(file_next_id), 1, f) != 1 ||
        fread(&count, sizeof(count), 1, f) != 1 ||
        file_next_id < 1 || count < 0 || count > LTM_MAX_RECORDS) {
        return AGI_ERR_IO;
    }
    resource** temp_pool = NULL;
    int temp_count = 0;
    int temp_cap = 0;
    agi_status status = AGI_OK;
    for (int i = 0; i < count; ++i) {
        resource* r = NULL;
        status = ltm_read_resource(f, &r);
        if (status != AGI_OK) break;
        if (temp_count >= temp_cap) {
            int new_cap = temp_cap ? temp_cap * 2 : 64;
            resource** np = (resource**)realloc(temp_pool, (size_t)new_cap * sizeof(resource*));
            if (!np) {
                resource_free(r);
                status = AGI_ERR_NOMEM;
                break;
            }
            temp_pool = np;
            temp_cap = new_cap;
        }
        for (int j = 0; j < temp_count; ++j) {
            if (temp_pool[j]->id == r->id) {
                resource_free(r);
                status = AGI_ERR_IO;
                break;
            }
        }
        if (status != AGI_OK) break;
        if (r->id >= (uint32_t)file_next_id) {
            resource_free(r);
            status = AGI_ERR_IO;
            break;
        }
        temp_pool[temp_count++] = r;
    }
    if (status != AGI_OK) {
        for (int i = 0; i < temp_count; ++i) resource_free(temp_pool[i]);
        free(temp_pool);
        return status;
    }
    *pool_out = temp_pool;
    *count_out = temp_count;
    *cap_out = temp_cap;
    *next_id_out = file_next_id;
    return AGI_OK;
}

/* Shared by ltm_init and ltm_reload: read ltm.dat and adopt the pool
 * on success. A missing file is not an error (first run, or a deleted
 * store): the live pool is kept. A failed read keeps the live pool. */
static agi_status ltm_load_from_disk(void) {
    FILE* f = fopen(LTM_FILE, "rb");
    if (!f) return AGI_OK;
    resource** new_pool = NULL;
    int new_count = 0;
    int new_cap = 0;
    int new_next_id = 1;
    agi_status status = ltm_read_pool(f, &new_pool, &new_count, &new_cap,
                                      &new_next_id);
    fclose(f);
    if (status != AGI_OK) return status;
    for (int i = 0; i < pool_count; ++i) resource_free(pool[i]);
    free(pool);
    pool = new_pool;
    pool_count = new_count;
    pool_cap = new_cap;
    next_id = new_next_id;
    return AGI_OK;
}

agi_status ltm_init(void) {
    return ltm_load_from_disk();
}

agi_status ltm_reload(void) {
    return ltm_load_from_disk();
}

agi_status ltm_save(void) {
    FILE* f = fopen(LTM_FILE, "wb");
    if (!f) return AGI_ERR_IO;
    int ok = fwrite(&next_id, sizeof(next_id), 1, f) == 1 &&
             fwrite(&pool_count, sizeof(pool_count), 1, f) == 1;
    for (int i = 0; ok && i < pool_count; i++) {
        resource* r = pool[i];
        if (!r) continue;
        ok = fwrite(&r->id, sizeof(r->id), 1, f) == 1 &&
             fwrite(&r->type, sizeof(r->type), 1, f) == 1 &&
             fwrite(&r->score, sizeof(r->score), 1, f) == 1 &&
             fwrite(&r->created, sizeof(r->created), 1, f) == 1 &&
             fwrite(&r->modified, sizeof(r->modified), 1, f) == 1 &&
             fwrite(&r->ref_count, sizeof(r->ref_count), 1, f) == 1 &&
             fwrite(&r->prop_count, sizeof(r->prop_count), 1, f) == 1 &&
             fwrite(&r->link_count, sizeof(r->link_count), 1, f) == 1;
        for (int p = 0; ok && p < r->prop_count; p++) {
            int klen = (int)strlen(r->props[p].key);
            int vlen = (int)strlen(r->props[p].value);
            ok = fwrite(&klen, sizeof(klen), 1, f) == 1 &&
                 fwrite(r->props[p].key, 1, (size_t)klen, f) == (size_t)klen &&
                 fwrite(&vlen, sizeof(vlen), 1, f) == 1 &&
                 fwrite(r->props[p].value, 1, (size_t)vlen, f) == (size_t)vlen;
        }
        for (int l = 0; ok && l < r->link_count; l++) {
            ok = fwrite(&r->links[l].target_id, sizeof(uint32_t), 1, f) == 1 &&
                 fwrite(&r->links[l].link_type, sizeof(uint32_t), 1, f) == 1 &&
                 fwrite(&r->links[l].strength, sizeof(float), 1, f) == 1;
        }
    }
    if (fclose(f) != 0) ok = 0;
    return ok ? AGI_OK : AGI_ERR_IO;
}

void ltm_close(void) {
    AGI_REPORT(ltm_save(), "ltm_close: saving long-term memory");
    for (int i = 0; i < pool_count; i++) {
        resource_free(pool[i]);
    }
    free(pool);
    pool = NULL;
    pool_count = 0;
    pool_cap = 0;
}

int ltm_store(resource* r) {
    if (!r) return -1;
    if (r->id == 0) {
        /* next_id is signed and persisted as an int. Refuse the last
         * unrepresentable successor instead of overflowing it. */
        if (next_id < 1 || next_id >= INT_MAX) return -1;
        r->id = (uint32_t)next_id++;
        if (pool_count >= pool_cap) {
            int new_cap = pool_cap ? pool_cap * 2 : 64;
            resource** np = (resource**)realloc(pool, (size_t)new_cap * sizeof(resource*));
            if (!np) return -1;
            pool = np;
            pool_cap = new_cap;
        }
        pool[pool_count++] = r;
    } else {
        for (int i = 0; i < pool_count; i++) {
            if (pool[i] && pool[i]->id == r->id) {
                /* Re-storing the object already owned by the pool is
                 * an idempotent no-op, not a free-and-reinsert. */
                if (pool[i] == r) return (int)r->id;
                resource_free(pool[i]);
                pool[i] = r;
                return (int)r->id;
            }
        }
        if (r->id >= (uint32_t)INT_MAX) return -1;
        if (r->id >= (uint32_t)next_id) next_id = (int)r->id + 1;
        if (pool_count >= pool_cap) {
            int new_cap = pool_cap ? pool_cap * 2 : 64;
            resource** np = (resource**)realloc(pool, (size_t)new_cap * sizeof(resource*));
            if (!np) return -1;
            pool = np;
            pool_cap = new_cap;
        }
        pool[pool_count++] = r;
    }
    return (int)r->id;
}

resource* ltm_load(uint32_t id) {
    for (int i = 0; i < pool_count; i++) {
        if (pool[i] && pool[i]->id == id)
            return pool[i];
    }
    return NULL;
}

int ltm_delete(uint32_t id) {
    for (int i = 0; i < pool_count; i++) {
        if (pool[i] && pool[i]->id == id) {
            resource_free(pool[i]);
            pool[i] = pool[--pool_count];
            return 1;
        }
    }
    return 0;
}

int ltm_count(void) {
    return pool_count;
}

int ltm_next_id(void) {
    return next_id;
}

int ltm_all_of_type(uint32_t type, resource*** out, int max) {
    if (!out || max < 1) return 0;
    int count = 0;
    for (int i = 0; i < pool_count && count < max; i++) {
        if (pool[i] && pool[i]->type == type)
            (*out)[count++] = pool[i];
    }
    return count;
}

int ltm_query(const char* key, const char* value, resource*** out, int max) {
    if (!key || !value || !out || max < 1) return 0;
    int count = 0;
    for (int i = 0; i < pool_count && count < max; i++) {
        if (!pool[i]) continue;
        const char* pv = resource_get_prop(pool[i], key);
        if (pv && strcmp(pv, value) == 0)
            (*out)[count++] = pool[i];
    }
    return count;
}
