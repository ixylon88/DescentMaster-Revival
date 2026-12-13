# WEAPONS - Descent I & II projectile reference

Independent, read-only comparison of **five baseline game editions** and additional historical D1 releases, using version-matched user-supplied PIG, HOG and HAM files. Prepared for the Descent Master Revival editors.
This document contains **derived numeric parameters and short descriptions**, not the original PIG/HAM files, their graphics, audio or historical third-party text file.

**Important:** A saved `laser_level` is an 8-bit game field; **it is not always the projectile ID**. In Descent I, the normal Laser fires projectile ID equal to the saved raw byte. In Descent II the raw values **0..3** use projectile IDs **0..3**, while raw values **4 and higher** use projectile ID **raw + 26** in the published D2 engine source (the exact early demo executable was not available for code-level confirmation). The displayed description does **not** change the stored byte or another weapon slot.

## Input files and reproducibility

The examined D1 Shareware 1.0-1.4 resources retain the original `DESCENT.HOG` and `DESCENT.PIG` filenames. The reference archive distinguishes installations by directory (`D1DEMO10` through `D1DEMO14`), not by adding version suffixes to resource filenames. Test Flight 1.5 has the same filenames, but different resource hashes; its weapon data has not yet been independently compared. The paths below identify archive members, not required local filenames for the generator. The D2 Demo 1.0 archive is `D2DEMO.HOG`; its weapon records are read from `D2DEMO.HAM`.

| Edition / user-supplied version | File (size and SHA-256 refer to this file) | File bytes | SHA-256 | Weapon-data source |
|---|---|---:|---|---|
| D1 Shareware 1.0 | `D1DEMO10/DESCENT.PIG` | 2,529,454 | `c28a410eb71d9c37e977d6943114cac30035151983c75d63877a216960356594` | `D1DEMO10/DESCENT.HOG` / `BITMAPS.BIN`: 28 slots (23 configured) |
| D1 Shareware 1.4 | `D1DEMO14/DESCENT.PIG` | 2,509,799 | `710f1c1bafc4c2fcb9623ebe701e2fff34c21b5d3d3e0fe164c1162615971a54` | `D1DEMO14/DESCENT.HOG` / `BITMAPS.BIN`: 28 slots (23 configured) |
| D1 Registered v1.5 | `DESCENT.PIG` | 4,920,305 | `093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe` | `DESCENT.PIG`: 30 x 115-byte weapon records |
| D2 Demo 1.0 | `D2DEMO.HAM` | 1,961,015 | `747ccf2494916892061e13601cd8695c35e46f2a99062fff3e3f298da94b9be6` | `D2DEMO.HAM`: 53 x 118-byte records (HAM v2) |
| D2 Registered v1.2 (Vertigo Enhanced) | `descent2.ham` | 1,307,598 | `5233242206c677d65db7f075dd61f2b0a1b7bbe8cd65f56d769efaee1cc38b4d` | `DESCENT2.HAM`: 62 x 125-byte records (HAM v3) |

Registered executable banner fragments from the reference installations confirm **Descent Registered v1.5 - Jan 5, 1996** and the D2 **Full Version / Vertigo Enhanced - Oct 30 1996 11:46:00** build. D2 numeric version 1.2 is the installation label; its banner contains numeric format placeholders. These identifiers are not the D2 HAM format version (v2 or v3). See the separate executable inventory for exact strings and their scope. The original executables are not redistributed.

Original demo executable strings identify D1 Shareware **1.0 (15 December 1994)** and **1.4 (11 April 1995)**. Each HOG contains encoded `BITMAPS.BIN`; D1 demo PIGs contain graphics/resources. D1 shareware weapon attributes below are from each version-matched HOG, **not inferred from Registered**.

## Reading the numbers

- `Speed` and `damage` show five difficulty levels, **Trainee / Rookie / Hotshot / Ace / Insane** (game data order). A single number followed by `(all)` means the same value across all five.
- `Speed` is the game's internal speed parameter, **not meters per second**; `damage` is the weapon-info strength field, not necessarily final health lost. Both are decoded from signed 16.16 fixed-point.
- `Homing` reports the stored homing flag; `Radius` is the explosion damage radius; `Bounce` is the stored bounce code. These do not alone capture every engine special case.
- `Children` is a HAM v3 field naming a projectile ID spawned when the parent explodes; it does **not exist in the older HAM v2 record layout**. `-` means none.
- Robot references list **internal robot IDs**, not robot display names. `(boss)` means that robot record has a nonzero boss flag.
- Labels from the current maintainer test list are **provisional descriptions** unless independently identified in source or backed by observed game behavior. `UNCONFIGURED` denotes a zero/unused-looking record; do not test it by firing.
- Avoid firing unverified raw values. D1 Registered raw **30+** is outside its 30-entry table and raw 7 has crashed in a game test. D1 Shareware has only 28 weapon declarations (IDs 0..27) with five unavailable/reserved slots (7,13,14,18,26); raw 28+ has no corresponding declaration. D2 Demo raw **27+** maps beyond its 53 available weapon records, while D2 Registered raw **36+** maps beyond its 62 data-defined records. Expendable saves and backups remain essential.


## Primary weapon slots and availability

The following tables describe **selectable primary-weapon slots**, not laser-level raw values or every projectile stored in PIG/HAM. **Configured** means a weapon-info record contains actual projectile parameters. It does NOT prove that the weapon is owned by an individual player or appears as a pickup in a particular level.

### Descent I: Shareware 1.0/1.4 versus Registered

The original [D1 weapon-index definitions](https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.H) define five primary slots. In SHAREWARE, the [original weapon-selection code](https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.C) rejects slot indices **3 and 4** (NUM_SHAREWARE_WEAPONS = 3). The version-matched BITMAPS.BIN files for both demos mark **projectile 13 (Plasma)** and **14 (Fusion)** with registered-only weapon declarations. These are separate checks of weapon-slot availability and projectile configuration.

| Slot | Primary weapon | Projectile ID(s) | D1 Shareware 1.0 / 1.4 | D1 Registered |
|---:|---|---|---|---|
| 0 | Laser cannon (levels 1-4) | 0, 1, 2, 3 | configured / selectable | configured |
| 1 | Vulcan cannon | 11 | configured / selectable | configured |
| 2 | Spreadfire cannon | 12 | configured / selectable | configured |
| 3 | Plasma cannon | 13 | **registered-only / disabled in Shareware** | configured |
| 4 | Fusion cannon | 14 | **registered-only / disabled in Shareware** | configured |

