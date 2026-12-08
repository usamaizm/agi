#include "cognitive_tests.h"
#include "attention.h"
#include "working_memory.h"
#include "episodic_memory.h"
#include "counter_factual.h"
#include "curiosity.h"
#include "cognition.h"
#include "think.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

static int test_attention_focus_and_shift(void) {
    AttentionState a;
    memset(&a, 0, sizeof(a));
    attention_init(&a);

    int idx = attention_focus(&a, "test_target", 0.8f);
    if (idx != 0) return 1;
    if (a.item_count != 1) return 2;
    if (strcmp(a.items[0].target, "test_target") != 0) return 3;
    if (a.items[0].priority != 0.8f) return 4;
    if (a.current_focus != 0) return 5;

    int shift = attention_shift(&a, "nonexistent");
    if (shift < 0) return 6;
    if (a.item_count != 2) return 7;

    shift = attention_shift(&a, "test_target");
    if (shift < 0) return 8;
    if (a.current_focus != 0) return 9;

    return 0;
}

static int test_attention_salience_computation(void) {
    AttentionState a;
    memset(&a, 0, sizeof(a));
    attention_init(&a);

    attention_bottom_up(&a, "stimulus", 0.9f, 0.8f);
    if (a.item_count != 1) return 1;

    attention_compute_salience(&a, 0);
    float s = a.items[0].salience;
    if (s < 0.4f || s > 1.0f) return 2;

    const char* spotlight[4];
    int sc = attention_get_spotlight(&a, spotlight, 4);
    if (sc < 0 || sc > 4) return 3;

    return 0;
}

static int test_attention_top_down_bottom_up(void) {
    AttentionState a;
    memset(&a, 0, sizeof(a));
    attention_init(&a);

    attention_bottom_up(&a, "novel_sound", 0.8f, 0.3f);
    if (a.items[0].mode != ATTN_BOTTOM_UP) return 1;

    attention_top_down(&a, "goal_task", 0.9f);
    if (a.item_count < 1) return 2;

    return 0;
}

static int test_wm_add_and_focus(void) {
    WorkingMemory wm;
    memset(&wm, 0, sizeof(wm));
    working_memory_init(&wm);

    int idx = wm_add_chunk(&wm, "concept_a", 0.6f);
    if (idx != 0) return 1;
    if (wm.chunk_count != 1) return 2;

    idx = wm_add_chunk(&wm, "concept_a", 0.6f);
    if (idx != 0) return 3;
    if (wm.chunks[0].activation <= 0.6f) return 4;

    int focus = wm_focus(&wm, "focused_item");
    if (focus < 0) return 5;
    if (wm.chunk_count != 2) return 6;

    return 0;
}

static int test_wm_capacity_and_eviction(void) {
    WorkingMemory wm;
    memset(&wm, 0, sizeof(wm));
    working_memory_init(&wm);

    for (int i = 0; i < WM_MAX_CHUNKS + 2; i++) {
        char name[32];
        snprintf(name, sizeof(name), "chunk_%d", i);
        float act = (i == 0) ? 0.01f : 0.6f;
        wm_add_chunk(&wm, name, act);
    }

    if (wm.chunk_count > WM_MAX_CHUNKS) return 1;

    return 0;
}

static int test_wm_phonological_loop(void) {
    WorkingMemory wm;
    memset(&wm, 0, sizeof(wm));
    working_memory_init(&wm);

    for (int i = 0; i < WM_PHONO_LOOP_SIZE + 1; i++) {
        char item[32];
        snprintf(item, sizeof(item), "phono_%d", i);
        wm_add_phonological(&wm, item);
    }

    if (wm.phono_count > WM_PHONO_LOOP_SIZE) return 1;
    if (wm.phono_count <= 0) return 2;

    return 0;
}

static int test_wm_visuospatial(void) {
    WorkingMemory wm;
    memset(&wm, 0, sizeof(wm));
    working_memory_init(&wm);

    wm_add_visuospatial(&wm, "shape_square");
    wm_add_visuospatial(&wm, "color_red");
    if (wm.visuo_count != 2) return 1;

    float load = wm_get_load(&wm);
    if (load < 0.0f || load > 1.0f) return 2;

    return 0;
}

static int test_wm_decay_and_rehearsal(void) {
    WorkingMemory wm;
    memset(&wm, 0, sizeof(wm));
    working_memory_init(&wm);

    wm_add_chunk(&wm, "decay_test", 0.8f);
    wm_decay(&wm);
    if (wm.chunks[0].activation >= 0.8f) return 1;
    if (wm.chunks[0].activation < 0.0f) return 2;

    wm_rehearse(&wm);
    if (wm.chunks[0].activation <= 0.0f) return 3;
    if (wm.last_rehearsal <= 0) return 4;

    return 0;
}

