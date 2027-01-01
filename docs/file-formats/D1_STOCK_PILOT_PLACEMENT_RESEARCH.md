# D1 Registered combined pilot and fixed-placement research, revision 1

Continuation of [#376](https://github.com/ixylon88/DescentMaster-Revival/pull/376),
[the restricted placement fragment](D1_STOCK_PLACEMENT_RESEARCH.md)
and [Win64 #317](https://github.com/ixylon88/Descent-Win64/pull/317).
Planning: [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).
The independent model extends the restricted placement projection with a
typed live-pilot projection on the same mine-entry recipe. It is not a
production writer, not a complete native save/candidate or a DGSS converter.

## Identity and write policy

Always compare the recorded whole HOG and PIG SHA-256 values with the
freshly consumed resource bytes as well as the logical identities.
The resource result distinguishes exact, equivalent logical inputs with
different whole-file bytes, incompatible logical identity and missing or
unverified identity. For editing/writing an existing native save, **exact**
is required, AND separate complete candidate and transaction validation.
Do not silently rebind an edited save to different resources. The current
reader's semantic repack compatibility is not write permission; future
read/restore compatibility decisions remain separate.

DGSS v7 has no recorded resource hashes. The editor must correlate a
selected game-directory save with the actual adjacent resources, resolve
the correct priority slots (not arbitrary similarly named files), fully
validate the supported snapshot and hold the resource context unchanged
during edit/recovery. This is contemporary association; folder proximity
or names alone cannot prove historical origin. Existing
[resource context](D1_RESOURCE_CONTEXT_PROFILE.md),
[activation receipt](D1_ACTIVATION_RECEIPT_V3.md) and
[#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54)
remain authoritative for DOS write safety. No DOS-write admission change.

## Independent entry and sparse overlay

The external recipe E contains the already verified six-member mine basis,
difficulty, rules identifier and full entry pilot. Persist the six-member
basis, difficulty, rules and a SHA-256 fingerprint of the independent
entry recipe. The digest covers canonical JSON with rules, difficulty,
the 23 mutable pilot leaves, signature, entry kill count and the three
false live-state booleans. This research recipe is not a proposal to store
only a hash of the entry in a real save: later campaign mines need the
actual entry pilot supplied by validated separate authority. A digest
cannot regenerate unknown values.

The exact current 23 leaf domain is:

| Type | Leaves |
|---|---|
| i32 | energy, shields, score |
| u8 | lives, hostages_on_board, inventory.primary, inventory.secondary, inventory.laser_level, inventory.primary_flags, inventory.secondary_flags |
| u32 | flags |
| i64 | cloak_time, invulnerable_time |
| u16 | inventory.primary_ammo.0 through .4, inventory.secondary_ammo.0 through .4 |

The key is the full `flight.pilot.*` path. Each value carries the exact
native type token and canonical decimal string, preserving 64-bit values
without floating conversion. No unchanged leaves, duplicate keys,
unknown paths, missing basis or noncanonical numerals. Store **final
values**, not increments; unchanged fields inherit the actual entry.
Check signed/unsigned widths, 0..200 fixed-point resources, inventory
ownership and selections, laser level and individual ammunition domains.
The admitted placement tombstones remain original ordinals as in #376.
Reconstruct launcher selections from the restored inventory; signature
and ordinary-live booleans inherit entry. If an external death count is
provided, derive the total kill count with saturating u32 addition.
The real contact projections use a zero-death model; the reference log
does not export an independent death count.

Neither removal list alone nor pilot values alone represents the whole
state. Compare pilot rewards with consumed objects only in the controlled
contact-only witness. In general, damage, refuelling, combat, respawn,
bonus, user edits and generated objects can change the same leaves.
Do not replay contact or award animations/sounds when restoring. General
hostage-rescue timestamp, cloak search, protection clock, death ledger,
feedback and other owner validation still belongs to the native complete
candidate, not this field-domain projection.

## Research bytes and actual evidence

ASCII canonical JSON sorted keys, compact separators, LF, 16,384-byte
maximum, same duplicate-key guard as #376. Root:
`format` = `d1-stock-pilot-placement-research`, `revision` = integer 1,
`basis`, `rules` = `d1-stock-probe-pilot-r1`, `difficulty`,
`entry_sha256`, `removed`, `pilot`. Read only after independently
resolving the external basis and entry. No authoritative state is
published by this tool.

Reference: Win64 #317 test commit
`646b77547db36059791852702eb2c3c03190b715`, diagnostics package 0.0.118-36.
The prior native stock and UBSan logs are identical; their SHA-256 is
`11a8d4d8d2f51f9979fae5e6189d703f6c63fb7dbd2b2989061b2861cc7f44e3`.
Inspect the pinned
[probe source](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/tools/diagnostics/save_mine_probe.cpp),
[field transfer](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/data/flight_fields.cpp),
[entry defaults](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_pickups.h),
[inventory](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_inventory.h)
and [forwarding constructor](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/scene/powerup_scene.cpp).
The probe explicitly passes the default-initialized PlayerResources
with difficulty 2, **six Concussions**, not the five that would result
from a call to NewShipInventory(2). This is the probe recipe, not a claim
about every real campaign entrance. Initial resources: 100 each,
three lives, zero score and passengers. Independent reward model:
energy/shield boost = (3 + 3(5 - difficulty)) * 65536, capped at
200 * 65536; hostage adds 1000 score and one passenger. Model checks
signed32 score wrap and unsigned 8-bit lives at the extra-life boundary.

All 30 level digests, common identity fields and population counts
match the fresh HOG/PIG reconstruction; 998 masks. Actual previous log
exports these three contact paths, not their raw values. The native
source's exact assertions establish the values below; the independent
model recomputes them. Four new persisted research fragment readbacks:

| Case | Ordinals | Changed pilot leaves, final raw values | Bytes |
|---|---|---|---:|
| Unchanged | [] | none | 657 |
| Shield | [13] | shields = 7340032 i32 (112) | 699 |
| Hostage | [34] | hostages_on_board = 1 u8; score = 1000 i32 | 738 |
| Shield and energy | [2,6] | energy = shields = 7340032 i32 (112) | 740 |

The first secret mine's previous log adds one shield pickup and the
shield leaf only, but no original ordinal. No complete combined
fragment can be emitted for that mine.

43 rejected-input / valid-retry controls, three detached field-domain
models (fractional energy edit without altering fixed placement;
nondefault entry with 255→0 life wrap, wide clocks and selections;
signed score wrap and saturated kills). These are not gameplay
observations of a later mine. Six write-policy controls include a
real HOG directory reordering in memory, and a one-byte PIG buffer
mutation for which gameplay fingerprint is unchanged; neither can
authorize an edit. No modified game-resource file is written. Exact
resources alone are insufficient without the full validation condition.
No new native execution, DOS bug, production disk grammar or writable
editor support. See [reproduction](../../modern/tools/D1_STOCK_PILOT_PLACEMENT_RESEARCH.md)
and [research continuation](../research/appendices/D1_STOCK_PILOT_PLACEMENT_RESEARCH.md).
