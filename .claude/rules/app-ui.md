---
paths:
  - "src/app/**"
  - "src/ui/**"
---

# app and ui

Recipes for actions, settings, dialogs and controllers: skill `add-feature`. Contracts: `docs/design/architecture.md` (Dialog lifetime; Windows, tabs and pages; Asynchronous publication).

## Map

- `app/workspace_application.*`: windows, tabs, tab strip, split panes, window-level keys, owns `ViewPreferenceWriter` and `OperationHub`. Entry points `start`, `open` (InstanceRequest), `show` (FileManager1), `choose` (portal), `prepare` (per frame).
- `app/operation_hub.*`, `job_activity.*`, `drive_removal.*`: the `app-jobs` lib (rules in `file-jobs.md`). `PageJobs` is one page's view of the hub.
- `app/application.cpp` `runApplication`, `cli.cpp` `runCli`, `main_loop`, `library_setup`, `startup_trace`, `palette_watcher` (Noctalia's `colors.toml`, read only). D-Bus side in `platform.md`.
- `app/page/browser_page.*`: one tab. `BrowserPage : PageContext, OperationHub::Owner` only orchestrates controllers held by value; members are constructed in declaration order, so a controller goes after what it takes by reference.
- `app/page/page_context.h`: the interface controllers code against (read its contract comment first). `active_popup.*`: the single popup owner (`ActivePopup::Kind`). `dialog_dropdown.*`: Select dropdowns inside dialogs.
- Controllers (`app/page/*_controller.*`), one per feature: `menu` (all context menus) + `submenu`, `rename` (inline + place rename), `properties`, `transfer` (paste, drops, conflict dialog), `location_bar` (breadcrumbs, search), `drag_drop`, `details_header`, `sidebar` (+ `sidebar_drawer.cpp`), `file_keyboard` (list keys, typeahead), `archive`, `operations` (jobs view), `status_bar`, `create` (new file/folder/document/link), `trash`, `application_chooser` (Open With), `program` (run, scripts), `preview` (pane + quick preview), `settings`, `folder_view`, `folder_icon`, `batch_rename`, `about`, `mount`, `shortcuts` (F1). Smallest templates: `ShortcutsController` (popup), `MountController` (`onFrame`).
- `ui/browser/`: `file_view` (grid/list/column adapter), `places_sidebar`, `sidebar_tree_view`, `file_icon`, `file_tooltip`, `file_error_text`, `drive_glyph`, `action_shortcuts` (shortcut labels/tooltips), `file_view_metrics.h`, `preview_layout.h`.
- `ui/controls/`: `miller_view`, `archive_view`, `operations_view`, `file_preview_view`, `file_metadata_view`, `folder_totals_view`, permission editors (`permission_editor`, `acl_editor`, `bulk_acl_editor`, `recursive_permission_editor`, `permission_results_view`), `glyph_picker`, `icon_picker`, `tooltip_presenter`, `selection_contour`, `group_headers`, `card_style.h`, `side_list_metrics.h`. May include `browser/`, never the reverse.
- `ui/dialogs/`: `dialog_chrome` (shared helpers), `name_dialog` (one field), `link_dialog`, `mount_dialog` (smallest), `archive_dialog`, `batch_rename_dialog`, `settings_dialog`. `ui/palette_file.*`.

## File grid indices

A grid cell index is not a model row (group headers take cells). Never index `model.rows()` with `itemAtScene`, `firstVisibleIndex` or an adapter callback's index, nor pass a row to `scrollToIndex`/`itemRect`: map through `PageContext::fileAdapter()` (or `MillerView::adapterOf`): `entryAt`, `entryFrom`, `indexOf`, `revealIndexOf`, `anchorIndexOf`, `layout().verticalStep`.

## Near the 250-line function limit

Approximate, check before adding: `WorkspaceApplication::prepare` ~234, `MillerView::synchronize` ~224, `AclEditor::rebuild` ~197, `WorkspaceApplication::pointer` ~196, `BulkAclEditor::rebuild` ~190, `TransferController::syncConflict` ~180, `StatusBarController::sync` ~176, `WorkspaceApplication::rebuildStrip` ~174, `BrowserPage::runAction` ~165 (one row per action), `WorkspaceApplication::keyboard` ~159, `BrowserPage::pointer` ~152. Adding to one of these: extract first (skill `split-module`). `browser_page.cpp` (~3.6k lines) and `workspace_application.cpp` (~2.3k) are upstream hot spots: fork code goes into new controllers/files.

## UI conventions

- Layout: builders in `lib/ui/builders.h` (`ui::column`, `ui::row`, `ui::label`, `ui::button`, `ui::scrollView`); sizes from `Style::` in `lib/ui/style.h` (`radiusLg`, `spaceMd`, ...), direction via `Style::rtl()`. Never edit `lib/`.
- Colors: `colorSpecFromRole(ColorRole::X)` only (`lib/ui/palette.h`); no literal alpha on a role (`just role-alpha-check`).
- Text: Title Case for menu items, buttons, dialog titles, settings labels, card titles; `…` when the item opens a dialog. Sentence case for tooltips, hints, status lines and action `rule` reasons. Inline English literals, no translation layer (SCOPE.md: localization not open yet).
- Glyphs: Tabler names as strings (`"trash-x"`); check a new one with `GlyphRegistry::contains`. File/app icons come from the icon theme (`ui/browser/file_icon`, `src/system`).
- Shortcut text in tooltips: `shortcutTooltip(text, action|command)`; menu glyphs respect `applyContextMenuIconPreference`.
- Popups: `PopupDismiss::Explicit` for forms (keeps drafts across focus changes), `OutsideClick` for menus/viewers; teardown only in the `activePopup().bind(kind, onClose)` callback; never size a dialog root yourself.
