---
name: sync-upstream
description: "Use when bringing upstream noctalia-dev/luciole changes into the fork, resolving conflicts with fork features, or preparing a fork feature as a pull request to upstream."
---

# Fork upkeep

Remotes: `origin` = the user's fork, `upstream` = `https://github.com/noctalia-dev/luciole`. Check with `git remote -v`; add `upstream` if missing (local only) and keep its push URL disabled (`git remote set-url --push upstream DISABLED`). Creating the GitHub fork itself needs the user's OK.

## Sync

1. `git fetch upstream`; look at what changed: `git log --oneline main..upstream/main`, and `CONTRIBUTING.md`/`SCOPE.md`/`.clang-tidy`/`justfile` diffs (new rules apply to fork code too).
2. Merge `upstream/main` into fork `main` (no rebase of pushed history, never force-push). Resolve conflicts keeping upstream's structure and re-applying the fork feature through its seam.
3. `lib/` comes from upstream unchanged.
4. Verify (`verify-changes`, full `just build` + `just test` after a sync), update the CLAUDE.md layout/commands if upstream moved things.
5. Check the guidance for drift: every symbol named in `.claude/rules/*.md` and `.claude/skills/add-feature/SKILL.md` must still exist (`rg -n`); fix renamed or moved ones and the near-limit list.
6. Report the sync as ready; commit, push to `origin` and watch CI only when the user says so.

## Offer a feature upstream (only when the user explicitly says to open that PR)

No PR of any kind (upstream or in the fork) without that explicit instruction; preparing a branch is not permission to open it.

1. Check `SCOPE.md`: out-of-scope features stay fork-only; large or invasive changes get agreed on Discord first (tell the user, don't post).
2. Branch from `upstream/main`, cherry-pick only that feature's commits; no `CLAUDE.md`, `.claude/`, or other fork features. One change per PR.
3. Full `just lint`, `just format-check`, `just role-alpha-check`, `just test`; docs updated; Conventional Commit messages; `audit-crash-safety` for anything that writes.
4. PR body follows `.github/PULL_REQUEST_TEMPLATE.md` (enforced upstream by `enforce-pr-template.yml`, which turns a failing ready PR into a draft): Summary, Motivation, exactly one Type of Change box, Testing, every Checklist box checked truthfully.
5. Push the branch to `origin`, open the PR against `noctalia-dev/luciole` with `gh pr create --repo noctalia-dev/luciole`, draft first. Each push to the PR and `gh pr ready` need the user's OK; review fixes go into the fork too.
