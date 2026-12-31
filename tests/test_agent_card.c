#include "../agent_card.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

int main(void) {
    static KnowledgeBase kb;
    kb_init(&kb);
    CHECK(kb_map_add_node(&kb, "cognition", KB_NODE_MODULE,
                          KB_TIER_UNKNOWN, KB_PRESENCE_PRESENT) == KB_OK);
    CHECK(kb_map_add_node(&kb, "io", KB_NODE_MODULE,
                          KB_TIER_UNKNOWN, KB_PRESENCE_PRESENT) == KB_OK);
    CHECK(kb_map_add_node(&kb, "legacy-isa", KB_NODE_LEGACY,
                          KB_TIER_UNKNOWN, KB_PRESENCE_ABSENT) == KB_OK);
    CHECK(kb_map_add_node(&kb, "mystery", KB_NODE_EXTERNAL,
                          KB_TIER_UNKNOWN, KB_PRESENCE_UNKNOWN) == KB_OK);
    CHECK(kb_map_add_edge(&kb, "io", "cognition", "observation", 0) == KB_OK);
    CHECK(kb_map_add_edge(&kb, "cognition", "io", "report", 1) == KB_OK);

    CHECK(kb_model_set_capability(&kb, "multi-hop", KB_CAP_VERIFIED,
                                  "ACCEPTED only", 3) == KB_OK);
    CHECK(kb_model_set_capability(&kb, "telepathy", KB_CAP_CLAIMED,
                                  "unproven", 0) == KB_OK);
    CHECK(kb_model_set_capability(&kb, "hardware", KB_CAP_ABSENT,
                                  "no target chosen", 0) == KB_OK);
    CHECK(kb_model_set_capability(&kb, "dreaming", KB_CAP_UNKNOWN,
                                  "", 0) == KB_OK);

    static AgentCard card;
    CHECK(agent_card_build(&kb, "agi", "research prototype \"cellular\"",
                           "0.1", &card) == AGENT_CARD_OK);
    CHECK(card.nodes_present == 2 && card.nodes_absent == 1 &&
          card.nodes_unknown == 1);
    CHECK(card.edges_declared == 1 && card.edges_learned == 1);
    /* Only VERIFIED is a skill; CLAIMED never advertised as one. */
    CHECK(card.skill_count == 1);
    CHECK(strcmp(card.skills[0].name, "multi-hop") == 0);
    CHECK(card.skills[0].evidence == 3);
    CHECK(card.claimed_count == 1 &&
          strcmp(card.claimed[0].name, "telepathy") == 0);
    CHECK(card.absent_count == 1 &&
          strcmp(card.absent[0].name, "hardware") == 0);
    CHECK(card.capabilities_unknown == 1);
    CHECK(card.network_discovery == 0 &&
          card.authenticated_identity == 0);

    char json[4096];
    int n = agent_card_render_json(&card, json, sizeof(json));
    CHECK(n > 0 && (size_t)n == strlen(json));
    CHECK(strstr(json, "\"skills\":[{\"name\":\"multi-hop\"") != NULL);
    CHECK(strstr(json, "\"claimed_not_advertised\"") != NULL);
    CHECK(strstr(json, "telepathy") != NULL);
    CHECK(strstr(json, "\\\"cellular\\\"") != NULL); /* escaped */
    CHECK(strstr(json, "\"network_discovery\":false") != NULL);
    CHECK(strstr(json, "\"transport\":\"none\"") != NULL);
    /* Claimed capability must not appear inside the skills array. */
    const char* skills = strstr(json, "\"skills\"");
    const char* claimed = strstr(json, "\"claimed_not_advertised\"");
    const char* telepathy = strstr(json, "telepathy");
    CHECK(skills && claimed && telepathy &&
          telepathy > claimed && claimed > skills);

    char tiny[16];
    CHECK(agent_card_render_json(&card, tiny, sizeof(tiny)) ==
          AGENT_CARD_ERR_TOO_SMALL);
    CHECK(agent_card_build(&kb, "", "x", "1", &card) ==
          AGENT_CARD_ERR_INVALID);
    CHECK(agent_card_build(NULL, "agi", "x", "1", &card) ==
          AGENT_CARD_ERR_INVALID);

    /* VERIFIED with zero evidence (hand-corrupted kb) rejects. */
    kb.capabilities[0].evidence = 0;
    CHECK(agent_card_build(&kb, "agi", "x", "1", &card) ==
          AGENT_CARD_ERR_INVALID);
    kb.capabilities[0].evidence = 3;

    /* ---- task lifecycle ---- */
    static AgentTaskBoard board;
    agent_task_board_init(&board);
    CHECK(agent_task_add(&board, "T1", "deepen handler", 0) ==
          AGENT_CARD_OK);
    CHECK(agent_task_add(&board, "T1", "dup", 0) ==
          AGENT_CARD_ERR_DUPLICATE);
    CHECK(agent_task_add(&board, "OWNER1", "free-being ruling", 1) ==
          AGENT_CARD_OK);
    CHECK(agent_task_find(&board, "T1")->state == AGENT_TASK_OPEN);
    CHECK(agent_task_find(&board, "T1")->claimant[0] == '\0');

    /* Owner-blocked is not claimable. */
    CHECK(agent_task_claim(&board, "OWNER1", "someone") ==
          AGENT_CARD_ERR_BLOCKED);
    CHECK(agent_task_find(&board, "OWNER1")->state == AGENT_TASK_OPEN);

    /* First valid claim wins; second claim fails closed. */
    CHECK(agent_task_claim(&board, "T1", "agent-a") == AGENT_CARD_OK);
    CHECK(agent_task_claim(&board, "T1", "agent-b") ==
          AGENT_CARD_ERR_STATE);
    CHECK(strcmp(agent_task_find(&board, "T1")->claimant,
                 "agent-a") == 0);

    /* Out-of-order and wrong-claimant transitions reject. */
    CHECK(agent_task_submit_review(&board, "T1", "agent-a", "pr-1") ==
          AGENT_CARD_ERR_STATE);
    CHECK(agent_task_merge(&board, "T1", 1) == AGENT_CARD_ERR_STATE);
    CHECK(agent_task_start(&board, "T1", "agent-b") ==
          AGENT_CARD_ERR_STATE);
    CHECK(agent_task_start(&board, "T1", "agent-a") == AGENT_CARD_OK);
    CHECK(agent_task_submit_review(&board, "T1", "agent-a", "") ==
          AGENT_CARD_ERR_INVALID);
    CHECK(agent_task_submit_review(&board, "T1", "agent-a", "pr-1") ==
          AGENT_CARD_OK);
    CHECK(agent_task_find(&board, "T1")->state == AGENT_TASK_REVIEW);

    /* Merge requires exact-head green. */
    CHECK(agent_task_merge(&board, "T1", 0) == AGENT_CARD_ERR_BLOCKED);
    CHECK(agent_task_find(&board, "T1")->state == AGENT_TASK_REVIEW);
    /* Changes requested loops back to working, then merge. */
    CHECK(agent_task_request_changes(&board, "T1") == AGENT_CARD_OK);
    CHECK(agent_task_submit_review(&board, "T1", "agent-a", "pr-1b") ==
          AGENT_CARD_OK);
    CHECK(agent_task_merge(&board, "T1", 1) == AGENT_CARD_OK);
    CHECK(agent_task_find(&board, "T1")->state == AGENT_TASK_MERGED);
    CHECK(agent_task_claim(&board, "T1", "agent-c") ==
          AGENT_CARD_ERR_STATE);
    CHECK(agent_task_find(&board, "T1")->transitions == 6);

    /* Release returns a task to open for a fresh claim. */
    CHECK(agent_task_add(&board, "T2", "docs", 0) == AGENT_CARD_OK);
    CHECK(agent_task_claim(&board, "T2", "agent-a") == AGENT_CARD_OK);
    CHECK(agent_task_release(&board, "T2", "agent-b") ==
          AGENT_CARD_ERR_STATE);
    CHECK(agent_task_release(&board, "T2", "agent-a") == AGENT_CARD_OK);
    CHECK(agent_task_claim(&board, "T2", "agent-b") == AGENT_CARD_OK);
    CHECK(agent_task_reject(&board, "T2") == AGENT_CARD_OK);
    CHECK(agent_task_reject(&board, "T2") == AGENT_CARD_ERR_STATE);

    /* Withdraw only before claim; unknown ids fail closed. */
    CHECK(agent_task_add(&board, "T3", "stale", 0) == AGENT_CARD_OK);
    CHECK(agent_task_withdraw(&board, "T3") == AGENT_CARD_OK);
    CHECK(agent_task_claim(&board, "T3", "agent-a") ==
          AGENT_CARD_ERR_STATE);
    CHECK(agent_task_claim(&board, "NOPE", "agent-a") ==
          AGENT_CARD_ERR_NOT_FOUND);
    CHECK(strcmp(agent_task_state_name(AGENT_TASK_REVIEW),
                 "review") == 0);

    if (failures) {
        printf("test_agent_card: %d failures\n", failures);
        return 1;
    }
    printf("test_agent_card: OK\n");
    return 0;
}
