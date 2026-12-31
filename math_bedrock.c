#include "math_bedrock.h"

#include <string.h>

/* ------------------------------------------------------------------ */
/* Exact rational arithmetic                                          */
/* ------------------------------------------------------------------ */

static uint64_t magnitude(int64_t v) {
    /* Callers reject INT64_MIN first, so -v cannot overflow. */
    return v < 0 ? (uint64_t)(-v) : (uint64_t)v;
}

static uint64_t gcd_u64(uint64_t a, uint64_t b) {
    while (b != 0) {
        uint64_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static bool rational_is_normalized(MathRational r) {
    if (r.den <= 0 || r.num == INT64_MIN) return false;
    if (r.num == 0) return r.den == 1;
    return gcd_u64(magnitude(r.num), (uint64_t)r.den) == 1;
}

int math_rational_make(int64_t num, int64_t den, MathRational* out) {
    if (!out || den == 0 || num == INT64_MIN || den == INT64_MIN)
        return MATH_BEDROCK_ERR_INVALID;
    if (num == 0) {
        out->num = 0;
        out->den = 1;
        return MATH_BEDROCK_OK;
    }
    if (den < 0) {
        num = -num;
        den = -den;
    }
    uint64_t g = gcd_u64(magnitude(num), (uint64_t)den);
    out->num = num / (int64_t)g;
    out->den = den / (int64_t)g;
    return MATH_BEDROCK_OK;
}

/* Checked int64 multiply/add: exact or MATH_BEDROCK_ERR_OVERFLOW. */
static int checked_mul(int64_t a, int64_t b, int64_t* out) {
    if (a == 0 || b == 0) {
        *out = 0;
        return MATH_BEDROCK_OK;
    }
    if (a == INT64_MIN || b == INT64_MIN) return MATH_BEDROCK_ERR_OVERFLOW;
    uint64_t ua = magnitude(a);
    uint64_t ub = magnitude(b);
    bool negative = (a < 0) != (b < 0);
    uint64_t limit = negative ? (uint64_t)INT64_MAX + 1u : (uint64_t)INT64_MAX;
    if (ua > limit / ub) return MATH_BEDROCK_ERR_OVERFLOW;
    uint64_t mag = ua * ub;
    if (negative) {
        *out = mag == (uint64_t)INT64_MAX + 1u ? INT64_MIN : -(int64_t)mag;
    } else {
        *out = (int64_t)mag;
    }
    /* INT64_MIN results are rejected by normalization downstream;
     * report them as overflow here so no unrepresentable-magnitude
     * value ever escapes as a rational. */
    if (*out == INT64_MIN) return MATH_BEDROCK_ERR_OVERFLOW;
    return MATH_BEDROCK_OK;
}

static int checked_add(int64_t a, int64_t b, int64_t* out) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b))
        return MATH_BEDROCK_ERR_OVERFLOW;
    *out = a + b;
    if (*out == INT64_MIN) return MATH_BEDROCK_ERR_OVERFLOW;
    return MATH_BEDROCK_OK;
}

static int rational_addsub(MathRational a, MathRational b, bool subtract,
                           MathRational* out) {
    if (!out || !rational_is_normalized(a) || !rational_is_normalized(b))
        return MATH_BEDROCK_ERR_INVALID;
    if (subtract) b.num = -b.num;
    /* Work over lcm(den_a, den_b) to keep intermediates minimal. */
    uint64_t g = gcd_u64((uint64_t)a.den, (uint64_t)b.den);
    int64_t a_scale = b.den / (int64_t)g;
    int64_t b_scale = a.den / (int64_t)g;
    int64_t left, right, num, den;
    int rc = checked_mul(a.num, a_scale, &left);
    if (rc != MATH_BEDROCK_OK) return rc;
    rc = checked_mul(b.num, b_scale, &right);
    if (rc != MATH_BEDROCK_OK) return rc;
    rc = checked_add(left, right, &num);
    if (rc != MATH_BEDROCK_OK) return rc;
    rc = checked_mul(a.den, a_scale, &den);
    if (rc != MATH_BEDROCK_OK) return rc;
    MathRational tmp;
    rc = math_rational_make(num, den, &tmp);
    if (rc != MATH_BEDROCK_OK) return rc;
    *out = tmp;
    return MATH_BEDROCK_OK;
}

