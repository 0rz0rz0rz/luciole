---
name: verify-changes
description: "Use after editing C++, Meson, tests, docs or scripts in this Luciole fork to cheaply confirm nothing broke: build, the affected meson tests, clang-tidy on touched files, format and prose checks, and an optional sandboxed run, without touching the user's running Luciole, config or files."
---

# Verify changes cheaply

1. See what changed: `git status --short`, `git diff --stat`.
2. Pick the smallest set:

| Changed | Run |
| --- | --- |
| `src/**/*.cpp`/`.h` | `just build`; `clang-tidy -p build-debug --warnings-as-errors='*' <touched .cpp>` (headers via a `.cpp` that includes them) |
| a module with tests | `just test debug <names>` (which tests cover which module: `.claude/rules/tests.md`); the twin `<name>-without-rename-flags` must be named too |
| `src/app/cli.cpp`, install files | `just test debug headless-cli` |
| UI colors | `just role-alpha-check` |
| any C++ | `just format-check` (or `just format-code` to fix; clang-format >= 23, never `lib/`) |
| Markdown, `.claude/**`, text | `just lint-prose` only |
| `meson.build`, new files/tests | full `just build` + `just test` |
| Python tools / test wrappers | `just lint-python` |
| `.github/workflows/scripts/` | `just test-workflows` (not run in CI) |

3. Rerun only what fails. Full `just lint` (all of `src/`, slow) only when asked or before an upstream PR; CI's build job runs it on every push, so tidy every touched `.cpp` locally. Pushes that change only `**.md` or `docs/**` start no CI run: nothing to watch.
4. Docs: anything the change made stale (feature → page map in skill `add-feature`).
5. Visual change: run a sandboxed build (below) and take a screenshot only of that window, or use `tools/screenshots.sh` (nested compositor) when its tools exist.
6. Sandboxed run: the user's installed `luciole` is running (their daily file manager and file picker). The app is single-instance over the session bus (`src/app/instance_service.cpp`: `dev.noctalia.luciole`; also `org.freedesktop.FileManager1` and the portal name), so on the user's bus a build would hand its window to their instance or take over their names. Always use a private bus (as `tools/screenshots.sh` does), keeping `WAYLAND_DISPLAY`/`XDG_RUNTIME_DIR` so the window appears:
   ```sh
   T=$(mktemp -d -p <scratchpad>); mkdir -p "$T"/{home,config,data,state,cache,files}
   dbus-run-session -- env HOME="$T/home" XDG_CONFIG_HOME="$T/config" XDG_DATA_HOME="$T/data" \
     XDG_STATE_HOME="$T/state" XDG_CACHE_HOME="$T/cache" LUCIOLE_ASSETS_DIR="$PWD/lib/assets" \
     ./build-debug/luciole "$T/files"
   ```
   Run it in the background and stop it by its own PID afterwards. Never touch real files or `~/.config/luciole/`, never kill the user's instance, close what you started.
7. Report skipped checks (missing `just`/`meson`: say so, don't install unasked) and what was not tried live.
