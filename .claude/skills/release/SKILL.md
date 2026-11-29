---
name: release
description: "Use when the user asks to build or publish a release of the fork: version naming, the VERSION file, building and testing the release binary or package, tagging and the GitHub release on the fork."
---

# Build and release the fork

**Only when the user has explicitly asked for this release.** Otherwise prepare nothing beyond a draft of the notes.

- Version: upstream keeps `VERSION` (`0.1.0`). The fork's scheme isn't decided yet: on the first release ask once (e.g. `<upstream>-fork.N`), then record the answer here. Versions change only for a release, never for ordinary commits or pushes.
- Build `just build release` (LTO), run `just test release`, then try the binary sandboxed as in `verify-changes` (temp `HOME`/`XDG_*`, test folder, not handing over to the user's running instance); `--version` must print the new version.
- Never `just install` over the user's system-wide luciole unless asked; it would replace their daily file manager and file picker.
- Then, once the user says to commit and push: commit the bump, push to `origin`, `git tag v<version> -m "v<version>" && git push origin v<version>`, `gh release create v<version> --repo <fork> --title "v<version>" --notes "<what changed>"` with the artifacts, watch CI. A permitted release that is pushed also gets its tag and release without asking again.
- Never force-push, delete tags, or replace release assets unless asked; never tag or release on `upstream`.