int math_rational_add(MathRational a, MathRational b, MathRational* out) {
    return rational_addsub(a, b, false, out);
}

int math_rational_sub(MathRational a, MathRational b, MathRational* out) {
    return rational_addsub(a, b, true, out);
}

int math_rational_mul(MathRational a, MathRational b, MathRational* out) {
    if (!out || !rational_is_normalized(a) || !rational_is_normalized(b))
        return MATH_BEDROCK_ERR_INVALID;
    /* Cross-cancel before multiplying so representable results are
     * not lost to intermediate overflow. */
    uint64_t g1 = gcd_u64(magnitude(a.num), (uint64_t)b.den);
    uint64_t g2 = gcd_u64(magnitude(b.num), (uint64_t)a.den);
    int64_t num, den;
    int rc = checked_mul(a.num / (int64_t)g1, b.num / (int64_t)g2, &num);
    if (rc != MATH_BEDROCK_OK) return rc;
    rc = checked_mul(a.den / (int64_t)g2, b.den / (int64_t)g1, &den);
    if (rc != MATH_BEDROCK_OK) return rc;
    MathRational tmp;
    rc = math_rational_make(num, den, &tmp);
    if (rc != MATH_BEDROCK_OK) return rc;
    *out = tmp;
    return MATH_BEDROCK_OK;
}

int math_rational_div(MathRational a, MathRational b, MathRational* out) {
    if (!out || !rational_is_normalized(a) || !rational_is_normalized(b))
        return MATH_BEDROCK_ERR_INVALID;
    if (b.num == 0) return MATH_BEDROCK_ERR_INVALID;
    MathRational recip;
    int rc = math_rational_make(b.den, b.num, &recip);
    if (rc != MATH_BEDROCK_OK) return rc;
    return math_rational_mul(a, recip, out);
}

int math_rational_neg(MathRational a, MathRational* out) {
    if (!out || !rational_is_normalized(a)) return MATH_BEDROCK_ERR_INVALID;
    out->num = -a.num;
    out->den = a.den;
    return MATH_BEDROCK_OK;
}

int math_rational_cmp(MathRational a, MathRational b, int* out_cmp) {
    if (!out_cmp || !rational_is_normalized(a) || !rational_is_normalized(b))
        return MATH_BEDROCK_ERR_INVALID;
    /* Compare a.num*b.den with b.num*a.den via sign, then magnitude
     * cross-products in unsigned __int128-free form: reduce by the
     * gcd of the denominators first; if the cross-products still
     * overflow uint64, fall back to comparing via division. In
     * practice denominators are positive, so compare signs, then
     * compare a.num/a.den style by splitting into quotient and
     * remainder to stay exact at any magnitude. */
    int sign_a = (a.num > 0) - (a.num < 0);
    int sign_b = (b.num > 0) - (b.num < 0);
    if (sign_a != sign_b) {
        *out_cmp = sign_a < sign_b ? -1 : 1;
        return MATH_BEDROCK_OK;
    }
    if (sign_a == 0) {
        *out_cmp = 0;
        return MATH_BEDROCK_OK;
    }
    uint64_t an = magnitude(a.num), ad = (uint64_t)a.den;
    uint64_t bn = magnitude(b.num), bd = (uint64_t)b.den;
    uint64_t aq = an / ad, ar = an % ad;
    uint64_t bq = bn / bd, br = bn % bd;
    int mag_cmp;
    if (aq != bq) {
        mag_cmp = aq < bq ? -1 : 1;
    } else if (ar == 0 || br == 0) {
        mag_cmp = (ar > 0) - (br > 0);
    } else {
        /* Compare ar/ad with br/bd by comparing ad/ar with bd/br
         * inverted (continued-fraction step); recurse by looping
         * with the reciprocals. Bounded by Euclid's algorithm. */
        uint64_t x_num = ar, x_den = ad, y_num = br, y_den = bd;
        int invert = 1;
        mag_cmp = 0;
        for (;;) {
            uint64_t xq = x_num / x_den, xr = x_num % x_den;
            uint64_t yq = y_num / y_den, yr = y_num % y_den;
            if (xq != yq) {
                mag_cmp = invert * (xq < yq ? -1 : 1);
                break;
            }
            if (xr == 0 || yr == 0) {
                mag_cmp = invert * ((xr > 0) - (yr > 0));
                break;
            }
            /* x = xq + 1/(x_den/xr): compare reciprocals, flipped. */
            uint64_t nx_num = x_den, nx_den = xr;
            uint64_t ny_num = y_den, ny_den = yr;
            x_num = nx_num; x_den = nx_den;
            y_num = ny_num; y_den = ny_den;
            invert = -invert;
        }
    }
    *out_cmp = sign_a > 0 ? mag_cmp : -mag_cmp;
    return MATH_BEDROCK_OK;
}

