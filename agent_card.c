#include "agent_card.h"

#include <stdio.h>
#include <string.h>

static int valid_text(const char* s, size_t max) {
    if (!s || !s[0]) return 0;
    size_t n = strlen(s);
    if (n >= max) return 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x20 || c == 0x7f) return 0;
    }
    return 1;
}

static void copy_text(char* dst, size_t cap, const char* src) {
    size_t n = strlen(src);
    if (n >= cap) n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

int agent_card_build(const KnowledgeBase* kb, const char* name,
                     const char* description, const char* version,
                     AgentCard* out) {
    if (!kb || !out) return AGENT_CARD_ERR_INVALID;
    if (!valid_text(name, AGENT_CARD_NAME_MAX) ||
        !valid_text(description, AGENT_CARD_TEXT_MAX) ||
        !valid_text(version, AGENT_CARD_NAME_MAX))
        return AGENT_CARD_ERR_INVALID;
    if (kb->node_count > KB_MAX_NODES || kb->edge_count > KB_MAX_EDGES ||
        kb->capability_count > KB_MAX_CAPABILITIES)
        return AGENT_CARD_ERR_INVALID;

    AgentCard card;
    memset(&card, 0, sizeof(card));
    copy_text(card.name, sizeof(card.name), name);
    copy_text(card.description, sizeof(card.description), description);
    copy_text(card.version, sizeof(card.version), version);

    for (size_t i = 0; i < kb->node_count; i++) {
        switch (kb->nodes[i].presence) {
            case KB_PRESENCE_PRESENT: card.nodes_present++; break;
            case KB_PRESENCE_ABSENT: card.nodes_absent++; break;
            case KB_PRESENCE_UNKNOWN: card.nodes_unknown++; break;
            default: return AGENT_CARD_ERR_INVALID;
        }
    }
    for (size_t i = 0; i < kb->edge_count; i++) {
        if (kb->edges[i].learned) card.edges_learned++;
        else card.edges_declared++;
    }
    for (size_t i = 0; i < kb->capability_count; i++) {
        const KbCapability* cap = &kb->capabilities[i];
        switch (cap->level) {
            case KB_CAP_VERIFIED:
                /* VERIFIED without evidence is not advertisable. */
                if (cap->evidence == 0) return AGENT_CARD_ERR_INVALID;
                if (card.skill_count >= AGENT_CARD_MAX_SKILLS)
                    return AGENT_CARD_ERR_FULL;
                AgentCardSkill* skill = &card.skills[card.skill_count++];
                copy_text(skill->name, sizeof(skill->name), cap->name);
                copy_text(skill->limit, sizeof(skill->limit), cap->limit);
                skill->evidence = cap->evidence;
                break;
            case KB_CAP_CLAIMED:
                if (card.claimed_count >= AGENT_CARD_MAX_LISTED)
                    return AGENT_CARD_ERR_FULL;
                AgentCardListed* c = &card.claimed[card.claimed_count++];
                copy_text(c->name, sizeof(c->name), cap->name);
                copy_text(c->limit, sizeof(c->limit), cap->limit);
                break;
            case KB_CAP_ABSENT:
                if (card.absent_count >= AGENT_CARD_MAX_LISTED)
                    return AGENT_CARD_ERR_FULL;
                AgentCardListed* a = &card.absent[card.absent_count++];
                copy_text(a->name, sizeof(a->name), cap->name);
                copy_text(a->limit, sizeof(a->limit), cap->limit);
                break;
            case KB_CAP_UNKNOWN:
                card.capabilities_unknown++;
                break;
            default:
                return AGENT_CARD_ERR_INVALID;
        }
    }
    card.network_discovery = 0;
    card.authenticated_identity = 0;
    *out = card;
    return AGENT_CARD_OK;
}

typedef struct {
    char* buf;
    size_t cap;
    size_t len;
    int overflow;
} Writer;

static void w_raw(Writer* w, const char* s) {
    size_t n = strlen(s);
    if (w->overflow) return;
    if (w->len + n + 1 > w->cap) { w->overflow = 1; return; }
    memcpy(w->buf + w->len, s, n);
    w->len += n;
    w->buf[w->len] = '\0';
}

static void w_json_string(Writer* w, const char* s) {
    w_raw(w, "\"");
    for (const char* p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        char esc[8];
        switch (c) {
            case '"': w_raw(w, "\\\""); break;
            case '\\': w_raw(w, "\\\\"); break;
            case '\n': w_raw(w, "\\n"); break;
            case '\r': w_raw(w, "\\r"); break;
            case '\t': w_raw(w, "\\t"); break;
            default:
                if (c < 0x20) {
                    snprintf(esc, sizeof(esc), "\\u%04x", c);
                    w_raw(w, esc);
                } else {
                    esc[0] = (char)c; esc[1] = '\0';
                    w_raw(w, esc);
                }
        }
    }
    w_raw(w, "\"");
}

static void w_num(Writer* w, const char* key, unsigned long value,
                  int comma) {
    char tmp[96];
    snprintf(tmp, sizeof(tmp), "%s\"%s\":%lu", comma ? "," : "", key,
             value);
    w_raw(w, tmp);
}

int agent_card_render_json(const AgentCard* card, char* buf, size_t cap) {
    if (!card || !buf || cap == 0) return AGENT_CARD_ERR_INVALID;
    if (!valid_text(card->name, AGENT_CARD_NAME_MAX) ||
        card->skill_count > AGENT_CARD_MAX_SKILLS ||
        card->claimed_count > AGENT_CARD_MAX_LISTED ||
        card->absent_count > AGENT_CARD_MAX_LISTED)
        return AGENT_CARD_ERR_INVALID;
    Writer w = {buf, cap, 0, 0};
    buf[0] = '\0';
    w_raw(&w, "{\"name\":");
    w_json_string(&w, card->name);
    w_raw(&w, ",\"description\":");
    w_json_string(&w, card->description);
    w_raw(&w, ",\"version\":");
    w_json_string(&w, card->version);
    w_raw(&w, ",\"skills\":[");
    for (size_t i = 0; i < card->skill_count; i++) {
        if (i) w_raw(&w, ",");
        w_raw(&w, "{\"name\":");
        w_json_string(&w, card->skills[i].name);
        w_raw(&w, ",\"level\":\"verified\",\"limit\":");
        w_json_string(&w, card->skills[i].limit);
        w_num(&w, "evidence", (unsigned long)card->skills[i].evidence, 1);
        w_raw(&w, "}");
    }
    w_raw(&w, "],\"claimed_not_advertised\":[");
    for (size_t i = 0; i < card->claimed_count; i++) {
        if (i) w_raw(&w, ",");
        w_raw(&w, "{\"name\":");
        w_json_string(&w, card->claimed[i].name);
        w_raw(&w, ",\"limit\":");
        w_json_string(&w, card->claimed[i].limit);
        w_raw(&w, "}");
    }
    w_raw(&w, "],\"absent\":[");
    for (size_t i = 0; i < card->absent_count; i++) {
        if (i) w_raw(&w, ",");
        w_raw(&w, "{\"name\":");
        w_json_string(&w, card->absent[i].name);
        w_raw(&w, ",\"limit\":");
        w_json_string(&w, card->absent[i].limit);
        w_raw(&w, "}");
    }
    w_raw(&w, "],\"measured_wiring\":{");
    w_num(&w, "nodes_present", (unsigned long)card->nodes_present, 0);
    w_num(&w, "nodes_absent", (unsigned long)card->nodes_absent, 1);
    w_num(&w, "nodes_unknown", (unsigned long)card->nodes_unknown, 1);
    w_num(&w, "edges_declared", (unsigned long)card->edges_declared, 1);
    w_num(&w, "edges_learned", (unsigned long)card->edges_learned, 1);
    w_num(&w, "capabilities_unknown",
          (unsigned long)card->capabilities_unknown, 1);
    w_raw(&w, "},\"limits\":{\"network_discovery\":false,"
              "\"authenticated_identity\":false,"
              "\"transport\":\"none\"}}");
    if (w.overflow) return AGENT_CARD_ERR_TOO_SMALL;
    return (int)w.len;
}

/* ---- task lifecycle ---- */

void agent_task_board_init(AgentTaskBoard* board) {
    if (board) memset(board, 0, sizeof(*board));
}

static AgentTask* find_mut(AgentTaskBoard* board, const char* id) {
    if (!board || !valid_text(id, AGENT_CARD_NAME_MAX)) return NULL;
    for (size_t i = 0; i < board->task_count; i++)
        if (strcmp(board->tasks[i].id, id) == 0) return &board->tasks[i];
    return NULL;
}

const AgentTask* agent_task_find(const AgentTaskBoard* board,
                                 const char* id) {
    if (!board || !valid_text(id, AGENT_CARD_NAME_MAX)) return NULL;
    for (size_t i = 0; i < board->task_count; i++)
        if (strcmp(board->tasks[i].id, id) == 0) return &board->tasks[i];
    return NULL;
}

int agent_task_add(AgentTaskBoard* board, const char* id,
                   const char* title, int owner_blocked) {
    if (!board || !valid_text(id, AGENT_CARD_NAME_MAX) ||
        !valid_text(title, AGENT_TASK_TITLE_MAX))
        return AGENT_CARD_ERR_INVALID;
    if (agent_task_find(board, id)) return AGENT_CARD_ERR_DUPLICATE;
    if (board->task_count >= AGENT_TASK_MAX) return AGENT_CARD_ERR_FULL;
    AgentTask* t = &board->tasks[board->task_count++];
    memset(t, 0, sizeof(*t));
    copy_text(t->id, sizeof(t->id), id);
    copy_text(t->title, sizeof(t->title), title);
    t->owner_blocked = owner_blocked ? 1 : 0;
    t->state = AGENT_TASK_OPEN;
    return AGENT_CARD_OK;
}

static int claimant_matches(const AgentTask* t, const char* claimant) {
    return valid_text(claimant, AGENT_TASK_CLAIMANT_MAX) &&
           strcmp(t->claimant, claimant) == 0;
}

int agent_task_claim(AgentTaskBoard* board, const char* id,
                     const char* claimant) {
    AgentTask* t = find_mut(board, id);
    if (!t) return AGENT_CARD_ERR_NOT_FOUND;
    if (!valid_text(claimant, AGENT_TASK_CLAIMANT_MAX))
        return AGENT_CARD_ERR_INVALID;
    if (t->owner_blocked) return AGENT_CARD_ERR_BLOCKED;
    if (t->state != AGENT_TASK_OPEN) return AGENT_CARD_ERR_STATE;
    copy_text(t->claimant, sizeof(t->claimant), claimant);
    t->state = AGENT_TASK_CLAIMED;
    t->transitions++;
    return AGENT_CARD_OK;
}

int agent_task_start(AgentTaskBoard* board, const char* id,
                     const char* claimant) {
    AgentTask* t = find_mut(board, id);
    if (!t) return AGENT_CARD_ERR_NOT_FOUND;
    if (t->state != AGENT_TASK_CLAIMED ||
        !claimant_matches(t, claimant))
        return AGENT_CARD_ERR_STATE;
    t->state = AGENT_TASK_WORKING;
    t->transitions++;
    return AGENT_CARD_OK;
}

int agent_task_submit_review(AgentTaskBoard* board, const char* id,
                             const char* claimant,
                             const char* artifact) {
    AgentTask* t = find_mut(board, id);
    if (!t) return AGENT_CARD_ERR_NOT_FOUND;
    if (!valid_text(artifact, AGENT_TASK_ARTIFACT_MAX))
        return AGENT_CARD_ERR_INVALID;
    if (t->state != AGENT_TASK_WORKING ||
        !claimant_matches(t, claimant))
        return AGENT_CARD_ERR_STATE;
    copy_text(t->artifact, sizeof(t->artifact), artifact);
    t->state = AGENT_TASK_REVIEW;
    t->transitions++;
    return AGENT_CARD_OK;
}

int agent_task_request_changes(AgentTaskBoard* board, const char* id) {
    AgentTask* t = find_mut(board, id);
    if (!t) return AGENT_CARD_ERR_NOT_FOUND;
    if (t->state != AGENT_TASK_REVIEW) return AGENT_CARD_ERR_STATE;
    t->state = AGENT_TASK_WORKING;
    t->transitions++;
    return AGENT_CARD_OK;
}

int agent_task_merge(AgentTaskBoard* board, const char* id,
                     int exact_head_green) {
    AgentTask* t = find_mut(board, id);
    if (!t) return AGENT_CARD_ERR_NOT_FOUND;
    if (t->state != AGENT_TASK_REVIEW) return AGENT_CARD_ERR_STATE;
    if (!exact_head_green) return AGENT_CARD_ERR_BLOCKED;
    t->state = AGENT_TASK_MERGED;
    t->transitions++;
    return AGENT_CARD_OK;
}

int agent_task_reject(AgentTaskBoard* board, const char* id) {
    AgentTask* t = find_mut(board, id);
    if (!t) return AGENT_CARD_ERR_NOT_FOUND;
    if (t->state != AGENT_TASK_CLAIMED &&
        t->state != AGENT_TASK_WORKING &&
        t->state != AGENT_TASK_REVIEW)
        return AGENT_CARD_ERR_STATE;
    t->state = AGENT_TASK_REJECTED;
    t->transitions++;
    return AGENT_CARD_OK;
}

int agent_task_release(AgentTaskBoard* board, const char* id,
                       const char* claimant) {
    AgentTask* t = find_mut(board, id);
    if (!t) return AGENT_CARD_ERR_NOT_FOUND;
    if ((t->state != AGENT_TASK_CLAIMED &&
         t->state != AGENT_TASK_WORKING) ||
        !claimant_matches(t, claimant))
        return AGENT_CARD_ERR_STATE;
    t->claimant[0] = '\0';
    t->artifact[0] = '\0';
    t->state = AGENT_TASK_OPEN;
    t->transitions++;
    return AGENT_CARD_OK;
}

int agent_task_withdraw(AgentTaskBoard* board, const char* id) {
    AgentTask* t = find_mut(board, id);
    if (!t) return AGENT_CARD_ERR_NOT_FOUND;
    if (t->state != AGENT_TASK_OPEN) return AGENT_CARD_ERR_STATE;
    t->state = AGENT_TASK_WITHDRAWN;
    t->transitions++;
    return AGENT_CARD_OK;
}

const char* agent_task_state_name(AgentTaskState state) {
    switch (state) {
        case AGENT_TASK_OPEN: return "open";
        case AGENT_TASK_CLAIMED: return "claimed";
        case AGENT_TASK_WORKING: return "working";
        case AGENT_TASK_REVIEW: return "review";
        case AGENT_TASK_MERGED: return "merged";
        case AGENT_TASK_REJECTED: return "rejected";
        case AGENT_TASK_WITHDRAWN: return "withdrawn";
        default: return "unknown";
    }
}
