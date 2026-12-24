# DescentMaster X - A save-game editor for Descent I & II

**A research-driven save-game editor for Descent I and II — and an in-depth study of their original game engines.**

Descent Master Revival is an independent project born out of curiosity about
how the original Descent engines work. Its practical goal is to build an
advanced, lightweight save-game editor that understands the data it modifies
rather than simply changing values at known offsets. The editor serves both
as a useful tool and as a working demonstration of the research and software
engineering behind it.

A Descent savegame is a snapshot of a complex running game. Understanding it
requires studying the engine's binary formats, fixed-point arithmetic, 3D
geometry and segment topology, object relationships, robot AI, physics,
animation and resource management. We investigate these systems using
original source references, executable analysis and genuine game data,
cross-check findings with independent mathematical models and reproducible
tests, and translate them into independently written validation code.
Our focus is on understanding the rules the engine actually uses, including
historical differences between game releases, rather than imposing
assumptions that happen to work on a few samples.

**Data integrity is central to the design.** The intended editor
distinguishes recognizing a file, reading its contents and establishing
that it can be safely edited. It aims to validate the complete game-state
snapshot against the corresponding game resources, independently verify
the intended byte changes, validate the staged result, and only then
activate it with safe backup and recovery mechanisms. This is ongoing
engineering work, not a claim that every format or write path is already
fully validated or that the editor simulates the entire engine.

**One portable ANSI C89 core, multiple generations of PCs.** The shared
core is designed to provide the same format parsing, validation and edit
logic to platform-specific frontends, from 16-bit DOS and Windows 3.x
(Win16) through Windows 95/98/ME and the NT family up to Windows XP
(Win32). Bounded memory use, incremental file access and a separation
of format logic, user interface and filesystem operations are deliberate
design choices. Native Win32 builds already exist; DOS and Win16 remain
planned targets, and compatibility with historical systems requires
actual runtime testing.

The project's historical starting point was
[Descent Master 2.0](docs/reverse-engineering/PROGRESS.md), created by
**Scott Early / StarPoint Software** in 1995–1996. Research into its
Visual Basic 3 implementation and original behavior remains a
preservation effort, separate from the independent C89 editor. The
experimental reconstruction is not the author's original source code;
publishing derived material or a patch requires a separate rights review.