static int test_wm_chunk_items(void) {
    WorkingMemory wm;
    memset(&wm, 0, sizeof(wm));
    working_memory_init(&wm);

    wm_chunk_items(&wm, "parent", "child1", "child2", "child3");
    if (wm.chunk_count != 1) return 1;
    if (wm.chunks[0].sub_count != 3) return 2;

    wm_chunk_items(&wm, "parent2", NULL, NULL, NULL);
    if (wm.chunks[1].sub_count != 0) return 3;

    return 0;
}

static int test_episodic_record_and_count(void) {
    EpisodicMemoryState em;
    memset(&em, 0, sizeof(em));
    episodic_memory_init(&em);

    int id = episodic_memory_record(&em, "test", "observed event", 0.5f);
    if (id < 0) return 1;
    if (em.episode_count != 1) return 2;
    if (strcmp(em.episodes[0].event, "observed event") != 0) return 3;

    id = episodic_memory_record(&em, "test2", "second event", 0.8f);
    if (id <= 0) return 4;
    if (em.episode_count != 2) return 5;

    int c = episodic_memory_count(&em);
    if (c != 2) return 6;

    const EpisodicMemoryEntry* latest = episodic_memory_latest(&em);
    if (!latest) return 7;
    if (strcmp(latest->event, "second event") != 0) return 8;

    return 0;
}

static int test_episodic_recall_by_similarity(void) {
    EpisodicMemoryState em;
    memset(&em, 0, sizeof(em));
    episodic_memory_init(&em);

    episodic_memory_record(&em, "obsolete", "old event", 0.01f);
    int expected_id = episodic_memory_record(
        &em, "science", "gravity event test", 0.9f);
    episodic_memory_record(&em, "history", "rome fell", 0.7f);
    episodic_memory_forget(&em, 0.05f);

    if (em.episode_count != 2) return 90;

    int ids[8];
    int count = episodic_memory_recall_by_similarity(&em, "gravity", ids, 8);
    if (count < 1) return 1;

    /* Recall returns stable public IDs, not mutable array positions. */
    if (ids[0] != expected_id) return 2;
    const EpisodicMemoryEntry* entry = episodic_memory_get(&em, ids[0]);
    if (!entry) return 3;
    if (strcmp(entry->event, "gravity event test") != 0) return 4;

    return 0;
}

static int test_episodic_temporal_cluster(void) {
    EpisodicMemoryState em;
    memset(&em, 0, sizeof(em));
    episodic_memory_init(&em);

    episodic_memory_record(&em, "src1", "event one", 0.5f);
    episodic_memory_record(&em, "src2", "event two", 0.5f);

    int ids[8];
    int count = episodic_memory_recall_temporal_cluster(&em, 3600, ids, 8);
    if (count < 1) return 1;

    return 0;
}

static int test_episodic_consolidate_and_forget(void) {
    EpisodicMemoryState em;
    memset(&em, 0, sizeof(em));
    episodic_memory_init(&em);

    int keep_id = episodic_memory_record(&em, "src", "important event", 0.9f);
    episodic_memory_record(&em, "src", "trivial event", 0.01f);

    episodic_memory_consolidate(&em);

    episodic_memory_forget(&em, 0.05f);

    const EpisodicMemoryEntry* kept = episodic_memory_get(&em, keep_id);
    if (!kept) return 1;

    return 0;
}

static int test_episodic_replay(void) {
    EpisodicMemoryState em;
    memset(&em, 0, sizeof(em));
    episodic_memory_init(&em);

    episodic_memory_record(&em, "src", "memorable event", 0.8f);

    char out[256];
    int result = episodic_memory_replay(&em, out, sizeof(out));
    if (result != 1) return 1;
    if (strlen(out) == 0) return 2;
    if (em.total_recalls != 1) return 3;

    return 0;
}

static int test_episodic_full_capacity(void) {
    EpisodicMemoryState em;
    memset(&em, 0, sizeof(em));
    episodic_memory_init(&em);

    for (int i = 0; i < EPISODIC_MEMORY_MAX_EPISODES + 5; i++) {
        char event[64];
        snprintf(event, sizeof(event), "event_%d", i);
        episodic_memory_record(&em, "src", event, 0.5f);
    }

    if (em.episode_count > EPISODIC_MEMORY_MAX_EPISODES) return 1;
    if (em.episode_count != EPISODIC_MEMORY_MAX_EPISODES) return 2;

    return 0;
}

