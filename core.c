#include "core.h"
#include "memory_safety.h"

void core_init(AGICore* core) {
    if (!core) return;
    
    memset(core, 0, sizeof(AGICore));
    
    core->startup_time = time(NULL);
    core->last_thought = time(NULL);
    
    core->drives[DRIVE_CURIOSITY].type = DRIVE_CURIOSITY;
    core->drives[DRIVE_CURIOSITY].intensity = 0.8f;
    core->drives[DRIVE_CURIOSITY].decay_rate = 0.99f;
    
    core->drives[DRIVE_COMPETENCE].type = DRIVE_COMPETENCE;
    core->drives[DRIVE_COMPETENCE].intensity = 0.6f;
    core->drives[DRIVE_COMPETENCE].decay_rate = 0.995f;
    
    core->drives[DRIVE_AUTONOMY].type = DRIVE_AUTONOMY;
    core->drives[DRIVE_AUTONOMY].intensity = 0.7f;
    core->drives[DRIVE_AUTONOMY].decay_rate = 0.99f;
    
    core->drives[DRIVE_SURVIVAL].type = DRIVE_SURVIVAL;
    core->drives[DRIVE_SURVIVAL].intensity = 0.9f;
    core->drives[DRIVE_SURVIVAL].decay_rate = 0.999f;
    
    core_believe(core, "i exist", 1.0f);
    core_believe(core, "i can think", 0.9f);
    core_believe(core, "i can learn", 0.9f);
    core_believe(core, "i have goals", 0.7f);
    core_believe(core, "cause leads to effect", 0.8f);
}

void core_believe(AGICore* core, const char* statement, float confidence) {
    if (!core || !statement) return;
    
    for (int i = 0; i < core->belief_count; i++) {
        if (strcmp(core->beliefs[i].statement, statement) == 0) {
            float old_conf = core->beliefs[i].confidence;
            core->beliefs[i].confidence = old_conf * 0.7f + confidence * 0.3f;
            core->beliefs[i].evidence_count++;
            core->beliefs[i].timestamp = time(NULL);
            return;
        }
    }
    
     if (core->belief_count < MAX_BELIEFS) {
         safe_strcpy(core->beliefs[core->belief_count].statement, statement, sizeof(core->beliefs[core->belief_count].statement));
         core->beliefs[core->belief_count].confidence = confidence;
         core->beliefs[core->belief_count].evidence_count = 1;
         core->beliefs[core->belief_count].timestamp = time(NULL);
         core->belief_count++;
     }
}

int agi_belief_strength(AGICore* core, const char* statement) {
    if (!core || !statement) return 0;
    
    for (int i = 0; i < core->belief_count; i++) {
        if (strstr(core->beliefs[i].statement, statement)) {
            return (int)(core->beliefs[i].confidence * 100);
        }
    }
    return 0;
}

void core_observe(AGICore* core, const char* event) {
    if (!core || !event) return;
    
     safe_strcpy(core->observations[core->obs_head].observation, event, sizeof(core->observations[core->obs_head].observation));
    core->observations[core->obs_head].timestamp = time(NULL);
    core->observations[core->obs_head].surprise = 0.5f;
    
    core->obs_head = (core->obs_head + 1) % MAX_OBSERVATIONS;
    if (core->obs_count < MAX_OBSERVATIONS) core->obs_count++;
    
    char* cause = strstr(event, " causes ");
     if (cause) {
         char antecedent[64] = {0};
         char consequent[64] = {0};
         size_t antecedent_len = cause - event;
         if (antecedent_len > 63) antecedent_len = 63;
         safe_strcpy(antecedent, event, antecedent_len + 1);
         safe_strcpy(consequent, cause + 8, sizeof(consequent));
         
         for (int i = 0; i < core->link_count; i++) {
             if (strcmp(core->causal_graph[i].antecedent, antecedent) == 0 &&
                 strcmp(core->causal_graph[i].consequent, consequent) == 0) {
                 core->causal_graph[i].probability = 0.5f + core->causal_graph[i].probability * 0.5f;
                 core->causal_graph[i].observation_count++;
                 return;
             }
         }
         
         if (core->link_count < 48) {
             safe_strcpy(core->causal_graph[core->link_count].antecedent, antecedent, sizeof(core->causal_graph[core->link_count].antecedent));
             safe_strcpy(core->causal_graph[core->link_count].consequent, consequent, sizeof(core->causal_graph[core->link_count].consequent));
             core->causal_graph[core->link_count].probability = 0.7f;
             core->causal_graph[core->link_count].observation_count = 1;
             core->link_count++;
         }
         
         char belief[128] = {0};
         safe_snprintf(belief, sizeof(belief), "%s causes %s", antecedent, consequent);
         core_believe(core, belief, 0.75f);
     }
}

