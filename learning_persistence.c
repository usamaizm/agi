#include "learning_persistence.h"
#include "secure_io.h"
#include "sha256.h"

#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#define LEARNING_TAG_STATE 1u
#define LEARNING_TAG_CURIOSITY 2u
#define LEARNING_TAG_METACOGNITION 3u
#define LEARNING_TAG_SHA256_DIGEST 4u

#define LEARNING_HEADER_LEN 19u
#define LEARNING_SECTION_HEADER_LEN 8u

/* Hard bound on the header-declared payload length, checked
 * before allocating: a corrupt or hostile header must not be
 * able to force a multi-gigabyte malloc (payload_len is a
 * full u32 in the file). Current writers emit under 10 KiB;
 * 1 MiB leaves two orders of magnitude for future sections
 * (unknown tags are skipped for forward compatibility)
 * while keeping the allocation bounded. */
#define LEARNING_MAX_PAYLOAD_LEN (1024u * 1024u)

/* Fixed payload sizes (see the layout comments in the encoders). */
#define LEARNING_STATE_PAYLOAD_LEN 6444u
#define LEARNING_CURIOSITY_PAYLOAD_LEN 2860u
#define LEARNING_METACOGNITION_PAYLOAD_LEN 32u

/* A valid checksum proves byte integrity, not semantic validity. */
static int curiosity_state_valid(const curiosity_state* cs)
{
    if (!cs || !isfinite(cs->drive_level) || cs->drive_level < 0.0f ||
        cs->drive_level > 1.0f || !isfinite(cs->novelty_seek) ||
        cs->novelty_seek < 0.0f || cs->novelty_seek > 1.0f ||
        !isfinite(cs->exploration_bias) || cs->exploration_bias < 0.0f ||
        cs->exploration_bias > 1.0f || cs->questions_asked < 0 ||
        cs->knowledge_gained < 0 || cs->info_gain_total < 0.0f ||
        !isfinite(cs->info_gain_total) || cs->total_exploration_steps < 0 ||
        cs->known_count < 0 || cs->known_count > CURIOSITY_KNOWN_MAX ||
        !isfinite(cs->ucb_c_parameter) || cs->ucb_c_parameter < 0.0f ||
        cs->ucb_c_parameter > 2.0f || cs->last_updated < 0) return 0;
    for (int i = 0; i < cs->known_count; ++i) {
        const CuriosityOption* o = &cs->known[i];
        size_t n = 0;
        while (n < sizeof(o->word) && o->word[n]) ++n;
        if (n == 0 || n >= sizeof(o->word) || o->times_selected < 0 ||
            !isfinite(o->total_reward) || o->total_reward < 0.0f ||
            !isfinite(o->ucb_value) || o->ucb_value < 0.0f) return 0;
    }
    return 1;
}

static int metacognition_counters_valid(const MetacognitionState* m)
{
    if (!m || m->predictions_observed < 0 || m->outcomes_observed < 0 ||
        m->orphan_outcomes < 0 || m->expired_predictions < 0 ||
        m->outcomes_observed > m->predictions_observed ||
        m->expired_predictions > m->predictions_observed -
                                  m->outcomes_observed) return 0;
    return 1;
}

