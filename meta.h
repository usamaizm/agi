#ifndef META_H
#define META_H

typedef struct {
    int total_interactions;
    int unique_responses;
    int repetitions;
    int code_generations;
    int audits_run;
    int inferences_triggered;
    int goals_proposed;
    float self_quality;

    float audit_priority;
    float inference_priority;
    float evolve_priority;
    float goal_priority;

    int nodes_at_last_inference;
    int interactions_at_last_evolve;
    int goals_completed;
} meta_state;

void meta_init(void);
meta_state* meta_get(void);
void meta_record_interaction(const char* response);
void meta_tick(void);
int  meta_decide_audit(void);
int  meta_decide_inference(void);
int  meta_decide_evolve(void);

#endif
