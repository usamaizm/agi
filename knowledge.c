#include "knowledge.h"
#include "language.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define KNOWLEDGE_FILE "knowledge.dat"
#define SPACED_REPETITION_BASE 2.0f
#define INFERENCE_THRESHOLD 0.7f

int knowledge_save(KnowledgeState* k) {
    if (!k || k->fact_count < 0 || k->fact_count > MAX_FACTS) return -1;
    FILE* f = fopen(KNOWLEDGE_FILE, "w");
    if (!f) return -1;

    int ok = fprintf(f, "%d\n", k->fact_count) >= 0;
    for (int i = 0; ok && i < k->fact_count; ++i) {
        if (fprintf(f, "%s\n", k->facts[i]) < 0) ok = 0;
    }
    if (fclose(f) != 0) ok = 0;
    return ok ? 0 : -1;
}

int knowledge_load(KnowledgeState* k) {
    if (!k) return -1;
    FILE* f = fopen(KNOWLEDGE_FILE, "r");
    if (!f) return -1;

    int declared_count = 0;
    if (fscanf(f, "%d", &declared_count) != 1 ||
        declared_count < 0 || declared_count > MAX_FACTS) {
        k->fact_count = 0;
        fclose(f);
        return -1;
    }

    int ch;
    while ((ch = fgetc(f)) != '\n' && ch != EOF) { }
    k->fact_count = 0;
    int result = 0;
    for (int i = 0; i < declared_count; ++i) {
        if (!fgets(k->facts[i], MAX_FACT_LEN, f)) {
            result = -1;
            break;
        }
        size_t length = strlen(k->facts[i]);
        if (length > 0 && k->facts[i][length - 1] == '\n') {
            k->facts[i][length - 1] = '\0';
        } else if (!feof(f)) {
            while ((ch = fgetc(f)) != '\n' && ch != EOF) { }
            result = -1;
            break;
        }
        ++k->fact_count;
    }
    if (k->fact_count != declared_count) result = -1;
    fclose(f);
    return result;
}

void knowledge_learn_pattern(KnowledgeState* k, const char* text) {
    if (!k || !text || k->pattern_count >= MAX_PATTERNS) return;
    
    char word[32] = {0};
    int wlen = 0;
    for (int i = 0; text[i] && wlen < 31; i++) {
        if (text[i] >= 'a' && text[i] <= 'z') {
            word[wlen++] = text[i];
        } else if (text[i] >= 'A' && text[i] <= 'Z') {
            word[wlen++] = text[i] + 32;
        }
    }
    if (wlen < 2) return;
    
    for (int i = 0; i < k->pattern_count; i++) {
        if (strcmp(k->patterns[i].pattern, word) == 0) {
            k->patterns[i].count++;
            k->patterns[i].last_match = time(NULL);
            return;
        }
    }
    
    safe_strcpy(k->patterns[k->pattern_count].pattern, word, sizeof(k->patterns[k->pattern_count].pattern));
    k->patterns[k->pattern_count].count = 1;
    k->patterns[k->pattern_count].last_match = time(NULL);
    k->pattern_count++;
}

void knowledge_associate(KnowledgeState* k, const char* from, const char* to) {
    if (!k || !from || !to) return;
    
    for (int i = 0; i < k->association_count; i++) {
        if (strcmp(k->associations[i].from, from) == 0 &&
            strcmp(k->associations[i].to, to) == 0) {
            k->associations[i].strength = 1.0f;
            k->associations[i].usage_count++;
            return;
        }
    }
    
    if (k->association_count >= MAX_ASSOCIATIONS) return;
    
    safe_strcpy(k->associations[k->association_count].from, from, sizeof(k->associations[k->association_count].from));
    safe_strcpy(k->associations[k->association_count].to, to, sizeof(k->associations[k->association_count].to));
    k->associations[k->association_count].strength = 1.0f;
    k->associations[k->association_count].usage_count = 1;
    k->association_count++;
}

const char* knowledge_recall_associated(KnowledgeState* k, const char* key) {
    if (!k || !key) return NULL;
    
    static char result[64] = {0};
    float best_strength = 0.0f;
    result[0] = '\0';
    
    for (int i = 0; i < k->association_count; i++) {
        if (strstr(k->associations[i].from, key) || strcmp(k->associations[i].from, key) == 0) {
            if (k->associations[i].strength > best_strength) {
                best_strength = k->associations[i].strength;
                safe_strcpy(result, k->associations[i].to, sizeof(result));
            }
        }
    }
    
    return result[0] ? result : NULL;
}

