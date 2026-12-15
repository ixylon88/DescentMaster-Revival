# Saved normal polygon weapon inner model (PR #156)

Refs #54, #153–#155. Follow [override validation](D1_OVERRIDE_VALIDATION.md).

## Actual restored object consumer

The packed 115-byte weapon record begins with the signed-byte
render type, outer model and inner model, respectively, at offsets
0, 1 and 2 ([WEAPON.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.H#L140-L156)).
The nominal producer selects RT_POLYOBJ for polygon weapons
([LASER.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L219-L243)), but the restored
object's actual renderer dispatches
([OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L858-L865)).
The nominal weapon render byte therefore cannot be used to exempt
a saved OBJ_WEAPON/RT_POLYOBJ from the inner model check.

The override branch draws only the saved outer model. In the
non-override branch the outer draw comes first, and a weapon with
a nonnegative inner byte may trigger a second draw when the quick
viewer distance is below twice the current detail scale
([OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L674)).
Both draws receive the object's same saved orientation, angle
array and subobject flags. They select independent starting model
descriptors and their own LOD chains: flags zero selects whole
model / LOD; flags nonzero bypasses LOD and accesses the selected
root indices ([POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L532-L607)).
The save loader resets the alternate network texture selector to
−1 ([STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L948-L954)); the restored
normal draw uses its selected model's own texture list, not the
ten-slot override array.

Let p be the unsigned 32-bit saved part mask (+252), a the saved
outer ID (+188), v the signed override (+256), and i the signed
inner-model byte indexed by the already bounded weapon ID.

- On an occupied normal polygon record, apply the existing outer
  declared/physical model and mask rules.
- Only for actual OBJ_WEAPON, RT_POLYOBJ, v = −1 and i >= 0:
  require i < declared model count and i < 85, 1 <= n(i) <= 10
  and p < 2^n(i). Treat every such conditional draw as potentially
  reachable; a saved camera distance cannot prove permanent safety.
- Raw inner bytes 128..255 decode as negative; the original
  greater-than-minus-one comparison skips **all** of them. Zero
  is an active model ID. No extra inner check on the override
  branch (including override texture 0), other types/renderers or
  unused slots.
- No check on nominal producer's inactive outer/inner bytes is
  added here. No new network or later model-transition rule.
  All declared LOD chains and normal texture lists already pass
  independent checks; there is no additional LOD traversal.

![Shared mask, different declared roots](../research/figures/d1-inner-model-validation.svg)

The metadata reader retains the raw inner byte in its existing
weapon scan (30 logical bytes per metadata instance, undeclared
slots zero). No extra resource bytes or heap read/allocation.
The C89 part predicate is shared for both draws; the ctypes layout
is extended accordingly. Failure remains an object resource
diagnostic, not a blanket PIG rejection or write authorization.
DOS/Win16 stack usage and alignment remain unmeasured.

## Verification

Strict C89/UBSan: 1297 PIG + 85 resource checks, zero failed
(previous 1282 + 64). 14 new integrated cases (10 pass, four
expected resource failures in objects, counters cleared), all
17 streaming test groups pass. Fourteen Python self-tests pass.

The new independent signed-byte/set oracle composes the merged
#155 object predicate with the possible inner draw. 72 generated
finite model graphs, synthetic actual/nominal sender divergence,
signed sentinels and range boundaries, mask capacities, inactive
selectors; retained reference PIG copies mutate only one field.

| Matrix | Accepted | Rejected | New rejections vs #155 | Total |
|---|---:|---:|---:|---:|
| Synthetic object comparisons | 12336 | 43599 | 3066 | 55935 |
| Reference record comparisons | 901 | 318 | 0 | 1219 |
| Reference PIG field/record comparisons | 7372 | 5732 | 1364 | 13104 |
| Total | 20609 | 49649 | 4430 | 70258 |

All comparisons agree. All 661 original polygon records from
15 matching in-level saves pass. Only one polygon weapon record
is present and none activates the possible inner draw: real
original positive coverage is absent. Synthetic and targeted
disposable resource copies are the positive/negative coverage.
Five matching installation occurrences, unchanged reference
archive. Previous #155 matrix rerun against #154: 12230 synthetic
and 23796 reference cases, unchanged 3192/9038 and 8593/15203
outcomes. Not a full save validation or a game run.
See [reproduction](../../modern/tools/D1_INNER_WEAPON_VALIDATION.md).
CI separate.

Next: bound actual later model replacements (dying/dead table
refs plus caller-specific masks/override when a model changes),
distinguish producer-side weapon model initialization from the
already checked restored consumer. Optional network, coordinates,
cache and full writer integration remain open.