The Shareware game has **Laser, Vulcan and Spreadfire**, but **Plasma and Fusion** are explicitly excluded. A historical Descent Master text label must not override this game-data rule.

### Descent II: Demo 1.0 versus Registered

The published [D2 primary-weapon index mapping](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.C) assigns ten slots, shown below. In the supplied original D2DEMO.HAM (format v2), the records for **Fusion (14)**, **Phoenix (34)** and **Omega (35)** contain zero speed, damage and lifetime. Other listed primary projectiles are configured, including **Plasma (13)**, **Gauss (32)**, **Helix (33)** and Super Laser levels 5/6 (30/31).

| Slot | Primary weapon | Projectile ID(s) | D2 Demo 1.0 HAM | D2 Registered HAM |
|---:|---|---|---|---|
| 0 | Laser cannon (levels 1-4) | 0, 1, 2, 3 | configured | configured |
| 1 | Vulcan cannon | 11 | configured | configured |
| 2 | Spreadfire cannon | 12 | configured | configured |
| 3 | Plasma cannon | 13 | configured | configured |
| 4 | Fusion cannon | 14 | **not configured in Demo; configured in Registered** | configured |
| 5 | Super Laser (levels 5-6) | 30, 31 | configured | configured |
| 6 | Gauss cannon | 32 | configured | configured |
| 7 | Helix cannon | 33 | configured | configured |
| 8 | Phoenix cannon | 34 | **not configured in Demo; configured in Registered** | configured |
| 9 | Omega cannon | 35 | **not configured in Demo; configured in Registered** | configured |

The **Super Laser** row refers to the ordinary Laser upgrade (levels 5 and 6), not an additional checkbox in Descent Master 2.0a. The three unconfigured Demo primary weapons match the historical editors grayed-out **Fusion, Phoenix, Omega** controls.

**Limit:** This verifies on-disk game-weapon configuration and the published D2 index mapping. The exact D2 Demo 1.0 executable firing/pickup logic has not been disassembled. Savegame ownership bits and any future editor disablement must be investigated and tested separately.

## Descent I - registered (30 complete weapon records)

Source: on-disk `weapon_info` table from `DESCENT.PIG`. In D1, the table index equals the normal-Laser raw value. The 30 valid indices are **0..29**; raw 30/31 descriptions in historic lists are out of bounds for this version.

| Raw = projectile ID | Projectile description | Source-derived interpretation | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Robot types |
|---:|---|---|---|---|---|---:|---:|---:|---|
| 0 | Laser 1 | - | 120 (all) | 10 (all) | no | 10 | 0 | 0 | 1, 18, 21 |
| 1 | Laser 2 | - | 125 (all) | 11 (all) | no | 10 | 0 | 0 | - |
| 2 | Laser 3 | - | 130 (all) | 12 (all) | no | 10 | 0 | 0 | - |
| 3 | Laser 4 | - | 135 (all) | 13 (all) | no | 10 | 0 | 0 | - |
| 4 | Blue plasma shot | - | 15/30/45/60/85 | 2/3/4/5/6 | no | 10 | 0 | 0 | - |
| 5 | Yellow drone fireball | - | 15/30/45/60/85 | 3/4/6/7/8 | no | 10 | 0 | 0 | 3 |
| 6 | Reactor's red fireball | - | 15/30/45/60/85 | 4/6/9/11/13 | no | 10 | 0 | 0 | - |
| 7 | (not listed in current DMLASERS) | UNSAFE / unconfigured; has crashed in game | 0 (all) | 0 (all) | no | 0 | 0 | 0 | - |
| 8 | Concussion missile | Concussion missile | 90 (all) | 30 (all) | no | 10 | 30 | 0 | - |
| 9 | Flare | Flare | 120 (all) | 1 (all) | no | 5 | 0 | 0 | - |
| 10 | Blue drone laser | Robot laser | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | 4, 7, 10, 11, 13 |
| 11 | Vulcan bullet | Vulcan bullet | 500 (all) | 4 (all) | no | 3 | 0 | 0 | 5, 19 |
| 12 | Alternate spreadfire bullet | Alternate Spreadfire | 120 (all) | 10 (all) | no | 10 | 0 | 0 | - |
| 13 | Plasma shot | Plasma shot | 150 (all) | 11 (all) | no | 10 | 0 | 0 | - |
| 14 | Fusion shot | Fusion shot | 150 (all) | 60 (all) | no | 10 | 0 | 0 | 15 |
| 15 | Homing missile | Homing missile | 90 (all) | 40 (all) | yes | 20 | 20 | 0 | - |
| 16 | Proximity bomb | Proximity bomb | 0 (all) | 30 (all) | no | 35 | 40 | 1 | - |
| 17 | Smart missile | Smart missile | 85 (all) | 25 (all) | no | 3 | 20 | 0 | 17 (boss) |
| 18 | Mega missile | Mega missile | 85 (all) | 199 (all) | yes | 10 | 80 | 0 | - |
| 19 | Smart missile tracker | Player Smart missile tracker | 90 (all) | 35 (all) | yes | 12 | 0 | 0 | - |
| 20 | Spreadfire bullet | Spreadfire projectile | 200 (all) | 10 (all) | no | 10 | 0 | 0 | - |
| 21 | Slow homing missile | Slow homing missile | 60/60/60/60/80 | 15/15/20/30/49 | yes | 20 | 40 | 0 | 16 |
| 22 | Slow concussion missile | Slow concussion missile | 40/50/60/70/95 | 10/15/20/30/50 | no | 10 | 40 | 0 | 0, 6, 12 |
| 23 | Silent spreadfire bullet | Silent Spreadfire projectile | 200 (all) | 12 (all) | no | 10 | 0 | 0 | - |
| 24 | Red robot laser | - | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | 8, 14 |
| 25 | Green robot laser | - | 30/40/50/60/80 | 2/3/3/4/6 | no | 10 | 0 | 0 | 20, 22 |
| 26 | Slow plasma shot | - | 80/90/100/120/150 | 5/6/7/8/10 | no | 10 | 0 | 0 | 9 |
| 27 | Strong yellow drone fireball | Yellow robot fireball variant | 15/30/45/60/80 | 5/6/8/12/18 | no | 10 | 0 | 0 | 2 |
| 28 | Boss mega missile | Boss Mega missile (robot weapon 23) | 85 (all) | 80/80/80/120/150 | yes | 10 | 80 | 0 | 23 (boss) |
| 29 | Robot smart missile tracker | Robot Smart missile tracker | 90 (all) | 11/12/13/14/15 | yes | 8 | 0 | 0 | - |


