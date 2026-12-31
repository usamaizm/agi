/*
 * main.c — entry point, one-shot commands, driver modes, lifecycle.
 *
 * Plain `agi` prints read-only status. Real functions are one-shot
 * subcommands; the reactor/autonomous driver runs only via explicit
 * `agi run --mode ...`. The legacy interactive REPL (the old -i
 * experiment) and -a switch are removed, not reinterpreted.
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
#include "module_server.h"
#include "ethernet_udp.h"
#include "autonomous.h"
#include "planning_executor.h"
#include "plan_persistence.h"
#include "safety.h"
#include "world_map.h"
#include "object_library.h"
#include "production_callers.h"
#include "semantic_tx_observation.h"
#include "semantic_tx_recall.h"
#include "placeholder_capability.h"
#include "substrate_callers.h"
#include "module_command.h"
#include "eval_answer.h"
#include "eval_runner.h"
#include "module_alias.h"
#include "rsi_cycle_cli.h"
#include "homeostasis_watchdog_feeding.h"
#include "emergence_yield.h"
#include "router.h"
#include "sensors.h"
#include "clock.h"

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#else
#include <unistd.h>
#include <fcntl.h>
#endif

static volatile sig_atomic_t running = 1;
static AGIState app_state;

void sigint_handler(int sig) {
    (void)sig;
    running = 0;
    kernel_request_shutdown();
}

/* Stdin sensory adapter invoke function, registered in the
 * adapter_registry and invoked capability-gated from
 * execute_one_shot. Input is the NUL-terminated command line;
 * delivery is verified by harness_post_stdin_line. */
static int stdin_sensory_adapter_invoke(void* context, const void* input,
                                        size_t input_size, void* output,
                                        size_t output_size) {
    (void)context;
    (void)output;
    (void)output_size;
    if (!input || input_size == 0) return -1;
    const char* line = (const char*)input;
    if (strlen(line) + 1 != input_size) return -1;
    return harness_post_stdin_line(line);
}

/* One-shot command executor: the former REPL dispatch, minus the
 * interactive loop, prompt, greeting, and free-text chat response.
 * Each invocation runs exactly one command and exits. Input still
 * enters through the io port (system -> io MSG_NOTIFY, dispatched
 * and verified by the harness); if that path is unavailable the
 * degradation is said out loud, never claimed as routed. */