Explore the [independent editor and its architecture](modern/README.md),
the [technical format documentation](docs/file-formats/README.md), and the
illustrated German research journal:
[Volume 1 — engine engineering and mathematics](docs/research/DESCENT_TECHNIK_UND_MATHEMATIK.md)
and [Volume 2 — continuing research and current project status](docs/research/DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md).
For a compact overview, see the [current status and roadmap](#where-the-project-stands).

## About Descent

When Parallax Software released *Descent* in 1995, its engine offered
fully three-dimensional environments and six degrees of freedom on
hardware with very limited memory and processing power by today's
standards. Looking at the original engine through our savegame research
reveals several particularly elegant engineering decisions:

- **Fixed-point arithmetic:** The engine uses 16.16 fixed-point numbers
  for much of its spatial mathematics, avoiding dependence on fast
  floating-point hardware.
- **Shared vertices:** Adjacent segments refer to the same global vertex
  indices. Shared geometry need not be stored repeatedly, and both
  segments can identify the same connecting face.
- **Segment-based world:** The mines are composed of connected
  six-sided segments. Their connectivity allows visibility and collision
  calculations to focus on relevant parts of the environment rather
  than treating the entire level as an unstructured collection of polygons.
- **Conditional triangulation:** Side geometry is reconstructed when a
  level is loaded. The engine can represent a side as a quadrilateral
  or divide it into two triangles, taking planarity, tolerances and
  shared-face consistency into account.
- **Fixed array capacities:** Limits on the numbers of vertices, segments,
  objects and AI path points make memory requirements more predictable.

These design choices illustrate the balance between geometric flexibility,
memory consumption and real-time computation on mid-1990s PCs. They
also help explain why the save format is so closely tied to the engine's
internal representation of the world.

Studying these structures is particularly interesting for this project:
our independent editor also targets memory-constrained DOS and Windows
3.x systems. Some of the same engineering considerations therefore
remain relevant to us today, even though the editor performs a very
different task.

For further reading, see the
[original Descent source code](https://github.com/videogamepreservation/descent),
particularly [segment geometry](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESEG.C)
and [segment structures](https://github.com/videogamepreservation/descent/blob/master/MAIN/SEGMENT.H),
as well as our [spatial geometry research](docs/file-formats/D1_SPATIAL_RESEARCH.md).

For a continuously updated, illustrated account of the engineering and
mathematics explored by this project, see
[Descent – Technik und Mathematik der Engine (German research journal)](docs/research/DESCENT_TECHNIK_UND_MATHEMATIK.md).

## Why all the trouble with data we don't even edit?

Why would a savegame editor that changes shields, energy or ammunition need
to understand robots, doors, AI paths, textures and level geometry?

Because changing a few bytes safely is not the same as merely knowing where
those bytes are located.

### A savegame is a snapshot of the engine's state

Descent writes substantial parts of its internal C data structures directly
to disk using `fwrite` and reads them back using `fread`. Some sections have
fixed sizes; others depend on the number of objects, walls, doors or other
records in the current game. The segment-side section even depends on the
number of segments in the original level, rather than carrying its own count.

A simplified example (not the complete on-disk layout):

```text
Save A: [Player][Objects   ][Walls ][Segments  ][AI state]
Save B: [Player][Objects       ][Walls   ][Segments  ][AI state]
```

A wrong count or an incorrect assumption about a record's size can shift
the interpretation of every subsequent section. Even an apparently familiar
header is not sufficient: Registered 1.0 and Destination Saturn both use
DGSS v6, but their saved object records differ by three bytes.

### Individually valid values can form an invalid state

The more difficult problem is the relationship between the stored data.
Objects refer to other objects, segments, models and animations. Robots
refer to points in a shared path pool; doors and materialization centers
refer to level structures. Some of these references can only be verified
against the actual level and resource files used by the game.

For instance, two consecutive points of a robot's path can both refer to
existing segments. If those segments are neither identical nor directly
connected, the path is nevertheless invalid.

Conversely, a seemingly invalid value need not mean that a save is corrupt.
Several original custom levels contain texture index 1056 on open passages,
although the reference resource file defines only 584 textures. The engine
does not render those passages as textured walls. Rejecting or rewriting
that unused value would be a mistake.

### What we mean by validation

| Layer | Question |
|---|---|
| Structural | Does the file have the expected layout, record sizes, counts, section boundaries and exact end? |
| Referential | Do active indices refer to existing records or valid resource slots? |
| Semantic | Are the relationships and stored states consistent with the engine's rules? |
| Context-dependent | Do they agree with the actual mission, level geometry and game resources? |

These checks overlap, but none can be replaced by a matching file signature
or a successful read of the player's energy value.

Our goal is not to rebuild the engine, edit every stored field or prove that
every conceivable game state is playable. It is to understand enough of the
format and its invariants to make supported edits reliably, without
introducing or silently propagating detectable corruption.

The intended write-safety contract is to validate the input, independently
verify the planned byte changes, validate the actual staged output and
only then publish or replace the file. This also applies to saved copies
and restoration of backups. Missing, malformed or ambiguous context must
prevent write authorization rather than invite guesses. The original file
must be preserved on failure.

**That is why we care about data we never intend to edit.** It is part of
the state the original game must load successfully. We deliberately test
against genuine original-game saves and intentionally damaged test copies;
we also preserve the tools needed to reproduce those tests. Final tests in
the original game remain indispensable.

This is an ongoing effort, not a claim that the current editor already
implements the entire contract. See the full-validation work for
[Descent I (#54)](https://github.com/ixylon88/DescentMaster-Revival/issues/54)
and [Descent II (#55)](https://github.com/ixylon88/DescentMaster-Revival/issues/55),
the [D1 format research](docs/file-formats/D1_REGISTERED_VALIDATION.md),
[historical format variants](docs/file-formats/D1_HISTORICAL_FORMATS.md),
[geometry and texture research](docs/file-formats/D1_SEGMENT_GEOMETRY.md)
and [reproducible research tools](modern/tools/README.md).

### Resource-aware validation architecture

![Resource-aware validation architecture](docs/research/figures/validation-architecture.svg)

A DGSS v7 header alone cannot uniquely identify the game release or
establish the necessary level context. Multiple Registered releases
share the same format number; even identical PIG files may belong
to different executable releases. The selected installation, actual
mission and level, and compatible resource profile must therefore
be checked independently. The resolver follows loose RDL, alternate
mission HOG, then DESCENT.HOG; only absent files or entries allow
fallback.

The solid paths show the research modules and their inputs; the dashed
paths describe the intended shared write-safety integration. Full
input/staged-output validation and write authorization are **not yet
wired into the editor**. See the
[illustrated journal](docs/research/DESCENT_TECHNIK_UND_MATHEMATIK.md)
and [mission resolution and format research](docs/file-formats/D1_REGISTERED_VALIDATION.md).

## Identified game releases and executable builds

The private reference collection now contains six D1 Shareware releases
(1.0–1.4 and **1.5 Test Flight, 3-Level, July 5, 1995**), four D1
Registered version numbers (1.0, 1.4, 1.4a and 1.5), the Anniversary
and Venture 1.4a editions, Destination Saturn, D2 Demo 1.0 and
D2 Registered 1.0/1.1/1.2 (including Infinite Abyss and Vertigo/Venture).
Levels of the World is a level collection, not an additional engine
release. Different editions may share the same executable; different
builds may share the same version number.

See the [complete executable banner inventory](docs/file-formats/EXE_VERSION_INVENTORY.md)
for exact strings, individual executable paths, build dates and
the distinction between found banners and installation labels.
See [historical formats](docs/file-formats/D1_HISTORICAL_FORMATS.md)
for independently investigated file layouts. These are reference
samples, **not a list of supported editor releases**.

## Independent Win32 editor: supported save formats

**Before trying the editor, check the pilot and savegame formats.**
The current independent x86 builds recognize these exact file headers;
this compatibility table does **not** describe the separate historical
Descent Master 2.0a reconstruction.

| Game edition (reference) | Pilot `.PLR` | Save slot `.SG0`-`.SG9` | Support |
|---|---|---|---|
| Descent I Registered (v1.5) | `RLPD` v7 | `DGSS` v7 | Recognized/readable; complete write-safety qualification pending (#54) |
| Descent II Registered (v1.2, Vertigo Enhanced) | `RLPD` v24 | `DGSS` v22 | Recognized/readable; experimental editing requires existing Registered checks; complete validation pending (#55) |
| Descent I Shareware 1.0–1.3 | `RLPD` v4 | No separate save sample | **Not supported** |
| Descent I Shareware 1.4 / 1.5 Test Flight | `RLPD` v5 | `DSSS` v5 | **Not supported**; historical section research only |
| Descent I Registered 1.0 / Destination Saturn | `RLPD` v7 | `DGSS` v6 | **Not supported**; distinct object layouts |
| Descent I Registered 1.4 / 1.4a (including Anniversary/Venture) | `RLPD` v7 | `DGSS` v7 observed in 1.4/1.4a/Anniversary/Venture | Header recognized; release-specific complete validation pending |
| Descent II Registered 1.0 / 1.1 (including Infinite Abyss) | `RLPD` v21 / v23 | `DGSS` v22 | Pilot headers not accepted; save header recognized, variant validation pending |
| Descent II Demo 1.0 | `RLPD` v17 | `DGSS` v19 | **Not supported yet** ([research #52](https://github.com/ixylon88/DescentMaster-Revival/issues/52)) |

The v7/v19/v22/v24 numbers are **file-format versions**, not game
release numbers. The pilot file lets the editor discover corresponding
save slots; its contents are not editable. A matching header alone does
**not** prove that a save is safe to edit. See the
[full compatibility and slot-numbering notes](modern/README.md#supported-pilot-files-and-save-slots)
before using the editor.

## Where the project stands

- **Historical reconstruction and bug fixes:** We have compiled and run
  experimental Visual Basic 3 reconstructions, using
  **[vb3dec](https://github.com/jrmcpeek/vb3dec)** by **Jamie McPeek**
  to investigate the original forms and P-code. A separate, privately
  maintained **corrected variant** includes researched fixes and usability
  corrections rather than merely reproducing every historical defect.
  The documented D1 fixes include the original laser-level increment on
  saving and incorrect level/lives byte offsets; these corrections are
  **proposed and not yet fully regression-tested in the original games**.
  This is functioning experimental work, **not an official release** or
  a fully validated replacement. The
  [private corrected-version research notes](docs/reverse-engineering/V26_PRIVATE_FIX_PLAN.md)
  explain which changes have supporting evidence and which still need tests.
- **Independent Win32 editor:** Native x86 builds exist for historical
  Windows target profiles (**9x/NT4**, **Windows 2000**, **XP**) as well
  as modern Windows. The shared C89 engine can read recognized D1/D2
  saves and provides experimental editing of verified fields, timestamped
  backups and restoration. The stronger, resource-aware write-safety
  contract is still under development and is not yet integrated into all
  editor write paths. Compatibility and game-load behavior remain subject
  to real-system testing.
- **DOS and Win16:** The DOS and Windows 3.x frontends are **planned,
  not yet released**. The shared core is deliberately designed with
  legacy compiler and memory constraints in mind.
- **Original-executable patch:** A potential way to apply researched
  corrections to a user's own copy of the original program, with exact
  version/hash verification, backup and rollback. **No binary patch is
  currently released or authorized.** Publishing modified historical
  executables, derived VB3 source, or a patch remains subject to rights
  review even if the original executable is not bundled.

### Current engineering status and roadmap

*Status: 20 December 2026, through [PR #238](https://github.com/ixylon88/DescentMaster-Revival/pull/238).*

The immediate milestone is a fully validated write path for D1 Registered
DGSS v7 ([#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54)).
The following status refers to the independent research components, not
to production write authorization.

| Component | Status |
|---|---|
| Complete-file structural, resource and geometry validation | Advanced; remaining semantic and identity prerequisites |
| Independent edit intent and actual staged-output comparison | Implemented and independently tested |
| Held file identity, backup/activation and interruption recovery | Experimental Win32 path tested |
| Explicit recovery return and receipt-only archival (schema 3) | Experimental Win32 path tested |
| Directory ancestry | Integrated and tested in experimental schema-3 Win32 scopes |
| Historical resource identity and remaining semantic conditions | Selected-current-context contract defined; conservative footer profile holds added; further semantic qualification open |
| Archive capacity, filesystem and durability boundaries | Open |
| Shared production write gate and editor integration | Open |
| Original-game load/save round trips and final release qualification | Initial rounds passed; full write-path coverage pending |

The latest directory-chain probe passed 3,803 portable assertions and
19 native Windows observations, including a real directory junction
and competing DELETE access. See the
[modern CI run](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50171602751),
[legacy build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50171602733)
and [directory ancestry contract](docs/file-formats/D1_DIRECTORY_ANCESTRY.md).
Integration into the experimental schema-3 scopes subsequently passed
51 new native observations, including junctions, ancestor DELETE
holds and positive activation/return/archive checkpoints. See the
[integration contract](docs/file-formats/D1_DIRECTORY_ANCESTRY_V3.md)
and [modern CI run](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50253215038).
The selected-context policy and two conservative footer-profile
exclusions passed 379 structure checks and the additional
24 native preflight / 12 coherent-receipt recovery holds in
[PR #235 CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50496551312).
These results do not certify the production editor or every filesystem.
The [Lunacy profile](docs/file-formats/D1_LUNACY_PROFILE.md) adds an
explicit unsupported hold for any nonzero saved Lunacy word: the original
activation can change effective difficulty and two AI parameter rows.
410 structure checks, a synthetic difficulty-dependent resource
witness, twelve new native preflight holds and six new coherent-receipt
recovery holds passed in
[PR #236 CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50672069075).
Zero remains eligible for incomplete review, not write authorization.
The [physics/timing profile](docs/file-formats/D1_PHYSICS_TIMING_PROFILE.md)
adds exact-magic Ghosty and rapid-fire holds and a conditional hold
for turbo with an active reactor countdown, preserving ordinary
FrameTime bounds. 445 structure checks, 95 installation observations
(locally), 36 new native preflight holds and 18 new coherent-receipt
recovery holds passed; see
[PR #238 CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50686114222). Deferred active Lunacy support is tracked in [#237](https://github.com/ixylon88/DescentMaster-Revival/issues/237).

The [shared reactor station timer predicate](docs/file-formats/D1_REACTOR_COUNTDOWN_ARITHMETIC.md)
now also handles boss-style hidden reactors and multiple control-center
stations independently of the visible object. It bounds signed
elapsed/flash arithmetic conditionally on next-frame headroom, not
future elapsed time. The raw initial Timer of -1 remains valid.
The [countdown rotation-velocity predicate](docs/file-formats/D1_REACTOR_ROTATION_ARITHMETIC.md)
also reserves asymmetric signed headroom in X/Z for the current
seconds word and consecutive active stations. Earlier movement and
future frames are not simulated; no write authorization.

The [ordinary player rotation integration predicate](docs/file-formats/D1_PLAYER_ROTATION_INTEGRATION.md)
checks reciprocal mass, rotational acceleration and every ordinary
FrameTime using at most twelve full steps plus one partial step per
axis. It distinguishes arithmetic failures from unsupported
noncontractive profiles. The saved inputs are checked conditionally;
the later actual rumble input remains open. The
[banking and orientation multiplication contract](docs/file-formats/D1_PLAYER_BANKING_ORIENTATION.md)
now distinguishes cyclic 16-bit phase narrowing from arithmetic
overflow, and qualifies a conservative weighted row budget for up
to three orientation products. The
[orientation normalization prerequisites](docs/file-formats/D1_PLAYER_ORIENTATION_NORMALIZATION.md)
now also bound the combined square sum and prove a nonzero forward
direction under stationary phase or a sufficient conditioning
certificate. The engine's up-vector fallback remains admissible;
exact output orthonormality and other consumers remain open.
The [ordinary linear integration and first destination predicate](docs/file-formats/D1_PLAYER_LINEAR_INTEGRATION.md)
shares checked reciprocal/step arithmetic with rotation, retains
the original raw linear drag (without the rotational multiplier),
and bounds the first desired position for all ordinary FrameTimes.
A specific overflow witness differs from failure of a sufficient
destination envelope. Control updates, FVI, collision responses and
later frames remain separate; no write authorization.
The [first player FVI wall-mask prerequisites](docs/file-formats/D1_PLAYER_FIRST_FVI_MASKS.md)
also qualify finite-radius plane-mask arithmetic of the saved
start segment and the whole ordinary destination box. Individual
face candidates are not collisions; a special radius-one guard
covers the isolated negative-saturation dip. The [ordinary finite-radius
face contact diagnostic](docs/file-formats/D1_PLAYER_ORDINARY_FACE_CONTACT.md)
now also checks the exact maximum ordinary frame's first-segment
ordinary candidates: offset plane, signed projection, first outside
edge, rounded length and vertex-only suppression. The
[special starting-overlap diagnostic](docs/file-formats/D1_PLAYER_SPECIAL_FACE_CONTACT.md)
also checks the first selected edge, fixed closest-line parameters,
strict tolerance and original unclamped returned point at the same
exact frame. A failed historical parameter calculation is a distinct
hold, not a no-hit. The [object sphere diagnostic](docs/file-formats/D1_PLAYER_OBJECT_SPHERE_CONTACT.md)
qualifies initial recorded nonweapon pairs at the same exact frame:
radius reductions, finite movement range, strict tangent, coarse
fixed root and the original numeric return. The [player weapon relation](docs/file-formats/D1_PLAYER_WEAPON_RELATION.md)
now qualifies the ordered parent slot/signature filter and the exact
proximity deadline with the advanced maximum-frame clock before
including unrelated weapons in the same full-radius test. The
[moving weapon diagnostic](docs/file-formats/D1_WEAPON_MOVER_SPHERE_CONTACT.md)
adds the full ordered parent/sibling relation and initial same-segment
sphere prerequisites. The [weapon speed and linear profile](docs/file-formats/D1_WEAPON_SPEED_LINEAR_PROFILE.md)
extends that subset to the nonhoming, non-Fusion resource speed cap
followed by saved thrust and contractive drag at the exact maximum
ordinary frame. Other controller/movement profiles, all-frame
weapon coverage, recursive traversal, hit selection and response remain open.

The [AI snapshot contract audit](docs/file-formats/D1_AI_SNAPSHOT_AUDIT.md)
consolidates movement, paths, shared memory, timing and robot producers.
Current structural acceptance is not semantic or installation-identity
qualification; the candidate remains incomplete. The audit prioritizes
conditional AI reference consumers before remaining frame-dependent arithmetic.
The [consumer-reference follow-up](docs/file-formats/D1_AI_CONSUMER_REFERENCES.md)
confirms the existing danger-cache bound and reports conditional door/station
pairs without new rejection rules. The [phase-dependent clock arithmetic](docs/file-formats/D1_AI_TIME_ARITHMETIC.md)
proves the two guarded local updates for the ordinary frame profile and
separates shared cloak subtraction, drift scale and agitation consumers.
The [awareness and perception timestamp follow-up](docs/file-formats/D1_AI_AWARENESS_TIMESTAMPS.md)
separates awareness decay, timestamp producers, sound-attempt ordering and
portable burst resets. These remain research-only reached-phase predicates;
next are boss and global time arithmetic.

**Next steps, in proposed order:**

1. Qualify remaining semantic predicates within the
   [explicitly selected current installation](docs/file-formats/D1_RESOURCE_CONTEXT_PROFILE.md).
   The user-selected installation is a validation context, not proof
   of historical origin. Fail closed on incompatible, unknown or
   unsupported data; never guess or silently try another installation.
   Continue with remaining actual-frame/control, intersection/collision and timer arithmetic;
   qualification is not implied by the absence of a cheat flag.
2. Set archive-capacity and retention rules, filesystem capability
   boundaries and process-abort versus power-loss guarantees.
3. Connect every D1 Save, Save As and Restore path to one C89 validation
   gate, including independent intent, actual staged-output validation and
   safe activation. Fail closed when validation or platform guarantees
   are unavailable.
4. Present concise validation status, diagnostics and explicit recovery
   choices in the Win32 UI.
5. Complete positive and negative end-to-end regressions and original-game
   load, play, save and reload tests on disposable copies; only then
   qualify the supported D1 Registered write path.

Further work is tracked separately; the detailed engineering record and
reproducible evidence remain in the
[continuing research journal](docs/research/DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md).

| Follow-up | Issues |
|---|---|
| D2 Registered DGSS v22 validation, reusing shared integrity and transaction mechanisms | [#55](https://github.com/ixylon88/DescentMaster-Revival/issues/55) |
| D1 validation refinements: allocation diagnostics and legacy robot-center linkage | [#68](https://github.com/ixylon88/DescentMaster-Revival/issues/68), [#69](https://github.com/ixylon88/DescentMaster-Revival/issues/69) |
| Additional D1 historical layouts and the D2 Demo format | [#61](https://github.com/ixylon88/DescentMaster-Revival/issues/61), [#52](https://github.com/ixylon88/DescentMaster-Revival/issues/52) |
| Timed cloak/invulnerability editing | [#30](https://github.com/ixylon88/DescentMaster-Revival/issues/30) |
| Additional legacy NTFS ACL experiment | [#41](https://github.com/ixylon88/DescentMaster-Revival/issues/41) |
| Architecture overview for the README | [#45](https://github.com/ixylon88/DescentMaster-Revival/issues/45) |
| Separate historical VB3 ammunition-input bug research | [#191](https://github.com/ixylon88/DescentMaster-Revival/issues/191) |

**Platform roadmap:** qualify native Win32 first (modern and individually
tested historical Windows profiles); then Win16 (Windows 3.1/3.11);
then real-mode DOS. The common ANSI C89 parsing and integrity logic is
shared, but filesystem operations and runtime capabilities must be verified
for each platform. A successful legacy build alone is not runtime qualification.

Explore the work:

- [Modern independent editor, build profiles and tests](modern/README.md)
- [Descent I/II weapon and projectile reference (including historical D1 releases)](modern/WEAPONS.md) - [DOS/Windows 9x plain text](modern/WEAPONS.txt)
  ([read-only generator](modern/tools/generate_weapons.py), requires privately supplied game data)
- [Historical reverse-engineering progress](docs/reverse-engineering/PROGRESS.md)
- [Game-save format research](docs/file-formats/FIELD_READER.md)
- [Release streams and publication safeguards](docs/RELEASE_POLICY.md)

**Preservation and rights:** This is an independent, unofficial project,
not a release by Scott Early or StarPoint Software. The repository does
**not** distribute the original Descent Master executables, VBRUN300.DLL,
Descent game assets, private save files or recovered third-party source.
The corrected historical reconstruction is retained privately pending
publication permission and validation. Publication of reconstructed
material, modified executable versions **or a stand-alone patch** requires
appropriate rights review; merely distributing changed bytes instead of
the original EXE does not by itself establish permission. Original and
independent code must not be treated as having the same license.

## Releases

See [release policy](docs/RELEASE_POLICY.md). The historical program was
named *Descent Master 2.0*; versions of this new project are separate.

## Research progress

The project has reconstructed four VB3 forms (86 controls), extracted 44
procedures from the original Windows executable, and cross-checked historic
Descent I/II save layouts. The early private research archive reached **version 13**;
later experimental VB3 builds **compiled and ran in the tester's VB3
installation**. The project retains a historical-behavior baseline and
a separate private **v26 corrected candidate**, with isolated proposed
D1 laser-level and level/lives offset corrections. Reading Descent I
saves and reading/writing Descent II saves have been reported; comprehensive
validation of the corrected D1 behavior and the full write path is
**still outstanding**. Only expendable save copies should be used.

- [Research status](docs/reverse-engineering/PROGRESS.md)
- [Why the `Case` groups matter](docs/reverse-engineering/V11_CASE_GROUPS.md)
- [Startup P-code evidence (v12)](docs/reverse-engineering/STARTUP_PCODE_V12.md)
- [Outstanding startup analysis](docs/reverse-engineering/STARTUP_AUDIT.md)
- [VB3 experimental project assembly (v13)](docs/reverse-engineering/V13_COMPILER_STAGING.md)
- [Runtime and VB3 compiler findings](docs/reverse-engineering/VB3_RUNTIME_STATUS.md)
- [Historical laser-level round-trip anomaly](docs/reverse-engineering/LASER_LEVEL_ROUNDTRIP.md)
- [Form properties, window titles, icons](docs/reverse-engineering/FORM_PROPERTIES_AND_TITLES.md)
- [Private v26 corrected/readable experiment (research plan)](docs/reverse-engineering/V26_PRIVATE_FIX_PLAN.md)
- [Upstream vb3dec findings and contribution plan](docs/reverse-engineering/VB3DEC_UPSTREAM.md)
- [Branch workflow](docs/BRANCHING.md)

Our private research archives and sample save files are intentionally **not
committed** here. Descriptions of the historical logic do not constitute
redistribution permission for any executable or decompiled source.

## Acknowledgements

Descent Master 2.0 was created by **Scott Early / StarPoint Software**
(1995–1996). The modern [vb3dec](https://github.com/jrmcpeek/vb3dec) project
by Jamie McPeek enabled substantial recovery of its Visual Basic 3 P-code.
Analysis notes and independent tooling for this revival project have been
prepared with assistance from **OpenAI ChatGPT**, subject to maintainer review.
