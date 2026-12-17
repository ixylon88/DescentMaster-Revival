# D1 schema-3 receipt-only archive execution (experimental Win32)

Refs #54, PR #231. Extends [V3 terminal confirmation](D1_RECOVERY_ARCHIVE_V3.md)
using the [V2 archive move](D1_RECOVERY_ARCHIVE_MOVE_V2.md) and
[V3 original return](D1_RECOVERY_RETURN_V3.md) mechanisms.
The production editor is not connected.

## Explicit request and exact terminal evidence

Only a previously issued, separately typed V3 terminal offer and a
matching explicit KEEP_ORIGINAL or KEEP_STAGE choice may trigger the
experiment. Consume the offer on every outcome. Cancel, absent offer
and incompatible/invalid choices perform no I/O. A matching choice
reacquires the entire held scope: exact receipt wire (948 bytes) and
ID, original/stage role fingerprints, independently repeated Save
intent or Restore source/copy proof, save/game/source-parent
directories, all present and absent resource probes, full persisted
resource fingerprints, and the same selected archive number and
missing destination. The scope has at most 13 keys. Only the active
receipt obtains GENERIC_READ | DELETE and sharing zero; game data and
Restore source remain read-only and deny ordinary writes/deletes.

![Schema-3 receipt-only move and end observation](../research/figures/d1-recovery-archive-move-v3.svg)

The common single-move handoff freezes acquisitions. Recheck directories,
all scope bindings and selected destination. Exactly one native
no-replace rename of the held receipt to DMSRnnnn.RCV (0000–9999) in the
same pinned save directory; no retry, replacement, copying, rollback,
alternate number, deletion, or modification of any game file.
The portable completion model accepts only the same complete V3
receipt wire and identity at the selected archive leaf, absent
active leaf and identical terminal role layout/objects.

After native success, re-read the actual held receipt, O, S and
Restore-source fingerprints via their original cache keys. Recompute
the entire persisted manifest from the same held resource streams.
The generalized mapped scope evidence check supports two modes:
the gap return targets a cached missing leaf; the archive targets an
uncached leaf. In both cases rebind the moved handle to the actual
destination, verify source absence, check all other bindings before
and after hashing, and retain the original cache keys/presence for
manifest enumeration only. Creation-time tunneling is an exception
only for the single designated moved object. Finish checks again
before closing streams; recheck active-name absence while the save
directory remains held. If the native rename fails, check old bindings
and (V3 archive) destination absence again; a changed target is
UNVERIFIED, not a verified refusal.

COMPLETED (3) requires native success, identical archived wire and
object IDs, absent active name, unchanged terminal layout, and full
post-move manifest match. STALE (2) means no native attempt, CANCELLED
(0) and UNAVAILABLE (1) no fresh acquisition; REFUSED (4) means native
failure with unchanged observed bindings. UNVERIFIED (5) can follow
native success or refusal if the evidence no longer establishes the
outcome. Never retry or undo. Keep the pre-move recovery result
INCOMPLETE, pending 3/3. No historical authenticity, full ancestor
anchoring, arbitrary mapped-writer protection, power-loss durability,
editor write release or permanent archive retention policy.

## Reproduction

Build MSVC/x86 diagnostic per
[modern-win32.yml](../../.github/workflows/modern-win32.yml).
Use Python 3 on native Windows:

    modern/out/dms-activation-win32-tests.exe --execute-v3-archive SAVE_DIR GAME_DIR NUMBER [BACKUP_SOURCE]
    python modern/tools/verify_d1_confirm_recovery_v2.py modern/out/dms-activation-win32-tests.exe --schema3 --execute-archive

Reuses the read-only V3 archive matrix, replacing compatible receipt
sharing with a hold, preserving compatible game readers and adding an
exclusive receipt lock per terminal state. Real point-5/7 interrupted
states and point-6 explicit returns followed by archive are included.
Verify full-tree bytes/IDs: only the receipt may move, preserving its
exact identity and wire. Fresh V3 recovery after each completed archive
must independently find no active receipt without opening game data.
At diagnostic-only checkpoints 11 (before final checks), 12 (before
native move), 13 (after native success), repeat both dispositions for
Save and maximum-scope Restore with a newly present priority resource,
foreign destination/active leaf or unconsulted file. Verify ordinary
PIG/slot writes and receipt/archived receipt read acquisition are
denied while held. Exactly one attempt/no rollback, all foreign data
retained. Measured 160 execution/CLI observations and 54 fresh
no-active-receipt observations in native CI.
No private save or original game assets.

Local GCC 14.2 strict C89/UBSan with workflow sources/flags plus
`-fsanitize=undefined -fno-sanitize-recover=all`: archive model
30286/30286 (2056 new checks), review 4140/4140, sequence 1673/1673,
V3 codec 17757/17757, structure 332/332, Linux scope 113/113.
Python 3.12.16 syntax passed. SVG rendered with Inkscape 1.4 and visually checked:

    inkscape docs/research/figures/d1-recovery-archive-move-v3.svg --export-filename=/tmp/dms-archive-move-v3.png

**CI (code commit `075aecdf2a34acec9a0e850787d0f376bd8a323f`):**
[Modern GCC/Linux and MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50166583733)
passed. [Native job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50166583733/job/154703285978):
**214/214 observations**: 160 execution/CLI and 54 fresh missing-active
reviews. Among the 160: 54 COMPLETED, 56 STALE, 24 UNAVAILABLE,
2 CANCELLED, 16 UNVERIFIED, 8 CLI rejects. 70 native attempts:
66 native successes (54 completed, 12 unverified), 4 native refusals
with changed target (unverified). All 36 synchronized cases passed:
8 pre-check holds, 12 benign additions completed, 12 native successes
unverified and 4 native refusals unverified. All 36 PIG writes, slot
writes and exclusive receipt reads were denied (108 access attempts).
Four actual terminal interruption cases and two actual prior gap
returns completed; all byte/ID and receipt-oracle comparisons passed.
MSVC capability 805/805, scope 111/111, archive 30286/30286,
review 4140/4140, sequence 1673/1673, V3 codec 17754/17754.
V2/V3 gap confirmation 57/75, archive confirmation 82/118,
V2 archive execution 86, V2/V3 return 61/123, V2/V3 interruption
145/383 and V3 recovery 185 remained green.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50166583507)
passed without native V3 execution.