static int execute_one_shot(const char* input_line) {
    IOState* io = io_module_state();
    LanguageState* lang = language_module_state();
    Cognition* cog = cognition_module_state();
    if (!io || !lang || !cog || !input_line || !input_line[0] ||
        strlen(input_line) >= sizeof(io->input)) {
        fprintf(stderr, "[AGI] Command unavailable or too long.\n");
        return 1;
    }
    const char* routed = NULL;
    AdapterRegistry adapters;
    if (production_callers_build_adapter_registry(
            &adapters, stdin_sensory_adapter_invoke, NULL) == 0 &&
        adapter_registry_invoke(&adapters,
                                PRODUCTION_CALLERS_ADAPTER_STDIN,
                                PRODUCTION_CALLERS_CAP_INPUT, input_line,
                                strlen(input_line) + 1, NULL, 0))
        routed = io_read(io);
    if (routed) {
        if (routed != io->input)
            strncpy(io->input, routed, sizeof(io->input) - 1);
        io->input[sizeof(io->input) - 1] = '\0';
    } else {
        fprintf(stderr, "[Main] Stdin sensory adapter unavailable; "
                        "handling command directly.\n");
        strncpy(io->input, input_line, sizeof(io->input) - 1);
        io->input[sizeof(io->input) - 1] = '\0';
    }
    if (strncmp(io->input, "feedback:", 9) == 0) {
        cognition_handle_user_feedback(cog, io->input);
        printf("[AGI] %s\n", cognition_appreciation_message(cog));
        return 0;
    }
    {
            if (strcmp(io->input, "agency status") == 0) {
                printf("[Agency] %s; %s; budget=%d; actions=%d; goals=%d; plans=%d\n",
                       cog->agency_enabled ? "enabled" : "idle",
                       cog->agency_paused ? "paused" : "resumable",
                       cog->agency_budget, cog->agency_actions,
                       cog->goal_count, cog->plan_count);
                printf("  gateway calls=%llu denied=%llu\n",
                       (unsigned long long)cog->agency_gateway_executed,
                       (unsigned long long)cog->agency_gateway_denied);
                printf("  denial ledger last=%s allowlist=%llu permission=%llu\n",
                       action_gateway_denial_reason_name(
                           cognition_agency_last_denial_reason()),
                       (unsigned long long)cognition_agency_denial_count(
                           ACTION_GATEWAY_DENIAL_ALLOWLIST),
                       (unsigned long long)cognition_agency_denial_count(
                           ACTION_GATEWAY_DENIAL_PERMISSION));
                {
                    CognAgencyReport rep;
                    if (cognition_agency_report(cog, &rep) == 0)
                        printf("  report goals pending=%d active=%d completed=%d "
                               "failed=%d rejected=%d decisions act=%d "
                               "abstain=%d abstention-milli=%d "
                               "denial-total=%llu\n",
                               rep.goals_pending, rep.goals_active,
                               rep.goals_completed, rep.goals_failed,
                               rep.goals_rejected, rep.decisions_act,
                               rep.decisions_abstain,
                               rep.abstention_rate_milli,
                               (unsigned long long)rep.denial_total);
                }
                printf("  decision history=%d latest-sequence=%llu\n",
                       cog->agency_decision_count,
                       (unsigned long long)cog->agency_decision_sequence);
                for (int i = 0; i < cog->goal_count; ++i) {
                    printf("  goal[%d] status=%d active=%d priority=%.2f: %s\n",
                           i, cog->goals[i].status, cog->goals[i].active,
                           cog->goals[i].priority, cog->goals[i].goal_text);
                }
                return 0;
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
                return 0;
            }
            float agency_priority = 0.0f;
            if (sscanf(io->input, "agency prioritize %d %f %c",
                       &agency_goal_index, &agency_priority, &agency_extra) == 2) {
                if (cognition_agency_reprioritize_goal(cog, agency_goal_index,
                                                       agency_priority) == 0)
                    printf("[Agency] Updated goal %d priority to %.2f.\n",
                           agency_goal_index, agency_priority);
                else
                    printf("[Agency] Could not reprioritize goal %d; "
                        "use a pending goal and priority 0-1.\n",
                           agency_goal_index);
                return 0;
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
                        printf("[Agency #%llu] %s reason=%d outcome=%s goal=%d "
                            "step=%d budget=%d->%d action=%s\n  %s\n",
                               (unsigned long long)d->sequence, kind, d->reason,
                               outcome, d->goal_index, d->step_index,
                               d->budget_before, d->budget_after,
                               d->action, d->rationale);
                    }
                }
                return 0;
            }

            if (strcmp(io->input, "agency pause") == 0) {
                cognition_agency_disable(cog);
                printf("[Agency] Paused. No new actions will run until explicit resume.\n");
                return 0;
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
                return 0;
            }

            /* Planning-executor production caller (offer-only):
             * `plan <word>` creates a learning plan in the planning
             * singleton and offers its next step through the bounded
             * executor queue, presenting the step to the user. The
             * step is never executed or advanced here: plan steps are
             * questions ("Ask what X means."), and no independent
             * verifier exists in a one-shot command to check an answer, so
             * running one would either fabricate verification or
             * fail the plan for not yet knowing. No action is taken,
             * so no gateway action is claimed; agency ticks and
             * their gateway-gated actions are unchanged. */
            if (strncmp(io->input, "plan ", 5) == 0 ||
                strcmp(io->input, "plan") == 0) {
                static PlanningExecutor plan_executor;
                static int plan_executor_ready = 0;
                static int plan_state_corrupt = 0;
                if (!plan_executor_ready) {
                    planning_executor_init(&plan_executor);
                    /* One-shot processes share plan state through
                     * the state file; a corrupt file fails closed
                     * and is never overwritten by this process. */
                    if (plan_persistence_load(
                            &plan_executor,
                            PLAN_PERSISTENCE_DEFAULT_PATH) < 0)
                        plan_state_corrupt = 1;
                    plan_executor_ready = 1;
                }
                if (plan_state_corrupt) {
                    printf("[Plan] Saved plan state is corrupt; "
                           "refusing to use or overwrite it.\n");
                    return 0;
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
                    if (planning_executor_cancel(&plan_executor)) {
                        if (plan_persistence_save(
                                &plan_executor,
                                PLAN_PERSISTENCE_DEFAULT_PATH) != 0)
                            printf("[Plan] Warning: cancellation could "
                                   "not be saved.\n");
                        printf("[Plan] Offered step and its plan cancelled.\n");
                    }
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
                        if (task &&
                            plan_persistence_save(
                                &plan_executor,
                                PLAN_PERSISTENCE_DEFAULT_PATH) != 0)
                            printf("[Plan] Warning: offered step could "
                                   "not be saved.\n");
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
                return 0;
            }

            if (strcmp(io->input, "safety") == 0) {
                SafetyState* safety = safety_module_state();
                if (safety) {
                    printf("=========================================\n");
                    printf("  SAFETY POLICY CONFIGURATION\n");
                    printf("=========================================\n");
                    printf("  Enforcement:   NOT CONNECTED\n");
                    printf("  These flags are configuration only; "
                        "runtime operations do not consult them.\n");
                    printf("  Policy enabled: %s (configuration flag only)\n",
                        safety->enabled ? "YES" : "NO");
                    printf("  Max curiosity:  %.0f%%\n", safety->max_curiosity * 100);
                    printf("  Max learning:   %.0f%%\n", safety->max_learning_rate * 100);
                    printf("  Max concepts:   %d\n", safety->max_concepts);
                    printf("  Max relations:  %d\n", safety->max_relations);
                    printf("  Recorded violations: %d\n", safety->violations);
                    printf("  Self-modify configured: %s\n",
                        safety->allow_self_modification ? "ON" : "OFF");
                    printf("  Network configured:     %s\n",
                        safety->allow_network_access ? "ON" : "OFF");
                    printf("  File-write configured:  %s\n",
                        safety->allow_file_write ? "ON" : "OFF");
                    printf("=========================================\n");
                }
                return 0;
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
                return 0;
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
                        fprintf(stderr,
                            "[AGI] I remembered the rule, but "
                                "the canonical record failed: %s\n", fact);
                    } else if (taught == KNOWLEDGE_TEACH_SAVE_FAILED) {
                        fprintf(stderr,
                            "[AGI] I could not save the rule: %s (held in "
                                "memory only; it will be lost on restart)\n", fact);
                    } else if (taught == KNOWLEDGE_TEACH_STORE_FULL) {
                        fprintf(stderr,
                            "[AGI] I cannot learn more right now "
                                "(the knowledge store is full): %s\n", fact);
                    } else {
                        printf("[AGI] Usage: teach: <condition> = <result>\n");
                    }
                }
                return 0;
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
                        /* One-shot: run cycles now so the queued
                         * question is answered in this invocation
                         * (drain happens on even cycles). */
                        cognition_cycle(cog);
                        cognition_cycle(cog);
                    } else {
                        printf("[AGI] Question queue is full; try again "
                               "after the next reason step.\n");
                    }
                } else {
                    printf("[AGI] Usage: ask: <subject> <predicate> <object>\n");
                }
                return 0;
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
                return 0;
            }

            if (strcmp(io->input, "model") == 0) {
                printf("[AGI] Language model provider: %s\n", agi_model_provider_id());
                return 0;
            }

            /* Lane AI production callers for caller-less slices. */
            if (strcmp(io->input, "self") == 0) {
                static KnowledgeBase kb;
                if (production_callers_build_self_knowledge(&kb) != 0) {
                    printf("[Self] Knowledge base build failed closed.\n");
                    return 0;
                }
                printf("[Self] self_map nodes=%zu edges=%zu "
                       "(tiers unclaimed: audit not compiled in)\n",
                       kb.node_count, kb.edge_count);
                /* Persisted world facts load as an import:
                 * PROPOSED-only (stored ACCEPTED downgrades,
                 * retracted stays retracted). A malformed file
                 * fails closed and is reported, never repaired. */
                int kb_loaded = kb_world_load(&kb, KB_WORLD_DEFAULT_PATH);
                printf("[Self] world_model facts proposed=%zu accepted=%zu "
                       "retracted=%zu (%s; none invented by this command)\n",
                       kb_world_count_status(&kb, KB_FACT_PROPOSED),
                       kb_world_count_status(&kb, KB_FACT_ACCEPTED),
                       kb_world_count_status(&kb, KB_FACT_RETRACTED),
                       kb_loaded == 1 ? "loaded from " KB_WORLD_DEFAULT_PATH
                       : kb_loaded == 0 ? "no persisted file yet"
                                        : "persisted file malformed, not loaded");
                for (size_t i = 0; i < kb.capability_count; ++i) {
                    const KbCapability* cap = &kb.capabilities[i];
                    printf("       capability %s level=%d evidence=%u limit: %s\n",
                           cap->name, (int)cap->level, cap->evidence,
                           cap->limit);
                }
                return 0;
            }

            if (strcmp(io->input, "rsi cycle") == 0) {
                RsiCycleCliReport rep;
                int rc = rsi_cycle_cli_run(&rep);
                if (!rep.ran) {
                    printf("[RSI] cycle unavailable on this platform "
                           "(OS sandbox unavailable; nothing run, "
                           "no shipped code modified).\n");
                } else {
                    printf("[RSI] cycle proposal=%d stage=%s kept=%d "
                           "applied=%d rolled_back=%d slot=%" PRId64
                           "->%" PRId64 " (synthetic scores, "
                           "in-process only, not persisted, no "
                           "shipped code modified)\n",
                           rep.result.proposal_id,
                           rsi_stage_name(rep.result.final_stage),
                           rep.kept, rep.result.applied,
                           rep.result.rolled_back,
                           rep.slot_before, rep.slot_after);
                }
                (void)rc;
                return 0;
            }
            /* Knowledge-base world facts across invocations.
             * Entry is PROPOSED-only; there is deliberately no
             * promote verb here (promotion needs a recorded basis
             * and its ruling, not a CLI flag). A malformed file
             * fails closed: nothing is added, queried, or
             * overwritten. */
            if (strcmp(io->input, "kb") == 0 ||
                strncmp(io->input, "kb ", 3) == 0) {
                static KnowledgeBase kb;
                kb_init(&kb);
                int loaded = kb_world_load(&kb, KB_WORLD_DEFAULT_PATH);
                if (loaded < 0) {
                    fprintf(stderr, "[KB] %s is malformed; refusing to "
                                    "read or overwrite it.\n",
                            KB_WORLD_DEFAULT_PATH);
                    return 0;
                }
                char verb[16], a[KB_NAME_MAX], b[KB_NAME_MAX];
                char c[KB_NAME_MAX], d[KB_NAME_MAX], extra = 0;
                int fields = sscanf(io->input, "kb %15s %47s %47s %47s %47s %c",
                                    verb, a, b, c, d, &extra);
                if (fields >= 4 && fields <= 5 &&
                    strcmp(verb, "add") == 0) {
                    uint32_t id = 0;
                    int rc = kb_world_add_fact(
                        &kb, a, b, c, fields == 5 ? d : "cli", 0.5,
                        NULL, 0, 0, &id);
                    if (rc == KB_ERR_DUPLICATE) {
                        printf("[KB] Already recorded (live fact): "
                               "%s %s %s\n", a, b, c);
                    } else if (rc != KB_OK) {
                        fprintf(stderr, "[KB] Fact rejected fail-closed "
                                        "(rc=%d); nothing saved.\n", rc);
                    } else if (kb_world_save(&kb, KB_WORLD_DEFAULT_PATH) != 0) {
                        fprintf(stderr, "[KB] Fact %lu recorded PROPOSED "
                                        "in memory only; save to %s "
                                        "failed, it will be lost on "
                                        "exit.\n",
                                (unsigned long)id, KB_WORLD_DEFAULT_PATH);
                    } else {
                        printf("[KB] Fact %lu recorded PROPOSED and "
                               "persisted to %s: %s %s %s\n",
                               (unsigned long)id, KB_WORLD_DEFAULT_PATH,
                               a, b, c);
                    }
                } else if (fields >= 1 && fields <= 3 &&
                           strcmp(verb, "query") == 0) {
                    uint32_t ids[KB_MAX_FACTS];
                    int total = kb_world_query(
                        &kb, fields >= 2 ? a : NULL,
                        fields >= 3 ? b : NULL, 0, ids, KB_MAX_FACTS);
                    if (total <= 0) {
                        printf("[KB] No matching world facts; "
                               "abstaining (absence is not negation).\n");
                    } else {
                        for (int i = 0; i < total; i++) {
                            const KbFact* fact = kb_world_fact(&kb, ids[i]);
                            printf("[KB] #%lu %s %s %s [%s, source=%s, "
                                   "confidence=%.2f]\n",
                                   (unsigned long)fact->id, fact->subject,
                                   fact->predicate, fact->object,
                                   fact->status == KB_FACT_RETRACTED
                                       ? "RETRACTED" : "PROPOSED",
                                   fact->source, fact->confidence);
                        }
                    }
                } else if (fields == 2 && strcmp(verb, "retract") == 0) {
                    char* end = NULL;
                    unsigned long id = strtoul(a, &end, 10);
                    if (!end || *end != '\0' || id == 0 ||
                        id > UINT32_MAX ||
                        kb_world_retract(&kb, (uint32_t)id) != KB_OK) {
                        fprintf(stderr, "[KB] Retract rejected "
                                        "fail-closed; nothing saved.\n");
                    } else if (kb_world_save(&kb, KB_WORLD_DEFAULT_PATH) != 0) {
                        fprintf(stderr, "[KB] Fact %lu retracted in "
                                        "memory only; save failed.\n", id);
                    } else {
                        printf("[KB] Fact %lu RETRACTED and persisted "
                               "(retained, never resurrected by load).\n",
                               id);
                    }
                } else {
                    printf("[KB] Usage: kb add <subject> <predicate> "
                           "<object> [source] | kb query [subject] "
                           "[predicate] | kb retract <id>\n");
                }
                return 0;
            }

            if (strcmp(io->input, "rsi status") == 0) {
                RsiLoop* loop = production_callers_rsi_loop();
                printf("[RSI] proposals=%d ledger=%d "
                       "(record-keeping only; promotion integrates "
                       "no code, state is in-process)\n",
                       loop->proposal_count,
                       rsi_loop_ledger_count(loop));
                return 0;
            }
            if (strncmp(io->input, "rsi propose ", 12) == 0) {
                char target[RSI_LOOP_TARGET_MAX];
                char digest[RSI_LOOP_DIGEST_MAX];
                double min_gain = 0;
                int max_regressions = 0, min_samples = 0;
                char extra = 0;
                if (sscanf(io->input + 12, "%47s %79s %lf %d %d %c",
                           target, digest, &min_gain, &max_regressions,
                           &min_samples, &extra) == 5) {
                    RsiBar bar = {min_gain, max_regressions, min_samples, 1};
                    int id = rsi_loop_propose(
                        production_callers_rsi_loop(), 0, target, digest,
                        &bar);
                    if (id > 0)
                        printf("[RSI] Proposal %d recorded at stage %s "
                               "with pre-registered bar (in-process "
                               "only, nothing executed).\n",
                               id, rsi_stage_name(RSI_STAGE_PROPOSED));
                    else
                        printf("[RSI] Proposal rejected fail-closed.\n");
                } else {
                    printf("[RSI] Usage: rsi propose <target> <digest> "
                           "<min_gain> <max_regressions> <min_samples>\n");
                }
                return 0;
            }

            if (strcmp(io->input, "platonic check") == 0) {
                double mean_cos = 0, min_cos = 0;
                if (production_callers_platonic_selfcheck(&mean_cos,
                                                          &min_cos) == 0)
                    printf("[Platonic] synthetic-anchor alignment "
                           "mean_cosine=%.6f min_cosine=%.6f "
                           "(machinery check only; no external model "
                           "space claimed)\n", mean_cos, min_cos);
                else
                    printf("[Platonic] Self-check failed closed.\n");
                return 0;
            }

            if (strncmp(io->input, "spatial ", 8) == 0) {
                char op[16];
                long x = 0, y = 0, z = 0;
                long delta = 0;
                char extra = 0;
                int fields = sscanf(io->input + 8, "%15s %ld %ld %ld %ld %c",
                                    op, &x, &y, &z, &delta, &extra);
                int in_range = x >= SPATIAL_CELL_MIN && x <= SPATIAL_CELL_MAX &&
                               y >= SPATIAL_CELL_MIN && y <= SPATIAL_CELL_MAX &&
                               z >= SPATIAL_CELL_MIN && z <= SPATIAL_CELL_MAX;
                if (!in_range ||
                    !((strcmp(op, "query") == 0 && fields == 4) ||
                      (strcmp(op, "observe") == 0 && fields == 5 &&
                       delta >= -100000 && delta <= 100000))) {
                    printf("[Spatial] Usage: spatial query <x> <y> <z> | "
                           "spatial observe <x> <y> <z> <log_odds_q>\n");
                    return 0;
                }
                SpatialCell cell = {(int32_t)x, (int32_t)y, (int32_t)z};
                SpatialOccupancy occupancy = SPATIAL_UNKNOWN;
                int rc = strcmp(op, "observe") == 0
                             ? production_callers_spatial_observe(
                                   production_callers_spatial_grid(), cell,
                                   (int)delta, &occupancy)
                             : production_callers_spatial_query(
                                   production_callers_spatial_grid(), cell,
                                   &occupancy);
                if (rc < 0) {
                    printf("[Spatial] Rejected fail-closed.\n");
                } else if (rc == 1 || occupancy == SPATIAL_UNKNOWN) {
                    printf("[Spatial] abstained: cell (%ld,%ld,%ld) is "
                           "unknown (not free); no observation invented.\n",
                           x, y, z);
                } else {
                    printf("[Spatial] cell (%ld,%ld,%ld) %s "
                           "(explicit evidence, in-process only).\n",
                           x, y, z,
                           occupancy == SPATIAL_OCCUPIED ? "occupied" : "free");
                }
                return 0;
            }

            if (strcmp(io->input, "ground") == 0) {
                /* Semantic typed-TX pair: sensors publishes
                 * observation frames, world_model validates and
                 * grounds them PROPOSED in the harness store. */
                const KnowledgeBase* kb = harness_knowledge_base();
                size_t facts_before = kb ? kb->fact_count : 0;
                SemanticTxObservationCounters before =
                    *semantic_tx_observation_counters();
                int published = 0, unavailable = 0;
                if (production_callers_publish_semantic_observations(
                        &published, &unavailable) != 0) {
                    printf("[Ground] Sensor grounding failed "
                           "closed.\n");
                    return 0;
                }
                for (int round = 0; round < 64; round++) {
                    if (kernel_poll_once(0) != 0) break;
                }
                const SemanticTxObservationCounters* after =
                    semantic_tx_observation_counters();
                printf("[Ground] published=%d grounded=%llu "
                       "duplicates=%llu rejected=%llu "
                       "unavailable=%d (semantic TX sensors -> "
                       "world_model; PROPOSED only, in-process, "
                       "nothing accepted or persisted)\n",
                       published,
                       (unsigned long long)(after->consumed -
                                            before.consumed),
                       (unsigned long long)(after->duplicates -
                                            before.duplicates),
                       (unsigned long long)(
                           (after->rejected_malformed -
                            before.rejected_malformed) +
                           (after->rejected_version -
                            before.rejected_version) +
                           (after->rejected_replay -
                            before.rejected_replay) +
                           (after->rejected_unbound -
                            before.rejected_unbound) +
                           (after->rejected_grounding -
                            before.rejected_grounding)),
                       unavailable);
                kb = harness_knowledge_base();
                if (kb) {
                    for (size_t i = facts_before;
                         i < kb->fact_count; ++i) {
                        const KbFact* f = &kb->facts[i];
                        printf("       #%u %s %s %s (source %s, "
                               "confidence %.2f, PROPOSED)\n",
                               f->id, f->subject, f->predicate,
                               f->object, f->source, f->confidence);
                    }
                }
                return 0;
            }

            if (strcmp(io->input, "health") == 0) {
                struct timespec ts;
                uint64_t now_ms = 0;
                if (timespec_get(&ts, TIME_UTC) == TIME_UTC)
                    now_ms = (uint64_t)ts.tv_sec * 1000u +
                             (uint64_t)ts.tv_nsec / 1000000u;
                ProductionHealthReport report;
                if (production_callers_health_report(now_ms, &report) != 0) {
                    printf("[Health] Report failed closed.\n");
                } else {
                    printf("[Health] components=%zu healthy=%zu "
                           "stale_or_failed=%zu diagnostics=%zu dropped=%llu "
                           "latest_severity=%d latest_code=%d "
                           "(observed in-process only)\n",
                           report.components, report.healthy,
                           report.stale_or_failed,
                           report.diagnostics_records,
                           (unsigned long long)report.diagnostics_dropped,
                           (int)report.latest_severity, report.latest_code);
                }
                return 0;
            }

            if (strcmp(io->input, "eval run") == 0 ||
                strncmp(io->input, "eval run ", 9) == 0) {
                /* Production caller for the combined eval corpus.
                 * Without --answers the reasoning provider answers
                 * a structured yes/no prompt only when the consult
                 * verifies the claim (or its explicit negation)
                 * from ACCEPTED assertions; everything else
                 * abstains -- counted, in the denominator, never
                 * fabricated, and absence is never a "no". With
                 * --answers, operator-supplied answers are scored
                 * exact-match and missing answers abstain. Either
                 * way this establishes no generalization. */
                static EvalRunnerAnswerSet answers;
                static EvalAnswerContext answer_ctx;
                EvalRunnerResult eval_result;
                const char* answers_path = NULL;
                char path[256];
                char extra = 0;
                int status;
                if (strcmp(io->input, "eval run") != 0) {
                    if (sscanf(io->input + 9, "--answers %255s %c",
                               path, &extra) != 1) {
                        printf("[Eval] Usage: eval run "
                               "[--answers <path>]\n");
                        return 1;
                    }
                    answers_path = path;
                }
                if (answers_path) {
                    if (eval_runner_load_answers(answers_path,
                                                 &answers) != 0) {
                        printf("[Eval] Answer file rejected "
                               "fail-closed: %s\n", answers_path);
                        return 1;
                    }
                    status = eval_runner_run_combined_answers(
                        answers.entries, answers.count, 1000, 1000,
                        &eval_result);
                } else {
                    eval_answer_init(&answer_ctx,
                                     reasoning_module_state());
                    status = eval_runner_run_combined(
                        eval_answer_reasoning, &answer_ctx, 1000,
                        1000, &eval_result);
                }
                if (status != 0) {
                    printf("[Eval] Run rejected fail-closed "
                           "(unknown, duplicate, or non-held-out "
                           "answer id).\n");
                    return 1;
                }
                printf("[Eval] combined corpus families=%d cases=%d "
                       "held_out=%d synthetic_heldout=%d "
                       "real_heldout=%d digest=%s\n",
                       eval_result.stats.families,
                       eval_result.stats.cases,
                       eval_result.report.held_out,
                       eval_result.report.synthetic_heldout,
                       eval_result.report.real_heldout,
                       eval_result.heldout_digest);
                if (!answers_path)
                    printf("[Eval] reasoning provider (ACCEPTED-only "
                           "consult): parsed=%d consulted=%d "
                           "answered_yes=%d answered_no=%d "
                           "abstained=%d; unverified claims abstain, "
                           "absence is never a \"no\".\n",
                           answer_ctx.parsed, answer_ctx.consulted,
                           answer_ctx.answered_yes,
                           answer_ctx.answered_no,
                           answer_ctx.abstained);
                printf("[Eval] answered=%d abstained=%d missing=%d "
                       "continuous_permille=%d "
                       "threshold_pass=%d/%d "
                       "threshold_rate_permille=%d leakage=%lu\n",
                       eval_result.report.answered,
                       eval_result.report.abstained,
                       eval_result.report.missing,
                       eval_result.report.continuous_permille,
                       eval_result.report.threshold_pass,
                       eval_result.report.held_out,
                       eval_result.report.threshold_rate_permille,
                       eval_result.report.leakage_count);
                for (int i = 0; i < eval_result.family_count; i++) {
                    const EvalCorpusFamilyReport* fam =
                        &eval_result.families[i];
                    printf("       family %s held_out=%d answered=%d "
                           "abstained=%d continuous_permille=%d "
                           "floor_permille=%d floor_met=%d "
                           "synthetic_heldout=%d real_heldout=%d\n",
                           eval_result.family_names[i], fam->held_out,
                           fam->answered, fam->abstained,
                           fam->continuous_permille, fam->floor_permille,
                           fam->floor_met, fam->synthetic_heldout,
                           fam->real_heldout);
                }
                printf("[Eval] verdict=%s (threshold 1000 permille, "
                       "per-family floors; abstentions counted in "
                       "the denominator). Synthetic + famous "
                       "public-domain cases: no generalization "
                       "claim, not capability evidence.\n",
                       eval_result.report.verdict_pass ? "PASS"
                                                       : "FAIL");
                return 0;
            }

            if (strncmp(io->input, "experiment ", 11) == 0) {
                char subj[64], pred[32], obj[64], bits[1001];
                char extra = 0;
                if (sscanf(io->input + 11, "%63s %31s %63s %1000s %c",
                           subj, pred, obj, bits, &extra) == 4) {
                    ProductionCallersExperimentReport rep;
                    if (production_callers_run_active_experiment(
                            subj, pred, obj, bits, &rep) == 0) {
                        const char* verdict =
                            rep.verdict == EXPERIMENT_RUNNER_SUPPORTED
                                ? "supported"
                            : rep.verdict == EXPERIMENT_RUNNER_REFUTED
                                ? "refuted" : "inconclusive";
                        printf("[Experiment] seeded=%d candidate=%d "
                               "run=%d trials=%d successes=%d "
                               "verdict=%s posterior=%.3f "
                               "wilson=[%.3f,%.3f] belief=%.3f %s\n",
                               rep.seeded, rep.candidate_id, rep.run_id,
                               rep.trials, rep.successes, verdict,
                               (double)rep.posterior,
                               (double)rep.wilson_low,
                               (double)rep.wilson_high,
                               (double)rep.belief_after,
                               rep.abstained
                                   ? "(abstained; no assertion written)"
                                   : "(result PROPOSED-only, "
                                     "nothing accepted)");
                    } else {
                        printf("[Experiment] Rejected fail-closed.\n");
                    }
                } else {
                    printf("[Experiment] Usage: experiment <subject> "
                           "<predicate> <object> <0/1 outcomes>\n");
                }
                return 0;
            }

            if (strcmp(io->input, "goals") == 0) {
                static GoalRecordSet canonical;
                if (production_callers_canonical_goals(cog, &canonical) != 0) {
                    printf("[AGI] Canonical goal migration failed closed.\n");
                    return 0;
                }
                printf("[AGI] Canonical goals: %d record(s), "
                       "%d merged duplicate(s), %d status conflict(s)\n",
                       canonical.count, canonical.merged_duplicates,
                       canonical.conflicts);
                for (int i = 0; i < canonical.count; i++) {
                    const GoalRecord* rec = &canonical.records[i];
                    printf("       %s (priority %.0f%%, sources=%u%s)\n",
                           rec->text, rec->priority * 100, rec->sources,
                           rec->status_conflict ? ", status conflict" : "");
                }
                return 0;
            }

            /* Substrate callers: caller-supplied inputs only,
             * in-process, nothing promoted or persisted. */
            if (strncmp(io->input, "hypothesis evaluate ", 20) == 0) {
                SubstrateHypothesisResult result;
                if (substrate_callers_hypothesis_evaluate(
                        io->input + 20, &result) == 0)
                    printf("[Hypothesis] status=%s supports=%.3f "
                           "refutes=%.3f evidence=%zu (caller-supplied "
                           "weights only; not knowledge, nothing "
                           "promoted or persisted)\n",
                           substrate_callers_hypothesis_status_name(
                               result.status),
                           result.support_weight, result.refute_weight,
                           result.evidence_count);
                else
                    printf("[Hypothesis] Usage: hypothesis evaluate "
                           "<supports 0..1> <refutes 0..1> "
                           "<statement...>; rejected fail-closed.\n");
                return 0;
            }

            if (strncmp(io->input, "learning-evaluator ", 19) == 0) {
                SubstrateLearningResult result;
                if (substrate_callers_learning_evaluate(
                        io->input + 19, &result) == 0)
                    printf("[LearningEvaluator] decision=%s "
                           "mean_delta=%.6f samples=%zu "
                           "(caller-supplied pairs only; nothing "
                           "promoted)\n",
                           substrate_callers_learning_decision_name(
                               result.decision),
                           result.mean_delta, result.samples);
                else
                    printf("[LearningEvaluator] Usage: "
                           "learning-evaluator <min_samples> "
                           "<min_improvement> <max_regression> "
                           "<baseline:candidate>...; rejected "
                           "fail-closed.\n");
                return 0;
            }

            if (strncmp(io->input, "reflex ", 7) == 0) {
                char response[256];
                int matched = substrate_callers_reflex(
                    io->input + 7, response, sizeof(response));
                if (matched > 0)
                    printf("[Reflex] %s (canned pattern match; "
                           "not knowledge)\n", response);
                else if (matched == 0)
                    printf("[Reflex] no pattern matched "
                           "(abstained).\n");
                else
                    printf("[Reflex] Usage: reflex <text...>; "
                           "rejected fail-closed.\n");
                return 0;
            }

            if (strcmp(io->input, "consolidate") == 0) {
                static McReport report;
                EpisodicMemoryState* em = episodic_memory_module_state();
                if (!em || production_callers_consolidate_episodes(
                               em, (int64_t)time(NULL), &report) != 0) {
                    printf("[Consolidate] Failed closed; nothing "
                           "deleted or written.\n");
                    return 0;
                }
                printf("[Consolidate] input=%d candidates=%d "
                       "candidate_members=%d forgotten=%d retained=%d "
                       "protected=%d (report only; candidates "
                       "PROPOSED, nothing deleted or accepted)\n",
                       report.input_count, report.candidate_count,
                       report.candidate_member_count,
                       report.forgotten_count, report.retained_count,
                       report.protected_count);
                for (int i = 0; i < report.candidate_count; i++) {
                    const McCandidate* c = &report.candidates[i];
                    printf("       PROPOSED confidence=%d/1000 "
                           "members=%d sources=%d: %s\n",
                           c->confidence_milli, c->member_count,
                           c->distinct_sources,
                           c->representative_text);
                }
                for (int i = 0; i < report.forgotten_count; i++) {
                    const McTombstone* t = &report.tombstones[i];
                    printf("       tombstone episode=%u reason=%s "
                           "effective=%d/1000 (retained record, "
                           "not deleted by this command)\n",
                           t->episode_id, t->reason,
                           t->effective_milli);
                }
                return 0;
            }

            if (strncmp(io->input, "predict ", 8) == 0) {
                char focus[48];
                char word[16];
                int index = -1, occurred = -1;
                char extra = 0;
                int fields = sscanf(io->input + 8, "%47s %15s %d %d %c",
                                    focus, word, &index, &occurred,
                                    &extra);
                static WorldModelState wm;
                int registered = 0;
                if ((fields != 1 && fields != 4) ||
                    (fields == 4 && strcmp(word, "score") != 0)) {
                    printf("[Predict] Usage: predict <focus> "
                           "[score <index> <0|1>]\n");
                    return 0;
                }
                if (production_callers_world_predict(
                        cog, focus, &wm, &registered) != 0) {
                    printf("[Predict] Abstain: '%s' is not an "
                           "observed relation endpoint; no "
                           "prediction fabricated.\n", focus);
                    return 0;
                }
                if (registered == 0) {
                    printf("[Predict] Abstain: no direct 'causes' "
                           "relation from '%s' in live relations.\n",
                           focus);
                    return 0;
                }
                for (int i = 0; i < wm.prediction_count; i++) {
                    const WorldPrediction* pr = &wm.predictions[i];
                    printf("[Predict] %d: %s causes %s "
                           "confidence=%.3f (record, not an "
                           "observed fact)\n",
                           i, pr->focus, pr->predicted,
                           (double)pr->confidence);
                }
                if (fields == 4) {
                    if (world_model_score_prediction(&wm, index,
                                                     occurred) != 0) {
                        printf("[Predict] Score rejected "
                               "fail-closed (index/outcome).\n");
                        return 0;
                    }
                    printf("[Predict] scored index=%d occurred=%d "
                           "brier=%.6f over %d scored "
                           "(caller-supplied outcome, in-process "
                           "only)\n",
                           index, occurred,
                           (double)world_model_brier_score(&wm),
                           wm.scored_prediction_count);
                } else {
                    printf("[Predict] unscored: no outcome "
                           "supplied, brier unclaimed.\n");
                }
                return 0;
            }

            if (strcmp(io->input, "homeostasis") == 0) {
                static HomeostasisWatchdogFeeder feeder;
                HomeostasisWatchdogFeedingConfig cfg;
                HomeostasisWatchdogFeedReport rep;
                homeostasis_watchdog_feeding_default_config(&cfg);
                sensors_init(sensors_module_state());
                int64_t now = clock_now_ms();
                if (homeostasis_watchdog_feeding_init(&feeder, &cfg, now) != 0 ||
                    homeostasis_watchdog_feeding_sample_builtin_sensors(
                        &feeder, now, &rep) != 0) {
                    printf("[Homeostasis] Measured feeding failed closed.\n");
                    return 0;
                }
                printf("[Homeostasis] queue=%.6g fed=%d correction=%.6g "
                       "drops=%.6g fed=%d correction=%.6g "
                       "unavailable=%d rejected=%d expired_watches=%d "
                       "(measured built-ins only; corrections are "
                       "recommendations, nothing actuated)\n",
                       rep.queue_value, rep.fed_queue, rep.queue_correction,
                       rep.drops_value, rep.fed_drops, rep.drops_correction,
                       rep.unavailable, rep.rejected, rep.expired_watches);
                return 0;
            }

            if (strcmp(io->input, "emergence") == 0) {
                /* Lane AY: measured production emergence +
                 * self-assembly yield over live records.
                 * Candidate only; emergence never claimed. */
                const Assembly* store = harness_assembly();
                static EmergenceYieldReport rep;
                int rc = store ? emergence_yield_measure(
                                     store, router_module_state(),
                                     NULL, &rep)
                               : EMERGENCE_YIELD_ERR_INVALID;
                if (rc == EMERGENCE_YIELD_ERR_INVALID) {
                    printf("[Emergence] Measurement failed "
                           "closed.\n");
                } else if (rc == EMERGENCE_YIELD_ABSTAINED) {
                    printf("[Emergence] abstained: nodes=%zu "
                           "formed=%lu stable=%zu "
                           "yield_per_mille=%u (too little "
                           "interacting structure to measure; "
                           "no score invented)\n",
                           rep.assembly.nodes, rep.assembly.formed,
                           rep.assembly.stable,
                           rep.assembly.yield_per_mille);
                } else {
                    printf("[Emergence] nodes=%zu bonds=%zu "
                           "stable=%zu formed=%lu dissolved=%lu "
                           "yield_per_mille=%u "
                           "crossover_density=%d giant=%d "
                           "continuous=%d delta=%d twin=%d "
                           "null_continuous=%d null_margin=%d "
                           "candidate=%d members=%zu "
                           "(candidate only, emergence not "
                           "claimed; sandbox+held-out gates "
                           "still apply, nothing promoted or "
                           "accepted)\n",
                           rep.population.nodes,
                           rep.population.bond_edges,
                           rep.population.stable_bonds,
                           rep.assembly.formed,
                           rep.assembly.dissolved,
                           rep.assembly.yield_per_mille,
                           rep.crossover_density_per_mille,
                           rep.giant_fraction_per_mille,
                           rep.continuous_score_per_mille,
                           rep.continuous_delta_per_mille,
                           rep.threshold_twin_score_per_mille,
                           rep.null_continuous_score_per_mille,
                           rep.null_margin_per_mille,
                           rep.candidate_found,
                           rep.seed.member_count);
                }
                return 0;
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
                return 0;
            }

            if (strcmp(io->input, "beliefs") == 0) {
                printf("[AGI] Current hypotheses and observed relations (not verified beliefs):\n");
                int shown = 0;
                for (int i = 0; i < cog->hypo_count && i < MAX_HYPOS; i++) {
                    const Hypothesis* hypothesis = &cog->hypotheses[i];
                    printf("       Hypothesis: %s (confidence "
                        "%.0f%%, support %d, contradictions %d)\n",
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
                return 0;
            }

            if (strcmp(io->input, "drives") == 0) {
                printf("[AGI] Available motivational indicators "
                    "(limited; not a complete drive model):\n");
                printf("       Curiosity: %.0f%%\n", cog->curiosity_level * 100);
                printf("       Feedback response: %.0f%%\n",
                       cognition_get_appreciation(cog) * 100);
                return 0;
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
                return 0;
            }

            if (strcmp(io->input, "wm") == 0) {
                WorkingMemory* wm = working_memory_module_state();
                printf("[AGI] Working memory (%d/%d chunks, %.0f%% load):\n",
                       wm_count(wm), WM_MAX_CHUNKS, wm_get_load(wm) * 100);
                for (int i = 0; i < (wm ? wm->chunk_count : 0); i++) {
                    printf("       [%.0f%%] %s\n", wm->chunks[i].activation * 100,
                        wm->chunks[i].name);
                }
                return 0;
            }

            if (strcmp(io->input, "episodic") == 0) {
                EpisodicMemoryState* em = episodic_memory_module_state();
                printf("[AGI] Episodic memory: %d episodes, %d recalls, %d consolidated\n",
                       episodic_memory_count(em),
                       em ? em->total_recalls : 0,
                       em ? em->consolidated_count : 0);
                return 0;
            }

            if (strcmp(io->input, "counterfactuals") == 0) {
                CounterFactualState* cs = counter_factual_module_state();
                printf("[AGI] CounterFactuals: %d generated, %d useful (utility: %.0f%%)\n",
                       counter_factual_count(cs),
                       cs ? cs->useful_count : 0,
                       counter_factual_get_utility(cs) * 100);
                for (int i = 0; i < (cs ? cs->scenario_count : 0) && i < 5; i++) {
                    printf("       [%.0f%%] %s\n", cs->scenarios[i].confidence * 100,
                        cs->scenarios[i].antecedent);
                }
                return 0;
            }

            if (strcmp(io->input, "attention") == 0) {
                AttentionState* attn = attention_module_state();
                printf("[AGI] Attention: span=%.0f%%, focus=%s, shifts=%d\n",
                       attention_get_current(attn) * 100,
                       (attn && attn->current_focus >= 0) ? attn->items[attn->current_focus].target
                           : "none",
                       attn ? attn->total_shifts : 0);
                for (int i = 0; i < (attn ? attn->item_count : 0); i++) {
                    printf("       [S=%.0f%% N=%.0f%% R=%.0f%%] %s\n",
                           attn->items[i].salience * 100,
                           attn->items[i].novelty * 100,
                           attn->items[i].relevance * 100,
                           attn->items[i].target);
                }
                return 0;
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
                return 0;
            }

            if (strcmp(io->input, "run_tests") == 0) {
                tests_register_all();
                TestState* ts = test_module_state();
                test_run_all(ts);
                return 0;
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
                return 0;
            }

            if (strcmp(io->input, "load") == 0) {
                StatePersistenceReport report;
                if (state_manager_reload(&app_state, &report) == 0) {
                    printf("[AGI] Application state loaded (stores=0x%02x, "
                        "missing=0x%02x, warnings=0x%02x).\n",
                           (unsigned int)report.loaded_mask,
                           (unsigned int)report.missing_mask,
                           (unsigned int)report.warning_mask);
                } else {
                    fprintf(stderr, "[AGI] Load incomplete (failed stores=0x%02x).\n",
                            (unsigned int)report.failed_mask);
                }
                return 0;
            }

            /* Milestone C, Stage D (design §5): forget one verbatim
             * memory item by slot. This is the only deletion Stage D
             * authorizes from a one-shot command, and only for verbatim memory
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
                return 0;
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
                return 0;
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
                return 0;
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
                return 0;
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
                return 0;
            }

            if (strcmp(io->input, "curiosity") == 0) {
                curiosity_state* cs = curiosity_get();
                printf("[AGI] Curiosity: drive=%.0f%%, "
                    "novelty_seek=%.0f%%, Q=%d, K=%d, UCB_options=%d\n",
                       cs ? cs->drive_level * 100 : 0,
                       cs ? cs->novelty_seek * 100 : 0,
                       cs ? cs->questions_asked : 0,
                       cs ? cs->knowledge_gained : 0,
                       cs ? cs->known_count : 0);
                return 0;
            }

            if (strncmp(io->input, "recall ", 7) == 0) {
                const char* query = io->input + 7;
                char result[512];
                int count = cognition_episodic_recall(cog, query, result, sizeof(result));
                if (count > 0) {
                    printf("[AGI] Recalled %d episodes:\n%s", count, result);
                } else {
                    MemoryItem* remembered = memory_retrieve(memory_module_state(), query);
                    if (remembered) {
                        printf("[AGI] Persistent memory: %s\n", remembered->content);
                        /* Semantic TX memory -> reasoning: the
                         * recalled item is published for reasoning
                         * to record as an unverified hypothesis at
                         * neutral confidence. Importance and any
                         * cited assertion id are audit/provenance,
                         * not truth; nothing is verified, accepted,
                         * or promoted. Publish refusal (overlong
                         * content, nodes not joined) is counted
                         * there and changes nothing here. */
                        SemanticTxRecallCounters recall_before =
                            *semantic_tx_recall_counters();
                        (void)semantic_tx_recall_publish(
                            remembered->content,
                            remembered->type == MEMORY_LTM
                                ? SEMANTIC_TX_RECALL_KIND_LTM
                                : SEMANTIC_TX_RECALL_KIND_STM,
                            remembered->importance,
                            remembered->timestamp,
                            remembered->access_count,
                            remembered->source_assertion_id);
                        for (int round = 0; round < 64; round++) {
                            if (kernel_poll_once(0) != 0) break;
                        }
                        const SemanticTxRecallCounters* recall_after =
                            semantic_tx_recall_counters();
                        if (recall_after->hypotheses_created >
                            recall_before.hypotheses_created) {
                            printf("[AGI] Recalled item sent memory -> "
                                   "reasoning as an unverified "
                                   "hypothesis (neutral confidence, "
                                   "nothing accepted).\n");
                        } else if (recall_after->duplicates >
                                   recall_before.duplicates) {
                            printf("[AGI] Recalled item already "
                                   "stands as an unverified "
                                   "hypothesis in reasoning.\n");
                        }
                    } else printf("[AGI] %s\n", result);
                }
                return 0;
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
                    printf("[AGI] Acquired skill '%s' at proficiency 10%%. "
                        "It improves only when scored outcomes name it.\n",
                           name);
                } else {
                    printf("[AGI] Could not acquire skill '%s' (the skill table is full).\n", name);
                }
                return 0;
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
                return 0;
            }

            if (strncmp(io->input, "perceive ", 9) != 0) {
                fprintf(stderr, "[AGI] Unknown command: %s\n"
                                "Run 'agi help' for one-shot commands.\n",
                        io->input);
                return 2;
            }
            /* Explicit perception, bus-routed above via io. No
             * free-text chat response is fabricated: print the
             * language module's actual output, or say plainly
             * that the line was perceived. */
            memmove(io->input, io->input + 9, strlen(io->input + 9) + 1);
            io->input_ready = 1;
            language_run(lang);
            meta_record_interaction(io->output);
            meta_tick();
            /* Score pending prediction before perceiving (sensor
             * path order), then perceive exactly once via the
             * io -> cognition typed TextObservation route (#246);
             * loud direct fallback, never both, never neither. */
            cognition_process_outcome(cog, io->input);
            {
                int cycles_before = cog->cycles;
                if (harness_post_text_observation(io->input) == 0) {
                    if (cog->cycles == cycles_before) {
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
            }
            if (io->output[0] != '\0')
                printf("[AGI] %s\n", io->output);
            else
                printf("[AGI] Perceived: %s\n", io->input);
            io->output[0] = '\0';
            return 0;
    }
}

