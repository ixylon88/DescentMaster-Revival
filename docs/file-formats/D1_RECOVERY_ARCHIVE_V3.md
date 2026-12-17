# D1 schema-3 terminal archive confirmation (read-only)

Refs #54, PR #230. Extends [V2 terminal confirmation](D1_RECOVERY_ARCHIVE_V2.md),
[V3 gap confirmation](D1_RECOVERY_CONFIRM_V3.md) and
[explicit original return](D1_RECOVERY_RETURN_V3.md). No terminal V3
archive execution or editor integration.

## Exact terminal offer

| Slot | Backup | Stage | Disposition |
|---|---|---|---|
| O | absent | S | KEEP_ORIGINAL (1) |
| S | O | absent | KEEP_STAGE (2) |
| absent | O | S | none |
| Other / unknown | | | none |

O and S denote exact receipt-bound identities and complete byte
fingerprints. The portable C89 model shares the V1/V2 terminal
predicate with the explicit V3 decoder and comparator, including
case-insensitive recorded leaf aliases, unknown/occupied targets and
cross-schema rejection. It assumes independent held validation, not
a CRC, layout or manifest assertion alone.

![Two terminal states, one explicit read-only confirmation](../research/figures/d1-recovery-archive-v3.svg)

`dms_d1_bound_v3_archive_offer` takes one caller-selected number
0–9999, mapping to `DMSR0000.RCV` through `DMSR9999.RCV`. The
separately typed owned offer is issued only after independent pair,
stored Save intent or Restore source/copy proof, and full persistent
resource-manifest match. The selected leaf is probed only by metadata
in the held save directory; only ERROR_FILE_NOT_FOUND means absent.
Check the leaf again after scope finish with directory still held.
Neither scan nor reserve a destination. Preserve the 12/13-entry scope
bound; no archive data stream or DELETE operand is opened.

The V3 offer holds the exact 948-byte receipt, its identity, both
terminal role bindings and absence of the third, save/game directory
identities, selected number, and full read-scope paths, presence and
metadata. All handles are closed before the human decision.
`dms_d1_bound_v3_archive_confirm` consumes the pointer on every
outcome. Cancel, no offer, invalid or incompatible choice perform no
new I/O. A matching explicit choice reacquires fresh held evidence;
repeat the independent V3 manifest and all contract checks, including
the same archive number and actual absence. Compare complete wire,
roles, IDs and scope metadata to the shown evidence. Even a newly
coherent receipt/manifest or metadata-only resource change is stale.
V2 retains its volatile digest comparison; V3 compares its entire
persisted manifest in both observations.

| Result | Meaning |
|---|---|
| CANCELLED (0) | No fresh I/O |
| UNAVAILABLE (1) | No matching choice/offer, no fresh I/O |
| STALE (2) | Fresh observation failed or differed |
| MATCHED (3) | Same terminal layout, manifest and empty destination; read-only |

MATCHED remains INCOMPLETE, pending 3/3. There is no reservation,
mutation, deletion, retry, alternate number, lease or write approval.
A future native move must reacquire and hold fresh evidence, execute
one no-replace receipt move and verify the end. No complete ancestor
anchoring, historical authenticity, arbitrary/mapped writer protection,
power-loss guarantee or legacy runtime compatibility.

## Reproduction

Use the MSVC/x86 diagnostic from
[modern-win32.yml](../../.github/workflows/modern-win32.yml)
and Python 3 on native Windows:

    modern/out/dms-activation-win32-tests.exe --confirm-v3-archive SAVE_DIR GAME_DIR NUMBER [BACKUP_SOURCE]
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --schema3 --archive

The driver reuses the 82 V2 archive confirmation observations and
V3 gap fixture/oracle, tests both terminal states, all eight Save
edit modes, Restore including eight probes/two missions, wrong
choice, bounds, aliases/collisions, changed roles/receipt/source and
schema isolation. Add manifest mismatch before offer, same-metadata
content changes, absent alternate HOG and newly present priority
probes, metadata-only changes, coherent manifest replacement, read-only
sharing, actual process termination at checkpoints 5 and 7 (Save
and maximum-scope Restore) and actual point-6 gap returns followed
by confirmation. Verify all file/directory identities and bytes
before/after each read-only step, including those resulting from the
earlier explicit return. Explicitly reject the unimplemented V3
archive execution CLI. 118 observations measured in native CI.
No private samples or original game data.

Local GCC 14.2.0 strict C89/UBSan with workflow sources/flags plus
`-fsanitize=undefined -fno-sanitize-recover=all`: archive 28230/28230
(6108 new checks), review 4140/4140, sequence 1673/1673, V3 codec
17757/17757. Python 3.12.16 syntax passed. The first CI build rejected a potential uninitialized V3 decoder output
(MSVC C4701); it is explicitly zero-initialized in the tested revision.

SVG rendered with Inkscape 1.4 and visually checked:

    inkscape docs/research/figures/d1-recovery-archive-v3.svg --export-filename=/tmp/dms-archive-v3.png

**CI (code commit `bca3269bcab464b6d49eef56af6848827b5fe9f4`):**
[Modern GCC/Linux and MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50163093000)
passed. [Native job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50163093000/job/154691023574):
**118/118 observations** (44 MATCHED, 44 STALE, 24 UNAVAILABLE,
2 CANCELLED, 4 CLI rejects). MATCHED includes 4 actual terminal
interruptions, 2 real gap returns followed by terminal confirmation,
6 compatible readers and 2 absent alternate HOG cases.
STALE includes 12 same-metadata resource/dependency changes,
4 new priority probes, 2 metadata-only changes, 2 coherent rewritten
manifests and 2 schema changes. UNAVAILABLE includes 4 pre-offer
manifest holds and 4 explicit schema-isolation cases.
All full-tree byte/ID and receipt oracle assertions passed.
Native capability 799/799, scope 111/111; sequence 1673/1673,
review 4140/4140, archive 28230/28230, V3 codec 17754/17754.
Regression matrices V2/V3 gap confirmation 57/75, V2 archive
confirmation/execution 82/86, V2/V3 return 61/123, V2/V3 interruption
145/383 and V3 read-only recovery 185 remained green.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50163092931)
passed without native V3 execution.

**Continuation:** [Explicit V3 receipt-only archive execution](D1_RECOVERY_ARCHIVE_MOVE_V3.md) adds a separate consuming move API. The confirmation itself remains read-only.
