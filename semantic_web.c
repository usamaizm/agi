#define _POSIX_C_SOURCE 200809L

#include "semantic_web.h"
#include "memory_safety.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

const char* link_type_names[] = {
    "synonym", "antonym", "is_a", "related",
    "causes", "part_of", "property", "usage",
    "opposite", "derived"
};

static web_node nodes[MAX_WEB_NODES];
static int node_count = 0;
static int web_loaded = 0;
static semantic_web_load_report last_load_report = {0, 0, 0, 0, 0};

/* --- v2 load helpers -------------------------------------------------- */

/* Split a pipe-delimited line into fields in place, honouring the v2
 * escapes ('\|' -> '|', '\\' -> '\'). Unescaped '|' terminates a field.
 * fields[] receives pointers into line (at most max_fields). Returns the
 * field count, or -1 when the line has a bad escape (a lone '\', or '\'
 * followed by anything other than '|' or '\') or too many fields. */
static int split_escaped_fields(char* line, char** fields, int max_fields) {
    int count = 0;
    char* read = line;
    char* write = line;
    char* field_start = line;
    fields[count++] = field_start;
    while (*read) {
        if (*read == '\\') {
            read++;
            if (*read != '|' && *read != '\\') return -1;
            *write++ = *read++;
        } else if (*read == '|') {
            *write++ = '\0';
            read++;
            if (count >= max_fields) return -1;
            field_start = write;
            fields[count++] = field_start;
        } else {
            *write++ = *read++;
        }
    }
    *write = '\0';
    return count;
}

static int parse_int_strict(const char* s, long* out) {
    if (!s || !*s) return -1;
    char* end = NULL;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno != 0 || !end || *end != '\0') return -1;
    *out = v;
    return 0;
}

static int parse_float_strict(const char* s, float* out) {
    if (!s || !*s) return -1;
    char* end = NULL;
    errno = 0;
    float v = strtof(s, &end);
    if (errno != 0 || !end || *end != '\0' || !isfinite(v)) return -1;
    *out = v;
    return 0;
}

/* Write one field with v2 escaping ('|' -> '\|', '\' -> '\\').
 * A newline or carriage return in the field is rejected: the save must
 * never write a field that would corrupt the line format. Returns 0 on
 * success, -1 on a rejected character or a write error. */
static int write_escaped_field(FILE* f, const char* value) {
    for (const unsigned char* p = (const unsigned char*)value; *p; ++p) {
        if (*p == '\n' || *p == '\r') return -1;
        if (*p == '|' || *p == '\\') {
            if (fputc('\\', f) == EOF) return -1;
        }
        if (fputc(*p, f) == EOF) return -1;
    }
    return 0;
}

static int count_reverse_causal_edges(void) {
    int count = 0;
    for (int i = 0; i < node_count; i++) {
        for (int e = 0; e < nodes[i].edge_count; e++) {
            link_type t = nodes[i].edges[e].type;
            if (t != link_causes && t != link_is_a) continue;
            int j = nodes[i].edges[e].target;
            if (j < 0 || j >= node_count) continue;
            for (int r = 0; r < nodes[j].edge_count; r++) {
                link_type rt = nodes[j].edges[r].type;
                if (nodes[j].edges[r].target == i &&
                    (rt == link_causes || rt == link_is_a)) {
                    count++;
                    break;
                }
            }
        }
    }
    return count;
}

