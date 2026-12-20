# D1 Registered: Lunacy and effective difficulty

Refs #54; [PR #236](https://github.com/ixylon88/DescentMaster-Revival/pull/236) follows [PR #235](https://github.com/ixylon88/DescentMaster-Revival/pull/235).
The following is a restriction of the supported snapshot profile, not a
claim that an original Lunacy save is malformed.

## Source evidence

Pinned public source revision
[`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The source paths and exact blob IDs were checked at that revision:

| Source | Git blob | Observation |
|---|---|---|
| [STATE.C 675–679, 759–762](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L675-L679) | `49acde87f394f336ab9167b3970d701ad7494204` | Difficulty and [Lunacy](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L759-L762) are stored separately. |
| [STATE.C 890–922](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L890-L922), [1046–1064](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1046-L1064) | same | Saved difficulty is read before the object state and footer; any nonzero saved Lunacy calls the activation routine, zero does not call deactivation. |
| [AI.C 725–759](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L725-L759) | `85a092e4844ff0f3ff17405438052a91883ce876` | Conditional activation/deactivation; difficulty and two per-robot rows are changed and restored from runtime scratch storage. |
| [AI.C 1237–1247](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1237-L1247) | same | The actual firing scheduler consumes both values through the current difficulty index. |
| [FIREBALL.C 288–301](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L288-L301) | `8dcc41ebacbeb04e8ae41509917326d725779b84` | Weapon damage/force and parent slot passed to explosion creation use current difficulty. |
| [GAME.C 2648–2669](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2648-L2669), [3576](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3576) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | Game entry initializes the scratch rows with an on/off pair, disabling cheats calls off, and an in-game restore entry exists. |

Let d be the stored difficulty (0–4), s the saved LE32 Lunacy
footer word, and L the live Lunacy flag immediately before the
footer branch (not a serialized input to our reader). Let
W[i,j], R[i,j] denote firing_wait and rapidfire_count for robot i
and difficulty j at that point. On activation if L=0:

- remember d and the previous W[i,4], R[i,4] in runtime scratch storage;
- set live difficulty to 4;
- for every physical robot slot i, replace W[i,4] with W[i,1]
  and R[i,4] with R[i,1]; no other robot table column is rewritten
  by this routine;
- set the live Lunacy flag. Deactivation restores the remembered
  difficulty and both remembered row-4 values if active.

The following table is the **local footer transition**, not a
simulation of the preceding level load or later game lifecycle:

| Saved word s | Prior live flag L | Post-branch difficulty | Effect on those robot rows |
|---|---|---|---|
| 0 | either | d | No call; no change by this branch |
| nonzero | 0 | 4 | Replace row 4 of these two fields with row 1 |
| nonzero | nonzero | d | Already active: activation routine does nothing |

A zero word is not proof that the ambient game was inactive.
A saved difficulty of 4 alone is likewise insufficient for active
Lunacy: row 4 can be transformed. Do not equate Lunacy to simply
selecting difficulty 4 or globally replacing all difficulty tables.
The exact behavior across every release and every load path
(including live cheat history) remains unqualified.

![Lunacy footer transition and validation boundary](../research/figures/d1-lunacy-profile.svg)

## A concrete differential witness

The existing walker uses d to select weapon strength, life-death,
force, child physics and player equipment predicates. It also
reads immutable PIG summaries; it does not model live AI rows.
One counterexample suffices to show why the existing successful
snapshot check cannot qualify the active profile.

The synthetic installation test uses the same generated RDL,
PIG and object at every observation except the explicit
difficulty/footer bytes. A generic finite-lived object (raw type 11,
controller 0) has an
overlaid explosion parent at physical slot 350 (outside 0–349).
For its physical weapon row 29 the impact clip is valid,
damage radius is nonzero and the five signed raw strength
values are (0,0,0,0,1). The life-death check uses positive strength
to decide whether the parent can be consumed. No game is run.

| Saved difficulty | Saved Lunacy | Integrated result |
|---:|---:|---|
| 0 | 0 | INCOMPLETE (candidate passes current checks, pending 3) |
| 4 | 0 | RESOURCE (8), `object life death payload` |
| 0 | 1 | UNSUPPORTED (3), `active Lunacy` |

This establishes a difference in the implemented predicate, not
that this generated file is an original-game-produced snapshot or
that a particular original game will crash. The source consumer
also uses current difficulty. Even if the saved difficulty is 4,
the two AI fields are not yet qualified under that transformation.

## Shared conservative profile

For an exactly consumed in-level DGSS-v7 reference candidate,
let F=N-24. After the existing exact-EOF check, the new rule is
LE32(F+20) == 0. Any nonzero word (including a high-only bit or a
negative signed representation) is held as existing UNSUPPORTED
(3), section `active Lunacy`. The two existing footer predicates
retain precedence (session ID, then exact robot paint magic).
Earlier structural/resource failures still take precedence;
shape-only and between-level form diagnoses remain unchanged.
No extra reads, memory allocation, mutation, normalization,
new receipt field, or production/UI wiring.

This applies to all shared reference/installation/review/recovery
candidate paths, including consistent V3 receipts. It does not
prove that zero is sufficient for full write authorization. Pending
3/3 remains. Qualification could later check the effective
difficulty, independently qualified AI-row safety, and explicit
original-game load contexts instead of removing the hold.
Other footer fields remain unchanged.

## Reproduction and tests

Use the strict C89 + UBSan build and the seven local commands in
[the preceding resource-context contract](D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
The installation script compares direct vs selected-installation
responses, tests all five difficulties with four nonzero values,
executes the three-observation differential witness, and verifies
unchanged file and installation bytes.

Local GCC 14.2.0: 410/410 structure checks; 55 installation
observations (20 Lunacy holds, three witness observations and
five zero-flag controls added); six footer holds each in direct
and guarded review and recovery-pair testing, 33 pair observations
and 58 direct comparisons; guarded stage and streaming regression
matrices passed. Python syntax checked. All data synthetic.

The native tests extend the existing V2/V3 preparation and
activation matrices with three additional preflight observations
per invocation (original, Restore source and Restore original),
and the V3 recovery matrix with six additional observations
(three layouts × Save/Restore), using independent, consistent
receipt evidence and full byte/identity comparisons. Native CI on implementation commit
`8c9645594a4d731d325b1c4c00c10d8ae3a948c0`:
[modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50672069075)
(GCC/Linux and MSVC/x86) and
[legacy Win32 CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50672069014)
passed. The [MSVC native log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50672069075/job/156358150003)
confirms 410/410 structure checks and six footer holds each in
guarded review and recovery-pair testing.

| Native matrix | Additional Lunacy holds | All footer holds | Total observations |
|---|---:|---:|---:|
| V2 continuous preparation | 3 | 9 | 83 |
| V3 continuous preparation | 3 | 9 | 139 |
| V2 forward activation | 3 | 9 | 87 |
| V3 forward activation | 3 | 9 | 164 |
| V3 read-only recovery with coherent receipts | 6 | 18 | 203 |

In all twelve new native preflight observations no Stage or receipt
was created and no move performed. All six new coherent-receipt
recovery observations held. Complete byte and identity snapshots
were checked; prior capability 805/805 and transaction ancestry
51/51 passed. No private data or new original-game round trips.

Deferred Lunacy support: [#237](https://github.com/ixylon88/DescentMaster-Revival/issues/237).
Historical next step from #236, now investigated in the
[physics/timing profile](D1_PHYSICS_TIMING_PROFILE.md):
qualify how the remaining physics/timing
cheat flags affect relevant consumer predicates; do not make
a blanket assumption about nonzero flags or enable unsupported
editing. The wider roadmap and original-game gate remain unchanged.
