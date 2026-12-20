/*
 * main.c — entry point, modes, REPL, lifecycle.
 *
 * The default launch is the terminal interface. Explicit runtime modes are
 * selected with --mode. Legacy experimental -i and -a switches are retired.
 * state_manager.c coordinates startup load, explicit reload/save,
 * and shutdown persistence across the bound application stores.
 */
#include <inttypes.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <signal.h>
#include <time.h>
#include <string.h>
#include <ctype.h>
#include "agi.h"
#include "app_cli.h"

#include "kernel.h"
#include "reactor.h"
#include "harness.h"
#include "memory_safety.h"
#include "port.h"
#include "init.h"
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
#include "learning.h"
#include "tests.h"
#include "test.h"
#include "state_manager.h"
#include "theory_of_mind.h"
#include "long_term_memory.h"
#include "knowledge_graph.h"
#include "migration.h"
#include "module_registry.h"
#include "autonomous.h"
#include "planning_executor.h"
#include "safety.h"
#include "world_map.h"
#include "object_library.h"

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

static volatile sig_atomic_t running = 1;
static AGIState app_state;

void sigint_handler(int sig) {
    (void)sig;
    running = 0;
    kernel_request_shutdown();
}

static void print_prompt(void) {
    printf("> ");
    fflush(stdout);
}

static int stdin_fd(void) {
#ifdef _WIN32
    return _fileno(stdin);
#else
    return fileno(stdin);
#endif
}