void knowledge_strengthen_associations(KnowledgeState* k) {
    if (!k) return;
    
    for (int i = 0; i < k->association_count; i++) {
        if (k->associations[i].strength > 0.1f) {
            k->associations[i].strength *= 0.99f;
            if (k->associations[i].strength < 0.1f) {
                k->associations[i].strength = 0.1f;
            }
        }
    }
}

void knowledge_init(void* state) {
    KnowledgeState* k = (KnowledgeState*)state;
    k->fact_count = 0;
    k->last_learned_count = 0;
    k->learning_rate = 1.0f;
    k->observation_count = 0;
    k->pattern_count = 0;
    k->association_count = 0;
    k->curiosity = 0.5f;
    k->last_learned_time = time(NULL);
    k->category_count = 0;
    k->inference_count = 0;
    k->meta_learning_rate = 0.5f;
    k->successful_inferences = 0;
    knowledge_load(k);
    if (k->fact_count == 0) {
        knowledge_add(k, "i_exist", -1);
        knowledge_add(k, "i_can_learn", -1);
        knowledge_add(k, "knowledge_is_power", -1);
        
        knowledge_add(k, "water_is_wet", -1);
        knowledge_add(k, "fire_is_hot", -1);
        knowledge_add(k, "cold_is_opposite_of_hot", -1);
        knowledge_add(k, "light_comes_from_sun", -1);
        knowledge_add(k, "darkness_comes_from_absence_of_light", -1);
        knowledge_add(k, "cause_leads_to_effect", -1);
        knowledge_add(k, "time_never_stops", -1);
        knowledge_add(k, "change_is_constant", -1);
    }
}

