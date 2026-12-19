/* Dummy-handler tranche 9: identity-cluster handlers (id, ids,
 * identification, identifications, name, names). Pins each
 * handler's contract: accepted signal records exactly the
 * producer-reported state; unknown type, malformed/truncated
 * payload, nonzero padding, empty or over-long names, invalid
 * ids/types/flags, duplicates, and full tables are rejected
 * (-1) with state untouched — fail-closed, never absorbed.
 * Identity is not trust: nothing is verified by message, ids
 * never wrap or repeat, and ticking drifts nothing. */

#include "id.h"
#include "ids.h"
#include "identification.h"
#include "identifications.h"
#include "name.h"
#include "names.h"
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

int main(void) {
    /* id: prefix recorded exactly, no id issued; padding, empty,
     * truncated, and wrong-type reject untouched. Exhaustion is
     * explicit and never wraps. */
    IdState* id = id_module_state();
    id_init(id);
    IdPrefixMsg prefix = {0};
    strcpy(prefix.prefix, "agi-");
    Message m = binary_msg(MSG_NOTIFY, &prefix, sizeof(prefix));
    assert(id_handle_message(&m) == 0);
    assert(strcmp(id->prefix, "agi-") == 0);
    assert(id->issued_count == 0 && id_peek(id) == 1);
    prefix.prefix[6] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &prefix, sizeof(prefix));
    assert(id_handle_message(&m) == -1);
    assert(strcmp(id->prefix, "agi-") == 0);
    memset(&prefix, 0, sizeof(prefix)); /* empty */
    m = binary_msg(MSG_NOTIFY, &prefix, sizeof(prefix));
    assert(id_handle_message(&m) == -1);
    strcpy(prefix.prefix, "agi-");
    m = binary_msg(MSG_REQUEST, &prefix, sizeof(prefix));
    assert(id_handle_message(&m) == -1);
    m = binary_msg(MSG_NOTIFY, &prefix, sizeof(prefix) - 1);
    assert(id_handle_message(&m) == -1);
    id_set_prefix(id, "this-prefix-is-far-too-long");
    assert(strcmp(id->prefix, "agi-") == 0); /* no truncation */
    assert(id_next(id) == 1 && id_next(id) == 2);
    id->next_id = MAX_ID;
    assert(id_next(id) == MAX_ID);
    assert(id_next(id) == -1); /* exhausted, no wrap */
    assert(id_peek(id) == -1);
    id_reset(id);
    assert(id_peek(id) == 1 && id->issued_count == 0);

    /* ids: reported id recorded exactly; duplicates and invalid
     * ids reject; issuance never repeats a recorded id; recycled
     * slots are not valid and may be reissued; full rejects. */
    IdsState* ids = ids_module_state();
    ids_init(ids);
    IdsRecordMsg record = {0};
    record.id = 7;
    m = binary_msg(MSG_NOTIFY, &record, sizeof(record));
    assert(ids_handle_message(&m) == 0);
    assert(ids_is_valid(ids, 7) && ids_count(ids) == 1);
    assert(ids_handle_message(&m) == -1); /* duplicate */
    assert(ids_count(ids) == 1);
    record.id = 0;
    m = binary_msg(MSG_NOTIFY, &record, sizeof(record));
    assert(ids_handle_message(&m) == -1);
    record.id = -3;
    m = binary_msg(MSG_NOTIFY, &record, sizeof(record));
    assert(ids_handle_message(&m) == -1);
    m = binary_msg(MSG_REQUEST, &record, sizeof(record));
    assert(ids_handle_message(&m) == -1);
    assert(ids_issue(ids) == 1); /* smallest unrecorded */
    assert(ids_issue(ids) == 2);
    ids_recycle(ids, 7);
    assert(!ids_is_valid(ids, 7));
    assert(!ids_is_valid(ids, -1)); /* recycled slot is not an id */
    assert(ids_count(ids) == 2);
    record.id = 7;
    m = binary_msg(MSG_NOTIFY, &record, sizeof(record));
    assert(ids_handle_message(&m) == 0); /* re-record after recycle */
    ids_init(ids);
    for (int i = 1; i <= MAX_IDS; i++) {
        record.id = i;
        m = binary_msg(MSG_NOTIFY, &record, sizeof(record));
        assert(ids_handle_message(&m) == 0);
    }
    record.id = MAX_IDS + 1;
    m = binary_msg(MSG_NOTIFY, &record, sizeof(record));
    assert(ids_handle_message(&m) == -1); /* full */
    assert(ids_issue(ids) == -1);
    assert(ids_count(ids) == MAX_IDS);

    /* identification: recorded exactly and unverified; malformed
     * payloads reject untouched; verify needs a recorded entry. */
    IdentificationState* identification =
        identification_module_state();
    identification_init(identification);
    identification_verify(identification);
    assert(!identification_is_verified(identification));
    IdentificationMsg ident = {0};
    ident.id = 42;
    ident.type = 2;
    ident.created_at = 1700000000;
    strcpy(ident.name, "cell-42");
    strcpy(ident.metadata, "producer report");
    m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
    assert(identification_handle_message(&m) == 0);
    assert(identification->id == 42 && identification->type == 2);
    assert(identification->created_at == 1700000000);
    assert(strcmp(identification->name, "cell-42") == 0);
    assert(strcmp(identification->metadata, "producer report") == 0);
    assert(!identification_is_verified(identification));
    ident.name[9] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
    assert(identification_handle_message(&m) == -1);
    assert(strcmp(identification->name, "cell-42") == 0);
    memset(&ident, 0, sizeof(ident));
    ident.id = 0; /* invalid id, empty name */
    strcpy(ident.name, "nobody");
    m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
    assert(identification_handle_message(&m) == -1);
    ident.id = 43;
    ident.type = -1;
    m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
    assert(identification_handle_message(&m) == -1);
    ident.type = 0;
    ident.created_at = -1;
    m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
    assert(identification_handle_message(&m) == -1);
    assert(identification->id == 42);
    m = binary_msg(MSG_REQUEST, &ident, sizeof(ident));
    assert(identification_handle_message(&m) == -1);
    identification_create(identification, 44,
                          "a-name-far-too-long-for-the-field-"
                          "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
                          0);
    assert(identification->id == 42); /* no truncation */
    identification_create(identification, 44, "cell-44", 1);
    assert(identification->id == 44);
    assert(identification->metadata[0] == '\0'); /* no stale carry */
    assert(!identification_is_verified(identification));

    /* identifications: appends exactly and unverified; duplicate
     * id or name and full table reject; explicit register
     * consumes no id on rejection. */
    IdentificationsState* identifications =
        identifications_module_state();
    identifications_init(identifications);
    id_init(id_module_state());
    memset(&ident, 0, sizeof(ident));
    ident.id = 100;
    ident.type = 1;
    ident.created_at = 1700000001;
    strcpy(ident.name, "alpha");
    m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
    assert(identifications_handle_message(&m) == 0);
    assert(identifications_count(identifications) == 1);
    assert(identifications_find_by_name(identifications, "alpha") ==
           100);
    assert(!identifications->entries[0].verified_flag);
    assert(identifications_handle_message(&m) == -1); /* dup id+name */
    ident.id = 101; /* duplicate name, new id */
    m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
    assert(identifications_handle_message(&m) == -1);
    strcpy(ident.name, "beta"); /* duplicate id, new name */
    ident.id = 100;
    m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
    assert(identifications_handle_message(&m) == -1);
    assert(identifications_count(identifications) == 1);
    assert(identifications_register(identifications, "alpha", 0) ==
           -1);
    assert(id_peek(id_module_state()) == 1); /* no id consumed */
    int registered =
        identifications_register(identifications, "gamma", 3);
    assert(registered == 1);
    assert(identifications_lookup(identifications, 1) != NULL);
    assert(!identifications_lookup(identifications, 1)
                ->verified_flag);
    identifications_init(identifications);
    for (int i = 0; i < MAX_ENTRIES; i++) {
        memset(&ident, 0, sizeof(ident));
        ident.id = 1000 + i;
        snprintf(ident.name, sizeof(ident.name), "entry-%d", i);
        m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
        assert(identifications_handle_message(&m) == 0);
    }
    memset(&ident, 0, sizeof(ident));
    ident.id = 9999;
    strcpy(ident.name, "overflow");
    m = binary_msg(MSG_NOTIFY, &ident, sizeof(ident));
    assert(identifications_handle_message(&m) == -1); /* full */
    assert(identifications_count(identifications) == MAX_ENTRIES);

    /* name: recorded exactly with computed length/hash; padding,
     * empty, negative flags, and over-long text reject. */
    NameState* name = name_module_state();
    name_init(name);
    NameMsg name_msg = {0};
    strcpy(name_msg.text, "muse");
    name_msg.flags = 3;
    m = binary_msg(MSG_NOTIFY, &name_msg, sizeof(name_msg));
    assert(name_handle_message(&m) == 0);
    assert(strcmp(name->text, "muse") == 0 && name->length == 4);
    assert(name->flags == 3 && name_hash(name) != 0);
    name_msg.text[6] = 'x'; /* nonzero padding */
    m = binary_msg(MSG_NOTIFY, &name_msg, sizeof(name_msg));
    assert(name_handle_message(&m) == -1);
    assert(strcmp(name->text, "muse") == 0);
    memset(&name_msg, 0, sizeof(name_msg));
    strcpy(name_msg.text, "muse");
    name_msg.flags = -1;
    m = binary_msg(MSG_NOTIFY, &name_msg, sizeof(name_msg));
    assert(name_handle_message(&m) == -1);
    name_set(name, "a-name-far-too-long-for-the-field-"
                   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    assert(strcmp(name->text, "muse") == 0); /* no truncation */
    char out[8];
    name_get(name, out, sizeof(out));
    assert(strcmp(out, "muse") == 0);

    /* names: appends exactly; duplicates and full table reject;
     * remove/list stay exact. */
    NamesState* names = names_module_state();
    names_init(names);
    NamesMsg entry = {0};
    strcpy(entry.name, "alpha");
    entry.value = 10;
    m = binary_msg(MSG_NOTIFY, &entry, sizeof(entry));
    assert(names_handle_message(&m) == 0);
    assert(names_find(names, "alpha") == 10);
    entry.value = 99;
    m = binary_msg(MSG_NOTIFY, &entry, sizeof(entry));
    assert(names_handle_message(&m) == -1); /* duplicate */
    assert(names_find(names, "alpha") == 10); /* not replaced */
    memset(&entry, 0, sizeof(entry)); /* empty name */
    m = binary_msg(MSG_NOTIFY, &entry, sizeof(entry));
    assert(names_handle_message(&m) == -1);
    assert(names_add(names, "a-name-far-too-long-for-the-field-"
                            "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
                     1) == -1);
    assert(names->count == 1);
    assert(names_add(names, "beta", 20) == 0);
    char listing[64];
    names_list(names, listing, sizeof(listing));
    assert(strcmp(listing, "alpha=10\nbeta=20\n") == 0);
    assert(names_remove(names, "alpha") == 0);
    assert(names_find(names, "alpha") == -1);
    assert(names_find(names, "beta") == 20);
    names_init(names);
    for (int i = 0; i < NAMES_MAX; i++) {
        memset(&entry, 0, sizeof(entry));
        snprintf(entry.name, sizeof(entry.name), "name-%d", i);
        entry.value = i;
        m = binary_msg(MSG_NOTIFY, &entry, sizeof(entry));
        assert(names_handle_message(&m) == 0);
    }
    memset(&entry, 0, sizeof(entry));
    strcpy(entry.name, "overflow");
    m = binary_msg(MSG_NOTIFY, &entry, sizeof(entry));
    assert(names_handle_message(&m) == -1); /* full */
    assert(names->count == NAMES_MAX);

    /* Ticking drifts nothing in the cluster. */
    id_init(id_module_state());
    strcpy(id_module_state()->prefix, "agi-");
    ids_init(ids_module_state());
    identification_init(identification_module_state());
    identifications_init(identifications_module_state());
    name_init(name_module_state());
    names_init(names_module_state());
    for (int i = 0; i < 200; i++) {
        id_run(id_module_state());
        ids_run(ids_module_state());
        identification_run(identification_module_state());
        identifications_run(identifications_module_state());
        name_run(name_module_state());
        names_run(names_module_state());
    }
    assert(id_module_state()->issued_count == 0);
    assert(ids_count(ids_module_state()) == 0);
    assert(identification_module_state()->id == 0);
    assert(identifications_count(identifications_module_state()) == 0);
    assert(name_module_state()->length == 0);
    assert(names_module_state()->count == 0);

    printf("identity handler tests passed\n");
    return 0;
}
