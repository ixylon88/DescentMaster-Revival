# WEAPONS - Descent I & II projectile reference

Independent, read-only comparison of **five game editions**, using version-matched user-supplied PIG, HOG and HAM files. Prepared for the Descent Master Revival editors.
This document contains **derived numeric parameters and short descriptions**, not the original PIG/HAM files, their graphics, audio or historical third-party text file.

**Important:** A saved `laser_level` is an 8-bit game field; **it is not always the projectile ID**. In Descent I, the normal Laser fires projectile ID equal to the saved raw byte. In Descent II the raw values **0..3** use projectile IDs **0..3**, while raw values **4 and higher** use projectile ID **raw + 26** in the published D2 engine source (the exact early demo executable was not available for code-level confirmation). The displayed description does **not** change the stored byte or another weapon slot.

## Input files and reproducibility

| Edition / user-supplied version | File (size and SHA-256 refer to this file) | File bytes | SHA-256 | Weapon-data source |
|---|---|---:|---|---|
| D1 Shareware 1.0 | `DESCENT_DEMO10.PIG` | 2,529,454 | `c28a410eb71d9c37e977d6943114cac30035151983c75d63877a216960356594` | `DESCENT.HOG` / `BITMAPS.BIN`: 28 slots (23 configured) |
| D1 Shareware 1.4 | `DESCENT_DEMO14.PIG` | 2,509,799 | `710f1c1bafc4c2fcb9623ebe701e2fff34c21b5d3d3e0fe164c1162615971a54` | `DESCENT.HOG` / `BITMAPS.BIN`: 28 slots (23 configured) |
| D1 Registered | `DESCENT.PIG` | 4,920,305 | `093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe` | `DESCENT.PIG`: 30 x 115-byte weapon records |
| D2 Demo 1.0 | `D2DEMO.HAM` | 1,961,015 | `747ccf2494916892061e13601cd8695c35e46f2a99062fff3e3f298da94b9be6` | `D2DEMO.HAM`: 53 x 118-byte records (HAM v2) |
| D2 Registered | `descent2.ham` | 1,307,598 | `5233242206c677d65db7f075dd61f2b0a1b7bbe8cd65f56d769efaee1cc38b4d` | `DESCENT2.HAM`: 62 x 125-byte records (HAM v3) |

Original demo executable strings identify D1 Shareware **1.0 (15 December 1994)** and **1.4 (11 April 1995)**. Each HOG contains encoded `BITMAPS.BIN`; D1 demo PIGs contain graphics/resources. D1 shareware weapon attributes below are from each version-matched HOG, **not inferred from Registered**.

## Reading the numbers

- `Speed` and `damage` show five difficulty levels, **Trainee / Rookie / Hotshot / Ace / Insane** (game data order). A single number followed by `(all)` means the same value across all five.
- `Speed` is the game's internal speed parameter, **not meters per second**; `damage` is the weapon-info strength field, not necessarily final health lost. Both are decoded from signed 16.16 fixed-point.
- `Homing` reports the stored homing flag; `Radius` is the explosion damage radius; `Bounce` is the stored bounce code. These do not alone capture every engine special case.
- `Children` is a HAM v3 field naming a projectile ID spawned when the parent explodes; it does **not exist in the older HAM v2 record layout**. `-` means none.
- Robot references list **internal robot IDs**, not robot display names. `(boss)` means that robot record has a nonzero boss flag.
- Labels from the current maintainer test list are **provisional descriptions** unless independently identified in source or backed by observed game behavior. `UNCONFIGURED` denotes a zero/unused-looking record; do not test it by firing.
- Avoid firing unverified raw values. D1 Registered raw **30+** is outside its 30-entry table and raw 7 has crashed in a game test. D1 Shareware has only 28 weapon declarations (IDs 0..27) with five unavailable/reserved slots (7,13,14,18,26); raw 28+ has no corresponding declaration. D2 Demo raw **27+** maps beyond its 53 available weapon records, while D2 Registered raw **36+** maps beyond its 62 data-defined records. Expendable saves and backups remain essential.

## Descent I - registered (30 complete weapon records)

Source: on-disk `weapon_info` table from `DESCENT.PIG`. In D1, the table index equals the normal-Laser raw value. The 30 valid indices are **0..29**; raw 30/31 descriptions in historic lists are out of bounds for this version.

