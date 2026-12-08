#define _POSIX_C_SOURCE 200809L

#include "knowledge_graph.h"

#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
#ifdef _MSC_VER
#include <io.h>
#ifndef _SSIZE_T_DEFINED
typedef ptrdiff_t ssize_t;
#define _SSIZE_T_DEFINED
#endif
static ssize_t kg_getline(char **lineptr, size_t *n, FILE *stream) {
    if (!lineptr || !n || !stream) return -1;
    if (!*lineptr || *n == 0) {
        *n = 128;
        *lineptr = (char *)malloc(*n);
        if (!*lineptr) return -1;
    }
    size_t length = 0;
    int ch = EOF;
    while ((ch = fgetc(stream)) != EOF) {
        if (length + 1 >= *n) {
            size_t next = *n * 2;
            char *grown = (char *)realloc(*lineptr, next);
            if (!grown) return -1;
            *lineptr = grown;
            *n = next;
        }
        (*lineptr)[length++] = (char)ch;
        if (ch == '\n') break;
    }
    if (length == 0 && ch == EOF) return -1;
    (*lineptr)[length] = '\0';
    return (ssize_t)length;
}
#define getline kg_getline
#else
#include <unistd.h>
#endif

typedef struct {
    char *subject;
    char *predicate;
    char *object;
} Triple;

static Triple *triples = NULL;
static size_t triple_count = 0;
static size_t capacity = 0;

static char *copy_string(const char *value) {
    if (!value) return NULL;
    size_t length = strlen(value);
    char *copy = malloc(length + 1);
    if (copy) memcpy(copy, value, length + 1);
    return copy;
}

int kg_init(void) {
    if (triples) return 0;
    capacity = 32;
    triples = calloc(capacity, sizeof(*triples));
    if (!triples) {
        capacity = 0;
        return -1;
    }
    triple_count = 0;
    return 0;
}

void kg_cleanup(void) {
    if (!triples) return;
    for (size_t i = 0; i < triple_count; ++i) {
        free(triples[i].subject);
        free(triples[i].predicate);
        free(triples[i].object);
    }
    free(triples);
    triples = NULL;
    triple_count = 0;
    capacity = 0;
}

static int add_triple(const char *subject, const char *predicate, const char *object) {
    if (!triples && kg_init() != 0) return -1;
    if (triple_count == capacity) {
        if (capacity > SIZE_MAX / 2 || capacity * 2 > SIZE_MAX / sizeof(*triples)) return -1;
        size_t next_capacity = capacity * 2;
        Triple *grown = realloc(triples, next_capacity * sizeof(*triples));
        if (!grown) return -1;
        triples = grown;
        capacity = next_capacity;
    }

    char *s = copy_string(subject);
    char *p = copy_string(predicate);
    char *o = copy_string(object);
    if (!s || !p || !o) {
        free(s);
        free(p);
        free(o);
        return -1;
    }

    triples[triple_count].subject = s;
    triples[triple_count].predicate = p;
    triples[triple_count].object = o;
    ++triple_count;
    return 0;
}

int kg_add(const char *subject, const char *predicate, const char *object) {
    if (!subject || !predicate || !object) return -1;
    return add_triple(subject, predicate, object);
}

char *kg_query(const char *subject, const char *predicate, const char *object) {
    if (!triples || !subject) return NULL;
    for (size_t i = 0; i < triple_count; ++i) {
        const Triple *item = &triples[i];
        if (strcmp(item->subject, subject) == 0 &&
            (!predicate || strcmp(item->predicate, predicate) == 0) &&
            (!object || strcmp(item->object, object) == 0)) {
            return copy_string(item->object);
        }
    }
    return NULL;
}

static int decode_field(char *field) {
    char *read_pos = field;
    char *write_pos = field;
    while (*read_pos) {
        if (*read_pos != '\\') {
            *write_pos++ = *read_pos++;
            continue;
        }
        ++read_pos;
        if (!*read_pos) return -1;
        switch (*read_pos++) {
            case '\\': *write_pos++ = '\\'; break;
            case 't': *write_pos++ = '\t'; break;
            case 'n': *write_pos++ = '\n'; break;
            case 'r': *write_pos++ = '\r'; break;
            default: return -1;
        }
    }
    *write_pos = '\0';
    return 0;
}

static int parse_record(char *line, bool escaped) {
    char *first = strchr(line, '\t');
    if (!first) return -1;
    *first++ = '\0';
    char *second = strchr(first, '\t');
    if (!second) return -1;
    *second++ = '\0';
    if (strchr(second, '\t')) return -1;
    if (escaped && (decode_field(line) != 0 ||
                    decode_field(first) != 0 ||
                    decode_field(second) != 0)) return -1;
    return kg_add(line, first, second);
}