static int test_counter_factual_generate(void) {
    CounterFactualState cs;
    memset(&cs, 0, sizeof(cs));
    counter_factual_init(&cs);

    int idx = counter_factual_generate(&cs, "What if X?", "X happened", "X did not happen");
    if (idx < 0) return 1;
    if (cs.scenario_count != 1) return 2;
    if (strcmp(cs.scenarios[0].antecedent, "What if X?") != 0) return 3;
    if (cs.total_generated != 1) return 4;

    int dupe = counter_factual_generate(&cs, "What if X?", "X happened", "X did not happen");
    if (dupe != idx) return 5;

    return 0;
}

static int test_counter_factual_from_relation(void) {
    CounterFactualState cs;
    memset(&cs, 0, sizeof(cs));
    counter_factual_init(&cs);

    int idx = counter_factual_generate_from_relation(&cs, "rain", "wet_ground");
    if (idx < 0) return 1;
    if (cs.scenario_count != 1) return 2;

    return 0;
}

static int test_counter_factual_best_and_utility(void) {
    CounterFactualState cs;
    memset(&cs, 0, sizeof(cs));
    counter_factual_init(&cs);

    counter_factual_generate(&cs, "A?", "A", "not A");
    int util_idx = counter_factual_generate(&cs, "B?", "B", "not B");
    counter_factual_mark_useful(&cs, util_idx);

    const CounterFactual* best = counter_factual_get_best(&cs);
    if (!best) return 1;

    float utility = counter_factual_get_utility(&cs);
    if (utility <= 0.0f) return 2;

    if (cs.useful_count != 1) return 3;

    return 0;
}

static int test_counter_factual_imagine_alternatives(void) {
    CounterFactualState cs;
    memset(&cs, 0, sizeof(cs));
    counter_factual_init(&cs);

    counter_factual_imagine_alternatives(&cs, "the decision");
    if (cs.scenario_count != 1) return 1;

    return 0;
}

static int test_counter_factual_capacity(void) {
    CounterFactualState cs;
    memset(&cs, 0, sizeof(cs));
    counter_factual_init(&cs);

    for (int i = 0; i < COUNTER_FACTUAL_MAX_SCENARIOS + 3; i++) {
        char ant[64], act[64], img[64];
        snprintf(ant, sizeof(ant), "Q%d?", i);
        snprintf(act, sizeof(act), "A%d", i);
        snprintf(img, sizeof(img), "~A%d", i);
        counter_factual_generate(&cs, ant, act, img);
    }

    if (cs.scenario_count > COUNTER_FACTUAL_MAX_SCENARIOS) return 1;

    return 0;
}

static int test_curiosity_init_and_state(void) {
    curiosity_state cs;
    memset(&cs, 0, sizeof(cs));
    curiosity_init(&cs);

    if (cs.drive_level < 0.4f || cs.drive_level > 0.6f) return 1;
    if (cs.novelty_seek < 0.6f || cs.novelty_seek > 0.8f) return 2;
    if (cs.exploration_bias < 0.2f || cs.exploration_bias > 0.4f) return 3;
    if (cs.known_count != 0) return 4;

    return 0;
}

static int test_curiosity_register_and_ucb(void) {
    curiosity_state cs;
    memset(&cs, 0, sizeof(cs));
    curiosity_init(&cs);

    curiosity_register_option(&cs, "word_a");
    curiosity_register_option(&cs, "word_b");
    if (cs.known_count != 2) return 1;

    curiosity_register_option(&cs, "word_a");
    if (cs.known_count != 2) return 2;

    float ucb = curiosity_ucb_value(&cs, 0);
    if (ucb <= 0) return 3;

    return 0;
}

static int test_curiosity_select_ucb(void) {
    curiosity_state cs;
    memset(&cs, 0, sizeof(cs));
    curiosity_init(&cs);

    int sel = curiosity_select_ucb(&cs);
    if (sel >= 0) return 1;

    curiosity_register_option(&cs, "option_x");
    curiosity_register_option(&cs, "option_y");

    sel = curiosity_select_ucb(&cs);
    if (sel < 0 || sel >= cs.known_count) return 2;
    if (cs.total_exploration_steps < 1) return 3;

    return 0;
}

static int test_curiosity_update_reward(void) {
    curiosity_state cs;
    memset(&cs, 0, sizeof(cs));
    curiosity_init(&cs);

    curiosity_register_option(&cs, "test_word");
    curiosity_update_reward(&cs, "test_word", 0.5f);
    if (cs.known[0].total_reward != 0.5f) return 1;

    curiosity_update_reward(&cs, "new_word", 0.3f);
    if (cs.known_count != 2) return 2;
    if (cs.known[1].total_reward != 0.3f) return 3;

    return 0;
}

