# CLAUDE.md

Loaded every turn: keep it short. Module maps and invariants live in `.claude/rules/<area>.md` with `paths:` frontmatter (loaded per path): `app-ui`, `browser-config`, `file-jobs` (write-path and external-command tables), `platform`, `tests`. Workflows in `.claude/skills/`.

## Project

The user's fork of [noctalia-dev/luciole](https://github.com/noctalia-dev/luciole) (MIT): a native Wayland file manager in C++23, direct Wayland + OpenGL ES, no Qt/GTK, Meson + `just`. The fork adds the user's own features on top of upstream. Same team and conventions as Noctalia and Umbriel.

Read first, not duplicated here: `CONTRIBUTING.md` (style, naming, module layering, palette roles, tests, commits), `SCOPE.md` (what upstream accepts), `docs/design/` (subsystem contracts), `PACKAGING.md`.

```
src/<module>/   one static lib per dir, all declared in the root meson.build; layering in CONTRIBUTING.md "Module layering"
lib/            copy of noctalia-shell: never edit here (fixes go upstream to noctalia-shell)
tests/          TEST_CHECK/TEST_NEAR (tests/test_check.h); table in tests/meson.build
docs/user/ docs/design/   update with behavior/config/shortcut or contract changes
```

Skills: `add-feature` (action, keybind, setting, dialog, controller, file operation recipes), `verify-changes`, `add-test`, `split-module`, `audit-crash-safety` (writes, recovery state, locks), `sync-upstream` (fork upkeep, upstream PRs), `release`. Use the matching skill first.

## Commands

```sh
just build [debug|release|asan]     # configures build-<m> on first use; compile_commands.json symlink
just test [m] [meson test args]     # e.g. just test debug <test name>
just run [m]                        # LUCIOLE_ASSETS_DIR=lib/assets ./build-<m>/luciole
clang-tidy -p build-debug --warnings-as-errors='*' <touched .cpp>   # while iterating
just format-code                    # clang-format >= 23, never lib/
just format-check                   # format + lint-prose (no em dashes, no trailing spaces, final newline)
just role-alpha-check               # no palette role + literal alpha in src/
just lint [m]                       # full clang-tidy + python + prose (slow)
```

Local tools: all build deps, `just`, `meson`, clang-format 23.1.5, clang-tidy, run-clang-tidy, ninja, gh. Not installed: `lefthook` (AUR only; the user avoids the AUR, so run `just format-check` before commits), `nixfmt`.

## Verify (smallest set)

Only after code edits, only for what changed: build, the affected tests, clang-tidy on touched `.cpp`, `just format-check`, `role-alpha-check` for UI colors. Never the full `just lint` unasked; docs, rules and skills need only `lint-prose`. The user runs an installed `luciole` daily (also as their file picker): to try a build, wrap it in `dbus-run-session` (it owns `dev.noctalia.luciole`, `org.freedesktop.FileManager1` and the portal name on the session bus; on the user's bus it would hand over to their instance) with temp `HOME`/`XDG_CONFIG_HOME`/`XDG_DATA_HOME`/`XDG_STATE_HOME`/`XDG_CACHE_HOME` and a temp folder of test files (recipe: `verify-changes`). Never run file operations (delete, move, trash, rename) on real user files, never touch `~/.config/luciole/`, never kill the user's instance; close what you started. Report skipped checks and untested-live parts plainly.

## Tokens

Grep for symbols and read ranges, not whole files. Skip `lib/` unless the task is there, `assets/`, `docs/user/assets/`, `build-*/`. Delegated searches return file:line conclusions.

## Conventions

- Upstream rules apply to fork code too, so features can be offered upstream: CONTRIBUTING.md style, functions < 250 lines, layering, Title Case UI labels, palette roles, `[[nodiscard]]` rules, comments without history.
- Fork features stay rebase-friendly: new controllers/files behind existing seams (`PageContext`, `browser/action_registry.cpp`, settings), minimal edits to upstream files, never `lib/`. Say when a feature is out of `SCOPE.md` (fork-only, won't be accepted upstream).
- Config/data writes: atomic (`fs/` atomic writes), only changed keys, private files 0600 / dirs 0700, refuse symlinks where it matters. File operations must be undo-safe and never block the UI thread.
- Owned text files (including CLAUDE.md and `.claude/**`): no em dashes, no trailing whitespace, final newline.
- After every code change, update whatever it made stale in `docs/user/`, `docs/design/`, READMEs, skills, rules and this file before reporting done.
- Commits: Conventional Commits (`feat(scope): summary`), summary line only unless the body adds a root cause, constraint or `Fixes #N`. One change per commit/PR. Never force-push.
- Git: commit and push only when the user says so (verified work waits uncommitted; say it's ready). Pushes go to the user's fork (`origin`; check `git remote -v`); after each, watch CI until green (pushes touching only `**.md`/`docs/**` start no run). `upstream`'s push URL is set to `DISABLED`. Never push to `upstream` (noctalia-dev). Never open, update or mark ready a pull request (upstream or within the fork) unless the user explicitly says so for that PR; don't suggest one unprompted beyond one mention. Creating the GitHub fork, builds, version bumps, tags and releases: only on explicit request for that action. Upstream PR branches start from `upstream/main` and never contain `CLAUDE.md` or `.claude/`.
- Ask one concise question only when a choice changes behavior; otherwise decide and state the assumption. Apply `audit-crash-safety`'s rules already when designing anything that writes files or keeps recovery state.
- Related project: Umbriel Settings at `/home/orzorzorz/Applications/Umbriel-Settings` (its `CLAUDE.md`, `.claude/rules`, `.claude/skills` and history). Read it only when the topic matches (Noctalia plugin API, Umbriel config, team review standards); its paths and commands don't apply here.
