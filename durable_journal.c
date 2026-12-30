#include "durable_journal.h"
#include "memory_safety.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

static uint32_t hash_record(uint64_t sequence, uint32_t type,
                            const unsigned char *payload, size_t length) {
    uint32_t hash = 2166136261u;
    unsigned int i;
    for (i = 0; i < 8; ++i) {
        hash ^= (unsigned char)(sequence >> (i * 8));
        hash *= 16777619u;
    }
    for (i = 0; i < 4; ++i) {
        hash ^= (unsigned char)(type >> (i * 8));
        hash *= 16777619u;
    }
    for (i = 0; i < length; ++i) {
        hash ^= payload[i];
        hash *= 16777619u;
    }
    return hash;
}

static void journal_lock(DurableJournal *journal) {
    bool expected = false;
    while (!atomic_compare_exchange_weak_explicit(
        &journal->lock, &expected, true,
        memory_order_acquire, memory_order_relaxed))
        expected = false;
}

static void journal_unlock(DurableJournal *journal) {
    atomic_store_explicit(&journal->lock, false, memory_order_release);
}

static int create_private_file(const char *path) {
#ifdef _WIN32
    int fd = _open(path, _O_CREAT | _O_RDWR | _O_APPEND,
                   _S_IREAD | _S_IWRITE);
    if (fd >= 0 && _chmod(path, _S_IREAD | _S_IWRITE) != 0) {
        _close(fd);
        return -1;
    }
    return fd;
#else
    int flags = O_CREAT | O_RDWR | O_APPEND;
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    int fd = open(path, flags, 0600);
    if (fd >= 0 && fchmod(fd, 0600) != 0) {
        close(fd);
        return -1;
    }
    return fd;
#endif
}

static int close_file_descriptor(int fd) {
#ifdef _WIN32
    return _close(fd);
#else
    return close(fd);
#endif
}

static FILE *open_append_stream(const char *path) {
    int fd;
    FILE *file;
#ifdef _WIN32
    fd = _open(path, _O_CREAT | _O_WRONLY | _O_APPEND,
               _S_IREAD | _S_IWRITE);
    if (fd >= 0 && _chmod(path, _S_IREAD | _S_IWRITE) != 0) {
        _close(fd);
        return NULL;
    }
    if (fd < 0) return NULL;
    file = _fdopen(fd, "ab");
#else
    {
        int flags = O_CREAT | O_WRONLY | O_APPEND;
#ifdef O_NOFOLLOW
        flags |= O_NOFOLLOW;
#endif
        fd = open(path, flags, 0600);
    }
    if (fd >= 0 && fchmod(fd, 0600) != 0) {
        close(fd);
        return NULL;
    }
    if (fd < 0) return NULL;
    file = fdopen(fd, "ab");
#endif
    if (!file) {
        close_file_descriptor(fd);
        return NULL;
    }
    return file;
}

static int sync_stream(FILE *file) {
    if (fflush(file) != 0) return 0;
#ifdef _WIN32
    return _commit(_fileno(file)) == 0;
#else
    return fsync(fileno(file)) == 0;
#endif
}

#ifndef _WIN32
static int sync_parent_directory(const char *path) {
    char directory[256];
    char *slash;
    int fd, result;
    if (!path || strlen(path) >= sizeof(directory)) return 0;
    memcpy(directory, path, strlen(path) + 1);
    slash = strrchr(directory, '/');
    if (!slash) {
        safe_strcpy(directory, ".", sizeof(directory));
    } else if (slash == directory) {
        slash[1] = '\0';
    } else {
        *slash = '\0';
    }
#ifdef O_DIRECTORY
    fd = open(directory, O_RDONLY | O_DIRECTORY);
#else
    fd = open(directory, O_RDONLY);
#endif
    if (fd < 0) return 0;
    result = fsync(fd) == 0;
    if (close(fd) != 0) result = 0;
    return result;
}
#endif

bool durable_journal_open(DurableJournal *journal, const char *path) {
    int fd;
#ifndef _WIN32
    int existed;
#endif
    if (!journal || !path || !path[0] ||
        strlen(path) >= sizeof(journal->path))
        return false;
    memset(journal->path, 0, sizeof(journal->path));
    memcpy(journal->path, path, strlen(path) + 1);
    journal->next_sequence = 1;
    journal->records_written = 0;
    journal->rejected = 0;
    atomic_init(&journal->lock, false);
#ifndef _WIN32
    existed = access(path, F_OK) == 0;
#endif
    fd = create_private_file(path);
    if (fd < 0) return false;
    if (close_file_descriptor(fd) != 0) return false;
#ifndef _WIN32
    if (!existed && !sync_parent_directory(path)) return false;
#endif
    (void)durable_journal_replay(journal, NULL, NULL);
    return journal->rejected == 0;
}

