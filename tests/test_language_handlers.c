/* Dummy-handler tranche 7: language-cluster handlers (language,
 * vocabulary, localization, translate, messaging, messenger).
 * Pins each handler's contract: accepted signal records exactly
 * the producer-reported state; unknown type, malformed/truncated
 * payload, nonzero padding, unregistered names/codes, duplicates,
 * and full tables are rejected (-1) with state untouched —
 * fail-closed, never absorbed. No salience, similarity, fluency,
 * or confidence is fabricated. */

#include "language.h"
#include "vocabulary.h"
#include "localization.h"
#include "translate.h"
#include "messaging.h"
#include "messenger.h"
#include "port.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Message binary_msg(MessageType type, const void* payload,
                          size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = type;
    msg.from_port = -1;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static Message text_msg(MessageType type, const char* text) {
    return binary_msg(type, text, strlen(text) + 1);
}

static int dispatch_probe_calls;
static int dispatch_probe(const char* src, const char* dst, int type,
                          void* data, int size) {
    (void)src;
    (void)dst;
    (void)data;
    (void)size;
    dispatch_probe_calls++;
    return type == MSG_NOTIFY ? 0 : -1;
}

int main(void) {
    /* language: text tokenized only; empty/whitespace/type reject. */
    LanguageState* lang = language_module_state();
    memset(lang, 0, sizeof(*lang));
    Message m = text_msg(MSG_NOTIFY, "hello brave world");
    assert(language_handle_message(&m) == 0);
    assert(lang->token_count == 3);
    assert(strcmp(lang->tokens[0], "hello") == 0);
    assert(strcmp(lang->tokens[2], "world") == 0);
    m = text_msg(MSG_REQUEST, "hello");
    assert(language_handle_message(&m) == -1);
    m = text_msg(MSG_NOTIFY, "   ");
    assert(language_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, "", 1);
    assert(language_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, "no-nul", 6);
    assert(language_handle_message(&m) == -1);
    assert(lang->token_count == 3);
    assert(language_handle_message(NULL) == -1);

    /* vocabulary: word recorded, salience 0; duplicate, bad type,
     * nonzero padding, and truncation reject untouched. Use and
     * relate invent no salience/strength; same-type similarity
     * is not evidence. */
    VocabularyState* vocab = vocabulary_module_state();
    vocabulary_init(vocab);
    int words_before = vocab->word_count;
    VocabWordMsg word = {0};
    strcpy(word.word, "Lantern");
    word.type = WORD_TYPE_NOUN;
    m = binary_msg(MSG_NOTIFY, &word, sizeof(word));
    assert(vocabulary_handle_message(&m) == 0);
    assert(vocab->word_count == words_before + 1);
    assert(vocabulary_lookup(vocab, "lantern") != NULL);
    assert(vocab->words[vocab->word_count - 1].salience == 0.0f);
    assert(vocab->words[vocab->word_count - 1].type == WORD_TYPE_NOUN);
    assert(vocabulary_handle_message(&m) == -1); /* duplicate */
    word.type = WORD_TYPE_INTERJECTION + 1;
    strcpy(word.word, "other");
    m = binary_msg(MSG_NOTIFY, &word, sizeof(word));
    assert(vocabulary_handle_message(&m) == -1);
    word.type = WORD_TYPE_NOUN;
    word.word[20] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &word, sizeof(word));
    assert(vocabulary_handle_message(&m) == -1);
    memset(&word, 0, sizeof(word));
    strcpy(word.word, "candle");
    word.type = WORD_TYPE_NOUN;
    m = binary_msg(MSG_NOTIFY, &word, sizeof(word) - 1);
    assert(vocabulary_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &word, sizeof(word));
    assert(vocabulary_handle_message(&m) == -1);
    assert(vocab->word_count == words_before + 1);
    vocabulary_use_word(vocab, "lantern");
    assert(vocab->words[vocab->word_count - 1].salience == 0.0f);
    vocabulary_relate(vocab, "lantern", "candle", REL_SYNONYM);
    assert(vocab->relations[vocab->relation_count - 1].strength == 0.0f);
    assert(vocabulary_similarity(vocab, "lantern", "hello") == 0.0f);
    assert(vocabulary_similarity(vocab, "lantern", "lantern") == 1.0f);
    for (int i = 0; i < 200; i++) vocabulary_run(vocab);
    assert(vocab->word_count == words_before + 1);

    /* localization: registered code activates; unknown/oversize
     * reject with the active locale untouched. */
    LocalizationState* loc = localization_module_state();
    localization_init(loc);
    assert(localization_get_active_locale(loc) != NULL);
    assert(strcmp(localization_get_active_locale(loc)->code,
                  "en_US") == 0);
    m = text_msg(MSG_NOTIFY, "ar_SA");
    assert(localization_handle_message(&m) == 0);
    assert(strcmp(localization_get_active_locale(loc)->code,
                  "ar_SA") == 0);
    m = text_msg(MSG_NOTIFY, "xx_YY");
    assert(localization_handle_message(&m) == -1);
    m = text_msg(MSG_REQUEST, "en_US");
    assert(localization_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, "en_US_extra_long", 16);
    assert(localization_handle_message(&m) == -1);
    assert(strcmp(localization_get_active_locale(loc)->code,
                  "ar_SA") == 0);
    assert(loc->avg_confidence == 0.0f);

    /* translate: direction between registered languages only;
     * fluency/confidence stay at recorded evidence (0). */
    TranslateState* tr = translate_module_state();
    translate_init(tr);
    assert(tr->languages[0].fluency == 0.0f);
    TranslateDirectionMsg dir = {0};
    strcpy(dir.source, "ar");
    strcpy(dir.target, "en");
    m = binary_msg(MSG_NOTIFY, &dir, sizeof(dir));
    assert(translate_handle_message(&m) == 0);
    assert(strcmp(tr->current_source, "ar") == 0);
    assert(strcmp(tr->current_target, "en") == 0);
    strcpy(dir.target, "xx");
    m = binary_msg(MSG_NOTIFY, &dir, sizeof(dir));
    assert(translate_handle_message(&m) == -1);
    assert(strcmp(tr->current_target, "en") == 0);
    memset(&dir, 0, sizeof(dir));
    strcpy(dir.source, "en");
    strcpy(dir.target, "ar");
    dir.source[5] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &dir, sizeof(dir));
    assert(translate_handle_message(&m) == -1);
    char out[128];
    translate_set_direction(tr, "en", "ar");
    assert(translate_text(tr, "hello", out, sizeof(out)) == 1);
    assert(tr->avg_confidence == 0.0f);
    assert(translate_get_confidence(tr, "hello world") == 0.0f);
    for (int i = 0; i < 200; i++) translate_run(tr);
    assert(tr->avg_confidence == 0.0f);

    /* messaging: dispatch reaches only registered ports. */
    MessagingState* messaging = messaging_module_state();
    messaging_init(messaging);
    assert(messaging_register(messaging, "probe", dispatch_probe) == 1);
    MessagingDispatchMsg dispatch = {0};
    strcpy(dispatch.dst, "probe");
    dispatch.type = MSG_NOTIFY;
    m = binary_msg(MSG_NOTIFY, &dispatch, sizeof(dispatch));
    assert(messaging_handle_message(&m) == 0);
    assert(dispatch_probe_calls == 1);
    assert(messaging->dispatch_count == 1);
    strcpy(dispatch.dst, "nobody");
    m = binary_msg(MSG_NOTIFY, &dispatch, sizeof(dispatch));
    assert(messaging_handle_message(&m) == -1);
    strcpy(dispatch.dst, "probe");
    dispatch.type = MSG_NONE;
    m = binary_msg(MSG_NOTIFY, &dispatch, sizeof(dispatch));
    assert(messaging_handle_message(&m) == -1);
    dispatch.type = MSG_OBSERVATION + 1;
    m = binary_msg(MSG_NOTIFY, &dispatch, sizeof(dispatch));
    assert(messaging_handle_message(&m) == -1);
    assert(dispatch_probe_calls == 1);
    assert(messaging->dispatch_count == 1);

    /* messenger: log entry recorded undelivered; malformed and
     * full-log reports reject untouched. */
    MessengerState* messenger = messenger_module_state();
    messenger_init(messenger);
    MessengerLogMsg log = {0};
    strcpy(log.src, "language");
    strcpy(log.dst, "cognition");
    log.type = MSG_NOTIFY;
    m = binary_msg(MSG_NOTIFY, &log, sizeof(log));
    assert(messenger_handle_message(&m) == 0);
    assert(messenger->log_count == 1);
    assert(messenger->delivered_count == 0);
    assert(messenger->message_log[0].delivered == 0);
    log.type = MSG_NONE;
    m = binary_msg(MSG_NOTIFY, &log, sizeof(log));
    assert(messenger_handle_message(&m) == -1);
    log.type = MSG_NOTIFY;
    log.src[20] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &log, sizeof(log));
    assert(messenger_handle_message(&m) == -1);
    assert(messenger->log_count == 1);
    assert(messenger->failed_count == 0);
    messenger->log_count = MAX_MESSAGE_LOG;
    memset(&log, 0, sizeof(log));
    strcpy(log.src, "a");
    strcpy(log.dst, "b");
    log.type = MSG_NOTIFY;
    m = binary_msg(MSG_NOTIFY, &log, sizeof(log));
    assert(messenger_handle_message(&m) == -1);
    assert(messenger->failed_count == 0);

    printf("test_language_handlers: all assertions passed\n");
    return 0;
}
