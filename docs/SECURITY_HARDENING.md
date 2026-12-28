# Security hardening

Status: **implemented slice** (lane BF). This page owns the
persistence-path hardening described below; it is not a general
security audit and makes no claim beyond the listed changes and
their tests (`tests/test_secure_io.c`).

## What was wrong

The atomic save-then-rename writers (`learning_save`,
`cognition_save`, `plan_persistence_save`) created their
predictable `<path>.tmp` file with `fopen(tmp, "wb")`. That
follows a pre-planted symlink at the temp name, so a save could
be redirected to overwrite another file, and it creates the
file with umask-default permissions, so snapshot contents were
as readable as the umask allowed. The durable journal already
avoided both (`O_NOFOLLOW`, mode `0600`); the snapshot writers
did not.

`learning_load` and `learning_snapshot_verify_digest` also trusted
the header-declared payload length
(a full `u32`) as a `malloc` size before any bound check, so a
corrupt or hostile file could force a multi-gigabyte allocation
attempt, and it ignored trailing bytes after the declared
payload, unlike the plan and cognition loaders which reject
them. The SHA-256 snapshot digest was compared with `memcmp`,
which exits at the first differing byte.

## What changed

`secure_io.h` (header-only, like `checked_alloc.h`) provides:

- `agi_open_private_temp` — creates the temp file exclusively
  (`O_CREAT|O_EXCL`, plus `O_NOFOLLOW`/`O_CLOEXEC` where
  available) with owner-only permissions (`0600` on POSIX,
  `_S_IREAD|_S_IWRITE` on Windows). A stale temp left by a
  crashed save is unlinked and creation retried exactly once;
  the retry is still exclusive, so an actor racing to recreate
  the name causes a fail-closed error, never a write through a
  symlink. All three snapshot writers now use it, so saved
  snapshots are owner-only on POSIX regardless of umask.
- `agi_ct_equal` — constant-time equality (no early exit, no
  data-dependent branch) for fixed-length digests; now used for
  both learning snapshot digest comparisons (load and
  `learning_snapshot_verify_digest`).
- `agi_secure_wipe` — volatile overwrite that the compiler may
  not elide, for buffers that held sensitive bytes.

`learning_load` and `learning_snapshot_verify_digest` now reject
a declared payload over 1 MiB
before allocating (current writers emit under 10 KiB; the bound
leaves room for future sections, which unknown-tag skipping
already anticipates) and rejects trailing bytes after the
declared payload (the verifier already rejected trailing bytes).
Both rejections leave live state untouched,
matching the loader's existing candidate-then-commit rule.
`cognition_save` also lost its `sprintf` in favour of bounded
`memcpy` construction of the temp name.

## Honest limits

- Constant-time means no early exit in `agi_ct_equal`; it is
  not a claim about cache or speculative-execution timing.
- The digest is integrity, not authentication (no key); a
  deliberate rewrite can recompute it. This slice does not
  change that.
- Private temp files protect the temp name and permissions.
  They do not authenticate the destination path or directory,
  and a writer with a hostile destination path is still the
  caller's responsibility.
- Other `fopen` writers (knowledge graph, semantic web, config,
  backup, and similar) were not converted in this slice; they
  remain follow-up work, as does any claim about network-facing
  security, which stays governed by
  [Post-quantum security](POST_QUANTUM_SECURITY.md).
