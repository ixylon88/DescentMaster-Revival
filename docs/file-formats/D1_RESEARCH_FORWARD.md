# D1 research ZIP: controlled single-step forward rotation

[Separate confirmation](D1_RESEARCH_CONFIRM.md) · [Closed observation](D1_RESEARCH_REOPEN.md) ·
[Native receipt recording](D1_RESEARCH_RECORD.md) · [Independent reproduction](../../modern/tools/D1_RESEARCH_REPRODUCTION.md).

This adds an **experimental Win32-only namespace action** for the bounded
D1RX research format. It is not connected to a product save slot or an editor
UI. It does not change the 584-byte receipt wire. It deliberately performs
at most **one** forward, same-directory, no-replace rename per independently
selected offer. There is no implicit continuation, retry, rollback, backup
deletion, archive, creation, copy or cleanup.

## Exact transition contract

| Selected, verified starting state | Source → empty destination | Expected next state |
| --- | --- | --- |
| ORIGINAL_IN_SLOT | Slot → backup (original identity) | ORIGINAL_IN_BACKUP |
| ORIGINAL_IN_BACKUP | Temporary → slot (stage identity) | STAGE_IN_SLOT |
| STAGE_IN_SLOT | None | held (nothing further to move) |
| Foreign, inconsistent, unverified, unresolved | None | held |

The backup gap is an intentional, independently observable intermediate
state, not an atomic replacement or a hidden retry. To finish a gap,
obtain a **new** offer for the newly observed gap and independently select
it; the original first-step offer has already been consumed. The original
remains in backup, the Stage moves to the vacant canonical name, and the
active receipt, basis and optional historical source are never move operands.

## Held comparison, action and postcondition

The caller uses the existing `dms_research_recovery_offer` to acquire a
closed read-only, uniquely owned offer and independently retains the
original pre-preparation review request as before. The explicit action
entry point `dms_research_recovery_forward` consumes that offer once
(including on bad arguments, wrong selection or refusal). It is an
alternative to the **read-only** confirmation call, not something invoked
with a previous CONFIRMED_ONLY status or stale report.

1. Choose the exact forward route from the *selected and offered state*.
   No path or move target is taken from an unverified receipt. The
   directory prefix chain is pinned again. Acquire all five/six leaves or
   strict observed misses using a fresh single-operand recovery scope.
   Only the designated move operand is opened with DELETE and sharing zero;
   the other existing objects remain ordinary held read-only bindings.
   No conversion of sharing/access failures to absence is allowed.
2. Repeat the full closed-receipt examination on those newly held streams:
   independent original/basis fingerprints and Edit or Restore request,
   exact complete payload fingerprints, receipt reconstruction, directory
   binding and all scope metadata. Compare against the offered witness
   with the same exact content, metadata and ancestry equality used in
   #400. Distinct scopes are not allowed to share stale evidence.
3. Require the exact held source and independently observed missing
   destination; hand off the one retained operand (no reopen by path).
   Recheck the complete scope and directory chain immediately before one
   `SetFileInformationByHandle(FileRenameInfo)` call with
   `ReplaceIfExists = FALSE`. A destination created after the last absence
   observation cannot be overwritten by this call. No path-based move
   or replacement fallback exists.
4. After native success, check the held identity at its destination,
   absence at the vacated source and all other original bindings. The
   cache keys remain the original physical held-stream keys; only the
   logical role-to-cache mapping is updated. Independently re-read all
   held streams, fully reconstruct the receipt and compare the resulting
   witness with the exact predicted permutation of the first witness.
   The only allowed content-level difference is movement of that same
   object from source to destination; new state/role indexes and absence
   bits follow directly. All other fingerprints and all receipt bytes
   must remain identical. Ordinary dependency metadata remains exact; the
   existing native move scope permits Windows creation-time tunneling only
   for the moved object and records it in the scope report.
5. The final mapped scope and all directory prefixes must still agree while
   closing. A result cannot claim MOVED_ONLY until all these checks pass.

The portable prediction function maps known role indexes and object
fingerprints, not filenames alone; it never invokes a filesystem API.
It is not a second held observation and never mints an offer.

## Status and failure boundaries

- ARGUMENT: absent/consumed offer or bad arguments; STATE_HELD: no matching
  selectable forward state; OBSERVATION_HELD: a fresh acquisition or
  examination/held-scope check failed; DIFFERENT: fresh verified observation
  differs from the displayed one; MEMORY_HELD: allocation failure.
- RECOVERY_REQUIRED means a native rename was attempted but the exact
  resulting held state and closure are not fully established. This includes
  a failed native call (even no-clobber refusal), successful move followed
  by changed binding, content, ancestry, or close failure.
  Keep all artifacts; do not infer that the old layout remains or retry.
- MOVED_ONLY describes exactly one verified observed transition. The report
  contains before/after diagnostic states, final scope status, attempted and
  native-success bits and native error. The after state is UNVERIFIED
  on any refused or uncertain move. The report is not an action capability.
  Only the uniquely owned offer can be consumed; the API cannot mint it on
  non-Win32. There is no continuous lease after return.

An observer cannot prove crash/power-loss durability, atomic replacement,
a continuous unchanged interval between closed observations, or the
historical authenticity of a receipt. A native rename success alone is
not semantic or namespace proof. A failed operation may have changed the
namespace; this is precisely why recovery requires a new observation.

## Reproduction

```sh
python3 modern/tools/verify_d1_research_forward.py --cc gcc
python3 modern/tools/verify_d1_research_forward.py --cc gcc --sanitize
python3 modern/tools/verify_d1_research_forward.py --cc gcc --evidence /path/to/authorized-reference.zip
```

The public route oracle checks nine states (including out-of-range values).
The public MSVC lane (`--cc cl`) checks two semantic holds on synthetic
non-save files, and six **native namespace-only** experiments across the
two forward routes: normal movement with held file identity, late collision
with a newly occupied destination, and late reoccupation of the vacated
source after native success. The fixture driver places the foreign file
at precise handshakes; the public synthetic movement experiment calls the
same underlying single-move scope and no-replace API, not the high-level
semantic authority. Check bytes and the native identities independently
after all handles close.

The private A/P reference oracle constructs allowed Save stages and exact
Restore copies. The portable tests independently reopen the first and
predicted next layouts; the fixture driver performs the rename in the
portable lane, with explicitly synthetic IDs. Eight positive predicted
transitions, twelve terminal/foreign/inconsistent refusals and sixteen
targeted selection/receipt/layout refusals cover both profiles and operations.
The optional registered Windows lane independently records the receipt,
uses the real production offer and forward action, checks actual moved
identity and every other identity, and tests consumption/cancellation and
stale requests. It is separate from public synthetic native scope evidence.
No real crash is induced. No private content is committed.