static int learning_state_valid(const LearningState* l)
{
    if (!l || l->exp_count < 0 || l->exp_count > MAX_EXPERIENCES ||
        l->exp_index < 0 || l->exp_index >= MAX_EXPERIENCES ||
        l->pattern_count < 0 || l->pattern_count > MAX_PATTERNS ||
        l->skill_count < 0 || l->skill_count > MAX_SKILLS ||
        l->total_learnings < 0 || l->successful_learnings < 0 ||
        l->successful_learnings > l->total_learnings || l->run_ticks < 0 ||
        !isfinite(l->learning_rate) || l->learning_rate < 0.01f ||
        l->learning_rate > 0.5f || !isfinite(l->decay_rate) ||
        l->decay_rate < 0.0f || l->decay_rate > 1.0f ||
        !isfinite(l->reinforcement_strength) ||
        l->reinforcement_strength < 0.0f ||
        l->reinforcement_strength > 1.0f ||
        !isfinite(l->overall_accuracy) || l->overall_accuracy < 0.0f ||
        l->overall_accuracy > 1.0f) return 0;
    for (int i = 0; i < l->exp_count; ++i) {
        const Experience* e = &l->experiences[i];
        if (!isfinite(e->reward) || e->reward < -1.0f ||
            e->reward > 1.0f || e->usage_count < 0) return 0;
        for (int j = 0; j < 8; ++j) if (!isfinite(e->input[j])) return 0;
        for (int j = 0; j < 4; ++j) if (!isfinite(e->output[j])) return 0;
    }
    for (int i = 0; i < l->pattern_count; ++i) {
        const LearningPattern* p = &l->patterns[i];
        if (!isfinite(p->bias) || p->bias < -1.0f ||
            p->bias > 1.0f || !isfinite(p->accuracy) ||
            p->accuracy < 0.0f || p->accuracy > 1.0f ||
            p->sample_count < 0) return 0;
        for (int j = 0; j < 8; ++j)
            if (!isfinite(p->weights[j]) || p->weights[j] < -1.0f ||
                p->weights[j] > 1.0f) return 0;
    }
    for (int i = 0; i < l->skill_count; ++i) {
        const Skill* skill = &l->skills[i];
        size_t name_len = 0;
        while (name_len < sizeof(skill->name) && skill->name[name_len]) ++name_len;
        if (name_len == 0 || name_len >= sizeof(skill->name) ||
            !isfinite(skill->proficiency) || skill->proficiency < 0.1f ||
            skill->proficiency > 1.0f || skill->usage_count < 0 ||
            skill->last_practice_tick < 0 ||
            skill->last_practice_tick > l->run_ticks) return 0;
    }
    return 1;
}

/* --- little-endian helpers (fixed-width, like cognition_persistence.c) --- */

static void put_u32(unsigned char* p, uint32_t v)
{
    p[0] = (unsigned char)(v & 0xffu);
    p[1] = (unsigned char)((v >> 8) & 0xffu);
    p[2] = (unsigned char)((v >> 16) & 0xffu);
    p[3] = (unsigned char)((v >> 24) & 0xffu);
}

static uint32_t get_u32(const unsigned char* p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put_i32(unsigned char* p, int32_t v) { put_u32(p, (uint32_t)v); }
static int32_t get_i32(const unsigned char* p) { return (int32_t)get_u32(p); }

static void put_i64(unsigned char* p, int64_t v)
{
    for (int i = 0; i < 8; i++) p[i] = (unsigned char)((uint64_t)v >> (8 * i));
}

static int64_t get_i64(const unsigned char* p)
{
    uint64_t v = 0;
    for (int i = 0; i < 8; i++) v |= (uint64_t)p[i] << (8 * i);
    return (int64_t)v;
}

static void put_f32(unsigned char* p, float v)
{
    uint32_t bits;
    memcpy(&bits, &v, sizeof(bits));
    put_u32(p, bits);
}

static float get_f32(const unsigned char* p)
{
    uint32_t bits = get_u32(p);
    float v;
    memcpy(&v, &bits, sizeof(v));
    return v;
}

/* FNV-1a, 32-bit (same construction as the cognition snapshot). */
static uint32_t fnv1a(const unsigned char* data, size_t len)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < len; i++) {
        h ^= data[i];
        h *= 16777619u;
    }
    return h;
}

/* --- tag 1: LearningState ---
 * Layout: exp_count i32, exp_index i32,
 *   experiences[64] x { input[8] f32, output[4] f32, reward f32,
 *                       timestamp i64, usage_count i32 } (64 bytes each),
 *   pattern_count i32,
 *   patterns[32] x { weights[8] f32, bias f32, accuracy f32,
 *                    sample_count i32, active i32 } (48 bytes each),
 *   skill_count i32,
 *   skills[16] x { name[24], proficiency f32, usage_count i32,
 *                  last_practiced i64, last_practice_tick i32,
 *                  learned i32 } (48 bytes each),
 *   learning_rate f32, decay_rate f32, reinforcement_strength f32,
 *   total_learnings i32, successful_learnings i32,
 *   overall_accuracy f32, run_ticks i32.
 * Total: 8 + 4096 + 4 + 1536 + 4 + 768 + 28 = 6444 bytes. */
