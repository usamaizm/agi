/* Handler tranche 8: typed MSG_REQUEST commands for attention,
 * clock, localization, messaging, vocabulary. Accepted commands
 * invoke the real APIs exactly; remote-origin, bad magic/op,
 * malformed/padded text, out-of-range values, and unknown names
 * reject (-1) with state untouched. MSG_NOTIFY retained. */
#include "../attention.h"
#include "../clock.h"
#include "../localization.h"
#include "../messaging.h"
#include "../vocabulary.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message req(const void* p, size_t n) {
    Message m;
    memset(&m, 0, sizeof(m));
    m.type = MSG_REQUEST;
    m.from_port = -1;
    m.size = n;
    memcpy(m.data, p, n);
    return m;
}

static int probe_calls;
static int probe(const char* src, const char* dst, int type,
                 void* data, int size) {
    (void)src; (void)dst; (void)data; (void)size;
    probe_calls++;
    return type == MSG_NOTIFY ? 0 : -1;
}

int main(void) {
    /* attention */
    AttentionState* a = attention_module_state();
    attention_init(a);
    AttentionCmdMsg ac;
    memset(&ac, 0, sizeof(ac));
    ac.magic = ATTENTION_CMD_MAGIC;
    ac.op = ATTENTION_CMD_SHIFT;
    memset(ac.target, 0, sizeof(ac.target)); strcpy(ac.target, "ghost");
    Message m = req(&ac, sizeof(ac));
    assert(attention_handle_message(&m) == -1); /* shift never creates */
    assert(a->item_count == 0);
    ac.op = ATTENTION_CMD_BOTTOM_UP;
    memset(ac.target, 0, sizeof(ac.target)); strcpy(ac.target, "alarm");
    ac.value = 0.9f;
    ac.urgency = 0.9f;
    m = req(&ac, sizeof(ac));
    assert(attention_handle_message(&m) == 0);
    assert(a->item_count == 1);
    ac.op = ATTENTION_CMD_TOP_DOWN;
    ac.value = 0.5f;
    ac.urgency = 0.0f;
    m = req(&ac, sizeof(ac));
    assert(attention_handle_message(&m) == 0);
    memset(ac.target, 0, sizeof(ac.target)); strcpy(ac.target, "absent");
    m = req(&ac, sizeof(ac));
    assert(attention_handle_message(&m) == -1);
    ac.op = ATTENTION_CMD_SHIFT;
    memset(ac.target, 0, sizeof(ac.target)); strcpy(ac.target, "alarm");
    ac.value = 0.0f;
    m = req(&ac, sizeof(ac));
    assert(attention_handle_message(&m) == 0);
    assert(a->current_focus == 0);
    ac.op = ATTENTION_CMD_DEGRADE;
    memset(ac.target, 0, sizeof(ac.target));
    ac.value = 0.25f;
    float span = a->current_attention_span;
    m = req(&ac, sizeof(ac));
    assert(attention_handle_message(&m) == 0);
    assert(a->current_attention_span < span);
    ac.op = ATTENTION_CMD_SELECT_NEXT;
    ac.value = 0.0f;
    m = req(&ac, sizeof(ac));
    assert(attention_handle_message(&m) == 0);
    ac.value = NAN;
    ac.op = ATTENTION_CMD_DEGRADE;
    m = req(&ac, sizeof(ac));
    assert(attention_handle_message(&m) == -1);
    ac.value = 0.1f;
    ac.magic = 0;
    m = req(&ac, sizeof(ac));
    assert(attention_handle_message(&m) == -1);
    ac.magic = ATTENTION_CMD_MAGIC;
    m = req(&ac, sizeof(ac));
    m.is_remote = 1;
    assert(attention_handle_message(&m) == -1);

    /* clock */
    ClockState* c = clock_module_state();
    clock_init(c);
    ClockCmdMsg cc;
    memset(&cc, 0, sizeof(cc));
    cc.magic = CLOCK_CMD_MAGIC;
    cc.op = CLOCK_CMD_SAMPLE;
    m = req(&cc, sizeof(cc));
    assert(clock_handle_message(&m) == 0);
    assert(c->last_now_ms >= c->init_ms);
    cc.op = CLOCK_CMD_QUERY_MONOTONIC;
    m = req(&cc, sizeof(cc));
    assert(clock_handle_message(&m) == (clock_is_monotonic() ? 0 : -1));
    cc.op = CLOCK_CMD_QUERY_ELAPSED;
    m = req(&cc, sizeof(cc));
    assert(clock_handle_message(&m) == 0);
    cc.reserved = 1;
    m = req(&cc, sizeof(cc));
    assert(clock_handle_message(&m) == -1);
    cc.reserved = 0;
    cc.op = 99;
    m = req(&cc, sizeof(cc));
    assert(clock_handle_message(&m) == -1);

    /* localization */
    LocalizationState* ls = localization_module_state();
    localization_init(ls);
    LocalizationCmdMsg lc;
    memset(&lc, 0, sizeof(lc));
    lc.magic = LOCALIZATION_CMD_MAGIC;
    lc.op = LOCALIZATION_CMD_QUERY_ACTIVE;
    memset(lc.code, 0, sizeof(lc.code)); strcpy(lc.code, "en_US");
    m = req(&lc, sizeof(lc));
    assert(localization_handle_message(&m) == 0);
    lc.op = LOCALIZATION_CMD_SET_LOCALE;
    memset(lc.code, 0, sizeof(lc.code)); strcpy(lc.code, "ar_SA");
    m = req(&lc, sizeof(lc));
    assert(localization_handle_message(&m) == 0);
    assert(localization_is_rtl(ls) == 1);
    memset(lc.code, 0, sizeof(lc.code)); strcpy(lc.code, "xx_XX");
    m = req(&lc, sizeof(lc));
    assert(localization_handle_message(&m) == -1); /* never invented */
    lc.op = LOCALIZATION_CMD_LOAD_STRINGS;
    memset(lc.code, 0, sizeof(lc.code)); strcpy(lc.code, "ar_SA");
    m = req(&lc, sizeof(lc));
    assert(localization_handle_message(&m) == 0);
    assert(ls->string_count > 0);
    memset(&lc, 0, sizeof(lc));
    lc.magic = LOCALIZATION_CMD_MAGIC;
    lc.op = LOCALIZATION_CMD_QUERY_STRING;
    memset(lc.key, 0, sizeof(lc.key)); strcpy(lc.key, "hello");
    m = req(&lc, sizeof(lc));
    assert(localization_handle_message(&m) == 0);
    memset(lc.key, 0, sizeof(lc.key)); strcpy(lc.key, "no_such_key");
    m = req(&lc, sizeof(lc));
    assert(localization_handle_message(&m) == -1);
    lc.op = LOCALIZATION_CMD_ADD_STRING;
    memset(lc.key, 0, sizeof(lc.key)); strcpy(lc.key, "tranche8");
    memset(lc.value, 0, sizeof(lc.value)); strcpy(lc.value, "eight");
    m = req(&lc, sizeof(lc));
    assert(localization_handle_message(&m) == 0);
    assert(strcmp(localization_get_string(ls, "tranche8"), "eight") == 0);
    lc.value[10] = 'x'; /* nonzero padding */
    m = req(&lc, sizeof(lc));
    assert(localization_handle_message(&m) == -1);

    /* messaging */
    MessagingState* ms = messaging_module_state();
    messaging_init(ms);
    MessagingCmdMsg mc;
    memset(&mc, 0, sizeof(mc));
    mc.magic = MESSAGING_CMD_MAGIC;
    mc.op = MESSAGING_CMD_BROADCAST;
    mc.type = MSG_NOTIFY;
    m = req(&mc, sizeof(mc));
    assert(messaging_handle_message(&m) == -1); /* empty table abstains */
    assert(messaging_register(ms, "probe", probe) == 1);
    mc.op = MESSAGING_CMD_QUERY_REGISTERED;
    memset(mc.dst, 0, sizeof(mc.dst)); strcpy(mc.dst, "probe");
    m = req(&mc, sizeof(mc));
    assert(messaging_handle_message(&m) == 0);
    memset(mc.dst, 0, sizeof(mc.dst)); strcpy(mc.dst, "nobody");
    m = req(&mc, sizeof(mc));
    assert(messaging_handle_message(&m) == -1);
    mc.op = MESSAGING_CMD_DISPATCH;
    memset(mc.dst, 0, sizeof(mc.dst)); strcpy(mc.dst, "probe");
    probe_calls = 0;
    m = req(&mc, sizeof(mc));
    assert(messaging_handle_message(&m) == 0);
    assert(probe_calls == 1);
    mc.op = MESSAGING_CMD_BROADCAST;
    memset(mc.dst, 0, sizeof(mc.dst));
    m = req(&mc, sizeof(mc));
    assert(messaging_handle_message(&m) == 0);
    assert(probe_calls == 2);
    mc.type = MSG_NONE;
    m = req(&mc, sizeof(mc));
    assert(messaging_handle_message(&m) == -1);

    /* vocabulary */
    VocabularyState* v = vocabulary_module_state();
    vocabulary_init(v);
    VocabularyCmdMsg vc;
    memset(&vc, 0, sizeof(vc));
    vc.magic = VOCABULARY_CMD_MAGIC;
    vc.op = VOCABULARY_CMD_QUERY;
    memset(vc.word, 0, sizeof(vc.word)); strcpy(vc.word, "hello");
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == 0);
    memset(vc.word, 0, sizeof(vc.word)); strcpy(vc.word, "unrecorded");
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == -1);
    vc.op = VOCABULARY_CMD_DEFINE;
    memset(vc.word, 0, sizeof(vc.word)); strcpy(vc.word, "hello");
    memset(vc.text, 0, sizeof(vc.text)); strcpy(vc.text, "a greeting");
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == 0);
    vc.op = VOCABULARY_CMD_QUERY_DEFINITION;
    memset(vc.text, 0, sizeof(vc.text));
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == 0);
    vc.op = VOCABULARY_CMD_EXAMPLE;
    memset(vc.text, 0, sizeof(vc.text)); strcpy(vc.text, "hello world");
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == 0);
    vc.op = VOCABULARY_CMD_USE;
    memset(vc.text, 0, sizeof(vc.text));
    int before = 0;
    for (int i = 0; i < v->word_count; i++)
        if (strcmp(v->words[i].word, "hello") == 0) before = v->words[i].count;
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == 0);
    for (int i = 0; i < v->word_count; i++)
        if (strcmp(v->words[i].word, "hello") == 0)
            assert(v->words[i].count == before + 1);
    vc.op = VOCABULARY_CMD_RELATE;
    memset(vc.text, 0, sizeof(vc.text)); strcpy(vc.text, "hi");
    vc.relation = REL_SYNONYM;
    int rel_before = v->relation_count;
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == 0);
    assert(v->relation_count == rel_before + 1);
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == -1); /* duplicate */
    memset(vc.text, 0, sizeof(vc.text)); strcpy(vc.text, "unrecorded");
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == -1);
    vc.relation = 99;
    memset(vc.text, 0, sizeof(vc.text)); strcpy(vc.text, "hey");
    m = req(&vc, sizeof(vc));
    assert(vocabulary_handle_message(&m) == -1);

    printf("test_attention_language_handlers: OK\n");
    return 0;
}
