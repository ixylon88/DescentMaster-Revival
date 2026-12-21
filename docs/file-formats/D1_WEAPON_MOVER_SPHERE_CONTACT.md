# D1 initial moving weapon sphere prerequisites

[PR #251](https://github.com/ixylon88/DescentMaster-Revival/pull/251)
continues #54 without enabling any production writes. This is a
conditional frozen-snapshot query, not an engine simulation. See the
[player sphere](D1_PLAYER_OBJECT_SPHERE_CONTACT.md) and
[player weapon relation](D1_PLAYER_WEAPON_RELATION.md) contracts.

## Pinned source

DOS source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
the table supplements the exact source table in PR #250.

| Source | Git blob | Evidence |
|---|---|---|
| [LASER.C 143–175, 911–1026](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L143-L175) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Ordered relations, controller speed changes and deletion |
| [COLLIDE.C 1978–2033](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1978-L2033) | `a1f69c859ffda308c8f0b5a688f857d7c70c600c` | Pair table |
| [FVI.C 835–848, 1055–1092](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1055-L1092) | `b80747581e13ce2c2af220b410a66d2cd896d925` | Candidate relation before radius; robot reduction |
| [PHYSICS.C 590–749](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L590-L749) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | Drag/velocity integration and FVI request |
| [OBJECT.C 1918–2005](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1918-L2005) | `abecf7abceb472073d56a69375a301185520a731` | Life decrement, controller, deletion, movement |
| [WEAPON.H 140–184](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.H#L140-L184) | `17cb66bd1eab01b16361c766a3af4a3a4a505db7` | Packed weapon metadata |
| [VECMAT.ASM 428–472](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L428-L472) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Quick magnitude |

![Ordered weapon relation, drift selection and candidate matrix](../research/figures/d1-weapon-mover-sphere.svg)

## Ordered relation (candidate C, mover M)

The first matching direct-parent branch terminates the predicate.
Neither stored parent type nor controller selects the relation;
the parent slot is compared, not dereferenced.

| Reached branch | Exclude candidate? |
|---|---|
| C is weapon, parent slot/signature match M, C is not proximity (16) | Yes |
| Same direct match, C is proximity | Only if created(C) + 2Q >= saved GameTime + F, both signed additions qualified |
| No first match; M is weapon, parent slot/signature match C | Yes, no creation-time check |
| Neither direct match; both weapons, equal parent signatures, neither proximity | Yes |
| Otherwise | No |

Q = 65536, F = 13107. The first matching but expired proximity branch
returns unrelated immediately, even for mutual parents. It does not
fall through to the reverse test. Siblings require equal parent
*signatures*, not equal parent slots or weapon IDs, notwithstanding
the original comment. The raw comparison is not historical identity.
Unreached time arithmetic (including overflow) is not an error.
Shared forward relation arithmetic preserves PR #250 exactly.
The separate optional modern-engine extension is tracked in
[Descent-Win64 #138](https://github.com/ixylon88/Descent-Win64/issues/138);
do not silently fix the original rule in the editor.

## Conditional saved-velocity subset

After earlier record/resource/spatial checks, mark an occupied
OBJ_WEAPON (5) with MT_PHYSICS (1), no pending-death bit, an accepted
center without an outside-face bit, nonzero saved velocity, zero
saved linear drag and lifeleft >= F (including immortal sentinel).
Only CT_NONE (0) or CT_WEAPON (9) is in this slice. The former does
not run the laser controller. For the latter, require a declared
weapon, non-homing, not Fusion (14), zero resource weapon thrust,
and a checked quick magnitude >= 2Q. The speed threshold means
the phase-dependent slow-projectile deletion cannot fire, independent
of the positive resource speed and flare exception. It is conservative:
slower weapons, including otherwise legitimate exceptions, are not
covered here.

For sorted unsigned absolute components x >= y >= z:

    q = floor(y/4) + floor(z/8)
    quick = x + q + floor(q/2)

Use the existing checked quick-magnitude helper; unrepresentable
magnitude does not qualify the slice. Zero saved drag bypasses
linear acceleration/drag, even with saved thrust/flags. Zero
resource thrust is separately necessary for the CT_WEAPON speed
cap to be skipped, not a substitute for zero saved drag.

PIG declared weapon rows: base 57832, stride 115, packed thrust
at +93 (four bytes); the combined FVI summary retains a nonzero
selector for up to 30 declared rows. Undeclared bytes are ignored;
the per-consumer metadata interfaces are unchanged.

For each coordinate compute the initial displacement and endpoint:

    d = floor(v * F / Q)
    b = a + d

Reuse checked signed 32-bit multiplication scaling and addition.
An all-zero quantized displacement does not query any target.
No claim of a runtime frame at this exact duration is made.

## Candidate scan and geometry

Use only saved candidates in the mover's saved segment; skip self,
free and pending-death slots. Before geometry, apply the ordered
relation above. The single-player weapon pair table enables robot
(2), hostage (3), player (4), weapon (5), debris (8), control center
(9), clutter (11); powerups (7), cameras (6), and other types are
not enabled. Physical walls are not object targets here. For an
unrelated enabled pair, use the full saved mover radius and full
saved target radius, except target robot with nonzero resource
attack_type receives the checked three-quarter radius reduction.
Reuse the existing finite vector-sphere prerequisite. Do not select
earliest hits, infer wall visibility, or calculate damage/impulses.

After the previous player scan, seek through the same bounded input
stream using a 44-byte mover bitset, one mover and one target record
(264 bytes each). At most 350 * (350 + 1) records (~32.43 MB) in
the worst-case extra scan; no whole object table copy or new file
handle. Earlier diagnostics have precedence. Four new UNSUPPORTED
sections:

- weapon FVI destination profile — mover record end
- weapon FVI object relation profile — target record end
- weapon FVI object radius profile — target record end
- weapon FVI object sphere profile — target record end

Preview remains independent. A skipped slice is not proof of
safety. Other controllers, homing, Fusion, powered speed capping,
nonzero drag, slow deletion phase, rotation, earlier object visits,
candidate movement, wall/transparency, all-frame coverage,
recursive traversal, hit selection and collision response remain
outside this diagnostic. There is no new write authorization.

## Reproducible evidence

GCC 14.2 strict C89 and UBSan: 204 object, 1,494 PIG, 445 structure
and 113 native read-scope checks passed. Python 3.12: 24,168 prior
player relation plus 24,480 ordered-pair comparisons (269 asymmetric
pairs, 103 expired terminal results, 950 reverse visits, 420 siblings);
256 pair-table comparisons; 11 matching pinned source blobs.
47 dedicated streaming fixtures including exact endpoint signed
headroom, all passed as part of the full streaming suite; 245
installation observations (5 new holds, 6 controls). Combined PIG
differential: 768 legacy summary, 32 PIG and 28 integrated snapshot
comparisons; guarded review, recovery pair, stage preparation and
installation review passed locally.

Existing native Win32 workflows exercise three additional holds
per create/activate variant and six coherent V3 recovery holds.
See PR for actual CI results. No real private save/game-load run,
no new workflow, no private assets. Commands in
[the tool guide](../../modern/tools/README.md#d1-initial-moving-weapon-sphere-prerequisites).