static size_t encode_state(const LearningState* l, unsigned char* p)
{
    unsigned char* start = p;
    put_i32(p, l->exp_count); p += 4;
    put_i32(p, l->exp_index); p += 4;
    for (int i = 0; i < MAX_EXPERIENCES; i++) {
        const Experience* e = &l->experiences[i];
        for (int j = 0; j < 8; j++) { put_f32(p, e->input[j]); p += 4; }
        for (int j = 0; j < 4; j++) { put_f32(p, e->output[j]); p += 4; }
        put_f32(p, e->reward); p += 4;
        put_i64(p, (int64_t)e->timestamp); p += 8;
        put_i32(p, e->usage_count); p += 4;
    }
    put_i32(p, l->pattern_count); p += 4;
    for (int i = 0; i < MAX_PATTERNS; i++) {
        const LearningPattern* pat = &l->patterns[i];
        for (int j = 0; j < 8; j++) { put_f32(p, pat->weights[j]); p += 4; }
        put_f32(p, pat->bias); p += 4;
        put_f32(p, pat->accuracy); p += 4;
        put_i32(p, pat->sample_count); p += 4;
        put_i32(p, pat->active ? 1 : 0); p += 4;
    }
    put_i32(p, l->skill_count); p += 4;
    for (int i = 0; i < MAX_SKILLS; i++) {
        const Skill* s = &l->skills[i];
        memcpy(p, s->name, 24); p += 24;
        put_f32(p, s->proficiency); p += 4;
        put_i32(p, s->usage_count); p += 4;
        put_i64(p, (int64_t)s->last_practiced); p += 8;
        put_i32(p, s->last_practice_tick); p += 4;
        put_i32(p, s->learned ? 1 : 0); p += 4;
    }
    put_f32(p, l->learning_rate); p += 4;
    put_f32(p, l->decay_rate); p += 4;
    put_f32(p, l->reinforcement_strength); p += 4;
    put_i32(p, l->total_learnings); p += 4;
    put_i32(p, l->successful_learnings); p += 4;
    put_f32(p, l->overall_accuracy); p += 4;
    put_i32(p, l->run_ticks); p += 4;
    return (size_t)(p - start);
}

static int decode_state(const unsigned char* p, size_t len, LearningState* l)
{
    if (len != LEARNING_STATE_PAYLOAD_LEN) return -1;
    const unsigned char* q = p;
    l->exp_count = get_i32(q); q += 4;
    l->exp_index = get_i32(q); q += 4;
    if (l->exp_count < 0 || l->exp_count > MAX_EXPERIENCES ||
        l->exp_index < 0 || l->exp_index >= MAX_EXPERIENCES) return -1;
    for (int i = 0; i < MAX_EXPERIENCES; i++) {
        Experience* e = &l->experiences[i];
        for (int j = 0; j < 8; j++) { e->input[j] = get_f32(q); q += 4; }
        for (int j = 0; j < 4; j++) { e->output[j] = get_f32(q); q += 4; }
        e->reward = get_f32(q); q += 4;
        e->timestamp = (time_t)get_i64(q); q += 8;
        e->usage_count = get_i32(q); q += 4;
    }
    l->pattern_count = get_i32(q); q += 4;
    if (l->pattern_count < 0 || l->pattern_count > MAX_PATTERNS) return -1;
    for (int i = 0; i < MAX_PATTERNS; i++) {
        LearningPattern* pat = &l->patterns[i];
        for (int j = 0; j < 8; j++) { pat->weights[j] = get_f32(q); q += 4; }
        pat->bias = get_f32(q); q += 4;
        pat->accuracy = get_f32(q); q += 4;
        pat->sample_count = get_i32(q); q += 4;
        int active = get_i32(q); q += 4;
        if (active != 0 && active != 1) return -1;
        pat->active = active != 0;
    }
    l->skill_count = get_i32(q); q += 4;
    if (l->skill_count < 0 || l->skill_count > MAX_SKILLS) return -1;
    for (int i = 0; i < MAX_SKILLS; i++) {
        Skill* s = &l->skills[i];
        memcpy(s->name, q, 24); q += 24;
        s->name[23] = '\0';
        s->proficiency = get_f32(q); q += 4;
        s->usage_count = get_i32(q); q += 4;
        s->last_practiced = (time_t)get_i64(q); q += 8;
        s->last_practice_tick = get_i32(q); q += 4;
        int learned = get_i32(q); q += 4;
        if (learned != 0 && learned != 1) return -1;
        s->learned = learned != 0;
    }
    l->learning_rate = get_f32(q); q += 4;
    l->decay_rate = get_f32(q); q += 4;
    l->reinforcement_strength = get_f32(q); q += 4;
    l->total_learnings = get_i32(q); q += 4;
    l->successful_learnings = get_i32(q); q += 4;
    l->overall_accuracy = get_f32(q); q += 4;
    l->run_ticks = get_i32(q); q += 4;
    return 0;
}

