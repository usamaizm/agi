/*
 * agi.c — command-line entry point for the legacy AGI interaction mode.
 * Safety output describes configured policy only; it must not imply that
 * runtime operations are gated when no operation calls safety_check().
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <signal.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "agi.h"
#include "cognition.h"
#include "safety.h"
#include "evolve.h"
#include "reasoning.h"
#include "world_map.h"
#include "object_library.h"

static volatile bool agi_running = true;

static void agi_sigint_handler(int sig) {
    (void)sig;
    agi_running = false;
}

static void agi_sleep(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000;
    nanosleep(&ts, NULL);
#endif
}

#ifdef __MINGW32__
#define _WIN32 1
#endif

int agi_entry_point(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    printf("=========================================\n");
    printf("  AGI - Autonomous Goal-Driven Intelligence\n");
    printf("  Perceive → Learn → Reason → Plan → Act\n");
    printf("=========================================\n\n");

    Cognition* cog = cognition_module_state();
    if (!cog) return -1;
    printf("[AGI] I am awake. I think, therefore I am.\n");
    printf("[AGI] Learning: Tell me causes like 'rain causes wet'\n");

#ifdef _WIN32
     /* Deterministic cognition does not need a process-wide random seed. */
#else
     /* Deterministic cognition does not need a process-wide random seed. */
#endif
     signal(SIGINT, agi_sigint_handler);
     signal(SIGTERM, agi_sigint_handler);

    EvolveState* evolve = evolve_module_state();
    if (evolve) {
        evolve_init(evolve);
        evolve_enable_self_evolution(evolve, true);
        printf("[AGI] Candidate evolution is disabled until benchmark and rollback gates exist. Population: %d\n",
               evolve->population_size);
    }

    ReasoningState* reasoning = reasoning_module_state();
    if (reasoning) reasoning_init(reasoning);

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
            if (cog->prediction_accuracy >= 0.0f)
                printf("  Accuracy:    %.0f%% (%d scored)\n",
                       cognition_get_accuracy(cog) * 100, cog->predictions_scored);
            else
                printf("  Accuracy:    uncalibrated (0 scored)\n");
            printf("  Curiosity:   %.0f%%\n", cog->curiosity_level * 100);
            printf("=========================================\n");
            continue;
        }

        if (strcmp(input, "evolve on") == 0) {
            if (evolve) {
                evolve_enable_self_evolution(evolve, true);
                printf("[AGI] Automatic self-modification remains disabled pending benchmark and rollback gates.\n");
            }
            continue;
        }

        if (strcmp(input, "evolve off") == 0) {
            if (evolve) {
                evolve_enable_self_evolution(evolve, false);
                printf("[AGI] Self-evolution disabled.\n");
            }
            continue;
        }

        if (strcmp(input, "evolve stats") == 0) {
            if (evolve) {
                printf("=========================================\n");
                printf("  EVOLUTION STATS\n");
                printf("=========================================\n");
                printf("  Generation:     %d\n", evolve->generation);
                printf("  Population:     %d\n", evolve->population_size);
                printf("  Avg fitness:     %.2f%%\n", evolve->avg_fitness * 100);
                printf("  Best fitness:    %.2f%%\n", evolve->best_fitness_ever * 100);
                printf("  Self-evolve:     %s\n", evolve->self_evolve_enabled ? "ON" : "OFF");
                printf("  Mutations:      %.1f%%\n", evolve->mutation_rate * 100);
                printf("=========================================\n");
            }
            continue;
        }

        if (strcmp(input, "safety") == 0) {
            SafetyState* s = safety_module_state();
            if (s) {
                printf("=========================================\n");
                printf("  SAFETY POLICY CONFIGURATION\n");
                printf("=========================================\n");
                printf("  Enforcement:   NOT CONNECTED\n");
                printf("  These flags are configuration only; runtime operations do not consult them.\n");
                printf("  Policy enabled: %s (configuration flag only)\n", s->enabled ? "YES" : "NO");
                printf("  Max curiosity:  %.0f%%\n", s->max_curiosity * 100);
                printf("  Max learning:   %.0f%%\n", s->max_learning_rate * 100);
                printf("  Max concepts:   %d\n", s->max_concepts);
                printf("  Max relations:  %d\n", s->max_relations);
                printf("  Recorded violations: %d\n", s->violations);
                printf("  Self-modify configured: %s\n", s->allow_self_modification ? "ON" : "OFF");
                printf("  Network configured:     %s\n", s->allow_network_access ? "ON" : "OFF");
                printf("  File-write configured:  %s\n", s->allow_file_write ? "ON" : "OFF");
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

        
        if (strstr(input, "?")) {
            if (cog->relation_count > 0) {
                for (int i = 0; i < cog->relation_count; i++) {
                    if (strstr(input, cog->relations[i].from)) {
                        char response[256];
                        snprintf(response, 255, "Since %s, it %s %s",
                                cog->relations[i].from,
                                cog->relations[i].type,
                                cog->relations[i].to);
                         printf("[AGI] %s\n", response);
                         break;
                    }
                }
            } else if (cog->hypo_count > 0) {
                printf("[AGI] I infer that %s\n", cognition_get_prediction(cog));
            } else {
                printf("[AGI] I don't know. Teach me: 'X causes Y'\n");
            }
        } else if (strstr(input, "cause") && strstr(input, "?")) {
            if (cog->relation_count > 0) {
                int idx = 0;
                for (int i = 1; i < cog->relation_count; ++i) {
                    if (cog->relations[i].strength > cog->relations[idx].strength) idx = i;
                }
                printf("[AGI] I know %s %s %s\n",
                       cog->relations[idx].from,
                       cog->relations[idx].type,
                       cog->relations[idx].to);
            } else {
                printf("[AGI] Tell me what causes what. E.g., 'fire causes heat'\n");
            }
        } else if (cog->prediction_pending) {
            printf("[AGI] I realized: %s\n", cognition_get_prediction(cog));
        } else if (cog->relation_count >= 2) {
            printf("[AGI] I've learned %d cause-effect relations. ",
                   cog->relation_count);
            if (cog->hypo_count > 0) {
                printf("And inferred %d more.\n", cog->hypo_count);
            } else {
                printf("Tell me more: 'X causes Y'\n");
            }
        } else {
            printf("[AGI] I understand '%s'. ", input);
            if (strstr(input, "causes") || strstr(input, "leads to") || strstr(input, "makes")) {
                printf("I learned that relation!\n");
            } else {
                printf("Teach me: 'X causes Y'\n");
            }
        }

        agi_sleep(50);
    }

    return 0;
}
