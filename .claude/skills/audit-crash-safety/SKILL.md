---
name: audit-crash-safety
description: "Use when designing or changing code that writes config, state, bookmarks or user files, runs file operations (copy, move, trash, rename, extract, undo), keeps recovery state, takes locks, or installs files outside the build tree, and before pushing such changes or offering them upstream: a kill-point audit (SIGTERM, SIGKILL, window close, disk full, concurrent writer) of every write path, with tests for each gap."
---

# Kill-point audit

Reading each path and checking what each step does is not enough: on Umbriel Settings that let three review rounds of blocking findings from the Noctalia team through (history: `/home/orzorzorz/Applications/Umbriel-Settings`, memory `community-review-standards`). Walk the **timeline**: stop the process between every pair of steps and ask what is on disk and who recovers it. For a file manager the user's own files are the durable state, so this applies to every file job.

## 1. List the write paths and their owners

The current table (durable state | writer | mechanism | after a crash) and the external-command list are in `.claude/rules/file-jobs.md`; start from it and update it in the same change when a path is added or changes. Facts to keep in mind: config/state writes go through `updateTextFileAtomic` (lock, 0600 temp, fsync, rename); undo/redo history is in memory only (lost on exit, no journal); transfer, create, rename, exchange and history staging leave `.luciole-transfer-*`, `.luciole-create-*`, `.luciole-rename-*`, `.luciole-exchange-*`, `.luciole-history-*` residue after a crash; `colors.toml` belongs to Noctalia.

## 2. Number the steps of each path and test every gap

E.g. move across filesystems: plan → conflict choice → copy to temp → fsync → rename into place → record undo → delete source. Between each pair:

| Interruption | What runs | Ask |
| --- | --- | --- |
| SIGTERM (logout) | signal handler / normal shutdown | Does shutdown delete or undo recovery state although the protected write may already have happened? |
| SIGKILL, power loss, crash | nothing | Is the source still intact until the destination is complete and synced? Is recovery state on disk before the risky write? Atomic replace (temp + fsync + rename)? |
| Window/tab closed mid-job | `OperationHub` hands the job on | Does any safety step depend on that tab's callback? |
| `ENOSPC`, `EACCES`, `EXDEV`, vanished file at each write | error path | Nothing half-written left as if complete, no data loss, nothing that blocks a retry? |
| Second writer (other window, other app, live reload) | locks/revision checks | Is the file re-read or revision-checked before replace? Does live reload see a half-written config? |
| User action in between (undo, empty Trash, rename) | another job | Can it destroy something a pending job or undo still needs? |
| Remote/GVfs location drops | cancel/timeout | Does it block the UI thread? Does the job end in a reportable state? |

Rules:
- Never delete or overwrite a source before its replacement is complete and synced.
- Persist recovery metadata (undo record, expected revision, temp path) **before** the write it protects.
- Error/interrupt handlers decide from **disk state** (existence, size, hash), never from "an exception happened".
- Remove a claim/token only **after** the write it guards.
- Private copies 0600 when first written *and* when replaced; dirs 0700; no wider-permission window from copy-then-chmod.
- Untrusted input (archives, remote listings, downloads): reject path traversal and symlink escapes, never execute content.
- Every external command run is listed in `PACKAGING.md`.
- Nothing blocks the UI thread (SCOPE.md: declined whatever it adds).
- A doc or PR sentence about safety is a claim: each must match a tested kill point.

## 3. Test each gap with the real mechanism

Temp dirs only, `gio_env`, and add the suite to `without_rename_flags` when it publishes with `renameat2` flags. Real signal after a step (fork a child that runs the step and `raise(SIGKILL)`/`SIGTERM` at a hook), injected `ENOSPC`/`EACCES` at the write seam, a concurrent writer thread/process. Each test must fail before the fix (`add-test`).

## 4. Report

A short table, path × kill point → outcome (safe / fixed / accepted + why), before asking to commit or push. Fix gaps first.