/* --- tag 2: curiosity UCB state ---
 * Layout: drive_level f32, novelty_seek f32, exploration_bias f32,
 *   questions_asked i32, knowledge_gained i32, info_gain_total f32,
 *   total_exploration_steps i32, known_count i32,
 *   known[64] x { word[32], times_selected i32, total_reward f32,
 *                 ucb_value f32 } (44 bytes each),
 *   ucb_c_parameter f32, last_updated i64.
 * Total: 28 + 4 + 2816 + 12 = 2860 bytes. */
static size_t encode_curiosity(const curiosity_state* cs, unsigned char* p)
{
    unsigned char* start = p;
    put_f32(p, cs->drive_level); p += 4;
    put_f32(p, cs->novelty_seek); p += 4;
    put_f32(p, cs->exploration_bias); p += 4;
    put_i32(p, cs->questions_asked); p += 4;
    put_i32(p, cs->knowledge_gained); p += 4;
    put_f32(p, cs->info_gain_total); p += 4;
    put_i32(p, cs->total_exploration_steps); p += 4;
    put_i32(p, cs->known_count); p += 4;
    for (int i = 0; i < CURIOSITY_KNOWN_MAX; i++) {
        const CuriosityOption* o = &cs->known[i];
        memcpy(p, o->word, CURIOSITY_WORD_MAX); p += CURIOSITY_WORD_MAX;
        put_i32(p, o->times_selected); p += 4;
        put_f32(p, o->total_reward); p += 4;
        put_f32(p, o->ucb_value); p += 4;
    }
    put_f32(p, cs->ucb_c_parameter); p += 4;
    put_i64(p, (int64_t)cs->last_updated); p += 8;
    return (size_t)(p - start);
}

static int decode_curiosity(const unsigned char* p, size_t len, curiosity_state* cs)
{
    if (len != LEARNING_CURIOSITY_PAYLOAD_LEN) return -1;
    const unsigned char* q = p;
    cs->drive_level = get_f32(q); q += 4;
    cs->novelty_seek = get_f32(q); q += 4;
    cs->exploration_bias = get_f32(q); q += 4;
    cs->questions_asked = get_i32(q); q += 4;
    cs->knowledge_gained = get_i32(q); q += 4;
    cs->info_gain_total = get_f32(q); q += 4;
    cs->total_exploration_steps = get_i32(q); q += 4;
    cs->known_count = get_i32(q); q += 4;
    if (cs->known_count < 0 || cs->known_count > CURIOSITY_KNOWN_MAX) return -1;
    for (int i = 0; i < CURIOSITY_KNOWN_MAX; i++) {
        CuriosityOption* o = &cs->known[i];
        memcpy(o->word, q, CURIOSITY_WORD_MAX); q += CURIOSITY_WORD_MAX;
        o->word[CURIOSITY_WORD_MAX - 1] = '\0';
        o->times_selected = get_i32(q); q += 4;
        o->total_reward = get_f32(q); q += 4;
        o->ucb_value = get_f32(q); q += 4;
    }
    cs->ucb_c_parameter = get_f32(q); q += 4;
    cs->last_updated = (long)get_i64(q); q += 8;
    return 0;
}

