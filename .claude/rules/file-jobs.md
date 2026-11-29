---
paths:
  - "src/fs/**"
  - "src/operations/**"
  - "src/thumbnails/**"
  - "src/imaging/**"
  - "src/app/operation_hub.*"
  - "src/app/job_activity.*"
  - "src/app/drive_removal.*"
---

# fs, operations, thumbnails, imaging

Recipe for a new file operation: skill `add-feature`. Anything that writes: skill `audit-crash-safety` (uses the tables below). Contracts: `docs/design/file-jobs.md`, `docs/design/configuration.md` (Atomic writes; State and caches), `docs/design/rendering-images.md` (Thumbnail and preview pipeline).

## Map

- `fs/`: listing and watching (`directory_session`, `native_listing`, `directory_entries`, `directory_watch`, `file_query`, `file_metadata`, `file_filter`, `name_matching`); drives and mounts (`drive_monitor`, `system_mounts`, `system_mount_monitor`, `systemd_mounts`, `location_mount`, `mount_interaction`); network (`ws_discovery*`, `network_listing`); types (`location`, `transfer_location`, `transfer_types`, `filename`, `link_target`, `xdg_dirs`); safe I/O (`atomic_file`, `posix_fd` with `renameNoReplace`/`renameExchange`, `file_error`, `entry_access`); jobs (`background_job`, `cancel_token`); walks (`folder_totals*`, `recursive_search`); Trash (`trash_info`, `trash_availability`); icons (`custom_icons`, `folder_icon`, `file_icon_source`). GIO only here, others via `fs/gio_interop.h` in `.cpp`.
- `operations/`: native copy/move (`transfer_service`, `transfer_staging`, `transfer_copy`, `transfer_pacing`, `transfer_writeback`, `transfer_estimate`, `move_sequence`); GIO/remote (`provider_transfer`, `provider_item`, `provider_copy_proof`, `provider_*_receipt`); undo (`operation_history`, `history_revisions`, `history_mount`, `copy_receipt`, `move_receipt`, `copied_move_receipt`, `copy_history_tree`, `rename_receipt`, `create_receipt`); create/rename (`create_service`, `creation_stage`, `template_catalog`, `rename_service`, `batch_rename_service`); Trash (`trash_service`, `trash_item`, `restore_service`, `empty_trash_service`); permissions (`permission_*`, `posix_acl`); archives (`archive_*`); `conflict_gate.h`.
- `thumbnails/`: `thumbnail_service` (scheduler), `thumbnail_store` (XDG cache), `thumbnail_provider` + `provider_process` (helper programs), `thumbnail_worker`/`metadata_worker` (run in a child: `luciole --thumbnail-worker`/`--preview-metadata-worker`, dispatched in `app/cli.cpp`), `thumbnail_codec`, `preview_*`, `metadata_*`, `file_icon_cache`. `imaging/`: decoders only, writes nothing.

## Jobs and threads