static int test_curiosity_learned_tick(void) {
    curiosity_state* cs = curiosity_get();
    memset(cs, 0, sizeof(curiosity_state));
    curiosity_init(cs);

    curiosity_learned("new_knowledge");
    if (cs->knowledge_gained != 1) return 1;
    if (cs->drive_level <= 0.5f) return 2;

    curiosity_tick();
    if (cs->info_gain_total <= 0) return 3;

    return 0;
}

static int test_edge_empty_inputs(void) {
    AttentionState a;
    memset(&a, 0, sizeof(a));
    attention_init(&a);

    if (attention_focus(NULL, "x", 0.5f) >= 0) return 1;
    if (attention_focus(&a, NULL, 0.5f) >= 0) return 2;
    if (attention_shift(NULL, "x") >= 0) return 3;
    if (attention_shift(&a, NULL) >= 0) return 4;
    attention_degrade(NULL, 0.5f);
    if (attention_select_next(NULL) >= 0) return 5;

    WorkingMemory wm;
    memset(&wm, 0, sizeof(wm));
    working_memory_init(&wm);

    if (wm_add_chunk(NULL, "x", 0.5f) >= 0) return 6;
    if (wm_add_chunk(&wm, NULL, 0.5f) >= 0) return 7;
    wm_decay(NULL);
    wm_rehearse(NULL);
    if (wm_get_most_active(NULL) != NULL) return 8;
    if (wm_get_most_active(&wm) != NULL) return 9;

    EpisodicMemoryState em;
    memset(&em, 0, sizeof(em));
    episodic_memory_init(&em);
    if (episodic_memory_record(NULL, "s", "e", 0.5f) >= 0) return 10;
    if (episodic_memory_record(&em, NULL, "e", 0.5f) >= 0) return 11;
    if (episodic_memory_record(&em, "s", NULL, 0.5f) >= 0) return 12;
    if (episodic_memory_recall_by_similarity(NULL, "q", NULL, 0) != 0) return 13;
    episodic_memory_consolidate(NULL);
    episodic_memory_forget(NULL, 0.5f);

    CounterFactualState cs;
    memset(&cs, 0, sizeof(cs));
    counter_factual_init(&cs);
    if (counter_factual_generate(NULL, "a", "b", "c") >= 0) return 14;
    if (counter_factual_generate(&cs, NULL, "b", "c") >= 0) return 15;
    if (counter_factual_get_best(NULL) != NULL) return 16;
    counter_factual_mark_useful(NULL, 0);
    if (counter_factual_count(NULL) != 0) return 17;

    if (curiosity_should_explore(NULL) != 0) return 18;

    return 0;
}


static int test_prediction_outcome_scoring(void) {
    Cognition c;
    memset(&c, 0, sizeof(c));
    cognition_init(&c);
    cognition_init(NULL);
    if (cognition_get_accuracy(&c) >= 0.0f) return 1;

    strcpy(c.last_prediction, "If rain then wet");
    c.prediction_pending = true;
    cognition_record_prediction_outcome(&c, "If rain then wet", true);
    if (c.prediction_pending || c.predictions_scored != 1 ||
        c.predictions_correct != 1 || cognition_get_accuracy(&c) != 1.0f) return 2;

    /* A prediction cannot be scored twice. */
    cognition_record_prediction_outcome(&c, "If rain then wet", true);
    if (c.predictions_scored != 1) return 3;

    strcpy(c.last_prediction, "If snow then cold");
    c.prediction_pending = true;
    cognition_record_prediction_outcome(&c, "If snow then cold", false);
    if (c.prediction_pending || c.predictions_scored != 2 ||
        c.predictions_correct != 1 ||
        fabsf(cognition_get_accuracy(&c) - 0.5f) > 0.0001f) return 4;

    return 0;
}