| Raw = projectile ID | Projectile description | Source-derived interpretation | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Robot types |
|---:|---|---|---|---|---|---:|---:|---:|---|
| 0 | Laser 1 | - | 120 (all) | 10 (all) | no | 10 | 0 | 0 | 1, 18, 21 |
| 1 | Laser 2 | - | 125 (all) | 11 (all) | no | 10 | 0 | 0 | - |
| 2 | Laser 3 | - | 130 (all) | 12 (all) | no | 10 | 0 | 0 | - |
| 3 | Laser 4 | - | 135 (all) | 13 (all) | no | 10 | 0 | 0 | - |
| 4 | Blue plasma balls | - | 15/30/45/60/85 | 2/3/4/5/6 | no | 10 | 0 | 0 | - |
| 5 | Yellow drone's fireballs | - | 15/30/45/60/85 | 3/4/6/7/8 | no | 10 | 0 | 0 | 3 |
| 6 | Reactor's red fireballs | - | 15/30/45/60/85 | 4/6/9/11/13 | no | 10 | 0 | 0 | - |
| 7 | - (no user label) | UNSAFE / unconfigured; has crashed in game | 0 (all) | 0 (all) | no | 0 | 0 | 0 | - |
| 8 | Concussion missiles | Concussion missile | 90 (all) | 30 (all) | no | 10 | 30 | 0 | - |
| 9 | flares | Flare | 120 (all) | 1 (all) | no | 5 | 0 | 0 | - |
| 10 | Blue drone's lasers | Robot laser | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | 4, 7, 10, 11, 13 |
| 11 | Vulcan cannon projectiles | Vulcan bullet | 500 (all) | 4 (all) | no | 3 | 0 | 0 | 5, 19 |
| 12 | Weak spreadfire bullets | Alternate Spreadfire | 120 (all) | 10 (all) | no | 10 | 0 | 0 | - |
| 13 | Plasma cannon | Plasma shot | 150 (all) | 11 (all) | no | 10 | 0 | 0 | - |
| 14 | Fusion cannon | Fusion shot | 150 (all) | 60 (all) | no | 10 | 0 | 0 | 15 |
| 15 | Homing missiles | Homing missile | 90 (all) | 40 (all) | yes | 20 | 20 | 0 | - |
| 16 | Proximity bombs | Proximity bomb | 0 (all) | 30 (all) | no | 35 | 40 | 1 | - |
| 17 | Smart missiles | Smart missile | 85 (all) | 25 (all) | no | 3 | 20 | 0 | 17 (boss) |
| 18 | Mega missiles | Mega missile | 85 (all) | 199 (all) | yes | 10 | 80 | 0 | - |
| 19 | Smart missile trackers | Player Smart missile tracker | 90 (all) | 35 (all) | yes | 12 | 0 | 0 | - |
| 20 | Spreadfire bullets | Spreadfire projectile | 200 (all) | 10 (all) | no | 10 | 0 | 0 | - |
| 21 | Slow homing missiles | Slow homing missile | 60/60/60/60/80 | 15/15/20/30/49 | yes | 20 | 40 | 0 | 16 |
| 22 | Slow concussion missiles | Slow concussion missile | 40/50/60/70/95 | 10/15/20/30/50 | no | 10 | 40 | 0 | 0, 6, 12 |
| 23 | Silent spreadfire bullets | Silent Spreadfire projectile | 200 (all) | 12 (all) | no | 10 | 0 | 0 | - |
| 24 | Slow red lasers | - | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | 8, 14 |
| 25 | Slow green lasers | - | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | 20, 22 |
| 26 | Slow Plasma cannon | - | 80/90/100/120/150 | 5/6/7/8/10 | no | 10 | 0 | 0 | 9 |
| 27 | Strong yellow drone's fireballs | Yellow robot fireball variant | 15/30/45/60/80 | 5/6/8/12/18 | no | 10 | 0 | 0 | 2 |
| 28 | Boss mega missiles | Boss Mega missile (robot weapon 23) | 85 (all) | 80/80/80/120/150 | yes | 10 | 80 | 0 | 23 (boss) |
| 29 | Robot smart missile trackers | Robot Smart missile tracker | 90 (all) | 11/12/13/14/15 | yes | 8 | 0 | 0 | - |

### D1 registered - verified distinctions

- **5 vs 27:** different robot projectiles with different damage curves; 27 is considerably stronger at higher difficulty.
- **18 vs 28:** regular Mega missile versus boss-fired Mega missile (robot ID 23). They use equal base speed but different strength values.
- **12 / 20 / 23:** XSpreadfire, standard Spreadfire and Silent Spreadfire are separate projectile IDs. ID 23 has no wall-hit sound; its muzzle sound is *not* wholly disabled.
- **19 vs 29:** player and robot Smart missile children. Their damage and lifetime differ.

## Descent I - Shareware demos 1.0 and 1.4 (28 projectile slots)

