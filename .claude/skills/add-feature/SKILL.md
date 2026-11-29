---
name: add-feature
description: "Use when adding or changing a user action, keyboard shortcut, context menu or toolbar entry, setting, dialog, page controller or file operation in this Luciole fork: the exact places to touch in order, the enum-order tables, the docs page to update and the test to add."
---

# Add a feature

Find each symbol with `rg -n '<symbol>' src/`; the tables are in enum order and `static_assert`s fail the build when a row is missing or out of place. Module maps and invariants: `.claude/rules/*.md`.

## 0. Before writing

- Scope: name the `SCOPE.md` line it falls under. Out of scope → fork-only; tell the user once.
- Fork code goes into new files/controllers behind seams (`PageContext`, action registry, settings); keep edits to upstream files to table rows and one-line hooks.
- Anything that writes files or runs a file job: design with `audit-crash-safety` first.
- Check the target function's size (`.claude/rules/app-ui.md`, near-limit list); extract first if it would cross 250 lines.

## Action (menu, toolbar, shortcut entry)

1. `BrowserAction` enumerator (`browser/action_registry.h`, before `KeyboardShortcuts`) and a `kActions` row in `action_registry.cpp`: `.label` (Title Case, `…` if it opens a dialog), `.glyph` (Tabler name), `.keybind = K::X`, `.scope` (Global, Location, Targets, Selection), `.destructive`, `.rule` (helpers like `require`, `single`, `writable`; reasons in sentence case).
2. `chooserAction` case: is it allowed in the file picker?
3. New page state for the rule: field in `ActionContext`, filled in `BrowserPage::actionContext`.
4. Handler row in `kHandlers` inside `BrowserPage::runAction`, calling a controller method.
5. Keys are not dispatched automatically: add it to a `dispatchShortcut` list in `BrowserPage::shortcutKey` or `windowKey`, or to `FileKeyboardController::commandKey` for list keys.
6. Menus in `menu_controller.cpp`: `folderMenuEntries`, `itemMenuEntries` or the app menu in `openMenu`, via `actionEntry`. Toolbar: `BrowserPage::buildToolbar`, `ToolbarItem` (`model/toolbar_layout.h`), state sync in `syncBrowser`.
7. Automatic: F1 shortcuts dialog and Settings → Keybinds list it.
8. Test: `tests/browser_actions_test.cpp`.

## Keybind

1. `KeybindCommand` enumerator inside its scope's block (`config/keybinds.h`), bump `kKeybindCommandCount`.
2. `kKeybindSpecs` row `{command, scope, "toml_key", "Label", {default chords}}` and bump that scope's count next to the table.
3. A bare printable default key: also `keybindModifierPolicy` (`settings_dialog.cpp`).
4. Dispatch via `ActionDefinition.keybind` (action above) or `keybindMatches(KeybindCommand::X, ...)`.
5. Docs: row `| Label | `Ctrl+X` | `toml_key` |` in the scope table of `docs/user/keybinds.md`. Test: keybind cases in `tests/settings_test.cpp`.

## Setting

1. `BrowserSettings` field (initializer = default), `BrowserPreferenceId` before `Count`, `BrowserPreference` key; a new value type also needs the `OverrideEdit` variant and `preferenceValue` instantiations.
2. `describe(P::X, "toml_key", field-lambda, rule)` row in `kPreferences` (`config/settings.cpp`); enums need a `Named` table, numbers a `Rule`/`between<>` bound.
3. Settings UI: `addBool`/`addChoice`/`addNumber`/`addFraction` on the right page builder in `SettingsDialog` (General, Appearance, Views, List Columns, File Picker), grouped with `card("Title")`; search indexing is automatic.
4. Read it as `settings().x`; if a page caches it, re-apply in `BrowserPage::applySettings`; app-wide values in the `WorkspaceApplication` config callback.
5. Docs: `docs/user/configuration.md` (example block and `[browser]` table), `docs/user/settings.md`; a `docs/design/configuration.md` section only for a non-obvious rule. Test: a `testX()` in `tests/settings_test.cpp` modeled on `testShowFolderInTitle` (base file, override round-trip, inheritance, invalid value), called from `main()`.

## Page controller

- Template: `ShortcutsController` (popup, `open()` + `key()`) or `MountController` (`onFrame()`, called from a slot in `BrowserPage::prepareFrame`). Constructor takes `PageContext&` (plus services by reference); a member by value in `BrowserPage` declared after its dependencies; job-driven ones react in `BrowserPage::jobChanged`.
- New file in `src/app/page/`, listed in the `app` executable sources in the root `meson.build`.

## Dialog

1. Build it with `dialog_chrome.h` (`applyDialogStyle`, `dialogHeader`, `focusFirstDialogControl`) and `card()`; a single text field: reuse `NameDialog`. Smallest custom example: `MountDialog`.
2. Open: `showDialog(root, DialogWidth::X, PopupDismiss::Explicit)` (forms; `OutsideClick` for viewers), then `activePopup().bind(ActivePopup::Kind::X, onClose)` (add the `Kind`; `onClose` clears widget pointers and is the only teardown), then `popupDispatcher().setFocus(...)`. Example: `BrowserPage::openPatternSelection`. Never size the root.

## File operation

1. `src/operations/foo_service.{h,cpp}` on the `RenameService` shape (`.claude/rules/file-jobs.md`), added to `operations_lib` in the root `meson.build`; mutate with `renameNoReplace`-style non-overwriting calls, capture the receipt on the worker.
2. `OperationJob::Service` variant and `JobKind`, same order (`app/operation_hub.h`); `mutating`, `cancellable`, `running`; reversible → `recordHistory` and `replayHistory`.
3. `job_activity.cpp` case; `BrowserPage::jobChanged` case; a controller that calls `jobs().create<FooService>(JobScope::Page)`.
4. Test registered in `tests/meson.build`, also in `without_rename_flags` if it renames; kill-point tests from `audit-crash-safety`; new external command → PACKAGING.md.

## Docs to update (`docs/user/`)

archives (create, browse, extract) · configuration (`config.toml`/`settings.toml` keys) · file-operations (copy, move, admin access, drag and drop, conflicts) · file-picker (portal) · getting-started (tour, essential shortcuts) · keybinds · navigation (location bar, search/filter, history, terminal, keyboard navigation) · network (SFTP, SMB/NFS) · opening-files (open, run, terminal choice) · preview-and-properties (preview, Properties, folder counts) · scripts · settings (dialog, reset, validate) · sidebar (places, pins, drives) · tabs-and-windows (tabs, split, single window, restore) · trash · troubleshooting · undo-redo · views (views, zoom, columns, sort, selection).

`docs/design/`: architecture (dialogs, module boundaries, network, mounts, windows/tabs/pages, async publication, browsing), file-jobs (job ownership, activity, transfers/conflicts, trash, deletion, extraction, history, opening, terminal, admin), configuration (reload, settings layout, atomic writes, state and caches, keybinds), rendering-images (UI phases, icon themes, thumbnails, previews, file type detection). Screenshots in `docs/user/assets/` come from `just screenshots`; don't edit by hand.

## Finish

`verify-changes`; then report what was tried live and what wasn't.
