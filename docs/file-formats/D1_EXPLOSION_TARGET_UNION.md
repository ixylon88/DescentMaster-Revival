# D1 DGSS v7: scheduled nonpolygon explosion target union

Increment for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54)
and [#158 polygon transitions](D1_EXPLOSION_TARGET_MODELS.md).

## Source-derived access

The saved render union starts at 188 in the 264-byte object.
Its first signed little-endian 32-bit word is a polygon model number
or, for the clip consumers, a vclip number. The frame timer begins
at 192 and the frame byte at 196. Other renderers need not
interpret this word. In the pinned published DOS source,
`OBJECT.H:386–398,440–444` declares both layouts in the same union.

`FIREBALL.C:938–950` indexes Dead_modelnums through the polygon
member **without testing the renderer**. A nonnegative in-range
index into the physical 85-entry array is necessary, independently
of the number N of declared polygon models. The signed value -1
is the *result* sentinel, never a valid index. For a present result
the helper writes the value back to that same union word and sets
OF_DESTROYED, leaving the renderer, controller and remaining union
bytes unchanged. Otherwise it hides the player or marks the target
for removal. `FIREBALL.C:1100–1132` selects Dying only for a polygon
target; both delayed spawn and delete may reach the deletion helper.

The following checks apply to each initially occupied, unflagged
nonpolygon target of an already saved active explosion stage,
using the unchanged #158 selection and targeted reread. No target
is simulated or modified.

| Consumer after a present Dead result | Requirement |
|---|---|
| RT_HOSTAGE (4), RT_POWERUP (5) | defined clip in 0..69 and preserved frame less than its frame count |
| CT_POWERUP (13), even if hidden | defined clip, positive frame duration; existing bound on initial signed frame-time subtraction |
| Other supported nonpolygon renderers, without CT_POWERUP | no immediate clip-union read established |

Both requirements apply when controller and renderer consume the
clip. FIREBALL drawing uses object ID, WEAPON_VCLIP uses weapon
metadata, LASER does not take its clip/model from this union.
See OBJECT.C:856–887, POWERUP.C:193–208,241–247, HOSTAGE.C:335,
FIREBALL.C:376–381, VCLIP.C:105–116 and LASER.C:68–100.
The normal current-object check and polygon draw transitions
remain separate. The structurally unsupported RT_MORPH is not
made valid by this increment.

## Bounded metadata

Dying and Dead both have 85 physical signed 32-bit slots. Dying
continues to summarize just declared sources. Declared source
links in both tables still require -1 or a declared model ID.
For all Dead slots including undeclared capacity, encode:

- 0: raw -1 (no overwrite);
- 1..85: raw 0..84 plus one;
- 255: all other present values (equivalent for the immediate
  bounded clip consumers).

Unused Dead capacity is classified, not globally rejected. This
supersedes the unused-Dead-slot skip in #157/#158. It deliberately
does not preserve the exact arbitrary raw value for later
simulation. No extra logical metadata bytes, allocation, stack
array or complete pass. Read 4(85-N) additional bytes (28 for
N=78); at most 340. A dormant union receives no invented clip
restriction. The existing explosion-target diagnostic section
is used for both union branches.

## Limitations

This is a scoped snapshot access/draw check, not an explosion
simulation. Repeated/ordered stages, reusing a changed word for
another Dead index, target liveness/identity and unguarded accesses
elsewhere in the spawn sequence (including the robot sound lookup),
mixed polygon/controller states, numeric physics, other producers,
and unscheduled future explosions remain open. The original game,
Windows and legacy targets have not been executed in this increment;
no write authorization is added. The reference saves do not contain
positive original scheduled-stage examples.

[Reproduction and public source IDs](../../modern/tools/D1_EXPLOSION_TARGET_UNION.md)
· [German research continuation in PR #159](https://github.com/ixylon88/DescentMaster-Revival/pull/159).
Canonical journal integration is pending; the full existing document
transfer was blocked.
