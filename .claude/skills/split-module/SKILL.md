---
name: split-module
description: "Use when a function in src/ nears clang-tidy's 250-line limit, an orchestrator (BrowserPage, WorkspaceApplication) keeps growing, or code moves between src/ modules: extract a controller or file without breaking module layering, includes or the meson build."
---

# Split or move code

1. Upstream rule: functions in `src/` stay under 250 lines (`readability-function-size`; current near-limit list in `.claude/rules/app-ui.md`); a new feature gets its own controller behind `PageContext` (`app/page/page_context.h`), not more code in `BrowserPage`. Actions: declared in `browser/action_registry.cpp`, handler row in `BrowserPage::runAction`.
2. Check the layering in CONTRIBUTING.md "Module layering" before moving anything: a module includes only the modules listed for it; GIO types stay behind `fs/` (`fs/gio_interop.h` in `.cpp` files only). Meson can't reject a forbidden `src/` include, so grep the moved code's `#include`s yourself.
3. Move whole functions/classes verbatim with a small throwaway script in the scratchpad (cut by line ranges), then delete it. Headers: `#pragma once`, beside the source, snake_case file names, includes relative to `src/`/`lib/`.
4. Add the new `.cpp` to that module's `files(...)` list in the **root** `meson.build` (there are no per-directory `meson.build` files; `src/app/**` goes in the `app` executable sources); tests link the module dependency (`.claude/rules/tests.md`), not the file.
5. Verify with `verify-changes` (build, clang-tidy on touched `.cpp`, tests of the module, `format-check`), and update `docs/design/` if a contract or owner changed.
6. In this fork, prefer new files over large edits to upstream files: fewer conflicts on `sync-upstream`.
