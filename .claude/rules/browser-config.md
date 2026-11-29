---
paths:
  - "src/browser/**"
  - "src/config/**"
  - "src/model/**"
---

# browser, config and model

Recipes for settings, keybinds and actions: skill `add-feature`. Contracts: `docs/design/configuration.md`, `docs/design/architecture.md` (Browsing behavior).

## Map

- `model/`: header-only enums and option structs (`directory_options.h`, `thumbnail_options.h`, `toolbar_layout.h` with `ToolbarItem`, `details_columns.h`, `adaptive_sidebar.h`, `job_activity.h`). Includes nothing from `src/` or `lib/`.
- `config/settings.*`: `BrowserSettings` (field initializers are the defaults), `BrowserPreferenceId`, `BrowserPreference` keys, `OverrideEdit`, `ConfigService` (load, overrides, `saveOverrides`). `toml_decoder.*` (issues tied to a line, `kSchemaVersion`), `diagnostic.h` (`ConfigIssue`), `keybinds.*` (`KeybindCommand`, `kKeybindSpecs`, `parseChordSpec`), `view_preference_writer.*` (worker, file watch, coalesced saves, reload), `state_store.*` (`state.toml`), `folder_view_store.*` (`folder_views.toml`), `shared_bookmarks.*` (GTK bookmarks).
- `browser/`: `action_registry.*` (`BrowserAction`, `kActions`, `ActionContext`, rule helpers, `chooserAction`), `browser_controller`, `directory_model`, `directory_tree`, `miller_columns`, `places` (+ `browser_mount.cpp`), `tab_workspace`, `job_routing`, `chooser_policy`, `selection_details`, `selection_tools`, `entry_details`, `entry_groups` (Group By keys), `grouped_layout` (view cell to model row), `folder_views`, `location_presentation`, `path_completion`.
- Layering: `config` includes `model`, `fs`; `browser` includes `model`, `fs`, `config`, `lib/core`, never render/ui/wayland or `src/ui`. No GIO types in public headers (use `Location`, `FileType`, `CancelToken`, `fs/file_query.h`).

## Invariants

- Tables in enum order, enforced by `static_assert`: `kActions` (`BrowserAction`, `KeyboardShortcuts` stays last), `kPreferences` (`BrowserPreferenceId`, before `Count`), `kKeybindSpecs` (`KeybindCommand`). New keybind: bump `kKeybindCommandCount` and the per-scope count (Controls, FileBrowser, TabsAndWindows) beside `kKeybindSpecs`. Keybind conflicts are checked only within one scope.
- Config files: `config.toml` is the user's (read only to Luciole), `settings.toml` holds GUI overrides; unknown keys warn at runtime and fail `luciole config validate <file>`; bad values for known keys are errors. No aliases, migrations or silent fallbacks for renamed keys (SCOPE.md).
- Writes only through `updateTextFileAtomic` (`fs/atomic_file.h`) on a worker: settings via `ViewPreferenceWriter::submit` → `ConfigService::saveOverrides` (only changed keys; the dialog drops values equal to the inherited one); places/bookmarks and folder views run on serial worker queues. Bookmarks commit before `state.toml`, without a cross-file transaction.
- Reload: `ViewPreferenceWriter` watches and reloads; app-wide values applied in the `WorkspaceApplication` config callback, per-page via `SettingsController::onFrame` → `BrowserPage::applySettings` (re-apply there when a page caches a value).
- Tests: `settings`, `state-store`, `view-preference-writer`, `browser-actions`, plus the browser tests listed in `tests.md`.
