#include "long_term_memory.h"
#include "memory_safety.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static resource** pool = NULL;
static int pool_count = 0;
static int pool_cap = 0;
static int next_id = 1;

void ltm_init(void) {
    FILE* f = fopen(LTM_FILE, "rb");
    if (!f) return;
    int file_next_id = 1;
    int count = 0;
    if (fread(&file_next_id, sizeof(file_next_id), 1, f) != 1 ||
        fread(&count, sizeof(count), 1, f) != 1 || count < 0) {
        fclose(f);
        return;
    }
    next_id = file_next_id;
    for (int i = 0; i < count; i++) {
        uint32_t id, type;
        float score;
        uint64_t created, modified;
        int ref_count, prop_count, link_count;
        if (fread(&id, sizeof(id), 1, f) != 1) break;
        if (fread(&type, sizeof(type), 1, f) != 1) break;
        if (fread(&score, sizeof(score), 1, f) != 1) break;
        if (fread(&created, sizeof(created), 1, f) != 1) break;
        if (fread(&modified, sizeof(modified), 1, f) != 1) break;
        if (fread(&ref_count, sizeof(ref_count), 1, f) != 1) break;
        if (fread(&prop_count, sizeof(prop_count), 1, f) != 1) break;
        if (fread(&link_count, sizeof(link_count), 1, f) != 1) break;
        resource* r = resource_alloc(type);
        if (!r) break;
        r->id = id;
        r->score = score;
        r->created = created;
        r->modified = modified;
        r->ref_count = ref_count;
        for (int p = 0; p < prop_count; p++) {
            int klen = 0, vlen = 0;
            if (fread(&klen, sizeof(klen), 1, f) != 1) break;
            char key_buf[65];
            if (klen > 64) klen = 64;
            if (fread(key_buf, 1, (size_t)klen, f) != (size_t)klen) break;
            key_buf[klen] = '\0';
            if (fread(&vlen, sizeof(vlen), 1, f) != 1) break;
            char* val = (char*)malloc((size_t)vlen + 1);
            if (!val) break;
            if (fread(val, 1, (size_t)vlen, f) != (size_t)vlen) { free(val); break; }
            val[vlen] = '\0';
            resource_set_prop(r, key_buf, val);
            free(val);
        }
        for (int l = 0; l < link_count; l++) {
            uint32_t tid, lt;
            float st;
            if (fread(&tid, sizeof(tid), 1, f) != 1) break;
            if (fread(&lt, sizeof(lt), 1, f) != 1) break;
            if (fread(&st, sizeof(st), 1, f) != 1) break;
            resource_add_link(r, tid, lt, st);
        }
        if (pool_count >= pool_cap) {
            int new_cap = pool_cap ? pool_cap * 2 : 64;
            resource** np = (resource**)realloc(pool, (size_t)new_cap * sizeof(resource*));
            if (!np) break;
            pool = np;
            pool_cap = new_cap;
        }
        pool[pool_count++] = r;
    }
    fclose(f);
}

void ltm_save(void) {
    FILE* f = fopen(LTM_FILE, "wb");
    if (!f) return;
    fwrite(&next_id, sizeof(next_id), 1, f);
    fwrite(&pool_count, sizeof(pool_count), 1, f);
    for (int i = 0; i < pool_count; i++) {
        resource* r = pool[i];
        if (!r) continue;
        fwrite(&r->id, sizeof(r->id), 1, f);
        fwrite(&r->type, sizeof(r->type), 1, f);
        fwrite(&r->score, sizeof(r->score), 1, f);
        fwrite(&r->created, sizeof(r->created), 1, f);
        fwrite(&r->modified, sizeof(r->modified), 1, f);
        fwrite(&r->ref_count, sizeof(r->ref_count), 1, f);
        fwrite(&r->prop_count, sizeof(r->prop_count), 1, f);
        fwrite(&r->link_count, sizeof(r->link_count), 1, f);
        for (int p = 0; p < r->prop_count; p++) {
            int klen = (int)strlen(r->props[p].key);
            int vlen = (int)strlen(r->props[p].value);
            fwrite(&klen, sizeof(klen), 1, f);
            fwrite(r->props[p].key, 1, (size_t)klen, f);
            fwrite(&vlen, sizeof(vlen), 1, f);
            fwrite(r->props[p].value, 1, (size_t)vlen, f);
        }
        for (int l = 0; l < r->link_count; l++) {
            fwrite(&r->links[l].target_id, sizeof(uint32_t), 1, f);
            fwrite(&r->links[l].link_type, sizeof(uint32_t), 1, f);
            fwrite(&r->links[l].strength, sizeof(float), 1, f);
        }
    }
    fclose(f);
}

void ltm_close(void) {
    ltm_save();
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
        r->id = (uint32_t)(next_id++);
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
                resource_free(pool[i]);
                pool[i] = r;
                return (int)r->id;
            }
        }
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
