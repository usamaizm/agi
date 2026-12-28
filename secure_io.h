#ifndef SECURE_IO_H
#define SECURE_IO_H

/*
 * secure_io.h — small security primitives for persistence paths
 * (lane BF, docs/SECURITY_HARDENING.md).
 *
 * Header-only, like checked_alloc.h and memory_safety.h, so
 * adopting it needs no manifest or registry changes. Three
 * primitives, each fail-closed:
 *
 *   agi_ct_equal        constant-time equality for fixed-length
 *                       digests/tokens (no early exit on the
 *                       first differing byte).
 *   agi_secure_wipe     overwrite memory through a volatile
 *                       pointer so the compiler may not elide
 *                       the wipe of a dead buffer.
 *   agi_open_private_temp
 *                       create the temp file used by atomic
 *                       save-then-rename writers exclusively
 *                       (O_CREAT|O_EXCL, O_NOFOLLOW where the
 *                       platform offers it) with owner-only
 *                       permissions (0600 on POSIX), instead of
 *                       fopen(path.tmp, "wb") which follows a
 *                       pre-planted symlink and creates the
 *                       file with umask-default permissions.
 *
 * Honest limits: constant-time here means no data-dependent
 * branch or early exit in this function; it is not a claim
 * about cache, speculative-execution, or compiler-introduced
 * timing. The temp-file helper protects the predictable
 * "<path>.tmp" name against symlink planting and loose
 * permissions; it does not authenticate the destination path,
 * the directory, or the file contents.
 */

#include <errno.h>
#include <stddef.h>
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

/* Returns 1 when the len bytes at a and b are identical, 0
 * otherwise. NULL with len > 0 fails closed (0). len == 0 is
 * vacuously equal. The loop always examines every byte. */
static inline int agi_ct_equal(const void* a, const void* b,
                               size_t len) {
    if (len == 0) return 1;
    if (!a || !b) return 0;
    const unsigned char* pa = (const unsigned char*)a;
    const unsigned char* pb = (const unsigned char*)b;
    unsigned char diff = 0;
    for (size_t i = 0; i < len; i++) {
        diff = (unsigned char)(diff | (unsigned char)(pa[i] ^ pb[i]));
    }
    return diff == 0;
}

/* Overwrite len bytes at ptr with zeroes. NULL is a no-op. */
static inline void agi_secure_wipe(void* ptr, size_t len) {
    if (!ptr || len == 0) return;
    volatile unsigned char* p = (volatile unsigned char*)ptr;
    for (size_t i = 0; i < len; i++) p[i] = 0;
}

/*
 * Create tmp_path as a new, owner-only binary file for writing
 * and return it as a stream, or NULL on any failure.
 *
 * If a stale temp file (or a planted symlink) already occupies
 * the name, it is unlinked and creation is retried exactly
 * once. The retry is still exclusive: if another actor wins
 * the race and recreates the name (symlink or otherwise),
 * O_EXCL makes creation fail instead of following it, so the
 * writer fails closed rather than writing through a link.
 * This preserves the previous behaviour that a leftover .tmp
 * from a crashed save does not block the next save forever,
 * without inheriting fopen's symlink following.
 */
static inline FILE* agi_open_private_temp(const char* tmp_path) {
    if (!tmp_path || !tmp_path[0]) return NULL;
    for (int attempt = 0; attempt < 2; attempt++) {
        int fd;
#ifdef _WIN32
        fd = _open(tmp_path,
                   _O_CREAT | _O_EXCL | _O_WRONLY | _O_BINARY,
                   _S_IREAD | _S_IWRITE);
        if (fd >= 0 && _chmod(tmp_path, _S_IREAD | _S_IWRITE) != 0) {
            _close(fd);
            remove(tmp_path);
            return NULL;
        }
#else
        int flags = O_CREAT | O_EXCL | O_WRONLY;
#ifdef O_NOFOLLOW
        flags |= O_NOFOLLOW;
#endif
#ifdef O_CLOEXEC
        flags |= O_CLOEXEC;
#endif
        fd = open(tmp_path, flags, 0600);
        if (fd >= 0 && fchmod(fd, 0600) != 0) {
            close(fd);
            remove(tmp_path);
            return NULL;
        }
#endif
        if (fd < 0) {
            if (errno == EEXIST && attempt == 0) {
                if (remove(tmp_path) != 0) return NULL;
                continue;
            }
            return NULL;
        }
#ifdef _WIN32
        FILE* f = _fdopen(fd, "wb");
#else
        FILE* f = fdopen(fd, "wb");
#endif
        if (!f) {
#ifdef _WIN32
            _close(fd);
#else
            close(fd);
#endif
            remove(tmp_path);
            return NULL;
        }
        return f;
    }
    return NULL;
}

#endif
