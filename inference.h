#ifndef INFERENCE_H
#define INFERENCE_H

typedef struct {
    int inferences_made;
    int inferences_applied;
    float inference_quality;
} inference_state;

void inference_init(void);
inference_state* inference_get(void);
int  inference_transitive_closure(void);
int  inference_symmetry(void);
int  inference_categorize(void);
void inference_tick(void);

#endif
