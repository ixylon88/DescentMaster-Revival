# Project handoff — DescentMaster-Revival

Read this together with [AGENTS.md](../AGENTS.md). This is a navigation
and continuity document, not a compatibility guarantee. Last review:
2026-12-15; check current GitHub state before resuming.

## Project boundaries

- [Root README](../README.md): historical Descent Master preservation,
  VB3 reconstruction and independent successor are distinct tracks.
- [Independent editor](../modern/README.md): portable ANSI C89 core,
  Win32 frontend and build/test instructions. DOS and Win16 frontends
  are planned; do not infer tested support from portable code alone.
- [Research tools](../modern/tools/README.md): maintained diagnostics,
  private reference tests and reproducibility limitations.
- [Historical D1 formats](file-formats/D1_HISTORICAL_FORMATS.md):
  separate release, pilot and save variants, executable fingerprints.
- [D1 validation](file-formats/D1_REGISTERED_VALIDATION.md),
  [PIG metadata](file-formats/D1_PIG_METADATA.md),
  [segment geometry](file-formats/D1_SEGMENT_GEOMETRY.md):
  authoritative scope of the individual research/implementation steps.

- [Spatial geometry research](file-formats/D1_SPATIAL_RESEARCH.md):
  exact C89 collinearity primitive and independent corpus measurements.
  The engine's actual plane tolerance, triangulation and collision
  semantics must be established before stricter spatial checks; do not
  turn mathematical nonconvexity findings into write rejection rules.

- [Illustrated research journal (German)](research/DESCENT_TECHNIK_UND_MATHEMATIK.md):
  cumulative explanations, diagrams and findings from the technical PRs.
  Extend it in each technical PR before reporting results to the user,
  as required by AGENTS.md; keep the detailed format research authoritative.

The journal now includes the mission/level lookup, resource-aware architecture,
active AI pool and unused texture-ID diagrams. The historical D1 weapon
supplement compares all supplied Shareware/Registered releases and Saturn;
regenerate the ASCII reference using the canonical renderer.

## Publication checkpoint

The repository is public (verified 2026-12-12), after the
[pre-publication audit](PUBLICATION_AUDIT.md) and merge-commit PR #86. The authenticated
GitHub metadata review is complete for the recorded refs. The maintainer's
corrected mirror audit reported 122 refs, 872 commits, 816 trees and 865
unique blobs; all 63 reported candidates were explained (four scanner
self-matches and 59 GitHub automation committer identities). Independent
ref completeness and scanner coverage, hosted data,
licensing/provenance and owner settings still need clearance. Follow-up:
source provenance reviewed in selected modules; 1,310 Actions artifact
metadata records inventoried and eight ZIPs/nine job logs sampled. See
NOTICE.md and the publication audit. The maintainer accepts the residual risk of the functional historical
name comparisons for noncommercial publication, without asserting
permission to redistribute the original editor or recovered source.
Historic Actions runs and artifacts were deleted by the maintainer;
independent API checks report zero runs and zero artifacts. The maintainer
also reported Gitleaks scanning 845 commits and about 3.06 MB with no
leaks found; the count differs from the earlier mirror inventory, so
identical coverage remains unverified. The branch promotion and visibility change are complete; owner settings
review remains separate.
At the publication checkpoint, the next steps were original DOS normal storage profile research,
bounded C89 side construction and actual object/AI path-point containment.
See the current checkpoint below for subsequent progress.

## Current work

**Latest checkpoint — [PR #158](#pr-158):** Scheduled polygon explosion draw transitions. The code-only PR head passed both CI workflows before this documentation consolidation; check CI for the current head separately. The next research step is the unguarded deletion lookup of nonpolygon targets, target identity/lifetime and stage ordering. No complete write gate or original-game test is claimed.

Recent increments: [#155](#pr-155) · [#156](#pr-156) · [#157](#pr-157) · [#158](#pr-158). The earlier paragraphs below are retained as the historical progression.

The documentation consolidation is reproducible with [the migration/check tool](../modern/tools/consolidate_d1_journal.py). Run it normally to check the consolidated layout, or use `--root /path/to/pre-consolidation-checkout --apply` on the previous PR #158 head to replay the one-time migration. No game data is required.

Issue [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54)
is the D1 Registered DGSS v7 full-validation effort. PR #60 (structure,
selected references, AI and object control) and #65 (PIG metadata and
selected resource references) are merged; #64 was closed as superseded.
PR #66 (bounded compiled-mine geometry, side textures, asset inventory
and reproducibility tools), #67 (reciprocal links and matching reversed
cyclic face indices), #70 (active AI path adjacency), #71 (original
robot-center records and reconstructed station linkage), and #73
(spatial research and exact C89 collinearity) are merged.
PR #74 (bounded standalone coordinate reader) and #75 (About Descent)
are merged. PR #76 (source-derived Python normal reference model) is
merged. PR #77 (portable C89 normal and plane arithmetic) is merged.
PR #78 (both side-selection profiles in Python) and #87 (static retail
binary profile confirmation) are merged. The production write gate
has not yet been connected to these complete-in-progress checks.

The updated integrated private batch now passes all 17 originals at
exact EOF and rejects ten AI path and 44 center mutations in the intended
sections. The earlier Sechrist/Observatory discrepancies were reproduced
in the original RDLs and addressed by #71. #68 tracks allocation-error diagnostics and actual
DOS/Win16 memory measurement.

The bounded coordinate reader uses eight 96-byte pages, preserves the
shared stream position, and matches 53,704 original coordinate requests.
See the spatial research notes for the measured cache tradeoffs. It is
not yet connected to the production geometry validator.

The new Python source-derived model reproduces the arithmetic operations
of the published DOS normal routines within its modeled domain. Actual
campaign run: 30 RDLs, 91,998 sides, 394 initial plane-threshold decisions
differ from exact geometry; no original executable comparison yet.

The portable C89 helper matches the Python reference on 91,998 campaign
normals and 91,998 plane distances, plus 60,000 generated comparisons.
It uses explicit 32-bit limbs and no native 64-bit or floating-point
arithmetic. Original executable equivalence and DOS/Win16 runtime remain
unverified. No production geometry integration yet.

The Python side-type model now covers both original normal storage
profiles, including de-triangulation. The 30-level campaign run shows
17 final-type and 2704 final-normal differences between profiles.
The exact Registered 1.5 EXE fingerprint is now confirmed to use stored
normals by static disassembly (80-byte sides, 520-byte segments, direct
normal writes). Other executables and full runtime equivalence remain
unverified. A separate legacy CI artifact exposes the existing C89
normal, coordinate and collinearity tests for the user's VM checks.

The standalone C89 stored-normal side constructor now matches the Python
model on 40,000 generated cases and all 91,998 campaign sides. Fifteen
focused sanitizer checks pass locally. No production integration, original
runtime equivalence, DOS/Win16 memory measurement or write gate yet.

PR #88 is merged. The new standalone radius-zero center mask matches
40,000 generated face queries and 45,999 segment queries on 30
campaign levels. 17 focused sanitizer checks pass. All 15,333 mean
points were accepted; 25 local vertex-zero probes were outside.
Do not infer invalid level/save data from these diagnostic findings.

PR #89 is merged. The saved-point research harness compares the
existing compiled C89 point function against Python on ten explicitly
paired v7 saves: 922 active objects and 103 referenced AI points, no
outside originals, and 16 in-memory coordinate mutations classified
outside. Seven synthetic extraction checks pass. Earlier 17-pair
corpus not completely rerun; older executable profiles remain
unverified. No C89 streaming integration or rejection policy yet.
The owner configured both active rulesets: dev squash only, main merge
commit only, no bypass/deletions/force pushes, PR required. Rebase is
disabled repository-wide. API configuration verified 2026-12-12.

PR #90 is merged. The shared C89 parser now has an opt-in streaming
position diagnostic using the retained topology index and bounded
vertex cache. PR #91 is merged. The final head's GCC/Linux, MSVC and Open Watcom jobs
passed; the Linux log confirms 258 structure checks and seven integrated
synthetic diagnostic cases. No private integrated rerun or production write gate.

The expanded corner-mask audit matches 122,664 local vertex occurrences
across all 30 campaign levels; 326 nonzero masks, eight with no candidate
under the model. 316 of 329 violated sides are reverted quads. Published
segment search, object repair and AI offset evidence is documented.
A Linux-only diagnostic artifact is configured for the private rerun;
local source checkout is still blocked. No acceptance policy changed.

PR #92 follow-up: verified Linux artifact 16624989558 locally (258
structure checks). New private archive harness inventoried 22 pilot
and 34 save occurrences; all 21 v7 pairs pass integrated exact EOF
with 1,797 objects and 291 active AI points, zero outside originals.
Independent extracted counts agree. 21 object and 14 AI coordinate-only
mutations were diagnosed with correct offsets. Special saves use the
supplied 1.5 installation as explicit reference assumption. D1/D2
other headers inventoried only. No new production rejection policy.

PR #92 is merged; both final CI runs succeeded. The optional C89
alternative lookup is implemented in the next PR: declared segment,
distinct direct children, then all remaining segments, at most 900
queries per point. Separate location report and --locate-positions
CLI preserve old interfaces. Code head CI passed on all three
compilers, including 31 point checks and seven new integration
cases. Local focused ASan/UBSan tests also passed against the
previous arithmetic library. Verified new Linux artifact rerun:
21 v7 originals, 1797 objects, 291 AI points, zero original
outside/alternative/unmatched; 35 coordinate mutations unmatched.
No positive alternative in private originals; synthetic tests cover
that case. No runtime equivalence or write policy yet.

PR #93 is merged, final GCC/MSVC and Open Watcom CI passed.
A separate conservative spatial prerequisite policy now holds
alternatives/unmatched points and marks failed/incomplete reports
unavailable. It accepts only a complete diagnostic with all
active centers in the declared segment. The focused 32 local
sanitizer checks passed; new integrated CLI/CI and private batch
verification remain separate. No production write path or GUI changed.

PR #94 is merged and both final CI workflows passed. The previous
private assessment rerun remains distinct from those CI results.
The new independent D1 in-level v7 edit-intent verifier compares
the actual plan and staged bytes against separately supplied raw
intent; 38 focused local sanitizer checks pass. All three compiler jobs passed at the #95 code head, including
cross-planner fixture checks. The private copy matrix passed all 21
original assessments, 21 no-op and 147 edited copies (independent Python
plans, C89 verification and repeated integrated spatial assessments),
and rejected 84 negative cases. Original archives unchanged. No original
runtime test, private production-planner run or production writer integration.

PR #95 is merged and both final CI workflows passed.
The common C89 candidate/plan/staged review now composes the
location/position policy and independent byte verification.
Original and staged files use exactly the same candidate function.
Success is explicitly INCOMPLETE with identity and semantics pending;
no authorization state. Local 29 ASan/UBSan orchestration checks pass
with the location parser stubbed; actual parser integration CI and
private rerun are separate. Stable path identity/contents are caller
preconditions; no handle-bound transaction or writer change.

