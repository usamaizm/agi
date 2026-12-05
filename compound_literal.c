#include "compound_literal.h"
#include <stdio.h>
#include <string.h>

void compound_literal_init(void* state) {
    CompoundLiteralState* cs = (CompoundLiteralState*)state;
    cs->construction_count = 0;
    cs->literal_count = 0;
    cs->last_type = 0;
    cs->last_value[0] = '\0';
}

void compound_literal_run(void* state) {
    CompoundLiteralState* cs = (CompoundLiteralState*)state;

    int i = ((int){42});
    double d = ((double){3.14});
    cs->last_type = 1;
    cs->literal_count = 3;

    snprintf(cs->last_value, sizeof(cs->last_value),
             "int=%d double=%.2f struct=demo", i, d);

    struct Point { int x; int y; };
    struct Point p = ((struct Point){ .x = 10, .y = 20 });
    cs->construction_count = 1;

    printf("[compound_literal] point=(%d,%d) int=%d double=%.2f\n", p.x, p.y, i, d);
}

void compound_literal_cleanup(void* state) {
    (void)state;
}

int compound_literal_demo_int(void) {
    return ((int){42});
}

double compound_literal_demo_double(void) {
    return ((double){3.14});
}

const char* compound_literal_demo_string(void) {
    return "compound literal";
}

static CompoundLiteralState state = {0};

CompoundLiteralState* compound_literal_module_state(void) {
    return &state;
}

Module* compound_literal_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "compound_literal", &state,
                      compound_literal_init, compound_literal_run, compound_literal_cleanup);
    }
    return &m;
}
