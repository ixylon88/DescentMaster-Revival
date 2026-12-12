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

## Protected branch policy

Use a branch ruleset targeting exactly dev and main (the latter is the
stable default branch; there is no master branch). Enable the ruleset,
restrict deletions, block force pushes and require a pull request before
merging. No bypass actors. Zero mandatory approvals for a solo maintainer
does not waive the PR requirement. Leave Restrict updates and Require
linear history disabled in the common ruleset: normal PR merges must be
possible, and main milestone PRs preserve ancestry with a merge commit.

Normally squash topic PRs into dev; merge dev into main by merge commit,
never squash the milestone into main. If different merge methods are
enforced, use separate rulesets for the branches. Do not automatically
delete dev after promotion. Do not require path-filtered CI checks for
every PR without accommodating documentation-only changes.

The owner applied separate active rulesets, verified via the GitHub API
on 2026-12-12: Protected Development (29368200) targets dev and allows
only squash; Protected Stable (29368495) targets main and allows only
merge. Both require PRs, forbid force pushes and deletion, and have
no bypass actors. Repository-level merge/squash enabled, rebase
disabled. Configuration was read back, not tested with forbidden pushes.
See
[GitHub ruleset documentation](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-rulesets/available-rules-for-rulesets).