static int verbose_requested(const AppCliRequest* request);
/* Production request/response caller: send one MSG_REQUEST to the
 * named module and await its correlated MSG_RESPONSE. A reply is
 * printed as text only when it is printable; binary reply
 * envelopes are reported by size, never dumped as fake text.
 * No correlated reply within the timeout is an abstention
 * (exit 3), distinct from an error (1) and usage failure (2):
 * the module may not reply, or may have rejected the payload —
 * either way no answer is invented and nothing is resent. */
static int execute_module_command(const AppCliRequest* request) {
    ModuleCommandResult result;
    int rc = module_command_send(request->module_name, request->command,
                                 request->timeout_ms, harness_pump_once,
                                 &result);
    if (rc < 0) {
        fprintf(stderr,
                "[Modules] command to '%s' could not be sent "
                "(unknown module or send failure).\n",
                request->module_name);
        return 1;
    }
    if (rc > 0) {
        printf("[Modules] abstained: no correlated reply from '%s' "
               "within %ld ms (corr %ju, mismatched %d, waited %ld ms).\n",
               request->module_name, request->timeout_ms,
               (uintmax_t)result.correlation_id,
               result.mismatched_replies, result.elapsed_ms);
        return 3;
    }
    size_t text_len = result.reply_size;
    if (text_len > 0 && result.reply[text_len - 1] == '\0') text_len--;
    int printable = text_len > 0;
    for (size_t i = 0; i < text_len; i++) {
        unsigned char c = (unsigned char)result.reply[i];
        if (c < 0x20 || c == 0x7f) printable = 0;
    }
    if (printable) {
        printf("[Modules] reply from '%s' (corr %ju): %.*s\n",
               request->module_name, (uintmax_t)result.correlation_id,
               (int)text_len, result.reply);
    } else {
        printf("[Modules] reply from '%s' (corr %ju): %zu bytes "
               "(binary envelope, not printed as text).\n",
               request->module_name, (uintmax_t)result.correlation_id,
               result.reply_size);
    }
    return 0;
}