### Original Descent Master 2.0 names - D1 Registered

The original Descent Master editor displayed **every name provided in `DMLASERS.TXT`**, independently of whether the game defined that projectile. The old reference numbers are not always stored raw laser values. **Bold** marks a changed, added, or missing name (including capitalization), compared with the current list. Descriptions are historical evidence of naming, not proof of an in-game weapon.

| Original reference no. | Raw laser | Projectile ID | Original Descent Master 2.0 name | Current description |
|---:|---:|---:|---|---|
| 1 | 0 | 0 | Laser 1 | Laser 1 |
| 2 | 1 | 1 | Laser 2 | Laser 2 |
| 3 | 2 | 2 | Laser 3 | Laser 3 |
| 4 | 3 | 3 | Laser 4 | Laser 4 |
| - | 4 | 4 | **(not listed)** | **Blue plasma shot** |
| 5 | 5 | 5 | **Yellow drone's fireballs** | **Yellow drone fireball** |
| 6 | 6 | 6 | **Reactor's red fireballs** | **Reactor's red fireball** |
| 7 | 7 | 7 | **screw up** | **(not listed)** |
| 8 | 8 | 8 | **Concussion missiles** | **Concussion missile** |
| 9 | 9 | 9 | **flares** | **Flare** |
| 10 | 10 | 10 | **Blue drone lasers** | **Blue drone laser** |
| 11 | 11 | 11 | **vulcan cannon** | **Vulcan bullet** |
| 12 | 12 | 12 | **Spreadfire cannon** | **Alternate spreadfire bullet** |
| 13 | 13 | 13 | **Plasma cannon** | **Plasma shot** |
| 14 | 14 | 14 | **Fusion cannon** | **Fusion shot** |
| 15 | 15 | 15 | **Homing missiles** | **Homing missile** |
| 16 | 16 | 16 | **Proximity bombs** | **Proximity bomb** |
| 17 | 17 | 17 | **Smart missiles** | **Smart missile** |
| 18 | 18 | 18 | **Mega missiles** | **Mega missile** |
| 19 | 19 | 19 | **Smart missile's trackers** | **Smart missile tracker** |
| 20 | 20 | 20 | **spreadfire shots** | **Spreadfire bullet** |
| 21 | 21 | 21 | **Slow homing missiles** | **Slow homing missile** |
| 22 | 22 | 22 | **Slow concussion missiles** | **Slow concussion missile** |
| 23 | 23 | 23 | **Spreadfire shots** | **Silent spreadfire bullet** |
| 24 | 24 | 24 | **Slow red lasers** | **Red robot laser** |
| 25 | 25 | 25 | **Slow green lasers** | **Green robot laser** |
| 26 | 26 | 26 | **unknown** | **Slow plasma shot** |
| 27 | 27 | 27 | **Enemy fireballs** | **Strong yellow drone fireball** |
| 28 | 28 | 28 | **Mega missiles** | **Boss mega missile** |
| 29 | 29 | 29 | **Smart missile blobs** | **Robot smart missile tracker** |
| 30 | 30 | 30 | **Laser 1** | **OUT OF RANGE (D1 weapon table ends at ID 29)** |

**Scope:** The original entry `30 - Laser 1` is outside D1 Registered's valid weapon IDs **0-29**. The original raw 7 label `screw up` is not proof of a valid weapon; its registered data is unconfigured.

### D1 registered - verified distinctions

- **5 vs 27:** different robot projectiles with different damage curves; 27 is considerably stronger at higher difficulty.
- **18 vs 28:** regular Mega missile versus boss-fired Mega missile (robot ID 23). They use equal base speed but different strength values.
- **12 / 20 / 23:** XSpreadfire, standard Spreadfire and Silent Spreadfire are separate projectile IDs. ID 23 has no wall-hit sound; its muzzle sound is *not* wholly disabled.
- **19 vs 29:** player and robot Smart missile children. Their damage and lifetime differ.

## Descent I - Shareware demos 1.0 and 1.4 (28 projectile slots)

