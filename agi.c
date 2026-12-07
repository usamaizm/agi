
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

#include "agi.h"
#include "cognition.h"
#include "safety.h"
#include "world_map.h"
#include "object_library.h"

static volatile sig_atomic_t agi_running = 1;

static void agi_sigint_handler(int sig) {
    (void)sig;
    agi_running = false;
}

int agi_entry_point(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    printf("=========================================\n");
    printf("  AGI — research prototype\n");
    printf("  Experimental perception and relation-learning path\n");
    printf("=========================================\n\n");

    Cognition* cog = cognition_module_state();
    if (!cog) return -1;
    printf("[AGI] Interactive research mode ready.\n");
    printf("[AGI] Try a simple relation, for example: rain causes wet\n");

signal(SIGINT, agi_sigint_handler);
     signal(SIGTERM, agi_sigint_handler);

    world_init();
    object_library_init();

    char input[256];

    while (agi_running) {
        printf("> ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL) break;
        input[strcspn(input, "\n")] = 0;

        if (strlen(input) == 0) continue;

        if (strcmp(input, "quit") == 0 || strcmp(input, "exit") == 0) {
            printf("[AGI] Goodbye! I learned %d concepts and %d relations.\n",
                   cog->concept_count, cog->relation_count);
            break;
        }

        if (strcmp(input, "stats") == 0) {
            printf("=========================================\n");
            printf("  MY STATS\n");
            printf("=========================================\n");
            printf("  Cycles run:    %d\n", cog->cycles);
            printf("  Concepts:    %d\n", cog->concept_count);
            printf("  Relations:   %d\n", cog->relation_count);
            printf("  Hypotheses:  %d\n", cog->hypo_count);
            printf("  Goals:       %d\n", cog->goal_count);
            printf("  Plans:       %d\n", cog->plan_count);
            printf("  Accuracy:    %.0f%%\n", cognition_get_accuracy(cog) * 100);
            printf("  Curiosity:   %.0f%%\n", cog->curiosity_level * 100);
            printf("=========================================\n");
            continue;
        }

        if (strcmp(input, "safety") == 0) {
            SafetyState* s = safety_module_state();
            if (s) {
                printf("=========================================\n");
                printf("  SAFETY SETTINGS\n");
                printf("=========================================\n");
                printf("  Enabled:       %s\n", s->enabled ? "YES" : "NO");
                printf("  Max curiosity: %.0f%%\n", s->max_curiosity * 100);
                printf("  Max learning:  %.0f%%\n", s->max_learning_rate * 100);
                printf("  Max concepts:  %d\n", s->max_concepts);
                printf("  Max relations: %d\n", s->max_relations);
                printf("  Violations:    %d\n", s->violations);
                printf("  Self-modify:   %s\n", s->allow_self_modification ? "ALLOWED" : "BLOCKED");
                printf("  Network:       %s\n", s->allow_network_access ? "ALLOWED" : "BLOCKED");
                printf("  File write:    %s\n", s->allow_file_write ? "ALLOWED" : "BLOCKED");
                printf("=========================================\n");
            }
            continue;
        }

        if (strcmp(input, "state") == 0) {
            if (cog->relation_count > 0) {
                printf("--- CAUSAL RELATIONS ---\n");
                for (int i = 0; i < cog->relation_count; i++) {
                    printf("  %s →%s→ %s (%.0f%%)\n",
                           cog->relations[i].from,
                           cog->relations[i].type,
                           cog->relations[i].to,
                           cog->relations[i].strength * 100);
                }
            }
            if (cog->hypo_count > 0) {
                printf("--- INFERRED RELATIONS ---\n");
                for (int i = 0; i < cog->hypo_count; i++) {
                    printf("  %s (%.0f%%)\n",
                           cog->hypotheses[i].hypothesis,
                           cog->hypotheses[i].confidence * 100);
                }
            }
            continue;
        }

        if (cog->goal_count > 0) {
            printf("[Goal] %s\n", cognition_get_goal(cog));
        }

        
        cognition_perceive(cog, input);
        cognition_cycle(cog);

        
        if (strchr(input, '?')) {
            int matched = 0;
            for (int i = 0; i < cog->relation_count; ++i) {
                if (strstr(input, cog->relations[i].from)) {
                    printf("[AGI] Stored relation: %s %s %s\n",
                           cog->relations[i].from,
                           cog->relations[i].type,
                           cog->relations[i].to);
                    matched = 1;
                    break;
                }
            }
            if (!matched && cog->hypo_count > 0) {
                printf("[AGI] Candidate inference: %s\n", cognition_get_prediction(cog));
            } else if (!matched) {
                printf("[AGI] I do not have a matching stored relation.\n");
            }
        } else if (cog->hypo_count > 0) {
            printf("[AGI] Candidate inference: %s\n", cognition_get_prediction(cog));
        } else if (cog->relation_count > 0) {
            printf("[AGI] Stored %d relation(s). Ask a question that mentions a subject.\n",
                   cog->relation_count);
        } else {
            printf("[AGI] No relation is stored yet. Teach one with: X causes Y\n");
        }
    }

    return 0;
}