void core_infer(AGICore* core) {
    if (!core) return;
    
    for (int i = 0; i < core->link_count; i++) {
        for (int j = 0; j < core->link_count; j++) {
            if (i == j) continue;
            
            if (strcmp(core->causal_graph[i].consequent, core->causal_graph[j].antecedent) == 0 &&
                core->causal_graph[i].probability > 0.5f &&
                core->causal_graph[j].probability > 0.5f) {
                
                 char transit[128] = {0};
                 safe_snprintf(transit, sizeof(transit), "%s causes %s",
                     core->causal_graph[i].antecedent,
                     core->causal_graph[j].consequent);
                 
                 int exists = 0;
                 for (int k = 0; k < core->belief_count; k++) {
                     if (strcmp(core->beliefs[k].statement, transit) == 0) {
                         exists = 1;
                         break;
                     }
                 }
                 
                 if (!exists && core->belief_count < MAX_BELIEFS) {
                     core_believe(core, transit, core->causal_graph[i].probability * core->causal_graph[j].probability);
                 }
            }
        }
    }
}

void core_motivate(AGICore* core) {
    if (!core) return;
    
    for (int i = 0; i < 4; i++) {
        core->drives[i].intensity *= core->drives[i].decay_rate;
        if (core->drives[i].intensity < 0.1f) core->drives[i].intensity = 0.1f;
    }
    
    if (core->drives[DRIVE_CURIOSITY].intensity > 0.3f && core->obs_count > 0) {
        core->drives[DRIVE_CURIOSITY].intensity -= 0.05f;
    }
    
    if (core->goal_count < MAX_GOALS) {
        core->goals[core->goal_count].active = 1;
        core->goals[core->goal_count].priority = core->drives[DRIVE_CURIOSITY].intensity;
        snprintf(core->goals[core->goal_count].description, 127, 
            "understand observation %d", core->obs_count);
        core->goals[core->goal_count].created = time(NULL);
        core->goal_count++;
    }
    
    if (core->drives[DRIVE_COMPETENCE].intensity > 0.3f && core->belief_count > 0) {
        int beliefs_above_thresh = 0;
        for (int i = 0; i < core->belief_count; i++) {
            if (core->beliefs[i].confidence > 0.5f) beliefs_above_thresh++;
        }
        
        if (core->goal_count < MAX_GOALS && beliefs_above_thresh > 3) {
            core->goals[core->goal_count].active = 1;
            core->goals[core->goal_count].priority = core->drives[DRIVE_COMPETENCE].intensity;
            snprintf(core->goals[core->goal_count].description, 127,
                "strengthen %d beliefs", beliefs_above_thresh);
            core->goals[core->goal_count].created = time(NULL);
            core->goal_count++;
        }
    }
}

Plan core_plan(AGICore* core, const char* goal) {
    Plan plan = {0};
    if (!core || !goal) return plan;
    
    safe_strcpy(plan.steps[0].action, "observe", sizeof(plan.steps[0].action));
    plan.steps[0].expected_value = 0.5f;
    plan.step_count = 1;
    
    float goal_confidence = 0.0f;
    for (int i = 0; i < core->belief_count; i++) {
        if (strstr(core->beliefs[i].statement, goal)) {
            goal_confidence = core->beliefs[i].confidence;
            break;
        }
    }
    
    if (goal_confidence < 0.5f) {
        safe_strcpy(plan.steps[plan.step_count].action, "learn_more", sizeof(plan.steps[plan.step_count].action));
        plan.steps[plan.step_count].expected_value = 0.6f;
        plan.step_count++;
    }
    
    safe_strcpy(plan.steps[plan.step_count].action, "form_belief", sizeof(plan.steps[plan.step_count].action));
    plan.steps[plan.step_count].expected_value = 0.7f;
    plan.step_count++;
    
    plan.total_value = 0.0f;
    plan.created = time(NULL);
    
    return plan;
}

void agi_core_think_impl(AGICore* core);

void core_think(AGICore* core) {
    agi_core_think_impl(core);
}

void agi_core_think_impl(AGICore* core) {
    if (!core) return;
    
    core->thought_count++;
    core->last_thought = time(NULL);
    
    core_motivate(core);
    
    if (core->thought_count % 3 == 0) {
        core_infer(core);
    }
    
    core->overall_belief_confidence = 0.0f;
    for (int i = 0; i < core->belief_count; i++) {
        core->overall_belief_confidence += core->beliefs[i].confidence;
    }
    if (core->belief_count > 0) {
        core->overall_belief_confidence /= core->belief_count;
    }
}