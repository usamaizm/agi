/* Dummy-handler tranche 17: files-cluster handler contracts.
 * Accept records exactly; unknown types and malformed payloads
 * reject (-1) with state untouched; nothing fabricates file
 * content, a note, a backup, entropy, or a success rate. */
#include "read.h"
#include "write.h"
#include "notes.h"
#include "backup.h"
#include "encrypt.h"
#include "decrypt.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void test_read(void) {
    read_init(read_module_state());
    ReadState* r = read_module_state();
    assert(r->path[0] == '\0' && r->read_count == 0);
    assert(r->history_count == 0 && r->last_read == 0);
    strcpy(r->buffer, "stale");
    ReadReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.path, "data/input.txt");
    good.bytes_read = 12;
    good.read_count = 3;
    good.total_bytes_read = 100;
    good.last_read = 1700000000;
    Message msg = notify(&good, sizeof(good));
    assert(read_handle_message(&msg) == 0);
    assert(strcmp(r->path, "data/input.txt") == 0);
    assert(r->bytes_read == 12 && r->read_count == 3);
    assert(r->total_bytes_read == 100);
    assert(r->last_read == 1700000000);
    /* Unreported content is cleared, never stale. */
    assert(r->buffer[0] == '\0');
    assert(r->history_count == 1);

    ReadReportMsg bad = good;
    bad.bytes_read = MAX_READ_BUFFER;
    msg = notify(&bad, sizeof(bad));
    assert(read_handle_message(&msg) == -1);
    bad = good; bad.read_count = 0;
    msg = notify(&bad, sizeof(bad));
    assert(read_handle_message(&msg) == -1);
    bad = good; bad.total_bytes_read = 11;
    msg = notify(&bad, sizeof(bad));
    assert(read_handle_message(&msg) == -1);
    bad = good; bad.last_read = -1;
    msg = notify(&bad, sizeof(bad));
    assert(read_handle_message(&msg) == -1);
    bad = good; bad.path[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(read_handle_message(&msg) == -1);
    bad = good; bad.path[20] = 'x'; /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(read_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(read_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(read_handle_message(&msg) == -1);
    assert(read_handle_message(NULL) == -1);
    assert(r->read_count == 3 && r->history_count == 1);

    /* Explicit read is exact, or rejects untouched. */
    const char* tmp = "tests/test_files_handlers.tmp";
    FILE* fp = fopen(tmp, "wb");
    assert(fp != NULL);
    assert(fwrite("hello files", 1, 11, fp) == 11);
    assert(fclose(fp) == 0);
    assert(read_file(r, tmp) == 11);
    assert(strcmp(read_get_buffer(r), "hello files") == 0);
    assert(read_get_bytes(r) == 11 && read_has_file(r) == 1);
    assert(r->read_count == 4 && r->total_bytes_read == 111);
    assert(read_file(r, "tests/no-such-file-xyz") == -1);
    assert(r->read_count == 4);
    assert(strcmp(r->path, tmp) == 0);
    /* Oversize file rejects instead of truncating. */
    fp = fopen(tmp, "wb");
    assert(fp != NULL);
    for (int i = 0; i < MAX_READ_BUFFER; i++) fputc('x', fp);
    assert(fclose(fp) == 0);
    assert(read_file(r, tmp) == -1);
    assert(r->bytes_read == 11 && r->read_count == 4);
    remove(tmp);
    read_add_to_history(r, tmp); /* duplicate: no-op */
    assert(r->history_count == 2);
    read_add_to_history(r, "");
    assert(r->history_count == 2);
    read_init(NULL);
    read_run(NULL);
    read_cleanup(NULL);
    for (int i = 0; i < 200; i++) read_run(r);
    assert(r->read_count == 4 && r->history_count == 2);
}

static void test_write(void) {
    write_init(write_module_state());
    WriteState* w = write_module_state();
    assert(w->path[0] == '\0' && w->write_count == 0);
    assert(w->append_mode == 0 && w->history_count == 0);
    strcpy(w->buffer, "stale");
    WriteReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.path, "data/output.txt");
    good.bytes_written = 7;
    good.write_count = 2;
    good.total_bytes_written = 20;
    good.last_write = 1700000001;
    good.append_mode = 1;
    Message msg = notify(&good, sizeof(good));
    assert(write_handle_message(&msg) == 0);
    assert(strcmp(w->path, "data/output.txt") == 0);
    assert(w->bytes_written == 7 && w->write_count == 2);
    assert(w->total_bytes_written == 20 && w->append_mode == 1);
    assert(w->buffer[0] == '\0' && w->history_count == 1);

    WriteReportMsg bad = good;
    bad.bytes_written = -1;
    msg = notify(&bad, sizeof(bad));
    assert(write_handle_message(&msg) == -1);
    bad = good; bad.write_count = 0;
    msg = notify(&bad, sizeof(bad));
    assert(write_handle_message(&msg) == -1);
    bad = good; bad.total_bytes_written = 6;
    msg = notify(&bad, sizeof(bad));
    assert(write_handle_message(&msg) == -1);
    bad = good; bad.append_mode = 2;
    msg = notify(&bad, sizeof(bad));
    assert(write_handle_message(&msg) == -1);
    bad = good; bad.path[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(write_handle_message(&msg) == -1);
    bad = good; bad.path[20] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(write_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(write_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(write_handle_message(&msg) == -1);
    assert(write_handle_message(NULL) == -1);
    assert(w->write_count == 2 && w->history_count == 1);

    /* Explicit write/append are exact. */
    const char* tmp = "tests/test_files_handlers.tmp";
    assert(write_file(w, tmp, "abc") == 3);
    assert(w->append_mode == 0 && w->write_count == 3);
    assert(write_append(w, tmp, "defg") == 4);
    assert(w->append_mode == 1 && w->total_bytes_written == 27);
    FILE* fp = fopen(tmp, "rb");
    assert(fp != NULL);
    char buf[16] = {0};
    assert(fread(buf, 1, sizeof(buf) - 1, fp) == 7);
    assert(fclose(fp) == 0);
    assert(strcmp(buf, "abcdefg") == 0);
    remove(tmp);
    assert(write_file(w, "", "x") == -1);
    assert(write_file(w, tmp, NULL) == -1);
    assert(w->write_count == 4);
    write_set_buffer(w, "staged");
    assert(strcmp(write_get_buffer(w), "staged") == 0);
    char big[MAX_WRITE_BUFFER + 1];
    memset(big, 'y', sizeof(big) - 1);
    big[sizeof(big) - 1] = '\0';
    write_set_buffer(w, big); /* over-long: untouched */
    assert(strcmp(write_get_buffer(w), "staged") == 0);
    assert(write_get_bytes(w) == 4);
    write_init(NULL);
    write_run(NULL);
    write_cleanup(NULL);
    for (int i = 0; i < 200; i++) write_run(w);
    assert(w->write_count == 4 && w->history_count == 2);
}

static void test_notes(void) {
    notes_init(notes_module_state());
    NotesState* n = notes_module_state();
    /* No seed note is invented. */
    assert(n->note_count == 0 && n->last_update == 0);
    assert(notes_get_latest(n) == NULL);
    NotesAppendMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.content, "first reported note");
    good.importance = 0.5f;
    good.timestamp = 1700000002;
    Message msg = notify(&good, sizeof(good));
    assert(notes_handle_message(&msg) == 0);
    assert(n->note_count == 1 && n->current_note_index == 0);
    assert(strcmp(notes_get_latest(n), "first reported note") == 0);
    assert(n->notes[0].importance == 0.5f);
    assert(n->notes[0].timestamp == 1700000002);
    assert(n->notes[0].tag_count == 0);
    assert(n->last_update == 1700000002);

    NotesAppendMsg bad = good;
    bad.importance = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(notes_handle_message(&msg) == -1);
    bad = good; bad.importance = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(notes_handle_message(&msg) == -1);
    bad = good; bad.timestamp = -1;
    msg = notify(&bad, sizeof(bad));
    assert(notes_handle_message(&msg) == -1);
    bad = good; bad.content[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(notes_handle_message(&msg) == -1);
    bad = good; bad.content[30] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(notes_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(notes_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(notes_handle_message(&msg) == -1);
    assert(notes_handle_message(NULL) == -1);
    assert(n->note_count == 1);

    notes_tag(n, "milestone");
    notes_tag(n, "milestone"); /* duplicate: no-op */
    assert(n->notes[0].tag_count == 1);
    notes_add(n, "explicit note", 0.25f);
    assert(n->note_count == 2);
    assert(strcmp(notes_get_latest(n), "explicit note") == 0);
    notes_add(n, "", 0.5f);
    notes_add(n, "bad importance", INFINITY);
    assert(n->note_count == 2);
    /* A full table rejects; the oldest is never evicted. */
    n->note_count = MAX_NOTES;
    msg = notify(&good, sizeof(good));
    assert(notes_handle_message(&msg) == -1);
    notes_add(n, "one too many", 0.5f);
    assert(n->note_count == MAX_NOTES);
    assert(strcmp(n->notes[0].content, "first reported note") == 0);
    n->note_count = 2;
    notes_init(NULL);
    notes_run(NULL);
    notes_cleanup(NULL);
    for (int i = 0; i < 200; i++) notes_run(n);
    assert(n->note_count == 2 && n->milestone_logged == 0);
}

static void test_backup(void) {
    backup_init(backup_module_state());
    BackupState* b = backup_module_state();
    /* No version, interval, or restore claim is invented. */
    assert(b->current_version[0] == '\0' && b->backup_count == 0);
    assert(b->backup_interval == 0 && b->restore_enabled == 0);
    assert(b->last_backup == 0);
    BackupReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.current_version, "1.2.3");
    good.backup_count = 4;
    good.backup_interval = 3600;
    good.restore_enabled = 1;
    good.last_backup = 1700000003;
    Message msg = notify(&good, sizeof(good));
    assert(backup_handle_message(&msg) == 0);
    assert(strcmp(b->current_version, "1.2.3") == 0);
    assert(b->backup_count == 4 && b->backup_interval == 3600);
    assert(b->restore_enabled == 1);
    assert(b->last_backup == 1700000003);

    BackupReportMsg bad = good;
    bad.backup_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(backup_handle_message(&msg) == -1);
    bad = good; bad.backup_interval = -1;
    msg = notify(&bad, sizeof(bad));
    assert(backup_handle_message(&msg) == -1);
    bad = good; bad.restore_enabled = 2;
    msg = notify(&bad, sizeof(bad));
    assert(backup_handle_message(&msg) == -1);
    bad = good; bad.backup_count = 0; /* last_backup must be 0 */
    msg = notify(&bad, sizeof(bad));
    assert(backup_handle_message(&msg) == -1);
    bad = good; bad.current_version[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(backup_handle_message(&msg) == -1);
    bad = good; bad.current_version[10] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(backup_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(backup_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(backup_handle_message(&msg) == -1);
    assert(backup_handle_message(NULL) == -1);
    assert(b->backup_count == 4);

    /* Restore is refused, never claimed. */
    assert(backup_restore(b, 0) == -1);
    assert(backup_restore(NULL, 0) == -1);
    /* Create without a declared version is a no-op. */
    BackupState empty;
    memset(&empty, 0, sizeof(empty));
    backup_create(&empty);
    assert(empty.backup_count == 0 && empty.last_backup == 0);
    backup_create(NULL);
    backup_init(NULL);
    backup_run(NULL);
    backup_cleanup(NULL);
    for (int i = 0; i < 200; i++) backup_run(b);
    assert(b->backup_count == 4 && b->last_backup == 1700000003);
}

static void test_encrypt_decrypt(void) {
    encrypt_init(encrypt_module_state());
    decrypt_init(decrypt_module_state());
    EncryptState* e = encrypt_module_state();
    DecryptState* d = decrypt_module_state();
    assert(e->key_length == 0 && e->algorithm == 0);
    assert(e->encryption_count == 0 && isnan(e->entropy));
    assert(d->key_length == 0 && d->algorithm == 0);
    assert(d->decryption_count == 0 && d->failed_attempts == 0);
    assert(isnan(d->success_rate));

    EncryptReportMsg good;
    memset(&good, 0, sizeof(good));
    good.algorithm = 1;
    good.encryption_count = 9;
    good.entropy = 0.75f;
    Message msg = notify(&good, sizeof(good));
    assert(encrypt_handle_message(&msg) == 0);
    assert(e->algorithm == 1 && e->encryption_count == 9);
    assert(e->entropy == 0.75f && e->key_length == 0);

    EncryptReportMsg bad = good;
    bad.algorithm = -1;
    msg = notify(&bad, sizeof(bad));
    assert(encrypt_handle_message(&msg) == -1);
    bad = good; bad.encryption_count = -1;
    msg = notify(&bad, sizeof(bad));
    assert(encrypt_handle_message(&msg) == -1);
    bad = good; bad.entropy = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(encrypt_handle_message(&msg) == -1);
    bad = good; bad.entropy = 1.5f;
    msg = notify(&bad, sizeof(bad));
    assert(encrypt_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(encrypt_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(encrypt_handle_message(&msg) == -1);
    assert(encrypt_handle_message(NULL) == -1);
    assert(e->encryption_count == 9);

    DecryptReportMsg dgood;
    memset(&dgood, 0, sizeof(dgood));
    dgood.algorithm = 1;
    dgood.decryption_count = 3;
    dgood.failed_attempts = 1;
    dgood.success_rate = 0.75f;
    msg = notify(&dgood, sizeof(dgood));
    assert(decrypt_handle_message(&msg) == 0);
    assert(d->decryption_count == 3 && d->failed_attempts == 1);
    assert(d->success_rate == 0.75f && d->key_length == 0);

    DecryptReportMsg dbad = dgood;
    dbad.success_rate = 1.0f; /* not the counted ratio */
    msg = notify(&dbad, sizeof(dbad));
    assert(decrypt_handle_message(&msg) == -1);
    dbad = dgood; dbad.decryption_count = 0;
    dbad.failed_attempts = 0; dbad.success_rate = 1.0f;
    msg = notify(&dbad, sizeof(dbad));
    assert(decrypt_handle_message(&msg) == -1);
    dbad = dgood; dbad.failed_attempts = -1;
    msg = notify(&dbad, sizeof(dbad));
    assert(decrypt_handle_message(&msg) == -1);
    msg = notify(&dgood, sizeof(dgood) - 1);
    assert(decrypt_handle_message(&msg) == -1);
    msg = notify(&dgood, sizeof(dgood));
    msg.type = MSG_REQUEST;
    assert(decrypt_handle_message(&msg) == -1);
    assert(decrypt_handle_message(NULL) == -1);
    assert(d->decryption_count == 3 && d->failed_attempts == 1);

    /* Explicit round-trip is exact; keys are never truncated. */
    encrypt_init(e);
    decrypt_init(d);
    char cipher[64];
    strcpy(cipher, "untouched");
    encrypt_data(e, "secret", cipher, sizeof(cipher));
    assert(strcmp(cipher, "untouched") == 0);
    assert(e->encryption_count == 0);
    char plain[64];
    strcpy(plain, "untouched");
    assert(decrypt_data(d, "secret", plain, sizeof(plain)) == -1);
    assert(strcmp(plain, "untouched") == 0);
    assert(d->failed_attempts == 1 && d->success_rate == 0.0f);
    char long_key[MAX_KEY_LENGTH + 1];
    memset(long_key, 'k', sizeof(long_key) - 1);
    long_key[sizeof(long_key) - 1] = '\0';
    encrypt_set_key(e, long_key);
    decrypt_set_key(d, long_key);
    assert(e->key_length == 0 && d->key_length == 0);
    encrypt_set_key(e, "correct horse");
    decrypt_set_key(d, "correct horse");
    assert(e->key_length == 13 && isnan(encrypt_get_entropy(e)));
    encrypt_data(e, "hello files", cipher, sizeof(cipher));
    assert(e->encryption_count == 1);
    assert(strcmp(cipher, "hello files") != 0);
    assert(decrypt_data(d, cipher, plain, sizeof(plain)) == 0);
    assert(strcmp(plain, "hello files") == 0);
    assert(d->decryption_count == 1 && d->success_rate == 0.5f);
    assert(decrypt_get_success_rate(d) == 0.5f);
    /* Input that does not fit rejects untouched. */
    strcpy(cipher, "untouched");
    encrypt_data(e, "hello files", cipher, 4);
    assert(strcmp(cipher, "untouched") == 0);
    assert(e->encryption_count == 1);
    strcpy(plain, "untouched");
    assert(decrypt_data(d, "hello files", plain, 4) == -1);
    assert(strcmp(plain, "untouched") == 0);
    assert(d->decryption_count == 1 && d->failed_attempts == 1);
    encrypt_init(NULL);
    encrypt_run(NULL);
    encrypt_cleanup(NULL);
    decrypt_init(NULL);
    decrypt_run(NULL);
    decrypt_cleanup(NULL);
    for (int i = 0; i < 200; i++) {
        encrypt_run(e);
        decrypt_run(d);
    }
    assert(e->encryption_count == 1 && d->decryption_count == 1);
}

int main(void) {
    test_read();
    test_write();
    test_notes();
    test_backup();
    test_encrypt_decrypt();
    printf("files handler tests passed\n");
    return 0;
}