int math_rational_verify_identity(MathRational a, char op, MathRational b,
                                  MathRational expected, bool* out_holds) {
    if (!out_holds || !rational_is_normalized(expected))
        return MATH_BEDROCK_ERR_INVALID;
    MathRational got;
    int rc;
    switch (op) {
        case '+': rc = math_rational_add(a, b, &got); break;
        case '-': rc = math_rational_sub(a, b, &got); break;
        case '*': rc = math_rational_mul(a, b, &got); break;
        case '/': rc = math_rational_div(a, b, &got); break;
        default: return MATH_BEDROCK_ERR_INVALID;
    }
    if (rc != MATH_BEDROCK_OK) return rc;
    *out_holds = got.num == expected.num && got.den == expected.den;
    return MATH_BEDROCK_OK;
}

/* ------------------------------------------------------------------ */
/* Propositional formulas (RPN) and proof checking                    */
/* ------------------------------------------------------------------ */

typedef struct {
    char op;    /* 0 = leaf; otherwise one of ! & | > = */
    int var;    /* leaf: 0..25 for A-Z, -1 for constant, -2..-4 meta */
    int value;  /* leaf constant: 0 or 1 */
    int left;   /* child node index, -1 for leaf */
    int right;  /* child node index, -1 for leaf/unary */
} Node;

typedef struct {
    Node nodes[MATH_BEDROCK_MAX_NODES];
    size_t count;
    int root;
} Formula;

/* Parse RPN. When meta_mode is true, P/Q/R are metavariable leaves
 * (for axiom schemas) instead of ordinary variables. */
static int parse_formula(const char* text, bool meta_mode, Formula* out) {
    if (!text) return MATH_BEDROCK_ERR_INVALID;
    int stack[MATH_BEDROCK_MAX_NODES];
    size_t sp = 0;
    out->count = 0;
    for (const char* p = text; *p; p++) {
        char c = *p;
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') continue;
        if (out->count >= MATH_BEDROCK_MAX_NODES)
            return MATH_BEDROCK_ERR_TOO_BIG;
        Node* node = &out->nodes[out->count];
        node->op = 0;
        node->var = -1;
        node->value = 0;
        node->left = -1;
        node->right = -1;
        if (c >= 'A' && c <= 'Z') {
            if (meta_mode && (c == 'P' || c == 'Q' || c == 'R')) {
                node->var = -2 - (c == 'Q') - 2 * (c == 'R');
            } else {
                node->var = c - 'A';
            }
        } else if (c == '0' || c == '1') {
            node->value = c - '0';
        } else if (c == '!') {
            if (sp < 1) return MATH_BEDROCK_ERR_INVALID;
            node->op = c;
            node->left = stack[--sp];
        } else if (c == '&' || c == '|' || c == '>' || c == '=') {
            if (sp < 2) return MATH_BEDROCK_ERR_INVALID;
            node->op = c;
            node->right = stack[--sp];
            node->left = stack[--sp];
        } else {
            return MATH_BEDROCK_ERR_INVALID;
        }
        stack[sp++] = (int)out->count;
        out->count++;
    }
    if (sp != 1) return MATH_BEDROCK_ERR_INVALID;
    out->root = stack[0];
    return MATH_BEDROCK_OK;
}