static int test_cognition_evidence_and_prediction_flow(void) {
    Cognition c;
    memset(&c, 0, sizeof(c));
    cognition_init(&c);

    c.relation_count = 1;
    strcpy(c.relations[0].from, "rain");
    strcpy(c.relations[0].to, "wet");
    strcpy(c.relations[0].type, "causal");
    c.relations[0].strength = 0.5f;
    c.relations[0].observed = 4;
    c.hypo_count = 1;
    strcpy(c.hypotheses[0].hypothesis, "rain causes wet");
    c.hypotheses[0].confidence = 0.5f;
    c.hypotheses[0].supporting = 1;
    c.last_observation[0] = '\0';

    cognition_learn(&c);
    if (c.relations[0].strength != 0.5f ||
        c.hypotheses[0].confidence != 0.5f) return 1;

    strcpy(c.last_observation, "rain was observed");
    cognition_act(&c);
    if (!c.prediction_pending ||
        strcmp(c.last_prediction, "If rain then wet") != 0) return 2;
    if (cognition_get_accuracy(&c) >= 0.0f) return 3;

    cognition_record_prediction_outcome(&c, "If rain then wet", false);
    if (c.prediction_pending || cognition_get_accuracy(&c) != 0.0f) return 4;

    c.relation_count = 2;
    strcpy(c.relations[0].from, "rain");
    strcpy(c.relations[0].to, "wet");
    strcpy(c.relations[0].type, "causal");
    c.relations[0].strength = 0.5f;
    strcpy(c.relations[1].from, "wet");
    strcpy(c.relations[1].to, "slippery");
    strcpy(c.relations[1].type, "causal");
    c.relations[1].strength = 0.5f;
    cognition_reason(&c);
    if (c.relation_count != 3 ||
        strcmp(c.relations[2].type, "inferred") != 0 ||
        fabsf(c.relations[2].strength - 0.225f) > 0.0001f) return 5;
    cognition_reason(&c);
    if (c.relation_count != 3) return 6;

    return 0;
}


static int test_think_uses_canonical_cognition(void) {
    Cognition* canonical = cognition_module_state();
    ThinkState* think = think_module_state();
    if (!canonical || !think) return 1;

    int before = canonical->perceptions;
    char output[THINK_OUTPUT_SIZE] = {0};
    if (think_process(think, "steam causes cloud", output, sizeof(output)) != 0)
        return 2;
    if (canonical->perceptions != before + 1) return 3;
    if (output[0] == '\0') return 4;
    return 0;
}

static int tests_registered = 0;

int cognitive_tests_register_all(void) {
    if (tests_registered) return 0;
    tests_registered = 1;

    TestState* ts = test_module_state();
    if (!ts) return -1;

    test_register(ts, "attention_focus_and_shift", test_attention_focus_and_shift);
    test_register(ts, "attention_salience", test_attention_salience_computation);
    test_register(ts, "attention_top_down_bottom_up", test_attention_top_down_bottom_up);
    test_register(ts, "wm_add_and_focus", test_wm_add_and_focus);
    test_register(ts, "wm_capacity_eviction", test_wm_capacity_and_eviction);
    test_register(ts, "wm_phonological_loop", test_wm_phonological_loop);
    test_register(ts, "wm_visuospatial", test_wm_visuospatial);
    test_register(ts, "wm_decay_rehearsal", test_wm_decay_and_rehearsal);
    test_register(ts, "wm_chunk_items", test_wm_chunk_items);
    test_register(ts, "episodic_record_and_count", test_episodic_record_and_count);
    test_register(ts, "episodic_recall_similarity", test_episodic_recall_by_similarity);
    test_register(ts, "episodic_temporal_cluster", test_episodic_temporal_cluster);
    test_register(ts, "episodic_consolidate_forget", test_episodic_consolidate_and_forget);
    test_register(ts, "episodic_replay", test_episodic_replay);
    test_register(ts, "episodic_full_capacity", test_episodic_full_capacity);
    test_register(ts, "counter_factual_generate", test_counter_factual_generate);
    test_register(ts, "counter_factual_from_relation", test_counter_factual_from_relation);
    test_register(ts, "counter_factual_best_utility", test_counter_factual_best_and_utility);
    test_register(ts, "counter_factual_imagine", test_counter_factual_imagine_alternatives);
    test_register(ts, "counter_factual_capacity", test_counter_factual_capacity);
    test_register(ts, "curiosity_init", test_curiosity_init_and_state);
    test_register(ts, "curiosity_register_ucb", test_curiosity_register_and_ucb);
    test_register(ts, "curiosity_select_ucb", test_curiosity_select_ucb);
    test_register(ts, "curiosity_update_reward", test_curiosity_update_reward);
    test_register(ts, "curiosity_learned_tick", test_curiosity_learned_tick);
    test_register(ts, "edge_cases_null_inputs", test_edge_empty_inputs);
    test_register(ts, "prediction_outcome_scoring", test_prediction_outcome_scoring);
    test_register(ts, "cognition_evidence_prediction_flow", test_cognition_evidence_and_prediction_flow);
    test_register(ts, "think_uses_canonical_cognition", test_think_uses_canonical_cognition);

    return 0;
}
