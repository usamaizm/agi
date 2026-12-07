#ifndef DURABLE_JOURNAL_H
#define DURABLE_JOURNAL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define JOURNAL_PAYLOAD_MAX 256
typedef struct { char path[256]; uint64_t next_sequence; uint64_t records_written,rejected; } DurableJournal;
typedef bool (*JournalReplayFn)(void *context,uint64_t sequence,uint32_t type,const unsigned char *payload,size_t length);
bool durable_journal_open(DurableJournal *journal,const char *path);
bool durable_journal_append(DurableJournal *journal,uint32_t type,const void *payload,size_t length);
size_t durable_journal_replay(DurableJournal *journal,JournalReplayFn replay,void *context);
#endif