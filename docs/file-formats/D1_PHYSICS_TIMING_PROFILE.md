# D1 Registered: Ghosty, rapid fire and turbo snapshot profile

Refs #54; [PR #238](https://github.com/ixylon88/DescentMaster-Revival/pull/238) follows [PR #236](https://github.com/ixylon88/DescentMaster-Revival/pull/236).
These are conservative scope restrictions, not a diagnosis of corruption
or a blanket prohibition of cheats. Lunacy qualification is separately
deferred in [#237](https://github.com/ixylon88/DescentMaster-Revival/issues/237).

## Source and layout

Pinned [public revision f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The source was fetched at that revision; a `git grep` over MAIN for
`Physics_cheat_flag|Laser_rapid_fire|Game_turbo_mode|Cheats_enabled|RealFrameTime`
and the following exact Git blobs establish the relevant consumers.
The duplicate TEMPGAME.C and G.C occurrences are not taken as additional
released-game consumers.

| Source | Git blob | Observation |
|---|---|---|
| [STATE.C 677–682](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L677-L682), [757–762](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L757-L762), [917–921](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L917-L921), [1038–1057](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1038-L1057) | `49acde87f394f336ab9167b3970d701ad7494204` | Prefix/footer persistence and reset of weapon deadlines to GameTime on in-level restore |
| [FVI.C 1149–1187](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1149-L1187) | `b80747581e13ce2c2af220b410a66d2cd896d925` | Local-player doorway override before recursive child traversal |
| [PHYSICS.C 1053–1094](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L1053-L1094) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | Closed-door corrective pushback skipped for player object when active |
| [LASER.C 1037–1105](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1037-L1105), [1369–1385](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1369-L1385) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Primary-loop and secondary scheduling intervals selected by full magic equality |
| [GAME.C 1283–1298](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1283-L1298), [2269–2307](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2269-L2307), [3158–3176](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3158-L3176) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | Turbo doubles time before saving RealFrameTime and clamping; firing eligibility; cheat toggles |
| [KCONFIG.C 1555–1558](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/KCONFIG.C#L1555-L1558), [1979–1982](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/KCONFIG.C#L1979-L1982), [2088–2105](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/KCONFIG.C#L2088-L2105) | `009f83a187ee68b0ee51457fd6f23b32d4335ebe` | Turbo scales keyboard durations, then ordinary controls clamp to frame time, pitch to half |
| [FUELCEN.C 791–851](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L791-L851), [859–872](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L859-L872) | `8af10e2644805f1dd41a73df71b24198d386c0bd` | Active type-3 station uses RealFrameTime for countdown; flash arithmetic after threshold |

F=N-24 for the fully consumed in-level DGSS-v7 stream. These
are little-endian 32-bit words. Neither the cheat-enable truth flag
at 0x1437 nor a noncanonical truth value is evidence of a particular
cheat mode. Use the actual consumer test.

| Setting | Location | Original active predicate | New scope |
|---|---:|---|---|
| Ghosty / Physics_cheat_flag | F+16 | equals 0x00BADA55 | hold |
| Laser_rapid_fire | F+4 | equals 0x00BADA55 | hold |
| Game_turbo_mode | 0x143b | nonzero | hold only when saved destroyed flag is nonzero and a type-3 station exists |
| Cheats_enabled | 0x1437 | nonzero, including score/UI/key consumers | unchanged |

## Ghosty: topology is not passability

A side with a nonnegative child index may be made flyable for a
query whose object index equals the local player's, despite a closed
door. The normal doorway computation still runs. This OR operation
does not create a child for a solid or external face with a negative
child index. A subsequent player-object correction that would
push the ship back behind a closed door is skipped as well.
Current topology, side and saved-position checks remain necessary;
they do not simulate that altered traversal or certify its reachable
collision path. Hold active Ghosty conservatively, without changing
resource checks, rejecting dormant lookalikes, or rewriting the word.

## Rapid fire: time step is not a resource-row replacement

Let Q=65536, w be the normal PIG fire_wait, and n a scheduled
deadline. With exact magic the increment becomes
r=floor(Q/25)=2621 (about 0.04 s). Primary scheduling adds r
instead of w in its loop; secondary scheduling assigns GameTime+r
instead of GameTime+w. Flare has its own separate deadline.
The restored in-level deadlines start at saved GameTime.
This is not a change to weapon identity, projectile row or fire_count.

For a **conditional local loop model** with current deadline
one maximum FrameTime behind GameTime (D=13107), positive wait,
no reset, no break and continued eligibility, N=floor(D/w)+1
iterations are possible before the deadline exceeds GameTime.
With a synthetic ordinary w=16384 (0.25 s), N=1.
With r=2621, N=6 (last due offset 13105).
The primary loop accumulates a firing return value and uses it
in signed energy multiplication/division by fire_count. Timing,
resource availability and shooting count are not independently
interchangeable. Existing route evidence does not qualify this
multi-shot timing path; hold exact rapid-fire magic initially.
This model is not a measured fire rate or global six-shot bound.

## Turbo: two time domains

For nonnegative, representable raw elapsed time e and turbo truth t,
let R=(t?2:1)e and B=min(floor(Q/5),max(floor(Q/150),R)).
In the ordinary released game (not debug, demo or arcade overrides),
GAME.C copies R to RealFrameTime **before** clamping FrameTime to B.
The existing ordinary FrameTime predicates therefore retain the
same interval [436,13107]. Keyboard input is also amplified, but
the final normal control clamp retains [-B,B] (pitch half).
Those local bounds do not certify every simulation effect.

The reactor station countdown uses R rather than B when the
destroyed flag is nonzero. E.g. e=9830 raw (about 0.15 s):

| | RealFrameTime R | FrameTime B |
|---|---:|---:|
| Normal | 9830 | 9830 |
| Turbo | 19660 | 13107 |

For a synthetic old timer 15000 raw units below the 30-second
threshold, the normal addition does not cross it, but the turbo
addition does. With an intentionally extreme old timer
INT32_MAX-9830, normal addition reaches INT32_MAX and turbo
addition exceeds it. These are arithmetic witnesses only, not
claims about ordinary reachable game states or actual crashes.
The source applies no same-size clamp to RealFrameTime even
without turbo. **Normal countdown timing still needs separate
qualification**; no bound on arbitrary real elapsed time can be
inferred from a static save. Future transitions into a countdown
and debug/demo/arcade paths also remain outside this snapshot proof.

![Cheat-dependent consumers and separate time domains](../research/figures/d1-physics-timing-profile.svg)

## Shared gate and tests

After exact EOF preserve the earlier session, painting and Lunacy
diagnostic precedence; then check Ghosty, rapid fire, and finally
the turbo/active-countdown conjunction. The prefix retains only the
turbo truth bit while the existing streamed station types and destroyed
word identify the active consumer. No extra reads/heap allocations;
the same common reference path is used by direct, installation,
review, preparation and recovery observers. Status UNSUPPORTED (3)
with `active Ghosty mode`, `active rapid fire`, or
`turbo reactor countdown`. Earlier errors and shape-only/between-level
form checks retain precedence. No new receipt fields, normalization,
production gate or UI changes. Other turbo cases remain INCOMPLETE,
not newly qualified or authorized.

Use the strict C89 + UBSan build and seven local commands in
[the resource-context contract](D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
The existing installation script also runs the independent integer
witnesses and a 2×3×5 station/destroyed/turbo matrix, exact-magic
lookalikes and earlier diagnostic precedence. All files synthetic.

Local GCC 14.2.0: 445/445 structure checks, 95 installation
observations (3 magic holds, 4 inactive controls, 8 turbo countdown
holds, 22 controls, 3 earlier errors newly added), 10 footer holds
each in direct/guarded review and recovery-pair matrix (37 pair
observations, 66 single candidate comparisons), guarded stage and
streaming regressions passed. Python syntax checked; SVG rendered.
Native CI separately extends V2/V3 preparation and activation
(each nine new held preflight observations) and coherent V3
receipt recovery (18 new held observations in three states and
both operations). Native CI on implementation commit
`d34ee2f6d985c347f102a45fe4d8be210dbe37e3`:
[modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50686114222)
(GCC/Linux and MSVC/x86) and
[legacy Win32 CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50686114328)
passed. The [native MSVC log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50686114222/job/156402490588)
records 445/445 structure checks, ten footer holds each in
guarded review and recovery-pair testing, and the following:

| Native matrix | New Ghosty/rapid holds | New turbo countdown holds | Total observations |
|---|---:|---:|---:|
| V2 continuous preparation | 6 | 3 | 92 |
| V3 continuous preparation | 6 | 3 | 148 |
| V2 forward activation | 6 | 3 | 96 |
| V3 forward activation | 6 | 3 | 173 |
| V3 coherent receipt recovery | 12 | 6 | 221 |

All 36 new preflight observations held before Stage/receipt
creation or any move; all 18 new consistent-receipt recovery
cases held with matching reactor-level resources for the turbo
cases. Full synthetic byte and identity comparisons passed;
prior activation capability 805/805 and transaction ancestry
51/51 also passed. No original-game tests in this increment.

Follow-up: [shared reactor station timer arithmetic](D1_REACTOR_COUNTDOWN_ARITHMETIC.md)
adds a conservative conditional envelope independent of turbo.
Next: bound rotation-velocity additions and delimit remaining
consumer predicates; the production-gate roadmap is unchanged. Support the deferred variants only after
targeted original-game and regression qualification.
