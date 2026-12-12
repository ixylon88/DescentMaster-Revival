# Git branches and review workflow

The project uses a stable `main` and an integration branch `dev`.

- `main`: reviewed, stable documentation and independent tooling.
- `dev`: integration target for new research and feature work.
- `research/<topic>`, `feature/<topic>`, `fix/<topic>`: short-lived
  topic branches based on the current `dev`.

Open topic pull requests **into `dev`**, ideally as drafts while analysis
is unfinished. Review and merge there first. When a coherent milestone is
ready, open a separate pull request **from `dev` into `main`**. Tags
(`reconstruction-v*`, `legacy-patch-v*`, `modern-v*`) follow the
product-specific release policy.

Avoid force-pushing shared branches, especially `main` and `dev`.
Never upload original game files, original editor binaries, user save files,
or decompiled third-party source until publication rights have been reviewed.

This file documents a collaborative convention, not an already enabled
GitHub branch protection rule or automatic CI gate.
