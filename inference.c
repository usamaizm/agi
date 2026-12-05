#include "inference.h"
#include "semantic_web.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

static inference_state state;

void inference_init(void) {
    state.inferences_made = 0;
    state.inferences_applied = 0;
    state.inference_quality = 0.5f;
    srand((unsigned int)time(NULL));
}

inference_state* inference_get(void) {
    return &state;
}

int inference_transitive_closure(void) {
    int count = 0;
    int n = semantic_web_node_count();

    for (int a = 0; a < n; a++) {
        const web_node* wa = semantic_web_node(a);
        if (!wa) continue;

        for (int ea = 0; ea < wa->edge_count; ea++) {
            int b = wa->edges[ea].target;
            link_type type_ab = wa->edges[ea].type;
            if (type_ab != link_causes && type_ab != link_is_a && type_ab != link_related) continue;

            const web_node* wb = semantic_web_node(b);
            if (!wb) continue;

            for (int eb = 0; eb < wb->edge_count; eb++) {
                int c = wb->edges[eb].target;
                if (c == a) continue;
                link_type type_bc = wb->edges[eb].type;
                if (type_bc != type_ab) continue;

                float existing = semantic_web_connection_strength(a, c);
                if (existing < 0.01f) {
                    semantic_web_link(a, c, type_ab);
                    count++;
                }
            }
        }
    }

    if (count > 0) {
        state.inferences_made += count;
        state.inferences_applied += count;
        AGI_REPORT(semantic_web_save(), "inference_transitive_closure: saving semantic web");
    }
    return count;
}

int inference_symmetry(void) {
    int count = 0;
    int n = semantic_web_node_count();

    for (int a = 0; a < n; a++) {
        const web_node* wa = semantic_web_node(a);
        if (!wa) continue;

        for (int e = 0; e < wa->edge_count; e++) {
            int b = wa->edges[e].target;
            link_type type = wa->edges[e].type;
            if (type == link_causes || type == link_is_a) continue;

            float back = semantic_web_connection_strength(b, a);
            if (back < 0.01f) {
                semantic_web_link(b, a, type);
                count++;
            }
        }
    }

    if (count > 0) {
        state.inferences_made += count;
        state.inferences_applied += count;
        AGI_REPORT(semantic_web_save(), "inference_symmetry: saving semantic web");
    }
    return count;
}

int inference_categorize(void) {
    int count = 0;
    int n = semantic_web_node_count();

    for (int a = 0; a < n; a++) {
        const web_node* wa = semantic_web_node(a);
        if (!wa) continue;
        if (wa->definition[0]) continue;

        int is_a_targets[MAX_WEB_EDGES];
        int is_a_count = 0;
        for (int e = 0; e < wa->edge_count; e++) {
            if (wa->edges[e].type == link_is_a) {
                if (is_a_count < MAX_WEB_EDGES) is_a_targets[is_a_count++] = wa->edges[e].target;
            }
        }

        for (int i = 0; i < is_a_count; i++) {
            const web_node* parent = semantic_web_node(is_a_targets[i]);
            if (!parent || !parent->definition[0]) continue;
            if (wa->definition[0]) break;
            char def[512] = {0};
            safe_snprintf(def, sizeof(def), "a type of %s", parent->word);
            web_node* wm = (web_node*)wa;
            safe_strcpy(wm->definition, def, sizeof(wm->definition));
            count++;
        }
    }

    if (count > 0) AGI_REPORT(semantic_web_save(), "inference_categorize: saving semantic web");
    return count;
}

void inference_tick(void) {
    int total = inference_transitive_closure();
    total += inference_symmetry();
    total += inference_categorize();
    if (total > 0) {
        state.inference_quality = fminf(1.0f, state.inference_quality + 0.02f);
    }
}
