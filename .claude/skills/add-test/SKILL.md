---
name: add-test
description: "Use when writing or fixing a test in this Luciole fork: TEST_CHECK/TEST_NEAR, registering it in tests/meson.build with the right module libraries, temp paths for file tests, and running a single test."
---

# Add a test

1. Pick the lowest module that shows the bug (`model`, `fs`, `config`, `browser`, `operations`, ...; `app_jobs_dep` for job lifecycle without windows). `src/app/page/` controllers can't be linked: move the logic you need to test into `browser`/`operations` or test what they call. Tests link module libraries and never list `src/` files.
2. Checks: `TEST_CHECK(expr)` / `TEST_NEAR(a, b, eps)` from `tests/test_check.h`; never `assert` or a per-file helper. Wrap top-level commas: `TEST_CHECK((ids == std::vector<int>{1, 2}))`.
3. Add a row to `test_table` in `tests/meson.build`: `{'name': 'foo-bar', 'deps': [<module>_dep, ...], 'env': gio_env}` builds `tests/foo_bar_test.cpp` (`b_ndebug=false` is automatic). Optional `timeout` (default 30), `wrapper` (Python file for a private bus/HTTP/namespace), `sources`. Code that publishes with `renameat2` flags: also list it in `without_rename_flags`. Details and the tests-by-area map: `.claude/rules/tests.md`. Data: temp files or a fixture header (`archive_*_fixtures.h`, `directory_fixture.h`); `tests/fixtures/` is for the Nix checks only.
4. File-system tests: `gio_env` (local GIO, fatal warnings); create a temp dir (`mkdtemp`) and set `HOME`/`XDG_*` to it; never touch real user files, the real thumbnail cache, Trash or `~/.config/luciole/`. Clean up.
5. Prove it catches the regression: revert the fix, see it fail, restore.
6. Run one: `just test debug <name>`. A name that matches nothing must not count as a pass.
7. Timing-sensitive tests can flake on slow CI runners: if only that one fails on one runner, compare locally against the previous commit (temporary `git worktree`) before changing code; no regression → rerun the failed job.
