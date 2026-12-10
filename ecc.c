#include "ecc.h"
#include "semantic_web.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void ecc_init(void) {
}

int ecc_audit_web(web_issue* issues, int max_issues) {
    if (!issues || max_issues < 1) return 0;
    int count = 0;

    for (int i = 0; i < semantic_web_node_count() && count < max_issues; i++) {
        const web_node* wn = semantic_web_node(i);
        if (!wn) continue;

        if (wn->definition[0] && strlen(wn->definition) < 3) {
            safe_snprintf(issues[count].description, sizeof(issues[count].description),
                          "Short definition for '%s'.", wn->word);
            issues[count].severity = severity_warning;
            issues[count].web_node_index = i;
            safe_snprintf(issues[count].suggested_fix, sizeof(issues[count].suggested_fix),
                          "Remove definition for '%s' and re-learn.", wn->word);
            count++;
        }

        for (int e1 = 0; e1 < wn->edge_count && count < max_issues; e1++) {
            for (int e2 = e1 + 1; e2 < wn->edge_count && count < max_issues; e2++) {
                if (wn->edges[e1].target == wn->edges[e2].target &&
                    wn->edges[e1].type != wn->edges[e2].type) {
                    const web_node* other = semantic_web_node(wn->edges[e1].target);
                    if (other) {
                        /* Conflict, not a warning and never a deletion
                         * trigger: two different link types to the same
                         * target are contradictory claims about one
                         * pair of words. Both edges stay; a human (or
                         * a later retraction step) resolves it. */
                        safe_snprintf(issues[count].description, sizeof(issues[count].description),
                                      "'%s' has conflicting link types to '%s'.",
                                      wn->word, other->word);
                        issues[count].severity = severity_error;
                        issues[count].web_node_index = i;
                        safe_snprintf(issues[count].suggested_fix, sizeof(issues[count].suggested_fix),
                                      "Review the conflicting links from '%s' to '%s' by hand; do not merge them automatically.", wn->word, other->word);
                        count++;
                    }
                }
            }
        }

        int synonym_count = 0;
        int antonym_count = 0;
        for (int e = 0; e < wn->edge_count; e++) {
            if (wn->edges[e].type == link_synonym) synonym_count++;
            if (wn->edges[e].type == link_antonym) antonym_count++;
        }
        if (synonym_count > 0 && antonym_count > 0 && count < max_issues) {
            /* Conflict, promoted from info: a word with both synonyms
             * and antonyms holds contradictory associations. */
            safe_snprintf(issues[count].description, sizeof(issues[count].description),
                          "'%s' has both synonyms and antonyms — conflicting associations.", wn->word);
            issues[count].severity = severity_error;
            issues[count].web_node_index = i;
            safe_snprintf(issues[count].suggested_fix, sizeof(issues[count].suggested_fix),
                          "Review and separate synonym/antonym links for '%s'.", wn->word);
            count++;
        }
    }

    return count;
}

int ecc_check_consistency(void) {
    int fixes = 0;

    for (int i = 0; i < semantic_web_node_count(); i++) {
        const web_node* wn = semantic_web_node(i);
        if (!wn) continue;

        /* Exact duplicates only: same target AND same type AND same
         * derived flag. Different-type edges to the same target are
         * legitimate (e.g. is_a + related) and are flagged by
         * ecc_audit_web as conflicts, never deleted. A learned edge and
         * a derived edge of the same type are likewise distinct claims
         * and both stay. */
        int seen_targets[MAX_WEB_EDGES];
        link_type seen_types[MAX_WEB_EDGES];
        int seen_derived[MAX_WEB_EDGES];
        int seen_count = 0;
        int to_remove[MAX_WEB_EDGES];
        int remove_count = 0;

        for (int e = 0; e < wn->edge_count; e++) {
            int dup = 0;
            for (int s = 0; s < seen_count; s++) {
                if (seen_targets[s] == wn->edges[e].target &&
                    seen_types[s] == wn->edges[e].type &&
                    seen_derived[s] == wn->edges[e].derived) { dup = 1; break; }
            }
            if (dup) {
                if (remove_count < MAX_WEB_EDGES) to_remove[remove_count++] = e;
            } else {
                if (seen_count < MAX_WEB_EDGES) {
                    seen_targets[seen_count] = wn->edges[e].target;
                    seen_types[seen_count] = wn->edges[e].type;
                    seen_derived[seen_count] = wn->edges[e].derived;
                    seen_count++;
                }
            }
        }

        while (remove_count > 0) {
            int ri = to_remove[--remove_count];
            if (i < semantic_web_node_count()) {
                web_node* wm = (web_node*)semantic_web_node(i);
                if (wm && ri < wm->edge_count) {
                    for (int k = ri; k < wm->edge_count - 1; k++) {
                        wm->edges[k] = wm->edges[k + 1];
                    }
                    wm->edge_count--;
                    fixes++;
                }
            }
        }
    }

    if (fixes > 0) AGI_REPORT(semantic_web_save(), "ecc_audit_web: saving semantic web after fixes");
    return fixes;
}

void ecc_apply_fix(const web_issue* issue) {
    if (!issue) return;
    if (issue->severity == severity_info) return;

    if (strstr(issue->suggested_fix, "Remove definition")) {
        const web_node* wn = semantic_web_node(issue->web_node_index);
        if (wn) {
            web_node* wm = (web_node*)wn;
            wm->definition[0] = '\0';
            AGI_REPORT(semantic_web_save(), "ecc_apply_fix: saving semantic web after fix");
        }
    }
}

void ecc_report(int show_all) {
    web_issue issues[MAX_CORRECTIONS];
    int count = ecc_audit_web(issues, MAX_CORRECTIONS);
    if (count == 0) {
        printf("[ECC] No issues found.\n");
        return;
    }

    printf("[ECC] Found %d issue(s):\n", count);
    for (int i = 0; i < count; i++) {
        const char* sev = "info";
        if (issues[i].severity == severity_warning) sev = "warning";
        if (issues[i].severity == severity_error) sev = "ERROR";
        if (show_all || issues[i].severity > severity_info) {
            printf("       [%s] %s\n", sev, issues[i].description);
        }
    }

    int fixed = ecc_check_consistency();
    if (fixed > 0) {
        printf("[ECC] Applied %d consistency fix(es).\n", fixed);
    }
}