bool durable_journal_append(DurableJournal *journal, uint32_t type,
                            const void *data, size_t length) {
    const unsigned char *payload = data;
    FILE *file;
    uint64_t sequence;
    uint32_t hash;
    size_t i;
    int ok = 1;
    if (!journal) return false;
    journal_lock(journal);
    if (!journal->path[0] || journal->rejected ||
        (!data && length) || length > JOURNAL_PAYLOAD_MAX) {
        journal->rejected++;
        journal_unlock(journal);
        return false;
    }
    file = open_append_stream(journal->path);
    if (!file) {
        journal->rejected++;
        journal_unlock(journal);
        return false;
    }
    sequence = journal->next_sequence;
    hash = hash_record(sequence, type, payload, length);
    if (fprintf(file, "%llu %u %zu %08x ",
                (unsigned long long)sequence, type, length, hash) < 0)
        ok = 0;
    for (i = 0; ok && i < length; ++i) {
        if (fprintf(file, "%02x", payload[i]) < 0) ok = 0;
    }
    if (ok && fputc('\n', file) == EOF) ok = 0;
    if (ok && !sync_stream(file)) ok = 0;
    if (fclose(file) != 0) ok = 0;
    if (!ok) {
        journal->rejected++;
        journal_unlock(journal);
        return false;
    }
    journal->next_sequence++;
    journal->records_written++;
    journal_unlock(journal);
    return true;
}

size_t durable_journal_replay(DurableJournal *journal,
                              JournalReplayFn replay, void *context) {
    FILE *file;
    size_t count = 0;
    uint64_t expected = 1;
    char line[JOURNAL_PAYLOAD_MAX * 2 + 128];
    if (!journal || !journal->path[0]) return 0;
    journal_lock(journal);
    file = fopen(journal->path, "rb");
    if (!file) {
        journal->next_sequence = 1;
        journal_unlock(journal);
        return 0;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        unsigned long long sequence = 0;
        unsigned int type = 0, length = 0, stored_hash = 0;
        unsigned char payload[JOURNAL_PAYLOAD_MAX];
        size_t line_length = strlen(line), i;
        int offset = 0, valid = 1;
        if (line_length == 0 || line[line_length - 1] != '\n') {
            journal->rejected++;
            break;
        }
        line[--line_length] = '\0';
        if (sscanf(line, "%llu %u %u %x %n",
                   &sequence, &type, &length, &stored_hash, &offset) != 4 ||
            sequence != expected || length > JOURNAL_PAYLOAD_MAX ||
            offset < 0 || line_length - (size_t)offset != (size_t)length * 2) {
            journal->rejected++;
            break;
        }
        for (i = 0; i < length; ++i) {
            const char high = line[(size_t)offset + (size_t)(i * 2)];
            const char low = line[(size_t)offset + (size_t)(i * 2) + 1];
            int high_nibble, low_nibble;
            if (high >= '0' && high <= '9') high_nibble = high - '0';
            else if (high >= 'a' && high <= 'f') high_nibble = high - 'a' + 10;
            else if (high >= 'A' && high <= 'F') high_nibble = high - 'A' + 10;
            else { valid = 0; break; }
            if (low >= '0' && low <= '9') low_nibble = low - '0';
            else if (low >= 'a' && low <= 'f') low_nibble = low - 'a' + 10;
            else if (low >= 'A' && low <= 'F') low_nibble = low - 'A' + 10;
            else { valid = 0; break; }
            payload[i] = (unsigned char)((high_nibble << 4) | low_nibble);
        }
        if (!valid ||
            hash_record((uint64_t)sequence, (uint32_t)type,
                        payload, length) != (uint32_t)stored_hash) {
            journal->rejected++;
            break;
        }
        if (replay && !replay(context, (uint64_t)sequence,
                              (uint32_t)type, payload, length)) {
            journal->rejected++;
            break;
        }
        count++;
        expected++;
    }
    if (ferror(file)) journal->rejected++;
    if (fclose(file) != 0) journal->rejected++;
    journal->next_sequence = expected;
    journal->records_written = count;
    journal_unlock(journal);
    return count;
}