static bool eval_node(const Formula* f, int idx, uint32_t mask) {
    const Node* n = &f->nodes[idx];
    if (n->op == 0) {
        if (n->var >= 0) return (mask >> n->var) & 1u;
        return n->value != 0;
    }
    if (n->op == '!') return !eval_node(f, n->left, mask);
    bool l = eval_node(f, n->left, mask);
    bool r = eval_node(f, n->right, mask);
    switch (n->op) {
        case '&': return l && r;
        case '|': return l || r;
        case '>': return !l || r;
        default: return l == r; /* '=' */
    }
}

int math_formula_eval(const char* formula, uint32_t assignment_mask,
                      bool* out) {
    if (!out) return MATH_BEDROCK_ERR_INVALID;
    Formula f;
    int rc = parse_formula(formula, false, &f);
    if (rc != MATH_BEDROCK_OK) return rc;
    *out = eval_node(&f, f.root, assignment_mask);
    return MATH_BEDROCK_OK;
}

/* Exhaustive check. want_true: tautology (all true) vs satisfiable
 * (some true). On the decisive assignment, records it when asked. */
static int exhaustive(const char* formula, bool want_all_true, bool* out,
                      uint32_t* decisive_mask) {
    if (!out) return MATH_BEDROCK_ERR_INVALID;
    Formula f;
    int rc = parse_formula(formula, false, &f);
    if (rc != MATH_BEDROCK_OK) return rc;
    int vars[26];
    size_t var_count = 0;
    bool seen[26] = {false};
    for (size_t i = 0; i < f.count; i++) {
        int v = f.nodes[i].var;
        if (f.nodes[i].op == 0 && v >= 0 && !seen[v]) {
            seen[v] = true;
            vars[var_count++] = v;
        }
    }
    if (var_count > MATH_BEDROCK_MAX_TAUTOLOGY_VARS)
        return MATH_BEDROCK_ERR_TOO_BIG;
    uint32_t total = 1u << var_count;
    for (uint32_t bits = 0; bits < total; bits++) {
        uint32_t mask = 0;
        for (size_t i = 0; i < var_count; i++)
            if ((bits >> i) & 1u) mask |= 1u << vars[i];
        bool value = eval_node(&f, f.root, mask);
        if (want_all_true && !value) {
            *out = false;
            if (decisive_mask) *decisive_mask = mask;
            return MATH_BEDROCK_OK;
        }
        if (!want_all_true && value) {
            *out = true;
            if (decisive_mask) *decisive_mask = mask;
            return MATH_BEDROCK_OK;
        }
    }
    *out = want_all_true;
    if (decisive_mask) *decisive_mask = 0;
    return MATH_BEDROCK_OK;
}

int math_formula_is_tautology(const char* formula, bool* out_is_tautology,
                              uint32_t* counterexample_mask) {
    return exhaustive(formula, true, out_is_tautology, counterexample_mask);
}

int math_formula_is_satisfiable(const char* formula, bool* out_satisfiable,
                                uint32_t* witness_mask) {
    return exhaustive(formula, false, out_satisfiable, witness_mask);
}

static bool structurally_equal(const Formula* a, int ai, const Formula* b,
                               int bi) {
    const Node* x = &a->nodes[ai];
    const Node* y = &b->nodes[bi];
    if (x->op != y->op) return false;
    if (x->op == 0) return x->var == y->var && x->value == y->value;
    if (!structurally_equal(a, x->left, b, y->left)) return false;
    if (x->op == '!') return true;
    return structurally_equal(a, x->right, b, y->right);
}

/* Match a schema (meta leaves P/Q/R) against a candidate formula.
 * bindings[meta] holds the candidate subtree index first bound. */
