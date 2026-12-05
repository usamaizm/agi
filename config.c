#include "config.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static ConfigState config_state = {0};
static Module config_mod;

void config_init(void* state) {
    ConfigState* c = (ConfigState*)state;
    c->entry_count = 0;
    c->last_load = 0;
    c->last_save = 0;
    c->auto_save = true;
    snprintf(c->config_path, 127, "agi.conf");

    config_set(c, "version", "0.2.0");
    config_set(c, "tick_ms", "10");
    config_set(c, "log_level", "info");
    config_set(c, "auto_save", "true");

    printf("[Config] Module initialized\n");
}

void config_run(void* state) {
    ConfigState* c = (ConfigState*)state;
    if (!c) return;

    if (c->auto_save && c->entry_count > 0) {
    }
}

void config_cleanup(void* state) {
    ConfigState* c = (ConfigState*)state;
    if (c) {
        printf("[Config] Entries: %d\n", c->entry_count);
    }
}

int config_set(ConfigState* c, const char* key, const char* value) {
    if (!c || !key || !value) return -1;

    for (int i = 0; i < c->entry_count; i++) {
        if (strcmp(c->entries[i].key, key) == 0) {
            strncpy(c->entries[i].value, value, CONFIG_VALUE_MAX - 1);
            c->entries[i].value[CONFIG_VALUE_MAX - 1] = '\0';
            c->entries[i].modified = true;
            return 0;
        }
    }

    if (c->entry_count >= MAX_CONFIG_ENTRIES) return -1;

    ConfigEntry* e = &c->entries[c->entry_count++];
    strncpy(e->key, key, CONFIG_KEY_MAX - 1);
    e->key[CONFIG_KEY_MAX - 1] = '\0';
    strncpy(e->value, value, CONFIG_VALUE_MAX - 1);
    e->value[CONFIG_VALUE_MAX - 1] = '\0';
    e->modified = false;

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

int config_load(ConfigState* c, const char* path) {
    if (!c || !path) return -1;

    FILE* fp = fopen(path, "r");
    if (!fp) return -1;

    char line[128];
    while (fgets(line, sizeof(line), fp)) {
        char key[CONFIG_KEY_MAX], value[CONFIG_VALUE_MAX];
        if (sscanf(line, "%31[^=]=%63s", key, value) == 2) {
            config_set(c, key, value);
        }
    }

    fclose(fp);
    c->last_load = time(NULL);
    snprintf(c->config_path, 127, "%s", path);

    return 0;
}

int config_save(ConfigState* c, const char* path) {
    if (!c) return -1;

    const char* save_path = path ? path : c->config_path;
    FILE* fp = fopen(save_path, "w");
    if (!fp) return -1;

    for (int i = 0; i < c->entry_count; i++) {
        fprintf(fp, "%s=%s\n", c->entries[i].key, c->entries[i].value);
    }

    fclose(fp);
    c->last_save = time(NULL);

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