PR #96 is merged; both final CI runs passed, including 29
orchestration and ten real-parser common-review scenarios.
The in-level reference parser now checks the two selected weapon
indices and 32-bit difficulty (0..4); new status SETTINGS blocks
common review on failure. Cheat/turbo and remaining settings/player
semantics are not settled. Local inventory: all 21 private v7
headers satisfy these three rules, two cheats enabled, no turbo.
PR #97 is merged, both final CI workflows passed. Verified Linux
artifact: 301 structure tests and private settings matrix 21 originals,
42 boundary copies, 147 expected failures. Original hashes unchanged.
The next increment checks full signed player/current level agreement
and local player object ID 0, preserving existing range/type rules.
Local inventory: all 21 originals agree; one connection byte is 3.
PR #98 merged; both CI workflows passed. Verified local artifact:
332 structure checks, 21 originals, 21 connection copies and 105
expected reference failures. The next increment adds D1 effect timing
classification and active arithmetic risk hold to common validation.
25 timing and 39 orchestration checks with sanitizers, 10338 Python
comparisons, 42 private effect states agree; no original arithmetic
risk. Expired/future timestamps are not rejected solely for their
state. PR #99 merged; both CI workflows passed. Verified local
artifact: 332 structure tests, all 21 original common candidates
INCOMPLETE (no timing holds), original hashes unchanged.
New reactor reference liveness and active countdown expression bound
in the shared parser; 21 original reactor/boss states inventoried.
PR #100 merged; both CI workflows succeeded. Verified artifact
332 structure checks, 21 originals, 105 accepted reactor copies,
63 expected rejections. New PIG boss byte extraction and active
AI boss death-time arithmetic checks; local inventory of 21 originals
finds one super boss and no dying boss. New C89/CLI and private
boss mutations pending verification. No complete boss rule.
PR #101 merged; both final CI runs passed. Verified artifact 332
structure checks, private boss matrix 21 originals, 103 accepted
mutations and two expected rejections. New active CT_AI current/goal
state, physical gun-state index and local awareness bounds; all 918
active AI records from the 21 originals satisfy the rules in the
local independent inventory. New C89/CI and private AI mutations
pending verification. No actual gun-count or joint compatibility rule.
#30 remains open; no writer or new authorization.

Next: verify new AI index integration, then investigate resource gun counts,
joint lists, submodel indices and remaining boss/AI states,
remaining player/settings, other time consumers,
footer, object/control and AI semantics and independent identity;
then connect the common pre-/post-write and Restore gate; remaining
object/control, AI, resource, settings and between-level semantics;
independent mission/installation identity; common pre-/post-write and
Restore gates; original-game load/save tests. Do not claim full validation
until the corresponding checks are implemented and tested.