agi_status semantic_web_init(void) {
    if (web_loaded) return AGI_OK;
    node_count = 0;
    last_load_report.loaded_nodes = 0;
    last_load_report.skipped_lines = 0;
    last_load_report.first_bad_line = 0;
    last_load_report.reverse_causal_edges = 0;
    last_load_report.status = 0;

    FILE* f = fopen(SEMANTIC_WEB_FILE, "r");
    if (!f) {
        if (errno == ENOENT) {
            /* First run: no saved web yet is not an error. */
            web_loaded = 1;
            return AGI_OK;
        }
        last_load_report.status = -1;
        return AGI_ERR_IO;
    }

    /* Pass 1: detect the v2 header and count node lines (non-comment,
     * non-empty). The count bounds edge targets before any line is
     * parsed, so forward references to later nodes validate. */
    int is_v2 = 0;
    int total_node_lines = 0;
    char line[2048];
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = '\0';
        if (len == 0) continue;
        if (line[0] == '#') {
            if (!is_v2 && strcmp(line, "# AGI-WEB 2") == 0) is_v2 = 1;
            continue;
        }
        total_node_lines++;
    }
    if (ferror(f)) {
        fclose(f);
        last_load_report.status = -1;
        return AGI_ERR_IO;
    }
    rewind(f);

    /* Pass 2: parse each node line strictly into the live array.
     * A malformed line is counted as skipped and reported, never
     * silently dropped; the load still succeeds (warning status). */
    int edge_fields = is_v2 ? 6 : 4;
    int max_fields = 6 + edge_fields * MAX_WEB_EDGES;
    /* old_index -> new_index for lines that loaded; -1 for skipped lines */
    int* index_map = NULL;
    if (total_node_lines > 0) {
        index_map = (int*)malloc((size_t)total_node_lines * sizeof(int));
        if (!index_map) {
            fclose(f);
            last_load_report.status = -1;
            return AGI_ERR_NOMEM;
        }
        for (int i = 0; i < total_node_lines; i++) index_map[i] = -1;
    }
    int file_node_index = 0; /* index of the node line within the file */
    int lineno = 0;
    int read_error = 0;
    while (fgets(line, sizeof(line), f) && node_count < MAX_WEB_NODES) {
        lineno++;
        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = '\0';
        if (len == 0 || line[0] == '#') continue;

        int this_file_index = file_node_index++;
        web_node cand;
        memset(&cand, 0, sizeof(cand));
        int bad = 0;

        char* fields[6 + 6 * MAX_WEB_EDGES];
        int nfields = split_escaped_fields(line, fields, max_fields);
        if (nfields < 0) {
            bad = 1;
        } else {
            long edge_count = -1;
            if (nfields < 6 || parse_int_strict(fields[5], &edge_count) != 0 ||
                edge_count < 0 || edge_count > MAX_WEB_EDGES) {
                bad = 1;
            } else if (nfields != 6 + (int)edge_count * edge_fields) {
                bad = 1;
            } else {
                /* word / definition / example must fit their buffers */
                if (fields[0][0] == '\0' ||
                    strlen(fields[0]) >= MAX_WORD_LEN ||
                    strlen(fields[1]) >= sizeof(cand.definition) ||
                    strlen(fields[2]) >= sizeof(cand.example)) {
                    bad = 1;
                } else {
                    float familiarity = 0.0f;
                    long last_seen = 0;
                    if (parse_float_strict(fields[3], &familiarity) != 0 ||
                        parse_int_strict(fields[4], &last_seen) != 0) {
                        bad = 1;
                    } else {
                        safe_strcpy(cand.word, fields[0], sizeof(cand.word));
                        safe_strcpy(cand.definition, fields[1], sizeof(cand.definition));
                        safe_strcpy(cand.example, fields[2], sizeof(cand.example));
                        cand.familiarity = familiarity;
                        cand.last_seen = (time_t)last_seen;
                        cand.edge_count = (int)edge_count;
                        for (long e = 0; e < edge_count && !bad; e++) {
                            int base = 6 + (int)e * edge_fields;
                            long target = -1, type = -1, observed = -1, derived = 0;
                            float strength = 0.0f;
                            if (parse_int_strict(fields[base], &target) != 0 ||
                                target < 0 || target >= total_node_lines ||
                                parse_int_strict(fields[base + 1], &type) != 0 ||
                                type < 0 || type >= link_type_count ||
                                parse_float_strict(fields[base + 2], &strength) != 0 ||
                                strength < 0.0f || strength > 1.0f ||
                                parse_int_strict(fields[base + 3], &observed) != 0 ||
                                observed < 0) {
                                bad = 1;
                                break;
                            }
                            if (is_v2) {
                                if (parse_int_strict(fields[base + 4], &derived) != 0 ||
                                    (derived != 0 && derived != 1) ||
                                    fields[base + 5][0] == '\0' ||
                                    strlen(fields[base + 5]) >= sizeof(cand.edges[e].method)) {
                                    bad = 1;
                                    break;
                                }
                                safe_strcpy(cand.edges[e].method, fields[base + 5],
                                            sizeof(cand.edges[e].method));
                            } else {
                                derived = 0;
                                safe_strcpy(cand.edges[e].method, "learned",
                                            sizeof(cand.edges[e].method));
                            }
                            cand.edges[e].target = (int)target;
                            cand.edges[e].type = (link_type)type;
                            cand.edges[e].strength = strength;
                            cand.edges[e].observed = (int)observed;
                            cand.edges[e].derived = (int)derived;
                        }
                    }
                }
            }
        }

        if (bad) {
            last_load_report.skipped_lines++;
            if (last_load_report.first_bad_line == 0)
                last_load_report.first_bad_line = lineno;
            continue;
        }
        index_map[this_file_index] = node_count;
        nodes[node_count++] = cand;
    }
    if (ferror(f)) read_error = 1;

    /* Node lines past the MAX_WEB_NODES cap are skipped, not silently
     * lost: drain the rest of the file and count them. */
    if (!read_error) {
        while (fgets(line, sizeof(line), f)) {
            lineno++;
            size_t len = strlen(line);
            while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) line[--len] = '\0';
            if (len == 0 || line[0] == '#') continue;
            file_node_index++;
            last_load_report.skipped_lines++;
            if (last_load_report.first_bad_line == 0)
                last_load_report.first_bad_line = lineno;
        }
        if (ferror(f)) read_error = 1;
    }
    fclose(f);

    if (read_error) {
        free(index_map);
        node_count = 0;
        last_load_report.status = -1;
        return AGI_ERR_IO;
    }

    /* Remap edge targets from file indices to loaded indices. An edge
     * pointing at a skipped node line is dropped: that can only happen
     * when the file already had a malformed line, and the drop is a
     * consequence of the reported skip, not a silent rewrite. */
    for (int i = 0; i < node_count; i++) {
        int w = 0;
        for (int e = 0; e < nodes[i].edge_count; e++) {
            int old_target = nodes[i].edges[e].target;
            int new_target = (old_target >= 0 && old_target < total_node_lines)
                                 ? index_map[old_target] : -1;
            if (new_target < 0) continue; /* drop: target node was skipped */
            nodes[i].edges[w++] = nodes[i].edges[e];
            nodes[i].edges[w - 1].target = new_target;
        }
        nodes[i].edge_count = w;
    }
    free(index_map);

    last_load_report.loaded_nodes = node_count;
    last_load_report.reverse_causal_edges = count_reverse_causal_edges();
    last_load_report.status = last_load_report.skipped_lines > 0 ? 1 : 0;
    web_loaded = 1;
    return AGI_OK;
}

