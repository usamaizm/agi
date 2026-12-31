/* tests/test_emergence_probe.c — knowledge-percolation sweep.
 * Candidate crossover only; nothing here claims emergence. */
#include "emergence_probe.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* reasoning_module() needs this contract symbol; state-level API only. */
#include "module.h"
void module_create(Module* module, const char* name, void* state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)module; (void)name; (void)state;
    (void)init; (void)run; (void)cleanup;
}

int main(void) {
    EmergenceProbeConfig c = emergence_probe_default_config();
    EmergenceProbeResult r;
    assert(emergence_probe_run(&c, &r) == 0);
    assert(r.point_count == c.density_steps);

    /* Endpoints exact: density 0 finds nothing, density 1 finds all
     * (span 8 via jumps <=4 within 8 hops), abstention counted. */
    const EmergenceProbePoint* first = &r.points[0];
    const EmergenceProbePoint* last = &r.points[r.point_count - 1];
    assert(first->density == 0.0 && first->edge_count == 0);
    assert(first->found == 0 && first->abstained == first->query_count);
    assert(first->mean_strength == 0.0 && first->abstention_rate == 1.0);
    assert(last->density == 1.0);
    assert(last->found == last->query_count && last->abstained == 0);
    assert(last->found_rate == 1.0 && last->mean_strength > 0.5);
    assert(last->mean_hops_found >= 2.0 && last->mean_hops_found <= 8.0);

    /* Nested coupling: continuous metric and found rate monotone
     * non-decreasing; counts always sum to query_count; null has
     * identical edge count (checked in probe) and full accounting. */
    for (int i = 0; i < r.point_count; i++) {
        const EmergenceProbePoint* p = &r.points[i];
        assert(p->found + p->abstained == p->query_count);
        assert(fabs(p->found_rate + p->abstention_rate - 1.0) < 1e-9);
        assert(fabs(p->null_found_rate + p->null_abstention_rate - 1.0) <
               1e-9);
        assert(p->mean_strength >= 0.0 && p->mean_strength <= 1.0);
        if (i > 0) {
            assert(p->mean_strength >= r.points[i - 1].mean_strength - 1e-12);
            assert(p->found >= r.points[i - 1].found);
            assert(p->edge_count >= r.points[i - 1].edge_count);
        }
        printf("[emergence] density=%.2f edges=%d found=%.3f "
               "mean_strength=%.4f null=%.4f excess=%.4f\n",
               p->density, p->edge_count, p->found_rate, p->mean_strength,
               p->null_mean_strength, p->excess_mean_strength);
    }

    /* Structured graph beats shuffled null at full density, and the
     * crossover detector reports a candidate under the default
     * pre-registered bar (candidate, not claim). */
    assert(last->excess_mean_strength > 0.05);
    assert(r.crossover_index > 0 && r.crossover_index < r.point_count);
    assert(r.max_derivative > 0.0);
    assert(r.candidate == 1);
    printf("[emergence] crossover candidate density=%.2f "
           "derivative=%.3f (candidate only)\n",
           r.crossover_density, r.max_derivative);

    /* Deterministic in seed; different seed still endpoint-exact. */
    EmergenceProbeResult r2;
    assert(emergence_probe_run(&c, &r2) == 0);
    assert(memcmp(r.points, r2.points,
                  sizeof(EmergenceProbePoint) * (size_t)r.point_count) == 0);
    c.seed ^= 0xABCDEFULL;
    assert(emergence_probe_run(&c, &r2) == 0);
    assert(r2.points[0].found == 0);
    assert(r2.points[r2.point_count - 1].found ==
           r2.points[r2.point_count - 1].query_count);

    /* Unreachable bar: no candidate, crossover still reported. */
    c = emergence_probe_default_config();
    c.candidate_min_derivative = 100.0;
    assert(emergence_probe_run(&c, &r2) == 0);
    assert(r2.candidate == 0 && r2.crossover_index > 0);

    /* CSV shape. */
    FILE* tmp = tmpfile();
    assert(tmp != NULL);
    assert(emergence_probe_write_csv(&r, tmp) == 0);
    rewind(tmp);
    int lines = 0, ch;
    while ((ch = fgetc(tmp)) != EOF)
        if (ch == '\n') lines++;
    fclose(tmp);
    assert(lines == r.point_count + 1);
    assert(emergence_probe_write_csv(NULL, stdout) == -1);
    assert(emergence_probe_write_csv(&r, NULL) == -1);

    /* Fail closed: bad configs zero the result. */
    EmergenceProbeConfig bad = emergence_probe_default_config();
    bad.node_count = 4;
    assert(emergence_probe_run(&bad, &r2) == -1 && r2.point_count == 0);
    bad = emergence_probe_default_config();
    bad.min_density = 0.9; bad.max_density = 0.1;
    assert(emergence_probe_run(&bad, &r2) == -1);
    bad = emergence_probe_default_config();
    bad.max_jump = bad.query_span; /* direct hops: not multi-hop */
    assert(emergence_probe_run(&bad, &r2) == -1);
    bad = emergence_probe_default_config();
    bad.replicates = 1; bad.node_count = 16; bad.query_span = 8;
    /* 8 queries/point < minimum: insufficient samples. */
    assert(emergence_probe_run(&bad, &r2) == -1);
    bad = emergence_probe_default_config();
    bad.confidence = 0.0f;
    assert(emergence_probe_run(&bad, &r2) == -1);
    assert(emergence_probe_run(NULL, &r2) == -1);
    assert(emergence_probe_run(&c, NULL) == -1);

    printf("test_emergence_probe: OK\n");
    return 0;
}
