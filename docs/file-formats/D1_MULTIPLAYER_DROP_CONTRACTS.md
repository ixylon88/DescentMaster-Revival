# D1 multiplayer contents and replacement-powerup contracts

Historical registered Descent 1.5, revision
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. Continue
[delayed effects](D1_DELAYED_EFFECT_LIFECYCLE.md) and
[Smart runtime contracts](D1_SMART_RUNTIME_CONTRACTS.md).
Scope: normal game events in the network-enabled build, local graph
selection, random-state and allocation obligations. No packet construction,
malformed messages, live network tests, original executable runs, or
new editor write permissions. A source-level error is not an observed
retail crash or a claim about a current Win64 multiplayer implementation.

## Two distinct causes of a new object

| Event | Decision locus | Ordinary placement and time |
| --- | --- | --- |
| Single-player robot death | Local delayed controller | Current robot pose at second explosion (previous research). |
| Multiplayer robot death, fixed cooperative key | Each local death handler | Current locally represented robot position; key start velocity is zero. |
| Multiplayer robot death, other contents | Locally owned robot's death handler | Origin selects contents and creates a batch in its current segment before the ordinary delayed explosion. Other instances reconcile that result; nonowners do not independently roll default drops. |
| Competitive cloak/invulnerability expiry | Local player expiry handler | Try a segment at a requested graph distance, then relocate a replacement item there with zero velocity. Not a robot-death event. |

