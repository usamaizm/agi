/*
 * main.c — entry point, modes, REPL, lifecycle.
 *
 * Modes: default (reactor loop), -i (interactive REPL), -a
 * (separate entry in agi.c with its own Cognition — does not
 * pass through the shutdown save). save_all_stores() is the
 * single persistence path, called by `save` and at shutdown,
 * followed by module_registry_cleanup_all(). See SYSTEM_MAP.md
 * and docs/PERSISTENCE.md.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <signal.h>
#include <time.h>
#include <string.h>
#include <ctype.h>
#include "kernel.h"
#include "reactor.h"
#include "memory_safety.h"
#include "port.h"
#include "init.h"
#include "core.h"
#include "context.h"
#include "io.h"
#include "language.h"
#include "knowledge.h"
#include "memory.h"
#include "model_provider.h"
#include "cognition.h"
#include "meta.h"
#include "attention.h"
#include "working_memory.h"
#include "episodic_memory.h"
#include "counter_factual.h"
#include "curiosity.h"
#include "tests.h"
#include "test.h"
#include "persistence.h"
#include "theory_of_mind.h"
#include "long_term_memory.h"
#include "module_registry.h"
#include "autonomous.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

static volatile sig_atomic_t running = 1;
static AGICore core;

/* Save every wired store. Used by the interactive "save" command
 * and by save-on-exit at shutdown (issue #19). semantic_web saves
 * on mutation already; the kg_* graph save is tracked separately
 * (draft PR #34). Returns 0 when every store saved. */
static int save_all_stores(void) {
    int knowledge_result = knowledge_save(knowledge_module_state());
    int memory_result = memory_save(memory_module_state(), NULL);
    int wm_result = wm_save(working_memory_module_state(), NULL);
    int episodic_result = episodic_save(episodic_memory_module_state(), NULL);
    int counter_factual_result = counter_factual_save(counter_factual_module_state(), NULL);
    int ltm_result = (ltm_save() == AGI_OK) ? 0 : -1;
    if (knowledge_result == 0 && memory_result == 0 && wm_result == 0 &&
        episodic_result == 0 && counter_factual_result == 0 && ltm_result == 0) {
        return 0;
    }
    fprintf(stderr, "[AGI] Save incomplete (knowledge=%d memory=%d working=%d episodic=%d counterfactual=%d ltm=%d).\n",
            knowledge_result, memory_result, wm_result, episodic_result,
            counter_factual_result, ltm_result);
    return -1;
}

void sigint_handler(int sig) {
    (void)sig;
    running = 0;
    kernel_request_shutdown();
}

static void print_prompt(void) {
    printf("> ");
    fflush(stdout);
}

