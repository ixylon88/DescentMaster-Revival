# Pre-publication audit — DescentMaster-Revival

**Status: HOLD — reachable mirror content triage completed; publication
clearance not established.** Review date: 2026-12-12. Repository remains private.
The review is not legal advice or a guarantee that every historical byte
is suitable for publication.

## Scope and evidence

The GitHub repository was inspected through authenticated, read-only API
requests at dev commit
`228081a221b33685a0800acf301ca0a51ea11b28` (merged PR #78).
No visibility changes, branch deletion, history rewriting, artifact deletion,
or license grant were performed.

| Check | Actual observation | Limit |
|---|---|---|
| Current branch list | main, dev, one old codex/d1-pig-metadata branch | No hidden/deleted refs inferred |
| Current dev tree | 161 regular text-named files | Filename/metadata check; not full content scan |
| Reachable branch history | 239 commits on dev, 220 distinct tree IDs; seven additional tree IDs on the other branches | All 227 distinct recursive file listings inspected, not every historic blob's content |
| Pull request heads | All 57 listed closed PR head trees inspected | Intermediate commits and deleted/hidden refs not fully content-scanned |
| Filename/size checks | No unexpected file extensions, files above 200,000 bytes, or reconstruction files other than README placeholders in those trees | A disguised or encoded binary could evade this check |
| Tags and releases | No tags in Git tag-ref listing; no releases | GitHub-hosted attachments separate |
| Current narrative documentation | 45 files checked for selected token, email, private filename, local path and attachment patterns; no matches | Regex triage, not manual legal review or all-content secret scan |
| Issue/PR titles and bodies | 78 listed items screened for those patterns; no matches | Comments/reviews not completely enumerated; pagination returned repeated data |
| Commit metadata | No owner author email outside GitHub no-reply domain observed in dev listing; 56 automation/placeholder committer entries outside the no-reply domains identified for review | Confirm addresses before publishing; do not quote them in a public report |
| Actions artifacts | 1,305 listed, none expired in the returned metadata, total 142,613,312 bytes; seven independent-editor/test name groups | ZIP contents and all historical logs not inspected |
| Branch rules | API branch list reports unprotected; rulesets list empty; detailed protection read denied (403) | Owner must verify settings |
| Default branch | main is 236 commits behind dev (no commits unique to main in comparison) | Update stable milestone via reviewed PR before publication |

No original EXE, DLL, PIG, HOG, HAM, save archive, reconstructed VB3 source
or personal save was identified **by filename** in the inspected trees.
The absence of a filename match is not evidence that every historical
blob is safe. The current Actions workflows have read-only contents
permissions, standard hosted runners and explicit artifact paths. They
do not reference private game assets or request repository secrets in the
inspected workflow text. Old logs and ZIP contents must still be reviewed
or deliberately removed after any needed private backups.

## Rights and scope

The existing [rights statement](LICENSE_STATUS.md) and
[release policy](RELEASE_POLICY.md) remain in force.

- The historical Descent Master executable and reconstructed BASIC remain
  private. The actual historical editor license/redistribution permission
  has not been established. The existing notes contain small P-code
  observations and historical behavior summaries, not full reconstructed
  source files.
- The published original D1 and D2 source releases carry non-commercial,
  royalty/revenue-free terms in their respective README.TXT files:
  [D1 source terms](https://github.com/videogamepreservation/descent/blob/master/README.TXT)
  and [D2 source terms](https://github.com/OpenSourcedGames/Descent-2/blob/master/README.TXT).
  Source availability does not mean public-domain or unrestricted MIT
  licensing. Review independent implementations for copied/adapted
  protected expression and observe applicable upstream terms.
- The independent C89 implementation has no explicit LICENSE yet.
  Public visibility is possible without a permissive license, but is not
  equivalent to open-source licensing. Choose an explicit license only
  for material whose rights are established, with maintainer approval.
  Do not grant a license over third-party code, data, or historical notes
  without authority.
- The weapon references contain extensive derived numeric facts **and**
  historical name-comparison tables based on DMLASERS.TXT. The original
  file itself is not in the inspected paths. Review the historical
  selection/arrangement and quoted descriptions separately before
  publication, including the matching ASCII reference and older Git/PR
  versions. Do not assume that omitting the original filename resolves
  the rights question. Keep independently measured facts and source
  references distinct from third-party text.
- The research journal is explanatory documentation; preserve source
  attribution and distinctions between historical test reports, original
  code evidence, models and newly executed tests.

The review has not established that the published engine source was copied
into the independent editor, nor ruled out all source-level similarities.
No publication permission or legal clearance is asserted.

## Complete local Git content check

The current tool environment cannot make an authenticated Git mirror clone:
the attempted Git transport failed at hostname resolution. The API tree
inspection above is therefore a metadata audit. The following reproducible
local audit must still be run on a complete clone, including PR refs.
It checks all reachable trees and unique blobs, not just HEAD; reports
unexpected file types, binary signatures, non-UTF-8 blobs, LFS pointers,
selected credential/privacy patterns and Git commit metadata. It prints
candidate locations and object IDs, not matched secret values.

From a trusted, authenticated Git installation, use a new disposable
directory. The ordinary repository is not modified:

```text
git clone --mirror https://github.com/ixylon88/DescentMaster-Revival.git DescentMaster-Revival-audit.git
git -C DescentMaster-Revival-audit.git fetch origin "+refs/pull/*/head:refs/audit/pull/*/head"
git -C DescentMaster-Revival-audit.git fetch origin "+refs/pull/*/merge:refs/audit/pull/*/merge"
git -C DescentMaster-Revival-audit.git for-each-ref --format="%(refname)"
```

Compare the fetched PR refs against the GitHub PR list. If a fetch fails,
record the missing scope rather than claiming coverage. Obtain the two
audit scripts from this PR in a separate local directory and run:

```text
python test_audit_publication.py
python audit_publication.py DescentMaster-Revival-audit.git
```

Exit 0 means no candidates under these limited checks; 1 means review
candidates; 2 means incomplete audit. Review candidates locally; they may
be harmless fixtures or automation identities. Do not publish the raw
report, credentials, private paths or actual reference files. Supplement
with a maintained secret scanner (for example Gitleaks) across the same
complete refs and a manual review of source and documentary provenance.
The helper does not enumerate inaccessible/deleted server objects,
decode arbitrary encodings/archives, prove copyright ownership, or
inspect GitHub-hosted comments, logs, artifacts, LFS objects or settings.

Actual synthetic test on Python 3.13.5 / Git 2.47.3:
clean one-commit history returns 0; a disguised binary and synthetic
credential removed from HEAD are still found through history, return 1;
the credential value is not printed. The checked-in regression program
passed. Locally tested and remote-matched blobs:

- audit_publication.py: 89ec4a83f77b2f719ac96c9ac8d22396e680fb6c
- test_audit_publication.py: d7fee2290f1c73627d7d7a228a25fb712adc61c7

## Follow-up: complete tree traversal from subdirectories

The maintainer's initial run reported 6 refs, 247 commits and 228 trees
but only two unique blobs, with the audit scripts shown as root-relative
filenames. This run is incomplete and must not be used for clearance.
Git ls-tree without --full-tree restricts its output to the current
working-tree prefix when invoked in a checkout subdirectory. The exact
local invocation has not yet been verified; this behavior reproduces the
symptom. The audit now passes --full-tree for every tree.

Local Python 3.13.5 / Git 2.47.3: the expanded regression failed with the
old traversal and passed with the corrected traversal. It requires the
same report from the root, a nested checkout directory, and a bare mirror,
including deleted historical fixtures. Tested blobs:

- audit_publication.py: 43d1e9254497ac6b0f6fd3a2e6aa0c7f807fb87c
- test_audit_publication.py: 76837dd2734b0a354691b4dcaa1c04e1da3a059c

Use an explicit mirror path and verify it with
`git -C <mirror> rev-parse --is-bare-repository` (expected true).
Compare `git -C <mirror> ls-tree --full-tree -r --name-only refs/heads/dev`
with the audited branch inventory. The audit-script regexes themselves
can trigger path/attachment findings; inspect these rather than excluding
the entire script. Review committer identities locally without posting
their addresses. The corrected real-repository run is recorded below.

## Maintainer mirror run — 2026-12-12

The maintainer reported a successful corrected audit of 122 local refs,
872 commits, 816 trees and 865 unique blobs. All 63 review candidates were
accounted for:

- Four path/attachment matches in the two historical audit script versions
  (blobs 89ec4a83f77b2f719ac96c9ac8d22396e680fb6c and
  43d1e9254497ac6b0f6fd3a2e6aa0c7f807fb87c): the regular expressions
  match their own literal pattern text.
- 59 committer-address findings: independently cross-checked against the
  GitHub dev commit listing (242 unique commits across three pages).
  Every reported hash corresponds to the same GitHub web-flow automation
  identity using GitHub's standard noreply@github.com address. No personal
  address is implicated by these findings.

No other candidates were reported by the custom tool. This is evidence
for the reported reachable mirror scope and the implemented patterns,
not a comprehensive secret scan or a copyright/provenance review.
The full ref inventory was not supplied; completeness against all
available PR refs has not independently been confirmed. A maintained
secret scanner, hosted-data inspection and rights review remain open.

A separate API triage of 111 issue/PR comments found no matches for
selected credential, email, local-path and attachment patterns. The
repository-wide inline PR comment endpoint returned no entries; this
does not establish that every review body, attachment or hosted log
has been inspected.

No new engine research or code changes in this audit-only follow-up.

## Owner release checklist

- [ ] Run complete local content/secret audit, including available PR refs;
      examine candidates and any missing scope.
- [ ] Review historical name tables, documentation and independent source
      provenance; select an appropriate license for independently authored
      material only, if desired.
- [ ] Review all old issues, PR comments/reviews, attachments, Actions logs,
      artifacts and GitHub-hosted settings; back up anything needed privately.
      Remove unsafe hosted data before visibility change. A new clean public
      repository may be safer if historical material must remain private.
      Deleting a file in a new commit does not erase it from Git history.
- [ ] Verify GitHub security settings, Actions fork permissions and branch
      protection (require review/CI as appropriate for main/dev; restrict
      force pushes). Confirm author/committer identities are publishable.
- [ ] Promote the reviewed dev milestone to main with a separate PR, rather
      than resetting branches or losing history. Review old topic branch.
- [ ] Only after the above have been resolved, explicitly approve publication
      and use the repository Settings / Danger Zone visibility control.

Official GitHub documentation:
[visibility consequences](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/managing-repository-settings/setting-repository-visibility),
[removing sensitive historical data](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/removing-sensitive-data-from-a-repository),
[licensing](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository),
[Actions billing](https://docs.github.com/en/billing/concepts/product-billing/github-actions).
Public standard runners are free; storage and larger runner billing
remain separate. Do not rely on switching back to private to undo
disclosure; forks and clones can remain.

## Resume technical work

Once the repository is safely public, return to #54: independently
establish whether the shipped Descent DOS executable uses stored normals
or COMPACT_SEGS, then implement the corresponding bounded C89 side
construction and actual object/AI path-point containment checks. Keep the
illustrated research journal and reproducible test tools up to date.