int kg_load(const char *filename) {
    if (!filename || (!triples && kg_init() != 0)) return -1;
    FILE *file = fopen(filename, "r");
    if (!file) return errno == ENOENT ? 0 : -1;

    char *line = NULL;
    size_t line_capacity = 0;
    size_t starting_count = triple_count;
    bool success = true;
    bool first_line = true;
    bool escaped_format = false;
    ssize_t length;

    while ((length = getline(&line, &line_capacity, file)) != -1) {
        while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r'))
            line[--length] = '\0';
        if (first_line) {
            first_line = false;
            if (strcmp(line, "# AGI-KG 1") == 0) {
                escaped_format = true;
                continue;
            }
        }
        if (parse_record(line, escaped_format) != 0) {
            success = false;
            break;
        }
    }
    if (ferror(file)) success = false;
    free(line);
    if (fclose(file) != 0) success = false;

    if (!success) {
        while (triple_count > starting_count) {
            Triple *item = &triples[--triple_count];
            free(item->subject);
            free(item->predicate);
            free(item->object);
            item->subject = NULL;
            item->predicate = NULL;
            item->object = NULL;
        }
        return -1;
    }
    return 1;
}

static int write_escaped(FILE *file, const char *value) {
    for (const unsigned char *p = (const unsigned char *)value; *p; ++p) {
        const char *escape = NULL;
        switch (*p) {
            case '\\': escape = "\\\\"; break;
            case '\t': escape = "\\t"; break;
            case '\n': escape = "\\n"; break;
            case '\r': escape = "\\r"; break;
            default:
                if (fputc(*p, file) == EOF) return -1;
                continue;
        }
        if (fputs(escape, file) == EOF) return -1;
    }
    return 0;
}

