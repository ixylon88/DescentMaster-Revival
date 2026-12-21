# D1 Registered v7: initial player weapon relation

[PR #250](https://github.com/ixylon88/DescentMaster-Revival/pull/250),
follow-up to [PR #249](D1_PLAYER_OBJECT_SPHERE_CONTACT.md) and
[issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).

The same local-player, same-segment, exact maximum ordinary-frame
snapshot now includes recorded weapon candidates. The relation test
is conditional on reaching that candidate; it is **not** a historical
ownership proof, collision response, or full time/position simulation.

## Source and ordering

Pinned DOS source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

| Source | Git blob | Evidence |
|---|---|---|
| [LASER.C 143–175](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L143-L175) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Ordered relation branches and strict expiry |
| [LASER.H 195](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.H#L195) | `a45d375468243db7f18c52c2623d6f363fea4e14` | Proximity weapon ID 16 |
| [FVI.C 1055–1092](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1055-L1092) | `b80747581e13ce2c2af220b410a66d2cd896d925` | Candidate comes first; relation before radius and sphere |
| [OBJECT.H 359–367](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L359-L367) | `8eba158be8a009a3813251c8ef04caabeb542788` | Laser union fields |
| [STATE.C 667–668, 871–872](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L667-L668) | `49acde87f394f336ab9167b3970d701ad7494204` | Saved and restored GameTime |
| [GAME.C 3984–4038](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3984-L4038) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | Clock advanced before object movement |
| [COLLIDE.C 2017](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L2017) | `a1f69c859ffda308c8f0b5a688f857d7c70c600c` | Enabled player/weapon pair |

![Raw identity, ordered candidates and exact deadline](../research/figures/d1-player-weapon-relation.svg)

FVI supplies the **candidate first, moving object second**. Earlier
candidate filters skip self and pending deletion; the initial ignore
list is empty. The player-mover case reads the weapon's raw parent
number (record +160, signed 16-bit) and parent signature (+162,
32-bit). Both must match the current player's saved slot and raw
signature (+0). There is no parent-slot dereference, no stored
parent-type (+158) check, and no CT_WEAPON check in this particular
predicate: it is selected by OBJ_WEAPON (5) alone. The older evidence
API remains unchanged; do not use its active-controller requirement
as an FVI filter. A mismatch alone is unrelated, not evidence that
the record is invalid. No assumption of globally unique signatures.

For a matching non-proximity weapon, exclude the candidate without
reading creation time for a deadline. Matching Proximity (ID 16)
instead uses the signed raw creation time (+166) and query clock:
with Q=65536 and F=13107, qualify

    deadline = created + 2Q
    query    = saved GameTime + F
    related  = query <= deadline

The raw header GameTime is at 5032+17=5049. GAME.C increments it
before object movement in the ordinary frame path; the query model
therefore uses the same exact maximum frame as PR #249 rather than
the saved clock alone. It assumes the recorded object has survived
unchanged to this query. It does not claim that this frame is actually
executed after load. The public C89 relation predicate accepts a
nonnegative signed raw clock increment (zero for a direct query).

For both additions reserve signed-32 headroom only on this reached
time-dependent branch. Use bias by XOR 0x80000000 to preserve signed
ordering in unsigned arithmetic; never infer signed overflow behavior
from C semantics. Creation <= 2147352575 is representable for the
deadline addition; the next value fails. The maximum stored time for
F=13107 is 2147470540. Exact deadline equality remains related,
one raw unit later allows the radius/sphere prerequisite. For created=0
the corresponding stored-time boundary is 117965, followed by 117966.
Negative signed times are not automatically errors.

The original reverse argument order has no age check when only the
second object is a weapon owned by the first. For two weapons that do
not trigger a direct parent branch, equal parent signatures establish
the sibling relation unless either ID is proximity. Neither reverse
mover nor weapon/weapon paths are implemented by this new reader.
These source-level differences are potential optional extension
research for the separate Descent-Win64 project, not a proposal to
silently change the historical diagnostic or proof of a gameplay bug
in every situation. Test both movement directions and signed-clock
boundaries before deciding on compatibility extensions.

## Integration, diagnostics and evidence

Retain the local player's signature with the existing accepted
maximum-frame center and endpoint. Scan only validated bounded
records as in #249, including when the candidate precedes the player.
A related weapon bypasses all radius/sphere calculations. An unrelated
weapon uses both full radii for the single-player model, not the
cooperative half-radius path. Reached unsupported time arithmetic
produces `player FVI weapon relation profile` (UNSUPPORTED, weapon
record-end offset). The existing object radius/sphere diagnostics
then apply to unrelated candidates. An earlier structural/resource
failure still takes precedence. An old fixture with a dormant
controller and raw mismatching signature previously skipped weapon
geometry; it now holds on the reached sphere calculation. No preview
behavior or write authorization changes.

Local GCC 14.2 strict C89/UBSan: 177 object and 445 structure checks.
Python 3.12.16: 24,168 independent comparisons (2,381 related,
6,668 unrelated, 15,119 held including API-invalid cases), 257
deadline equalities, 451 reached deadline overflow observations,
371 reached clock overflow observations, 1,168 unreached overflow
controls. Seven pinned original source blobs and working files match.
29 dedicated streaming cases; complete streaming regression passed.
10 added installation observations (5 holds / 5 incomplete controls,
234 total). [Reproduction](../../modern/tools/README.md#d1-player-weapon-relation).
Native V2/V3 prepare and activate plus V3 coherent recovery cases
are included in existing CI steps; actual CI status in PR.
No private data or original-game execution this increment; later
time/position changes, other moving objects, recursive candidates,
hit selection, collision response and complete frame-clock safety
remain open.
