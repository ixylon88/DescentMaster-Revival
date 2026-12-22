# D1 Registered: shared cloak memory, split belief and reactor history

Research increment for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
Scope: published Registered D1 source at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`, packed in-level DGSS v7
candidate. This is a read-only source/model research increment. No
game execution, actual save changes, write authorization or port patch.

## Pinned evidence

The witness verifies 14 exact Git blobs and working file hashes.

| Source | Relevant lines |
|---|---|
| [AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1829-L1904) | 324–354 table and layout; 436 global position; 993–1035 visibility; 1285–1374 firing; 1693–1700 random vector; 1829–1904 visibility memo; 2721–2724 early skip; 2761–2806 entry and distance; 3549–3575 reset/awareness; 3771–3815 serialization |
| [AI.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.H#L166), [AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L228-L248) | Exported shared belief, saved local visibility and sound timestamps |
| [CNTRLCEN.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L233-L341) | 158–188 best gun; 233–341 reached reactor control; 348–405 initialization |
| [OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2034-L2069) | 1939–1949 AI dispatch; 1978 reactor dispatch; 2034–2069 ascending slot scan |
| [PLAYER.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L192-L199) | Cloaked flag, 30Q duration |
| [POWERUP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C#L527-L542) | Pickup sets player clock and refreshes AI memory; already cloaked pickup is rejected |
| [GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2078-L2098) | Expiry; 2164 random range; 3108–3119 cheat activation; 3957 and 3995/4038 ordering |
| [COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1116-L1151) | Reached reactor hit/player collision; 1650 weapon/player collision refresh |
| [GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1397-L1513) | Level initialization, 1630–1674 StartLevel |
| [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L867-L903) | 667–671 save game/player clock; 752 AI writer; 871–903 restore and level init; 1025–1036 reactor/AI state |
| [VECMAT.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L424-L468), [FIX.INC](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.INC), [FIX.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L99) | Scale/add 370–379, quick magnitude 428–468, norm 568–581/631–656, dot 660ff; raw fixed multiply/divide |

## Shared memory, separate clocks

Eight records contain a signed Q16.16 timestamp and signed 3D position.
At a reached AI entry for slot i, the index is i & 7; at visibility and
firing the index is i % 8. For nonnegative slots both are identical.
Over the 350 possible object indices, six bins have 44 slots and two
have 43. Slot 5 shares memory with 13, 21, ... regardless of robot type,
signature, distance or segment. This is not a count of active robots.

On pickup (when not already cloaked), the player gets a fresh
30-second clock and all eight memories plus global Believed_player_pos
are refreshed to the current player position. The player-effect clock
and the eight estimation clocks are **distinct**. While cloaked, the
expiration check clears the flag only if GameTime-player.cloak_time
exceeds 30Q. The normal frame checks expiration before render,
then advances GameTime later, before object movement. Thus an
active flag at a frame's exact threshold is not a proof of
an unexpired timer at every later instruction.

As shown in [#264](D1_AWARENESS_EVENT_HISTORY.md), awareness types
2/3/4 reset all estimates and their timestamps before queue and
Vulcan gate decisions. Other reached producers include reactor
hit/player collision and weapon/player collision. They do not
alter player.cloak_time. Uncloaked robot entry copies the true
current player position into the global belief, but that
assignment alone does not update the eight records. A shared
slot may therefore be fresh long after the cloak began, or stale
immediately after a player-only editor renewal.

![Shared slots and split target on a drift visit](../research/figures/d1-cloak-belief.svg)

## Drift is event-driven and uses the quick norm

Let the stored pair be (T,P), current game time t, raw Q=65536
and delta=t-T. All arithmetic here is bounded to signed 32-bit
representability; no claim about overflow or an invalid lookup.
A reached first visibility calculation in a cloaked AI visit
updates only its selected slot if delta > 2Q (strict).
The direction begins with three supplied 15-bit random draws
r_x,r_y,r_z:

    v = ((r_x-16384) | 1, r_y-16384, r_z-16384)

The odd x component prevents a zero vector, even for three central
draws. Sort component magnitudes into a>=b>=c. The exact raw quick
norm is M=a+h+floor(h/2) with h=floor(b/4)+floor(c/8).
Then u_j=trunc(v_j*Q/M) (signed division truncates toward zero).
The update is

    T' = t
    P'_j = P_j + floor(u_j * (8*delta) / Q)

The first reached update is just after two seconds, with a nominal
16-unit step. If visits are skipped or the visibility memo never
computed, there may be no drift even after the time threshold;
a later reached update uses the whole elapsed interval, not 2Q.
No clamping to mine geometry or segment membership occurs in
this update. It is not a physics movement or actual position.
A later visibility query may encounter walls; the witness supplies
its outcome instead of running FVI.

The norm is approximate and quantized, not a Euclidean sphere
and not an asserted uniform angular distribution. At delta=2Q+1
the axial draw (32767,16384,16384) gives displacement
(1048584,0,0) raw, or 16.000122 world units. Equal large positive
draws (32767 each) give u=(41947,41947,41947) and displacement
(671157,671157,671157), Euclidean length 17.738007. The tiny
diagonal draw (16384,16385,16385) produces raw v=(1,1,1):
M=1, u=(Q,Q,Q), displacement (1048584,1048584,1048584),
length 27.713024. These are exact permitted mathematical draws,
not observed frequencies or proof that a particular PRNG run
produces the tiny triplet.

## One reached visibility query can mix two targets

At each reached AI entry B=Believed_player_pos is copied from
the selected slot's **pre-update** P (or from current player
position when uncloaked). The distance and gun-origin selection
at entry use B. In the cloaked visibility path the shared slot
can then drift to P', and the direction vec_to_player is computed
from origin O to P'. The called player_is_visible_from_object
uses global B as the FVI endpoint and supplied vec_to_player
for the forward dot after a qualifying ray result. It does not
replace B with P'. The firing routine also uses B for its base
target plus its difficulty perturbation. No intervening
B-producing event is assumed in this isolated witness.

For example, origin (0,0,0), forward +x, old P=(16Q,0,0),
T=0, t=4Q, axial negative random direction. The step is -32Q.
Then P'=(-16Q,0,0), the visibility intersection is toward
+16Q, but the dot direction toward -16Q. With all other
predicates supplied as passing, forward-dot results are +Q
(old target direction) vs -Q (used direction). At a later
reached visit of slot 13, B is copied from the same updated
bin 5; no further drift at the same time. A different bin
may still have the old estimate.

This explains possible mismatch, not a demonstrated incorrect
ray or guarantee of a shot: visibility origin may itself be
changed by the gun-outside-mine fallback, geometry matters,
and other reached producers may update B. The per-visit
visibility-computed flag prevents repeat drift on later
memoized queries. In the cloaked branch the previous_visibility
field is not updated, but time_player_seen is updated if the
computed visibility is nonzero (AI.C 1894–1901). It is therefore
not reliable evidence of actual visual contact with the player.

## Firing eligibility is not monotone in slot freshness

The reached laser-firing routine uses age d=t-slot.last_time,
not elapsed time of the player's cloak effect. When d<=30Q/4,
it does not draw for the cloak age gate. Otherwise it returns
after scheduling the next fire time if the random draw exceeds
floor(d/60) (raw value). For positive bounded d this follows
from integer fixdiv(d,30Q)/2. Of 32768 possible 15-bit values,
min(32768,floor(d/60)+1) pass the gate once d>7.5Q.

| Slot age | Draws allowing continuation | Fraction if uniform |
|---|---:|---:|
| 7.5 s exactly | 32768 (no draw) | 100% |
| 7.5 s + one raw tick | 8193 | 25.003% |
| 15 s | 16385 | 50.003% |
| 20 s | 21846 | 66.669% |
| 30 s | 32768 | 100% |

It is a discontinuity at the strict threshold, not a monotone
decrease as memory ages. Drift/awareness refresh of the shared
slot resets age; a reached visibility calculation that drifts
immediately before firing can bypass this gate entirely.
The table describes **only the gate**, not an empirical firing
probability. Other eligibility, geometry, cooldown, difficulty,
random branches and AI scheduling remain separate. The remaining
shot branch even subtracts bpp_diff from itself (AI.C 1352);
its purported motion lead is a separate possible follow-up,
not a new aim correction in this PR.

## Reactor and restore boundary

A cloaked-player reactor firing branch reads global B for best
gun and direction, rather than a slot or the actual player
position. Uncloaked firing uses ConsoleObject->pos. Its dormant
scan is hybrid: actual position gives distance/direction, but
the ray uses B via player_is_visible_from_object. The multiplayer
branch can assign actual position to B; not covered here.
The normal object mover scans active, not-dead slots in
ascending order and dispatches robot and reactor control there.
Thus B can reflect whichever reached writer preceded a reactor
visit, including an earlier frame. This is not solely dependent
on which robot is nearest the reactor.

For the reached firing branch calc_best_gun chooses largest
raw forward dot (strict improvement; first at tie), rejects
negative maximum, accepts zero. A selected gun with quick
distance >300Q clears hit/seen flags. Exactly 300Q does not
take that rejection. Additional firing guards still apply.

In the packed DGSS candidate the table starts relative to
the **AI block** (variable absolute file offset):

    +8 + 350*184 + 2500*16 = +104408
    slot i: +104408 + 16*i
    within slot: +0 timestamp; +4,+8,+12 position components

All eight records (128 bytes) are serialized. GameTime and the
player timestamp are saved separately. The global B is not
written/read by the AI writer/reader or reset there. The
single-player level initialization and reactor initialization do
not explicitly reconstruct B from the saved table. As in the
previous queue investigation, condition the first consumer on
no intervening B writer: a fresh process with no earlier
writes has zero-initialized B; an existing process can retain
a different value. In a bounded two-gun synthetic example with
gun origins (+Q,0,0),(-Q,0,0), pointing outward, B=0 selects no
gun (both dots negative), B=(100Q,0,0) selects gun 0,
B=(-100Q,0,0) selects gun 1. The stored player/AI bytes can be
identical. No original runtime demonstration, no assertion
that these are original gun coordinates. Random generator
draws were supplied, not reconstructed from the file.

## Editor renewal is not a pickup

The current player-only timed-effect planner in
`modern/core/dms_fields.c:dms_extend_timed_effect_patch`
sets the player cloak bit and copies GameTime to player+84
(start); it does not change the AI table or private process
global. The independent stream contract
`modern/core/dms_d1_edit_integrity.c` enforces preservation
of all other bytes. A pickup when previously uncloaked instead
refreshes all eight AI memories as well. For a synthetic saved
table T=8Q, P=(16Q,0,0), now=20Q and actual=(100Q,0,0),
both player start values become 20Q. A reached first visibility
calculation with positive axial draw in the edited case drifts
the old P by 96Q to 112Q; the pickup case remains at 100Q.
The old-vs-new global B comparison is 16Q vs 100Q on entry.
The other seven slots are correspondingly stale or refreshed.

This does not invalidate an editor-created renewal. The agreed
operation is a player-only effect edit, not a reconstruction
of a real pickup or an implicit AI reset. Do not silently add
128 bytes of changes or require the eight clocks to equal the
player clock. The extended C89 byte-contract unit test uses a
deliberately synthetic opaque 128-byte tail after the player
window and verifies acceptance for the player-only edit and
rejection of a pickup-style tail refresh outside its intent.
It does not establish a complete valid save or permission to
write one.

![Slot age gate and same-bytes reactor witness](../research/figures/d1-cloak-gate-restore.svg)

## Reproduction

PR [#265](https://github.com/ixylon88/DescentMaster-Revival/pull/265).

From the repository root, use a separately obtained original
source checkout at the pinned revision and an empty temporary
directory for compiled tools.

```sh
B=$(mktemp -d)
src=/path/to/pinned/descent-source
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -shared -fPIC modern/core/dms_d1_normal.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/math.so"
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all modern/core/dms_d1_edit_integrity.c modern/tests/test_d1_edit_integrity.c -o "$B/intent-test"
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all modern/core/dms_d1_effect_timing.c modern/tests/test_d1_effect_timing.c -o "$B/timing-test"
"$B/intent-test"
"$B/timing-test"
python3 modern/tools/verify_d1_cloak_belief.py --source "$src" --library "$B/math.so"
python3 modern/tools/verify_d1_cloak_belief.py --source "$src"
```

Local tools Python 3.12.16 and GCC 14.2.0. Expected: 14 pinned
source blobs and working files, 350 slots and 122500 alias
pairs, 7401 bounded drift comparisons, 240 ordered visit pairs,
393216 possible age-gate draws; raw diagonal/axial vectors,
split target, snapshot gun and renewal witnesses. 62342
arithmetic checks with existing C89 helpers (no original
assembler executed); independent 56 edit-integrity checks
and 25 timing checks. Exact original game/port behavior
remains untested. Future: robot weapon aim and intended
versus reached motion prediction, difficulty offsets and
gun-origin targeting.
