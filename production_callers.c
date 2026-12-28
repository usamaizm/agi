#include "production_callers.h"

#include <string.h>

#include "module_registry.h"
#include "node_bus.h"
#include "platonic.h"

int production_callers_build_self_knowledge(KnowledgeBase* kb) {
    return production_callers_build_self_knowledge_from(
        kb, module_port_names, MOD_COUNT, node_bus_adopted_count());
}

int production_callers_build_self_knowledge_from(
    KnowledgeBase* kb, const char* const* module_names, int module_count,
    int adopted_nodes) {
    if (!kb || !module_names || module_count < 0) return -1;
    kb_init(kb);
    for (int i = 0; i < module_count; ++i) {
        if (kb_map_add_node(kb, module_names[i], KB_NODE_MODULE,
                            KB_TIER_UNKNOWN, KB_PRESENCE_PRESENT) != KB_OK)
            return -1;
    }
    static const char* const infra[] = {
        "node_bus", "knowledge_base", "platonic", "rsi_loop",
        "goal_record", "production_callers"
    };
    for (size_t i = 0; i < sizeof(infra) / sizeof(infra[0]); ++i) {
        if (kb_map_add_node(kb, infra[i], KB_NODE_INFRA,
                            KB_TIER_UNKNOWN, KB_PRESENCE_PRESENT) != KB_OK)
            return -1;
    }
    for (size_t i = 0; i < sizeof(infra) / sizeof(infra[0]); ++i) {
        if (strcmp(infra[i], "production_callers") == 0) continue;
        if (kb_map_add_edge(kb, "production_callers", infra[i],
                            "calls", 0) != KB_OK)
            return -1;
    }

    int adopted = adopted_nodes;
    if (adopted < 0) adopted = 0;
    if (kb_model_set_capability(
            kb, "node-bus-adoption",
            adopted > 0 ? KB_CAP_VERIFIED : KB_CAP_UNKNOWN,
            "stock adoption slices 1-2 receive-only; no dynamic loading",
            (uint32_t)adopted) != KB_OK)
        return -1;
    if (kb_model_set_capability(
            kb, "rsi-proposal-recording", KB_CAP_CLAIMED,
            "records decisions in-process; promotion integrates no code",
            0) != KB_OK)
        return -1;
    if (kb_model_set_capability(
            kb, "platonic-alignment", KB_CAP_CLAIMED,
            "synthetic anchors only; no external model spaces wired",
            0) != KB_OK)
        return -1;
    if (kb_model_set_capability(
            kb, "knowledge-promotion", KB_CAP_ABSENT,
            "teach/import enter PROPOSED only; promotion undecided",
            0) != KB_OK)
        return -1;
    return 0;
}

int production_callers_canonical_goals(const Cognition* cognition,
                                       GoalRecordSet* out) {
    if (!out) return -1;
    return goal_record_migrate_live(cognition, out);
}

RsiLoop* production_callers_rsi_loop(void) {
    static RsiLoop loop;
    static int ready = 0;
    if (!ready) {
        rsi_loop_init(&loop);
        ready = 1;
    }
    return &loop;
}

int production_callers_platonic_selfcheck(double* mean_cosine,
                                          double* min_cosine) {
    if (!mean_cosine || !min_cosine) return -1;
    /* Synthetic dim-4 spaces: dst is src rotated in the (0,1) plane
     * by a fixed angle, anchors are the basis vectors. This checks
     * the alignment machinery end to end; it is not evidence about
     * any real embedding space. */
    PlatonicSpace src, dst;
    if (platonic_space_init(&src, 4) != PLATONIC_OK ||
        platonic_space_init(&dst, 4) != PLATONIC_OK)
        return -1;
    const double c = 0.6, s = 0.8; /* 3-4-5 rotation, exact-ish */
    const char* keys[4] = {"a", "b", "c", "d"};
    for (int i = 0; i < 4; ++i) {
        double v[4] = {0, 0, 0, 0};
        double w[4] = {0, 0, 0, 0};
        v[i] = 1.0;
        w[0] = c * v[0] - s * v[1];
        w[1] = s * v[0] + c * v[1];
        w[2] = v[2];
        w[3] = v[3];
        if (platonic_put(&src, keys[i], v) != PLATONIC_OK ||
            platonic_put(&dst, keys[i], w) != PLATONIC_OK)
            return -1;
    }
    PlatonicAlignment alignment;
    PlatonicQuality quality;
    if (platonic_align(&src, &dst, keys, 4, &alignment, &quality) !=
        PLATONIC_OK)
        return -1;
    *mean_cosine = quality.mean_cosine;
    *min_cosine = quality.min_cosine;
    return 0;
}
