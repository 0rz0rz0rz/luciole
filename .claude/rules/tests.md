---
paths:
  - "tests/**"
  - "meson.build"
  - "meson_options.txt"
---

# Tests and the Meson build

Writing a test: skill `add-test`. Running: `just test debug <name>` (several names allowed).

## Build

- One root `meson.build` declares every module; there are no per-directory `meson.build` files under `src/`. A new `.cpp` goes into that module's `files(...)` list there.
- Dependencies to link: `model_dep` (headers only), `event_loop_dep`, `fs_dep`, `config_dep`, `browser_dep`, `operations_dep`, `imaging_dep`, `system_dep`, `thumbnails_dep`, `clipboard_dep`, `platform_dep`, `ui_dep`, `app_jobs_dep` (`operation_hub`, `job_activity`, `drive_removal`), `noctalia_ui_dep` (from `subdir('lib')`). The `app` executable holds `src/app/*`, `src/app/page/*` and `main.cpp`; tests can't link it except through `app_jobs_dep`.
- Generated headers: `luciole_build_info.h`, `luciole_build_revision.h`, `luciole_completions.h`, `luciole_app_icon.h` (from `src/app/*.h.in`), Wayland protocol headers (target `generated-headers`).
- Options (`meson_options.txt`): `tests` (auto = debug without sanitizer; `just test` enables it), `native_optimizations`, `build_revision`, `benchmarks` (`tools/bench`).

## Test table (`tests/meson.build`)

- Row: `{'name': 'foo-bar', 'deps': [..._dep], 'env': gio_env, 'timeout': 60, 'wrapper': files('foo_bar_test.py'), 'sources': [generated header]}`; only `name` and `deps` are required, timeout defaults to 30 s. The name `foo-bar` builds `tests/foo_bar_test.cpp` plus `library_test_setup.cpp`, always with `noctalia_ui_dep` and `b_ndebug=false`.
- `gio_env` = `G_DEBUG=fatal-warnings` + `GIO_USE_VFS=local` (also links `gio` and defines `LUCIOLE_TEST_LOCAL_GIO`); `assets_env` sets `LUCIOLE_ASSETS_DIR`.
- Names in `without_rename_flags` run twice; the second, `<name>-without-rename-flags`, preloads `rename_flags_unsupported.c` (as on NFS/FUSE). Add any suite that publishes with `renameat2` flags.
- Wrappers run `python <wrapper> <exe>` for private environments: `ws_discovery_test.py` (loopback HTTP), `provider_copy_history_test.py` (temp namespace), `icon_theme_test.py` (schemas, artwork), `file_launcher_test.py` (private bus, associations). `headless-cli` (`cli_test.py`) is registered separately with the `app` binary. `system_automount_integration.sh` is VM-only, not registered.
- Helpers: `test_check.h` (`TEST_CHECK`, `TEST_NEAR`), `directory_fixture.h` (`test::editEntries`), `archive_rar_fixtures.h`/`archive_sevenzip_fixtures.h`. `tests/fixtures/settings.toml` is used only by the Nix module checks; C++ tests write temp files.

## Which tests cover what

- config: `settings`, `state-store`, `view-preference-writer`
- fs: `admin-browse`, `ws-discovery`, `drive-unmount`, `directory-session`, `folder-totals`, `link-target`, `atomic-file`, `posix-rename`, `xdg-dirs`, `file-filter`, `folder-icon`
- browser: `tab-workspace`, `job-routing`, `device-mount`, `trash-browse`, `places`, `directory-tree`, `directory-model`, `browser-controller`, `miller-columns`, `selection-details`, `entry-groups`, `grouped-layout`, `folder-views`, `chooser-policy`, `navigation-services`
- operations: `archive-service`, `empty-trash-service`, `restore-service`, `trash-service`, `create-service`, `rename-service`, `batch-rename-service`, `permission-service`, `provider-move-history`, `provider-copy-history`, `provider-transfer`, `transfer-service`, `shared-helpers`, `admin-access`, `system-mounts`
- app-jobs: `operation-activity`, `operation-history`, `drive-removal`
- thumbnails, imaging, system: `thumbnail`, `preview-service`, `preview-metadata`, `icon-theme`, `file-icon`
- clipboard: `clipboard`, `file-payload`; platform: `launch-activation`, `modal-dialog`, `extraction-launcher`, `program-launcher`, `file-launcher`, `file-chooser-portal`
- ui: `drive-glyph`, `places-sidebar`, `file-tooltip`, `palette-file`, `browser-actions`; model/lib: `adaptive-sidebar`, `window-move-gesture`, `input-lifetime`; CLI: `headless-cli`
- Nothing covers `src/app/page/` controllers directly: test the `browser`/`operations` logic they call, and try the UI in a sandboxed run.

## Local baseline

2026-11-29 at 6c7cd32: `just build` 1m05s from scratch; `just test debug` 75/75 ok in 40 s including building the tests (70 table rows, 8 `-without-rename-flags` twins, `headless-cli`) with no desktop session needed. Slowest: `thumbnail` 14 s, `archive-service` 12 s, `ws-discovery` 9 s, `transfer-service` 6 s. `clang-tidy` on one `.cpp` about 7 s. A failure here is a regression, not the environment.
