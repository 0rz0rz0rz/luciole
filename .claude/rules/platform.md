---
paths:
  - "src/platform/**"
  - "src/clipboard/**"
  - "src/system/**"
  - "src/event_loop/**"
  - "src/app/instance_service.*"
  - "src/app/file_manager_service.*"
  - "src/app/file_chooser_session.*"
  - "src/app/cli.*"
  - "src/main.cpp"
---

# platform, clipboard, system, event loop, D-Bus entry points

Contracts: `docs/design/file-jobs.md` (Opening and execution; Terminal launch policy; External deferred extraction), `docs/design/architecture.md` (FileChooser portal windows).

## Map

- `main.cpp` → `luciole::runCli` (`app/cli.cpp`: flags, `config validate <file>`, D-Bus activation `--file-manager-service`/`--file-chooser-service`, worker subcommands `--thumbnail-worker`/`--preview-metadata-worker`) → `runApplication` (`app/application.cpp`, SIGTERM handling).
- D-Bus (`app/`): `InstanceService` owns `dev.noctalia.luciole` (a second launch `forward()`s to the running one), `file_manager_service` owns `org.freedesktop.FileManager1`, `FileChooserSession` is one portal request in a chooser window (`attach`, then `sync` each frame). Running a build on the user's session bus hands over to their installed instance: use `dbus-run-session` (skill `verify-changes`).
- `platform/`: `file_launcher`, `program_launcher`, `terminal_launcher` + `terminal_command`, `extraction_launcher`, `launch_activation` + `launch_context` (xdg-activation), `desktop_integration` (activation, cursor; writes no files), `file_chooser_portal`, `modal_dialog` (xdg-dialog). Compiles the Wayland protocol sources. Includes `fs`, `lib`.
- `clipboard/`: `file_payload` (file lists for clipboard and drag and drop), `text_clipboard`. Includes `fs`, `lib`.
- `system/`: `freedesktop_key_file` (desktop entries), `icon_resolver`, `icon_theme_poll_source`. Includes `lib` only.
- `event_loop/`: `glib_poll_source.cpp`, header-only `deferred_call_poll_source.h`, `timer_poll_source.h`. Includes `lib/core`.

## Rules

- Every spawned program is a declared dependency in PACKAGING.md; launchers never execute file content by accident (see Opening and execution).
- Launch/portal tests (`launch-activation`, `modal-dialog`, `file-launcher`, `file-chooser-portal`, `program-launcher`, `extraction-launcher`) use private buses and their own Wayland server headers; never the desktop session bus.