/* --- tag 3: metacognition counters ---
 * Layout: predictions_observed i64, outcomes_observed i64,
 *   orphan_outcomes i64, expired_predictions i64. Total: 32 bytes.
 * The open-prediction table is transient and is never persisted. */
static size_t encode_metacognition(const MetacognitionState* m, unsigned char* p)
{
    unsigned char* start = p;
    put_i64(p, (int64_t)m->predictions_observed); p += 8;
    put_i64(p, (int64_t)m->outcomes_observed); p += 8;
    put_i64(p, (int64_t)m->orphan_outcomes); p += 8;
    put_i64(p, (int64_t)m->expired_predictions); p += 8;
    return (size_t)(p - start);
}

static int decode_metacognition(const unsigned char* p, size_t len, MetacognitionState* m)
{
    if (len != LEARNING_METACOGNITION_PAYLOAD_LEN) return -1;
    m->predictions_observed = (long)get_i64(p); p += 8;
    m->outcomes_observed = (long)get_i64(p); p += 8;
    m->orphan_outcomes = (long)get_i64(p); p += 8;
    m->expired_predictions = (long)get_i64(p); p += 8;
    return 0;
}

int learning_save(const LearningState* l, const curiosity_state* curiosity,
                  const MetacognitionState* meta, const char* path)
{
    if (!l || !curiosity || !meta || !path || !*path ||
        !learning_state_valid(l) || !curiosity_state_valid(curiosity) ||
        !metacognition_counters_valid(meta)) return -1;

    size_t payload_len = LEARNING_SECTION_HEADER_LEN * 4 +
                         LEARNING_STATE_PAYLOAD_LEN +
                         LEARNING_CURIOSITY_PAYLOAD_LEN +
                         LEARNING_METACOGNITION_PAYLOAD_LEN +
                         SHA256_DIGEST_LEN;
    unsigned char* payload = (unsigned char*)malloc(payload_len);
    if (!payload) return -1;

    unsigned char* p = payload;
    put_u32(p, LEARNING_TAG_STATE); p += 4;
    put_u32(p, LEARNING_STATE_PAYLOAD_LEN); p += 4;
    p += encode_state(l, p);
    put_u32(p, LEARNING_TAG_CURIOSITY); p += 4;
    put_u32(p, LEARNING_CURIOSITY_PAYLOAD_LEN); p += 4;
    p += encode_curiosity(curiosity, p);
    put_u32(p, LEARNING_TAG_METACOGNITION); p += 4;
    put_u32(p, LEARNING_METACOGNITION_PAYLOAD_LEN); p += 4;
    p += encode_metacognition(meta, p);
    /* D4 digest: SHA-256 over every preceding section's complete
     * bytes, appended as the final section (see the header). */
    unsigned char digest[SHA256_DIGEST_LEN];
    sha256(payload, (size_t)(p - payload), digest);
    put_u32(p, LEARNING_TAG_SHA256_DIGEST); p += 4;
    put_u32(p, SHA256_DIGEST_LEN); p += 4;
    memcpy(p, digest, SHA256_DIGEST_LEN); p += SHA256_DIGEST_LEN;

    unsigned char header[LEARNING_HEADER_LEN];
    memcpy(header, LEARNING_SNAPSHOT_MAGIC, 7);
    put_u32(header + 7, LEARNING_SNAPSHOT_VERSION);
    put_u32(header + 11, (uint32_t)payload_len);
    put_u32(header + 15, fnv1a(payload, payload_len));

    /* Atomic save: write a temp file, fsync, then rename. */
    char tmp[1024];
    if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= (int)sizeof(tmp)) {
        free(payload);
        return -1;
    }
    FILE* f = agi_open_private_temp(tmp);
    if (!f) {
        free(payload);
        return -1;
    }
    int ok = 0;
    if (fwrite(header, 1, LEARNING_HEADER_LEN, f) == LEARNING_HEADER_LEN &&
        fwrite(payload, 1, payload_len, f) == payload_len) {
        /* Windows has no fsync/fileno: _commit(_fileno()) is the
         * repo's established equivalent (knowledge_graph.c kg_save). */
#ifdef _WIN32
        if (fflush(f) == 0 && _commit(_fileno(f)) == 0) ok = 1;
#else
        if (fflush(f) == 0 && fsync(fileno(f)) == 0) ok = 1;
#endif
    }
    if (fclose(f) != 0) ok = 0;
    free(payload);
    if (!ok) {
        remove(tmp);
        return -1;
    }
    if (rename(tmp, path) != 0) {
        remove(tmp);
        return -1;
    }
    return 0;
}