Other work: [#55](https://github.com/ixylon88/DescentMaster-Revival/issues/55)
(D2 Registered DGSS v22), [#52](https://github.com/ixylon88/DescentMaster-Revival/issues/52)
(D2 Demo), [#61](https://github.com/ixylon88/DescentMaster-Revival/issues/61)
(historical D1), and [#45](https://github.com/ixylon88/DescentMaster-Revival/issues/45)
(architecture/safety diagrams). Extend automatic format detection instead
of requiring users to guess Registered/Shareware/Demo; detection is not
write authorization. Game/Ship edition selection without a loaded save
is a separate UI concern.

## Resource errors and UI contract

The existing level resolver fails closed for malformed or inaccessible
higher-priority assets; only a missing file/entry permits the specified
original lookup fallback. For an affected save, allow at most independently
safe read-only preview. Block edit/save/restore activation and explain the
specific resource failure. Distinguish missing, unsupported, unreadable,
ambiguous and malformed data; do not say the save itself is corrupt merely
because its level cannot be verified.

Suggested DE diagnostic for a malformed asset (not yet wired into the GUI):
"Die zum Spielstand gehörende Leveldatei bzw. das HOG-Archiv ist beschädigt
oder strukturell ungültig. Bearbeitung gesperrt." Show asset/entry and
specific reason if available. EN equivalent: "The level file or HOG archive
required by this save is malformed. Editing is disabled." Use distinct
messages for other error statuses. Do not repair game archives automatically.

The supplied Anniversary Edition and Levels of the World archives contain
identical malformed BDROME10.HOG, DEEPFRST.HOG and HD.HOG. The user reports
the disc-pattern archives were copied directly from the discs; earlier VM
working directories may have mixed assets. This does not establish whether
the physical discs or a prior copying operation caused the malformed bytes.
Details and hashes are in the segment-geometry research document.

## Private reference corpus and reproducibility

The current research uses original installations and private reference saves
provided separately, including 17 DGSS v7 save/level pairs and historical
Shareware/Registered/Saturn/Anniversary files. Never commit those inputs,
EXEs, personal pilots, extracted HOGs/PIGs/RDLs or derived private copies.
Keep tests read-only except for synthetic fixtures or isolated test copies.

The current working environment has retained local archive/geometry
diagnostics and focused C89 helper sources/tests. Their maintained versions
are in the repository; see the tool README for commands. Earlier ad-hoc
mutation and sample-preparation commands have not all been preserved as
standalone scripts. Older chat-local working directories cannot be assumed
available to a new chat. Review prior chat records and GitHub for missing
tools, but mark unavailable artifacts as unverified; do not invent
reproducibility. Apply AGENTS.md to every future change.


PR #102 is merged; both final head CI workflows passed (GCC/Linux,
MSVC/x86 and Open Watcom/x86). Private mutation rerun remains pending.
PR #103 adds a read-only Python inventory of packed robot gun counts,
joint lists and model-relative submodel indices, with eight passing
synthetic tests and a research diagram. No C89 or write-policy change.
Private archives were subsequently recovered through Library file listing
and copied into the working environment. The #103 fingerprint-matched
PIG inventory ran successfully (23 occurrences, 13 distinct fingerprints,
five matching the reference; 24 robots, 345 lists, 500 joint references,
no findings); archive unchanged. Direct Git checkout remains blocked.
Next verify the private #102 matrix and choose a bounded C89 rule; retain physical versus declared counts,
zero-gun consumers, original gun fallback and saved-model compatibility
as distinct questions.

The #102 Linux diagnostics artifact 16641172325 was recovered and
verified against GitHub's ZIP SHA-256 and the two internal file checksums.
Build commit 6e51311b5e962d8c29fbe3605431489c6af76621 is the PR test merge
of 015941545f8b655638c2583294d9b2936f4f613f into
3660b4c682ba59ba9a713da9dc74b13263758fc1. The extracted Linux executable
ran locally: 332 checks, zero failures. The private mutation matrix was
not rerun; the complete local copy of its dependent scripts is still
missing.


PRs #103 and #104 are merged; both final CI workflows for each passed.
#104 documents original Shareware resource names rather than renamed
reference copies. PR #105 adds physical robot gun/submodel and animation
list capacity checks to the existing PIG reader; local GCC C89 ASan/UBSan
64 checks, eight Python tests, private fingerprint-matched PIG matrix
94 accepted runs including original, 180 rejected, archive unchanged.
No actual joint index, declared-count or model-relative rule and no
writer/authorization change. New Linux artifacts are configured to
include matching public Python diagnostic scripts and the PIG test
executable to mitigate direct Git checkout failures. Full new CI and
private #102 AI mutation matrix remain unverified. Next check the
matching integrated CLI and private matrix, then investigate actual
joint indices, model submodel counts and parent chains separately.


PR #105 is merged; both final CI workflows succeeded. The verified
#105 Linux artifact ran locally (332 structure and 64 PIG checks).
The private #102 AI mutation matrix is no longer pending: recovered
matching public scripts, verified artifact and script identities,
ran against #102 and #105 executables, each with 21 originals,
918 active AI records, 84 accepted boundary and 168 expected
rejection cases; archive hashes unchanged. See tools README.
PR #106 marks the union of active animation-list ranges in a
75-byte bitmap and validates referenced physical joint indices
0..9 in a single sequential pass. Local strict C89 sanitizer
92 checks, Python eight tests, previous PIG matrix 94/180 and
new joint matrix 92/84 passed. Known PIG: 485 referenced,
115 unreferenced physical slots. No declared-count or model-relative
rule, writer or authorization change. Next verify full #106 CI
and integrated private rerun, then investigate model-specific
submodel counts, parent chains and saved-object compatibility.


PR #106 merged; both final CI workflows succeeded. Verified #106
Linux artifact and matching scripts: 332 structure and 92 PIG
checks, capacity matrix 94/180, joint matrix 92/84; private AI
rerun 21 originals, 84 accepted and 168 rejected mutations.
Both archives unchanged. PR #107 adds model-definition bounds for
active nonzero-gun robots: valid declared model and all referenced
gun/joint indices below its actual submodel count. Replaces bitmap
with 600-byte cached joint indices plus 85 per-model requirements;
bounded lookahead, no duplicate record reads. Local 142 sanitizer
checks, 11 Python tests, 804 private PIG runs (291 accepted, 513
rejected) matched independent per-reference expectations; archive
unchanged. New CI and integrated private rerun pending. Next review
submodel parent chains and saved-object model compatibility, then
remaining #54 checks. No new authorization.


PR #107 merged; both final CI workflows passed. Verified #107
Linux artifact and scripts: 332 structure and 142 PIG checks,
11 Python tests, 804 private PIG matrix runs; private AI rerun
21 originals, 84 accepted and 168 rejected mutations after
correcting an initially wrong custom mission fallback. Both
archives unchanged. PR #108 checks weapon-reachable parent
chains, using per-model masks of defined gun starts and bounded
walks to root zero. Local 182 sanitizer checks, 13 Python tests,
1144 PIG runs (410 accepted, 734 rejected), including 340 new
parent trials; original archive unchanged. Known PIG: 45 starts,
64 distinct links, depths 0:7, 1:9, 2:29. No whole-model graph
or saved-model rule, no writer authorization. Next verify #108
CI and integrated private rerun; then investigate actual saved
robot model identity/render compatibility and declared joint
count, other parent consumers and remaining #54 work.

PR #108 merged; both final CI workflows succeeded. Verified #108
artifacts: 332 structure checks, 182 PIG checks, 13 Python tests,
1144 PIG matrix runs and private AI matrix (21 originals, 84 accepted,
168 rejected); archive hashes unchanged. PR #109 adds the saved
robot model inventory: all 918 live robots in the 21 selected v7
originals are CT_AI/RT_POLYOBJ with definition model ID equal to the
saved ID; 909 have weapons and nine do not. Three synthetic tests
passed locally. No non-AI or alternate-render robot sample observed.
Level load corrects model identity; raw save restore does not do
that in its object restore loop. Destruction may change the model.
No blanket equality rejection, no C89 or writer change. Next derive
consumer-specific saved model/render compatibility and remaining
#54 rules, then actual integration and write gating. #109 also
clarifies the didactic illustration policy in AGENTS.md, adds
the illustrative robot to #103 and the unreachable root to #108;
existing technical figure retained. New CI pending.

PR #109 merged; both final CI workflows passed. PR #110 implements
a narrow saved-model joint compatibility rule only for occupied
OBJ_ROBOT/CT_AI/RT_POLYOBJ records: saved model count >= actual
joint minimum of the robot definition (zero without consumed
joints). Different model IDs with sufficient count remain allowed.
Adds 115 metadata bytes, no additional reads or allocation.
Local 184 PIG and 31 resource sanitizer checks, four Python tests,
1,144 PIG trials, 918 original robot records and all 71,604 model
substitutions (15,652 accepted, 55,952 rejected) matched expectations;
archive hashes unchanged. Component tests only; three integrated
cases configured and new CI pending. No writer or complete identity
rule. Next verify #110 integration, then research alternate render
and control consumers, remaining model semantics and other #54
requirements before write gating.

PR #110 merged; both final CI workflows passed. Verified #110
diagnostics and scripts rerun: 332 structure, 184 PIG checks,
all integrated fixtures including three saved-model scenarios,
71,604 saved-model trials, 1,144 PIG trials, 21 originals and
252 AI mutations. Both archives unchanged. PR #111 inventories
all occupied object mode tuples: 1,797 records, 12 tuples,
no occupied morph selectors. A ghost with reactor control and
hostages with powerup control are observed; do not use the
sample as a blanket whitelist. New shared reference check rejects
CT_MORPH or RT_MORPH in occupied in-level v7 object records only;
the ordinary writer finishes morphs before serialization, and
unused slots remain ignored. Local 32 C89 sanitizer checks,
five Python tests, 105 private object-table cases (42 accepted,
63 rejected); both archive hashes unchanged. Five integrated
cases configured, new CI pending; shape-only and writer unchanged.
Next verify #111 integration, investigate other type/control/render
consumers (including the ghost/reactor observation) and derive
narrow rules with source and private evidence.

PR #111 merged; both final CI workflows passed. Verified #111
diagnostics and scripts rerun: 332 structure, 184 PIG, 32 object
checks, all integrated fixture groups (including five morph cases),
105 private morph trials and 71,604 model trials, archive hashes
unchanged. Prior private PIG and AI matrices not repeated this
increment. PR #112 explains the ghost reactor from original
CNTRLCEN.C: boss-level initialization clears presence and changes
type/render to OBJ_GHOST/RT_NONE without changing control. Saved
global presence is separate from destroyed. The 21 matched saves
show 18 present undestroyed physical reactors, two present destroyed
physical reactors, one absent undestroyed ghost with flag-2 boss
in built-in level 27. Six Python tests passed. No new C89 or
writer change. Next derive other active control/render consumers
(e.g. hostage/powerup), then independently compare original level
object initialization before any stricter reactor identity rule.
#112 CI pending.

PR #112 merged; both final CI workflows passed. PR #113 explains
hostage CT_POWERUP from GAMESAVE.C and the shared POWERUP.C animation
consumer; the resource checker now validates defined physical clip
indices for occupied CT_POWERUP objects independently of rendering.
No blanket mode whitelist or hostage ID rule, no timer or writer change.
Local 39 C89 sanitizer checks, seven Python tests, 811 originals
(58 hostages use clip 33, 753 powerups use 22 other clips), 58,392
clip variants (42,983 accepted, 15,409 rejected), 811 inactive-union
cases, 71,604 model variants. All matched the oracle; both archives
unchanged. Local host library linked the new resource checker to
the verified #111 PIG reader. The unchanged #111 artifact also
passed 332 structure, 184 PIG, 32 object and eight integrated test
groups. Five new integrated fixtures syntax checked, new full CLI
and CI pending. Next examine resource frame durations and saved
animation timer arithmetic, then other active control/render consumers
and independent level-object initialization. No new authorization.

PR #113 merged; both final CI workflows succeeded. Verified #113
artifacts: 332 structure, 184 PIG, 32 object checks, nine integrated
groups and seven Python tests passed. PR #114 adds 70 compact
positive-duration flags to PIG metadata and requires the flag
only for occupied CT_POWERUP consumers, independent of rendering.
Local strict C89 ASan/UBSan 44 resource tests, eight Python tests,
full current host resource library built from both C sources.
All 350 duration-mutated PIG metadata reads and 1,400 object
checks (1071 accepted, 329 rejected), 58,392 prior clip and
71,604 prior model trials passed. 811 original timers positive
(raw 18..12192), none above corresponding duration; both
archive hashes unchanged. New integrated cases configured, syntax
checked, full CI pending. Previous private PIG/AI mutation
matrices not rerun in #114. Next derive FrameTime subtraction
bounds and practical loop iteration cost from original sources
before any saved-timer rule; continue other consumer checks and
independent level-object initialization. No writer authorization.

PR #114 merged; both final CI workflows passed. PR #115 promoted
dev through #114 into main by merge commit; both Git trees identical
at that milestone. Verified #114 artifact: 332 structure, 184 PIG,
32 object tests, eight Python inventory tests and all nine integrated
groups. PR #116 checks potential signed timer underflow for occupied
CT_POWERUP objects at ordinary FrameTime <= 13107; no extra metadata
or arbitrary loop cost threshold. Local 52 sanitizer checks, nine
Python tests, 7299 active timer trials (5677/1622) and 811 each
inactive/unused variants passed; prior model, clip and duration
matrices rerun. 811 original objects require at most six additions
at max normal delta; analytical count, not runtime measurement.
Both archives unchanged. Local new resource library linked to
verified unchanged #114 PIG reader; full new CLI and CI pending.
Seven integrated cases configured, syntax checked. Prior robot PIG
and AI private matrices not rerun. Next consider remaining animation
consumer arithmetic (including frame byte semantics and practical
loop cost policy), then other consumer and level-object checks.
No new writer authorization.

PR #116 merged; both CI workflows successful. Verified #116
artifact: 332 structure, 184 PIG, 32 object, nine previous Python
tests and all integrated groups including 17 powerup cases passed.
PR #117 research: signed frame byte; canonical frame advance modulo
n; weapon Vclip from weapon_info +15, lifetime +90 and clip play_time
+0 for lifetime-based rendering. 21 original saves, 811 canonical
frame records, nine weapon-vclip objects, 14 fireballs (four draw
skipped), all 19 active lifetime references defined with positive
play_time. Eleven Python self-tests including 28,365 frame comparisons
passed. Archive hashes unchanged. Private mutation matrices not
rerun this step. Next implement active weapon Vclip resolution and
play_time prerequisites in C89, then arithmetic and remaining
consumers. No writer authorization. New CI pending.
Potential additional D1 Shareware version reported by maintainer:
identity/format not yet verified; do not apply Registered-v7 rules
without independent identification and matching reference resources.

PR #117 merged. PR #118 separate version research: Test Flight
reported as D1 Shareware 1.5 (3-Level), banner date 7/5/95.
New binary not yet supplied in the scanned archive; no format
support assumed. Read-only banner scanner tested against 66 EXE
occurrences / 42 distinct hashes; four synthetic tests passed,
both archives unchanged. D1 May 2, 1995 Venture and Anniversary
EXEs identical; May 15 build differs. D2 edition/date/time
fragments recovered separately from the formatted banner. Historical
format overview, tools and journal updated. No production changes.
Continue #117 lifetime Vclip implementation separately; new CI pending.

PR #118 updated with the maintainer's new private reference archive.
Test Flight confirmed by DCNTSHR.EXE exact version string
Version 1.5  (3-LEVEL) 7/5/95, RLPD 5 pilot and DSSS 5 save.
Its 285-segment level01.sdl permits the same partial section walk
as Shareware 1.4 (AI start 35994, unknown tail 85988); full layout
and resource/weapon equality unverified. PIG same size, different
SHA-256. Updated archive scan 69 EXE occurrences, 45 unique hashes,
25 matching banner occurrences, 44 no match, 95 TSV data rows.
README, modern compatibility table and complete executable
inventory updated. Four scanner self-tests rerun; no binaries
executed or new support/write authorization. Continue #117
lifetime Vclip validation after this documentation PR.

Registered 1.0 installation provenance clarified by maintainer:
downloaded copy reportedly byte-identical to their original CD for
game files, apart from additional non-original and personal/config
files, with different filesystem dates. CD comparison not independently
reproduced; do not treat filesystem timestamps as build identity.

Latest archive refresh: Registered 1.0 CD-origin replacement reported
by maintainer; EXE/HOG/PIG hashes match the preceding archive.
Restored Venture save DGSS v7, 141519 bytes, header only. All 95
sorted EXE scanner rows unchanged. D2 runtime banner arguments not
independently decoded; common format template documented once.

XP runtime banner log returned by maintainer in updated archive.
19 DOS game banners captured with exit code 0 (13 D1, six D2);
D2 numeric versions confirmed independently of directory labels.
Win95 EXE exit code 13 without console output; no session-end
record. Static scan now 68 EXEs / 44 unique hashes, one standalone
Windows EXE removed; remaining 94 TSV rows unchanged. Batch
launcher and reproduction retained, raw log private. No new
save support or original-game edit tests. Next lifetime Vclip
validation after #118 merge.

#118 CI follow-up: MSVC and legacy succeeded; GCC C89 tests passed,
but test_weapons_reference.py retained the old D2 banner prose.
Update its assertions to the actual runtime banner, require the
matching inventory row and distinction from HAM format version,
and synchronize both weapon-reference generators with the revised
provenance and historical heading. No numeric weapon changes.
Both edited generators compile locally and their Git blobs match.
Full asset-free suite pending the new CI run.

PR #118 merged; final CI successful. Verified artifact rerun:
332 structure, 184 PIG, 32 object tests, nine integration groups
and 11 Python tests. PR #119 implements lifetime Vclip references:
occupied RT_WEAPON_VCLIP resolves weapon_vclip from PIG and
requires defined positive play_time; RT_FIREBALL retains existing
clip bound and adds positive play_time only for positive lifeleft.
100 additional metadata bytes; no writer or arithmetic change.
Local 14 C89 sanitizer checks, 11 Python tests, 590 PIG mutations,
1880 consumer checks (1157 accepted / 723 rejected). Restored
Venture included: 22 selected v7 saves, 23 lifetime records
accepted, 957 robot and 837 CT_POWERUP records. Enlarged previous
component matrices passed; archives unchanged. Both current
C sources compiled, 14 local source/script blobs verified.
11 new integrated cases syntax checked, full new CLI and
updated old resource tests pending CI. Next derive safe lifetime
wrap, multiplication and fixed-point division bounds in VCLIP.C.
No new production write authorization. Maintainer confirms D2
Win95 has no console banner during normal execution; exit code
13 not explained by this observation.

PR #119 merged; both final CI workflows passed. Verified artifact
332 structure, 184 PIG, 32 object, 11 Python and ten integrated
groups including 11 lifetime cases passed. PR #120 adds source-
derived signed product and IDIV quotient bounds for lifetime
Vclip renderers, using raw 4-byte play_time (net +210 bytes)
and bounded unsigned math. Weapon positive wrap via
((L-1) mod p)+1 for L>p; fireball no wrap. Local 26 sanitizer
checks, 12 Python tests, 11230 arithmetic variants (8733/2497:
1288 product, 1209 IDIV), full prior private #119 matrix with
22 originals and 23 lifetime records passed. Both archives
unchanged. Seven new integrated cases syntax checked; full new
CLI and adapted older resource fixture pending CI. Prior
robot-PIG and AI mutation suites not rerun separately. No
new writer authorization. Next consider original wrap-loop
cost, additional animation consumers and independent initial
level-object context; do not impose arbitrary sample-derived
limits.

PR #120 merged; final CI passed, verified artifact rerun:
332 structure, 184 PIG, 32 object, 12 Python tests and ten
integrated groups (18 lifetime cases). PR #121 retains raw
WallAnims play_time (+120 metadata bytes) and checks
defined WALL_DOOR clips with signed play_time >= num_frames;
closed/waiting doors can animate later; blastable and other
walls keep existing scope. Exact weapon wrap and powerup loop
counts documented, no arbitrary runtime limit. Explicit
LaTeX image index formula and variables added to #120 journal
section as requested. 22 original saves, 1404 walls (738
door walls, 58 blastable), six active door records; all wall
records accepted. 15 sanitizer, 13 Python tests, 630 metadata
mutations, 1890 wall checks (1230/660) and all previous
component matrices passed. Seven tested/syntax-checked blobs
and seven dependencies verified; nine integrated cases old
CLI baseline passed, new full CLI and updated old resource
fixture pending CI. Both archives unchanged. Next derive
saved active-door timer arithmetic and state/part-dependent
consumer checks, then remaining effects and initial level
context. No new write authorization or original game test.

PR #121 merged; both CI workflows passed including nine wall
duration integrated cases. Verified artifact rerun: 332 structure,
184 PIG, 32 object checks and all eleven prior integration groups.
PR #122 checks saved active door clock using state of first front
wall. Nonnegative clock, upper bound INT32_MAX-k*13107 with
k=1 waiting or n_parts opening/closing; closed clock untouched.
Conservative for maximum normal-frame additions, not exact
transition simulation. Reversal max(0,play_time-time) documented;
no new clip-duration cap, state equality or list-consistency rule.
175 bytes added to reader, no PIG metadata growth. Six original
clocks (one opening, three waiting, two closing; all single part)
accepted in 22 saves. Local 240 sanitizer checks, 14 Python
tests, 20640 independent comparisons (5676/14964), all prior
component matrices passed, archives unchanged. Five changed
local blobs and unchanged script dependencies verified.
Eleven new one-part integrated fixtures passed old CLI baseline;
new streaming parser not locally compiled, CI pending. No
two-part private reference or production writer authorization.
Next investigate active door list membership and reversal lookup
consistency, including original list transitions and linked parts;
then remaining effect/level context consumers.

PR #122 merged; final CI green, verified artifact 332 structure,
184 PIG,32 object,14 Python tests and all twelve prior integrated
groups passed. PR #123 checks closing-wall membership in active
door list (reversal lookup), and reciprocal face pairs when
level geometry is available and first front wall is not closed.
No retained metadata growth; reuse door_seen and wall arrays.
Do not impose universal membership/state equality; original
22 saves have ten opening unlisted walls, one asymmetric (3,2)
pair, all three closing walls listed, all six active pairs
reciprocal; no linked door walls/two-part samples. Python
inventory and 14 self-tests passed; 10 new synthetic fixtures,
including two parts, old CLI baseline passed. Updated scripts
and independent mine-side dependency blobs matched. Archives
unchanged. New streaming-parser source not compiled locally,
CI pending. Previous private mutation matrices not rerun.
Next consider remaining linked_wall association, active-door
list transitions/capacity, then effects and initial level
context; avoid inventing state equality. No writer change.

PR #123 merged; both CI workflows passed, including ten
integrated door membership cases. PR #124 is documentation-only:
three-phase door state diagram, attributed short WALL.C excerpts,
LaTeX state-pair transition and shared texture assignment.
The (3,2) state is reachable; exact sample history is unknown.
Closing can be blocked or complete before intermediate states
are synchronized. No new parser rule or tests run for #124.
Continue linked_wall association and remaining consumers.

PR #124 merged. PR #125 checks linked door target type and,
when independently resolved level geometry is present,
internal selected faces from distinct passages. Existing
reciprocity and non-self checks retained, no metadata
growth; no new rule for non-door to non-door links.
No linked door in the 738 door walls of 22 original saves;
inventory rerun, both archives unchanged. Nine synthetic
integration fixtures (five intended acceptances/four
rejections) passed prior #123 CLI baseline; new parser not
locally compiled. Tested script blob matched, Python
syntax passed. Verified #123 artifacts reran 332 structure,
184 PIG,32 object,14 Python and 13 integrated groups.
Previous private mutation matrices not rerun. Two SVGs and
math explanation in journal. Next check linked-door
opposite wall existence and active-list capacity/transition
consumers, then effects. No new writer authorization.

PR #125 merged; both CI workflows passed. Verified artifact
rerun 332 structure,184 PIG,32 object,14 Python and 14
integration groups. PR #126 checks actual opposite door
ownership for linked endpoints with geometry (retain actual
owned side in existing array even if the record used sentinel).
Reference/resource active count <=49 reserves the last slot
for WALL.C consumers; shape-only <=50 unchanged, conservative
not a proof of future list growth. No added retained memory.
22 originals inventoried again: six active entries total,
738 door walls, none linked. Archives unchanged. Nine new
fixtures passed old CLI baseline; new parser expects five
acceptances/four rejections. Local script blob verified;
new C source not locally compiled, CI pending. No previous
mutation rerun or new writer authorization. Next investigate
effect resource consumers and initial level context, while
keeping unresolved complete door transition semantics open.

PR #127 (Eclip research, #54): #126 both CI workflows
confirmed successful via GitHub; artifact local rerun remains pending.
The pinned EFFECTS.C, EFFECTS.H, BM.C/BM.H, PIGGY.C, STATE.C,
GAMESEQ.C, GAME.C and COLLIDE.C establish resource versus save-state
scope, shared texture/bitmap mapping, critical selection and
one-shot texture replacement. The read-only Eclip inventory passes
12 synthetic cases; matching reference PIG inspected once (24
occurrences, five matching, 55 effects, 46 destinations, 293 frame
references, zero diagnostic findings). Main private archive recovered,
hash unchanged. Correct packed TmapInfo stride to 26, combined
2+26; following offsets unchanged. Research journal and two SVGs
added. No C89 validation or new authorization. Next verify #126
artifact and derive narrow destination/frame duration/index checks,
then critical/destruction consumers with separate reachability
analysis; do not treat the inventory as a full PIG validator.

PR #127 merged; both final CI workflows passed. PR #128 checks
declared Eclips with at least one destination: physical wall/object
bounds, 1..30 frames, positive signed frame_time, current index
within declared frame count and actual bitmap indices (aggregate
maximum checked at existing bitmap directory read, inclusive of
built-in bitmap zero). Unused slots, unused frames and effects
without a destination are not checked by this rule; critical and
destruction reachability remain separate. One 130-byte temporary
record, no retained metadata or extra seek. Local C89 ASan/UBSan:
224 checks, zero failures. Independent synthetic 33 trials (15/18)
and private PIG 1207 trials (517/690) passed; five matching reference
occurrences, main archive unchanged. All five tested source/script
blobs verified. New CI pending; #126/#127 artifact local rerun and
earlier unrelated private matrices not repeated. No writer change.
Next investigate critical clip consumers and indirect frame safety,
then destruction and timing arithmetic.

PR #128 merged; both final CI workflows passed. PR #129 validates
potential one-hop critical alternate consumers (runtime current frame
and wall-effect paging range), including forward/backward references.
No recursion or cycle prohibition. Conservative declared target bound;
static no-destination targets only checked for consumed fields.
Temporary 60 bytes plus 120 unsigned ints, no retained growth or
extra seeks. C89 ASan/UBSan 273 checks passed; plain compiled reader
versus Python oracle: 31 synthetic and 1668 reference trials all
expected (19/12, 894/774), five matching occurrences, archive unchanged.
Sanitized matrix timed out; plain full matrix completed. Reference
has nine consumed links to seven targets, all with direct destinations.
Six tested blobs verified. Earlier matrices and local CI artifact
rerun pending; no writer change. Next examine destruction links in
COLLIDE.C and PAGING.C (texture, Vclip, Eclip), then Eclip timer
arithmetic and remaining initial level context.

PR #129 merged; both final CI workflows passed, including the
documentation follow-up with a separate cyclic-reference SVG.
PR #130 researches destruction consumers from COLLIDE.C, PAGING.C,
EFFECTS.C and FIREBALL.C: paging independently reads nonnegative
links, collision starts from TmapInfo and consumes dest_vclip
without a sentinel check, optionally claims a free one-shot Eclip
and preserves orientation bits when assigning secondary textures.
Read-only Python inventory: 14 synthetic cases passed, 37 wall
paging sources (9 texture,37 Vclip,9 Eclip links), nine potential
collision sources all with one-shot targets, zero findings; five
matching PIG occurrences, archive unchanged. Two local Git blobs
verified; direct checkout DNS still unavailable. Two new SVGs and
German journal. No C89 change or new authorization. Next implement
narrow paging prerequisites (separate actual texture/bitmap and
Vclip/Eclip range checks), then collision source reachability,
one-shot ownership, remaining resource consumers and timing.
No earlier artifact/mutation rerun or original game execution.

PR #130 merged; both final CI workflows passed. PR #131 validates
destruction paging references independently on declared wall
Eclips: declared texture ID and bitmap mapping, physical Vclip
ID and its frame bitmap maximum, declared Eclip ID and existing
paging maximum. Negative links skipped, no new object-only
rule. Temporary texture map (1600 bytes) and 70 unsigned-int
maxima, no retained growth or extra seeks. Local strict C89
UBSan shared reader matched independent oracle on 39 synthetic
(27/12) and 1092 reference trials (722/370), both before and
after read optimization; five matching PIG occurrences,
archive unchanged. Four tested source/script blobs verified.
New C89 regression fixture pending CI, not locally run. Earlier
artifact/mutation suites not rerun. Next derive actual collision
sources via TmapInfo and validate explosion / one-shot consumers
separately, then timers, sounds and remaining level context.
No writer change.

PR #131 merged; both final CI workflows passed. PR #132 checks
potential hit sources selected by declared TmapInfo links, including
texture zero when encoded orientation makes the secondary value
nonzero. For destructible sources require valid nonzero final texture,
source/final bitmap mappings, defined positive-lifetime explosion
Vclip and optional declared one-shot with nonzero declared wall
destination. No permanent EF_ONE_SHOT exemption. Temporary flags
and maxima, no extra seek or retained growth. Local C89 UBSan vs
#131 baseline and independent oracle: 60 synthetic (26/34), 3874
reference (1897/1977), five matching PIG occurrences, archive unchanged.
60 synthetic cases rerun after shared fixture sentinel correction.
New C regression cases and integrated fixture changes pending CI.
Earlier private matrices/artifacts not rerun. Next investigate
one-shot ownership and time consumers, sound and UV/bitmap safety,
and remaining initial level context. No new writer authorization.

PR #132 merged; both final CI workflows passed. PR #133 is
one-shot clock/ownership research. For normal initialized direct
clocks, positive duration and valid frame count already imply
safe subtraction, negative-only additions and bounded frame index.
No new rejection on raw PIG timer. Fresh one-shot completes when
cumulative processed time strictly exceeds n*d; completion only
once even with further wraps. Python 22376 loop comparisons plus
four explicit completion cases passed. Reference PIG: 46 direct
effects, seven distinct one-shot targets, d=72..16384, all raw
timers differ from d, none negative, worst normal-frame advances
183 per direct clip, one-shot n*d=32766..32768. Five fingerprint
matches, archive unchanged. Both script blobs and two locally
rendered SVGs matched GitHub. No C89 change, new authorization
or original-game execution. STATE.C restores saved secondary
textures after level reset without restoring Eclip ownership;
possible orphaned temporary texture is an open research question,
not an established defect or rejection criterion. Next investigate
actual level/save evidence and source semantics of restored
one-shot textures, sound consumers, UV/bitmap dimensions and
remaining level context. Earlier private matrices/artifacts
not rerun.

PR #133 merged; both final CI workflows passed. PR #134 follows
the one-shot restore question using the exact matched reference
corpus. The source-derived restore order remains confirmed.
Nine synthetic checks and 22 original saves (11 distinct RDLs,
50244 side records, 29952 candidate face observations). Seven
temporary texture roles, nine source/final pairs; six saved
temporary-role observations all unchanged from the original
level, including orientation bits. Zero newly observed temporary
assignments, four source-to-final candidates. Texture role alone
is not evidence of active ownership; no new rejection or repair.
Both archives unchanged. Reused scripts recovered from verified
#133 script ZIP; five script blobs and locally rendered SVG
checked. Direct Git DNS still unavailable. No C89 change, game
execution or earlier mutation rerun. Next investigate Eclip
sound consumers and their resource mapping; keep an actual
mid-animation save/restore game test open.

PR #134 merged; both final CI workflows passed. PR #135 studies Eclip
sound consumers and the separate logical/alternate/physical sound
mapping. Published DIGI.C routines are commented or stubbed; do not
claim retail driver equivalence. PIGGY.C low-memory scan makes
alternate values 250..254 out-of-table accesses; 255 intentionally
omits a sound. The reference aggregate results, sound directory
bounds and diagrams are in the format reference and journal.
28 synthetic checks passed; exact reference unchanged; both SVGs
rendered and script/SVG blobs checked. No private archive matrix
or retail game rerun, no C89 change or writer authorization.
Next derive narrow sound directory/whole-loader alternative-index
bounds, then UV/bitmap dimensions and remaining level context.
Keep the actual mid-animation and sound restore game tests open.

PR #135 merged; both CI workflows passed. PR #136 implements
whole-loader sound bounds in the shared C89 PIG reader: every
AltSounds slot is 0..249 or 255; DOS signed file size <= INT_MAX,
sound headers bounded after bitmap headers, nonnegative span
within payload and total lengths + 16 <= INT_MAX. No normal
mapping, active Eclip/Vclip sound-ID, data_length equality,
non-overlap, or zero-length rule. No retained metadata growth;
no sound payload reads. Strict C89/UBSan: 394 checks, zero
failures; independent baseline comparison 1289 synthetic
(775/514), allocation 2 (1/1), sparse 2 (1/1), reference 2537
(1447/1090). Earlier Eclip basic synthetic 33/33. One known PIG
unchanged, no previous private save/archive matrix or original
runtime rerun. Diagram rendered and blobs checked. No writer
authorization. Next clarify active sound references against
the retail translation rather than impose unused table
constraints, then UV/bitmap size/rotation access and remaining
initial level context.

PR #136 merged; both final CI workflows passed. Follow-up
research statically corroborates the Registered DOS EXE sound
translation and positional playback/stop paths. Normal and
alternate are distinct 250-byte tables; only alternate 255
omits playback. Positive translated values >=250 are outside
the physical 250-slot array, N..249 are unregistered but in
bounds (source NULL initialization, observed positional NULL
guard). Stop translates and compares but does not index samples.
Reference: ambient Eclip 3 s=121 -> p=42 / omitted; explosion
Vclip 3 s=157 -> p=60 / p=1, shared by nine destruction sources,
all source stop fields -1. 17 synthetic checks, 72 static
anchors in nine ranges passed; one matching EXE and five matching
PIG occurrences, archive unchanged. New script and rendered SVG
checked locally, direct checkout unavailable. No original game
execution, prior private matrices rerun, C89 change or new writer
authorization. Next implement narrowly justified active
logical/physical bounds (separate registered-record completeness),
then UV/bitmap dimensions, rotation access and remaining level
context. Keep actual mid-animation/sound restore game tests open.

PR #137 merged; both final CI workflows passed. PR #138 C89
implementation validates physical logical/translated sound bounds
for declared TmapInfo-linked Eclip ambient IDs and destructible
sources' Vclip IDs, both normal and low-memory. Negative signed
IDs translate to no sound; 255 omits only in the alternate table.
Unused normal mappings, unlinked/paging-only clip sound fields
and in-bounds unregistered physical slots are not rejected.
Retains #136 whole-loader checks. One extra 250-byte read, 320
temporary summary bytes, no retained growth or extra seeks.
Local strict C89/UBSan 463 checks (394 baseline), zero failures.
Independent old-reader plus oracle comparison: 4356 synthetic
(3752/604), 4231 reference (3490/741), five matching PIG occurrences,
archive unchanged. Existing synthetic Eclip 33/33 and #136
directory 1289/1289, allocation 2/2, sparse 2/2 with pre-#136
baseline passed. Diagram rendered; no earlier private save/archive
matrix rerun, no original-game playback or writer change.
Next UV/bitmap size and rotation access, remaining initial level
context. Keep actual mid-animation/sound restore testing and
other sound-consumer/completeness questions open.

PR #138 merged; both final CI workflows passed. PR #139 UV /
wall bitmap research: published DOS source scales signed RDL
UV q to 16.16 by *32 then by *64, representable for all int16 q;
affine texels wrap modulo 64, no [0,1] rejection. Four top-texture
orientations are 64x64 bijections; merge and texture-specific RLE
expansion assume 64x64. Bitmap zero is built-in, low-memory bitmap
xlat is one hop, 1800 uint16 entries before directory. 1555 bitmap
records, 998 64x64, 557 other dimensions; all basic spans bounded.
765 distinct potential wall bitmap IDs, 592 low-memory targets,
all registered 64x64. Five matched PIG/HOG roots, two distinct
HOGs, 30 distinct RDLs, 58502 stored UVL faces, 56932 outside
unit interval; 8243 nonzero overlays across all four orientations.
Archive unchanged; no private saves read. 65536 coordinate tests,
four 4096-coordinate bijections, six dimension/translation and
eleven header/candidate checks plus compiled-face/corner checks.
Two rendered SVGs (including chat UV sketch). No C89, writer,
full game execution or EXE reanalysis. Next bitmap header/basic
span bounds and 64x64 wall-candidate/one-hop xlat prerequisites;
separate bounded RLE row validation and other resource consumers.
Do not infer full perspective/light arithmetic safety, all active
levels or complete validation from the static inventory.

### PR #140 — D1 bitmap bounds (2026-12-15)

[PR #140](https://github.com/ixylon88/DescentMaster-Revival/pull/140)
implements #139's wall dimension and basic bitmap-span prerequisites
in shared C89. Every declared header: width from dflags bit 7, raw
width*height or RLE size word bounded within shared file payload.
Potential wall ID set from declared texture mappings, direct wall
Eclip frames, runtime critical alternates (all advancing frames
or static current frame). One-hop low-memory xlat for nonzero
original IDs only; original and translated positive wall IDs must
be registered and exactly 64x64. Bitmap zero is built-in. Paging-only
and unrelated object/sprite bitmaps do not gain a wall shape rule.
Temporary bitsets, no retained metadata growth, no writer/UV change,
no compressed row read. Local C89/UBSan 565/565; differential
302 synthetic + 730 reference, metadata output unchanged on accepted
cases; five fingerprint matches, source archive unchanged. Previously
established synthetic Eclip and sound tests rerun successfully.
No Windows build, original game execution, or full private save
matrix locally. Reusable oracle, tested blob hashes, and rendered SVG
in tools/readme, format notes and German technical journal.

Next: **RLE row-boundary analysis** in the pinned DOS RLE and paging
consumers, including row-length table, end marker, tokens and
decoded row width; establish actual reference inventory and
synthetic counterexamples before expanding C89. Do not conflate
bounded size words with valid compressed data or cache capacity.

### PR #141 — D1 RLE row grammar research (2026-12-15)

[PR #141](https://github.com/ixylon88/DescentMaster-Revival/pull/141)
derives and verifies the exact DOS producer layout: signed LE32
total z, h one-byte encoded row lengths L[i], rows concatenated,
z=4+h+sum(L[i]); each nonempty encoded row has a final E0
token, literals 00–DF, repetitions E1–FF followed by any value
(including E0), counts 1–31. Each row produces exactly w pixels.
Texture expansion uses independent input row offsets and
unbounded marker-based decoding, hence #140 file-span bounds
alone are insufficient. No canonical-compression or z<=raw
decoder requirement. RLE structural model does not invent a
new blanket positive dimension rule; no zero dimensions seen
among reference RLE records. Max theoretical block extent 65284.

Local Python audit: all 1472 RLE bitmaps and 85020 rows pass;
924 64x64 RLE, 548 other dimensions, 696 normal/528 low-memory
wall target RLE; 83 raw excluded. Compressed 2755893 vs 5858546
raw-equivalent bytes (52.96% saving). Five identical PIG matches,
archive unchanged. Synthetic grammar comparisons 77130, literal
256, count/value 7936, generated rows 1024 with three comparisons
each, 8 positive/15 negative blocks. Reusable diagnostic and
rendered SVG, detailed source links in format notes and German
research journal. No C89/writer change, retail game runtime or
complete private save matrix.

Next: implement the researched row consistency predicate in
shared C89, after #140's bounded size word. Read h-byte length
table then rows sequentially within z, checking each terminal
marker and width without expanding pixels. Use fixed small
scratch arrays (h and L <=255) and checked arithmetic; no
retained metadata growth. Update synthetic fixtures that had
placeholder RLE size words without encoded rows, add positive
and negative C tests, compare old/new with independent Python
model on temporary reference mutations. Cache lifecycle and
unrelated consumers remain separate.

### PR #142 — streamed D1 C89 RLE validation (2026-12-15)

[PR #142](https://github.com/ixylon88/DescentMaster-Revival/pull/142)
implements #141's exact row predicate after the #140 size-word
bounds. Read h one-byte lengths, require every row length
positive and table sum exactly the remaining block size; then
read each row in sequence, count pixels without expanding,
bound every run operand, require E0 at the final token position
and exactly w output pixels. Temporary 255-byte table and
255-byte row only (510 extra scratch bytes + scalars); no
extra seeks, no retained metadata or writer change. Noncanonical,
larger-than-raw, structurally valid zero-dimensional non-wall
cases accepted as modeled; wall IDs still exactly 64x64.
Additional logical reads for reference: 2750005 bytes.
New standalone intuitive SVG (16 pixels / 3 runs / 0xE8 bitfield)
before technical 8x2 SVG in journal; both examples tested.

C89/UBSan 603/603. Differential vs #141: 426 synthetic + 705
reference; combined bitmap/RLE vs #139: 302 synthetic + 730
reference. Accepted diagnostic stdout unchanged, all expected
negative cases rejected, five matched PIG occurrences per run,
archive unchanged. Earlier synthetic Eclip/sound checks pass.
No local DOS/Win16/Windows build, complete private save matrix
or original game run; CI tracked separately.

Next: continue the source-derived D1 resource-consumer work,
starting with reviewing the remaining bitmap consumers and
paging/cache assumptions (including object bitmap references
and translation). Establish reference inventory and independently
validated bounds before adding rules; do not infer safety of
all caches/models/levels from RLE row validation. Consult #54
and the earlier outstanding resource/position prerequisites.

### PR #143 — D1 model texture indirection and cache research (2026-12-15)

[PR #143](https://github.com/ixylon88/DescentMaster-Revival/pull/143)
documents model bitmap references following #142; no reader
or writer changes. Model descriptor +730 count (u8), +731
first (u16), +733 simpler model (u8). Fixed tail T+840
ObjBitmaps[210], T+1260 ObjBitmapPtrs[210], both uint16;
T = 61754 + 734*M + sum(model payload bytes), D = T+6640.
Normal renderer/morph use ObjBitmaps[ObjBitmapPtrs[first+i]].
Slice count <= 50, bounds checked by subtraction, zero
count ignores first, only consumed pointers require <210
and corresponding registered bitmap IDs. Eclip destination
is an ObjBitmaps slot. Mark all potential initial/direct/
critical substitute IDs of consumed slots; 64x64 original
and one-hop low-memory targets, as with wall candidates.
No blanket checks on unused entries or global xlat
idempotence. Reference: 78 models, 171 consumed pointers,
152 object entries; 122 normal and 92 low-memory candidate
IDs, additional 14 network candidates, all 64x64.
Combined wall/object union including network 898/695.
456 nonidentity registered xlat entries, all positive,
same dimensions, fixed-point targets. Per-model stored
byte bound in reference 20480 in either mode; conditional
two-pass bound 832400 vs 2 MiB, not a lifecycle proof.
41 synthetic checks; five identical fingerprint-matched
PIG occurrences, archive unchanged; rendered SVG.
Source links, exact local blobs and commands in format
notes, research journal and tools README.

Next: implement normal model slices and consumed object
Eclip candidate bounds in shared C89. Record used pointer
slots during the model descriptor scan; after bounded
fixed tail location, resolve through two fixed tables /
bitsets. Add original IDs to existing wall candidate
bitset (generalize its name as appropriate); bounded
reread of Eclips to mark direct and appropriate critical
frames for consumed ObjBitmaps entries, then use the
existing one-hop shape and raw/RLE extent predicates.
No writer changes or permanent metadata growth. Test
zero-count first sentinel, used vs unused p/o, count 50/51,
offset 209/210, shared slots, ID zero, bad ID, direct and
critical substitutions, one-hop targets and 64x64 shape.
Adjust synthetic fixtures and differential oracle as
needed; run strict C89/UBSan and reference mutation tests.

Keep optional network path separate: First_multi at
T+2928, 14 consecutive pointer slots, absent sentinel -1
does not imply network safety; ship list six, simpler
links target+1, object override list ten. Validate these
and POF command operands / LOD compatibility as follow-up
increments. Do not claim complete paging/cache lifetime
or full #54 save validity. No platform build, game run
or private save matrix in this research.

### PR #144 — C89 normal model texture bounds (2026-12-15)

[PR #144](https://github.com/ixylon88/DescentMaster-Revival/pull/144)
implements #143's normal slice/indirection/texture checks.
Mark used pointer slots (27 bytes) in descriptor scan,
require exact 6640-byte tail, resolve used ObjBitmapPtrs
through a single reused 420-byte read buffer and used
ObjBitmaps bitset (27 bytes). Mark initial bitmap IDs.
Reread declared Eclips and only selected critical target
clips (8-byte bitset), add normal/direct/critical IDs
to the former wall candidate set; existing one-hop
translation, 64x64 directory shape and raw/RLE checks
cover the union. No new public metadata, no writer change.
Unused table positions, empty-list first sentinel and
bitmap zero preserved. No optional network validation.
C89/UBSan 735 checks (base 603), 456 synthetic (343/113)
and 1503 reference (908/595) differential outcomes vs
merged #143 and independent Python model; all 78 model
descriptors covered, identical accepted diagnostic output.
Five fingerprint matches, archive unchanged. Earlier
synthetic Eclip/sound/bitmap/RLE regressions passed.

Next: research actual polygon model payload commands
(POF/interpreter opcodes, operand lengths and bounds,
texture-list indices, subobject offsets and control flow),
including reference inventory and valid synthetic cases.
Keep simpler-model links and compatibility with alternate
lists (network six, object override ten), optional
network pointer ranges, and full paging/cache lifecycle as
separate source-derived prerequisites. Do not infer runtime
validity from model texture metadata alone. No local DOS/
Win16/Windows build, original game run or full private
save matrix; #54 remains open.

### PR #145 (documentation follow-up) — D1 polygon command stream research (2026-12-15)

[PR #145 (documentation follow-up)](https://github.com/ixylon88/DescentMaster-Revival/pull/145)
documents the research merged in #145, following #144, with a read-only decoder and graph/definition
inventory. Nine uint16 opcodes (0..8), all size formulas
and operand offsets in the PIG format notes. Descriptor
+12 contains ten signed int32 payload-relative offsets
(only declared n_models consumed); full root byte zero
is independent. SORTNORM calls both forward relative
targets, then continuation; SUBCALL calls a child with
instance context then resumes; EOF returns. Positive
offset/size -> acyclic graph, but repeated calls can
multiply execution cost. Decode each reachable start
once, check nonoverlap, allow unused gaps. Physical
normal point array 1000, polygon pointers 25 (debug
stricter), animation angles 10, local texture list
already <=50. Check zero/out-of-range counts and
use checked subtraction; don't infer limits from
fingerprint sample alone. Must-define summary (R,D)
composes both sort orders, distinguishes required
incoming indices from those defined in list.

Registered 1.5: 78 models, 187 separate roots, 6491
unique commands, 397170/397544 decoded bytes, 187
two-byte gaps. 23 root[0] !=0; 43/109 SUBCALL targets
are SORTNORM wrappers, all reach matching separate root.
All root summaries require no incoming definitions.
Maximum 32 nested calls, 4 nested SUBCALL contexts at
whole root, 0 at separate roots, 457 executed commands,
31168 payload bytes, 407 point definition end, 10 polygon
vertices. Instance stack five with outer caller already
using one (two in separate draw). GLOW six, all zero;
caller scalar and pending-index use still separate.
Morph capacity 200, eight root definitions exceed it;
18 hypothetical final extra UV reads for morph fans
would cross payload end. Not evidence those models are
morphed; no new global constraint. 76 synthetic checks,
five reference fingerprint matches, archive unchanged;
diagram tested/rendered. No C89 changes, original game
execution, local platform builds or private save matrix.

Next: bounded C89 normal command decoder and offset/graph
walk, testing all opcode lengths, count/physical/local
index bounds, root/relative/continuation ranges, overlapping
spans, EOF, separate entries, both SORT branches.
Resolve a bounded work/stack/memory policy without
unbounded recursion or unchecked allocations. Keep
must-define, glow/instance consumer context, morph,
LOD/network/override, actual transforms and geometry
separate where needed. Earlier #54 prerequisites remain.


### C89 normal polygon command structure (following #145/#146, 2026-12-15)

Shared reader now checks the reachable command graph of each
normal model payload, after exact descriptor/payload/tail
boundary established. Revisit 53 descriptor bytes per model;
initialize byte zero and declared root entries. Descending
sorted deduplicated 128-offset worklist, pop smallest;
all edges advance, so track last exclusive end to reject
overlap without recursion or a model-sized allocation.
All nine normal opcode lengths, physical point/count
(1000), polygon (25), local texture and physical angle (10)
bounds, forward call/continuation ranges and EOF checked.
Unknown opcodes rejected; unreachable padding permitted.
65536 distinct-command limit and 128 pending-offset limit
are conservative validator policies, not original format
capacities (retail maxima 457 / 17). 644 extra array bytes
on 32-bit long, plus scalars; no retained metadata/writer change.

871 C89/UBSan checks, zero failures. Differential vs #146:
257 synthetic (90/167), 4 policy-boundary (2/2), 2513
fingerprinted reference trials (812/1701), unchanged accepted
stdout, five matching archive entries and unchanged SHA-256.
All nine opcodes synthetically; all declared roots of all 78
reference models plus representative operands/boundary changes.
Earlier synthetic regression matrices passed. Reproducible
commands and exact blobs in tools README; scope and algorithm
in format notes and German journal.
No platform build, original game run or full private save
matrix; #54 remains open.

Next: bounded normal must-define analysis using the earlier
R,D bitset summaries and both SORT orders. Research memory
and reread/work tradeoffs (125 bytes per point set), avoid
recursively expanding shared calls; test standalone entry
requirements and explicit limits separately before gating.
Keep GLOW consumption, instance/recursion runtime stack
budget, morph eligibility, LOD/alternate texture lists,
network, geometry and cache lifecycle independent.


### [PR #148](https://github.com/ixylon88/DescentMaster-Revival/pull/148) — Normal point must-define flow (2026-12-15)

Extends #147 before model texture tail checks. Reuses decoder,
records byte zero/declared roots/call targets and incoming use
counts in ascending structural sweep (including continuation
into an entry). Summarize each entry descending; scan its own
instructions forward, compose any higher-address child or suffix
from cached summary. R,D 125-byte bitsets; sequential composition
R |= child.R & ~D, D |= child.D. Both SORT orders reduce to union
of child R and D before composition. Root requirements empty.
Reference-count summary slots are released after last consumer;
empty summary shared for free. No recursive trace expansion;
each command decoded at most twice. No writer/public metadata
change. Single bounded reused heap allocation (~11 KiB on
32-bit-long ABI) with 256 entries / 32 nonempty live summaries,
retail maxima 115/14. Validation policies, not format limits;
allocation/capacity failure rejects. Previous 128/65536 limits
unchanged. Independent entries may not rely on stale points;
this is not transform or visibility correctness.

974 C89/UBSan checks vs 871 baseline, zero failures.
356 synthetic (103/253), 305 generated DAG/shared-call/policy
cases (107/198), 2513 reference (776/1737), unchanged accepted
stdout. All 300 generated cases additionally checked by direct
both-order execution. Five fingerprint matches, unchanged
archive. Earlier synthetic regression matrices passed. Figure
of both SORT orders in German journal; reproduction/blob IDs
in tools README. No local platform build, runtime original
game or full private save matrix. #54 still open.

Next: normal interpreter runtime cost and SUBCALL instance
depth analysis (whole entry has one external context; separate
draw has two). Reuse the segmented summary approach if suitable;
distinguish unique commands from possibly exponential executed
commands and interpreter recursion from the five-entry instance
stack. Establish caller-specific GLOW consumption including
pending state across visibility-dependent draws, not a blanket
index restriction. After those, handle actual morph eligibility,
LOD/overrides/network, geometric consistency and cache lifecycle.


### [PR #149](https://github.com/ixylon88/DescentMaster-Revival/pull/149) — Normal polygon execution / instance budgets (2026-12-15)

Extends #148's reverse entry summaries with C (expanded opcode
visits, including EOF), H (nested interpreter calls), I
(nested SUBCALL instance contexts). Every call occurrence adds
its cost even if the target is shared; siblings return so
depths use maxima, not sums. A tail continuation adds its cost
but no stack depth. SORTNORM adds one call and no instance,
SUBCALL adds one call and one instance to its child's depths.
Reject before overflowing via checked subtraction, no new
payload reads or recursion. Policies: C <= 65536, H <= 64 per
entry (not hardware stack / POF format limits). Physical DOS
instance stack 5, normal caller consumes one for whole model
and two for separate entry, so I <= 4 / <= 3. Full/separate
root bits independent including alias byte zero. Context
assumptions limited to normal draw_polygon_model; not arbitrary
outer calls, morph or total per-frame work. Metadata/writer
unchanged. Store scalar metrics in entry table even if point
sets empty; fixed heap estimate 12132 bytes on 32-bit-long /
4-byte alignment (+1024 from #148).

1007 C89/UBSan checks vs 974 baseline. Synthetic 461 (138/323),
316 generated/boundary (119/197), 2513 reference (767/1746),
9 additional rejected reference mutations. Max C/H/I whole
457/32/4, separate 457/32/0. 300 generated small DAGs compared
against independent direct traces and per-command Python
summaries. Large doubled calls not expanded; 65536/65537
with only 32/33 distinct instructions, 64/65 nesting, instance
caller budgets and tail/alias/shared suffix checks. Five
fingerprint matches and unchanged archive, accepted stdout
identical, older synthetic regression matrices passed.
Diagram, source links and reproducible blob IDs in docs.
No local platform builds, original game runtime/full private
save matrix, #54 remains open.

Next: GLOW caller/state research; inspect original normal
draw calls (scalar pointer vs NULL / other contexts), GLOW's
pending index, signed sentinel and conditional textured-polygon
consumption/reset, effects of both SORT orders, shared SUBCALL
global state without restoring pending value, repeated draws and
independent entry initialization. Derive a conservative
potential-consumption predicate rather than globally requiring
all GLOW operands to be zero. Then handle actual morph eligibility,
LOD/alternate lists/network, geometry and cache lifecycle.


### [PR #150](https://github.com/ixylon88/DescentMaster-Revival/pull/150) — Normal scalar GLOW pending flow (2026-12-15)

Rechecked pinned INTERP.ASM, OBJECT.C, POLYOBJ.C. Fresh normal
entry initializes signed dword -1, NULL glow pointer ignores
GLOW. Encoded GLOW operand unsigned 16-bit zero-extended:
0xffff is 65535, not sentinel. The normal object caller supplies
one fix scalar including cloak/override/inner draws. Only a
facing TMAPPOLY reads pending index and resets it; skipping
preserves state, flat/rod/points don't consume. SUBCALL shares
global pending; SORT both orders, a tail continuation is not a
fresh draw. Surface light override (thrust/speed) not emitted
light; original lighting arithmetic documented.

Extend #148/#149 entry summaries with relation on N (off),
Z (zero), B (nonzero) plus absorbing E (unsafe read). Three
byte masks. Sequential relational composition, SORT both
orders union after composition, shared calls and suffixes
preserve state. Each independent root starts in N and may
not reach E. Nonzero unused or overwritten index accepted;
conservative scalar-caller and independent facing assumptions
for all models, not geometry or actual caller proof. No
extra graph read pass, two more logical bytes per GLOW operand
(12 retail), +1024 fixed heap bytes at 32-bit-long alignment,
workspace estimate 13156, no writer/public metadata change.

1132 C89/UBSan vs 1007 baseline, zero failures. 507 synthetic
(151/356), 369 generated/targeted (205/164), 30 direct reference
GLOW operand mutations (6/24), 2513 general reference
(763/1750; four additional rejection cases). 350 small generated
graphs also executed directly with concrete operands, both
sort orders/facing choices and NULL caller. Six GLOW opcodes
in three reference models, all zero. Three whole/four separate
entries can leave zero pending at EOF. All original models pass;
five archive matches, unchanged archive SHA-256/accepted stdout.
Older synthetic regressions passed, diagram inspected, exact
sources/tests in tools README. #54 open; no original game run,
platform build or full private save matrix.

Next: morph consumer eligibility and its separate opcode
handlers. Start with MORPH.C, materialization centers,
boss/robot creation and every morph-start caller, mapping
actual eligible model IDs and reachable separate entries in
fingerprint-matched resources. The #145 inventory found eight
root definitions beyond 200 morph points and 18 hypothetical
fan UV reads beyond a payload, but do not globally reject
normal models. Establish activated producer/consumer constraints,
morph point ranges, extra index/UV fetches, shared handler
context (morph does not initialize normal GLOW globals or
use normal TMAPPOLY), and actual candidate references before
any new C89 gate. LOD/overrides/optional network, geometry
and cache lifecycle remain separate.



### [PR #151](https://github.com/ixylon88/DescentMaster-Revival/pull/151) — D1 morph consumer eligibility (2026-12-15, research)

Pinned MORPH.C/H, FUELCEN.C/H, AI.C, INTERP.ASM, STATE.C,
GAMESAVE.C, BM.C. Five slots of 200 morph vectors/deltas/timers.
Root starts first, descendants start after parent completion,
completed parts remain visible. Initial point definition must
be nonempty, original assert exclusive end < 200 vs physical
<= 200. Draw uses each declared root and passes alternate base
root.first; every encountered point-definition handler uses
that same source base independently of destination. Shared
SUBCALL/SORT handlers; alternate TMAPPOLY does not consume
GLOW; save finalizes live morph objects. No runtime traces.

All 24 declared robots -> 24 distinct candidate models,
124 roots, max exclusive end 160. Five matching PIG roots
paired with two distinct HOGs, 30 distinct RDLs v1/game v25,
79 matcen records. 18 robot types in flags include all 13
boss gate types, 94 model roots, max end 142. All 187
separate entries across 78 models start with point definition,
rooted parent trees, no overlap, no later point definition
or nested SUBCALL. Eight root ends > 200 all in non-robot
models 40/42/43/44/45. Historical unused final U/V pair
read crosses model extent at 18 hypothetical fan sites,
5 among declared robot models (7,14,18,24,34), 4 among
factory/boss candidates (14,18,24,34), up to 4 bytes beyond
payload. Not corrupt UV operands; do not require extra
padding or reject unmodified reference for this. No additional
GLOW or rods reachable from robot separate roots.
51 synthetic inspector checks plus 76 polygon, 41 object
bitmap and wall bitmap self-tests; five fingerprint matches
and unchanged archive. Two rendered figures plus source/
tool blobs in docs. No C89 change or local platform/game run.

Next: bounded candidate-only producer/consumer constraints,
root point source and destination, parent tree and instance
depth (separate tree draws consume contexts before any
shared SUBCALL). Keep unused final UV reads diagnostic and
don't restrict the normal 1000-point table to 200. Need
conservative custom-level robot set, not only the 18 observed
factory/boss candidates. Demo/network/other callers, LOD,
override, geometry and cache lifecycle remain independent.
#54 open.



### [PR #152](https://github.com/ixylon88/DescentMaster-Revival/pull/152) — Candidate-only C89 morph validation (2026-12-15)

Every declared robot (including zero guns and custom level
potential) contributes minimum one to the existing required
submodels array. Both physical and declared model indices
checked; unused slots/lists still ignored. Nonzero required
marks candidate, so no new per-model storage. After normal
validation require nonempty initial root point definitions,
disjoint [first,first+count) ranges within 200 (physical
exclusive end <=200, not strict debug assertion <200).
Every alternate definition reads from root.first; ensure
largest reachable point-definition count M <= root.count
even for a later destination outside the 200 range. M is
max-composed in already-existing reverse entry summaries for
local/call/SORT/suffix; saturate 201, one byte in existing
entry padding. Normal rotated table remains 1000. Candidate
root parent not a declared node; every chain reaches zero
within object+tree+SUBCALL instance budget 1+d+I<=5. Use
existing I summary; root-specific, no recursive expansion.
25-byte local occupancy bitmap; 10 descriptor parent bytes
per candidate plus <=8 header bytes per root (<=1232 logical
bytes reference), no full extra pass or heap increase on
usual 32-bit-long alignment. Historical unused UV fan reads
not a format gate; numeric lighting/geometry not proved.

1203 strict C89/UBSan checks vs 1132 baseline; all pass.
Prior robot fixture replaced with valid disjoint synthetic
point roots; normal-only fixture no robots. Tightened
zero-gun model and non-gun parent chain expectations.
Independent set/command oracle plus merged baseline:
507 normal-only (151/356), 61 targeted (31/30), 400
generated (110/290), 1728 targeted reference (419/1309),
2513 general reference (496/2017; 267 additional rejections
vs #150). Accepted stdout identical, all 78 reference models
pass, 5 fingerprint matches unchanged archive. Historical
synthetic object bitmap/Eclip/RLE/bitmap/sound/active sound
matrices matched. Figure checked. Tools README gives exact
blobs and commands. No platform builds, actual original game
run or full save matrix, no public metadata/writer change.
#54 open.

Next: actual normal LOD (simpler_model links, choice/iteration,
threshold/size/lifetime) and alternate texture-list callers
(texture override, inner weapon and multiplayer contexts)
before new gates. Keep demo/network, geometry/numeric
bounds and cache lifecycle separate.


CI follow-up in #152: the initial Linux integration fixture
declared robots pointing at an EOF-only model. Updated
verify_d1_streaming_positions.py to emit real synthetic
point-root streams and actual descriptor lengths; saved-model
test now exposes a fourth real root instead of aliases.
Two negative integrated resource probes for EOF root and
self-parent root. Entire failed GCC/C89 core workflow step
replayed locally to last test, exit zero (95 exact reconstructed
source/dependency files, only test script changed). No core
rule weakened. See tools README for blob/test reproduction.


### [PR #153](https://github.com/ixylon88/DescentMaster-Revival/pull/153) — Normal LOD and alternate lists (2026-12-15, research)

Pinned POLYOBJ.C/H, BMREAD.C, BM.C, POINTS.ASM,
MATRIX.ASM, MENU.C, OBJECT.C, MULTI.C/H, WEAPON.H,
LASER.C, GAMESAVE.C and STATE.C. Packed radius +726,
link +733 (target+1, zero absent). Normal whole model
selects while scaled-view depth > k*s*current radius,
k starts at 1 per draw, scales 2/4/8/16/50 (initial 5).
Nonzero subobject flags bypass LOD; selection changes
local descriptor only, not saved ID/size; payloads already
loaded. Selected normal texture slice, or selected count
into caller-owned list: override ten slots but only base
count initialized; network six with seven replacement
pairs. Override bypasses inner/cloak; inner separately
drawn on quick distance < 2*s; same alternate pointer.
Restore resets alt_textures to -1. Nonpolygon inactive
weapon bytes not interchangeable with consumed saved
polygon weapon refs.

78 models, 24 edges (20 two-model and 4 three-model
suffixes), max chain 3. All links forward, all radii
positive; 14 edges grow radius, all shrink payload, 13
change root count, textures 8 decrease/16 equal/0 grow.
All threshold products fit; max raw at scale 50 22710100.
Four 3-step chains 46/50/54/58 start, raw thresholds
931704/1863232 at scale 8. Ship 43→44 both six,
same normal initial bitmap prefix; network first 156.
16 declared polygon weapons, eight inner refs, those
models zero textures; nonpolygon slot 7 raw 0/0/0.
34 synthetic checks, five matching PIG occurrences,
unchanged archive; 41 object bitmap, 76 polygon, 51
morph plus wall bitmap self-tests passed. Exact source
and tested tool blobs in README; inspected SVG. No C89
change, game test or platform build.

Next: C89 bounded graph selection safety (declared
range, acyclic links, signed 32-bit threshold product
for every possible start with k*50, considering only
linked sources); do not require forward IDs, globally
decreasing radius, count or payload. Then caller-specific
save override compatibility and inner weapon references
with actual saved type/render predicate; optional network
separately. Coordinate numeric safety, cache lifecycle,
other variant formats and full save matrix remain open.
#54 open.


### [PR #154](https://github.com/ixylon88/DescentMaster-Revival/pull/154) — C89 normal LOD chain safety (2026-12-15)

Packed +726..733 in existing descriptor scan. Two byte
arrays (85 link bytes, 85 stage limits), five extra byte
reads per model (390 reference), 175 extra local array
bytes incl trailer growth, no heap or metadata change.
For linked positive radius limit=min(84,(2147483647/50)/r),
zero gets 84, signed-negative raw gets zero; terminal
radius ignored. For every declared starting ID walk
one-based links until zero, requiring link<=N, k<N,
k<=limit for each consumed edge. Nonrecursive; no global
forward order, monotone radius/texture/payload restriction
or radius geometry claim. 85 nodes at most 84 transitions
per start, max valid-chain aggregate 3570. All s<=50
and k*50<=4200 (even 16-bit int); no risky multiplication.

1265 strict C89/UBSan checks vs baseline 1203, zero failed.
Independent topological oracle calculates longest incoming
path, exact arbitrary-precision products, composed with
merged baseline: 483 focused/generated (195/288);
507 normal polygon (151/356); 1193 targeted reference
(784/409); 2513 general reference (496/2017, unchanged
from #152). 4696 total comparisons, unchanged accepted
stdout, five matching occurrences, unchanged archive;
all 78 reference models pass. 6 added integrated resource
cases (2 pass, 4 status 8 PIG metadata/offset zero/cleared
counters and input bytes unchanged), all 15 streaming
position test groups passed. Figure rendered and checked.
Exact baseline, local dependency and tool blobs in README.
No local platform builds, original gameplay or full save
matrix; no writer or public metadata change. #54 open.

Next: caller-specific saved texture override (ten physical
slots, only base count initialized, selected LOD counts,
override bitmap/translation candidates); then inner weapon
refs with actual saved type/render predicate. Optional
network, numeric geometry/depth and cache lifecycle remain
separate.

<a name="pr-155"></a>

### [PR #155](https://github.com/ixylon88/DescentMaster-Revival/pull/155) — Saved normal polygon override / part mask (2026-12-15)

Following merged PR #154. See [format notes](file-formats/D1_OVERRIDE_VALIDATION.md), [research journal continuation](research/DESCENT_TECHNIK_UND_MATHEMATIK.md#pr-155) and [reproduction instructions](../modern/tools/D1_OVERRIDE_VALIDATION.md).

Restored the locally retained override increment and reran
from exact merged #154 baseline 48f5339b56ea9b196359cdd6c6c9263286f8d6f8.
Live RT_POLYOBJ mask +252 fits declared submodels; +256
override -1 or declared texture (zero valid). On active
override require base count <=10; mask zero additionally
requires every LOD successor count <= base count. Valid
nonzero mask bypasses LOD. Conservative over all successors,
no global ordinary-list monotonicity, no new gate for unused
slots/inactive render union. Existing wall/Eclip candidate
and low-memory bitmap validation reused. Add one temporary
85-byte count array and one retained mode byte per model;
reuse the descriptor and LOD walks. Internal metadata ABI
and ctypes layout updated together; no new heap/read or writer.

Strict C89/UBSan: 1282 PIG and 64 resource checks (baseline
1265/52), zero failures. 12230 synthetic record comparisons
(3192/9038) and 23796 reference comparisons (8593/15203).
Five matching PIG occurrences, 78 models allow both modes;
15 distinct same-directory v7 saves, 661 original normal
polygon records accepted, nine active overrides. All masks
zero. Candidate sets 765 normal/592 low-memory, in range
64x64. Archive unchanged; dying/dead links inventoried only.
12 new integrated cases and all 16 streaming groups passed;
14 saved-model Python self-tests passed. Report, diagram,
format notes, reproduction and tested blobs updated.
No full private save matrix, original gameplay, local
platform builds or authorization change. CI tracked
separately. #54 open.

Next: actual saved normal polygon weapon inner model
reference (weapon type, render, override branch and
nonnegative inner ID), including nonzero mask compatibility
and its own LOD. Distinguish nominal producer from saved
consumer, later model transitions/dying/dead references,
optional network, numeric geometry/depth, cache lifecycle.

<a name="pr-156"></a>

### PR #156 — Saved polygon weapon inner-model validation (2026-12-15)

The #155 PR is merged
with both CI workflows passing.

- The existing weapon scan retains signed-byte raw inner model
  (+2), 30 additional logical metadata bytes. No new resource
  reads or heap. Actual live OBJ_WEAPON / RT_POLYOBJ with no
  override and raw inner <128 may draw the inner model
  regardless of nominal Weapon_info.render_type. Negative
  raw values skip that draw. Zero is active.
- Use the shared model/part-mask predicate for the outer and
  inner; a zero mask allows independent, already checked LOD
  chains and normal lists. A nonzero mask bypasses each LOD
  chain. Restore resets network alternate selectors; optional
  network and subsequent changes are not checked here.
- Strict C89/UBSan: 1297 PIG and 85 resource checks, no failure.
  70258 differential trials (55935 synthetic, 1219 reference
  record, 13104 reference PIG mutations), 4430 additional
  expected rejections. All 661 original polygon records pass;
  one polygon weapon, zero original potential inner draws,
  so actual positive inner coverage is via disposable
  synthetic/resource cases. Original archive unchanged.
  Previous 36026 #155 comparison outcomes unchanged.
  14 new integrated cases, 17 streaming groups and 14 Python
  self-tests pass. No local platform or original game run,
  no complete personal save matrix or writer authorization.
- [Format notes](file-formats/D1_INNER_WEAPON_VALIDATION.md),
  [German research continuation](research/DESCENT_TECHNIK_UND_MATHEMATIK.md#pr-156),
  [reproduction](../modern/tools/D1_INNER_WEAPON_VALIDATION.md).

Next: later model replacements including dying/dead tables
and their actual callers, saved-mask/override capacities
when the starting model changes; independent producer
weapon initialization. Network, numeric coordinate/lighting
safety, cache lifecycle, full write gate and original-game
tests remain open (#54).

<a name="pr-157"></a>

### PR #157 — Dying/dead model table bounds (2026-12-15)

#156 merged with both CI workflows passing.

- At the fixed PIG tail, validate both signed 32-bit replacement
  tables for declared model slots only: -1 or a declared ID, zero
  included. Do not follow chains or interpret unused source slots.
  8N additional logical input bytes, four-byte scratch buffer,
  unchanged metadata layout and no new allocation or file pass.
- Old model texture/translation table boundaries remain unchanged.
  Invalid entries fail closed via the existing PIG metadata
  diagnostic, with cleared reader output.
- The actual model switch is caller-dependent: explosion chooses
  Dying[current] and resets the parent part mask to 1 only when
  multiple roots exist. Dead[current] retains the mask and override.
  Immediate failures can bypass dying selection; saved delayed
  explosion stages can invoke deletion against a target, including
  a render-union access without a renderer guard.
- C89/UBSan: 1351 PIG and 85 resource checks pass; 5135 differential
  trials (4788 synthetic, 347 reference, 876 additional expected
  rejections), exact accepted metadata and unchanged inputs.
  Five matching installations share one reference PIG; 78 declared
  models, one dying and two dead references. 18 integrated streaming
  groups, including 12 new cases, pass. Original archive unchanged.
  No original-game/Windows execution or write authorization.
- [Format notes](file-formats/D1_MODEL_REPLACEMENT_VALIDATION.md),
  [German research continuation](research/DESCENT_TECHNIK_UND_MATHEMATIK.md#pr-157),
  [reproduction](../modern/tools/D1_MODEL_REPLACEMENT_VALIDATION.md).

Next: caller-specific transition and target checks, preserving the
distinction between dead-only and dying-then-dead paths, including
mask/override, debris and nonpolygon target-union concerns. Other
model producers, network, numeric safety, cache lifecycle, full
write gate and original-game tests remain open (#54).

<a name="pr-158"></a>

### PR #158 — Scheduled explosion polygon draw transitions (2026-12-15)

Supplement to the [project handoff](project-handoff.md) and
[#157](project-handoff.md#pr-157). #157 merged with both CI workflows passing.

- Retain 170 logical bytes of dying/dead lookup metadata: zero
  is absent/unused, 1..85 represent model ID + 1, no extra PIG
  reads compared with #157.
- Share current and replacement model draw prerequisites.
  Collect active explosion spawn/delete target sets during
  the original object pass (two 44-byte bitsets), revisit only
  marked targets once after attachment checks, restore file
  position. Current unflagged polygon targets only: direct
  Dead retains original mask; spawn selects Dying/current,
  resets parent mask to 1 for >1 roots (debris part mode),
  then checks Dead from that model. Override is preserved,
  zero mask follows whole/LOD list limits. Both stages marked:
  conservatively validate both starting from snapshot.
- C89/UBSan: 1357 PIG, 104 resource, 332 structure and 32 object
  checks pass; 19 streaming groups (28 new cases), 14 Python
  self-tests. 118500 independent draw-state comparisons,
  4948 synthetic prior-current-valid / transition-invalid cases.
  Prior 5135 table-bound comparisons also pass. Original archive
  unchanged. Reference: 15 distinct paired saves, 661 normal
  polygon records, zero active explosion sources/targets, so
  original positive scheduled transitions are **not covered**.
  Reference object variants are hypothetical, not original
  scheduled events. No original-game/Windows execution or write gate.
- [Format notes](file-formats/D1_EXPLOSION_TARGET_MODELS.md),
  [German research continuation](research/DESCENT_TECHNIK_UND_MATHEMATIK.md#pr-158),
  [reproduction](../modern/tools/D1_EXPLOSION_TARGET_MODELS.md).

Next: the unguarded deletion lookup of nonpolygon targets,
target liveness/slot lifetime, stage ordering and repeated
actions, unscheduled explosion/other model producers, numeric
geometry, network/cache and full write gate (#54).
