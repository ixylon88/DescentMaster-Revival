# D1 research ZIP: separate confirmation of a reconstructed transaction

[Closed observation](D1_RESEARCH_REOPEN.md) · [D1RX receipt](D1_RESEARCH_RECEIPT.md) ·
[Reproduction](../../modern/tools/D1_RESEARCH_REPRODUCTION.md).

This adds a second, explicitly selected **read-only, closed diagnostic**
observation. It does not change D1RX v1 (584 bytes), start a move, grant a
lease, recover a transaction, or authorize a later write.

## Three normal layouts, one offer

The caller supplies the independently selected directory, all names and the
original independent pre-preparation review request. The Win32-only
`dms_research_recovery_offer` repeats the entire closed observation from
the preceding gate, rather than accepting a stale diagnostic report.
Only these freshly verified states can produce OFFERED_ONLY:

| State | Slot | Backup | Stage leaf |
| --- | --- | --- | --- |
| ORIGINAL_IN_SLOT | Original | Absent | Stage |
| ORIGINAL_IN_BACKUP | Absent | Original | Stage |
| STAGE_IN_SLOT | Stage | Original | Absent |

Even a fully reconstructed FOREIGN_SLOT or INCONSISTENT state cannot
produce an offer. An unverified receipt, absent authority, unsafe binding,
failed closure or other reconstruction refusal produces OBSERVATION_HELD.
No positive native result is available on POSIX. The offer is opaque and
uniquely owned, allocated in process memory, with no retained file handles.
The caller initializes its slot to NULL; disposal takes its address and
clears it. Do not copy, serialize or retain aliases.

## New independent observation and exact equality

After the first scope closes, the caller displays the observed state.
Confirmation must explicitly select that same state and supply the
independent authority again. A new complete native scope is acquired;
no old stream, cached results, receipt-derived intent or old metadata is
used for the new examination. The following must agree:

- current layout, all three raw observations, selected original/Stage
  indexes, and independently matched semantic row count;
- exact 584 receipt bytes including both CRCs and the reconstructed intent;
- selected leaf identities by exact name, including explicit absence and
  optional history; each present file's native volume/index, full length
  and SHA-256, including the receipt itself;
- exact independently observed directory path and every ordered prefix
  identity; directory entry timestamps are not compared, so an unrelated
  entry need not prevent confirmation;
- all retained file-scope metadata (creation time, last-write time,
  link count, attributes, identity and extent), and exact full path keys
  and absence bits. Access time is deliberately excluded. The exported
  native scope identities and extent must agree with the full-stream
  evidence; the final ancestry identity must agree with the receipt
  directory. Acquisition and final binding/closure checks still apply.

This notices a byte-identical receipt replacement *between* the displayed
and second observations when its native ID changes, even though both
observations individually reconstruct the same state. It also refuses
a legitimate progression from Original in slot to the backup gap:
confirmation applies to the specific displayed observation, not to the
entire transaction's possible future states.

`dms_research_recovery_confirm` consumes the opaque offer once, before
checking the supplied arguments or selection. Wrong state is STATE_HELD;
fresh examination refusal is OBSERVATION_HELD; two individually verified
but unequal observations are DIFFERENT; successful exact equality is
CONFIRMED_ONLY. Allocation failure is MEMORY_HELD. Missing arguments or
an already consumed/cancelled offer are ARGUMENT. Explicit cancellation
is idempotent on a NULL slot. A fresh diagnostic report can describe a
different verified state, but it does not produce a replacement offer
automatically. No status grants a write or move permission.

## Scope of the claim

This tests equality at two separately held observations, not continuous
immutability while the handles are closed, historical receipt authenticity,
the provenance of the external request, or crash durability. Exact transient
changes reversed between observations or file identity reuse are not
universally detectable. A future action must independently rebind and
recheck *again* under the distinct action-specific held scope. No DELETE,
rename, stage creation, backup rotation, archive, recovery return or cleanup
is performed here. The bounded research format and ordinary trusted
directory constraints remain unchanged.

## Independent tests

```sh
python3 modern/tools/verify_d1_research_confirm.py --cc gcc
python3 modern/tools/verify_d1_research_confirm.py --cc gcc --sanitize
python3 modern/tools/verify_d1_research_confirm.py --cc gcc --evidence /path/to/authorized-reference.zip
```

Six synthetic comparison witnesses (three layouts, Save/Restore) test
4,683 individual changes to identity, extent, digest bytes, receipt bytes,
names, masks, classification, roles and validity. Synthetic internal
evidence is never native authority. The optional private A/P reference
uses fresh, separately reopened streams and explicitly synthetic IDs
on Linux. The driver alters fixture files only after the first child
observation closes and announces its result; it compares file bytes
before/after each read-only observation. Both modes exercise the same
content comparator. Registered Windows runs add actual native record,
offer and confirmation, consumption/cancellation and null-report cases.

Public MSVC (`python modern/tools/verify_d1_research_confirm.py --cc cl`)
requires the native high-level gate to refuse synthetic non-save contents.
Seven public native binding-only comparisons separately test unchanged
bindings, unrelated entry changes, byte-identical receipt replacement,
last-write time change, changed absence, changed presence and replaced
directory identity. These are native scope tests, not positive semantic
offers. The optional registered MSVC lane requires separately authorized
private evidence; no such evidence is included in Git.