static void run_interactive(AppRuntimeMode mode) {
    if (mode == APP_RUNTIME_AUTONOMOUS) {
        printf("[Autonomous Mode] Type 'quit' to exit, 'help' for commands.\n\n");
    } else {
        printf("[Interactive Mode] Type 'quit' to exit, 'help' for commands.\n\n");
    }
    printf("Hello! I am your AGI assistant. What would you like to talk about?\n");

    IOState* io = io_module_state();
    LanguageState* lang = language_module_state();
    Cognition* cog = cognition_module_state();
    if (!io || !lang || !cog) {
        printf("[Error] IO or Language module not available.\n");
        return;
    }

    /* Production driver: interactive modes share the reactor's
     * periodic sensor/agency wakeups instead of going quiescent
     * between keystrokes. Arming failure degrades loudly to the
     * old keystroke-only behavior; it never silently claims the
     * nervous system is live. Agency wakeups remain bounded by
     * the persisted pause/budget state cognition_agency_tick
     * already enforces. */
    int sensors_armed = harness_start_periodic_sensors() == 0;
    if (!sensors_armed) {
        fprintf(stderr, "[Main] Periodic sensors unavailable; "
                        "sensor runtime quiescent in interactive mode.\n");
    }
    int agency_armed = harness_start_periodic_agency() == 0;
    if (!agency_armed) {
        fprintf(stderr, "[Main] Autonomous agency wakeup unavailable; "
                        "agency ticks only on input lines.\n");
    }

    while (running) {
        print_prompt();

        int input_ready = harness_wait_for_input(stdin_fd(), -1);
        if (!running) break;
        if (input_ready < 0) {
            fprintf(stderr, "[Main] Input wait failed; ending interactive mode.\n");
            break;
        }
        if (input_ready == 0) continue;

        char line[INPUT_BUFFER_SIZE];
        if (fgets(line, sizeof(line), stdin) != NULL) {
            line[strcspn(line, "\n")] = 0;
            if (strlen(line) == 0) {
                print_prompt();
                continue;
            }

            /* Stdin sensory adapter: the line enters through the io
             * port (system -> io MSG_NOTIFY, dispatched and verified
             * by the harness) and the REPL consumes the pending
             * input the io handler stored. Command dispatch below
             * is unchanged. If the message path is unavailable the
             * line is used directly and the degradation is said
             * out loud, never silently claimed as routed. */
            const char* routed = NULL;
            if (harness_post_stdin_line(line) == 0) {
                routed = io_read(io);
            }
            if (routed) {
                /* io_read returns io->input itself: the handler
                 * already stored the line there, so copying it
                 * onto itself would be an overlapping strncpy
                 * (undefined behavior, ASan strncpy-param-overlap).
                 * Only copy if a future io_read returns elsewhere. */
                if (routed != io->input) {
                    strncpy(io->input, routed, sizeof(io->input) - 1);
                }
                io->input[sizeof(io->input) - 1] = '\0';
            } else {
                fprintf(stderr, "[Main] Stdin sensory adapter unavailable; "
                                "handling input line directly.\n");
                strncpy(io->input, line, sizeof(io->input) - 1);
                io->input[sizeof(io->input) - 1] = '\0';
            }

            /* Only explicit feedback tokens are interpreted as feedback. */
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
                printf("       agency status  - Show autonomous-agency state\n");
                printf("       agency decisions - Show recent action and abstention records\n");
                printf("       agency pause   - Persistently pause autonomous agency\n");
                printf("       agency resume [1-64] - Resume with a bounded action budget\n");
                printf("       agency reject N - Reject a pending goal\n");
                printf("       agency prioritize N P - Set pending goal priority (0-1)\n");
                printf("       plan <word>    - Create a learning plan and offer its next step (not executed)\n");
                printf("       plan status    - Show learning-plan / offered-step state\n");
                printf("       plan cancel    - Cancel the offered step and its plan\n");
                printf("       safety         - Show safety policy configuration (not enforcement)\n");
                printf("       beliefs        - Show current hypotheses and observed relations\n");
                printf("       drives         - Show available motivational indicators\n");
                printf("       microstats     - Show kernel statistics\n");
                printf("       model          - Show active language model provider\n");
                printf("       know           - Show what I learned\n");
                printf("       teach: <x> = <y> - Learn new response\n");
                printf("       ask: <subject> <predicate> <object> - Ask a knowledge question (answered at the next reason step)\n");
                printf("       memory         - Show persistent memory contents\n");
                printf("       wm             - Show working memory\n");
                printf("       episodic       - Show episodic memory count\n");
                printf("       counterfactuals - Show counterfactuals\n");
                printf("       attention      - Show attention focus\n");
                printf("       curiosity      - Show curiosity state\n");
                printf("       recall <query> - Recall memories matching query\n");
                printf("       forget <index> - Forget one verbatim memory item (by slot)\n");
                printf("       unlearn skill <name> | unlearn pattern <index> - Explicitly forget a learned skill or pattern\n");
                printf("       migrate        - Import teach: rules from knowledge.dat into the canonical store\n");
                printf("       run_tests      - Run cognitive module tests\n");
                printf("       save           - Save knowledge and memory state to disk\n");
                printf("       load           - Load saved knowledge and memory state\n");
                printf("       tom            - Show theory of mind state\n");
                printf("       profile        - Show cognition cycle profiling\n");
                printf("       learn <file>   - Autonomous learning from file\n");
                printf("       skill: <name>  - Acquire a skill (improves only via scored outcomes)\n");
                printf("       feedback: good|bad - Record explicit feedback\n");
                continue;
            }

            if (strcmp(io->input, "agency status") == 0) {
                printf("[Agency] %s; %s; budget=%d; actions=%d; goals=%d; plans=%d\n",
                       cog->agency_enabled ? "enabled" : "idle",
                       cog->agency_paused ? "paused" : "resumable",
                       cog->agency_budget, cog->agency_actions,
                       cog->goal_count, cog->plan_count);
                printf("  gateway calls=%llu denied=%llu\n",
                       (unsigned long long)cog->agency_gateway_executed,
                       (unsigned long long)cog->agency_gateway_denied);
                printf("  decision history=%d latest-sequence=%llu\n",
                       cog->agency_decision_count,
                       (unsigned long long)cog->agency_decision_sequence);
                for (int i = 0; i < cog->goal_count; ++i) {
                    printf("  goal[%d] status=%d active=%d priority=%.2f: %s\n",
                           i, cog->goals[i].status, cog->goals[i].active,
                           cog->goals[i].priority, cog->goals[i].goal_text);
                }
                continue;
            }

            int agency_goal_index = -1;
            char agency_extra = 0;
            if (sscanf(io->input, "agency reject %d %c",
                       &agency_goal_index, &agency_extra) == 1) {
                if (cognition_agency_reject_goal(cog, agency_goal_index) == 0)
                    printf("[Agency] Rejected pending goal %d.\n", agency_goal_index);
                else
                    printf("[Agency] Goal %d is not a rejectable pending proposal.\n",
                           agency_goal_index);
                continue;
            }
            float agency_priority = 0.0f;
            if (sscanf(io->input, "agency prioritize %d %f %c",
                       &agency_goal_index, &agency_priority, &agency_extra) == 2) {
                if (cognition_agency_reprioritize_goal(cog, agency_goal_index,
                                                       agency_priority) == 0)
                    printf("[Agency] Updated goal %d priority to %.2f.\n",
                           agency_goal_index, agency_priority);
                else
                    printf("[Agency] Could not reprioritize goal %d; use a pending goal and priority 0-1.\n",
                           agency_goal_index);
                continue;
            }

            if (strcmp(io->input, "agency decisions") == 0) {
                if (cog->agency_decision_count == 0) {
                    printf("[Agency] No decisions recorded yet.\n");
                } else {
                    int first = (cog->agency_decision_next -
                                 cog->agency_decision_count +
                                 COG_AGENCY_DECISION_HISTORY) %
                                COG_AGENCY_DECISION_HISTORY;
                    for (int n = 0; n < cog->agency_decision_count; ++n) {
                        int idx = (first + n) % COG_AGENCY_DECISION_HISTORY;
                        const CognAgencyDecision* d = &cog->agency_decisions[idx];
                        const char* kind = d->kind == COG_AGENCY_DECISION_ACT
                            ? "ACT" : "ABSTAIN";
                        const char* outcome = d->outcome == COG_AGENCY_OUTCOME_SUCCEEDED
                            ? "success" : d->outcome == COG_AGENCY_OUTCOME_FAILED
                            ? "failed" : "abstained";
                        printf("[Agency #%llu] %s reason=%d outcome=%s goal=%d step=%d budget=%d->%d action=%s\n  %s\n",
                               (unsigned long long)d->sequence, kind, d->reason,
                               outcome, d->goal_index, d->step_index,
                               d->budget_before, d->budget_after,
                               d->action, d->rationale);
                    }
                }
                continue;
            }

            if (strcmp(io->input, "agency pause") == 0) {
                cognition_agency_disable(cog);
                printf("[Agency] Paused. No new actions will run until explicit resume.\n");
                continue;
            }

            if (strncmp(io->input, "agency resume", 13) == 0) {
                char* arg = io->input + 13;
                while (*arg && isspace((unsigned char)*arg)) ++arg;
                long budget = 8;
                if (*arg) {
                    char* end = NULL;
                    errno = 0;
                    budget = strtol(arg, &end, 10);
                    if (errno == ERANGE || end == arg || *end != '\0') budget = -1;
                }
                if (budget >= 1 && budget <= 64 &&
                    cognition_agency_enable(cog, (int)budget) == 0) {
                    printf("[Agency] Resumed with an action budget of %ld.\n", budget);
                } else {
                    printf("[Agency] Budget must be an integer from 1 to 64.\n");
                }
                continue;
            }

            /* Planning-executor production caller (offer-only):
             * `plan <word>` creates a learning plan in the planning
             * singleton and offers its next step through the bounded
             * executor queue, presenting the step to the user. The
             * step is never executed or advanced here: plan steps are
             * questions ("Ask what X means."), and no independent
             * verifier exists in the REPL to check an answer, so
             * running one would either fabricate verification or
             * fail the plan for not yet knowing. No action is taken,
             * so no gateway action is claimed; agency ticks and
             * their gateway-gated actions are unchanged. */
            if (strncmp(io->input, "plan ", 5) == 0 ||
                strcmp(io->input, "plan") == 0) {
                static PlanningExecutor plan_executor;
                static int plan_executor_ready = 0;
                if (!plan_executor_ready) {
                    planning_executor_init(&plan_executor);
                    plan_executor_ready = 1;
                }
                const char* arg = io->input + 4;
                while (*arg == ' ') arg++;
                if (strcmp(arg, "status") == 0) {
                    planning_state* ps = planning_get();
                    printf("[Plan] plans=%d completed=%d offered=%s\n",
                           ps ? ps->plan_count : 0,
                           ps ? ps->plans_completed : 0,
                           plan_executor.outstanding ? "yes" : "no");
                    if (plan_executor.outstanding) {
                        const ExecTask* task = planning_executor_get(
                            &plan_executor, plan_executor.task_id);
                        if (task)
                            printf("[Plan] awaiting verified outcome: %s\n",
                                   task->payload);
                    }
                } else if (strcmp(arg, "cancel") == 0) {
                    if (planning_executor_cancel(&plan_executor))
                        printf("[Plan] Offered step and its plan cancelled.\n");
                    else
                        printf("[Plan] No offered step to cancel.\n");
                } else if (arg[0] && !strchr(arg, ' ')) {
                    if (plan_executor.outstanding) {
                        printf("[Plan] A step is already offered; "
                               "'plan status' or 'plan cancel' first.\n");
                    } else if (planning_create(arg) < 0) {
                        printf("[Plan] Could not create a plan for '%s'.\n", arg);
                    } else {
                        /* Deadline 0 = no deadline: the step waits for
                         * a verified outcome, it does not expire into
                         * a fabricated failure while unanswered. */
                        int task_id = planning_executor_offer_next(
                            &plan_executor, 0);
                        const ExecTask* task = task_id > 0
                            ? planning_executor_get(&plan_executor,
                                                    (uint32_t)task_id)
                            : NULL;
                        if (task)
                            printf("[Plan] %s\n"
                                   "[Plan] Step offered, not executed or "
                                   "advanced; it advances only on a "
                                   "verified outcome.\n", task->payload);
                        else
                            printf("[Plan] Plan created but no step could "
                                   "be offered.\n");
                    }
                } else {
                    printf("[Plan] Usage: plan <word> | plan status | "
                           "plan cancel\n");
                }
                continue;
            }

            if (strcmp(io->input, "safety") == 0) {
                SafetyState* safety = safety_module_state();
                if (safety) {
                    printf("=========================================\n");
                    printf("  SAFETY POLICY CONFIGURATION\n");
                    printf("=========================================\n");
                    printf("  Enforcement:   NOT CONNECTED\n");
                    printf("  These flags are configuration only; runtime operations do not consult them.\n");
                    printf("  Policy enabled: %s (configuration flag only)\n", safety->enabled ? "YES" : "NO");
                    printf("  Max curiosity:  %.0f%%\n", safety->max_curiosity * 100);
                    printf("  Max learning:   %.0f%%\n", safety->max_learning_rate * 100);
                    printf("  Max concepts:   %d\n", safety->max_concepts);
                    printf("  Max relations:  %d\n", safety->max_relations);
                    printf("  Recorded violations: %d\n", safety->violations);
                    printf("  Self-modify configured: %s\n", safety->allow_self_modification ? "ON" : "OFF");
                    printf("  Network configured:     %s\n", safety->allow_network_access ? "ON" : "OFF");
                    printf("  File-write configured:  %s\n", safety->allow_file_write ? "ON" : "OFF");
                    printf("=========================================\n");
                }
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

            /* Teach/query validation slice: teach: persists through
             * knowledge_teach and reports honestly. The confirmation
             * is printed only when the fact was stored, mirrored, and
             * saved; a failed save is reported as a failure (the fact
             * stays in memory, dirty) instead of a confirmation. */
            if (strncmp(io->input, "teach:", 6) == 0) {
                char* fact = io->input + 6;
                while (*fact && isspace((unsigned char)*fact)) ++fact;
                char* fact_end = fact + strlen(fact);
                while (fact_end > fact && isspace((unsigned char)fact_end[-1])) --fact_end;
                *fact_end = '\0';

                KnowledgeState* k = knowledge_module_state();
                if (!k || !*fact) {
                    printf("[AGI] Usage: teach: <condition> = <result>\n");
                } else {
                    int taught = knowledge_teach(k, fact);
                    if (taught == KNOWLEDGE_TEACH_OK) {
                        printf("[AGI] I will remember the complete rule: %s\n", fact);
                    } else if (taught == KNOWLEDGE_TEACH_DUPLICATE) {
                        printf("[AGI] I already know the complete rule: %s\n", fact);
                    } else if (taught == KNOWLEDGE_TEACH_MIRROR_FAILED) {
                        fprintf(stderr, "[AGI] I remembered the rule, but the canonical record failed: %s\n", fact);
                    } else if (taught == KNOWLEDGE_TEACH_SAVE_FAILED) {
                        fprintf(stderr, "[AGI] I could not save the rule: %s (held in memory only; it will be lost on restart)\n", fact);
                    } else if (taught == KNOWLEDGE_TEACH_STORE_FULL) {
                        fprintf(stderr, "[AGI] I cannot learn more right now (the knowledge store is full): %s\n", fact);
                    } else {
                        printf("[AGI] Usage: teach: <condition> = <result>\n");
                    }
                }
                continue;
            }

            /* Milestone C (design §7.3): queue a knowledge question
             * for the next even-cycle reason step, which consults the
             * reasoning module and prints the answer with its
             * premises. Unlike recall, ask: is for knowledge
             * (assertions + reasoning), not episodes or verbatim
             * memory. */
            if (strncmp(io->input, "ask:", 4) == 0) {
                char subject[64], predicate[32], object[64];
                if (sscanf(io->input + 4, "%63s %31s %63s",
                           subject, predicate, object) == 3) {
                    if (cognition_queue_knowledge_query_for_ask(
                            subject, predicate, object) == 0) {
                        printf("[AGI] Question queued for the next reason "
                               "step: %s %s %s\n",
                               subject, predicate, object);
                    } else {
                        printf("[AGI] Question queue is full; try again "
                               "after the next reason step.\n");
                    }
                } else {
                    printf("[AGI] Usage: ask: <subject> <predicate> <object>\n");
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
                printf("[AGI] Current hypotheses and observed relations (not verified beliefs):\n");
                int shown = 0;
                for (int i = 0; i < cog->hypo_count && i < MAX_HYPOS; i++) {
                    const Hypothesis* hypothesis = &cog->hypotheses[i];
                    printf("       Hypothesis: %s (confidence %.0f%%, support %d, contradictions %d)\n",
                           hypothesis->hypothesis, hypothesis->confidence * 100,
                           hypothesis->supporting, hypothesis->contradicting);
                    shown++;
                }
                for (int i = 0; i < cog->relation_count && i < MAX_RELATIONS; i++) {
                    const Relation* relation = &cog->relations[i];
                    printf("       Relation: %s --%s--> %s (strength %.0f%%, observations %d)\n",
                           relation->from, relation->type, relation->to,
                           relation->strength * 100, relation->observed);
                    shown++;
                }
                if (shown == 0) {
                    printf("       No hypotheses or observed relations recorded yet.\n");
                }
                continue;
            }

            if (strcmp(io->input, "drives") == 0) {
                printf("[AGI] Available motivational indicators (limited; not a complete drive model):\n");
                printf("       Curiosity: %.0f%%\n", cog->curiosity_level * 100);
                printf("       Feedback response: %.0f%%\n",
                       cognition_get_appreciation(cog) * 100);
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
                    printf("       Uptime: %" PRId64 " ms\n", s->uptime_ms);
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
                StatePersistenceReport report;
                if (state_manager_save(&app_state, &report) == 0) {
                    printf("[AGI] Application state saved (stores=0x%02x).\n",
                           (unsigned int)report.saved_mask);
                } else {
                    fprintf(stderr, "[AGI] Save incomplete (failed stores=0x%02x).\n",
                            (unsigned int)report.failed_mask);
                }
                continue;
            }

            if (strcmp(io->input, "load") == 0) {
                StatePersistenceReport report;
                if (state_manager_reload(&app_state, &report) == 0) {
                    printf("[AGI] Application state loaded (stores=0x%02x, missing=0x%02x, warnings=0x%02x).\n",
                           (unsigned int)report.loaded_mask,
                           (unsigned int)report.missing_mask,
                           (unsigned int)report.warning_mask);
                } else {
                    fprintf(stderr, "[AGI] Load incomplete (failed stores=0x%02x).\n",
                            (unsigned int)report.failed_mask);
                }
                continue;
            }

            /* Milestone C, Stage D (design §5): forget one verbatim
             * memory item by slot. This is the only deletion Stage D
             * authorizes from the REPL, and only for verbatim memory
             * items — never for canonical assertions. Retraction of
             * an assertion stays human/maintainer-only (OQ2/CU-6). */
            if (strncmp(io->input, "forget ", 7) == 0) {
                MemoryState* mem = memory_module_state();
                const char* arg = io->input + 7;
                if (!mem || (!isdigit((unsigned char)arg[0]) && arg[0] != '-')) {
                    printf("[AGI] Usage: forget <index>\n");
                } else {
                    int index = atoi(arg);
                    if (index < 0 || index >= MAX_MEMORIES ||
                        !mem->items[index].active) {
                        printf("[AGI] No active memory item at index %d.\n", index);
                    } else {
                        memory_forget(mem, index);
                        printf("[AGI] Forgot memory item %d.\n", index);
                    }
                }
                continue;
            }

            /* Milestone C, Stage D: explicit, user-invoked import of
             * teach: rules from knowledge.dat into the canonical
             * store. Nothing is auto-migrated on load. */
            if (strcmp(io->input, "migrate") == 0) {
                MigrationReport report;
                if (migration_import_knowledge_facts("knowledge.dat", &report) == 0) {
                    printf("[AGI] Migration from knowledge.dat: %d imported, "
                           "%d skipped, %d malformed, %d total.\n",
                           report.imported, report.skipped,
                           report.malformed, report.total);
                } else {
                    printf("[AGI] Migration failed: knowledge.dat could not be read.\n");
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

            /* Milestone D (D2): acquire a named skill. A skill starts
             * at proficiency 0.1 and improves only when a scored
             * prediction outcome names it (the router practices the
             * consequent's skill on a correct score); unscored cycles
             * never move it. The name is truncated to the 23
             * characters learning_acquire_skill stores, so the
             * existence check and the acquire see the same name. */
            if (strncmp(io->input, "skill: ", 7) == 0) {
                const char* raw = io->input + 7;
                while (*raw && isspace((unsigned char)*raw)) ++raw;
                char name[24];
                strncpy(name, raw, 23);
                name[23] = '\0';
                char* end = name + strlen(name);
                while (end > name && isspace((unsigned char)end[-1])) --end;
                *end = '\0';
                LearningState* l = learning_module_state();
                if (!l || !*name) {
                    printf("[AGI] Usage: skill: <name> - Acquire a skill to practice\n");
                } else if (learning_get_skill_proficiency(l, name) > 0.0f) {
                    printf("[AGI] Skill '%s' already exists (proficiency %.0f%%).\n",
                           name, learning_get_skill_proficiency(l, name) * 100);
                } else if (learning_acquire_skill(l, name) == 0) {
                    printf("[AGI] Acquired skill '%s' at proficiency 10%%. It improves only when scored outcomes name it.\n",
                           name);
                } else {
                    printf("[AGI] Could not acquire skill '%s' (the skill table is full).\n", name);
                }
                continue;
            }

            /* Milestone D (D4): explicit forgetting, human-invoked
             * only. Forgets a named skill or a pattern by index in
             * the learning store; never touches canonical
             * assertions or the learning counters. */
            if (strncmp(io->input, "unlearn ", 8) == 0) {
                const char* arg = io->input + 8;
                while (*arg && isspace((unsigned char)*arg)) ++arg;
                LearningState* l = learning_module_state();
                if (l && strncmp(arg, "skill ", 6) == 0) {
                    const char* raw = arg + 6;
                    while (*raw && isspace((unsigned char)*raw)) ++raw;
                    char name[24];
                    strncpy(name, raw, 23);
                    name[23] = '\0';
                    char* end = name + strlen(name);
                    while (end > name && isspace((unsigned char)end[-1])) --end;
                    *end = '\0';
                    if (!*name) {
                        printf("[AGI] Usage: unlearn skill <name>\n");
                    } else if (learning_forget_skill(l, name) == 0) {
                        printf("[AGI] Forgot skill '%s'.\n", name);
                    } else {
                        printf("[AGI] No skill named '%s'.\n", name);
                    }
                } else if (l && strncmp(arg, "pattern ", 8) == 0) {
                    const char* raw = arg + 8;
                    while (*raw && isspace((unsigned char)*raw)) ++raw;
                    if (!isdigit((unsigned char)raw[0]) && raw[0] != '-') {
                        printf("[AGI] Usage: unlearn pattern <index>\n");
                    } else if (learning_forget_pattern(l, atoi(raw)) == 0) {
                        printf("[AGI] Forgot pattern %d.\n", atoi(raw));
                    } else {
                        printf("[AGI] No active pattern at index %d.\n", atoi(raw));
                    }
                } else {
                    printf("[AGI] Usage: unlearn skill <name> | unlearn pattern <index>\n");
                }
                continue;
            }

            io->input_ready = 1;
            language_run(lang);

            meta_record_interaction(io->output);
            meta_tick();

            /* Milestone D (D1): score any pending prediction against
             * this input before perceiving it — the sensor path's
             * order (cognition_perceive_observation scores first),
             * so the outcome judges the prediction the previous
             * cycle made, not one this line just fed. The router is
             * deterministic and never fatal; a failure in a later
             * step is counted, not raised. */
            cognition_process_outcome(cog, io->input);

            /* io -> cognition: the line is perceived through the
             * message path as a typed TextObservation, exactly
             * once; the mailbox drain cycles and ticks agency, as
             * with sensor observations. If the route is unavailable
             * or the handler rejects it, perceive/cycle/tick
             * directly and say so — never both, never neither. */
            int cycles_before = cog->cycles;
            if (harness_post_text_observation(io->input) == 0) {
                if (cog->cycles == cycles_before) {
                    /* Accepted but no drain cycle ran (no autonomous
                     * run wired): cycle here, still exactly once. */
                    cognition_cycle(cog);
                    (void)cognition_agency_tick(cog);
                }
            } else {
                fprintf(stderr, "[Main] io -> cognition route unavailable; "
                                "perceiving input line directly.\n");
                cognition_perceive(cog, io->input);
                cognition_cycle(cog);
                (void)cognition_agency_tick(cog);
            }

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
            /* The response is printed; clear the language output slot
             * so the next line's adapter dispatch (which wakes io_run)
             * does not flush it a second time. */
            io->output[0] = '\0';
        }

        if (feof(stdin)) break;
    }

    if (agency_armed) harness_stop_periodic_agency();
    if (sensors_armed) harness_stop_periodic_sensors();
}

static int execute_cli_command(const AppCliRequest* request,
                                const char* executable) {
    if (!request) return 2;

    switch (request->action) {
        case APP_CLI_HELP:
            app_cli_print_help(stdout, executable, request->help_topic[0] ? request->help_topic : NULL);
            return 0;

        case APP_CLI_VERSION:
            printf("AGI Kernel v%s\n", AGI_VERSION);
            return 0;

        case APP_CLI_STATUS:
            printf("Application: AGI Kernel v%s\n", AGI_VERSION);
            printf("Runtime: not started (read-only status command)\n");
            printf("Compiled module IDs: %d\n", MOD_COUNT);
            printf("Default interface: terminal\n");
            printf("Active model provider: %s\n", agi_model_provider_id());
            return 0;

        case APP_CLI_DOCTOR: {
            const char* configured = getenv("AGI_SENSOR_INTERVAL_MS");
            int config_ok = 1;
            if (configured && configured[0] != '\0') {
                char* end = NULL;
                errno = 0;
                long long interval = strtoll(configured, &end, 10);
                if (errno == ERANGE || end == configured || *end != '\0' ||
                    interval <= 0) {
                    fprintf(stderr,
                            "[Doctor] FAIL: AGI_SENSOR_INTERVAL_MS must be a positive integer.\n");
                    config_ok = 0;
                } else {
                    printf("[Doctor] OK: sensor interval configured to %lld ms.\n",
                           interval);
                }
            } else {
                printf("[Doctor] OK: sensor interval uses the 1000 ms default.\n");
            }
            printf("[Doctor] OK: %d module IDs are compiled into this build.\n",
                   MOD_COUNT);
            printf("[Doctor] OK: terminal interface is available.\n");
            printf("[Doctor] INFO: active model provider: %s.\n",
                   agi_model_provider_id());
            printf("[Doctor] NOT AVAILABLE: desktop and browser adapters are not implemented.\n");
            printf("[Doctor] NOT AVAILABLE: background service mode is not implemented.\n");
            printf("[Doctor] NOT AVAILABLE: external integration manager is not implemented.\n");
            return config_ok ? 0 : 1;
        }

        case APP_CLI_MODULES_LIST:
            printf("Compiled modules (%d):\n", MOD_COUNT);
            for (int i = 0; i < MOD_COUNT; ++i) {
                printf("  %s\n", module_port_names[i]);
            }
            return 0;

        case APP_CLI_MODELS_LIST:
            printf("Active model provider: %s\n", agi_model_provider_id());
            printf("Model catalog and download commands are not implemented.\n");
            return 0;

        case APP_CLI_CONFIG_SHOW: {
            const char* configured = getenv("AGI_SENSOR_INTERVAL_MS");
            printf("Supported runtime configuration:\n");
            if (configured && configured[0] != '\0') {
                printf("  AGI_SENSOR_INTERVAL_MS=%s (environment)\n", configured);
            } else {
                printf("  AGI_SENSOR_INTERVAL_MS=1000 (default, milliseconds)\n");
            }
            return 0;
        }

        case APP_CLI_INTEGRATIONS_LIST:
            printf("No external integration manager is implemented.\n");
            return 0;

        case APP_CLI_MODULES_COUNT:
            printf("%d\n", MOD_COUNT);
            return 0;

        case APP_CLI_COMPLETION:
            if (app_cli_print_completion(stdout, request->help_topic) != 0) {
                fprintf(stderr, "Unsupported completion shell. Choose bash, zsh, or fish.\n");
                return 2;
            }
            return 0;

        case APP_CLI_RUN:
        default:
            return 2;
    }
}

static void install_signal_handlers(void) {
#ifdef _WIN32
    signal(SIGINT, sigint_handler);
    signal(SIGTERM, sigint_handler);
#else
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = sigint_handler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0; /* Do not restart blocking input after shutdown. */
    (void)sigaction(SIGINT, &action, NULL);
    (void)sigaction(SIGTERM, &action, NULL);
#endif
}

int main(int argc, char* argv[]) {
    AppCliRequest request;
    if (app_cli_parse(argc, argv, &request, stderr) != 0) {
        app_cli_print_help(stderr, argv[0], NULL);
        return 2;
    }
    if (request.action != APP_CLI_RUN) {
        return execute_cli_command(&request, argv[0]);
    }
    AppRuntimeMode mode = request.mode;

    printf("=========================================\n");
    printf("  AGI Kernel v%s\n", AGI_VERSION);
    printf("  Hurd-inspired Server Architecture\n");
    printf("=========================================\n\n");

    if (init_run() != 0) {
        printf("[Main] Initialization failed!\n");
        return 1;
    }

    if (state_manager_bind(&app_state) != 0) {
        fprintf(stderr, "[Main] Could not bind canonical application state.\n");
        return 1;
    }
    /* Milestone C, Stage D (design §5): when a canonical assertion is
     * retracted, verbatim memory items that cite it are forgotten.
     * Retraction itself stays human/maintainer-only (OQ2/CU-6); this
     * hook only runs when a retraction happens, and it only ever
     * deletes verbatim memory items, never canonical assertions. */
    kg_set_retraction_hook(memory_retraction_forget);
    StatePersistenceReport startup_report;
    if (state_manager_load(&app_state, &startup_report) != 0) {
        fprintf(stderr, "[Main] Persisted store validation failed (0x%02x).\n",
                (unsigned int)startup_report.failed_mask);
    }

    printf("[Cognition] perceiving, learning, reasoning, planning\n");

    srand((unsigned)time(NULL));
    install_signal_handlers();

    int result = 0;
    if (mode == APP_RUNTIME_AUTONOMOUS || mode == APP_RUNTIME_TERMINAL) {
        if (mode == APP_RUNTIME_AUTONOMOUS) {
            world_init();
            object_library_init();
        }
        run_interactive(mode);
    } else {
        printf("\n[Kernel] Running (event-driven reactor loop)...\n");
        printf("[Kernel] Ctrl+C to stop.\n\n");
        /* The reactor blocks until a real mailbox event or the next
         * explicitly scheduled timer deadline. No heartbeat sweep. */
        if (harness_start_periodic_sensors() != 0) {
            fprintf(stderr, "[Main] Reactor startup refused: sensor handler or wiring is not ready.\n");
            result = 1;
        } else {
            if (harness_start_periodic_agency() != 0) {
                fprintf(stderr, "[Main] Autonomous agency wakeup unavailable; sensor runtime remains enabled.\n");
            }
            reactor_loop();
            harness_stop_periodic_agency();
            harness_stop_periodic_sensors();
        }
    }

    printf("\n[Kernel] Shutting down...\n");
    StatePersistenceReport shutdown_report;
    if (state_manager_save(&app_state, &shutdown_report) == 0) {
        printf("[Kernel] Application state saved.\n");
    } else {
        fprintf(stderr, "[Kernel] Shutdown save incomplete (0x%02x).\n",
                (unsigned int)shutdown_report.failed_mask);
    }
    printf("[Kernel] Cleaned up %d modules.\n", module_registry_cleanup_all());
    printf("[Kernel] Done.\n");
    return result;
}