static void run_interactive(void) {
    printf("[Interactive Mode] Type 'quit' to exit, 'help' for commands.\n\n");
    printf("Hello! I am your AGI assistant. What would you like to talk about?\n");

    IOState* io = io_module_state();
    LanguageState* lang = language_module_state();
    Cognition* cog = cognition_module_state();
    if (!io || !lang || !cog) {
        printf("[Error] IO or Language module not available.\n");
        return;
    }

    while (running) {
        print_prompt();

        if (fgets(io->input, INPUT_BUFFER_SIZE, stdin) != NULL) {
            io->input[strcspn(io->input, "\n")] = 0;
            if (strlen(io->input) == 0) {
                print_prompt();
                continue;
            }

            cognition_handle_user_feedback(cog, io->input);

            if (strcmp(io->input, "quit") == 0 || strcmp(io->input, "exit") == 0) {
                printf("[AGI] Goodbye! It was nice talking with you.\n");
                break;
            }

            if (strcmp(io->input, "help") == 0) {
                printf("[AGI] Available commands:\n");
                printf("       help           - Show this help\n");
                printf("       quit           - Exit the chat\n");
                printf("       stats          - Show cognitive statistics\n");
                printf("       microstats     - Show kernel statistics\n");
                printf("       model          - Show active language model provider\n");
                printf("       know           - Show what I learned\n");
                printf("       teach: <x> = <y> - Learn new response\n");
                printf("       memory         - Show persistent memory contents\n");
                printf("       wm             - Show working memory\n");
                printf("       episodic       - Show episodic memory count\n");
                printf("       counterfactuals - Show counterfactuals\n");
                printf("       attention      - Show attention focus\n");
                printf("       curiosity      - Show curiosity state\n");
                printf("       recall <query> - Recall memories matching query\n");
                printf("       run_tests      - Run cognitive module tests\n");
                printf("       save           - Save knowledge and memory state to disk\n");
                printf("       load           - Load saved knowledge and memory state\n");
                printf("       tom            - Show theory of mind state\n");
                printf("       profile        - Show cognition cycle profiling\n");
                printf("       learn <file>   - Autonomous learning from file\n");
                printf("       feedback: good|bad - Record explicit feedback\n");
                continue;
            }

            if (strcmp(io->input, "know") == 0) {
                KnowledgeState* k = knowledge_module_state();
                printf("[AGI] I know %d facts:\n", k ? k->fact_count : 0);
                int show = k && k->fact_count > 0 ? (k->fact_count > 5 ? 5 : k->fact_count) : 0;
                for (int i = 0; i < show; i++) {
                    printf("       - %s\n", k->facts[i]);
                }
                if (k && k->fact_count > 5) {
                    printf("       ... and %d more\n", k->fact_count - 5);
                }
                continue;
            }

            if (strncmp(io->input, "teach:", 6) == 0) {
                char* fact = io->input + 6;
                while (*fact && isspace((unsigned char)*fact)) ++fact;
                char* fact_end = fact + strlen(fact);
                while (fact_end > fact && isspace((unsigned char)fact_end[-1])) --fact_end;
                *fact_end = '\0';

                KnowledgeState* k = knowledge_module_state();
                if (k && *fact && strchr(fact, '=')) {
                    knowledge_add(k, fact, 99);
                    printf("[AGI] I will remember the complete rule: %s\n", fact);
                } else {
                    printf("[AGI] Usage: teach: <condition> = <result>\n");
                }
                continue;
            }
            if (strcmp(io->input, "stats") == 0) {
                printf("[AGI] Stats:\n");
                printf("       Cycles: %d\n", cog->cycles);
                printf("       Perceptions: %d\n", cog->perceptions);
                printf("       Concepts: %d\n", cog->concept_count);
                printf("       Relations: %d\n", cog->relation_count);
                printf("       Hypotheses: %d\n", cog->hypo_count);
                if (cog->prediction_accuracy >= 0.0f)
                    printf("       Accuracy: %.0f%% (%d scored)\n",
                           cognition_get_accuracy(cog) * 100, cog->predictions_scored);
                else
                    printf("       Accuracy: uncalibrated (0 scored)\n");
                printf("       Goals: %d\n", cog->goal_count);
                printf("       WM chunks: %d\n", cognition_wm_count(cog));
                printf("       Episodes: %d\n", cognition_episodic_count(cog));
                printf("       CounterFactuals: %d\n", cognition_counterfactual_count(cog));
                printf("       Curiosity: %.0f%%\n", cognition_curiosity_drive(cog) * 100);
                printf("       Attention: %.0f%%\n", cognition_attention_span(cog) * 100);
                continue;
            }
            
            if (strcmp(io->input, "model") == 0) {
                printf("[AGI] Language model provider: %s\n", agi_model_provider_id());
                continue;
            }

            if (strcmp(io->input, "goals") == 0) {
                printf("[AGI] Current goals:\n");
                for (int i = 0; i < cog->goal_count; i++) {
                    printf("       %s (%.0f%%)\n", cog->goals[i].goal_text, cog->goals[i].priority * 100);
                }
                continue;
            }
            
            if (strcmp(io->input, "relations") == 0) {
                printf("[AGI] Learned relations:\n");
                for (int i = 0; i < cog->relation_count; i++) {
                    printf("       %s --%s--> %s (%.0f%%)\n", 
                        cog->relations[i].from, 
                        cog->relations[i].type,
                        cog->relations[i].to,
                        cog->relations[i].strength * 100);
                }
                continue;
            }

            if (strcmp(io->input, "beliefs") == 0) {
                printf("[AGI] My beliefs:\n");
                for (int i = 0; i < core.belief_count && i < 10; i++) {
                    printf("       %.0f%%: %s\n", core.beliefs[i].confidence * 100, core.beliefs[i].statement);
                }
                continue;
            }

            if (strcmp(io->input, "drives") == 0) {
                printf("[AGI] My drives:\n");
                printf("       Curiosity: %.0f%%\n", core.drives[DRIVE_CURIOSITY].intensity * 100);
                printf("       Competence: %.0f%%\n", core.drives[DRIVE_COMPETENCE].intensity * 100);
                printf("       Autonomy: %.0f%%\n", core.drives[DRIVE_AUTONOMY].intensity * 100);
                printf("       Survival: %.0f%%\n", core.drives[DRIVE_SURVIVAL].intensity * 100);
                continue;
            }

            if (strcmp(io->input, "memory") == 0) {
                MemoryState* mem = memory_module_state();
                printf("[AGI] Persistent memory: %d STM, %d LTM\n",
                       mem ? mem->stm_count : 0, mem ? mem->ltm_count : 0);
                int shown = 0;
                for (int i = 0; mem && i < MAX_MEMORIES && shown < 10; ++i) {
                    if (!mem->items[i].active) continue;
                    printf("       [%s %.0f%%] %s\n",
                           mem->items[i].type == MEMORY_LTM ? "LTM" : "STM",
                           mem->items[i].importance * 100.0f,
                           mem->items[i].content);
                    ++shown;
                }
                continue;
            }

            if (strcmp(io->input, "wm") == 0) {
                WorkingMemory* wm = working_memory_module_state();
                printf("[AGI] Working memory (%d/%d chunks, %.0f%% load):\n",
                       wm_count(wm), WM_MAX_CHUNKS, wm_get_load(wm) * 100);
                for (int i = 0; i < (wm ? wm->chunk_count : 0); i++) {
                    printf("       [%.0f%%] %s\n", wm->chunks[i].activation * 100, wm->chunks[i].name);
                }
                continue;
            }

            if (strcmp(io->input, "episodic") == 0) {
                EpisodicMemoryState* em = episodic_memory_module_state();
                printf("[AGI] Episodic memory: %d episodes, %d recalls, %d consolidated\n",
                       episodic_memory_count(em),
                       em ? em->total_recalls : 0,
                       em ? em->consolidated_count : 0);
                continue;
            }

            if (strcmp(io->input, "counterfactuals") == 0) {
                CounterFactualState* cs = counter_factual_module_state();
                printf("[AGI] CounterFactuals: %d generated, %d useful (utility: %.0f%%)\n",
                       counter_factual_count(cs),
                       cs ? cs->useful_count : 0,
                       counter_factual_get_utility(cs) * 100);
                for (int i = 0; i < (cs ? cs->scenario_count : 0) && i < 5; i++) {
                    printf("       [%.0f%%] %s\n", cs->scenarios[i].confidence * 100, cs->scenarios[i].antecedent);
                }
                continue;
            }

            if (strcmp(io->input, "attention") == 0) {
                AttentionState* attn = attention_module_state();
                printf("[AGI] Attention: span=%.0f%%, focus=%s, shifts=%d\n",
                       attention_get_current(attn) * 100,
                       (attn && attn->current_focus >= 0) ? attn->items[attn->current_focus].target : "none",
                       attn ? attn->total_shifts : 0);
                for (int i = 0; i < (attn ? attn->item_count : 0); i++) {
                    printf("       [S=%.0f%% N=%.0f%% R=%.0f%%] %s\n",
                           attn->items[i].salience * 100,
                           attn->items[i].novelty * 100,
                           attn->items[i].relevance * 100,
                           attn->items[i].target);
                }
                continue;
            }

            if (strcmp(io->input, "microstats") == 0) {
                const KernelStats* s = kernel_get_stats();
                if (s) {
                    printf("[AGI] Kernel Stats:\n");
                    printf("       Uptime: %ld ms\n", s->tick_count);
                    printf("       Messages: %ld\n", s->total_messages);
                    printf("       Wakeups: %ld\n", s->total_wakeups);
                    printf("       Idle cycles: %ld\n", s->idle_cycles);
                    printf("       Router: %ld allowed, %ld undeclared, %ld denied\n",
                           s->router_allowed, s->router_undeclared, s->router_denied);
                } else {
                    printf("[AGI] Stats not available\n");
                }
                continue;
            }

            if (strcmp(io->input, "run_tests") == 0) {
                tests_register_all();
                TestState* ts = test_module_state();
                test_run_all(ts);
                continue;
            }

            if (strcmp(io->input, "save") == 0) {
                if (save_all_stores() == 0) {
                    printf("[AGI] Cognitive state saved.\n");
                }
                continue;
            }

            if (strcmp(io->input, "load") == 0) {
                int knowledge_result = knowledge_load(knowledge_module_state());
                int memory_result = memory_load(memory_module_state(), NULL);
                int wm_result = wm_load(working_memory_module_state(), NULL);
                int episodic_result = episodic_load(episodic_memory_module_state(), NULL);
                int counter_factual_result = counter_factual_load(counter_factual_module_state(), NULL);
                if (knowledge_result == 0 && memory_result == 0 && wm_result == 0 && episodic_result == 0 && counter_factual_result == 0) {
                    printf("[AGI] Cognitive state loaded.\n");
                } else {
                    fprintf(stderr, "[AGI] Load incomplete (knowledge=%d memory=%d working=%d episodic=%d counterfactual=%d).\n",
                            knowledge_result, memory_result, wm_result, episodic_result, counter_factual_result);
                }
                continue;
            }
            if (strcmp(io->input, "profile") == 0) {
                printf("[AGI] Cognition cycle profiling (last cycle):\n");
                printf("       Perceive:       %ld us\n", cog->profile_perceive_us);
                printf("       Learn:          %ld us\n", cog->profile_learn_us);
                printf("       WM update:      %ld us\n", cog->profile_wm_us);
                printf("       Episodic:       %ld us\n", cog->profile_episodic_us);
                printf("       Curiosity:      %ld us\n", cog->profile_curiosity_us);
                printf("       Reason:         %ld us\n", cog->profile_reason_us);
                printf("       Goal:           %ld us\n", cog->profile_goal_us);
                printf("       Plan:           %ld us\n", cog->profile_plan_us);
                printf("       Act:            %ld us\n", cog->profile_act_us);
                printf("       Total:          %ld us\n", cog->profile_total_us);
                continue;
            }

            if (strcmp(io->input, "tom") == 0) {
                ToMState* ts = theory_of_mind_module_state();
                printf("[AGI] Theory of Mind: %d agents, %d beliefs, awareness=%.0f%%\n",
                       tom_count_agents(ts), tom_count_beliefs(ts), tom_get_awareness(ts) * 100);
                for (int i = 0; i < (ts ? ts->agent_count : 0); i++) {
                    printf("       Agent '%s': %d beliefs, %d goals, rapport=%.0f%%\n",
                           ts->agents[i].name, ts->agents[i].belief_count,
                           ts->agents[i].goal_count, ts->agents[i].rapport * 100);
                    for (int j = 0; j < ts->agents[i].belief_count && j < 3; j++) {
                        printf("         [%.0f%%] %s\n",
                               ts->agents[i].beliefs[j].confidence * 100,
                               ts->agents[i].beliefs[j].proposition);
                    }
                }
                continue;
            }

            if (strncmp(io->input, "learn ", 6) == 0) {
                const char* filename = io->input + 6;
                AutonomousState* as = autonomous_module_state();
                if (!as->running) {
                    autonomous_init(as);
                }
                autonomous_add_file(as, filename);
                printf("[AGI] Autonomous learning from '%s' started.\n", filename);
                int result;
                do {
                    result = autonomous_run_cycle(as);
                } while (result > 0);
                printf("[AGI] Autonomous learning complete: %d cycles, %d lines processed.\n",
                       as->total_cycles_run, as->total_lines_read);
                continue;
            }

            if (strcmp(io->input, "curiosity") == 0) {
                curiosity_state* cs = curiosity_get();
                printf("[AGI] Curiosity: drive=%.0f%%, novelty_seek=%.0f%%, Q=%d, K=%d, UCB_options=%d\n",
                       cs ? cs->drive_level * 100 : 0,
                       cs ? cs->novelty_seek * 100 : 0,
                       cs ? cs->questions_asked : 0,
                       cs ? cs->knowledge_gained : 0,
                       cs ? cs->known_count : 0);
                continue;
            }

            if (strncmp(io->input, "recall ", 7) == 0) {
                const char* query = io->input + 7;
                char result[512];
                int count = cognition_episodic_recall(cog, query, result, sizeof(result));
                if (count > 0) {
                    printf("[AGI] Recalled %d episodes:\n%s", count, result);
                } else {
                    MemoryItem* remembered = memory_retrieve(memory_module_state(), query);
                    if (remembered) printf("[AGI] Persistent memory: %s\n", remembered->content);
                    else printf("[AGI] %s\n", result);
                }
                continue;
            }

            io->input_ready = 1;
            language_run(lang);

            meta_record_interaction(io->output);
            meta_tick();

            cognition_perceive(cog, io->input);
            cognition_cycle(cog);

            static char response[128];
            response[0] = '\0';
            
            if (io->output[0] != '\0' && strcmp(io->output, "Teach me something new.") != 0) {
                strncpy(response, io->output, sizeof(response) - 1);
                response[sizeof(response) - 1] = '\0';
            } else if (cog->hypo_count > 0 && rand() % 3 == 0) {
                snprintf(response, 127, "I infer: %s", cognition_get_prediction(cog));
            } else if (cog->goal_count > 0) {
                snprintf(response, 127, "I'm working on: %s", cognition_get_goal(cog));
            } else if (cog->relation_count > 2) {
                int idx = rand() % cog->relation_count;
                snprintf(response, 127, "I know %s leads to %s", 
                    cog->relations[idx].from, cog->relations[idx].to);
            } else if (cog->concept_count > 5) {
                snprintf(response, 127, "I have %d concepts in my mind", cog->concept_count);
            } else if (io->output[0] != '\0') {
                safe_strcpy(response, io->output, sizeof(response));
            } else {
                snprintf(response, 127, "I'm thinking... (cycles: %d)", cog->cycles);
            }

            printf("[AGI] %s\n", response);
            const char* appr = cognition_appreciation_message(cog);
            if (appr) {
                printf("[AGI] %s\n", appr);
            }
        }

        if (feof(stdin)) break;
    }
}

