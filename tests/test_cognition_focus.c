#include "../cognition_focus.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %d: %s\n", __LINE__, #cond); failures++; } } while (0)

static CognitionFocusCandidate cand(const char* name, float a, float n, float r, float u) {
    CognitionFocusCandidate c; memset(&c, 0, sizeof(c));
    memcpy(c.name, name, strlen(name) + 1);
    c.activation = a; c.novelty = n; c.relevance = r; c.urgency = u;
    return c;
}

int main(void) {
    CognitionFocusWorkspace ws; cognition_focus_init(&ws);
    /* Capacity + contrast: five strong bids, only four admitted. */
    CognitionFocusCandidate five[5] = {
        cand("alpha",1,1,1,1), cand("bravo",.9f,.9f,.9f,.9f),
        cand("charlie",.8f,.8f,.8f,.8f), cand("delta",.7f,.7f,.7f,.7f),
        cand("echo",.6f,.6f,.6f,.6f)};
    CHECK(cognition_focus_select(&ws, five, 5, 0.5f, 1) == 4);
    CHECK(cognition_focus_contains(&ws, "alpha"));
    CHECK(!cognition_focus_contains(&ws, "echo"));
    CHECK(ws.overflow == 1);
    CHECK(strcmp(cognition_focus_at(&ws,0)->name,"alpha")==0);

    /* Deterministic tie-break by name. */
    CognitionFocusWorkspace ws2; cognition_focus_init(&ws2);
    CognitionFocusCandidate tie[2] = {cand("zulu",.5f,.5f,.5f,.5f), cand("apple",.5f,.5f,.5f,.5f)};
    CHECK(cognition_focus_select(&ws2, tie, 2, 0.4f, 1) == 2);
    CHECK(strcmp(cognition_focus_at(&ws2,0)->name,"apple")==0);

    /* Abstention: nothing clears threshold -> empty, counted. */
    CognitionFocusCandidate weak[1] = {cand("faint",.1f,.1f,.1f,.1f)};
    CHECK(cognition_focus_select(&ws2, weak, 1, 0.9f, 2) == 0);
    CHECK(ws2.abstentions == 1 && cognition_focus_workspace_count(&ws2) == 0);

    /* IOR: evicted winner is penalized next tick, recovers after window. */
    CognitionFocusWorkspace ws3; cognition_focus_init(&ws3);
    CognitionFocusCandidate pair[2] = {cand("old",1,1,1,1), cand("new",.3f,.3f,.3f,.3f)};
    CHECK(cognition_focus_select(&ws3, pair, 2, 0.0f, 10) == 2);
    CognitionFocusCandidate only_new[1] = {cand("new",1,1,1,1)};
    CHECK(cognition_focus_select(&ws3, only_new, 1, 0.15f, 11) == 1); /* old evicted */
    CognitionFocusCandidate both[2] = {cand("old",.8f,.8f,.8f,.8f), cand("new",.8f,.8f,.8f,.8f)};
    CHECK(cognition_focus_select(&ws3, both, 2, 0.15f, 12) == 2);
    CHECK(strcmp(cognition_focus_at(&ws3,0)->name,"new")==0); /* IOR demotes old */
    CHECK(cognition_focus_select(&ws3, both, 2, 0.15f, 20) == 2);
    CHECK(strcmp(cognition_focus_at(&ws3,0)->name,"new")==0); /* tie -> name order, no penalty gap */
    CHECK(fabsf(cognition_focus_at(&ws3,0)->effective_score -
                cognition_focus_at(&ws3,1)->effective_score) < 0.0001f);

    /* Invalid input leaves state untouched. */
    int before = cognition_focus_workspace_count(&ws3);
    CognitionFocusCandidate bad[1] = {cand("bad",2,0,0,0)};
    CHECK(cognition_focus_select(&ws3, bad, 1, 0.1f, 21) == -1);
    CHECK(cognition_focus_workspace_count(&ws3) == before);
    CognitionFocusCandidate dup[2] = {cand("x",.5f,.5f,.5f,.5f), cand("x",.5f,.5f,.5f,.5f)};
    CHECK(cognition_focus_select(&ws3, dup, 2, 0.1f, 21) == -1);
    CHECK(cognition_focus_select(&ws3, both, 2, 0.1f, 5) == -1); /* tick regression */
    CHECK(cognition_focus_select(NULL, both, 2, 0.1f, 21) == -1);
    CHECK(cognition_focus_at(&ws3, 99) == NULL);

    if (failures) { printf("test_cognition_focus: %d failures\n", failures); return 1; }
    printf("test_cognition_focus: OK\n");
    return 0;
}