Sources: [COLLIDE.C:1234–1273](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1234-L1273),
[MULTIBOT.C:774–858](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTIBOT.C#L774-L858),
[FIREBALL.C:1068–1083](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1068-L1083),
[GAME.C:2077–2114](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2077-L2114).
The death handler first checks that the target is a robot and not already
exploding. Cooperative fixed keys have a special local-only contents path.
For ordinary other contents it checks robot control owner. Special boss
death remains a separate sequence. The second delayed controller
explicitly excludes multiplayer contents, so it is not a second release
of the same batch.

A key carrier's contents and robot-control retirement are logically
independent. The ordinary local lethal-damage route calls the send-side
cleanup after death processing (MULTIBOT.C:493–507); the peer-origin
death handler does not. In the cooperative key branch the usual
local-owner cleanup is skipped. Timeout may repair the control list
later (MULTIBOT.C:147–174), but is not the same lifecycle transition.

For replacement pickups, `maybe_drop_net_powerup` admits multiplayer
non-cooperative play and excludes endlevel and reactor-destroyed states.
It allocates a single egg using the player as source, then relocates
it, zeros velocity and links it into the chosen segment. The other
instance's ordinary creation handler likewise sets the chosen position,
zero velocity and segment before identity assignment and the visual
effect. Admission can fail. The replacement path differs fundamentally
from moving robot offspring. See
[FIREBALL.C:533–570](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L533-L570)
and [MULTI.C:1676–1729](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTI.C#L1676-L1729).

## Route selection is not visibility or immediate collision permission

Source [FIREBALL.C:385–528](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L385-L528)
and [WALL.H:112–130,209–211](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L112-L130).
This routine is distinct from the nearby-powerup test in PR #307, AI
path generation, FVI, or the renderer.

The intended graph has one vertex per valid mine segment. On a
real neighboring side, a missing wall is an admissible route; a
locked door or a closed wall is rejected. Other wall classifications,
including blastable and unlocked doors, are admitted by the historical
predicate. It assumes possession of all keys and does not determine
whether a particular player can immediately cross that wall at the
current animation phase. A wall decision alone is not evidence that
a neighboring vertex exists. The graph distance is the number of
admitted segment links; geometric lengths need not be equal.

The initial depth is 10–19, sampled before the routine reseeds the
global random stream from a fixed-seconds clock. Each search attempts
a route from a connected player. The initially sampled player index
is advanced cyclically over disconnected slots rather than uniformly
sampling the compact set of connected players; this is a historical
selection policy, not an asserted bug. Each expanded segment swaps a
pair of positions in an existing six-side order, consuming two draws.
This is not an independent uniform shuffle at every vertex.

An ideal breadth-first traversal labels the seed with depth zero and
marks it discovered; each enqueued neighbor receives its predecessor's
depth plus one. Queue exhaustion is a normal failure, not a vertex.
The selector reduces the requested depth by one per retry down to six
inclusive, discards a reactor-segment route result, then uses a fallback.
The historical source does not preserve all these invariants; see the
separate patch issues below. The fallback's policy is incomplete
relative to the stated eligible-segment intent. A corrected finite
selection policy should explicitly represent no eligible segment.

For a registered replacement pickup the position selection is
`p = c + f (v - c)`, where c is the segment center, v a selected
vertex and f the second draw in 16.16 units, 0 <= f < 1/2.
This describes the interpolation range, not a general proof of
containment for malformed or arbitrary nonconvex geometry.
[GAMESEG.C:1957–1968](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C#L1957-L1968).
The SHAREWARE source instead selects the center; no shareware
runtime qualification was performed.

## Selection RNG, birth RNG, and allocation are separate

Source [MULTIBOT.C:1061–1127](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTIBOT.C#L1061-L1127)
and [FIREBALL.C:625–899](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L625-L899).
The historical random stream is shared global state, not independent
per subsystem. A reset changes subsequent unrelated draws as well.

| Ordinary path | Selection and replacement | Birth random state |
| --- | --- | --- |
| Fixed cooperative key | Local key branch, no default-roll step | Current stream; scatter draws occur although ordinary key velocity is zeroed |
| Owner, fixed contents | Fixed positive count; powerup replacement and competitive fixed-key filtering | Fixed seed reset even if replacement suppresses all contents |
| Owner, default contents | Clock-seeded probability, conditional count, then possible replacement | On successful probability branch, fixed seed reset even if suppressed afterward |
| Nonowner, no fixed cooperative key | No independent contents selection in the death handler | Ordinary replicated births use the origin outcome |

Default-selection probability and count contract from PR #307 is
unchanged. For ordinary multiplayer without robots, powerup scatter
uses the larger scale; robot-enabled mode uses the smaller scale.
Multiplayer keys are stationary at birth. Timed energy, shield and
Concussion pickups have half the single-player lifetime, 96 to just
under 112 seconds. A failed allocation can consume pre-admission
scatter draws without a subsequent lifetime draw. These are historical
differences, not defects solely because single-player behaves differently.

The origin creates an ordinary robot-content batch with the source
robot's velocity and approximate speed. The peer-side reconstruction
uses zero source velocity. Equal random starting states and draw order
do not establish equal velocities if the input vectors differ:
even in the elementary relation `v_out = v_source + delta`, the
same delta cannot make two unequal source vectors equal. The actual
historical scatter additionally depends on magnitude and, for robot
children, direction. No numeric retail motion divergence is asserted.

Likewise, equal requested count is not equal successful count. An egg
helper may retain already created objects before the next allocation
fails. For normal completed batches local slots may differ, requiring a
stable owner-relative identity for each retained item. The ordinary
partial-batch error paths do not reconcile the successful prefix.
A future design must choose an explicit retry, rollback or authoritative
reconciliation policy. The abstract common-prefix checker here is only
one accounting oracle, not a protocol or a chosen compatibility fix.
Resource maxima, representation bounds and failure policies require
qualification separately rather than silently assuming identical
available object budgets.

## Independent DOS issues and Win64 scope

Each row is a separate historical source or logic finding, not a
tested shipped-level failure. Source bounds are linked from the
corresponding tickets; ordinary gameplay is the scope.

| Finding | Issue | Acceptance focus |
| --- | --- | --- |
| NET-01 | [DOS #71](https://github.com/ixylon88/Descent/issues/71) | No wall lookup before the absent-wall state is recognized. |
| NET-02 | [DOS #72](https://github.com/ixylon88/Descent/issues/72) | Typed wall eligibility cannot admit a nonexistent neighboring segment. |
| NET-03 | [DOS #74](https://github.com/ixylon88/Descent/issues/74) | Mark the root discovered, preserve depth zero and unique discovery. |
| NET-04 | [DOS #80](https://github.com/ixylon88/Descent/issues/80) | Exhaustion returns no result without querying a nonexistent frontier entry. |
| NET-05 | [DOS #75](https://github.com/ixylon88/Descent/issues/75) | Check capacity before admission; distinguish full from empty. No shipped-level overflow established. |
| NET-06 | [DOS #79](https://github.com/ixylon88/Descent/issues/79) | Recognize no-result before reading a segment's classification. |
| NET-07 | [DOS #77](https://github.com/ixylon88/Descent/issues/77) | Deliberate eligible-set fallback, including final segment and reactor exclusion. |
| NET-08 | [DOS #78](https://github.com/ixylon88/Descent/issues/78) | Every retained partial birth has an identity or explicit retirement. |
| NET-09 | [DOS #76](https://github.com/ixylon88/Descent/issues/76) | Shared birth input, not seed alone; compatibility decision explicit. |
| NET-10 | [DOS #73](https://github.com/ixylon88/Descent/issues/73) | Cooperative key birth does not bypass local ownership retirement. |

NET-01/02 are separate from the editor-specific KI-11 and from the
nearby-pickup recursion DROP-03. NET-03 is a different traversal from
the previously documented boss destination search. NET-04 and NET-06
are two independent interfaces: the frontier producer and its caller.
NET-08 records a common accounting obligation across the ordinary
origin and receiving paths. Each ticket targets a narrow patch15a
decision/fix rather than editing the historical branch.

Win64 source pin `0d0cd419c71cc18db677fe14f04acde0ecc0add1`.
[README](https://github.com/ixylon88/Descent-Win64/blob/0d0cd419c71cc18db677fe14f04acde0ecc0add1/README.md)
explicitly excludes multiplayer from the first release.
The current [drop path](https://github.com/ixylon88/Descent-Win64/blob/0d0cd419c71cc18db677fe14f04acde0ecc0add1/src/core/d1_drops.cpp)
checks nonnegative neighbors in the *different* nearby-pickup query
and returns a typed requested/created batch with an independent RNG.
The current [offspring path](https://github.com/ixylon88/Descent-Win64/blob/0d0cd419c71cc18db677fe14f04acde0ecc0add1/src/core/d1_robot_offspring.cpp)
has stable appended robot indices, explicit available budget, and
defined partial results. The
[robot update](https://github.com/ixylon88/Descent-Win64/blob/0d0cd419c71cc18db677fe14f04acde0ecc0add1/src/core/d1_robot_hits.cpp)
still invokes the local contents release at the second explosion.
These structures are useful for a future design, but they do not
prove that unimplemented multiplayer routes or synchronization are
already corrected. [Win64 #213](https://github.com/ixylon88/Descent-Win64/issues/213)
is a new deferred audit cross-linked with lifetime #183, doors #182
and persistence #177. No current port bug or implementation task implied.

## Data-free validation and future observations

At the DMR repository root (Python 3; locally 3.12.16):

```sh
python3 modern/tools/verify_d1_multiplayer_drop_contracts.py
python3 modern/tools/verify_d1_multiplayer_drop_contracts.py --historical "$DOS_SOURCE" --win64 "$WIN64_SOURCE"
```

Ten DOS and six Win64 Git blobs verified at the pins above.
The data-free checker evaluates all 1024 undirected graphs on five
abstract vertices, each with five starts, against an independent
all-pairs shortest-distance oracle (5120 root cases). It evaluates
28 semantic side categories, 131072 eligible-set selection samples,
125 budget combinations and 32 symbolic event plans, plus small
safe container, input-motion, ownership and interpolation checks.
The reference policies are not a build or execution of the original
source. They never perform an unsafe access, construct network messages
or interact with a service. Six previous collision/Smart/lifecycle
verifiers passed locally. The public research CI runs the data-free
invocation.

For authorized future local sessions, observe mode and event cause,
owner and target identity, chosen contents before/after replacement,
seed-reset ordinal and logical draw position, initial/source velocity,
route classification and abstract frontier outcome, requested and
retained identities, successful reconciliation/retirement, and
pending object lifetimes. Exact network transport/security and
protocol migration are outside this research unit. Keep actual
original execution and platform comparisons open in
[research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
