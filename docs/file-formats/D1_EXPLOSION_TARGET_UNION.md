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

## Secondary explosion: physical robot sound-field index

Follow-on on the same branch. The spawn sequence at
[FIREBALL.C:1045–1087](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1045-L1087)
selects a secondary explosion clip, creates an explosion and
conditionally handles contained objects. The subsequent
`Robot_info[del_obj->id].exp2_sound_num` read is **not** guarded
by an object-type predicate. The sound result's sign is tested
*after* indexing. In contrast, the direct delete path does
not read that robot field.

The saved object ID at byte 5 is unsigned (OBJECT.H:404–405).
ROBOT.H:182 defines 30 physical entries, ROBOT.C:111 allocates
the array, and BM.C:138–139 reads the declared count separately
from all 30 entries. If N robot types are declared, an actual
robot still needs its existing ID < N predicate. But a
nonrobot target of a scheduled spawn may safely address the
physical slot N..29 for this specific access. Do not require
a robot type or ID < N for all targets. The raw 255 object ID
is not a sentinel; object type 255 denotes an unused slot.

The additional physical predicate for an active, occupied,
unflagged target is ID < 30 whenever the saved spawn stage is
active. It is evaluated independently of the earlier model
and union checks during the same targeted reread. Diagnostic:
`explosion spawn robot index`, resource status 8, after reading
the target record. No PIG changes, metadata bytes, extra file
reads, full object pass, writer or authorization change.
A source flagged for deletion remains excluded by the prior
stage collector. Direct delete alone and negative/inactive
spawn markers do not trigger this predicate.

The physical bound does not validate the sound value at the
selected slot, its translation, the selected explosion clip
or the contained-object producer. The published DIGI.C
implementation of the positional link entrypoint is stubbed
at lines 1675–1679; do not infer retail sound behavior from
that stub. Actual DOS executable behavior, rather than a
source-only sound call, must be established separately.
The original-game runtime was not executed for this increment.

### Deutschsprachige Erläuterung

![Physische Robotertabelle und aktive Spawn-Stufe](../research/figures/d1-explosion-spawn-robot-index.svg)

Beim Spawn greift die Engine auf die Roboter-Metadaten zu,
auch wenn die Objekt-ID zum Beispiel eine Geisel oder ein
Dekorationsobjekt bezeichnet. Für eine tatsächlich belegte
Robotereinheit ist die bisherige Bedingung i < N nötig;
für den zusätzlichen unbedingten Arrayzugriff genügt zunächst
0 ≤ i < 30. Die beiden Bedingungen sind nicht gleich:
Bei N = 24 sind die Plätze 24 bis 29 physisch vorhanden,
obwohl sie keine deklarierten Robotertypen bezeichnen. Ob das
dort gelesene Soundfeld sicher weiterverarbeitet werden kann,
ist eine gesonderte Frage.

Die Prüfung unterscheidet Spawn von Delete, berücksichtigt
die bisherigen Aktivitätsbedingungen und benutzt die bereits
vorhandene gezielte zweite Objektlesung. Alle 1.057.452
Vergleiche mit dem unabhängigen Orakel stimmen überein.
15 verschiedene zugeordnete Referenzspielstände aus fünf
passenden Installationen: 1.263 aktive betrachtete Objekte,
alle 1.263 IDs innerhalb der physischen Grenze. Keine
originale aktive Explosionsstufe; Referenzvarianten wurden
hypothetisch in temporären Puffern geprüft. Die Originaldaten
blieben unverändert.

**Nächster Schritt:** die tatsächlich konsumierten Sound- und
Explosionsclip-Werte der Spawn-Stufe untersuchen, dann
Ziel-Lebensdauer und zeitliche Abfolge. Der vollständige
Forschungsbericht bleibt bei diesem Branch wegen der
blockierten Übertragung des historischen Gesamtdokuments
noch zu ergänzen; kein separates Forschungsjournal angelegt.

## Limitations

This is a scoped snapshot access/draw check, not an explosion
simulation. Repeated/ordered stages, reusing a changed word for
another Dead index, target liveness/identity and unguarded accesses
elsewhere in the spawn sequence (including the value of the robot sound field),
mixed polygon/controller states, numeric physics, other producers,
and unscheduled future explosions remain open. The original game,
Windows and legacy targets have not been executed in this increment;
no write authorization is added. The reference saves do not contain
positive original scheduled-stage examples.

[Reproduction and public source IDs](../../modern/tools/D1_EXPLOSION_TARGET_UNION.md)
· [German research continuation in PR #159](https://github.com/ixylon88/DescentMaster-Revival/pull/159).
Canonical journal integration is pending; the full existing document
transfer was blocked.