int kg_save(const char *filename) {
    if (!filename || !triples) return -1;
    size_t filename_length = strlen(filename);
#ifdef _WIN32
    static const char suffix[] = ".tmp";
#else
    static const char suffix[] = ".tmp.XXXXXX";
#endif
    if (filename_length > SIZE_MAX - sizeof(suffix)) return -1;
    char *temporary = malloc(filename_length + sizeof(suffix));
    if (!temporary) return -1;
    (void)snprintf(temporary, filename_length + sizeof(suffix),
                   "%s%s", filename, suffix);

    FILE *file = NULL;
#ifndef _WIN32
    int fd = -1;
#endif

#ifdef _WIN32
    file = fopen(temporary, "w");
    if (!file) {
        free(temporary);
        return -1;
    }
#else
    fd = mkstemp(temporary);
    if (fd < 0) {
        free(temporary);
        return -1;
    }
    file = fdopen(fd, "w");
    if (!file) {
        (void)close(fd);
        (void)unlink(temporary);
        free(temporary);
        return -1;
    }
#endif

    int status = fputs("# AGI-KG 1\n", file) == EOF ? -1 : 0;
    for (size_t i = 0; status == 0 && i < triple_count; ++i) {
        const Triple *item = &triples[i];
        if (write_escaped(file, item->subject) != 0 ||
            fputc('\t', file) == EOF ||
            write_escaped(file, item->predicate) != 0 ||
            fputc('\t', file) == EOF ||
            write_escaped(file, item->object) != 0 ||
            fputc('\n', file) == EOF) status = -1;
    }
    if (status == 0 && fflush(file) != 0) status = -1;
#ifdef _WIN32
    if (status == 0 && _commit(_fileno(file)) != 0) status = -1;
    if (fclose(file) != 0) status = -1;
    if (status == 0 &&
        !MoveFileExA(temporary, filename,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) status = -1;
    if (status != 0) (void)remove(temporary);
#else
    if (status == 0 && fsync(fd) != 0) status = -1;
    if (fclose(file) != 0) status = -1;
    if (status == 0 && rename(temporary, filename) != 0) status = -1;
    if (status != 0) (void)unlink(temporary);
#endif
    free(temporary);
    return status;
}

/* --- knowledge_graph module wrapper -------------------------------------
 * Folded in from the former knowledge_graph_module (2026-12-05 checkup,
 * issue #11). The module API is implemented on the kg_* triple core
 * above; the old Node/Edge arrays are gone. Guarded by KG_CORE_ONLY so
 * tests/test_knowledge_graph.c can link the core standalone.
 */
#ifndef KG_CORE_ONLY

#include "context.h"
#include "knowledge.h"
#include "reasoning.h"
#include <time.h>

static KnowledgeGraphState kg_module_state = {0};
static bool kg_store_loaded = false;
static int kg_store_load_status = 0;

void knowledge_graph_add_node(KnowledgeGraphState* kg, const char* id, const char* label) {
    if (!kg || !id || !label) return;

    char* existing = kg_query(id, "label", NULL);
    if (existing) {
        free(existing);
        return;
    }
    if (kg_add(id, "label", label) == 0) {
        kg->node_count++;
        kg->last_update = time(NULL);
    }
}

void knowledge_graph_add_edge(KnowledgeGraphState* kg, const char* from, const char* to, const char* relation) {
    if (!kg || !from || !to || !relation) return;

    char* existing = kg_query(from, relation, to);
    if (existing) {
        free(existing);
        return;
    }
    if (kg_add(from, relation, to) == 0) {
        kg->edge_count++;
        kg->last_update = time(NULL);
    }
}

const char** knowledge_graph_query(KnowledgeGraphState* kg, const char* node_id, int* result_count) {
    if (!kg || !node_id || !result_count) return NULL;

    static char results[10][64];
    static const char* result_ptrs[10];
    *result_count = 0;

    for (size_t i = 0; i < triple_count && *result_count < 10; i++) {
        if (strcmp(triples[i].subject, node_id) == 0 &&
            strcmp(triples[i].predicate, "label") != 0) {
            strncpy(results[*result_count], triples[i].object, 63);
            results[*result_count][63] = '\0';
            result_ptrs[*result_count] = results[*result_count];
            (*result_count)++;
        }
    }

    return result_ptrs;
}

void knowledge_graph_init(void* state) {
    KnowledgeGraphState* kg = (KnowledgeGraphState*)state;
    if (!kg) return;
    kg->node_count = 0;
    kg->edge_count = 0;
    kg->last_update = time(NULL);

    if (kg_init() != 0) {
        kg_store_load_status = -1;
        fprintf(stderr, "[Knowledge Graph] Failed to initialize triple storage.\n");
        return;
    }

    if (!kg_store_loaded) {
        int load_result = kg_load("knowledge_graph.dat");
        kg_store_load_status = load_result;
        if (load_result < 0) {
            fprintf(stderr, "[Knowledge Graph] Could not load knowledge_graph.dat; starting with an empty graph.\n");
        }
        kg_store_loaded = true;
    }
    for (size_t i = 0; i < triple_count; ++i) {
        if (strcmp(triples[i].predicate, "label") == 0) {
            kg->node_count++;
        } else {
            kg->edge_count++;
        }
    }

    knowledge_graph_add_node(kg, "self", "I");
    knowledge_graph_add_node(kg, "learn", "learning");
    knowledge_graph_add_node(kg, "know", "knowledge");
    knowledge_graph_add_node(kg, "exist", "existence");

    knowledge_graph_add_edge(kg, "self", "learn", "enables");
    knowledge_graph_add_edge(kg, "learn", "know", "produces");
    knowledge_graph_add_edge(kg, "self", "exist", "is");
}

int knowledge_graph_reload(void) {
    kg_cleanup();
    kg_store_loaded = false;
    kg_store_load_status = -1;
    knowledge_graph_init(&kg_module_state);
    return kg_store_load_status < 0 ? -1 : 0;
}

int knowledge_graph_load_status(void) {
    return kg_store_load_status;
}

void knowledge_graph_run(void* state) {
    KnowledgeGraphState* kg = (KnowledgeGraphState*)state;
    SystemContext* ctx = agi_context();
    if (!kg || !ctx) return;

    KnowledgeState* k = knowledge_module_state();
    ReasoningState* r = reasoning_module_state();

    if (k && rand() % 100 < 10) {
        for (int i = 0; i < 3 && i < k->fact_count; i++) {
            char node_id[64];
            snprintf(node_id, 64, "fact_%d", i);
            knowledge_graph_add_node(kg, node_id, k->facts[i]);
        }

        if (k->fact_count >= 2) {
            knowledge_graph_add_edge(kg, "fact_0", "fact_1", "relates_to");
        }
    }

    if (r && r->conclusion_count > 0 && rand() % 100 < 5) {
        for (int i = 0; i < r->conclusion_count && i < 3; i++) {
            char node_id[64];
            snprintf(node_id, 64, "concl_%d", i);
            knowledge_graph_add_node(kg, node_id, r->conclusions[i].conclusion);
            knowledge_graph_add_edge(kg, "self", node_id, "thinks");
        }
    }

    float connectivity = (float)kg->edge_count / 256.0f;
    if (connectivity > 0.3f) {
        emit_action(ctx, 1, connectivity * 0.3f, 3);
    }

    kg->last_update = time(NULL);
}

void knowledge_graph_cleanup(void* state) {
    KnowledgeGraphState* kg = (KnowledgeGraphState*)state;
    if (kg) {
        if (kg_save("knowledge_graph.dat") != 0) {
            fprintf(stderr, "[Knowledge Graph] Failed to save knowledge_graph.dat.\n");
        }
        printf("[Knowledge Graph] Nodes: %d, Edges: %d\n", kg->node_count, kg->edge_count);
    }
}

KnowledgeGraphState* knowledge_graph_module_state(void) {
    return &kg_module_state;
}

Module* knowledge_graph_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "knowledge_graph", &kg_module_state,
                      knowledge_graph_init, knowledge_graph_run, knowledge_graph_cleanup);
    }
    return &m;
}

#endif /* KG_CORE_ONLY */