static int execute_cli_command(const AppCliRequest* request,
                                const char* executable) {
    if (!request) return 2;

    switch (request->action) {
        case APP_CLI_HELP:
            app_cli_print_help(stdout, executable,
                request->help_topic[0] ? request->help_topic : NULL);
            return 0;

        case APP_CLI_VERSION:
            printf("AGI Kernel v%s\n", AGI_VERSION);
            return 0;

        case APP_CLI_STATUS:
            printf("Application: AGI Kernel v%s\n", AGI_VERSION);
            printf("Runtime: not started (read-only status command)\n");
            printf("Compiled module IDs: %d\n", MOD_COUNT);
            printf("Interface: one-shot commands (no interactive REPL)\n");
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
            if (module_alias_table_valid()) {
                printf("[Doctor] OK: module alias table valid "
                       "(%zu aliases resolve to canonical modules).\n",
                       module_alias_count());
            } else {
                fprintf(stderr, "[Doctor] FAIL: module alias table "
                                "is invalid.\n");
                config_ok = 0;
            }
            printf("[Doctor] OK: one-shot command interface is available.\n");
            printf("[Doctor] INFO: active model provider: %s.\n",
                   agi_model_provider_id());
            {
                ModuleServerStatus server;
                AgiUdpTransport udp;
                AgiUdpTransportStatus udp_status;
                module_server_status(&server);
                printf("[Doctor] INFO: module server declares %d modules; "
                       "registration %s in this read-only process "
                       "(%d registered here).\n",
                       server.declared_modules,
                       server.registration_attempted ? "was attempted"
                                                     : "not attempted",
                       server.registered_modules);
                /* Honest unavailable/auth reporting: initialize the
                 * transport record only. No socket is started and no
                 * datagram is sent or received by doctor. */
                if (agi_udp_transport_init(&udp) == AGI_OK) {
                    agi_udp_transport_status(&udp, &udp_status);
                    if (agi_udp_transport_require_authenticated(&udp) == AGI_OK &&
                        udp_status.provider_eligible &&
                        udp_status.kernel_ingress_eligible) {
                        printf("[Doctor] OK: Ethernet UDP transport is "
                               "authenticated and eligible.\n");
                    } else {
                        printf("[Doctor] NOT AVAILABLE: Ethernet UDP "
                               "transport (plain UDP is unauthenticated; "
                               "provider registration and kernel ingress "
                               "fail closed; no socket started).\n");
                    }
                    agi_udp_transport_stop(&udp);
                } else {
                    printf("[Doctor] NOT AVAILABLE: Ethernet UDP "
                           "transport record could not be initialized.\n");
                }
            }
            printf("[Doctor] NOT AVAILABLE: desktop and browser adapters are not implemented.\n");
            printf("[Doctor] NOT AVAILABLE: background service mode is not implemented.\n");
            printf("[Doctor] NOT AVAILABLE: external integration manager is not implemented.\n");
            for (size_t i = 0; i < placeholder_capability_count(); ++i) {
                const PlaceholderCapability* entry =
                    placeholder_capability_at(i);
                printf("[Doctor] NOT AVAILABLE: %s (%s) — %s; %s.\n",
                       entry->module, entry->capability, entry->reason,
                       entry->local_scope);
            }
            {
                AdapterRegistry adapters;
                if (production_callers_build_adapter_registry(
                        &adapters, stdin_sensory_adapter_invoke,
                        NULL) == 0) {
                    printf("[Doctor] OK: adapter registry holds %zu "
                           "built-in adapter(s): %s.\n",
                           adapters.count,
                           PRODUCTION_CALLERS_ADAPTER_STDIN);
                } else {
                    printf("[Doctor] FAIL: adapter registry unavailable.\n");
                    config_ok = 0;
                }
                char digest[72];
                if (production_callers_check_registry_integrity(
                        digest, sizeof(digest)) == 0) {
                    printf("[Doctor] OK: compiled module registry "
                           "digest registered and re-verified "
                           "in-process (%.19s...; no stored reference, "
                           "not authentication).\n", digest);
                } else {
                    printf("[Doctor] FAIL: module registry integrity "
                           "check failed.\n");
                    config_ok = 0;
                }
                char mode[32];
                double score = 0.0;
                if (production_callers_recommend_interface(
                        1, 1, mode, sizeof(mode), &score) == 0) {
                    printf("[Doctor] INFO: decision engine recommends "
                           "%s (implemented score %.2f; desktop and "
                           "background scored 0, not implemented).\n",
                           mode, score);
                } else {
                    printf("[Doctor] INFO: decision engine abstained: "
                           "no implemented interface mode.\n");
                }
            }
            return config_ok ? 0 : 1;
        }

        case APP_CLI_MODULES_LIST:
            printf("Compiled modules (%d):\n", MOD_COUNT);
            for (int i = 0; i < MOD_COUNT; ++i) {
                const char* canonical =
                    module_alias_resolve(module_port_names[i]);
                if (canonical)
                    printf("  %s (alias of %s)\n",
                           module_port_names[i], canonical);
                else
                    printf("  %s\n", module_port_names[i]);
            }
            return 0;

        case APP_CLI_MODULES_SHOW: {
            const char* name = request->command;
            const char* canonical = module_alias_resolve(name);
            if (canonical) {
                printf("%s: alias of canonical module %s\n",
                       name, canonical);
                return 0;
            }
            if (module_alias_is_canonical(name)) {
                printf("%s: canonical module; aliases:", name);
                for (size_t i = 0; i < module_alias_count(); ++i) {
                    const ModuleAlias* entry = module_alias_at(i);
                    if (entry && strcmp(entry->canonical, name) == 0)
                        printf(" %s", entry->alias);
                }
                printf("\n");
                return 0;
            }
            for (int i = 0; i < MOD_COUNT; ++i) {
                if (strcmp(module_port_names[i], name) == 0) {
                    printf("%s: compiled module, no alias mapping\n",
                           name);
                    return 0;
                }
            }
            fprintf(stderr, "[Modules] Unknown module: %s\n", name);
            return 1;
        }

        case APP_CLI_MODELS_LIST:
            printf("Active model provider: %s\n", agi_model_provider_id());
            printf("Model catalog and download commands are not implemented.\n");
            return 0;

        case APP_CLI_CONFIG_SHOW: {
            const char* configured = getenv("AGI_SENSOR_INTERVAL_MS");
            printf("Supported runtime configuration:\n");
            printf("  AGI_VERBOSE=%s (one-shot init/shutdown logs; default off)\n",
                   verbose_requested(request) ? "1" : "0");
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


/* Quiet one-shot output (merit audit 2026-12-29, ranked fix 2):
 * a one-shot command prints its result only. The banner, module
 * registration, init phases, and shutdown diagnostics (including
 * placeholder-default values) are stdout chatter around the result,
 * so stdout is redirected to the null device for those phases and
 * restored for the command itself. stderr is never redirected:
 * errors and warnings stay visible. --verbose/-v or AGI_VERBOSE=1
 * restores the full log; `agi run` is always loud. If redirection
 * fails, output stays loud rather than risk losing the result. */
static int quiet_saved_stdout_fd = -1;

static int quiet_stdout_begin(void) {
    if (quiet_saved_stdout_fd >= 0) return 0;
    fflush(stdout);
#ifdef _WIN32
    int saved = _dup(1);
    int null_fd = saved >= 0 ? _open("NUL", _O_WRONLY) : -1;
    int ok = null_fd >= 0 && _dup2(null_fd, 1) == 0;
#else
    int saved = dup(STDOUT_FILENO);
    int null_fd = saved >= 0 ? open("/dev/null", O_WRONLY) : -1;
    int ok = null_fd >= 0 && dup2(null_fd, STDOUT_FILENO) == STDOUT_FILENO;
#endif
    if (null_fd >= 0) {
#ifdef _WIN32
        _close(null_fd);
#else
        close(null_fd);
#endif
    }
    if (!ok) {
        if (saved >= 0) {
#ifdef _WIN32
            _close(saved);
#else
            close(saved);
#endif
        }
        return -1;
    }
    quiet_saved_stdout_fd = saved;
    return 0;
}

static void quiet_stdout_end(void) {
    if (quiet_saved_stdout_fd < 0) return;
    fflush(stdout);
#ifdef _WIN32
    (void)_dup2(quiet_saved_stdout_fd, 1);
    _close(quiet_saved_stdout_fd);
#else
    (void)dup2(quiet_saved_stdout_fd, STDOUT_FILENO);
    close(quiet_saved_stdout_fd);
#endif
    quiet_saved_stdout_fd = -1;
}

static int verbose_requested(const AppCliRequest* request) {
    if (request->verbose) return 1;
    const char* env = getenv("AGI_VERBOSE");
    return env && env[0] && strcmp(env, "0") != 0;
}

/* runtime_orchestrator components for `agi run`. */
static int runtime_sensors_start(void* context) {
    (void)context;
    return harness_start_periodic_sensors();
}
static void runtime_sensors_stop(void* context) {
    (void)context;
    harness_stop_periodic_sensors();
}
static int runtime_agency_start(void* context) {
    int* started = (int*)context;
    if (harness_start_periodic_agency() != 0) {
        fprintf(stderr, "[Main] Autonomous agency wakeup unavailable; "
                        "sensor runtime remains enabled.\n");
        *started = 0;
    } else {
        *started = 1;
    }
    return 0; /* non-fatal, as before the orchestrator wiring */
}
static void runtime_agency_stop(void* context) {
    int* started = (int*)context;
    if (*started) harness_stop_periodic_agency();
    *started = 0;
}
static int runtime_reactor_step(void* context) {
    (void)context;
    reactor_loop();
    return 0;
}

int main(int argc, char* argv[]) {
    AppCliRequest request;
    if (app_cli_parse(argc, argv, &request, stderr) != 0) {
        app_cli_print_help(stderr, argv[0], NULL);
        return 2;
    }
    if (request.action != APP_CLI_RUN &&
        request.action != APP_CLI_ONESHOT &&
        request.action != APP_CLI_MODULES_COMMAND) {
        return execute_cli_command(&request, argv[0]);
    }
    AppRuntimeMode mode = request.mode;
    int quiet = request.action == APP_CLI_ONESHOT &&
                !verbose_requested(&request);
    if (quiet) quiet = quiet_stdout_begin() == 0;

    printf("=========================================\n");
    printf("  AGI Kernel v%s\n", AGI_VERSION);
    printf("  Hurd-inspired Server Architecture\n");
    printf("=========================================\n\n");

    if (init_run() != 0) {
        quiet_stdout_end();
        fprintf(stderr, "[Main] Initialization failed!\n");
        return 1;
    }

    if (state_manager_bind(&app_state) != 0) {
        quiet_stdout_end();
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

    install_signal_handlers();

    int result = 0;
    if (request.action == APP_CLI_MODULES_COMMAND) {
        result = execute_module_command(&request);
    } else if (request.action == APP_CLI_ONESHOT) {
        quiet_stdout_end();
        result = execute_one_shot(request.command);
        if (quiet) quiet_stdout_begin();
    } else {
        if (mode == APP_RUNTIME_AUTONOMOUS) {
            world_init();
            object_library_init();
        }
        printf("\n[Kernel] Running (event-driven reactor loop)...\n");
        printf("[Kernel] Ctrl+C to stop.\n\n");
        /* Lifecycle through runtime_orchestrator: components start
         * in order, the reactor step blocks until a real mailbox
         * event or the next explicitly scheduled timer deadline
         * (no heartbeat sweep), and started components stop in
         * reverse order, including on startup failure. Agency
         * wakeup failure stays non-fatal, as before. */
        {
            static int agency_started;
            agency_started = 0;
            const SubstrateRuntimeComponent components[] = {
                {"periodic_sensors", NULL, runtime_sensors_start,
                 NULL, runtime_sensors_stop},
                {"periodic_agency", &agency_started,
                 runtime_agency_start, NULL, runtime_agency_stop},
                {"reactor", NULL, NULL, runtime_reactor_step, NULL},
            };
            const char *failed = NULL;
            if (substrate_callers_run_runtime(
                    components,
                    sizeof(components) / sizeof(components[0]),
                    &failed) != 0) {
                fprintf(stderr,
                        "[Main] Reactor startup refused: %s handler "
                        "or wiring is not ready.\n",
                        failed ? failed : "runtime");
                result = 1;
            }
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
    quiet_stdout_end();
    return result;
}