**Source:** each version-matched `DESCENT.HOG` contains a `BITMAPS.BIN` encoded using the rotate/XOR scheme in the original [BMREAD.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BMREAD.C#L450-L477). Both decode to **28 `$WEAPON` declarations**, of which **23** are active in shareware. ID 7 is reserved (`$WEAPON_UNUSED`); IDs 13, 14, 18, 26 are registered-only (`@$WEAPON`) and unavailable in shareware.

**Two numberings:** `Projectile ID` is the zero-based position of the `$WEAPON` declaration. The original user-maintained DMLASERS Shareware list numbers special items one higher (for example reference 5 = projectile ID 4, reference 9 = ID 8); both are shown here without changing any stored bytes. The exact 1994/1995 demo EXE firing path is not independently disassembled.

| Projectile ID | Historical list number | Current projectile description | Speed (5 levels) | Damage Demo 1.0 | Damage Demo 1.4 | Change | Homing | Lifetime | Radius | Explicit robot weapon refs |
|---:|---:|---|---|---|---|---|---|---:|---:|---|
| 0 | 1 | Laser 1 | 120 (all) | 10 (all) | 10 (all) | - | no | 10 | 0 | - |
| 1 | 2 | Laser 2 | 125 (all) | 11 (all) | 11 (all) | - | no | 10 | 0 | - |
| 2 | 3 | Laser 3 | 130 (all) | 12 (all) | 12 (all) | - | no | 10 | 0 | - |
| 3 | 4 | Laser 4 | 135 (all) | 13 (all) | 13 (all) | - | no | 10 | 0 | - |
| 4 | 5 | Blue plasma shot | 15/30/45/60/85 | 2/3/4/5/6 | 2/3/4/5/6 | - | no | 10 | 0 | - |
| 5 | 6 | Yellow drone fireball | 15/30/45/60/85 | 3/4/6/7/8 | 3/4/6/7/8 | - | no | 10 | 0 | josh |
| 6 | 7 | Reactor's red fireball | 15/30/45/60/85 | 4/6/9/11/13 | 4/6/9/11/13 | - | no | 10 | 0 | - |
| 7 | 8 | (not listed in current DMLASERS) | **reserved/unused** | - | - | - | - | - | - | - |
| 8 | 9 | Concussion missile | 90 (all) | 30 (all) | 30 (all) | - | no | 10 | 30 | - |
| 9 | 10 | Flare | 120 (all) | 1 (all) | 1 (all) | - | no | 5 | 0 | - |
| 10 | 11 | Blue drone laser | 30/40/50/60/80 | 2/3/3/4/6 | 2/3/3/4/6 | - | no | 10 | 0 | violet |
| 11 | 12 | Vulcan bullet | 500 (all) | 4 (all) | 4 (all) | - | no | 3 | 0 | vulcnguy |
| 12 | 13 | Alternate spreadfire bullet | 130 (all) | 6 (all) | 6 (all) | - | no | 10 | 0 | - |
| 13 | 14 | (not listed in current DMLASERS) | **registered-only; not configured in shareware** | - | - | - | - | - | - | - |
| 14 | 15 | (not listed in current DMLASERS) | **registered-only; not configured in shareware** | - | - | - | - | - | - | - |
| 15 | 16 | Homing missile | 90 (all) | 40 (all) | 40 (all) | - | yes | 10 | 20 | - |
| 16 | 17 | Proximity bomb | 0 (all) | 30 (all) | 30 (all) | - | no | 35 | 40 | - |
| 17 | 18 | Smart missile | 85 (all) | 60 (all) | 60 (all) | - | no | 3 | 20 | boss1 |
| 18 | 19 | (not listed in current DMLASERS) | **registered-only; not configured in shareware** | - | - | - | - | - | - | - |
| 19 | 20 | Smart missile tracker | 90 (all) | 60 (all) | 22/24/26/28/30 | **changed** | yes | 8 | 0 | - |
| 20 | 21 | Spreadfire bullet | 100 (all) | 6 (all) | 6 (all) | - | no | 10 | 0 | - |
| 21 | 22 | Slow homing missile | 20/35/45/60/80 | 10/13/20/30/49 | 10/13/20/30/49 | - | yes | 35 | 20 | suprmech |
| 22 | 23 | Slow concussion missile | 40/50/60/70/95 | 10/15/20/30/50 | 10/15/20/30/50 | - | no | 10 | 30 | mech |
| 23 | 24 | Silent spreadfire bullet | 100 (all) | 6 (all) | 6 (all) | - | no | 10 | 0 | - |
| 24 | 25 | Red robot laser | 30/40/50/60/80 | 2/3/3/4/6 | 2/3/3/4/6 | - | no | 10 | 0 | smspider |
| 25 | 26 | Green robot laser | 30/40/50/60/80 | 2/3/3/4/6 | 2/3/3/4/6 | - | no | 10 | 0 | rifleman |
| 26 | 27 | (not listed in current DMLASERS) | **registered-only; not configured in shareware** | - | - | - | - | - | - | - |
| 27 | 28 | Strong yellow drone fireball | 15/30/45/60/80 | 5/6/8/12/18 | 5/6/8/12/18 | - | no | 10 | 0 | spider |


### Original Descent Master 2.0 names - D1 Shareware demos 1.0/1.4

The original Descent Master editor displayed **every name provided in `DMLASERS.TXT`**, independently of whether the game defined that projectile. The old reference numbers are not always stored raw laser values. **Bold** marks a changed, added, or missing name (including capitalization), compared with the current list. Descriptions are historical evidence of naming, not proof of an in-game weapon.

| Original reference no. | Raw laser | Projectile ID | Original Descent Master 2.0 name | Current description |
|---:|---:|---:|---|---|
| 1 | 0 | 0 | Laser 1 | Laser 1 |
| 2 | 1 | 1 | Laser 2 | Laser 2 |
| 3 | 2 | 2 | Laser 3 | Laser 3 |
| 4 | 3 | 3 | Laser 4 | Laser 4 |
| 5 | 4 | 4 | **Blue plasma balls** | **Blue plasma shot** |
| 6 | 5 | 5 | **Yellow drone's fireballs** | **Yellow drone fireball** |
| 7 | 6 | 6 | **Reactor's red fireballs** | **Reactor's red fireball** |
| 9 | 8 | 8 | **Concussion missiles** | **Concussion missile** |
| 10 | 9 | 9 | **Flares** | **Flare** |
| 11 | 10 | 10 | **Blue drone's lasers** | **Blue drone laser** |
| 12 | 11 | 11 | **Vulcan cannon** | **Vulcan bullet** |
| 13 | 12 | 12 | **Spreadfire cannon** | **Alternate spreadfire bullet** |
| 14 | 13 | 13 | **Plasma cannon** | **(not listed)** |
| 15 | 14 | 14 | **Fusion cannon** | **(not listed)** |
| 16 | 15 | 15 | **Homing missiles** | **Homing missile** |
| 17 | 16 | 16 | **Proximity mines** | **Proximity bomb** |
| 18 | 17 | 17 | **Smart missiles** | **Smart missile** |
| 19 | 18 | 18 | **Mega missiles** | **(not listed)** |
| 20 | 19 | 19 | **Smart missile's trackers** | **Smart missile tracker** |
| 21 | 20 | 20 | **Spreadfire shots** | **Spreadfire bullet** |
| 22 | 21 | 21 | **Slow homing missiles** | **Slow homing missile** |
| 23 | 22 | 22 | **Slow concussion missiles** | **Slow concussion missile** |
| 24 | 23 | 23 | **Spreadfire shots** | **Silent spreadfire bullet** |
| 25 | 24 | 24 | **Slow red lasers** | **Red robot laser** |
| 26 | 25 | 25 | **Slow green lasers** | **Green robot laser** |
| - | 27 | 27 | **(not listed)** | **Strong yellow drone fireball** |

**Scope:** The corrected D1 Shareware list ends at raw **27**. Projectile IDs **28 and 29** occur only in the D1 Registered data; they are not defined by the two examined D1 demos.

### D1 Demo 1.0 -> 1.4: version-specific differences

- The 806-line decoded `BITMAPS.BIN` descriptions differ in **exactly two lines**: the Smart Missile tracker weapon ID 19 and the boss1 robot. All other 27 `$WEAPON` declarations are text-identical.
- **Projectile 19 / Smart missile tracker:** speed is 90 on all levels and homing is unchanged. Damage changed from **60 (all)** in Demo 1.0 to **22/24/26/28/30** in Demo 1.4.
- **Boss `boss1`:** shields/strength rose from **1,200** (Demo 1.0) to **2,000** (Demo 1.4), a robot property rather than projectile damage.

### D1 Demo input hashes and source limitations

- Demo 1.0 HOG SHA-256: `b4621fb3d1b911c7fdd587faee84873fd92708f55b200e511fa0b5ab927c0194`; encoded BITMAPS.BIN SHA-256: `33ea715d15900a03e1a4df0549ed3292093281889bcc8793f0bf6685e2c5f557`.
- Demo 1.4 HOG SHA-256: `26d1e31e7709dfe6dddf17ccd37f5c82e866dce49a0faf07e90ba3213b288eab`; encoded BITMAPS.BIN SHA-256: `b6db41b2405d3356229c4d34e36e710c35ee07f02f4cc2ba0781e9145de2512c`.
- Parameters are read directly from the corresponding original, private BITMAPS.BIN numeric declarations. Missing optional parameters use BMREAD.C defaults. The robot column includes only explicit weapon_type= references in non-gated robot definitions; absent default-weapon references and numeric robot type IDs have not been independently verified in these early builds.
- This is file-data evidence, not a full reverse engineering of the corresponding executable. Unsafe/registered-only IDs are deliberately not presented as playable weapons.

## What changed between D1 Shareware Demo 1.4 and D1 Registered?

Comparison by **actual projectile ID**, using the original `BITMAPS.BIN` from Demo 1.4 and the registered `DESCENT.PIG`, not the text descriptions in Descent Master. The earlier Demo 1.0-to-1.4 changes are listed separately above.

| Projectile ID | Demo 1.4 | Registered | Weapon-data differences |
|---:|---|---|---|
| 12 | configured | configured | speed, damage |
| 13 | not configured / absent | configured | configuration / availability |
| 14 | not configured / absent | configured | configuration / availability |
| 15 | configured | configured | lifetime |
| 17 | configured | configured | damage |
| 18 | not configured / absent | configured | configuration / availability |
| 19 | configured | configured | damage, lifetime |
| 20 | configured | configured | speed, damage |
| 21 | configured | configured | speed, damage, lifetime, explosion radius |
| 22 | configured | configured | explosion radius |
| 23 | configured | configured | speed, damage |
| 26 | not configured / absent | configured | configuration / availability |
| 28 | not configured / absent | configured | configuration / availability, additional Registered projectile |
| 29 | not configured / absent | configured | configuration / availability, additional Registered projectile |

**14 projectile IDs differ** in these fields or in their configuration/availability. The comparisons are specific to the provided data files; they do not establish that every defined projectile is accessible through normal gameplay.

## Descent II - laser-level to projectile-ID mapping

The original D2 game code uses the stored raw laser-level byte. For raw values **0-3**, the projectile ID is unchanged. From raw **4**, the selected projectile ID is **raw + 26**, as long as the corresponding HAM weapon record exists.

$$
\text{Projektil-ID}=\begin{cases}
\text{Rohwert},&0\le\text{Rohwert}\le3,\\
\text{Rohwert}+26,&\text{Rohwert}\ge4.
\end{cases}
$$

For the files examined, D2 Registered has 62 stored records (maximum valid raw **35**), and D2 Demo 1.0 has 53 (maximum valid raw **26**). The exact early demo EXE firing path was not independently disassembled.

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
| 6 | 32 | Gauss bullet | Gauss bullet | 700 (all) | 25 (all) | no | 3 | 10 | 0 | - | - | - |
| 7 | 33 | Helix bullet | Helix bullet | 130 (all) | 11 (all) | no | 10 | 0 | 0 | - | - | - |
| 8 | 34 | Phoenix bullet | Phoenix bullet | 140 (all) | 12 (all) | no | 10 | 0 | 2 | - | - | - |
| 9 | 35 | Omega bullet | Omega bullet | 1000 (all) | 7 (all) | no | 0.01 | 0 | 0 | - | - | - |
| 10 | 36 | Flash missile | Flash missile | 110 (all) | 9 (all) | no | 30 | 80 | 0 | - | - | - |
| 11 | 37 | Guided missile | Guided missile | 60 (all) | 55 (all) | yes | 20 | 40 | 1 | - | - | - |
| 12 | 38 | Smart mine | Smart mine | 0 (all) | 30 (all) | no | 120 | 0.01 | 1 | 47 | - | - |
| 13 | 39 | Mercury missile | Mercury missile | 400 (all) | 50 (all) | no | 10 | 30 | 0 | - | - | - |
| 14 | 40 | Earthshaker missile | Earthshaker missile | 120 (all) | 220 (all) | no | 10 | 80 | 0 | 54 | - | - |
| 15 | 41 | Weak red bullet | - | 70/90/120/150/170 | 1/1/2/2/3 | no | 3 | 0 | 0 | - | 36, 37 | - |
| 16 | 42 | Fire ball | - | 15/25/45/60/80 | 2/3/4/5/6 | no | 10 | 0 | 0 | - | 28, 38 | - |
| 17 | 43 | Weak white laser | - | 25/35/55/80/90 | 3/4/5/7/8 | no | 10 | 0 | 0 | - | 39 | - |
| 18 | 44 | Slow Phoenix bullet | - | 35/45/65/80/90 | 4/5/6/8/9 | no | 10 | 0 | 2 | - | 25, 55, 57 | - |
| 19 | 45 | Medium speed Phoenix bullet | - | 70/90/110/140/160 | 5/7/9/11/12 | no | 10 | 0 | 2 | - | 45 (boss), 53 | - |
| 20 | 46 | Robot spreadfire bullet | - | 65/80/100/110/120 | 3/5/7/9/11 | no | 10 | 0 | 0 | - | 26 | - |
| 21 | 47 | Smart-mine tracker | Smart-mine tracker | 90 (all) | 25 (all) | yes | 12 | 0 | 0 | - | - | - |
| 22 | 48 | Green plasma ball | - | 50/80/100/120/150 | 3/5/7/8/9 | no | 10 | 0 | 0 | - | 24, 30, 59 | - |
| 23 | 49 | Robot smart-mine tracker | Robot Smart-mine tracker | 35/55/65/75/80 | 12/13/14/15/16 | yes | 12 | 0 | 0 | - | - | - |
| 24 | 50 | Robot flash missile | - | 35/55/65/85/95 | 2/4/6/7/8 | no | 10 | 50 | 0 | - | 50 | 30, 31 (boss) |
| 25 | 51 | Robot mine | Designer mine | 0 (all) | 10/15/20/25/30 | no | 35 | 40 | 1 | - | - | - |
| 26 | 52 | Robot gauss bullet | - | 100/250/400/400/400 | 6/8/10/13/15 | no | 3 | 7 | 0 | - | 27, 52 (boss) | - |
| 27 | 53 | Robot smart mine | Robot Smart mine | 0 (all) | 5/10/15/20/30 | no | 75 | 10 | 1 | 49 | - | 46 (boss) |
| 28 | 54 | Earthshaker missile tracker | Earthshaker fragment | 285 (all) | 100 (all) | yes | 10 | 80 | 0 | - | - | - |
| 29 | 55 | Robot mercury missile | - | 50/70/100/150/200 | 15/20/25/30/35 | no | 10 | 25 | 0 | - | 43, 46 (boss) | 52 (boss), 53 |
| 30 | 56 | Slow smart mine tracker | - | 40/50/60/70/90 | 15/20/25/30/35 | yes | 12 | 0 | 0 | - | - | - |
| 31 | 57 | Robot smart missile | - | 45/60/80/90/95 | 9/13/18/23/30 | no | 4 | 20 | 0 | 29 | - | 47 |
| 32 | 58 | Robot earthshaker missile | Robot Earthshaker missile | 50/70/90/110/120 | 60/70/85/100/110 | no | 10 | 80 | 0 | 59 | 64 (boss) | - |
| 33 | 59 | Robot earthshaker missile tracker | - | 40/60/80/100/120 | 9/15/20/27/30 | yes | 10 | 50 | 0 | - | - | - |
| 34 | 60 | Robot omega bullet | - | 100/150/170/190/210 | 5/7/10/12/14 | yes | 5.75 | 0 | 0 | - | 62 (boss) | - |
| 35 | 61 | Homing flash missile | - | 55/75/85/95/105 | 7/9/10/11/12 | yes | 10 | 80 | 0 | - | - | 62 (boss) |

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


### Original Descent Master 2.0 names - D2 Registered

The original Descent Master editor displayed **every name provided in `DMLASERS.TXT`**, independently of whether the game defined that projectile. The old reference numbers are not always stored raw laser values. **Bold** marks a changed, added, or missing name (including capitalization), compared with the current list. Descriptions are historical evidence of naming, not proof of an in-game weapon.

| Original reference no. | Raw laser | Projectile ID | Original Descent Master 2.0 name | Current description |
|---:|---:|---:|---|---|
| 1 | 0 | 0 | Laser 1 | Laser 1 |
| 2 | 1 | 1 | Laser 2 | Laser 2 |
| 3 | 2 | 2 | Laser 3 | Laser 3 |
| 4 | 3 | 3 | Laser 4 | Laser 4 |
| 5 | 4 | 30 | Super laser 5 | Super laser 5 |
| 6 | 5 | 31 | Super laser 6 | Super laser 6 |
| 7 | 6 | 32 | **Gauss cannon** | **Gauss bullet** |
| 8 | 7 | 33 | **Helix cannon** | **Helix bullet** |
| 9 | 8 | 34 | **Phoenix cannon** | **Phoenix bullet** |
| 10 | 9 | 35 | **Omega cannon** | **Omega bullet** |
| 11 | 10 | 36 | **Flash missiles** | **Flash missile** |
| 12 | 11 | 37 | **Guided missiles** | **Guided missile** |
| 13 | 12 | 38 | **Smart mines** | **Smart mine** |
| 14 | 13 | 39 | **Mercury missiles** | **Mercury missile** |
| 15 | 14 | 40 | **Earthshaker missiles** | **Earthshaker missile** |
| 16 | 15 | 41 | **Weak red bullets** | **Weak red bullet** |
| 17 | 16 | 42 | **Fire balls** | **Fire ball** |
| 18 | 17 | 43 | Weak white laser | Weak white laser |
| 19 | 18 | 44 | **Slow bouncing bullets** | **Slow Phoenix bullet** |
| 20 | 19 | 45 | **Bouncing fire bullets** | **Medium speed Phoenix bullet** |
| 21 | 20 | 46 | **Enemy spreadfire bullets** | **Robot spreadfire bullet** |
| 22 | 21 | 47 | **Smart mine glowballs** | **Smart-mine tracker** |
| 23 | 22 | 48 | **Glowballs** | **Green plasma ball** |
| 24 | 23 | 49 | **Slow smart mine trackers** | **Robot smart-mine tracker** |
| 25 | 24 | 50 | **Enemy flash missiles** | **Robot flash missile** |
| 26 | 25 | 51 | **Enemy mines** | **Robot mine** |
| 27 | 26 | 52 | **Enemy gauss bullets** | **Robot gauss bullet** |
| 28 | 27 | 53 | **Wierd smart mines** | **Robot smart mine** |
| 29 | 28 | 54 | **Earthshaker trackers** | **Earthshaker missile tracker** |
| 30 | 29 | 55 | **Enemy mercurys** | **Robot mercury missile** |
| 31 | 30 | 56 | **Fast smart mine trackers** | **Slow smart mine tracker** |
| 32 | 31 | 57 | **Enemy smart missiles** | **Robot smart missile** |
| 33 | 32 | 58 | **Enemy earthshakers** | **Robot earthshaker missile** |
| 34 | 33 | 59 | **Enemy earthshaker trackers** | **Robot earthshaker missile tracker** |
| 35 | 34 | 60 | **Enemy omega bullets** | **Robot omega bullet** |
| 36 | 35 | 61 | **Homing flash missiles** | **Homing flash missile** |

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
| 6 | 32 | Gauss bullet | Gauss bullet | 1000 (all) | 40 (all) | no | 3 | 10 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 7 | 33 | Helix bullet | Helix bullet | 130 (all) | 7 (all) | no | 10 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 8 | 34 | (not listed in current DMLASERS) | Phoenix bullet | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 9 | 35 | (not listed in current DMLASERS) | Omega bullet | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 10 | 36 | Flash missile | Flash missile | 110 (all) | 9 (all) | no | 30 | 80 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 11 | 37 | Guided missile | Guided missile | 60 (all) | 45 (all) | yes | 20 | 40 | 1 | n/a (HAM v2) | - | - | configured in Demo |
| 12 | 38 | Smart mine | Smart mine | 0 (all) | 30 (all) | no | 35 | 0.01 | 1 | n/a (HAM v2) | - | - | configured in Demo |
| 13 | 39 | (not listed in current DMLASERS) | Mercury missile | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 14 | 40 | (not listed in current DMLASERS) | Earthshaker missile | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 15 | 41 | Weak red bullet | - | 80/100/130/150/170 | 1/1/2/2/3 | no | 3 | 0 | 0 | n/a (HAM v2) | 37 | - | configured in Demo |
| 16 | 42 | Fire ball | - | 30/40/50/60/80 | 2/3/4/5/6 | no | 10 | 0 | 0 | n/a (HAM v2) | 38 | - | configured in Demo |
| 17 | 43 | Weak white laser | - | 40/50/60/80/90 | 4/5/5/7/8 | no | 10 | 0 | 0 | n/a (HAM v2) | 39 | - | configured in Demo |
| 18 | 44 | Slow Phoenix bullet | - | 50/60/70/80/90 | 4/5/6/7/8 | no | 10 | 0 | 2 | n/a (HAM v2) | 25 | - | configured in Demo |
| 19 | 45 | (not listed in current DMLASERS) | - | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 20 | 46 | (not listed in current DMLASERS) | - | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 21 | 47 | Smart-mine tracker | Smart-mine tracker | 90 (all) | 25 (all) | yes | 12 | 0 | 0 | n/a (HAM v2) | - | - | configured in Demo |
| 22 | 48 | Green plasma ball | - | 80/90/100/120/150 | 5/6/7/8/9 | no | 10 | 0 | 0 | n/a (HAM v2) | 30 | - | configured in Demo |
| 23 | 49 | (not listed in current DMLASERS) | Robot Smart-mine tracker | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |
| 24 | 50 | Robot flash missile | - | 45/55/65/85/95 | 3/4/6/7/8 | no | 10 | 50 | 0 | n/a (HAM v2) | 50 | 30, 31 (boss) | configured in Demo |
| 25 | 51 | Robot mine | Designer mine | 0 (all) | 30 (all) | no | 35 | 40 | 1 | n/a (HAM v2) | - | - | configured in Demo |
| 26 | 52 | Robot gauss bullet | - | 0 (all) | 0 (all) | no | 0 | 0 | 0 | n/a (HAM v2) | - | - | **not configured in Demo; configured in Registered** |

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


### Original Descent Master 2.0 names - D2 Demo 1.0

The original Descent Master editor displayed **every name provided in `DMLASERS.TXT`**, independently of whether the game defined that projectile. The old reference numbers are not always stored raw laser values. **Bold** marks a changed, added, or missing name (including capitalization), compared with the current list. Descriptions are historical evidence of naming, not proof of an in-game weapon.

| Original reference no. | Raw laser | Projectile ID | Original Descent Master 2.0 name | Current description |
|---:|---:|---:|---|---|
| 1 | 0 | 0 | Laser 1 | Laser 1 |
| 2 | 1 | 1 | Laser 2 | Laser 2 |
| 3 | 2 | 2 | Laser 3 | Laser 3 |
| 4 | 3 | 3 | Laser 4 | Laser 4 |
| 5 | 4 | 30 | Super laser 5 | Super laser 5 |
| 6 | 5 | 31 | Super laser 6 | Super laser 6 |
| 7 | 6 | 32 | **Gauss cannon** | **Gauss bullet** |
| 8 | 7 | 33 | **Helix cannon** | **Helix bullet** |
| 11 | 10 | 36 | **Flash missiles** | **Flash missile** |
| 12 | 11 | 37 | **Guided missiles** | **Guided missile** |
| 13 | 12 | 38 | **Smart mines** | **Smart mine** |
| 16 | 15 | 41 | **Weak red bullets** | **Weak red bullet** |
| 17 | 16 | 42 | **Fire balls** | **Fire ball** |
| 18 | 17 | 43 | Weak white laser | Weak white laser |
| 19 | 18 | 44 | **Bouncing fire balls** | **Slow Phoenix bullet** |
| 22 | 21 | 47 | **Smart mine glowballs** | **Smart-mine tracker** |
| 23 | 22 | 48 | **Glowballs** | **Green plasma ball** |
| 25 | 24 | 50 | **Enemy flash missiles** | **Robot flash missile** |
| 26 | 25 | 51 | **Enemy mines** | **Robot mine** |
| - | 26 | 52 | **(not listed)** | **Robot gauss bullet** |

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

## Historical Descent Master 2.0 naming ambiguities explained by game data

- **D2 raw 21 vs 22 vs 23:** actual projectile IDs **47 / 48 / 49**. ID 48 is **not homing** and has speed 50/80/100/120/150. IDs 47 and 49 are homing and receive an additional *quarter initial speed* adjustment in the published registered-game firing code. Thus appearance alone is misleading.
- **D2 raw 14 -> 28:** in Registered, Earthshaker ID 40 has `children=54` (raw 28); the latter is its homing fragment, not a second regular Earthshaker rocket.
- **D2 raw 32 -> 33:** robot Earthshaker ID 58 has `children=59` (raw 33); distinct missile and homing child.
- **D2 raw 18 / 19:** different Phoenix variants (IDs 44/45), with different speeds/damage values.

<!-- BEGIN D1 HISTORICAL WEAPON COMPARISON -->

## D1 historical edition cross-check (examined releases)

The five baseline tables remain unchanged. This supplement extends D1 coverage
to Shareware 1.1/1.2/1.3, Registered 1.0/1.4/1.4a, Anniversary Edition
and Destination Saturn. Resource identity is not executable identity or save compatibility.

### Shareware 1.0-1.4

The weapon declarations are in BITMAPS.BIN inside each HOG, not in the early PIG.
The full encoded BITMAPS.BIN is byte-identical across 1.0, 1.1, 1.2 and 1.3.
Their 28 slots (23 configured) therefore share the baseline 1.0 weapon table.
The 1.4 table differs; its values remain in the baseline comparison above.

| Edition | HOG bytes | HOG SHA-256 | BITMAPS.BIN SHA-256 | PIG SHA-256 |
| --- | --- | --- | --- | --- |
| Shareware 1.0 | 2365676 | b4621fb3d1b911c7fdd587faee84873fd92708f55b200e511fa0b5ab927c0194 | 33ea715d15900a03e1a4df0549ed3292093281889bcc8793f0bf6685e2c5f557 | c28a410eb71d9c37e977d6943114cac30035151983c75d63877a216960356594 |
| Shareware 1.1 | 2339773 | 5d8006cacac46fd512bc5583a20c0db97c2c39e3e47f02d60a6ad377dcce27c7 | 33ea715d15900a03e1a4df0549ed3292093281889bcc8793f0bf6685e2c5f557 | 08970f41398e1c8689f8964dda025b9fdbde8f382249f4f5ca0c3f12d0e69e14 |
| Shareware 1.2 | 2339773 | 5d8006cacac46fd512bc5583a20c0db97c2c39e3e47f02d60a6ad377dcce27c7 | 33ea715d15900a03e1a4df0549ed3292093281889bcc8793f0bf6685e2c5f557 | 08970f41398e1c8689f8964dda025b9fdbde8f382249f4f5ca0c3f12d0e69e14 |
| Shareware 1.3 | 2339773 | 5d8006cacac46fd512bc5583a20c0db97c2c39e3e47f02d60a6ad377dcce27c7 | 33ea715d15900a03e1a4df0549ed3292093281889bcc8793f0bf6685e2c5f557 | 08970f41398e1c8689f8964dda025b9fdbde8f382249f4f5ca0c3f12d0e69e14 |
| Shareware 1.4 | 2339773 | 26d1e31e7709dfe6dddf17ccd37f5c82e866dce49a0faf07e90ba3213b288eab | b6db41b2405d3356229c4d34e36e710c35ee07f02f4cc2ba0781e9145de2512c | 710f1c1bafc4c2fcb9623ebe701e2fff34c21b5d3d3e0fe164c1162615971a54 |

Compared displayed Shareware 1.0 -> 1.4 fields:

| Projectile ID | Field | 1.0-1.3 | 1.4 |
| --- | --- | --- | --- |
| 19 | damage | 60 (all) | 22/24/26/28/30 |

### Registered 1.0, later Registered releases and Saturn

Registered 1.0 has an early graphics/audio PIG and a 30-declaration weapon
table in BITMAPS.BIN in its HOG. The published BMREAD.C consumes a slot for
WEAPON_UNUSED and treats @ declarations as Registered-only, not unused.
There are 29 configured declarations in Registered mode. This interprets
the table using published source rules; the 1.0 executable was not disassembled.

Registered 1.4, 1.4a, Anniversary and 1.5 have byte-identical full PIGs.
The 1.5 packed weapon table above therefore also describes their resource data.
Saturn uses the same bounded 30 x 115-byte layout, but is not byte-identical.

| Edition | Source | Bytes | SHA-256 |
| --- | --- | --- | --- |
| Registered 1.0 | HOG / BITMAPS.BIN | 44586 | 5c680c69aa8061fe985b1ccb3024db5ae70f5ab6c07672538f0038d90c9fcd1f |
| Registered 1.0 | DESCENT.HOG | 7261423 | 661b486f859461d11d89a9998e292084d1017fb69514413bddcf3da26f138ca2 |
| Registered 1.0 | DESCENT.PIG | 4520145 | e9d79c427a1d6f57048a1e776a7c3c1e3c17e8b596f0597926dc437e395548b7 |
| Registered 1.4 | DESCENT.PIG | 4920305 | 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe |
| Registered 1.4a | DESCENT.PIG | 4920305 | 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe |
| Anniversary Edition | DESCENT.PIG | 4920305 | 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe |
| Registered 1.5 | DESCENT.PIG | 4920305 | 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe |
| Destination Saturn | DESCENT.PIG | 5039735 | 7ba97c8be98dc1a104a353fc673b3146058803438ebc7718e2d3104424617070 |
| Registered 1.4-1.5 / Anniversary | packed weapon table | 3450 | de02efee97118ffc13a2b737596e84c4b1195ff63500918b632657bd42417546 |
| Destination Saturn | packed weapon table | 3450 | 2bc59c523f6554abb3b7c3fc2a9962d45fd23244bf712a93e8315108bc9e69e7 |

The six displayed physics fields (speed, damage, homing, lifetime, radius,
bounce) were compared for every one of the 29 configured early Registered
declarations against the later packed table. Fields not listed below agree
in this comparison; slot 7 is unused in both. Other fields and runtime
behavior are not established by this text-to-binary comparison.

| Projectile ID | Field | Registered 1.0 | Registered 1.4-1.5 / Anniversary |
| --- | --- | --- | --- |
| 14 | damage | 30 (all) | 60 (all) |
| 28 | damage | 120/120/120/159/199 | 80/80/80/120/150 |
| 29 | damage | 22/24/26/28/30 | 11/12/13/14/15 |

For Saturn the entire 3,450-byte weapon table was compared record by record.
All differences are confined to the five strength integers of IDs 14, 28, 29.
The other 27 packed records are byte-identical to the later Registered table.

| Projectile ID | Field | Destination Saturn | Registered 1.4-1.5 / Anniversary |
| --- | --- | --- | --- |
| 14 | damage | 30 (all) | 60 (all) |
| 28 | damage | 120/120/120/159/199 | 80/80/80/120/150 |
| 29 | damage | 22/24/26/28/30 | 11/12/13/14/15 |

In particular, do not infer that a shared DGSS or RLPD version identifies
one exact resource set. Conversely, identical PIG or BITMAPS bytes do not
prove identical executable behavior. The D2 tables are unaffected.

Sources: [BMREAD.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BMREAD.C)
and the existing [BM.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BM.C) packed layout.

<!-- END D1 HISTORICAL WEAPON COMPARISON -->

## Provenance and limitations

- Public reference engine code: [Descent I BM.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BM.C), [Descent I WEAPON.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.H), [Descent I LASER.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/LASER.C), [Descent II BM.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/BM.C), [Descent II WEAPON.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.H), [Descent II LASER.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/LASER.C).
- The data describes the **specific files identified by SHA-256 above**. A modded HAM, different patch release or extra mission may change these numbers.
- D1 Demo 1.0 and 1.4 weapon definitions were recovered from the matching HOGs (BITMAPS.BIN) rather than inferred from their PIGs; the early EXEs were not disassembled to validate all firing-path mappings.
- In-editor raw-value/weapon labels and this reference are **read-only descriptions**; this file does not change gameplay and is not required by the application at runtime.
- No original game data files, recovered historical VB3 source, graphics or sounds are redistributed with this document.