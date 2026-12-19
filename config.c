#include "config.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static ConfigState config_state = {0};

static int config_padded(const char* field, size_t size, int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void config_init(void* state) {
    ConfigState* c = (ConfigState*)state;
    if (!c) return;
    /* No invented defaults, path, or auto-save: an
     * unconfigured config is empty until a producer sets,
     * loads, or reports entries. */
    memset(c, 0, sizeof(ConfigState));
}

void config_run(void* state) {
    /* Ticking loads and saves nothing. */
    (void)state;
}

void config_cleanup(void* state) {
    config_init(state);
}

int config_set(ConfigState* c, const char* key, const char* value) {
    if (!c || !key || !value || !key[0] ||
        strlen(key) >= CONFIG_KEY_MAX ||
        strlen(value) >= CONFIG_VALUE_MAX ||
        c->entry_count < 0 || c->entry_count > MAX_CONFIG_ENTRIES) {
        return -1; /* never truncates into a collision */
    }
    for (int i = 0; i < c->entry_count; i++) {
        if (strcmp(c->entries[i].key, key) == 0) {
            memset(c->entries[i].value, 0, CONFIG_VALUE_MAX);
            memcpy(c->entries[i].value, value, strlen(value) + 1);
            c->entries[i].modified = true;
            return 0;
        }
    }
    if (c->entry_count >= MAX_CONFIG_ENTRIES) return -1;
    ConfigEntry* e = &c->entries[c->entry_count++];
    memset(e, 0, sizeof(*e));
    memcpy(e->key, key, strlen(key) + 1);
    memcpy(e->value, value, strlen(value) + 1);
    e->modified = true; /* explicitly set, not yet saved */
    return 0;
}

const char* config_get(ConfigState* c, const char* key) {
    if (!c || !key) return NULL;
    for (int i = 0; i < c->entry_count; i++) {
        if (strcmp(c->entries[i].key, key) == 0) {
            return c->entries[i].value;
        }
    }
    return NULL;
}

/* Parse one "key=value" line (newline already stripped).
 * Returns 0 and fills key/value, or -1 if malformed or a
 * field would not fit whole. */
static int config_parse_line(const char* line, char* key, char* value) {
    const char* eq = strchr(line, '=');
    if (!eq || eq == line) return -1;
    size_t key_len = (size_t)(eq - line);
    size_t value_len = strlen(eq + 1);
    if (key_len >= CONFIG_KEY_MAX || value_len >= CONFIG_VALUE_MAX) {
        return -1;
    }
    memcpy(key, line, key_len);
    key[key_len] = '\0';
    memcpy(value, eq + 1, value_len + 1);
    return 0;
}

int config_load(ConfigState* c, const char* path) {
    if (!c || !path || !path[0] ||
        strlen(path) >= sizeof(c->config_path)) {
        return -1;
    }
    FILE* fp = fopen(path, "r");
    if (!fp) return -1;

    /* Validate every line before applying any of them, so a
     * malformed file changes nothing. */
    char line[CONFIG_KEY_MAX + CONFIG_VALUE_MAX + 2];
    char key[CONFIG_KEY_MAX], value[CONFIG_VALUE_MAX];
    int valid = 1;
    while (fgets(line, sizeof(line), fp)) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] != '\n' && !feof(fp)) {
            valid = 0; /* overlong line would truncate */
            break;
        }
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) continue;
        if (config_parse_line(line, key, value) != 0) {
            valid = 0;
            break;
        }
    }
    if (!valid || ferror(fp) || fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return -1;
    }
    while (fgets(line, sizeof(line), fp)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) continue;
        if (config_parse_line(line, key, value) != 0 ||
            config_set(c, key, value) != 0) {
            fclose(fp);
            return -1;
        }
        for (int i = 0; i < c->entry_count; i++) {
            if (strcmp(c->entries[i].key, key) == 0) {
                c->entries[i].modified = false; /* as loaded */
            }
        }
    }
    fclose(fp);
    c->last_load = time(NULL);
    memset(c->config_path, 0, sizeof(c->config_path));
    memcpy(c->config_path, path, strlen(path) + 1);
    return 0;
}

int config_save(ConfigState* c, const char* path) {
    if (!c) return -1;
    const char* save_path = path ? path : c->config_path;
    if (!save_path[0] || strlen(save_path) >= sizeof(c->config_path)) {
        return -1; /* no invented default path */
    }
    FILE* fp = fopen(save_path, "w");
    if (!fp) return -1;
    for (int i = 0; i < c->entry_count; i++) {
        if (fprintf(fp, "%s=%s\n", c->entries[i].key,
                    c->entries[i].value) < 0) {
            fclose(fp);
            return -1;
        }
    }
    if (fclose(fp) != 0) return -1;
    for (int i = 0; i < c->entry_count; i++) {
        c->entries[i].modified = false;
    }
    c->last_save = time(NULL);
    if (path) {
        memset(c->config_path, 0, sizeof(c->config_path));
        memcpy(c->config_path, path, strlen(path) + 1);
    }
    return 0;
}

int config_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ConfigReportMsg)) {
        return -1;
    }
    ConfigReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!config_padded(payload.key, sizeof(payload.key), 0) ||
        !config_padded(payload.value, sizeof(payload.value), 1) ||
        (payload.modified != 0 && payload.modified != 1) ||
        config_state.entry_count < 0 ||
        config_state.entry_count >= MAX_CONFIG_ENTRIES ||
        config_get(&config_state, payload.key) != NULL) {
        return -1;
    }
    ConfigEntry* e = &config_state.entries[config_state.entry_count++];
    memset(e, 0, sizeof(*e));
    memcpy(e->key, payload.key, sizeof(e->key));
    memcpy(e->value, payload.value, sizeof(e->value));
    e->modified = payload.modified != 0;
    return 0;
}

ConfigState* config_module_state(void) {
    return &config_state;
}

Module* config_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "config", &config_state, config_init, config_run, config_cleanup);
    }
    return &m;
}
