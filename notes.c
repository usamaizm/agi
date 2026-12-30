#include "notes.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
#include "memory_safety.h"

#include <math.h>
#include <string.h>

static NotesState notes_state = {0};

/* Nonempty text filling the field, zero-padded past the NUL. */
static int notes_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int notes_valid_importance(float importance) {
    return isfinite(importance) && importance >= 0.0f &&
           importance <= 1.0f;
}

static int notes_count_valid(const NotesState* n) {
    return n->note_count >= 0 && n->note_count <= MAX_NOTES;
}

void notes_init(void* state) {
    NotesState* n = (NotesState*)state;
    /* No seed note and no update time are invented; the
     * first note is the first one actually reported. */
    if (n) memset(n, 0, sizeof(*n));
}

static int notes_append(NotesState* n, const char* content,
                        float importance, time_t timestamp) {
    if (!notes_count_valid(n) || n->note_count >= MAX_NOTES) {
        return -1;
    }
    Note* note = &n->notes[n->note_count];
    memset(note, 0, sizeof(*note));
    safe_strcpy(note->content, content, sizeof(note->content));
    note->timestamp = timestamp;
    note->importance = importance;
    n->note_count++;
    n->current_note_index = n->note_count - 1;
    n->last_update = timestamp;
    return 0;
}

void notes_add(NotesState* n, const char* content, float importance) {
    if (!n || !content || content[0] == '\0' ||
        strlen(content) >= MAX_NOTE_LENGTH ||
        !notes_valid_importance(importance)) {
        return;
    }
    (void)notes_append(n, content, importance, time(NULL));
}

const char* notes_get_latest(NotesState* n) {
    if (!n || !notes_count_valid(n) || n->note_count == 0) {
        return NULL;
    }
    return n->notes[n->note_count - 1].content;
}

void notes_tag(NotesState* n, const char* tag) {
    if (!n || !tag || tag[0] == '\0' || strlen(tag) >= 32 ||
        !notes_count_valid(n) || n->note_count == 0) {
        return;
    }
    Note* note = &n->notes[n->note_count - 1];
    if (note->tag_count < 0 || note->tag_count >= 4) return;
    for (int i = 0; i < note->tag_count; i++) {
        if (strcmp(note->tags[i], tag) == 0) return;
    }
    safe_strcpy(note->tags[note->tag_count], tag,
                sizeof(note->tags[note->tag_count]));
    note->tag_count++;
}

int notes_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) {
        if (msg->size != sizeof(NotesCmdMsg)) return -1;
        NotesCmdMsg cmd; memcpy(&cmd, msg->data, sizeof(cmd));
        if (cmd.magic != NOTES_CMD_MAGIC || msg->is_remote) return -1;
        int result = -1; const char* text = NULL;
        if (cmd.op == NOTES_CMD_ADD) {
            if (notes_padded_field(cmd.text, sizeof(cmd.text)) &&
                notes_valid_importance(cmd.importance)) {
                int before = notes_state.note_count;
                notes_add(&notes_state, cmd.text, cmd.importance);
                result = notes_state.note_count == before + 1 ? 0 : -1;
                if (result == 0) text = cmd.text;
            }
        } else if (cmd.op == NOTES_CMD_TAG) {
            if (notes_padded_field(cmd.text, sizeof(cmd.text)) &&
                strlen(cmd.text) < 32 && notes_state.note_count > 0) {
                Note* note = &notes_state.notes[notes_state.note_count - 1];
                int before = note->tag_count;
                notes_tag(&notes_state, cmd.text);
                result = note->tag_count == before + 1 ? 0 : -1;
                if (result == 0) text = cmd.text;
            }
        } else if (cmd.op == NOTES_CMD_LATEST) {
            text = notes_get_latest(&notes_state);
            result = text ? 0 : -1;
        }
        proto_reply_module("notes", msg, cmd.op, result,
                           notes_state.note_count, 0, text);
        return result;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NotesAppendMsg)) {
        return -1;
    }
    NotesAppendMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!notes_padded_field(payload.content,
                            sizeof(payload.content)) ||
        !notes_valid_importance(payload.importance) ||
        payload.timestamp < 0) {
        return -1;
    }
    return notes_append(&notes_state, payload.content,
                        payload.importance,
                        (time_t)payload.timestamp);
}

void notes_run(void* state) {
    /* Ticking synthesizes no milestone note and moves no
     * update time; notes come from explicit reports. */
    (void)state;
}

void notes_cleanup(void* state) {
    NotesState* n = (NotesState*)state;
    if (n) memset(n, 0, sizeof(*n));
}

NotesState* notes_module_state(void) {
    return &notes_state;
}

Module* notes_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "notes", &notes_state, notes_init, notes_run, notes_cleanup);
    }
    return &m;
}