int learning_load(LearningState* l, curiosity_state* curiosity,
                  MetacognitionState* meta, const char* path)
{
    if (!l || !curiosity || !meta || !path || !*path) return -1;

    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    unsigned char header[LEARNING_HEADER_LEN];
    if (fread(header, 1, LEARNING_HEADER_LEN, f) != LEARNING_HEADER_LEN) {
        fclose(f);
        return -1;
    }
    if (memcmp(header, LEARNING_SNAPSHOT_MAGIC, 7) != 0) {
        fclose(f);
        return -1;
    }
    uint32_t version = get_u32(header + 7);
    uint32_t payload_len = get_u32(header + 11);
    uint32_t checksum = get_u32(header + 15);
    if (version != LEARNING_SNAPSHOT_VERSION ||
        payload_len > LEARNING_MAX_PAYLOAD_LEN) {
        fclose(f);
        return -1;
    }
    unsigned char* payload = (unsigned char*)malloc(payload_len ? payload_len : 1);
    if (!payload) {
        fclose(f);
        return -1;
    }
    if (fread(payload, 1, payload_len, f) != payload_len) {
        free(payload);
        fclose(f);
        return -1;
    }
    if (fgetc(f) != EOF) {
        /* Trailing bytes: corrupt, as in the plan/cognition
         * loaders. The header length is authoritative. */
        free(payload);
        fclose(f);
        return -1;
    }
    fclose(f);
    if (fnv1a(payload, payload_len) != checksum) {
        free(payload);
        return -1;
    }

    /* Decode into a candidate (starting from the live state, so a
     * file missing a section keeps the live value) and only replace
     * the live state once every section has parsed. */
    LearningState cand_l = *l;
    curiosity_state cand_c = *curiosity;
    MetacognitionState cand_m = *meta;
    size_t off = 0;
    int digest_seen = 0;
    Sha256Ctx digest_ctx;
    sha256_init(&digest_ctx);
    while (off + LEARNING_SECTION_HEADER_LEN <= payload_len) {
        uint32_t tag = get_u32(payload + off);
        uint32_t len = get_u32(payload + off + 4);
        off += LEARNING_SECTION_HEADER_LEN;
        if (len > payload_len - off) {
            free(payload);
            return -1;
        }
        if (tag == LEARNING_TAG_SHA256_DIGEST) {
            /* Final section only, exactly once, exact length, and
             * matching the digest of every preceding section. */
            unsigned char expected[SHA256_DIGEST_LEN];
            Sha256Ctx verify = digest_ctx;
            sha256_final(&verify, expected);
            if (digest_seen || len != SHA256_DIGEST_LEN ||
                off + len != payload_len ||
                !agi_ct_equal(payload + off, expected, SHA256_DIGEST_LEN)) {
                free(payload);
                return -1;
            }
            digest_seen = 1;
            off += len;
            continue;
        }
        if (digest_seen) {
            /* Nothing may follow the digest section. */
            free(payload);
            return -1;
        }
        sha256_update(&digest_ctx, payload + off - LEARNING_SECTION_HEADER_LEN,
                      LEARNING_SECTION_HEADER_LEN + len);
        int rc = 0;
        switch (tag) {
        case LEARNING_TAG_STATE:
            rc = decode_state(payload + off, len, &cand_l);
            break;
        case LEARNING_TAG_CURIOSITY:
            rc = decode_curiosity(payload + off, len, &cand_c);
            break;
        case LEARNING_TAG_METACOGNITION:
            rc = decode_metacognition(payload + off, len, &cand_m);
            break;
        default:
            /* Unknown section tag: skipped (forward-compatible). */
            rc = 0;
            break;
        }
        if (rc != 0) {
            free(payload);
            return -1;
        }
        off += len;
    }
    if (off != payload_len) {
        free(payload);
        return -1;
    }
    free(payload);
    if (!learning_state_valid(&cand_l) ||
        !curiosity_state_valid(&cand_c) ||
        !metacognition_counters_valid(&cand_m)) return -1;
    *l = cand_l;
    *curiosity = cand_c;
    *meta = cand_m;
    return 0;
}