semantic_web_load_report semantic_web_load_status(void) {
    return last_load_report;
}

agi_status semantic_web_save(void) {
    /* Atomic save (the kg_save pattern): write to a temp file, fsync,
     * then rename over semantic_web.dat, so a crash mid-save cannot
     * truncate the last good snapshot. Always writes v2. */
    const char* filename = SEMANTIC_WEB_FILE;
    size_t filename_length = strlen(filename);
#ifdef _WIN32
    static const char suffix[] = ".tmp";
#else
    static const char suffix[] = ".tmp.XXXXXX";
#endif
    if (filename_length > SIZE_MAX - sizeof(suffix)) return AGI_ERR_IO;
    char* temporary = (char*)malloc(filename_length + sizeof(suffix));
    if (!temporary) return AGI_ERR_NOMEM;
    (void)snprintf(temporary, filename_length + sizeof(suffix),
                   "%s%s", filename, suffix);

    FILE* f = NULL;
#ifndef _WIN32
    int fd = -1;
    fd = mkstemp(temporary);
    if (fd < 0) {
        free(temporary);
        return AGI_ERR_IO;
    }
    f = fdopen(fd, "w");
    if (!f) {
        (void)close(fd);
        (void)unlink(temporary);
        free(temporary);
        return AGI_ERR_IO;
    }
#else
    f = fopen(temporary, "w");
    if (!f) {
        free(temporary);
        return AGI_ERR_IO;
    }
#endif

    int ok = fprintf(f, "# AGI-WEB 2\n") >= 0 &&
             fprintf(f, "# Format: word|definition|example|familiarity|last_seen|edge_count|(target|type|strength|observed|derived|method)*\n") >= 0;

    for (int i = 0; ok && i < node_count; i++) {
        ok = write_escaped_field(f, nodes[i].word) == 0 &&
             fputc('|', f) != EOF &&
             write_escaped_field(f, nodes[i].definition) == 0 &&
             fputc('|', f) != EOF &&
             write_escaped_field(f, nodes[i].example) == 0 &&
             fprintf(f, "|%.3f|%" PRIdMAX "|%d",
                     (double)nodes[i].familiarity, (intmax_t)nodes[i].last_seen,
                     nodes[i].edge_count) >= 0;
        for (int e = 0; ok && e < nodes[i].edge_count; e++) {
            ok = fprintf(f, "|%d|%d|%.3f|%d|%d|",
                         nodes[i].edges[e].target,
                         (int)nodes[i].edges[e].type,
                         (double)nodes[i].edges[e].strength,
                         nodes[i].edges[e].observed,
                         nodes[i].edges[e].derived) >= 0 &&
                 write_escaped_field(f, nodes[i].edges[e].method) == 0;
        }
        if (ok && fprintf(f, "\n") < 0) ok = 0;
    }
    if (ok && fflush(f) != 0) ok = 0;
#ifdef _WIN32
    if (ok && _commit(_fileno(f)) != 0) ok = 0;
    if (fclose(f) != 0) ok = 0;
    if (ok && !MoveFileExA(temporary, filename,
                           MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) ok = 0;
    if (!ok) (void)remove(temporary);
#else
    if (ok && fsync(fd) != 0) ok = 0;
    if (fclose(f) != 0) ok = 0;
    if (ok && rename(temporary, filename) != 0) ok = 0;
    if (!ok) (void)unlink(temporary);
#endif
    free(temporary);
    return ok ? AGI_OK : AGI_ERR_IO;
}

static int normchar(char c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    return c;
}

int semantic_web_find(const char* word) {
    if (!word) return -1;
    for (int i = 0; i < node_count; i++) {
        const char* a = word;
        const char* b = nodes[i].word;
        int match = 1;
        while (*a && *b) {
            if (normchar(*a) != normchar(*b)) { match = 0; break; }
            a++; b++;
        }
        if (match && *a == '\0' && *b == '\0') return i;
    }
    return -1;
}

int semantic_web_add_word(const char* word) {
    if (node_count >= MAX_WEB_NODES) return -1;
    int idx = semantic_web_find(word);
    if (idx >= 0) return idx;

    idx = node_count++;
    safe_strcpy(nodes[idx].word, word, sizeof(nodes[idx].word));
    nodes[idx].definition[0] = '\0';
    nodes[idx].example[0] = '\0';
    nodes[idx].familiarity = 0.1f;
    nodes[idx].last_seen = time(NULL);
    nodes[idx].edge_count = 0;
    return idx;
}

void semantic_web_add_definition(int idx, const char* def) {
    if (idx < 0 || idx >= node_count || !def) return;
    safe_strcpy(nodes[idx].definition, def, sizeof(nodes[idx].definition));
    nodes[idx].familiarity = fminf(1.0f, nodes[idx].familiarity + 0.3f);
    semantic_web_save();
}

void semantic_web_add_example(int idx, const char* ex) {
    if (idx < 0 || idx >= node_count || !ex) return;
    safe_strcpy(nodes[idx].example, ex, sizeof(nodes[idx].example));
    semantic_web_save();
}

float semantic_web_familiarity(int idx) {
    if (idx < 0 || idx >= node_count) return 0.0f;
    return nodes[idx].familiarity;
}

void semantic_web_seen(int idx) {
    if (idx < 0 || idx >= node_count) return;
    nodes[idx].last_seen = time(NULL);
    nodes[idx].familiarity = fminf(1.0f, nodes[idx].familiarity + 0.05f);
}

int semantic_web_get_or_create(const char* word) {
    if (!word) return -1;
    int idx = semantic_web_find(word);
    if (idx >= 0) return idx;
    return semantic_web_add_word(word);
}

void semantic_web_link(int from, int to, link_type type) {
    if (from < 0 || from >= node_count || to < 0 || to >= node_count) return;
    if (from == to) return;

    for (int e = 0; e < nodes[from].edge_count; e++) {
        if (nodes[from].edges[e].target == to && nodes[from].edges[e].type == type) {
            nodes[from].edges[e].strength = fminf(1.0f, nodes[from].edges[e].strength + 0.1f);
            nodes[from].edges[e].observed++;
            return;
        }
    }

    if (nodes[from].edge_count < MAX_WEB_EDGES) {
        int e = nodes[from].edge_count++;
        nodes[from].edges[e].target = to;
        nodes[from].edges[e].type = type;
        nodes[from].edges[e].strength = 0.5f;
        nodes[from].edges[e].observed = 1;
        nodes[from].edges[e].derived = 0;
        safe_strcpy(nodes[from].edges[e].method, "learned",
                    sizeof(nodes[from].edges[e].method));
    }
}

int semantic_web_link_derived(const char* from, const char* to, int type,
                              float strength, const char* method) {
    if (!from || !to) return -1;
    if (type < 0 || type >= link_type_count) return -1;
    if (!isfinite(strength)) return -1;
    if (strength < 0.0f) strength = 0.0f;
    if (strength > 1.0f) strength = 1.0f;

    int fi = semantic_web_get_or_create(from);
    int ti = semantic_web_get_or_create(to);
    if (fi < 0 || ti < 0 || fi == ti) return -1;

    for (int e = 0; e < nodes[fi].edge_count; e++) {
        if (nodes[fi].edges[e].target == ti && nodes[fi].edges[e].type == (link_type)type) {
            /* Edge already exists: strengthen it, but never stamp
             * inferred provenance onto a learned edge. */
            nodes[fi].edges[e].strength = fminf(1.0f, nodes[fi].edges[e].strength + 0.1f);
            nodes[fi].edges[e].observed++;
            return 0;
        }
    }

    if (nodes[fi].edge_count >= MAX_WEB_EDGES) return -1;
    int e = nodes[fi].edge_count++;
    nodes[fi].edges[e].target = ti;
    nodes[fi].edges[e].type = (link_type)type;
    nodes[fi].edges[e].strength = strength;
    nodes[fi].edges[e].observed = 1;
    nodes[fi].edges[e].derived = 1;
    safe_strcpy(nodes[fi].edges[e].method,
                (method && method[0]) ? method : "learned",
                sizeof(nodes[fi].edges[e].method));
    return 0;
}

void semantic_web_link_by_name(const char* from, const char* to, link_type type) {
    if (!from || !to) return;
    int fi = semantic_web_get_or_create(from);
    int ti = semantic_web_get_or_create(to);
    semantic_web_link(fi, ti, type);
    /* Milestone C (design §2.4): causes and is_a are asymmetric — the
     * reverse edge is never created. All other types link both
     * directions as before (related/synonym/antonym are symmetric by
     * nature). This is the same fix as semantic_feed_web's; without it
     * learn_from_input keeps writing reverse-causal edges. */
    if (type != link_causes && type != link_is_a)
        semantic_web_link(ti, fi, type);
    semantic_web_save();
}

float semantic_web_connection_strength(int from, int to) {
    if (from < 0 || from >= node_count || to < 0 || to >= node_count) return 0.0f;
    for (int e = 0; e < nodes[from].edge_count; e++) {
        if (nodes[from].edges[e].target == to) return nodes[from].edges[e].strength;
    }
    return 0.0f;
}

int semantic_web_related_count(int idx, link_type type) {
    if (idx < 0 || idx >= node_count) return 0;
    int count = 0;
    for (int e = 0; e < nodes[idx].edge_count; e++) {
        if (nodes[idx].edges[e].type == type) count++;
    }
    return count;
}

int semantic_web_unlink(const char* from, const char* to, int type) {
    if (!from || !to) return -1;
    if (type < 0 || type >= link_type_count) return -1;
    int fi = semantic_web_find(from);
    int ti = semantic_web_find(to);
    if (fi < 0 || ti < 0) return -1;

    int found = -1;
    for (int e = 0; e < nodes[fi].edge_count; e++) {
        if (nodes[fi].edges[e].target == ti && nodes[fi].edges[e].type == (link_type)type) {
            found = e;
            break;
        }
    }
    if (found < 0) return -1;

    for (int k = found; k < nodes[fi].edge_count - 1; k++) {
        nodes[fi].edges[k] = nodes[fi].edges[k + 1];
    }
    nodes[fi].edge_count--;
    return semantic_web_save() == AGI_OK ? 0 : -1;
}

int semantic_web_random_connected(int idx, link_type type, char* buf, int buf_size) {
    if (idx < 0 || idx >= node_count || !buf) return 0;
    int candidates[MAX_WEB_EDGES];
    int cand_count = 0;
    for (int e = 0; e < nodes[idx].edge_count; e++) {
        if (nodes[idx].edges[e].type == type) {
            candidates[cand_count++] = nodes[idx].edges[e].target;
        }
    }
    if (cand_count == 0) {
        for (int e = 0; e < nodes[idx].edge_count; e++) {
            if (nodes[idx].edges[e].strength > 0.3f) {
                candidates[cand_count++] = nodes[idx].edges[e].target;
            }
        }
    }
    if (cand_count == 0) return 0;
    int pick = candidates[rand() % cand_count];
    safe_strcpy(buf, nodes[pick].word, (size_t)buf_size);
    return 1;
}

static int is_stop_word(const char* word) {
    const char* stops[] = {
        "the","a","an","is","are","was","were","be","been","being",
        "have","has","had","do","does","did","will","would","could",
        "should","may","might","shall","can","i","you","he","she",
        "it","we","they","me","him","her","us","them","my","your",
        "his","its","our","their","this","that","these","those",
        "and","or","but","if","because","as","until","while","of",
        "at","by","for","with","about","to","from","in","on","not",
        "no","how","what","why","who","where","when","which","am",
        "been","being","having","doing","does","did","just","very",
        "too","so","also","now","then","than","more","most","some",
        "any","each","every","all","both","few","many","much",
        "such","only","own","same","other","into","onto","upon",
        "per","via","through","during","before","after","above",
        "below","between","among","against","without","within",
        "along","across","behind","beneath","beside","beyond",
        "down","near","off","out","over","under","up","again",
        "ever","never","always","often","seldom","might","must",
        "need","dare","ought","used","tell","told","ask","asked",
        "say","said","think","thought","know","knew","known",
        "want","wanted","need","needed","like","liked","go","went",
        "gone","come","came","take","took","taken","give","gave",
        "given","make","made","let","gets","get","got","seen"
    };
    int n = sizeof(stops) / sizeof(stops[0]);
    char lower[32];
    safe_strcpy(lower, word, sizeof(lower));
    for (int i = 0; lower[i]; i++) lower[i] = (char)tolower((unsigned char)lower[i]);
    for (int i = 0; i < n; i++) {
        if (strcmp(lower, stops[i]) == 0) return 1;
    }
    return 0;
}

void semantic_web_learn_from_input(const char* input) {
    if (!input) return;

    char copy[512];
    safe_strcpy(copy, input, sizeof(copy));

    char* words[64];
    int word_count = 0;

    char* tok = strtok(copy, " \t\n.,!?;:\"'()");
    while (tok && word_count < 64) {
        for (int i = 0; tok[i]; i++) tok[i] = (char)tolower((unsigned char)tok[i]);
        if (strlen(tok) > 1 && !is_stop_word(tok)) {
            words[word_count++] = tok;
            int idx = semantic_web_get_or_create(tok);
            semantic_web_seen(idx);
        }
        tok = strtok(NULL, " \t\n.,!?;:\"'()");
    }

    for (int i = 0; i < word_count; i++) {
        for (int j = i + 1; j < word_count && j < i + 4; j++) {
            semantic_web_link_by_name(words[i], words[j], link_related);
        }
    }

    char* cause = strstr(input, " causes ");
    if (cause) {
        char before[48] = {0}, after[48] = {0};
        int pre_len = (int)(cause - input);
        if (pre_len > 0 && pre_len < 48) {
            strncpy(before, input, (size_t)pre_len);
            before[pre_len] = '\0';
            char* last_space = strrchr(before, ' ');
            if (last_space) {
                safe_strcpy(before, last_space + 1, sizeof(before));
            }
            safe_strcpy(after, cause + 8, sizeof(after));
            char* space = strchr(after, ' ');
            if (space) *space = '\0';
            char* punct = strchr(after, '.');
            if (punct) *punct = '\0';
            if (strlen(before) > 1 && strlen(after) > 1) {
                semantic_web_link_by_name(before, after, link_causes);
            }
        }
    }

    char* is_a = strstr(input, " is a ");
    if (!is_a) is_a = strstr(input, " is an ");
    if (is_a) {
        char before[48] = {0}, after[48] = {0};
        int pre_len = (int)(is_a - input);
        if (pre_len > 0 && pre_len < 48) {
            strncpy(before, input, (size_t)pre_len);
            char* last_space = strrchr(before, ' ');
            if (last_space) {
                safe_strcpy(before, last_space + 1, sizeof(before));
            }
            const char* after_src = is_a + (is_a[5] == 'n' ? 7 : 6);
            safe_strcpy(after, after_src, sizeof(after));
            char* space = strchr(after, ' ');
            if (space) *space = '\0';
            char* punct = strchr(after, '.');
            if (punct) *punct = '\0';
            if (strlen(before) > 1 && strlen(after) > 1) {
                semantic_web_link_by_name(before, after, link_is_a);
            }
        }
    }

    char* means = strstr(input, " means ");
    if (means) {
        char before[48] = {0};
        int pre_len = (int)(means - input);
        if (pre_len > 0 && pre_len < 48) {
            strncpy(before, input, (size_t)pre_len);
            char* last_space = strrchr(before, ' ');
            if (last_space) {
                safe_strcpy(before, last_space + 1, sizeof(before));
            }
            int idx = semantic_web_get_or_create(before);
            if (nodes[idx].definition[0] == '\0') {
                semantic_web_add_definition(idx, means + 7);
            }
        }
    }

    char* similar = strstr(input, " similar to ");
    if (similar) {
        char before[48] = {0}, after[64] = {0};
        int pre_len = (int)(similar - input);
        if (pre_len > 0 && pre_len < 48) {
            strncpy(before, input, (size_t)pre_len);
            char* last_space = strrchr(before, ' ');
            if (last_space) {
                safe_strcpy(before, last_space + 1, sizeof(before));
            }
            safe_strcpy(after, similar + 12, sizeof(after));
            char* space = strchr(after, ' ');
            if (space) *space = '\0';
            char* punct = strchr(after, '.');
            if (punct) *punct = '\0';
            if (strlen(before) > 1 && strlen(after) > 1) {
                semantic_web_link_by_name(before, after, link_synonym);
            }
        }
    }

    char* opposite = strstr(input, " opposite of ");
    if (opposite) {
        char before[48] = {0}, after[64] = {0};
        int pre_len = (int)(opposite - input);
        if (pre_len > 0 && pre_len < 48) {
            strncpy(before, input, (size_t)pre_len);
            char* last_space = strrchr(before, ' ');
            if (last_space) {
                safe_strcpy(before, last_space + 1, sizeof(before));
            }
            safe_strcpy(after, opposite + 13, sizeof(after));
            char* space = strchr(after, ' ');
            if (space) *space = '\0';
            char* punct = strchr(after, '.');
            if (punct) *punct = '\0';
            if (strlen(before) > 1 && strlen(after) > 1) {
                semantic_web_link_by_name(before, after, link_antonym);
            }
        }
    }

    semantic_web_save();
}

static void str_lower(char* s) {
    if (!s) return;
    for (; *s; s++) *s = (char)tolower((unsigned char)*s);
}

static void cap_first(char* s) {
    if (!s || !*s) return;
    s[0] = (char)toupper((unsigned char)s[0]);
}

int semantic_web_generate(const char* input, char* output, int output_size) {
    if (!input || !output) return 0;
    output[0] = '\0';

    char copy[512];
    safe_strcpy(copy, input, sizeof(copy));

    char* words[32];
    int word_count = 0;

    char* tok = strtok(copy, " \t\n.,!?;:\"'()");
    while (tok && word_count < 32) {
        str_lower(tok);
        if (strlen(tok) > 1 && !is_stop_word(tok)) {
            words[word_count++] = tok;
        }
        tok = strtok(NULL, " \t\n.,!?;:\"'()");
    }

    if (word_count == 0) return 0;

    struct {
        int node_idx;
        float score;
        int link_type;
        int has_def;
        int has_example;
        int link_count;
    } candidates[32];

    int cand_count = 0;
    for (int w = 0; w < word_count && cand_count < 32; w++) {
        int idx = semantic_web_find(words[w]);
        if (idx < 0) {
            int new_idx = semantic_web_add_word(words[w]);
            semantic_web_seen(new_idx);
            continue;
        }
        semantic_web_seen(idx);

        int link_types_used[link_type_count] = {0};
        for (int e = 0; e < nodes[idx].edge_count; e++) {
            int lt = (int)nodes[idx].edges[e].type;
            if (lt >= 0 && lt < link_type_count) link_types_used[lt]++;
        }

        int total_links = nodes[idx].edge_count;
        int has_def = nodes[idx].definition[0] != '\0';
        int has_ex = nodes[idx].example[0] != '\0';

        float base = nodes[idx].familiarity * 10.0f;
        if (has_def) base += 20.0f;
        if (has_ex) base += 10.0f;
        base += (float)total_links * 5.0f;

        int best_lt = -1;
        int best_lt_count = 0;
        for (int t = 0; t < link_type_count; t++) {
            if (link_types_used[t] > best_lt_count) {
                best_lt_count = link_types_used[t];
                best_lt = t;
            }
        }

        candidates[cand_count].node_idx = idx;
        candidates[cand_count].score = base;
        candidates[cand_count].link_type = best_lt;
        candidates[cand_count].has_def = has_def;
        candidates[cand_count].has_example = has_ex;
        candidates[cand_count].link_count = total_links;
        cand_count++;
    }

    if (cand_count == 0) return 0;

    int best = 0;
    for (int i = 1; i < cand_count; i++) {
        if (candidates[i].score > candidates[best].score) best = i;
    }

    int idx = candidates[best].node_idx;
    int lt = candidates[best].link_type;
    char buf[512] = {0};

    if (candidates[best].has_def) {
        safe_snprintf(buf, sizeof(buf), "%s means: %s",
                      nodes[idx].word, nodes[idx].definition);
    } else if (lt >= 0 && lt < link_type_count && candidates[best].link_count > 0) {
        char related[64] = {0};
        if (semantic_web_random_connected(idx, (link_type)lt, related, sizeof(related))) {
            if (lt == link_synonym) {
                safe_snprintf(buf, sizeof(buf), "%s is similar to %s",
                              nodes[idx].word, related);
            } else if (lt == link_antonym) {
                safe_snprintf(buf, sizeof(buf), "%s is the opposite of %s",
                              nodes[idx].word, related);
            } else if (lt == link_is_a) {
                safe_snprintf(buf, sizeof(buf), "%s is a type of %s",
                              nodes[idx].word, related);
            } else if (lt == link_causes) {
                safe_snprintf(buf, sizeof(buf), "%s causes %s",
                              nodes[idx].word, related);
            } else {
                safe_snprintf(buf, sizeof(buf), "%s relates to %s",
                              nodes[idx].word, related);
            }
        }
    } else if (candidates[best].has_example) {
        safe_snprintf(buf, sizeof(buf), "I recall: %s", nodes[idx].example);
    } else if (nodes[idx].familiarity > 0.3f) {
        safe_snprintf(buf, sizeof(buf), "I know %s", nodes[idx].word);
    } else {
        safe_snprintf(buf, sizeof(buf), "I want to learn about %s", nodes[idx].word);
    }

    if (buf[0]) {
        cap_first(buf);
        size_t blen = strlen(buf);
        if (blen > 0 && buf[blen-1] != '.' && buf[blen-1] != '?' && buf[blen-1] != '!') {
            if (blen < sizeof(buf) - 2) { buf[blen] = '.'; buf[blen+1] = '\0'; }
        }
        safe_strcpy(output, buf, (size_t)output_size);
        return 1;
    }

    return 0;
}

int semantic_web_node_count(void) {
    return node_count;
}

const web_node* semantic_web_node(int idx) {
    if (idx < 0 || idx >= node_count) return NULL;
    return &nodes[idx];
}

void semantic_web_evolve(void) {
    for (int i = 0; i < node_count; i++) {
        time_t now = time(NULL);
        if (now - nodes[i].last_seen > 86400 * 30) {
            nodes[i].familiarity *= 0.95f;
            if (nodes[i].familiarity < 0.05f) nodes[i].familiarity = 0.05f;
        }
        for (int e = 0; e < nodes[i].edge_count; e++) {
            if (nodes[i].edges[e].observed > 5) {
                nodes[i].edges[e].strength = fminf(1.0f, nodes[i].edges[e].strength + 0.02f);
            }
        }
    }
    semantic_web_save();
}