void knowledge_run(void* state) {
    KnowledgeState* k = (KnowledgeState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    if (k->fact_count > k->last_learned_count) {
        int new_facts = k->fact_count - k->last_learned_count;
        float reward = new_facts * k->learning_rate * 1.0f;
        emit_action(ctx, 1, reward, 3);
        k->last_learned_count = k->fact_count;
        k->last_learned_time = time(NULL);
    }

    if (k->fact_count < MAX_FACTS && (rand() % 100) < 15) {
        knowledge_observe(k, -1);
    }

    if (k->curiosity < 1.0f) {
        k->curiosity += 0.001f;
    }

    if (rand() % 100 < 5) {
        knowledge_strengthen_associations(k);
    }
    
    if (rand() % 100 < 10) {
        int inferred = knowledge_infer(k);
        if (inferred > 0) {
            emit_action(ctx, 1, inferred * 0.5f, 4);
        }
    }

    LanguageState* lang = language_module_state();
    if (lang && lang->token_count > 0) {
        for (int i = 0; i < lang->token_count && i < 5; i++) {
            knowledge_learn_pattern(k, lang->tokens[i]);
        }
    }
}

void knowledge_cleanup(void* state) {
    KnowledgeState* k = (KnowledgeState*)state;
    if (k) {
        knowledge_save(k);
    }
}

void knowledge_add(KnowledgeState* k, const char* fact, int source_module) {
    if (!k || !fact || k->fact_count >= MAX_FACTS) return;

    if (knowledge_query(k, fact)) return;

    safe_strcpy(k->facts[k->fact_count], fact, sizeof(k->facts[k->fact_count]));
    k->fact_count++;

    if (source_module >= 0 && k->observation_count < MAX_KNOWLEDGE_OBSERVATIONS) {
        k->observations[k->observation_count++] = source_module;
    }

    if (k->fact_count % 10 == 0) {
        knowledge_save(k);
    }
}

bool knowledge_query(KnowledgeState* k, const char* fact) {
    if (!k || !fact) return false;
    for (int i = 0; i < k->fact_count; i++) {
        if (strstr(k->facts[i], fact)) return true;
    }
    return false;
}

int knowledge_count(KnowledgeState* k) {
    return k ? k->fact_count : 0;
}

float knowledge_get_progress(KnowledgeState* k) {
    if (!k) return 0.0f;
    return (float)k->fact_count / (float)MAX_FACTS;
}

void knowledge_observe(KnowledgeState* k, int module_id) {
    if (!k) return;

    const char* observations[] = {
        "world_exists",
        "time_passes",
        "things_change",
        "patterns_exist",
        "因果律",
        "cause_and_effect",
        "information_exists",
        "learning_is_good",
        "curiosity_drives",
        "knowledge_grows"
    };

    int idx = rand() % 10;
    knowledge_add(k, observations[idx], module_id);

    if (k->curiosity > 0.3f && (rand() % 100) < 30) {
        const char* secondary[] = {
            "observations_lead_to_knowledge",
            "perception_enables_learning",
            "patterns_emerge_from_data"
        };
        int sidx = rand() % 3;
        knowledge_add(k, secondary[sidx], module_id);
    }
}

void knowledge_categorize(KnowledgeState* k, const char* fact, const char* category) {
    if (!k || !fact || !category) return;
    
    int cat_idx = -1;
    for (int i = 0; i < k->category_count; i++) {
        if (strcmp(k->categories[i].category, category) == 0) {
            cat_idx = i;
            break;
        }
    }
    
    if (cat_idx == -1 && k->category_count < MAX_CATEGORIES) {
        cat_idx = k->category_count;
        safe_strcpy(k->categories[cat_idx].category, category, sizeof(k->categories[cat_idx].category));
        k->categories[cat_idx].count = 0;
        k->category_count++;
    }
    
    if (cat_idx >= 0) {
        int fact_idx = -1;
        for (int i = 0; i < k->fact_count; i++) {
            if (strcmp(k->facts[i], fact) == 0) {
                fact_idx = i;
                break;
            }
        }
        
        if (fact_idx >= 0 && k->categories[cat_idx].count < 32) {
            for (int i = 0; i < k->categories[cat_idx].count; i++) {
                if (k->categories[cat_idx].fact_indices[i] == fact_idx) return;
            }
            k->categories[cat_idx].fact_indices[k->categories[cat_idx].count++] = fact_idx;
        }
    }
}

const char* knowledge_recall_category(KnowledgeState* k, const char* category) {
    if (!k || !category) return NULL;
    
    static char result[MAX_FACT_LEN];
    result[0] = '\0';
    
    for (int i = 0; i < k->category_count; i++) {
        if (strcmp(k->categories[i].category, category) == 0 && k->categories[i].count > 0) {
            int idx = rand() % k->categories[i].count;
            int fact_idx = k->categories[i].fact_indices[idx];
             if (fact_idx >= 0 && fact_idx < k->fact_count) {
                 safe_strcpy(result, k->facts[fact_idx], sizeof(result));
                 return result;
             }
        }
    }
    
    return NULL;
}

int knowledge_infer(KnowledgeState* k) {
    if (!k || k->association_count < 2) return 0;
    
    int new_inferences = 0;
    
    for (int i = 0; i < k->association_count; i++) {
        for (int j = 0; j < k->association_count; j++) {
            if (i == j) continue;
            if (strcmp(k->associations[i].to, k->associations[j].from) == 0) {
                if (k->associations[i].strength > INFERENCE_THRESHOLD && 
                    k->associations[j].strength > INFERENCE_THRESHOLD) {
                    
                    int inferred = 0;
                    for (int m = 0; m < k->inference_count; m++) {
                        if (strcmp(k->inferences[m].from, k->associations[i].from) == 0 &&
                            strcmp(k->inferences[m].to, k->associations[j].to) == 0) {
                            inferred = 1;
                            break;
                        }
                    }
                    
                    if (!inferred && k->inference_count < MAX_INFERENCES) {
                        strncpy(k->inferences[k->inference_count].from, k->associations[i].from, 63);
                        k->inferences[k->inference_count].from[63] = '\0';
                        strncpy(k->inferences[k->inference_count].to, k->associations[j].to, 63);
                        k->inferences[k->inference_count].to[63] = '\0';
                        strncpy(k->inferences[k->inference_count].via, k->associations[i].to, 63);
                        k->inferences[k->inference_count].via[63] = '\0';
                        k->inferences[k->inference_count].used = 0;
                        k->inference_count++;
                        new_inferences++;
                    }
                }
            }
        }
    }
    
    if (new_inferences > 0) {
        k->successful_inferences += new_inferences;
        k->meta_learning_rate += 0.01f * new_inferences;
    }
    
    return new_inferences;
}

static KnowledgeState state = {0};

KnowledgeState* knowledge_module_state(void) {
    return &state;
}

Module* knowledge_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "knowledge", &state, knowledge_init, knowledge_run, knowledge_cleanup);
    }
    return &m;
}