int main(int argc, char* argv[]) {
    printf("=========================================\n");
    printf("  AGI Kernel v0.3.0\n");
    printf("  Hurd-inspired Server Architecture\n");
    printf("=========================================\n\n");

    if (init_run() != 0) {
        printf("[Main] Initialization failed!\n");
        return 1;
    }

    (void)memory_load(memory_module_state(), NULL);
    (void)wm_load(working_memory_module_state(), NULL);
    (void)episodic_load(episodic_memory_module_state(), NULL);
    (void)counter_factual_load(counter_factual_module_state(), NULL);

    core_init(&core);
    printf("[Core] Beliefs, drives, goals\n");
    
    cognition_init(cognition_module_state());
    printf("[Cognition] perceiving, learning, reasoning, planning\n");

    srand((unsigned)time(NULL));
    signal(SIGINT, sigint_handler);
    signal(SIGTERM, sigint_handler);

    int interactive = (argc > 1 && strcmp(argv[1], "-i") == 0);
    int agi_mode = (argc > 1 && strcmp(argv[1], "-a") == 0);

    if (agi_mode) {
        extern int agi_entry_point(int, char**);
        return agi_entry_point(argc - 1, argv + 1);
    } else if (interactive) {
        run_interactive();
    } else {
        printf("\n[Kernel] Running (event-driven reactor loop)...\n");
        printf("[Kernel] Use './agi -i' to chat interactively.\n");
        printf("[Kernel] Use './agi -a' for AGI mode.\n");
        printf("[Kernel] Ctrl+C to stop.\n\n");

        /* Event-driven default (issue #13): block until a message
         * or timer arrives instead of polling every 250 ms. The
         * 250 ms heartbeat preserves the old housekeeping cadence
         * (the run_autonomous sweep) while message wakes are
         * immediate. kernel_run() remains as the fallback loop. */
        reactor_arm_heartbeat(250);
        reactor_loop();
    }

    printf("\n[Kernel] Shutting down...\n");
    /* Save-on-exit + registry-wide cleanup (issue #19). Note: -a
     * mode returns through agi_entry_point above and does not pass
     * through here. */
    if (save_all_stores() == 0) {
        printf("[Kernel] State saved.\n");
    }
    printf("[Kernel] Cleaned up %d modules.\n", module_registry_cleanup_all());
    printf("[Kernel] Done.\n");
    return 0;
}