/* Milestone D (D4): rollback snapshots; see learning_persistence.h. */
int learning_snapshot_write(const LearningState* l,
                            const curiosity_state* curiosity,
                            const MetacognitionState* meta,
                            const char* path)
{
    return learning_save(l, curiosity, meta, path);
}

int learning_snapshot_read(LearningState* l, curiosity_state* curiosity,
                           MetacognitionState* meta, const char* path)
{
    return learning_load(l, curiosity, meta, path);
}

int learning_snapshot_verify_digest(const char* path)
{
    if (!path || !*path) return -1;

    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    unsigned char header[LEARNING_HEADER_LEN];
    if (fread(header, 1, LEARNING_HEADER_LEN, f) != LEARNING_HEADER_LEN ||
        memcmp(header, LEARNING_SNAPSHOT_MAGIC, 7) != 0 ||
        get_u32(header + 7) != LEARNING_SNAPSHOT_VERSION) {
        fclose(f);
        return -1;
    }
    uint32_t payload_len = get_u32(header + 11);
    uint32_t checksum = get_u32(header + 15);
    if (payload_len > LEARNING_MAX_PAYLOAD_LEN) {
        fclose(f);
        return -1;
    }
    unsigned char* payload =
        (unsigned char*)malloc(payload_len ? payload_len : 1);
    if (!payload) {
        fclose(f);
        return -1;
    }
    if (fread(payload, 1, payload_len, f) != payload_len ||
        fgetc(f) != EOF || fnv1a(payload, payload_len) != checksum) {
        free(payload);
        fclose(f);
        return -1;
    }
    fclose(f);

    /* Walk sections exactly as learning_load does, but require
     * the digest: final, once, exact length, matching. */
    size_t off = 0;
    int digest_seen = 0;
    Sha256Ctx digest_ctx;
    sha256_init(&digest_ctx);
    while (off + LEARNING_SECTION_HEADER_LEN <= payload_len) {
        uint32_t tag = get_u32(payload + off);
        uint32_t len = get_u32(payload + off + 4);
        off += LEARNING_SECTION_HEADER_LEN;
        if (len > payload_len - off) {
            free(payload);
            return -1;
        }
        if (tag == LEARNING_TAG_SHA256_DIGEST) {
            unsigned char expected[SHA256_DIGEST_LEN];
            Sha256Ctx verify = digest_ctx;
            sha256_final(&verify, expected);
            if (digest_seen || len != SHA256_DIGEST_LEN ||
                off + len != payload_len ||
                !agi_ct_equal(payload + off, expected, SHA256_DIGEST_LEN)) {
                free(payload);
                return -1;
            }
            digest_seen = 1;
            off += len;
            continue;
        }
        if (digest_seen) {
            free(payload);
            return -1;
        }
        sha256_update(&digest_ctx,
                      payload + off - LEARNING_SECTION_HEADER_LEN,
                      LEARNING_SECTION_HEADER_LEN + len);
        off += len;
    }
    free(payload);
    if (off != payload_len || !digest_seen) return -1;
    return 0;
}