static bool match_schema(const Formula* schema, int si,
                         const Formula* cand, int ci, int bindings[3]) {
    const Node* s = &schema->nodes[si];
    if (s->op == 0 && s->var <= -2) {
        int meta = -2 - s->var; /* P=0, Q=1, R=2 */
        if (bindings[meta] < 0) {
            bindings[meta] = ci;
            return true;
        }
        return structurally_equal(cand, bindings[meta], cand, ci);
    }
    const Node* c = &cand->nodes[ci];
    if (s->op != c->op) return false;
    if (s->op == 0) return s->var == c->var && s->value == c->value;
    if (!match_schema(schema, s->left, cand, c->left, bindings))
        return false;
    if (s->op == '!') return true;
    return match_schema(schema, s->right, cand, c->right, bindings);
}

static bool is_axiom_instance(const Formula* cand) {
    static const char* const schemas[] = {
        "P Q P > >",             /* P -> (Q -> P) */
        "P Q R > > P Q > P R > > >", /* (P->(Q->R))->((P->Q)->(P->R)) */
        "Q ! P ! > P Q > >",     /* (!Q -> !P) -> (P -> Q) */
    };
    for (size_t i = 0; i < sizeof(schemas) / sizeof(schemas[0]); i++) {
        Formula schema;
        if (parse_formula(schemas[i], true, &schema) != MATH_BEDROCK_OK)
            continue; /* unreachable: schemas are fixed and valid */
        int bindings[3] = {-1, -1, -1};
        if (match_schema(&schema, schema.root, cand, cand->root, bindings))
            return true;
    }
    return false;
}

int math_proof_verify(const MathProofStep* steps, size_t count,
                      MathProofResult* result) {
    if (!steps || count == 0) return MATH_BEDROCK_ERR_INVALID;
    if (count > MATH_BEDROCK_MAX_PROOF_STEPS) return MATH_BEDROCK_ERR_TOO_BIG;
    /* Parsed steps are kept for modus-ponens reference checks. The
     * array is static-sized but on the heap of the call frame via a
     * bounded local: 256 formulas is too large for a typical stack,
     * so verify references by re-parsing the two referenced steps
     * instead of retaining all of them. */
    for (size_t i = 0; i < count; i++) {
        Formula cur;
        int rc = parse_formula(steps[i].formula, false, &cur);
        bool ok = false;
        if (rc == MATH_BEDROCK_OK) {
            switch (steps[i].justification) {
                case MATH_JUSTIFY_AXIOM:
                    ok = is_axiom_instance(&cur);
                    break;
                case MATH_JUSTIFY_TAUTOLOGY: {
                    bool taut = false;
                    ok = math_formula_is_tautology(steps[i].formula, &taut,
                                                   NULL) ==
                             MATH_BEDROCK_OK &&
                         taut;
                    break;
                }
                case MATH_JUSTIFY_MODUS_PONENS: {
                    int ra = steps[i].ref_a;
                    int rb = steps[i].ref_b;
                    if (ra >= 0 && rb >= 0 && (size_t)ra < i &&
                        (size_t)rb < i) {
                        Formula impl, ante;
                        if (parse_formula(steps[ra].formula, false, &impl) ==
                                MATH_BEDROCK_OK &&
                            parse_formula(steps[rb].formula, false, &ante) ==
                                MATH_BEDROCK_OK) {
                            const Node* root = &impl.nodes[impl.root];
                            ok = root->op == '>' &&
                                 structurally_equal(&impl, root->left, &ante,
                                                    ante.root) &&
                                 structurally_equal(&impl, root->right, &cur,
                                                    cur.root);
                        }
                    }
                    break;
                }
                default:
                    ok = false;
                    break;
            }
        }
        if (!ok) {
            if (result) {
                result->steps_verified = i;
                result->failing_step = i;
            }
            return MATH_BEDROCK_ERR_PROOF;
        }
    }
    if (result) {
        result->steps_verified = count;
        result->failing_step = (size_t)-1;
    }
    return MATH_BEDROCK_OK;
}