**Source:** each version-matched `DESCENT.HOG` contains a `BITMAPS.BIN` encoded using the rotate/XOR scheme in the original [BMREAD.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BMREAD.C#L450-L477). Both decode to **28 `$WEAPON` declarations**, of which **23** are active in shareware. ID 7 is reserved (`$WEAPON_UNUSED`); IDs 13, 14, 18, 26 are registered-only (`@$WEAPON`) and unavailable in shareware.

**Two numberings:** `Projectile ID` is the zero-based position of the `$WEAPON` declaration. The original user-maintained DMLASERS Shareware list numbers special items one higher (for example reference 5 = projectile ID 4, reference 9 = ID 8); both are shown here without changing any stored bytes. The exact 1994/1995 demo EXE firing path is not independently disassembled.

| Projectile ID | Historical list number | Historical name (provisional) | Speed (5 levels) | Damage Demo 1.0 | Damage Demo 1.4 | Change | Homing | Lifetime | Radius | Explicit robot weapon refs |
|---:|---:|---|---|---|---|---|---|---:|---:|---|
| 0 | 0 | Laser 1 | 120 (all) | 10 (all) | 10 (all) | - | no | 10 | 0 | - |
| 1 | 1 | Laser 2 | 125 (all) | 11 (all) | 11 (all) | - | no | 10 | 0 | - |
| 2 | 2 | Laser 3 | 130 (all) | 12 (all) | 12 (all) | - | no | 10 | 0 | - |
| 3 | 3 | Laser 4 | 135 (all) | 13 (all) | 13 (all) | - | no | 10 | 0 | - |
| 4 | 5 | Blue plasma balls | 15/30/45/60/85 | 2/3/4/5/6 | 2/3/4/5/6 | - | no | 10 | 0 | - |
| 5 | 6 | Yellow drone's fireballs | 15/30/45/60/85 | 3/4/6/7/8 | 3/4/6/7/8 | - | no | 10 | 0 | josh |
| 6 | 7 | Reactor's red fireballs | 15/30/45/60/85 | 4/6/9/11/13 | 4/6/9/11/13 | - | no | 10 | 0 | - |
| 7 | 8 | (not in historical reference) | **reserved/unused** | - | - | - | - | - | - | - |
| 8 | 9 | Concussion missiles | 90 (all) | 30 (all) | 30 (all) | - | no | 10 | 30 | - |
| 9 | 10 | Flares | 120 (all) | 1 (all) | 1 (all) | - | no | 5 | 0 | - |
| 10 | 11 | Blue drone's lasers | 30/40/50/60/80 | 2/3/3/4/6 | 2/3/3/4/6 | - | no | 10 | 0 | violet |
| 11 | 12 | Vulcan cannon projectiles | 500 (all) | 4 (all) | 4 (all) | - | no | 3 | 0 | vulcnguy |
| 12 | 13 | Weak spreadfire bullets | 130 (all) | 6 (all) | 6 (all) | - | no | 10 | 0 | - |
| 13 | 14 | Plasma cannon | **registered-only; not configured in shareware** | - | - | - | - | - | - | - |
| 14 | 15 | Fusion cannon | **registered-only; not configured in shareware** | - | - | - | - | - | - | - |
| 15 | 16 | Homing missiles | 90 (all) | 40 (all) | 40 (all) | - | yes | 10 | 20 | - |
| 16 | 17 | Proximity mines | 0 (all) | 30 (all) | 30 (all) | - | no | 35 | 40 | - |
| 17 | 18 | Smart missiles | 85 (all) | 60 (all) | 60 (all) | - | no | 3 | 20 | boss1 |
| 18 | 19 | Mega missiles | **registered-only; not configured in shareware** | - | - | - | - | - | - | - |
| 19 | 20 | Smart missile trackers | 90 (all) | 60 (all) | 22/24/26/28/30 | **changed** | yes | 8 | 0 | - |
| 20 | 21 | Spreadfire bullets | 100 (all) | 6 (all) | 6 (all) | - | no | 10 | 0 | - |
| 21 | 22 | Slow homing missiles | 20/35/45/60/80 | 10/13/20/30/49 | 10/13/20/30/49 | - | yes | 35 | 20 | suprmech |
| 22 | 23 | Slow concussion missiles | 40/50/60/70/95 | 10/15/20/30/50 | 10/15/20/30/50 | - | no | 10 | 30 | mech |
| 23 | 24 | Silent spreadfire bullets | 100 (all) | 6 (all) | 6 (all) | - | no | 10 | 0 | - |
| 24 | 25 | Slow red lasers | 30/40/50/60/80 | 2/3/3/4/6 | 2/3/3/4/6 | - | no | 10 | 0 | smspider |
| 25 | 26 | Slow green lasers | 30/40/50/60/80 | 2/3/3/4/6 | 2/3/3/4/6 | - | no | 10 | 0 | rifleman |
| 26 | 27 | (not in historical reference) | **registered-only; not configured in shareware** | - | - | - | - | - | - | - |
| 27 | 28 | (not in historical reference) | 15/30/45/60/80 | 5/6/8/12/18 | 5/6/8/12/18 | - | no | 10 | 0 | spider |

### D1 Demo 1.0 -> 1.4: version-specific differences

- The 806-line decoded `BITMAPS.BIN` descriptions differ in **exactly two lines**: the Smart Missile tracker weapon ID 19 and the boss1 robot. All other 27 `$WEAPON` declarations are text-identical.
- **Projectile 19 / Smart missile tracker:** speed is 90 on all levels and homing is unchanged. Damage changed from **60 (all)** in Demo 1.0 to **22/24/26/28/30** in Demo 1.4.
- **Boss `boss1`:** shields/strength rose from **1,200** (Demo 1.0) to **2,000** (Demo 1.4), a robot property rather than projectile damage.

### D1 Demo input hashes and source limitations

- Demo 1.0 HOG SHA-256: `b4621fb3d1b911c7fdd587faee84873fd92708f55b200e511fa0b5ab927c0194`; encoded BITMAPS.BIN SHA-256: `33ea715d15900a03e1a4df0549ed3292093281889bcc8793f0bf6685e2c5f557`.
- Demo 1.4 HOG SHA-256: `26d1e31e7709dfe6dddf17ccd37f5c82e866dce49a0faf07e90ba3213b288eab`; encoded BITMAPS.BIN SHA-256: `b6db41b2405d3356229c4d34e36e710c35ee07f02f4cc2ba0781e9145de2512c`.
- Parameters are read directly from the corresponding original, private BITMAPS.BIN numeric declarations. Missing optional parameters use BMREAD.C defaults. The robot column includes only explicit weapon_type= references in non-gated robot definitions; absent default-weapon references and numeric robot type IDs have not been independently verified in these early builds.
- This is file-data evidence, not a full reverse engineering of the corresponding executable. Unsafe/registered-only IDs are deliberately not presented as playable weapons.

## Descent II - registered (62 stored weapon records)

Source: `descent2.ham`, `HAM!` format **v3**, containing 62 weapon records.

### D2 registered - normal-Laser raw selections (36 entries)

These are the **actual D2 Laser-level choices**: raw 0..3 fire normal lasers (projectile IDs 0..3); raw 4..35 fire projectile IDs 30..61. Names below come from the current D2 registered list, not from Descent I. This is the main D2 dropdown reference.

| Raw laser | Projectile ID | Projectile description | Named source meaning | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Children | Robots: weapon 1 | Robots: weapon 2 |
|---:|---:|---|---|---|---|---|---:|---:|---:|---:|---|---|
| 0 | 0 | Laser 1 | - | 120 (all) | 9 (all) | no | 10 | 0 | 0 | - | 1, 18, 21, 40, 42, 44, 49, 54, 56, 58 | - |
| 1 | 1 | Laser 2 | - | 125 (all) | 9.75/9.75/9.75/9.75/9 | no | 10 | 0 | 0 | - | - | - |
| 2 | 2 | Laser 3 | - | 130 (all) | 10.5/10.5/10.5/10.5/10 | no | 10 | 0 | 0 | - | - | - |
| 3 | 3 | Laser 4 | - | 135 (all) | 11.25/11.25/11.25/11.25/11 | no | 10 | 0 | 0 | - | - | - |
| 4 | 30 | Super laser 5 | Super Laser 5 | 135 (all) | 12 (all) | no | 10 | 0 | 0 | - | - | - |
| 5 | 31 | Super laser 6 | Super Laser 6 | 135 (all) | 12.5/12.5/12.5/12.5/12 | no | 10 | 0 | 0 | - | - | - |
| 6 | 32 | Gauss cannon bullets | Gauss bullet | 700 (all) | 25 (all) | no | 3 | 10 | 0 | - | - | - |
| 7 | 33 | Helix cannon bullets | Helix bullet | 130 (all) | 11 (all) | no | 10 | 0 | 0 | - | - | - |
| 8 | 34 | Phoenix cannon bullets | Phoenix bullet | 140 (all) | 12 (all) | no | 10 | 0 | 2 | - | - | - |
| 9 | 35 | Omega cannon bullets | Omega bullet | 1000 (all) | 7 (all) | no | 0.01 | 0 | 0 | - | - | - |
| 10 | 36 | Flash missiles | Flash missile | 110 (all) | 9 (all) | no | 30 | 80 | 0 | - | - | - |
| 11 | 37 | Guided missiles | Guided missile | 60 (all) | 55 (all) | yes | 20 | 40 | 1 | - | - | - |
| 12 | 38 | Smart mines | Smart mine | 0 (all) | 30 (all) | no | 120 | 0.01 | 1 | 47 | - | - |
| 13 | 39 | Mercury missiles | Mercury missile | 400 (all) | 50 (all) | no | 10 | 30 | 0 | - | - | - |
| 14 | 40 | Earthshaker missiles | Earthshaker missile | 120 (all) | 220 (all) | no | 10 | 80 | 0 | 54 | - | - |
| 15 | 41 | Weak red bullets | - | 70/90/120/150/170 | 1/1/2/2/3 | no | 3 | 0 | 0 | - | 36, 37 | - |
| 16 | 42 | Fire balls | - | 15/25/45/60/80 | 2/3/4/5/6 | no | 10 | 0 | 0 | - | 28, 38 | - |
| 17 | 43 | Weak white laser | - | 25/35/55/80/90 | 3/4/5/7/8 | no | 10 | 0 | 0 | - | 39 | - |
| 18 | 44 | Slow Phoenix cannon bullets | - | 35/45/65/80/90 | 4/5/6/8/9 | no | 10 | 0 | 2 | - | 25, 55, 57 | - |
| 19 | 45 | Medium speed Phoenix cannon bullets | - | 70/90/110/140/160 | 5/7/9/11/12 | no | 10 | 0 | 2 | - | 45 (boss), 53 | - |
| 20 | 46 | Enemy spreadfire cannon bullets | - | 65/80/100/110/120 | 3/5/7/9/11 | no | 10 | 0 | 0 | - | 26 | - |
| 21 | 47 | Smart mine trackers | Smart-mine tracker | 90 (all) | 25 (all) | yes | 12 | 0 | 0 | - | - | - |
| 22 | 48 | Green plasma balls | - | 50/80/100/120/150 | 3/5/7/8/9 | no | 10 | 0 | 0 | - | 24, 30, 59 | - |
| 23 | 49 | Robot smart mine trackers | Robot Smart-mine tracker | 35/55/65/75/80 | 12/13/14/15/16 | yes | 12 | 0 | 0 | - | - | - |
| 24 | 50 | Enemy flash missiles | - | 35/55/65/85/95 | 2/4/6/7/8 | no | 10 | 50 | 0 | - | 50 | 30, 31 (boss) |
| 25 | 51 | Enemy mines | Designer mine | 0 (all) | 10/15/20/25/30 | no | 35 | 40 | 1 | - | - | - |
| 26 | 52 | Enemy gauss cannon bullets | - | 100/250/400/400/400 | 6/8/10/13/15 | no | 3 | 7 | 0 | - | 27, 52 (boss) | - |
| 27 | 53 | Robot smart mines | Robot Smart mine | 0 (all) | 5/10/15/20/30 | no | 75 | 10 | 1 | 49 | - | 46 (boss) |
| 28 | 54 | Earthshaker missile trackers | Earthshaker fragment | 285 (all) | 100 (all) | yes | 10 | 80 | 0 | - | - | - |
| 29 | 55 | Enemy mercury missiles | - | 50/70/100/150/200 | 15/20/25/30/35 | no | 10 | 25 | 0 | - | 43, 46 (boss) | 52 (boss), 53 |
| 30 | 56 | Slow smart mine trackers | - | 40/50/60/70/90 | 15/20/25/30/35 | yes | 12 | 0 | 0 | - | - | - |
| 31 | 57 | Enemy smart missiles | - | 45/60/80/90/95 | 9/13/18/23/30 | no | 4 | 20 | 0 | 29 | - | 47 |
| 32 | 58 | Enemy earthshaker missiles | Robot Earthshaker missile | 50/70/90/110/120 | 60/70/85/100/110 | no | 10 | 80 | 0 | 59 | 64 (boss) | - |
| 33 | 59 | Enemy earthshaker missile trackers | - | 40/60/80/100/120 | 9/15/20/27/30 | yes | 10 | 50 | 0 | - | - | - |
| 34 | 60 | Enemy omega cannon bullets | - | 100/150/170/190/210 | 5/7/10/12/14 | yes | 5.75 | 0 | 0 | - | 62 (boss) | - |
| 35 | 61 | Homing flash missiles | - | 55/75/85/95/105 | 7/9/10/11/12 | yes | 10 | 80 | 0 | - | - | 62 (boss) |

### D2 registered - other stored projectile types (26 entries)

Projectile IDs **4..29** are retained in the D2 HAM for other player and enemy weapons; they are **not** selected directly by the normal-Laser raw field. Shared IDs and visuals with Descent I do **not** mean D2 inherited identical parameters. These records are reference data only.

| Raw laser | Projectile ID | Projectile description | Named source meaning | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Children | Robots: weapon 1 | Robots: weapon 2 |
|---:|---:|---|---|---|---|---|---:|---:|---:|---:|---|---|
| - | 4 | (unlabeled) | - | 15/30/45/60/85 | 2/3/4/5/6 | no | 10 | 0 | 0 | - | - | - |
| - | 5 | (unlabeled) | - | 15/30/45/60/85 | 3/4/6/7/8 | no | 10 | 0 | 0 | - | 3 | - |
| - | 6 | (unlabeled) | - | 15/30/45/60/85 | 4/6/9/11/13 | no | 10 | 0 | 0 | - | 65 | - |
| - | 7 | UNCONFIGURED | - | 0 (all) | 0 (all) | no | 0 | 0 | 0 | 0 | - | - |
| - | 8 | Concussion missile | Concussion missile | 90 (all) | 30 (all) | no | 10 | 30 | 0 | - | - | - |
| - | 9 | Flare | Flare | 120 (all) | 1 (all) | no | 5 | 0 | 0 | - | - | - |
| - | 10 | (unlabeled) | - | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | - | 4, 7, 10, 11, 13 | - |
| - | 11 | Vulcan bullet | Vulcan bullet | 500 (all) | 4 (all) | no | 3 | 0 | 0 | - | 5, 19 | - |
| - | 12 | Spreadfire shot | Spreadfire shot | 130 (all) | 9 (all) | no | 10 | 0 | 0 | - | - | - |
| - | 13 | Plasma shot | Plasma shot | 150 (all) | 11 (all) | no | 10 | 0 | 0 | - | - | - |
| - | 14 | Fusion shot | Fusion shot | 150 (all) | 30 (all) | no | 10 | 0 | 0 | - | 15 | - |
| - | 15 | Homing missile | Homing missile | 90 (all) | 40 (all) | yes | 10 | 20 | 0 | - | - | - |
| - | 16 | Proximity bomb | Proximity bomb | 0 (all) | 30 (all) | no | 35 | 40 | 1 | - | - | - |
| - | 17 | Smart missile | Smart missile | 85 (all) | 25 (all) | no | 3 | 20 | 0 | 19 | 17 (boss), 32 | - |
| - | 18 | Mega missile | Mega missile | 85 (all) | 199 (all) | yes | 10 | 80 | 0 | - | - | - |
| - | 19 | Player Smart missile tracker | Player Smart missile tracker | 90 (all) | 35 (all) | yes | 12 | 0 | 0 | - | - | - |
| - | 20 | (unlabeled) | - | 80/85/90/100/110 | 1/4/6/8/10 | no | 10 | 0 | 0 | - | 29 | - |
| - | 21 | Alternate homing missile | Alternate homing missile | 60/60/60/60/80 | 10/15/20/25/30 | yes | 10 | 40 | 0 | - | 16, 31 (boss), 34, 51 | - |
| - | 22 | Alternate concussion missile | Alternate concussion missile | 40/50/60/70/95 | 8/12/18/23/30 | no | 10 | 40 | 0 | - | 0, 6, 12, 48, 60 | 36 |
| - | 23 | Silent Spreadfire shot | Silent Spreadfire shot | 200 (all) | 12 (all) | no | 10 | 0 | 0 | - | - | - |
| - | 24 | (unlabeled) | - | 30/40/50/60/80 | 1/2/3/4/6 | no | 10 | 0 | 0 | - | 8, 14, 33, 41 | - |
| - | 25 | (unlabeled) | - | 38/48/58/68/78 | 2/3/3/4/6 | no | 10 | 0 | 0 | - | 20, 22, 35, 61, 63 | - |
| - | 26 | (unlabeled) | - | 80/90/100/120/150 | 3/5/7/8/10 | no | 10 | 0 | 0 | - | 9, 47 | - |
| - | 27 | (unlabeled) | - | 15/30/45/60/80 | 5/6/8/12/18 | no | 10 | 0 | 0 | - | 2 | - |
| - | 28 | (unlabeled) | - | 65/75/85/85/85 | 50/70/90/110/120 | yes | 10 | 80 | 0 | - | 23 (boss) | 45 (boss) |
| - | 29 | Robot Smart missile tracker | Robot Smart missile tracker | 40/50/60/70/90 | 4/6/9/11/13 | yes | 8 | 0 | 0 | - | - | - |

## Descent II - demo 1.0 (53 stored weapon records)

Source: `D2DEMO.HAM`, `HAM!` format **v2**, with 53 weapon records. Unlike Registered v3, the **older 118-byte v2 record omits the children field, multiplayer damage scale, and high-resolution weapon icon**. Treat a missing children field as **unknown**, not proof that no projectile spawns children.

### D2 demo - normal-Laser raw selections (27 entries)

**Demo status** distinguishes a projectile with a descriptive name from one actually configured in `D2DEMO.HAM`. Zero-valued HAM records remain visible with their stored numeric zeros. `Configured in Registered` describes the corresponding `DESCENT2.HAM` entry, not proof of demo playability.

Raw 0..3 selects normal Laser 1..4; raw 4..26 corresponds to projectile IDs 30..52 according to the published D2 firing path (the exact early demo EXE is not independently confirmed).

| Raw laser | Projectile ID | Projectile description | Named source meaning | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Children | Robots: weapon 1 | Robots: weapon 2 | Demo status |
|---:|---:|---|---|---|---|---|---:|---:|---:|---:|---|---|---|
| 0 | 0 | Laser 1 | - | 120 (all) | 9 (all) | no | 10 | 0 | 0 | n/a (HAM v2) | 40, 42 | - | configured in Demo |
| 1 | 1 | Laser 2 | - | 125 (all) | 9.75/9.75/9.75/9.75/9 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 2 | 2 | Laser 3 | - | 130 (all) | 10.5/10.5/10.5/10.5/10 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 3 | 3 | Laser 4 | - | 135 (all) | 11.25/11.25/11.25/11.25/11 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 4 | 30 | Super laser 5 | Super Laser 5 | 135 (all) | 12 (all) | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 5 | 31 | Super laser 6 | Super Laser 6 | 135 (all) | 12.5/12.5/12.5/12.5/12 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 6 | 32 | Gauss cannon bullets | Gauss bullet | 1000 (all) | 40 (all) | no | 3 | 10 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 7 | 33 | Helix cannon bullets | Helix bullet | 130 (all) | 7 (all) | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 8 | 34 | Phoenix bullet | Phoenix bullet | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 9 | 35 | Omega bullet | Omega bullet | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 10 | 36 | Flash missiles | Flash missile | 110 (all) | 9 (all) | no | 30 | 80 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 11 | 37 | Guided missiles | Guided missile | 60 (all) | 45 (all) | yes | 20 | 40 | 1 | n/a (HAM v2) | - | - | configured in Demo |
| 12 | 38 | Smart mines | Smart mine | 0 (all) | 30 (all) | no | 35 | 0.01 | 1 | n/a (HAM v2) | - | - | configured in Demo |
| 13 | 39 | Mercury missile | Mercury missile | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 14 | 40 | Earthshaker missile | Earthshaker missile | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 15 | 41 | Weak red bullets | - | 80/100/130/150/170 | 1/1/2/2/3 | no | 3 | 0 | 0 | n/a (HAM v2) | 37 | - | configured in Demo |
| 16 | 42 | Fire balls | - | 30/40/50/60/80 | 2/3/4/5/6 | no | 10 | 0 | 0 | n/a (HAM v2) | 38 | - | configured in Demo |
| 17 | 43 | Weak white laser | - | 40/50/60/80/90 | 4/5/5/7/8 | no | 10 | 0 | 0 | n/a (HAM v2) | 39 | - | configured in Demo |
| 18 | 44 | Slow Phoenix cannon bullets | - | 50/60/70/80/90 | 4/5/6/7/8 | no | 10 | 0 | 2 | n/a (HAM v2) | 25 | - | configured in Demo |
| 19 | 45 | (unlabeled) | - | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 20 | 46 | (unlabeled) | - | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 21 | 47 | Smart mine trackers | Smart-mine tracker | 90 (all) | 25 (all) | yes | 12 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 22 | 48 | Green plasma balls | - | 80/90/100/120/150 | 5/6/7/8/9 | no | 10 | 0 | 0 | n/a (HAM v2) | 30 | - | configured in Demo |
| 23 | 49 | Robot Smart-mine tracker | Robot Smart-mine tracker | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 24 | 50 | Enemy flash missiles | - | 45/55/65/85/95 | 3/4/6/7/8 | no | 10 | 50 | 0 | n/a (HAM v2) | 50 | 30, 31 (boss) | configured in Demo |
| 25 | 51 | Enemy mines | Designer mine | 0 (all) | 30 (all) | no | 35 | 40 | 1 | n/a (HAM v2) | - | - | configured in Demo |
| 26 | 52 | (unlabeled) | - | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |

### D2 demo - other stored projectile types (26 entries)

**Demo status** distinguishes a projectile with a descriptive name from one actually configured in `D2DEMO.HAM`. Zero-valued HAM records remain visible with their stored numeric zeros. `Configured in Registered` describes the corresponding `DESCENT2.HAM` entry, not proof of demo playability.

The remaining projectile IDs 4..29 are retained here as game engine records, **not** normal-Laser raw choices. Some are unconfigured in the demo.

| Raw laser | Projectile ID | Projectile description | Named source meaning | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Children | Robots: weapon 1 | Robots: weapon 2 | Demo status |
|---:|---:|---|---|---|---|---|---:|---:|---:|---:|---|---|---|
| - | 4 | (unlabeled) | - | 15/30/45/60/85 | 2/3/4/5/6 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 5 | (unlabeled) | - | 15/30/45/60/85 | 3/4/6/7/8 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 6 | (unlabeled) | - | 15/30/45/60/85 | 4/6/9/11/13 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 7 | (unlabeled) | - | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo or Registered** |
| - | 8 | Concussion missile | Concussion missile | 90 (all) | 30 (all) | no | 10 | 30 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 9 | Flare | Flare | 120 (all) | 1 (all) | no | 5 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 10 | (unlabeled) | - | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 11 | Vulcan bullet | Vulcan bullet | 500 (all) | 4 (all) | no | 3 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 12 | Spreadfire shot | Spreadfire shot | 130 (all) | 9 (all) | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 13 | Plasma shot | Plasma shot | 150 (all) | 11 (all) | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 14 | Fusion shot | Fusion shot | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| - | 15 | Homing missile | Homing missile | 90 (all) | 40 (all) | yes | 20 | 20 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 16 | Proximity bomb | Proximity bomb | 0 (all) | 30 (all) | no | 35 | 40 | 1 | n/a (HAM v2) | - | - | configured in Demo |
| - | 17 | Smart missile | Smart missile | 85 (all) | 25 (all) | no | 3 | 20 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 18 | Mega missile | Mega missile | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| - | 19 | Player Smart missile tracker | Player Smart missile tracker | 90 (all) | 35 (all) | yes | 12 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 20 | (unlabeled) | - | 80/85/90/100/110 | 2/4/6/8/10 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 21 | Alternate homing missile | Alternate homing missile | 60/60/60/60/80 | 15/15/20/30/49 | yes | 20 | 40 | 0 | n/a (HAM v2) | 31 (boss) | - | configured in Demo |
| - | 22 | Alternate concussion missile | Alternate concussion missile | 40/50/60/70/95 | 10/15/20/30/50 | no | 10 | 40 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 23 | Silent Spreadfire shot | Silent Spreadfire shot | 200 (all) | 12 (all) | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 24 | (unlabeled) | - | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | n/a (HAM v2) | 33 | - | configured in Demo |
| - | 25 | (unlabeled) | - | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 26 | (unlabeled) | - | 80/90/100/120/150 | 5/6/7/8/10 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 27 | (unlabeled) | - | 15/30/45/60/80 | 5/6/8/12/18 | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| - | 28 | (unlabeled) | - | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| - | 29 | Robot Smart missile tracker | Robot Smart missile tracker | 90 (all) | 12/14/16/18/20 | yes | 8 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |

## What changed between D2 demo and registered?

The **53 demo weapon slots** and the **62 registered weapon slots** can be compared by projectile ID, but several demo records are unconfigured and **the respective game engines may differ**. The following is a data-table comparison only, not a claim about whether every item can be fired in normal gameplay.

| Projectile ID | Demo configured | Registered configured | Speed / damage different? |
|---:|---|---|---|
| 14 | no | yes | speed, damage, configured state |
| 18 | no | yes | speed, damage, homing, configured state |
| 20 | yes | yes | damage |
| 21 | yes | yes | damage |
| 22 | yes | yes | damage |
| 24 | yes | yes | damage |
| 25 | yes | yes | speed |
| 26 | yes | yes | damage |
| 28 | no | yes | speed, damage, homing, configured state |
| 29 | yes | yes | speed, damage |
| 32 | yes | yes | speed, damage |
| 33 | yes | yes | damage |
| 34 | no | yes | speed, damage, configured state |
| 35 | no | yes | speed, damage, configured state |
| 37 | yes | yes | damage |
| 39 | no | yes | speed, damage, configured state |
| 40 | no | yes | speed, damage, configured state |
| 41 | yes | yes | speed |
| 42 | yes | yes | speed |
| 43 | yes | yes | speed, damage |
| 44 | yes | yes | speed, damage |
| 45 | no | yes | speed, damage, configured state |
| 46 | no | yes | speed, damage, configured state |
| 48 | yes | yes | speed, damage |
| 49 | no | yes | speed, damage, homing, configured state |
| 50 | yes | yes | speed, damage |
| 51 | yes | yes | damage |
| 52 | no | yes | speed, damage, configured state |

Total changed/available-state-different weapon records among IDs 0..52: **28**. Registered contains **nine additional stored IDs 53..61**.

## Examples where apparently duplicate names are different weapons

- **D2 raw 21 vs 22 vs 23:** actual projectile IDs **47 / 48 / 49**. ID 48 is **not homing** and has speed 50/80/100/120/150. IDs 47 and 49 are homing and receive an additional *quarter initial speed* adjustment in the published registered-game firing code. Thus appearance alone is misleading.
- **D2 raw 14 -> 28:** in Registered, Earthshaker ID 40 has `children=54` (raw 28); the latter is its homing fragment, not a second regular Earthshaker rocket.
- **D2 raw 32 -> 33:** robot Earthshaker ID 58 has `children=59` (raw 33); distinct missile and homing child.
- **D2 raw 18 / 19:** different Phoenix variants (IDs 44/45), with different speeds/damage values.

## Provenance and limitations

- Public reference engine code: [Descent I BM.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BM.C), [Descent I WEAPON.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.H), [Descent I LASER.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/LASER.C), [Descent II BM.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/BM.C), [Descent II WEAPON.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.H), [Descent II LASER.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/LASER.C).
- The data describes the **specific files identified by SHA-256 above**. A modded HAM, different patch release or extra mission may change these numbers.
- D1 Demo 1.0 and 1.4 weapon definitions were recovered from the matching HOGs (BITMAPS.BIN) rather than inferred from their PIGs; the early EXEs were not disassembled to validate all firing-path mappings.
- In-editor raw-value/weapon labels and this reference are **read-only descriptions**; this file does not change gameplay and is not required by the application at runtime.
- No original game data files, recovered historical VB3 source, graphics or sounds are redistributed with this document.