- Off the UI thread: `runJob(work, done)` (`fs/background_job.h`, GTask pool, `done` on the caller's main context; exceptions become `FileError`). A fresh `CancelToken` per launch. Never block Render; `updateTextFileAtomic` needs a worker.
- Long jobs publish atomics and wake the UI with a `g_idle_source_new` → `changed` callback. Conflicts: `ConflictGate<Conflict, Choice>`: the worker `ask()`s and blocks; the main thread `resolve()`s or `wake()`s after cancel.
- Service shape (template `RenameService`): `Status` + `Snapshot`, `prepare`/action/`replay`/`cancel`/`busy`/`snapshot`/`takeReceipt`/`setChangedCallback`, state in a `shared_ptr<State>`, receipt captured on the worker.
- `OperationHub`: the first mutating status bumps the history generation and drops stored receipts; `recordHistory` takes receipts of finished Rename/BatchRename/Create/Transfer jobs; `replayHistory` for undo/redo. `JobScope::Follow` jobs move to the next page when a tab closes, `Page` jobs are cancelled. `shutdown(5s)` waits for cleanup. Receipts are released on workers.
- Untrusted decoding (thumbnails, metadata, 7z) runs in child processes via `runProviderProcess`/`archive_provider_process` with CPU, memory, size and time limits.

## Write paths

| Durable state | Writer | Mechanism | After a crash |
| --- | --- | --- | --- |
| `$XDG_CONFIG_HOME/luciole/settings.toml` | `ConfigService::saveOverrides` via `ViewPreferenceWriter` | `updateTextFileAtomic`: `.<name>.lock` flock, `O_EXCL\|O_NOFOLLOW` 0600 temp, fsync, rename, dir fsync, dirs 0700 | old or new file |
| `$XDG_STATE_HOME/luciole/state.toml` (places, session, picker folder) | `StateStore::save` (places, file chooser session, workspace) | atomic | old or new; SIGTERM saves windows, SIGKILL loses the last session |
| `$XDG_STATE_HOME/luciole/folder_views.toml` | `FolderViewStore::save` via `folder_views` worker | atomic, 4096 rows / 240 KiB | unreadable file replaced on next change |
| `$XDG_CONFIG_HOME/gtk-3.0/bookmarks` | `SharedBookmarks::save` via `places` | atomic, refuses read-only/linked files | committed before `state.toml`, no cross-file transaction |
| `colors.toml` | Noctalia, not Luciole | read by `palette_watcher` | none |
| `$XDG_CACHE_HOME/thumbnails/*/<md5>.png` | `thumbnail_store` `writeBatch` | `mkstemp(".luciole-XXXXXX")` + rename, no fsync, dirs 0700 | regenerable; orphan `.luciole-*` temps are never pruned (known gap) |
| `$TMPDIR/luciole-thumbnail-*`, `luciole-archive-*` | thumbnail worker, archive reader/writer | RAII / mkdtemp | left in `/tmp` |
| Trash `files/` + `info/` | `trash_service` (`g_file_trash`), `restore_service` (`g_file_move`), `empty_trash_service` (`g_file_delete`) | GIO / gvfsd-trash | GIO's ordering |
| `<dest>/.luciole-transfer-<uuid>/` (0700), provider `.luciole-transfer-*`/`.luciole-previous-*` | `transfer_staging` `Stage`, `provider_transfer` | copy, verify, sync, rename into place | staging left behind, nothing removes it (documented) |
| `.luciole-exchange-<uuid>` | `posix_fd` exchange fallback | three renames, compensated on error | aside name may remain |
| `<parent>/.luciole-create-<uuid>` | `creation_stage`, `provider_item` | owner-only, non-overwriting publish | kept (user data, PACKAGING.md) |
| `.luciole-rename-<uuid>` | `batch_rename_service` | staged + compensated | residue |
| remote `.luciole-history-<uuid>` | `provider_copy_receipt` | `G_FILE_CREATE_PRIVATE` | residue, retained user data |
| Undo/redo history | `OperationHub::recordHistory` | memory only, no journal | lost on exit or crash |
| Folder custom icon | `folder_icon` (`g_file_set_attribute`, NOFOLLOW) | gvfsd-metadata | GVfs |
| Permissions/ACLs in place | `permission_jobs` (`fchownat`, chmod), `posix_acl` | not atomic across a tree, no undo | partially applied |
| Installed `.desktop`, `luciole.portal`, D-Bus `.service`, completions, icon | `meson install` only | build time | none at runtime |

## External commands (must be listed in PACKAGING.md)

`7zz`/`7z`/`7za` or `LUCIOLE_7Z` (`archive_sevenzip`), `ffmpeg`/`ffprobe` and `ffmpegthumbnailer` and `pdftoppm`/`pdfinfo` (`thumbnail_provider`, `metadata_probe`), `/proc/self/exe` workers, `pkexec --disable-internal-agent umount` (`drive_monitor`): listed. `mount` (`location_mount`, from PATH) and `umount` (`drive_monitor`, trusted root-owned paths): **not listed** (util-linux), known gap. A new command: add it to PACKAGING.md in the same change.
