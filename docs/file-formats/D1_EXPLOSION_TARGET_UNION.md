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

## Secondary explosion: sound mapping and Vclip selection

The follow-on to PR #161 adds two independent checks at the same
target reread, after the physical robot-index check, before the
earlier model/union checks. They run only for a scheduled active
spawn and an occupied target not flagged for deletion.

![Sekundäre Explosion: Sound und Vclip](../research/figures/d1-secondary-explosion-references.svg)

### Auswahl der Ressourcen

Die Sound-Auswahl ist **typunabhängig**, die Vclip-Auswahl
dagegen **typabhängig**. Die Felder sind vorzeichenbehaftet:
kein Abschneiden auf ein Byte vor der Prüfung.

| Zugriff | Rohwert (little-endian) | Auswahl |
| --- | --- | --- |
| Sound, jedes Ziel | signed 16 Bit, PIG 38444 + 486·i + 118 | negativ: stumm; sonst logische Sound-ID |
| Vclip, Roboter (Typ 2) | signed 16 Bit, PIG 38444 + 486·i + 116 | negativ: Vclip 2; sonst Rohwert |
| Vclip, Spieler (Typ 4) | signed 32 Bit, PIG D − 6640 + 1684 | negativ: Vclip 2; sonst Rohwert |
| Vclip, andere Typen | kein Tabellenfeld | Vclip 2 |

i bezeichnet die unsigned Objekt-ID, D den aus dem PIG-Header
gelesenen Verzeichnisoffset. Die Spielerreferenz stammt aus
der geladenen einzigen Schiffsdefinition. Auch ein Nicht-Roboter
kann einen Sound aus dem physisch vorhandenen Roboterslot
auslösen, verwendet aber nicht dessen Vclip-Feld.

Für eine nichtnegative Sound-ID s gilt 0 ≤ s < 250.
Mit S = zweite Sounds-Kopie und A = zweite AltSounds-Kopie
(siehe [Sound-Tabellen](D1_SOUND_MAP_COPIES.md)):

- Normalmodus: S[s] < 250.
- Low-Memory-Modus: A[s] = 255 überspringt den Sound;
  andernfalls A[s] < 250 und S[A[s]] < 250.
- Beide Modi müssen für denselben gespeicherten Zustand
  sicher sein. Die globale AltSounds-Prüfung bleibt unverändert.
  Kein neues Limit auf die deklarierte Sample-Verzeichnisanzahl.

Der Vclip muss physisch adressierbar sein (0 ≤ v < 70)
und 1 bis 30 Frames besitzen. Beim Anlegen des Fireballs
wird lifeleft aus Vclip[v].play_time gesetzt. FIREBALL.C
zeichnet nur bei positivem lifeleft. Für positiven
Ausgangswert p und Anzahl n wird die bereits vorhandene
32-Bit-Prüfung der Frame-Arithmetik benutzt: (n−1)·p
muss als signed 32 Bit darstellbar sein; der anschließende
Fixdiv-Quotient floor(((n−1)·p·65536)/p) ebenfalls.
Der größte positive Startwert der Lebensdauer ergibt die
obere Schranke des Produkts. Nichtpositive Dauer braucht
keine Draw-Division. Die erste FrameTime-Subtraktion
(oberste FrameTime = floor(65536/5)) darf jedoch auch dann
nicht unter INT32_MIN fallen. Null wird daher nicht pauschal
abgelehnt. Die Prüfung ist keine Lebensdauer-/Liveness-Garantie.
Das Soundfeld des Vclips selbst wird von diesem Spawn-Pfad
nicht abgespielt.

Quellbezug (öffentlicher Commit
[f6fb1c30](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)):

- [FIREBALL.C:902–915](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L902-L915):
  Vclip-Selector; 147–169 Initialisierung; 376–381 Draw;
  1045–1087 Spawn und unbedingtes Soundfeld.
- [BM.C:91–167](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L91-L167):
  Player_ship und physische Tabellen.
- [VCLIP.C:79–99](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/VCLIP.C#L79-L99):
  Frame-Index-Arithmetik.
- [OBJECT.C:1918–1919](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1918-L1919)
  und [GAME.C:1289](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1289):
  Lebensdauer-Subtraktion und FrameTime-Obergrenze.

Öffentliche Git-Blob-IDs:

```text
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C
348df42c7122178906a5cd9ca2f56ad3f080a4d8 MAIN/ROBOT.H
a5c8dd4d9a9d9036637b49c754f66189bec873dd MAIN/PLAYER.H
df1a468729f6179f07e87dc8578d070899e183e0 MAIN/VCLIP.H
745a6a8e598ff47c359384b3a690ea209380f383 MAIN/VCLIP.C
07f0c5dc309cbe5afad84d82c0836b707683d99e MAIN/BM.C
abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C
a8b96b8c0dab275761f8e181b8dd225f85a4e19d MAIN/GAME.C
```

Statischer Abgleich mit der passenden Retail-Executable:
29 Anker übereinstimmend, darunter Selector (0x17cf0–0x17d59),
Stufe 1 als Argument für die sekundäre Explosion (0x17fb3–0x17fba),
Erzeugung (0x17fe8), vorzeichenbehafteter Sound nach
Objekt-ID × 486 (0x1807d–0x180a7), positionaler Soundaufruf,
Vclip-Lebensdauer mit 82-Byte-Stride (0x16ba3, 0x16bc7)
und Laden der 132-Byte-Schiffsdefinition (0x11d0b–0x11d1c).
Dies belegt die untersuchten Zugriffe, nicht das gesamte
Retail-Verhalten. Die in PR #161 offene Frage nach der
Sound-Aufrufstelle wird damit zusammen mit der bereits
untersuchten effektiven Sound-Zuordnung eingegrenzt.

### Implementierung und Ressourcenbedarf

`DmsD1ExplosionMetadata` ist eine optionale 61-Byte-Zusammenfassung:
30 aufgelöste Robot-Vclips (255 = ungültig, negative Rohwerte
bereits als 2 aufgelöst), ein Spieler-Vclip und 30 Sound-Prädikate.
Die bestehende `DmsD1PigMetadata`-Struktur und ihr öffentlicher
Aufruf bleiben kompatibel. Der bisherige Aufruf liest keine
zusätzlichen Bytes. Die neue Variante liest bei deklarierten
Robotern aus dem vorhandenen Record, bei unbenutzter physischer
Kapazität vier Bytes pro Slot. Vier weitere Bytes kommen aus
der bereits positionsgeprüften Schiffsdefinition.
Zusätzlicher Leseumfang 4·(30−N)+4 Bytes, bei N=24 also
28 Bytes. Je unbenutztem Slot ein zusätzlicher Seek sowie
zwei für das Schiffs-Feld. Keine zusätzliche vollständige
Datei- oder Objektpassage, kein Heap und kein Schreiben
an Originaldaten. Neben den 61 Byte für den Aufrufer
werden 61 Byte lokale Staging-Daten und ein temporärer
32-Byte-Sound-Bitset verwendet.

`explosion spawn sound` und `explosion spawn vclip` sind
unabhängige Diagnosen im bisherigen Resource-Status 8.
Inaktive/negative Spawn-Marker und direktes Delete bleiben
von diesen neuen Prädikaten unberührt. Keine neue
Schreibfreigabe.

### Reproduzierbare Prüfung (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4.
Baseline: dev nach PR #161, Commit
`754c3216244aa9f788f8d172c514987877e185ec`.
Bash aus dem Repository-Wurzelverzeichnis; OLD verweist
auf einen unveränderten Checkout dieser Baseline.

```bash
OLD=/path/to/pr161
B=out/explosion-payload
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_lifetime_clips.c -o "$B/lifetime"
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
for test in pig resources lifetime object structure; do "$B/$test"; done
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" -o "$B/baseline.so"
cc $flags -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/reader.so"
python3 modern/tools/inspect_d1_saved_models.py --self-test
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_explosion_payload.py "$B/baseline.so" "$B/reader.so"
# Optional eigene, passende Referenzdateien; nur aggregierte Ausgabe.
python3 modern/tools/verify_d1_explosion_payload.py "$B/baseline.so" "$B/reader.so" --pig "$PIG" --exe "$EXE"
inkscape docs/research/figures/d1-secondary-explosion-references.svg --export-type=png --export-filename="$B/payload.png" --export-width=1120
```

Das neue Skript bildet das unabhängige Oracle direkt aus
Little-Endian-Rohwerten; es vergleicht auch die bisherige
PIG-Zusammenfassung byteweise und die bisherigen Parser-
Entscheidungen mit der Baseline. Referenzvarianten sind
hypothetische Mutationen in temporären Puffern, keine
originalen aktiven Spielstand-Explosionen.

| Fälle | Synthetisch | Referenzvarianten | Summe |
| --- | ---: | ---: | ---: |
| PIG-Mutationen | 1234 | 90 | 1324 |
| davon globale PIG-Ablehnung | 60 | 0 | 60 |
| Zielobjekt-Vergleiche (je zwei Prädikate) | 50952 | 37944 | 88896 |
| Vclip-Prädikat negativ | 1037 | 929 | 1966 |
| Sound-Prädikat negativ | 14190 | 14064 | 28254 |
| Abweichung vom Oracle | 0 | 0 | 0 |

Die unveränderte Referenz ergab 24 deklarierte Roboterslots
mit 24 sicheren Vclip-Auswahlen, 24 von 30 physisch sicheren
Sound-Slots und zwei sichere Spieler-/Standardclip-Optionen.
Referenz-PIG und Executable unverändert. Keine privaten
Dateinamen, Pfade oder Fingerprints veröffentlicht.

C89/UBSan: 1402 PIG-, 411 Ressourcen-, 332 Struktur-,
32 Objekt- und 26 Lifetime-Checks; 14 Python-Selbsttests;
22 Streaming-Gruppen einschließlich 46 neuer integrierter
Sound-/Vclip-Fälle in beiden Record-Reihenfolgen bzw. für
die Spielerdefinition. Frühere synthetische Spawn-Index-,
Union- und Sound-Map-Vergleiche erneut bestanden
(1032192, 242970 bzw. 5108 Fälle). Alle lokalen Prüfungen
ohne Fehler. CI und Windows-/Legacy-Laufzeit separat;
kein Originalspiel-Laufzeittest.

### Grenzen und nächster Schritt

Jetzt sind Auswahl und lokaler konsumierter Wertebereich
für beide Referenzen abgedeckt. Offen bleiben die
tatsächlich verwendeten Vclip-Frame-Bitmaps und deren
Paging, der enthaltene Objekte erzeugende Pfad, die
Ziel-Lebensdauer, Identität und Reihenfolge mehrfacher
Stufen sowie vollständige zeitliche Simulation. Insbesondere
beweist die akzeptierte nichtpositive Dauer keine
ordnungsgemäße spätere Zielentfernung.

Die Forschung wird hier im vorhandenen Formatdokument
fortgeführt; das zentrale Forschungsjournal und Handoff
bleiben wegen der zuvor blockierten Gesamtübertragung
unverändert. Kein neues separates Markdown-Journal.

## Secondary explosion: frame bitmaps and direct restore paging

Follow-on to #162. See [research continuation](../research/DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md).
No new writer or write authorization.

![Sekundäre Explosion: Bitmap-Referenzen und Paging](../research/figures/d1-secondary-explosion-bitmap-paging.svg)

### Zwei getrennte Konsumenten

STATE.C:948–964 verknüpft die belegten wiederhergestellten Objekte
mit ihren Segmenten; STATE.C:1062–1063 ruft danach das Laden
der Level-Bitmaps auf. PAGING.C:142–148 läuft über alle
Frames des gewählten Clips; PAGING.C:238–246 greift für
Roboter auf den rohen vorzeichenbehafteten exp2_vclip_num
zu, unabhängig von der gespeicherten Spawn-/Delete-Stufe.
Negative Auswahl bedeutet hier **überspringen**, nicht
Standardclip 2. Ein positiver oder nullwertiger Rohwert
muss in die physische Vclip-Tabelle passen. Die Spieler-
Vorladung in PAGING.C:291–298 verwendet get_explosion_vclip
mit Stufe 0; der Schiffswert gilt in beiden Stufen und ein
negativer Wert ergibt Standardclip 2. Bei n = −1 ist die
Vorladeschleife leer (die bestehende Metadatenprüfung lässt
sonst nur 1..30 zu). Markierung zur Löschung verhindert nicht
die Verknüpfung beim Restore. Die neue Diagnose
`secondary explosion preload` wird deshalb bereits beim
gewöhnlichen Objektpass für direkte, belegte Roboter und
Spieler ausgewertet, auch ohne aktiven sekundären Spawn.
Diese neue Diagnose kann einem früheren Spawn-Fehler für
denselben ungültigen positiven Selector zuvorkommen.

Beim tatsächlichen sekundären Spawn (vorherige Prüfungen
unverändert) wird hingegen der typabhängig aufgelöste
Vclip benutzt. FIREBALL.C:376–381 ruft den Zeichenpfad
nur bei positiver Lebensdauer auf. VCLIP.C:79–99 benutzt
das Active-Frame-Feld und verzweigt mittels VF_ROD (Bit 0
des 32-Bit-Felds bei +12) zu Blob oder texturiertem Rod.
Alle n potenziell konsumierten Frames werden geprüft,
nicht die unbenutzte Kapazität n..29. Nichtpositive
Lebensdauer braucht diese Draw-Prüfung nicht; ein direkter
Vorladezugriff bleibt trotzdem zu prüfen. Diagnose
`explosion spawn bitmap` in der bisherigen gezielten
zweiten Objektlesung, Resource-Status 8.

### Physische Grenzen und Einlagerung

Für Clip v und Frame k lautet der unsigned 16-Bit-Wert:
PIG[22912 + 82·v + 18 + 2·k]. N ist die Anzahl der
Bitmap-Verzeichniseinträge (0..1799). Die eingebaute Bitmap
0 ist 64×64, resident und besitzt keinen Verzeichniseintrag.
PIGGY.H:85–91 liest GameBitmaps[i].bm_flags **vor** dem
eigentlichen Aufruf von piggy_bitmap_page_in. Daher reicht
der interne Schutz in PIGGY.C:834–855 nicht aus, wenn i
außerhalb der physischen 1800er-Tabelle liegt.

- Originalreferenz: 0 ≤ i ≤ N.
- Normalmodus: verwende i.
- Low-Memory: falls i=0, bleibe bei 0; sonst lese
  j = unsigned16(PIG[D − 3600 + 2·i]); fordere 0 ≤ j ≤ N.
  D bezeichnet den PIG-Verzeichnisoffset. Keine rekursive
  Übersetzung und keine erfundene Sentinel-Bedeutung für
  Bitmap 65535. Bitmap 0 ignoriert ihre eigene Zuordnung.
- Der bereits vorhandene globale Header-/Rohdaten-/RLE-Test
  prüft alle registrierten Bitmaps. Maximaler Rohdatenumfang
  einer Bitmap: 511·255 = 130305 Byte. Bei gültiger
  RLE-Zeilengrammatik maximal 4+255+255·255 = 65284 Byte.
  Beide liegen unter der 2-MiB-Retail-Cachegröße
  (PIGGY.C:417,746). Ein einzelnes korrekt begrenztes Bitmap
  passt nach einem Cache-Flush hinein. Kein Beweis, dass alle
  Level-Ressourcen gleichzeitig in den Cache passen.
- Direkte Vorladung benötigt dieselbe physische Referenz-
  und Paging-Prüfung; keine neue allgemeine Formatvorgabe
  an die Bitmap-Geometrie.
- Blob-Draw (OBJECT.C:465–477): positive Breite und Höhe
  des Quell- und direkten Ersatzbitmap. Die Engine liest
  nach dem Page-in die Dimensionen und erhält das
  Seitenverhältnis über die Division durch die größere
  Dimension. Keine 64×64-Beschränkung für Sprites.
- Rod-Draw (OBJECT.C:481–505, 3D/ROD.ASM:178–197,
  TEXMAP/NTMAP.C:1021–1123): 64×64 für beide Modi,
  analog zur vorhandenen Texturmapper-Prüfung. Die
  UV-Umrechnung skaliert mit 64 unabhängig von den
  Headerdimensionen. Das Rod-Bit bestimmt die Regel;
  es ändert nicht die Paging-Schleife.

### Implementierung

Optionale, ABI-erhaltende Erweiterung
`DmsD1ExplosionBitmapMetadata`: 30 rohe Preload-Marker,
70 Paging-Prädikate und 70 Draw-Prädikate (170 Byte).
Der bisherige 61-Byte-Explosions-Summary und der allgemeine
PIG-Summary bleiben unverändert; die beiden bisherigen
API-Aufrufe lesen keine zusätzlichen Dateibytes.
`dms_d1_pig_metadata_with_explosion_bitmaps` ermittelt
die Bitmap-Dimensionen im vorhandenen Headerpass,
speichert sie als zwei 225-Byte-Bitsets und verwendet
nach dem validierten Verzeichnis die bereits positions-
geprüfte 1800-Wort-Translation. Drei weitere temporäre
225-Byte-Bitsets klassifizieren die Original- und direkt
übersetzten Indizes für Paging, Blob und Rod.
Eine zusätzliche begrenzte Lektüre von 3600+70·82 =
9340 Byte und zwei absolute Seeks; keine zweite vollständige
PIG-/Save-Passage und kein Heap. Der zusätzliche Stack
enthält 170 Byte Staging, 450 Byte Dimensions-Bitsets,
im Summary 675 Byte Prädikat-Bitsets und 120 Byte Puffer
(zuzüglich Skalaren); beim Aufrufer 170 Byte.
Bei Nichtanforderung des optionalen Summary entfällt
die zusätzliche Tabellenlektüre. Note: the common wrapper
still reserves its fixed local summary/dimension buffers.

Ungültige, nicht konsumierte Clip-Frame-Referenzen werden
nur klassifiziert, nicht global abgelehnt. Vorlade- und
Zeichenprädikate bleiben unabhängig. Vorhandene globale
Ressourcen-, Modell-, Sound- und Formatprüfungen bleiben
erhalten. Die PIG-Lektüre ist schreibgeschützt.

### Quellen und statischer Abgleich

Öffentlicher Commit
[f6fb1c30](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Öffentliche Git-Blob-IDs:

```text
49acde87f394f336ab9167b3970d701ad7494204 MAIN/STATE.C
ba125fb5902caacca95887dc24c567beffddd0b4 MAIN/PAGING.C
5a360a4e069d426021efd2bb24d38490fc646410 MAIN/PIGGY.C
bfe41f31c052b0748fd23fed52242ba4d166f66b MAIN/PIGGY.H
07f0c5dc309cbe5afad84d82c0836b707683d99e MAIN/BM.C
745a6a8e598ff47c359384b3a690ea209380f383 MAIN/VCLIP.C
df1a468729f6179f07e87dc8578d070899e183e0 MAIN/VCLIP.H
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C
abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C
4fdaae14b1af9036f4a6e48bc7f6198b0da1255f 3D/ROD.ASM
51a39ad8bf606ba5c132c443160bda4bde13168d TEXMAP/NTMAP.C
dba33b789d44d8536cd5d1b6d853f952b72807a7 2D/SCALE.C
```

47 statische Anker in einer passenden DOS-Executable:
0x55990 Paging-Schleife mit Zugriff +18 und Stride 2,
0x55d09 Roboter-exp2-Feld, 0x55e40 Spieler-Selector Stufe 0,
0x2d70f VF_ROD und Frame-Wort, 0xbf00 Blob mit Division,
0xbf80 Rod-Page-in, 0x25c88 Bitmap-Grenzen und
einmalige Xlat, 0x25ed0 Rückkopieren des Bitmap-Descriptors,
0x25af3 2-MiB-Cache und 0x5a650 Level-Paging nach Restore.
Kein ausführbarer Originalcode oder Originalassets
werden veröffentlicht. Kein Retail-Laufzeittest.

### Reproduktion und Ergebnis (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44,
Inkscape 1.4; optional libarchive für 7z.
Baseline ist der unveränderte dev-Commit
`943eb1ff823220773cf04ece99e1bb1722e965cc` (nach #163).
Bash aus dem Repository-Wurzelverzeichnis:

```bash
OLD=/path/to/baseline
B=out/explosion-bitmaps
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_lifetime_clips.c -o "$B/lifetime"
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
for test in pig resources lifetime object structure; do "$B/$test"; done
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" -o "$B/baseline.so"
cc $flags -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/reader.so"
python3 modern/tools/inspect_d1_saved_models.py --self-test
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_explosion_payload.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_explosion_bitmaps.py "$B/baseline.so" "$B/reader.so"
# Optional: eigenes Referenz-PIG oder 7z, nur aggregierte Ausgabe.
python3 modern/tools/verify_d1_explosion_bitmaps.py "$B/baseline.so" "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_explosion_bitmaps.py "$B/baseline.so" "$B/reader.so" --archive "$A" --static-only
inkscape docs/research/figures/d1-secondary-explosion-bitmap-paging.svg --export-type=png --export-filename="$B/bitmap.png" --export-width=1120
```

Das Oracle liest Bitmap-Header, Xlat und Frame-Wörter
direkt; vergleicht frühere API-Ergebnisse byteweise,
die beiden neuen Prädikate einschließlich unabhängiger
Vorlade-/Draw-Bedingungen, sowie unveränderte Eingaben.
Referenzmutationen sind hypothetisch und keine echten
gespeicherten Explosionsstufen.

| Vergleich | Synthetisch | Referenz | Summe |
| --- | ---: | ---: | ---: |
| PIG-Vergleiche | 1534 | 67 | 1601 |
| davon bereits laut Baseline PIG ungültig | 0 | 27 | 27 |
| physische Clip-Vergleiche (je zwei Prädikate) | 107380 | 2800 | 110180 |
| Zielobjekt-Vergleiche (je zwei Prädikate) | 151264 | 7840 | 159104 |
| Preload-Prädikat negativ | 20260 | 1216 | 21476 |
| Draw-Prädikat negativ | 16766 | 668 | 17434 |
| Oracle-Abweichungen | 0 | 0 | 0 |

Eine einzigartige passende Referenz-PIG: 70 physische
Clip-Slots paging-sicher (einschließlich leerer
Schleifen), 53 draw-sicher; 30 nichtnegative rohe
physische Robot-Selector, nicht 30 deklarierte Roboter.
Ein passendes Executable, 47 Anker. Archiv unverändert;
keine Dateinamen, Pfade oder Fingerprints veröffentlicht.

C89/UBSan: 1402 PIG, 423 Ressourcen, 332 Struktur,
32 Objekt, 26 Lifetime, 14 Python-Modell-Selbsttests;
23 integrierte Streaming-Gruppen, einschließlich
39 neuer Bitmap-/Paging-Fälle. Vorherige Spawn-
Sound-/Vclip-Matrix erneut bestanden. Lokale Tests
ohne Fehler; GitHub-CI getrennt.

### Grenzen

Die direkte Vorladung der Roboter-Sekundärclips und
des Spielerclips sowie der mögliche Draw eines neu
gespawnten sekundären Fireballs sind abgedeckt. Kein
Anspruch auf Vollständigkeit aller Vorladepfade:
primäre Roboter-Explosion, Boss-Gating, Matcen,
andere Vclip-Produzenten sowie schon gespeicherte
Fireball-/Weapon-/Powerup-/Hostage-Draws bleiben
gesondert zu untersuchen. Low-Memory wird als
direkte Einzelschritt-Zuordnung geprüft; geordnete
Cache-Alias-Historien durch das Rückkopieren ganzer
Bitmap-Deskriptoren und andere Cache-Konsumenten
werden nicht simuliert. Keine vollständige Rasterizer-,
Physics-/Liveness- oder zeitliche Simulation. Nächster
Schritt: der Produzent enthaltener Objekte innerhalb
des sekundären Explosionspfads.

## Secondary explosion contained-object producer

### Source selection and signed-byte semantics

This increment addresses the single-player branch inside
`do_explosion_sequence`, before the sound, model breakup and
secondary fireball deletion setup. Contained-object creation is
attempted even if allocation of that secondary fireball failed.
It does not follow from a delete-only timer.

Packed saved object (264 bytes), offsets 86/87/88/89:
signed type, ID, count and matcen creator. The first three have
different order in each physical 486-byte robot record in the PIG:
starting at 38444 + 486·i + 122, the four signed bytes are
ID, count, probability, type.

1. If signed saved count is positive, use the object's explicit
   type and ID, even if the target is not a robot. Do not consult the
   robot template (also when a later powerup replacement suppresses
   every item).
2. Otherwise, only an actual robot target selects its declared
   Robot_info entry. The template is eligible if its signed count
   is nonzero and its signed probability q is positive. A negative
   saved count is not an unsigned number of objects.
3. The dispatch accepts only types 2 (robot) and 7 (powerup);
   any other selected type reaches the original error branch.
   IDs are signed bytes when indexing the initial resource table;
   valid IDs are nonnegative and less than the corresponding
   declared count and physical capacity (30 / 29).

For a 15-bit random result r in [0,32767], the probability
bucket is floor(16·r/32768), an integer from 0 through 15.
The test is strictly bucket < q. If the buckets are uniform,
the marginal trigger probability for a nonzero template count is
min(16,max(0,q))/16. This is a mathematical conditional result,
not an empirically fitted distribution.

For a second result s in the same interval and signed template
count c, the initial result is floor(s·c/32768)+1, using the
retail arithmetic right shift. For positive c it lies in [1,c].
Even a **negative** nonzero template count can produce one
candidate when s=0, whereas many other results are <=0.
The consumer dispatch still examines the type. We intentionally
quantify over possible draw values without simulating the RNG
state or proving correlations between successive draws; negative
counts are not converted to a large positive unsigned count.

### Initial resource consumers and replacements

The powerup creation branch consumes Powerup_info[id].size
before allocation, then the powerup Vclip selector and its frame
time if allocation succeeds. The PIG table starts at 61286,
physical record width 16; its signed 32-bit clip ID is the first
word. Require the declared ID (physical 0..28), a defined physical
clip (0..69, 1..30 frames), and positive frame_time for the
subsequent powerup animation. No assumption that the saved
target's render-union clip equals the new powerup's clip.

The single-player replacement step can remove items (e.g.
nearby cloak, inventory limits) or change the ID:

| Original powerup | Additional candidate |
| --- | --- |
| Vulcan (13) | Vulcan ammunition (22) |
| Quad (12), Spreadfire (14), Plasma (15), Fusion (16) | Energy (1) |
| Other IDs | None |

We validate the union of original and possible substitute IDs,
independent of current inventory, nearby objects and random draws.
This is a conservative candidate policy, not an assertion that
each branch is reachable from every specific save. Deterministic
boss-gated energy suppression is recognized: if the target's
signed creator is -1, candidate energy produces no item, so its
initial resource lookup is skipped. The existing general object
check of explicit positive contained ID bounds is unchanged and
may still fail first. Neither suppression nor lack of free
object slots requires creating an item.

For robot children, the declared child's actual model is
already validated by the global PIG reader. A separate oddity
in the historical source is the initial radius expression:
the input to ObjId is the **contained type** (2), not the
contained robot ID. Consequently the chain is:

- fixed-tail offset 2430 (ObjId[2]), signed byte k
- 0 <= k < 30 (physical robot table, independent of declared count);
- model selector at 38444 + 486·k, signed 32-bit;
- declared valid polygon model required by our resource policy.

The newly allocated robot receives Robot_info[child_id].model_num
later. These two selectors are not equivalent in general.
Requiring a declared decoded radius model is stronger than
merely bounding the physical 85-slot array; no requirement
for the radius robot and child to be the same robot or for their
model IDs to match. The matching DOS executable confirms the
separate signed ObjId and physical robot/model lookups. It is a
surprising historical implementation detail, not proof of a bug
or of visible wrong geometry on original data.

### Implementation and bounds

`DmsD1ContainedMetadata` is an optional 150-byte extension.
It retains four raw bytes per declared robot (undeclared contents
zeroed), 29 physical normalized powerup clip IDs, and the resolved
radius model (255 for invalid physical selectors). The three
existing public metadata layouts and earlier APIs are unchanged.
No extra complete PIG or save pass: the declared robot records
were already read; each undeclared robot requires four additional
bytes only when the optional summary is requested; powerup
selectors require 29·4 bytes and the tail radius selector one
byte. At most 237 additional bytes; two absolute seeks for the
tail byte, bounded per-record reads/skips instead of skipping
the full powerup table. The local reader reserves the 150-byte
staging summary and 30-byte normalized model array, plus
scalars; the caller adds 150 bytes. No new heap buffer.

The existing targeted explosion-record revisit checks
`dms_d1_resource_explosion_contents`; the status is RESOURCE,
section "explosion spawn contents", offset immediately following
the target record. Both resource-only and geometry/position
entry points share it, after previous clip/bitmap diagnostics.
No new write authorization, no changes to existing parsers
without resource context, no extra target read. Inactive spawn,
unused target, pre-deletion flags follow the previous
snapshot-policy guard. Multiple source records are still reduced
to the existing spawn/delete bitsets.

### Public evidence

Commit [f6fb1c30](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Public source blob IDs:

```text
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (625–686, 690–884, 1033–1134)
abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (1385–1489)
8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (240–247, 418–421)
348df42c7122178906a5cd9ca2f56ad3f080a4d8 MAIN/ROBOT.H (146–149, 182)
86d41e7d54b304e0029cd4742e561eec2c62f8f4 MAIN/POWERUP.H (146–194, 210–223)
07f0c5dc309cbe5afad84d82c0836b707683d99e MAIN/BM.C (138–186)
756d7c161d9de04fc60178d3744c33892a87234e MAIN/BM.H (275–280)
30a83719971fb9d778b126e0336b6e14640c4825 MAIN/AI.H (150)
```

The static tool confirms 45 code-object-relative anchors:
0x17fed saved count and precedence, 0x18033 template count,
0x1803e probability bucket and signed probability, 0x18059
signed count arithmetic, 0x17831/0x17880 substitutions,
0x17890 boss creator, 0x1799f signed powerup size lookup,
0x17a26 clip and 0x17a35 frame time, 0x17b37–0x17b7c
independent radius chain and child ID, 0x17cbf dispatch.
These are independent static checks, not original game execution.

### Reproduction (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4;
optional libarchive. Use the immutable merged #164 commit
2829993c572377f5750cd055ac3c2d89874f5793 as OLD.
Bash from the repository root (same compilation as the previous
section; build old shared reader from matching checkout).

```bash
OLD=/path/to/baseline
B=out/explosion-contents
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_lifetime_clips.c -o "$B/lifetime"
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
for test in pig resources lifetime object structure; do "$B/$test"; done
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" -o "$B/baseline.so"
cc $flags -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/reader.so"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_explosion_bitmaps.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_explosion_payload.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_explosion_contents.py "$B/baseline.so" "$B/reader.so"
# Optional caller-supplied private reference archive:
python3 modern/tools/verify_d1_explosion_contents.py "$B/baseline.so" "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_explosion_contents.py "$B/baseline.so" "$B/reader.so" --archive "$A" --static-only
# Optional local-only disassembly ranges for the static inspection:
# --inspect-static 0x17fed 0x1807d; 0x17cb4 0x17cf0;
# 0x17900 0x17cb4; 0x17b30 0x17b84; 0x17990 0x17a4b; 0x17748 0x178c8.
inkscape docs/research/figures/d1-secondary-explosion-contents.svg --export-type=png --export-filename="$B/contents.png" --export-width=960
```

The independent Python oracle reads signed raw fields with
struct, constructs a candidate set and compares both the
previous summaries byte-for-byte and the new predicate against
synthetic and private reference mutations, with input preservation.
All 408 PIG comparisons were consistent with the baseline;
17 were already rejected by its unchanged global PIG checks.

| Check | Synthetic | Reference | Total |
| --- | ---: | ---: | ---: |
| PIG comparisons | 204 | 204 | 408 |
| Candidate comparisons | 32,766 | 32,628 | 65,394 |
| Candidate predicate rejected | 15,247 | 15,197 | 30,444 |
| Oracle disagreements | 0 | 0 | 0 |

One distinct compatible PIG and one matching executable.
Only anonymized counts; reference archive byte integrity
verified. These mutations are not observed live explosions.

C89/UBSan: 1402 PIG, 438 resource, 332 structure, 32 object,
26 lifetime checks; 24 integrated synthetic groups, including
48 new contained-object cases in both record orders. The earlier
bitmap (1534 PIG, 151264 targets) and payload (1234 PIG,
50952 targets) synthetic matrices also passed. CI separate.

### Remaining work

This increment covers the selected content dispatch, possible
substitutions and initial resource IDs; it does not model
future animation/bitmap paging of newly created powerups,
AI/movement of spawned robots, velocity arithmetic, recursive
nearby-object lookup/topology or reachable inventory and RNG
correlations. Original game execution and actual spawned-object
behaviour were not tested. Next: child powerup bitmap consumers,
then target lifetime/identity and ordered multiple explosion
records (including allocation failure, reused slots and mutations
of contains fields). No claim of full dynamic validation.

## Powerup bitmap consumers after secondary explosions

The distinction between paging and rendering is important here:
a powerup may have a valid page-in request but an invalid draw
shape. The newly spawned object's clip is selected from the
actual candidate powerup type (including the replacements from
the preceding section), not the explosion Vclip itself.

### Independent consumers and their predicates

- `PAGING.C::paging_touch_object` reads the signed 32-bit clip
  selector of each occupied saved RT_POWERUP (render type 5,
  record offset 188). Negative selectors are skipped.
- `paging_touch_all` walks declared `Powerup_info` entries
  twice, with the weapon paging loop between the two walks.
  Every nonnegative selector participates, independently of
  whether an object of that type exists, or could be spawned.
  The two walks have the same selection predicate but not
  necessarily identical cache histories. This is not classified
  as a demonstrated engine bug.
- Fixed Vclip 62 (VCLIP_POWERUP_DISAPPEARANCE) is also touched
  unconditionally, including levels without any powerup.
- `FIREBALL.C::object_create_egg` sets the child's clip,
  frame time, and initial frame 0. `POWERUP.C::draw_powerup`
  directly invokes `draw_object_blob`, not the generic
  `draw_vclip_object`. The VF_ROD bit does not redirect this
  rendering path, so rectangular positive-size bitmaps are
  valid even when VF_ROD is set.

Registered PIG layout: Vclip table starts at 22912, stride 82,
signed frame count at +4, signed frame time at +8, flags at +12,
30 unsigned 16-bit bitmap IDs at +18. The declared powerup
count is at 61282, records begin at 61286, stride 16, signed
Vclip selector at +0. The low-memory translation table lies in
the final 3600 bytes preceding the bitmap/sound directory.
Only declared powerup records, and only active Vclip frames,
are examined for their respective consumers. A clip with count
-1 has an empty paging loop; it is not a drawable fresh child.

Let D denote the existing structurally valid bitmap directory,
with resident bitmap 0 treated separately; the normal/low-memory
pair for active bitmap i is (i, Xlat[i]), except for bitmap 0
where it is (0, 0). The paging predicate P is that both IDs
in every active pair are in D (with the existing Xlat index
bound). The fresh-child draw predicate B requires a positive
frame count and P plus positive width and height for both IDs
of each pair. There is no 64-by-64 or square constraint.
A cached bitmap's later aliases are not simulated. This is the
same conservative original/direct-translation profile used by
the preceding explosion-bitmap checks.

The global table predicate is the conjunction of
`v < 0 || (v < 70 && P[v])` across the declared signed
selectors; the expiry paging predicate is P[62]. Saved direct
powerup paging uses this same signed-selector rule, but reads
the saved selector instead of the table. The fresh-child
candidate predicate is the previous initial-content predicate
intersected with B for each possible powerup clip, respecting
the previous candidate suppression/substitution rules.

### Frame recurrence (signed 16.16)

For a freshly spawned child let n be its active frame count,
Δ > 0 its frame time, k the current frame, t the remaining
time (initially Δ), and F the elapsed normal engine FrameTime.
POWERUP.C subtracts F then repeatedly advances and adds Δ
while the remaining time is strictly negative. Thus

    r = max(0, ceil((F - t) / Δ))
    t' = t - F + r Δ
    k' = (k + r) mod n

when calculated in exact mathematical integers. In the pinned
normal frame-time clamp (F1_0/150 through F1_0/5) F is 436
through 13107 raw units. With 0 <= t <= Δ, signed subtraction
and each addition are bounded, and there are at most 13107
advancements in one such update. At t-F = 0 the loop does not
advance. The animation uses frame_time, not total play_time;
all active frames are potential draw inputs. This is a local
resource/recurrence analysis, not a prediction of reachable
life duration, actual frame sequence or exceptional frame times.

### Implementation and scope

A new optional 71-byte DmsD1PowerupBitmapMetadata output
contains 70 blob predicates and a declared-table paging flag.
The PIG reader marks nonnegative in-range selectors in a
9-byte bitset during the existing table pass; it folds the
page and shape checks into the existing bitmap summary pass.
No added logical bytes read, seeks or full passes relative to
the merged #165 validation path. Internal staging adds 71+9
bytes and the structure caller adds a 71-byte result; existing
metadata layouts and entry points remain unchanged. The old
content candidate selection is shared, with the extra predicate
applied only in the new resource-aware path.

Per-record diagnostics: `saved powerup preload` and
`explosion spawn powerup bitmap` follow the prior prerequisites.
Global diagnostics `powerup table preload` and
`powerup disappearance preload` are deferred until the save
parse succeeds, at resource-level offset 0, so existing
per-record diagnostics retain precedence. Both resource and
geometry entry paths are covered. No write permission or save
format change.

### Public evidence

Commit [f6fb1c30](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Public source blob IDs:

```text
ba125fb5902caacca95887dc24c567beffddd0b4 MAIN/PAGING.C (142–149, 261–286, 410–435)
d28b300527063ab5170b2d694f3ea2f33791c67a MAIN/POWERUP.C (194–215, 241–255)
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (760–797)
df1a468729f6179f07e87dc8578d070899e183e0 MAIN/VCLIP.H (144–152)
abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (465–477, 885, 1918–1937)
a8b96b8c0dab275761f8e181b8dd225f85a4e19d MAIN/GAME.C (1286–1289)
5a360a4e069d426021efd2bb24d38490fc646410 MAIN/PIGGY.C
```

33 additional static executable anchors checked, including
code-object-relative 0x560fc–0x56130 and 0x5614d–0x56180
(the two powerup loops), 0x55dfa/0x55e22 (saved object paging),
0x561c0/0x561c5 (fixed clip 62), 0x1f896–0x1f8e7
(animation), 0x1f940–0x1f976 (direct blob draw at 0xbf00).
These are static matches, not live execution.

### Reproduction (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4.
Use the same C89/UBSan commands as the preceding reproduction
section, with OLD at the immutable merged #165 commit
c47dc3e35dac1d9da852e0013005ef2aa5964d28 and
B=out/powerup-bitmaps. After compiling the five tests and both
shared readers as above:

```bash
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_explosion_bitmaps.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_explosion_contents.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_powerup_bitmaps.py "$B/baseline.so" "$B/reader.so"
# Optional private input, supplied by caller:
python3 modern/tools/verify_d1_powerup_bitmaps.py "$B/baseline.so" "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_powerup_bitmaps.py "$B/baseline.so" "$B/reader.so" --archive "$A" --static-only
inkscape docs/research/figures/d1-powerup-bitmap-consumers.svg --export-type=png --export-filename="$B/powerup.png" --export-width=720
```

An independent raw Python oracle builds signed selector and
direct translation pairs, compares both new predicates and all
four previous reader summaries byte-for-byte, and verifies
input preservation. Candidate comparisons combine the prior
independent dispatch oracle with the raw bitmap predicate.

| Check | Synthetic | Reference | Total |
| --- | ---: | ---: | ---: |
| PIG comparisons | 338 | 234 | 572 |
| PIG rejected by unchanged checks | 1 | 49 | 50 |
| Clip comparisons (page and blob) | 23,590 | 12,950 | 36,540 |
| Global table rejected | 113 | 52 | 165 |
| Unconditional expiry page rejected | 25 | 15 | 40 |
| Child candidate comparisons | 19,534 | 11,174 | 30,708 |
| Child candidate rejected | 3,890 | 1,968 | 5,858 |
| Saved direct preload comparisons | 12,392 | 6,920 | 19,312 |
| Oracle disagreements | 0 | 0 | 0 |

One distinct compatible PIG and one matching executable;
anonymized counts only, reference archive unchanged. C89/UBSan:
1402 PIG, 453 resource, 332 structure, 32 object and 26
lifetime checks; 25 integrated synthetic groups including 52
new cases, both source/target orderings. Two earlier boss
suppression fixtures use a negative selector to isolate the
candidate rule from the new global preload predicate. New tests
separately cover invalid positive declared selectors despite
boss suppression. Previous synthetic content (204 PIG,
32766 candidates) and bitmap (1534 PIG, 107380 clips,
151264 targets) matrices passed. CI separate.

### Remaining work

The expiry effect's sound, creation, draw and lifetime semantics,
saved powerup draw shape, numeric size, velocity and spawned
robot AI remain outside this increment. Next examine expiry
effect consumers, followed by target lifetime/identity and
ordered explosion stages, allocation failure and slot reuse.
No runtime observation in the original game.

## Powerup disappearance effect: expiry, clip and sound

### Lifetime producer and controller

The finite-lifetime rule of FIREBALL.C's contained powerup
producer is based on the **actual** child ID: 1 (energy), 2
(shield boost), 10 (single missile), 11 (four missiles).
For random value s in 0..32767, the stored signed 16.16 lifetime is

    L0 = 64 * (3 * 65536 + s)
    T0 = L0 / 65536 seconds

so raw L0 ranges from 12582912 through 14680000 (192 through
223.9990234375 seconds); multiplayer divides the raw value by
two (96 through 111.99951171875 seconds). Other children keep
obj_create's exact IMMORTAL_TIME sentinel, 0x3fffffff. This is
not a general claim about all other producers or saved powerups.

OBJECT.C's movement loop skips OBJ_NONE and OF_SHOULD_BE_DEAD.
For an occupied record, the controller (CT_POWERUP=13 at
offset 10), not the nominal object type or render type, selects
do_powerup_frame; hostages can use this controller. The life
word at offset 90 is decremented by FrameTime unless it equals
the sentinel. Under the ordinary gameplay clamp F <= 13107,
the first signed subtraction requires L >= INT32_MIN + 13107
for a negative life value. A finite positive value larger than
the sentinel is not itself immortal; possible expiry is checked
conservatively without requiring a particular frame trace.

After the animation update, POWERUP.C tests L <= 0. It calls
object_create_explosion with the original object's position and
segment, radius 3.5 (raw 0x38000), fixed Vclip 62. If signed
Vclip[62].sound_num > -1 it links a non-looping full-volume
sound to the *original* object slot, regardless of whether
fireball creation succeeded. The generic OBJECT.C cleanup
instead marks OF_SHOULD_BE_DEAD for L < 0. If a first update
hits exactly zero and the object survives the rest of that
update, another update can reach the expiry path again before
marking it for deletion. This is a statically demonstrated
boundary mismatch, not a claimed observed duplicate in-game.

A second noteworthy path immediately after the negative-life
test reads Weapon_info[obj->id].damage_radius without a type
guard, confirmed in the DOS binary. This increment does **not**
validate that separate consumer or the damage/secondary weapon
path. Examine it next, including nonweapon IDs and physical
versus declared weapon slots. Do not infer a concrete runtime
bug or actual damage from the unguarded access alone.

### Fixed effect payload

FIREBALL.C's normal object_create_explosion supplies zero
damage, distance and force, parent -1. Successful allocation
creates OBJ_FIREBALL=1, CT_EXPLOSION=2, MT_NONE=0,
RT_FIREBALL=2, with lifeleft=Vclip[62].play_time and spawn_time,
delete_time and delete_objnum all -1. Allocation failure
returns NULL; POWERUP.C does not gate its sound call on this
result. The clip uses the **fireball** renderer, not the
powerup's blob-only path, so VF_ROD again selects the rod
predicate (64-by-64 under this project's direct-translation
profile) or the positive-dimension blob predicate.

The sound selector is a signed 16-bit field at
22912+82*62+16. Use the effective second Sounds/AltSounds pair
at directory-6640+1824 and +250 (see the earlier sound study).
Negative selectors are silent. For nonnegative s require
s < 250, Sounds[s] < 250, and either AltSounds[s]=255 or
(AltSounds[s]<250 and Sounds[AltSounds[s]]<250). This is the
established physical mapping bound in both supported memory
profiles, not a proof of loaded samples or actual audio output.
The published DIGI.C is a later port with a stubbed sound link;
the retail DOS routine at 0x22c54 demonstrably calls the worker
instead, so the port's stub must not be used as evidence of
silence.

The shared initial-fireball predicate (preceding stage-2
analysis) requires a defined clip, and, for positive P=play_time,
safe (n-1)*P and signed fixed-point division. For nonpositive P
there is no draw, but initial subtraction before explosion
control clamps the lifetime must fit signed 32 bits.
Positive P requires vclip_draw_ok[62]; nonpositive P skips
the draw predicate, not the independent sound predicate.
Requiring a defined clip even for a nondrawn fireball is the
existing conservative creation policy, not proof that every
unused negative-count clip would crash at runtime. The fixed
unconditional page predicate from #166 remains separate and is
still checked even when no finite powerup exists.

### Implementation

The new optional DmsD1PowerupExpiryMetadata output is one byte:
disappearance_sound_ok. It copies an already computed
SoundReferences.vclip_ok[62] in the existing Vclip/sound pass.
No additional logical PIG bytes, seeks or full passes, no
previous metadata layout or entry point changes. The existing
fireball arithmetic is factored into initial_fireball; the
existing contained-object selection is shared with an extra
expiry condition only for actual possible finite child IDs,
including energy substitution and boss energy suppression.

The saved path applies to active finite CT_POWERUP records,
independently of renderer or nominal type; it also checks
signed-life subtraction. The child path only applies when an
active spawn can produce a finite child. Both paths report
resource-level failure at the affected record end, as
"saved powerup expiry" or "explosion spawn powerup expiry",
after prior per-record clip/paging/candidate checks. Global
unconditional paging still follows successful parse. No new
write permissions. This is a conservative possible-consumer
check, not lifetime/interaction simulation.

### Public evidence

Commit [f6fb1c30](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Public source blob IDs:

```text
d28b300527063ab5170b2d694f3ea2f33791c67a MAIN/POWERUP.C (194–215)
86d41e7d54b304e0029cd4742e561eec2c62f8f4 MAIN/POWERUP.H (147–160)
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (147–171, 269–272, 376–383, 760–799, 1039–1046)
abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (1436, 1918–1937, 1988–1996, 2054–2060)
8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (273, 318)
df1a468729f6179f07e87dc8578d070899e183e0 MAIN/VCLIP.H (145)
745a6a8e598ff47c359384b3a690ea209380f383 MAIN/VCLIP.C (79–102)
a5b8b4bf0f35e09c888cc8d98607987d92863d0c MAIN/DIGI.C (1545–1569, 1607–1611; port caveat)
a8b96b8c0dab275761f8e181b8dd225f85a4e19d MAIN/GAME.C (1286–1289)
17cb66bd1eab01b16361c766a3af4a3a4a505db7 MAIN/WEAPON.H (180)
```

Independent static check: 46 additional code-object-relative
anchors, including 0x17a4b–0x17a80 (finite child IDs and
lifetime), 0xdb2a/0xdb39 (sentinel and subtraction), 0xdb60
(controller dispatch), 0xdbdf–0xdbfc (strict negative branch,
including unguarded weapon damage-radius access),
0x1f8e7–0x1f933 (nonpositive expiry, fixed radius/clip, signed
sound, original slot and volume), 0x16f0c–0x16f24 (wrapper zero
damage/distance/force), 0x16b40–0x16bcf (allocation, life and
unset timers), 0x22c54–0x22c5c (sound wrapper).

### Reproduction (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4.
Use the same C89/UBSan compilation as the contained producer
section, OLD at immutable merged #166 commit
3df5650830bcc1f7968ac84d610e6014ada51e15
and B=out/powerup-expiry. Build and run all five C89 test
executables and both shared readers from their respective
checkouts. Then run:

```bash
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_powerup_bitmaps.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_explosion_contents.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_explosion_bitmaps.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_powerup_expiry.py "$B/baseline.so" "$B/reader.so"
# Optional private input supplied by caller; no reference files committed.
python3 modern/tools/verify_d1_powerup_expiry.py "$B/baseline.so" "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_powerup_expiry.py "$B/baseline.so" "$B/reader.so" --archive "$A" --static-only
inkscape docs/research/figures/d1-powerup-expiry.svg --export-type=png --export-filename="$B/expiry.png" --export-width=720
```

The independent oracle compares all five original PIG summaries
byte-for-byte, performs exact signed calculations, reads both
effective sound mappings, reuses independent raw bitmap/clip
oracles and constructs finite candidate sets independently.
The private profile is printed locally only; no original asset
data, private filenames or archive fingerprints are published.
All input copies and the optional private archive were verified
unchanged.

| Check | Synthetic | Reference | Total |
| --- | ---: | ---: | ---: |
| PIG comparisons | 123 | 123 | 246 |
| PIG rejected by unchanged checks | 0 | 4 | 4 |
| Expiry predicates | 123 | 119 | 242 |
| Expiry predicates rejected | 66 | 53 | 119 |
| Saved comparisons | 13,284 | 12,852 | 26,136 |
| Saved rejected | 1,284 | 1,112 | 2,396 |
| Child candidate comparisons | 8,648 | 8,400 | 17,048 |
| Child candidate rejected | 1,798 | 1,688 | 3,486 |
| Oracle disagreements | 0 | 0 | 0 |

One distinct compatible reference PIG and one matching
executable. C89/UBSan: 1402 PIG, 476 resource, 332
structure, 32 object and 26 lifetime checks; 26 integrated
groups including 44 new cases (20 saved, 24 child in both
record orders). Prior animation/union fixtures explicitly
use immortal life for CT_POWERUP; prior child/bitmap fixtures
provide a valid fixed disappearance clip, isolating their
earlier predicates. Previous synthetic powerup bitmap (338 PIG,
19534 candidates), content (204 PIG, 32766 candidates), and
explosion bitmap (1534 PIG, 151264 targets) matrices passed.
CI separate. No original-game execution, sound playback,
allocation or repeated-expiry runtime observation.

### Next

Resolve OBJECT.C's generic weapon damage-radius access after
negative life and the potential extra damage-producing explosion;
then saved powerup draw shape, spawned robot requirements and
ordered explosion stages/target lifetime and slot identity.

## Generic negative-life weapon payload

![Negative-life routing and impact resources](../research/figures/d1-life-death-routing.svg)

### Two consumers, one physical table

The fixed powerup disappearance effect above is not the same
operation as the generic negative-life damage explosion.
OBJECT.C subtracts FrameTime unless lifeleft is exactly
IMMORTAL_TIME, dispatches the controller and then tests
lifeleft < 0. It marks the object for deletion and reads
Weapon_info[obj->id].damage_radius **without a type guard**.
LASER.C independently performs the same test in the CT_WEAPON
controller, then returns to its caller. If the object still
reaches the generic branch with negative life, the same
damage-explosion function can be invoked again within that
update. Homing turning can also reduce life after the first
test. These are static control-flow findings, not a measured
duplicate explosion or a proof of developer intent.

The ordinary CT_EXPLOSION controller clamps nonpositive life
to zero, so it does not reach that strictly negative generic
test. The countdown itself precedes the clamp. Pending-deletion
and vacant slots are skipped by the outer object loop.

The physical Weapon_info array holds 30 entries regardless of
the declared weapon count. A nonweapon object's ID is simply
used as an index into this unrelated table. No semantic weapon
identity or membership in the declared weapon count is implied.
BM.C reads all 30 packed rows. The following offsets are for
the tested DOS Registered PIG layout (row start 57832 + 115*i):

| Field | Row offset | Interpretation |
| --- | ---: | --- |
| robot_hit_vclip | 7 | signed byte |
| impact_size | 41 | signed 16.16 fixed |
| strength[k] | 45 + 4*k | signed 16.16 fixed, difficulty k = 0..4 |
| damage_radius | 109 | signed 16.16 fixed |

Radius zero skips the payload. Any other signed value, even
negative, enters it. FIREBALL.C uses the impact size, signed
hit Vclip, strength for both initial damage and force, radius,
and the signed 16-bit parent number overlaid at object-record
offset 160. Difficulty is read from the previously validated
32-bit save prefix field at offset 139. The fixed sound is
logical ID **11** (SOUND_BADASS_EXPLOSION), linked to the
old object before the explosion allocation; it is not the
hit Vclip's sound_num. Both effective sound-mapping modes must
be safe. Unlike paging, the direct consumer requires a valid
defined hit clip even when the signed selector is negative.
For positive play_time the initial fireball's shared draw
predicate checks the normal and directly translated low-memory
bitmap requirements under VF_ROD; the existing initial timing
predicate also checks its arithmetic bounds.

When strength S is positive and a robot is encountered, the
damage constructor may access Objects[parent] before checking
distance or visibility. The validator therefore requires
0 <= parent < 350 (physical object capacity), not current
occupancy or matching signature. Smart ID 17 also requires
that physical bound because create_smart_children can access
the parent. Smart child selection and allocation are not yet
validated. In the ordinary positive-radius R case and before
target-specific modifiers, the ideal fixed-point falloff is

    damage(d) = force(d) = S - fixmuldiv(d, S, R)
    ideal real-valued form: S * (1 - d/R), for 0 <= d < R

subject to target type and visibility conditions. Negative
radius is truthy but ordinarily fails the nonnegative-distance
test; the parent lookup still precedes that comparison.
No claim is made here about the numerical safety of impact
size, the force/damage arithmetic, geometry, target visibility,
allocation success, or the effects of a first call on a
potential second call.

### Snapshot policy and declared paging

The resource-dependent reader checks the countdown lower
bound for occupied non-pending slots using the established
maximum FrameTime of 65536/5 raw units. It conservatively
checks potential generic consumers with finite life, even
when their controller might remove or reset them beforehand.
Exact immortal life normally bypasses the potential payload,
except for CT_WEAPON with a declared homing resource. The
ordinary explosion controller is exempt from the payload test
but not from the preceding countdown check. Physical ID bounds
are enforced before reading radius, including undeclared
physical rows. This is prospective safety, not a simulation
or a promise that every reported consumer will execute.

For the finite explosion-produced powerup candidates (IDs
1, 2, 10, 11), the newly created object is zero-initialized
and count is set to 1. Its overlaid parent word at offset 160
is zero at creation. This is not evidence of later parent
provenance. The same substitution and boss suppression policy
is used as for the preceding child predicates. In the one
compatible reference profile, **0 of 4** finite child IDs have
a nonzero overlaid weapon radius; their normal disappearance
does not select this damage payload by that initial ID.

An independent level-load paging consumer loops over declared
weapons. For nonzero damage_radius it pages robot_hit_vclip
only if its signed value is nonnegative. The new global
predicate validates this impact clip's page requirements, not
its draw-time requirements or sound. Other weapon paging
fields and indirect calls (including the helper's inclusive
upper-bound comparison) remain out of scope.

The optional DmsD1LifeDeathMetadata summary is 61 bytes:
30 encoded impact entries (0 = zero radius, 1..70 = clip+1,
71 = signed negative selector, 255 = other invalid selector),
30 masks for positive strength by difficulty, one effective
fixed-sound predicate. It reads 24 additional logical bytes
per physical row (720 in total), with two extra seeks per row
(60); no second PIG pass. Existing summaries, ABI and logical
reads remain unchanged when the new optional output is absent.
New failure sections: object life death payload; explosion
spawn powerup death; weapon damage impact preload (global
offset zero). Both structural resource modes use the new
summary. No new write permission.

### Sources and binary cross-check

Public DOS source tree f6fb1c30a06725b403dfa7db4b251ecea1c3efc1,
[videogamepreservation/descent](https://github.com/videogamepreservation/descent).
Public blob IDs:

```text
abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (1419, 1919–1994, 2057)
4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (915–920, 989–1000, 1270ff.)
a45d375468243db7f18c52c2623d6f363fea4e14 MAIN/LASER.H (196)
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (171–198, 288–301, 1042)
f981f765a81a357c6ed611e7350fc3bd54f39df7 MAIN/SOUNDS.H (175)
17cb66bd1eab01b16361c766a3af4a3a4a505db7 MAIN/WEAPON.H (140–194)
07f0c5dc309cbe5afad84d82c0836b707683d99e MAIN/BM.C (145)
ba125fb5902caacca95887dc24c567beffddd0b4 MAIN/PAGING.C (198–216, 410–435)
```

42 independent DOS code-object-relative anchors: 0xdbdf–0xdbfc
(generic negative life), 0xf357–0xf378 (weapon controller
negative life), 0x16f6c–0x16ff1 (damage payload), 0xfdcb
(smart ID), 0x55c18–0x55c47 (impact paging), 0x56130–0x5614b
(declared paging loop). The static checks do not establish
original-game runtime frequency.

### Reproduction (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4.
Use the same C89/UBSan build commands as the contained producer
section, OLD at immutable merged #167 commit
9e6f4f771390dc4e8681f023b30b37c2be8bdffb,
and B=out/life-death. Build all five C89 executables and both
shared readers, run the executables, then:

```bash
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_powerup_expiry.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_powerup_bitmaps.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_explosion_contents.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_explosion_bitmaps.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_life_death.py "$B/baseline.so" "$B/reader.so"
# Optional private input supplied by caller; no reference data committed.
python3 modern/tools/verify_d1_life_death.py "$B/baseline.so" "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_life_death.py "$B/baseline.so" "$B/reader.so" --archive "$A" --static-only
inkscape docs/research/figures/d1-life-death-routing.svg --export-type=png --export-filename="$B/death.png" --export-width=720
```

The independent raw oracle verifies all six earlier summaries
byte-for-byte, all 30 physical entries, both sound modes,
the declared paging predicate, saved consumers and independently
constructed finite candidate sets. Inputs and reference archive
were unchanged. Only anonymized counts are published.

| Check | Synthetic | Reference | Total |
| --- | ---: | ---: | ---: |
| PIG comparisons | 182 | 182 | 364 |
| Physical row comparisons | 5,460 | 5,460 | 10,920 |
| Global preload comparisons | 182 | 182 | 364 |
| Global preload rejected | 35 | 35 | 70 |
| Saved comparisons | 362,648 | 362,648 | 725,296 |
| Saved rejected | 124,918 | 146,058 | 270,976 |
| Child candidate comparisons | 10,285 | 10,285 | 20,570 |
| Child candidate rejected | 1,145 | 1,149 | 2,294 |
| Oracle disagreements | 0 | 0 | 0 |

One distinct compatible reference PIG and one matching
executable. C89/UBSan: 1402 PIG, 505 resource, 332 structure,
32 object, 26 lifetime checks; 27 integrated groups including
44 new cases (28 saved, 16 child in both record orders).
Previous synthetic expiry, powerup bitmap, explosion contents
and explosion bitmap matrices passed. Earlier artificial spawn
targets now use immortal life to isolate the spawn predicates;
earlier isolated fireball timing fixtures use CT_EXPLOSION
with inactive timers. CI separate. No original-game execution.

### Next

Investigate Smart child creation, the damage/force and
geometry prerequisites, saved powerup draw shape, spawned
robot requirements, and ordered explosions with target slot
identity and lifetime changes.

## Smart child selector and weapon ancestry

![Smart candidate selection and bounded snapshot ancestry](../research/figures/d1-smart-parent-chain.svg)

### Producer and candidate list

FIREBALL.C calls create_smart_children after the damage explosion
constructor whenever the source pointer is non-null, even if the
fireball allocation failed. LASER.C tests source ID 17 (SMART_ID),
not its object type. The ordinary physical weapon collision path
in COLLIDE.C also reaches explode_badass_weapon when the damage
radius is nonzero; negative remaining life is not necessary.

The Smart producer reads the signed saved parent_type word at
object offset 158, independently of the current object in the
slot referenced by parent_num (signed word at 160). It attempts
six child creations. Exact parent_type == OBJ_PLAYER (4)
selects weapon row 19, otherwise row 29. The original
Laser_create_new explicitly substitutes row zero when the
requested row is outside N_weapon_types. This is an engine
fallback, not proof that the requested resource is present:
the strict snapshot validator requires the selected row to
be declared instead of accepting the implicit substitution.

The target scan visits objects in slot order up to the
highest occupied index. Eligible candidates are uncloaked
robots and players, excluding the saved parent number;
robot-origin blobs exclude robots, and multiplayer cooperative
and team conditions further filter players. The team calculation
also reads the current parent slot's ID. The quick distance
must be strictly below 150 * 65536 and the FQ_TRANSWALL
visibility test must succeed. This is a quick distance, not
exact Euclidean distance. At most 30 candidates are retained;
the scan stops when that capacity is reached, rather than
sorting the list by distance.

If N = 0, all six attempts use goal -1 (random direction).
For 1 <= N <= 30 and raw nonnegative DOS rand() value
0 <= u <= 32767, the list index is

    j = floor(u * N / 32768),  0 <= j < N.

Sampling is with replacement, not a guarantee of six different
targets. If all 32768 raw values were equally likely, each list
index would have either floor(32768/N) or ceil(32768/N)
preimages. This is an index bound, not a measured RNG
distribution or a reproduction of the game simulation. The
first attempt enables firing sound; subsequent attempts disable
it even if the first allocation failed. No target-selection
simulation, team-ID safety, visibility, direction normalization,
RNG behavior, muzzle-flash/sound, or complete child resource
validation is implemented in this increment.

### Parent traversal and snapshot policy

Laser_create_new initializes a new weapon's parent fields from
the direct producer. If that producer is itself OBJ_WEAPON
(type 5), the function repeatedly follows the current object's
parent_num, updating the new child's parent number, type and
signature from the reached slot. The loop does not check
signature equality or bound the depth. The saved controller
does not gate the loop: it inspects the actual object type.
Consequently raw overlays in a weapon with a mismatched
controller can also supply links. A cyclic or out-of-capacity
chain is unsafe when this consumer is reached.

A vacant slot (including a physical slot beyond the saved
count) ordinarily has OBJ_NONE after restore (STATE.C resets
the table, then OBJECT.C rebuilds the free list). However
the new child is allocated before the parent walk. A reachable
free slot may now contain that newly allocated weapon: its
initial parent points back to the producer. That may turn
a previously terminating path into a cycle. A pending-deletion
slot is also potentially reusable. This is a conditional
allocation-alias hazard, not a proven original-game hang.
We conservatively reject such terminals for the studied Smart
consumer rather than attempt to predict future slot allocation
or accept a stale reference as an ownership guarantee.
This can reject otherwise playable snapshots; a future precise
allocation/identity policy may relax this conservative result.

For a graph with n restored records, a path through distinct
slots must reach a terminal in at most n inspections; otherwise
it contains a repeated slot. The compact snapshot uses one
unsigned short per physical slot: a physical link, occupied
nonweapon terminal, or potentially reusable slot. Invalid raw
weapon edges (including -1) normalize to out-of-capacity 350,
never an internal terminal sentinel. Only potential actual
weapon Smart sources are queried. Nonweapon Smart ID overlays
can select a child by the saved parent_type, but they do not
enter the ancestry walk because the direct source is not a
weapon. The graph does not claim that an occupied terminal is
the original owner or will remain occupied later.

The resource path identifies occupied, non-pending ID-17
objects with nonzero radius that can reach the preceding
generic expiry branch or (actual OBJ_WEAPON) a collision
explosion, including immortal-life weapons. It checks the
declared child row plus the existing direct damage payload
(including its physical parent bound); for actual weapon
sources it checks the graph after the full object pass.
This order is independent of save-record order. Both
resource-dependent structure modes use this policy.
Failure sections are smart child resource (record-end offset)
and smart child parent chain (source-record-end offset).
The structural-only mode retains its previous interpretation.
No second object pass, additional PIG reads or metadata ABI
change. On the tested 16-bit-short layout the ancestry array
and source bitset total 700 + 44 = 744 bytes of bounded scratch
in counted(). No new write permission.

### Sources and binary cross-check

Public DOS source tree f6fb1c30a06725b403dfa7db4b251ecea1c3efc1,
[videogamepreservation/descent](https://github.com/videogamepreservation/descent).
Public blob IDs:

```text
4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (194–243, 302–320, 327–345, 1224–1356)
a45d375468243db7f18c52c2623d6f363fea4e14 MAIN/LASER.H (196, 198, 203)
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (274–301)
a1f69c859ffda308c8f0b5a688f857d7c70c600c MAIN/COLLIDE.C (922, 1195, 1306, 1632, 1795, 1842)
8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (244–245, 360–361)
49acde87f394f336ab9167b3970d701ad7494204 MAIN/STATE.C (928–969)
abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (1052–1067, 1246–1257, 1406–1419, 2126–2143)
```

44 independently matched DOS code-object-relative anchors:
0xe32b–0xe335 (undeclared row fallback), 0xe617–0xe665
(actual weapon ancestor loop, physical stride 264,
signed parent word and back edge), 0xfcea–0xfd6d
(random-direction sentinel and creation call),
0xfdb8–0xff25 (signed owner word, ID 17, filtering,
distance, 30-entry capacity), 0xff32–0xffbb
(sound flag, rows 19/29, six attempts and random index).
Static findings do not establish runtime frequency.

### Reproduction (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4.
Use the same C89/UBSan executable build commands in the
contained producer reproduction section with B=out/smart-parent.
OLD is immutable merged #168 commit
1a894cbf3b8d21ea76dc4c3f67a7ff00343c3b93.
Build all five executables as before, run them, and include
the object helper in the new shared reader:

```bash
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" -o "$B/baseline.so"
cc $flags -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c modern/core/dms_d1_object.c -o "$B/reader.so"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_life_death.py "$B/baseline.so" "$B/reader.so"
python3 modern/tools/verify_d1_smart_parent.py "$B/reader.so"
# Optional private archive; no reference files committed.
python3 modern/tools/verify_d1_smart_parent.py "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_smart_parent.py "$B/reader.so" --archive "$A" --static-only
inkscape docs/research/figures/d1-smart-parent-chain.svg --export-type=png --export-filename="$B/smart.png" --export-width=720
```

The independent graph oracle traverses raw records using a
visited set rather than the C bounded walk. It checks all
three-node combinations from ten node choices, deterministic
random graphs of five sizes, and 350-slot path/cycle boundaries.
The independent raw PIG mutation oracle composes the preceding
impact predicate with the child selector and strict declared
count. Reference save tables are deduplicated compatible-layout
DGSS v7 non-between-level candidates, not fully validated
save/level pairs; all weapon ancestries are inspected diagnostically
whether or not a Smart producer is present.

| Check | Synthetic | Reference | Total |
| --- | ---: | ---: | ---: |
| PIG mutations accepted | 30 | 30 | 60 |
| Selector/payload comparisons | 69,120 | 69,120 | 138,240 |
| Selector/payload rejected | 4,736 | 4,736 | 9,472 |
| Graph comparisons | 11,560 | 4 | 11,564 |
| Graph rejected | 8,608 | 0 | 8,608 |
| Oracle disagreements | 0 | 0 | 0 |

One compatible distinct reference PIG, both fixed child rows
declared; 15 distinct compatible-layout save tables, four
weapon ancestry comparisons, zero potential actual weapon
Smart sources in these tables. No positive reference Smart
snapshot; synthetic cases supply that coverage. One matching
executable. Reference archive and test copies unchanged.
C89/UBSan: 1402 PIG, 520 resource, 332 structure, 44 object,
26 lifetime checks; 28 integrated groups including 30 new
cases in both record orders. Previous synthetic negative-life
matrix (182 PIG, 5,460 rows, 362,648 saved, 10,285 child
comparisons) passed. CI separate; no original-game execution.

### Next

Resolve the selected child row's actual render, flash/sound,
initial lifetime and physics prerequisites. Then investigate
damage/force and geometry, saved powerup draw shape, spawned
robots and ordered target slot identity.

## Smart child creation: render, sound, lifetime and physics

![Smart child creation and flight](../research/figures/d1-smart-child-creation.svg)

Both fixed child rows (19 and 29) are declared in the bounded
reference profile; both use WEAPON_RENDER_VCLIP. The validation
nevertheless covers every supported creation mode. This is the
selected **new** object, not the render union of the saved
producer. The object constructor clears the new record.

### Consumers of a newly selected row

Weapon rows are 115 bytes at 57832 + 115 × ID. Offsets below
are relative to the row; multi-byte fields are little endian.

| Offset | Field | Consumer |
| ---: | --- | --- |
| 0–3 | signed render mode, model, inner model, persistence | constructor, polygon draw, physics flags |
| 4, 5 | signed flash Vclip byte, signed flash sound word | flash and first sound attempt |
| 7, 10, 15 | robot-hit, wall-hit, weapon Vclip signed bytes | impact paging, wall paging, weapon draw |
| 18, 19 | bounce, homing | initial flags, later tracking |
| 31, 33, 37 | bitmap word, blob size, flash size | sprite and fireball |
| 45, 65 | five strength and five speed fix values | difficulty-dependent shields and speed |
| 85, 89, 93, 97 | mass, drag, thrust, polygon length/width ratio | initial and later physics, polygon size |
| 105, 109, 113 | lifetime, damage radius, picture word | controller, impact, paging |

* Mode −1 (raw 255): RT_NONE; no active image payload.
* Mode 1: RT_LASER dispatches to bitmap/blob drawing, not
  the unsupported legacy mode 0. Require positive blob size
  and valid normal and direct low-memory bitmap dimensions.
* Mode 2: RT_POLYOBJ; the radius is fixdiv(model.rad, ratio)
  and length is 2 × model.rad. Require positive radius and
  ratio, representable positive size and length, and the
  already checked outer and optional near inner polygon
  model with the fresh zero mask and no texture override.
* Mode 3: RT_WEAPON_VCLIP uses the selected physical Vclip,
  positive blob size and positive frame count. VF_ROD picks
  the textured rod path, otherwise blob; reuse the preceding
  bitmap draw prerequisites. Mode 0 and other render values
  are not authorized for fresh children.

The first of the six attempts receives make_sound=1;
subsequent attempts receive zero, even if the first allocation
fails. Signed negative sound skips the lookup; otherwise both
normal and effective low-memory map entries must be safe.
Actual OBJ_WEAPON source or Viewer source suppresses the
muzzle flash, independently of the sound. A nonweapon source
might not be Viewer, so check the possible flash clip,
its constructor time arithmetic and positive-size draw path.
No guarantee that a sound is actually audible or a flash
successfully allocated.

### Lifetime arithmetic

The constructor copies the selected lifetime into lifeleft.
The Vclip renderer repeatedly subtracts positive play_time P
while lifeleft > P. For positive raw L the equivalent wrapped
time is t = 1 + ((L−1) mod P); for nonpositive L it is L.
At positive multiples of P, t=P, not zero. P must be positive.
For n frames, the renderer computes the raw product (n−1)t
before fixdiv; signed 32-bit bounds apply separately to that
product and the truncation-toward-zero division result
((n−1)t × 65536)/P. The frame selector subtracts its
integer part from n−1, clamping the upper end.

Use the established maximum raw FrameTime F=65536/5 rounded
down. Initial negative life must permit the subtraction of F
even for non-Vclip modes. A fresh Vclip can draw immediately.
The positive interval up to min(L,P), and the possible
negative pending-removal remainder, are checked with endpoint
arithmetic. For nonnegative initial life the lower bound is
−F without homing, −4F with homing (controller starts from
a nonnegative post-countdown value). A nonhoming immortal
sentinel does not count down. For negative initial life the
lower bound is L−F. This is a conservative bound, not a proof
of actual draw timing or scheduling cost: the original wrap
loop itself can be slow for very small positive P.

### Initial physics and subsequent tracking

Let S be the selected difficulty speed, T the raw thrust,
and d the unit launch direction. Neither Smart child is the
proximity weapon, so inherited parent speed is zero. In raw
signed 16.16 arithmetic, division by a positive integer
truncates toward zero:

- v0 = trunc(S/4); if T ≠ 0, v0 = trunc(v0/2).
- velocity = d × v0; initial thrust starts zero, then for
  T ≠ 0 it becomes velocity × fixdiv(T,v0).
- mass, drag, strength[difficulty] and lifetime are copied
  from the selected row. Persistence sets a bit through
  persistent × PF_PERSISTENT. Ordinary weapon construction
  does not set PF_USES_THRUST merely because T is nonzero.

Both Smart-child IDs initially set PF_BOUNCE even if the
row's own bounce field is zero. If homing_flag is nonzero
and GameTime is **strictly later** than creation_time + 0.125 s,
the homing controller clears that bit before tracking. Correction in
PR #180: the LASER.C half-second comment disagrees with LASER.H
(F1_0/8) and the executable addition of raw 0x2000.
If an eligible target is tracked and speed + 1 < S,
speed increases by fixmul(S,FrameTime/2), capped at S.
The direction adds the target unit vector once for polygon
mode and twice otherwise, then normalizes. Turning consumes
additional life when |1−dot| > 1/8:
fixmul(16 × min(|1−dot|,1/4),FrameTime), up to 4 FrameTimes
(the source comment's two-second description differs from
its arithmetic). When T is nonzero, later velocity is capped
by the selected S. Negative life triggers the existing
expiry path; periodic very slow weapon deletion is separate.

Strict validator policy: ordinary persistence 0/1, positive
mass with representable reciprocal (raw mass ≥ 3),
drag in [0,65536], nonnegative selected speed, and where
T ≠ 0 a positive v0 with a signed 32-bit representable
fixdiv(T,v0). Negative T is not by itself rejected.
These are conservative prerequisites, not exhaustive
constraints on a valid original engine state. Vector
normalization, actual forces, impact strength/geometry,
position shifts, dynamic target/slot identity, clock wrap,
and full flight/collision evolution remain out of scope.

### Independent paging and implementation

The declared weapon paging pass touches nonzero picture,
nonnegative flash and wall clips, robot-hit clip when
damage radius is nonzero (previous step), and the render
specific resource (weapon Vclip, model or bitmap).
Paging requirements differ from active draw: a negative
signed Vclip selector skips preload but is not a valid
active Vclip. Check both declared fixed child rows even
without a Smart source. Existing model texture and page
checks are reused.

The optional 34-byte DmsD1SmartChildMetadata summary extends
neither predecessor ABI nor saved record. Each of the two
17-byte rows includes only selected fields and compact
predicates. The two 93-byte contiguous reads replace
24 logical bytes and three seeks per row relative to the
previous full death pass: +138 logical bytes, −6 seeks,
one existing PIG pass. Struct-only mode and write
authorization are unchanged. Active diagnostics are
smart child render/flash/sound/lifetime/physics (source
record-end offset); independent smart child preload
(global offset zero).

### Sources and static binary checks

Same public source tree as above (f6fb1c30a06725b403dfa7db4b251ecea1c3efc1):

```text
4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (68–99, 194–243, 278–399, 915–1024, 1235–1265, 1327–1354)
17cb66bd1eab01b16361c766a3af4a3a4a505db7 MAIN/WEAPON.H (196–200)
abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (465–505, 856–887, 1419–1474, 1918–1919, 1988–1995, 2045–2058)
8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (physics flags)
604b1fbc8448004ef84a8854af2d1d0951a66397 MAIN/PHYSICS.C (641–679, 1163–1170)
745a6a8e598ff47c359384b3a690ea209380f383 MAIN/VCLIP.C (79–116)
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (264–267)
ba125fb5902caacca95887dc24c567beffddd0b4 MAIN/PAGING.C (198–230, 419)
5a360a4e069d426021efd2bb24d38490fc646410 MAIN/PIGGY.C (bitmap paging)
9776ff78dd36a92e6e13c41cad607da45a70ada0 MAIN/POLYOBJ.C (model draw)
```

38 new matched code-object-relative DOS anchors:
0xe500–0xe573 (both initial bounce IDs, model radius,
signed fixed divide and doubled radius), 0xe577–0xe5e5
(mass, drag, difficulty strength and lifetime copies),
0xe6a2–0xe76a (Viewer/weapon flash guards, signed
sound and make_sound, two sound dispatches), and
0xe84c–0xe8d8 (zero parent speed, difficulty speed,
divisions by four and two, signed thrust IDIV).
One distinct matching executable, not a runtime test.

### Reproduction (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4.
Use the same five C89/UBSan executable commands as in the
preceding sections, with B=out/smart-creation and OLD set to
the merged #169 commit 190db669a242993f5c16a221eed6d8407f0157d3.

```bash
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" "$OLD/modern/core/dms_d1_object.c" -o "$B/baseline.so"
cc $flags -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c modern/core/dms_d1_object.c -o "$B/reader.so"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_smart_creation.py "$B/baseline.so" "$B/reader.so"
# Optional private archive, aggregate outputs only:
python3 modern/tools/verify_d1_smart_creation.py "$B/baseline.so" "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_smart_creation.py "$B/baseline.so" "$B/reader.so" --archive "$A" --static-only
inkscape docs/research/figures/d1-smart-child-creation.svg --export-type=png --export-filename="$B/creation.png" --export-width=1100
```

Independent raw Python arithmetic uses unbounded integers and
signed quotient checks instead of the C unsigned-magnitude
implementation. All seven predecessor summaries and parser
accept/reject decisions agree byte-for-byte with the baseline;
the optional child-only output agrees on unchanged inputs.
The test composes raw bitmap and sound-map consumers and
verifies the creation result at both IDs, five difficulties
and three source types. No private input is committed.

| Check | Synthetic | Reference | Total |
| --- | ---: | ---: | ---: |
| PIG comparisons | 240 | 240 | 480 |
| PIG rejected by both | 1 | 7 | 8 |
| Child row comparisons | 478 | 466 | 944 |
| Creation comparisons | 7,170 | 6,990 | 14,160 |
| Creation rejected | 652 | 702 | 1,354 |
| Independent paging comparisons | 239 | 233 | 472 |
| Oracle disagreements | 0 | 0 | 0 |

One unique matching reference PIG, two declared Vclip-mode
rows; reference mutations are hypothetical, not saved active
Smart snapshots. Archive and test copies unchanged. All five
C89/UBSan executables passed: 1402 PIG, 533 resources,
332 structure, 44 object and 26 lifetime checks. 29 integrated
groups, including 43 new Smart creation cases. CI separate.

### Next

Investigate the selected child's and source's impact damage
and force computations, including fixed-point subtraction,
distance/radius division, scaling, mass and geometry;
then ordered target slot identity, saved powerup draw shape
and newly spawned robot payloads.

## Radial explosion damage and instantaneous impulse

![Linear radial falloff and inverse mass response](../research/figures/d1-explosion-damage-force.svg)

### Source dispatch and visibility

FIREBALL.C's damaging fireball constructor first attempts an
allocation. No allocation means no radial target loop, although
the outer Smart producer can still attempt children. With
maxdamage > 0 the target loop visits occupied physical slots in
order up to Highest_object_index. Eligible types are player,
control center and robot; when the parent is a robot, robots
of the same **robot ID** are excluded. This is not a distance-
sorted list and does not include other weapons. The loop does
not filter negative shields or pending-removal flags before
distance, visibility and impulse. A damaged robot already
exploding can receive the impulse even if its damage routine
returns without applying damage.

Weapon explosions pass strength[difficulty] independently as
maximum damage and maximum impulse, with the signed damage
radius. This is not the collision multiplier applied to a
direct weapon hit. Two other producers are distinct: player
death uses damage 50, radius 40, impulse 150 in fixed-point
units; some wall fireballs use damage 4, radius 20, impulse 50
and parent −1. Those producers are documented here, not newly
validated by the weapon-source envelope.

The visibility helper calls find_vector_intersection with
the two actual centers, start segment and small query radius
0x10 (raw 16.16). FQ_TRANSWALL permits a side classified as
transparent without the per-pixel transparency test that
FQ_TRANSPOINT would request; flyable doorways also pass.
HIT_WALL rejects, HIT_NONE accepts. No FQ_CHECK_OBJS flag
is added, so other objects are not requested as blockers.
This is not an ordinary Euclidean sphere or universal
shielding by every visible surface.

### Quick distance and fixed-point falloff

Let Q = 65536 and signed raw 16.16 coordinates be x, y, z.
For a displacement r from explosion center e to target p,
sort |p−e| componentwise as a ≥ b ≥ c ≥ 0. The instruction
sequence is (floor for these nonnegative raw operands):

    t = floor(b/4) + floor(c/8)
    d = a + t + floor(t/2)

The real-valued approximation is a + 3b/8 + 3c/16.
This is not sqrt(x²+y²+z²); even at the same Euclidean
distance the result depends on direction. Exact shift order
matters when values are not multiples of eight. The final
assembly-line comment incorrectly says 3b/4; the matched
instructions give 3b/8. The quick normalization uses this
same distance magnitude and returns without dividing for
the zero vector.

For signed raw maximum damage A > 0, impulse B, radius R and
checked nonnegative d, only d < R and passed visibility
reach these operators. Thus R > 0 on that path. The weapon
case has B=A. In real units the idealized law is:

    D = A(1−d/R), J = B(1−d/R).

The exact raw integer law uses signed fixmuldiv (64-bit
signed product, IDIV truncation toward zero), not a
fixmul then a fixdiv:

    D_raw = A_raw − trunc(d_raw × A_raw / R_raw)
    J_raw = B_raw − trunc(d_raw × B_raw / R_raw)

For positive A and B and 0 ≤ d < R, the quotient is
nonnegative and strictly smaller than its maximum;
both subtraction and signed quotient fit 32-bit. At d=R
the target is excluded; at d=0 both scalar maxima apply
but coincident centers yield a zero direction vector.
Nonpositive A skips the target loop altogether. Negative R
cannot admit a nonnegative d, but the quick distance is
still calculated before checking d < R.

Let u be quick-normalized r (raw fixdiv(r_i,d), or zero
for zero displacement). The outward impulse vector is
j = fixmul(u,J). A further, unused impact vector is still
computed in the binary:

    p_hit = fixmul(e−p, fixdiv(target.size, target.size + d))

This intermediate must be safe even for a nonphysics
target and even though the result is not used afterwards.
For positive size and 0 ≤ d < R, the sufficient bound is
size ≤ INT32_MAX − (R−1).

### Instantaneous velocity and target-specific consumers

PHYSICS.C phys_apply_force returns immediately for
movement_type != MT_PHYSICS. Otherwise it adds:

    k = fixdiv(Q, m_raw) = trunc(Q²/m_raw)
    v'_i = v_i + fixmul(j_i,k)

The mathematical interpretation is Δv = j/m, without
FrameTime or a further time integration. Here "force" is
effectively an impulse in engine units, not an SI force.
fixmul uses signed IMUL then SHRD by 16, so a negative
fraction is rounded down, unlike signed IDIV.

Robot receives the outward translational impulse and an
opposite rotation vector, with saved movement type
gating physical effects. The robot rotation expression
uses signed integer intermediates, componentwise:

    j_rot,i = trunc((-2 × j_i × (7 − difficulty))/8)

The intermediate before division can overflow although
the final mathematical result would fit. The factor is
−(7−difficulty)/4, from −1.75 on difficulty 0 to −0.75
on difficulty 4. Shields are reduced only if nonnegative;
the damage routine also skips already-exploding robots.
Reactor receives damage only (no force/rotation dispatch)
and the damage routine requires a current player parent.
Player always receives the full translational impulse if
physics is active, plus a reduced rotation vector; the
player damage function has death, invulnerability, endlevel
and local-player guards. The authoritative player shields
are in the player table, then mirrored into the object.

An important static finding: the source's unbraced inner
if applies to x only; y and z are independently halved
within the parent-present block. All three are then halved
again. The Registered DOS instructions match exactly:

| Parent for player rotation | x | y | z |
| --- | ---: | ---: | ---: |
| Signed parent < 0 | 1/2 | 1/2 | 1/2 |
| Parent is ConsoleObject | 1/2 | 1/4 | 1/4 |
| Other nonnegative parent | 1/4 | 1/4 | 1/4 |

Each halving truncates toward zero. This is a source and
binary-confirmed axis asymmetry, potentially unintended;
not a demonstrated gameplay bug. It does not halve the
translational impulse.

The rotation helper uses the Euclidean magnitude of the
rotation vector (unlike radial quick distance). Let
g = trunc(|j_rot|_2/8) in raw units. If g < Q/256 or
g < floor(m_raw/16384), rate = 4Q; otherwise
rate = fixdiv(m_raw,g), clamped to at least Q/4 for a
robot (also sets SKIP_AI_COUNT=2) or Q/2 otherwise.
The helper steers pitch/heading toward the vector, wraps
the angle deltas across half a turn, divides by rate,
boosts small deltas by four and damps a small reversal by
four; bank velocity is set to zero. CT_MORPH doubles rate.
This is a turn-toward-vector heuristic, not classical
r × F torque or moment-of-inertia integration. Full
angle/rotation-state and morph-rate arithmetic are not
proved by this step.

Also note the parent-type robot filter dereferences
Objects[parent] before the distance test, without a
parent-range guard in that dispatch in the matched binary.
The wall source passes −1 in the public source. That is
a separate potential invalid-index path to investigate
with the wall producer; no original game fault has been
demonstrated here.

### Conservative snapshot envelope and diagnostics

New optional DmsD1ExplosionForceMetadata retains the five
signed strength words and damage radius of all 30 physical
weapon rows (720 bytes). The previous death-payload reader
already reads these bytes, including rows outside the
declared count, so the full resource path adds **zero**
logical PIG bytes, zero seeks and no second pass. Earlier
eight summaries and old entry points preserve their
outputs. The new reader also works with only this optional
summary. The raw output and temporary parse copy are
720 bytes each.

The existing saved-object streaming pass accumulates
a signed-order position bounding box for all occupied
slots, including pending-removal target records. For every
player/robot/control center, the minimum admissible radius
is bounded by 0x80000000−size (positive size required).
For physics players/robots, raw mass must be positive
and at least 3, since floor(2^32/m_raw) otherwise overflows
signed 32-bit. Each velocity component has headroom
H_i = min(INT32_MAX−v_i, v_i−INT32_MIN).
A normalized component is at most Q in magnitude when
quick distance is representable; hence |j_i|≤A_raw.
Allowing both signs of the impulse, the bound is

    ceil(A_raw × k / Q) ≤ H_i
    equivalently A_raw ≤ floor(H_i × Q / k).

Find k by dividing UINT32_MAX by mass and adding one
when the remainder is mass−1; the second formula uses
bounded 16-step unsigned long division with saturation,
not a host-dependent 64-bit type. Only the minimum
admissible strength over these components is retained.
For any robot candidate the intermediate rotation factor
requires A_raw ≤ floor(INT32_MAX/(2(7−difficulty))).

A bounding box may mix extrema from different objects:
sort its three spans and check quick distance using
bounded unsigned arithmetic. This bounds distances for
**all currently stored positions** (not future ones).
If any occupied robot/player/reactor exists, a selected
nonzero-radius, positive-strength row must pass that
distance bound. For negative radius the safe nonnegative
distance is outside; for positive radius also check size,
rotation intermediate, mass and velocity. A row with
zero radius or nonpositive strength does not trigger
this envelope.

Potential rows: previous generic life-death candidates,
actual saved weapons with nonzero radius even for immortal
life (possible collision), fixed selected Smart child rows
19/29, and finite powerup candidates from the existing
scheduled-content and replacement policy. The four
finite IDs are 1, 2, 10, 11. No new drop or target pass:
a 30-bit producer mask and the compact extrema are
accumulated once; compute the bad-row mask after the pass
and reuse it in the existing selected-target revisit.
Global diagnostics use offset zero (distance, size,
rotation, mass or velocity); future finite powerup
candidate failures use "explosion spawn powerup force"
at the source target record end. Structural-only mode
unchanged; no new write authorization.

This policy deliberately allows false negatives of
authorization (safe actual scenes may be rejected):
the extrema and headroom admit any possible direction,
target identity/visibility and individual distances are
not simulated, and different positions can yield a
looser box than an actual pair. The snapshot says nothing
about future spawned object positions/masses, simultaneous
or repeated impulses, collision-specific point offsets,
full fixed-point FVI/geometry, parent identity/slot
reuse, player shield-table arithmetic, rotation-rate
overflow for morphs, or robot AI angle state. Wall and
player death sources remain out of the new authorization
predicate. The source-derived formulas are broader
than the new safety envelope.

### Public sources and binary evidence

Public source tree f6fb1c30a06725b403dfa7db4b251ecea1c3efc1
([videogamepreservation/descent](https://github.com/videogamepreservation/descent)):

```text
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (147–259, 274–314, 1262–1272)
4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (458–483)
b80747581e13ce2c2af220b410a66d2cd896d925 MAIN/FVI.C (1154–1173)
a1f69c859ffda308c8f0b5a688f857d7c70c600c MAIN/COLLIDE.C (1089–1124, 1233–1273, 1548–1595, 1597–1602)
604b1fbc8448004ef84a8854af2d1d0951a66397 MAIN/PHYSICS.C (1163–1265)
7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4 VECMAT/VECMAT.ASM (424–516, 631–657)
3cca4c8960b76939d38432c3f37b9b36dadb03eb FIX/FIX.H (107–123)
8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (242–249, 280)
17cb66bd1eab01b16361c766a3af4a3a4a505db7 MAIN/WEAPON.H (weapon_info)
```

74 new code-object-relative DOS anchors checked in one
matching executable: 0x16bca–0x16c79 (positive damage,
target filter, strict distance and visibility); 0x16c89–
0x16ced (both signed multiplication/divisions, normalization,
size-plus-distance IDIV); 0x16d1a–0x16d86 (robot rotation
intermediates), 0x16e34–0x16ebc (player axis-asymmetric
halvings and full translational force); 0x67119–0x6715b
(quick distance sorting and shifts); 0x117a0–0x117bd
(movement guard and mass reciprocal velocity add);
0x119b0–0x11a39 (rotation norm, divisors and rate bounds).
No private executable bytes or fingerprints committed.

### Reproduction (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4.
Use the same five C89/UBSan executable commands as above with
B=out/explosion-force. OLD is the immutable merged #171
commit ec920ef6b04f48592fc0f2f747c8788a204f1080.

```bash
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" "$OLD/modern/core/dms_d1_object.c" -o "$B/baseline.so"
cc $flags -shared -fPIC modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c modern/core/dms_d1_object.c -o "$B/reader.so"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_explosion_force.py "$B/baseline.so" "$B/reader.so"
# Optional private data; aggregate output only:
python3 modern/tools/verify_d1_explosion_force.py "$B/baseline.so" "$B/reader.so" --archive "$A"
python3 modern/tools/verify_d1_explosion_force.py "$B/baseline.so" "$B/reader.so" --archive "$A" --static-only
inkscape docs/research/figures/d1-explosion-damage-force.svg --export-type=png --export-filename="$B/force.png" --export-width=1120
```

The inverse graph is illustrative J=1 with a uniform mass
axis [0.5,4]; the SVG polyline points are obtained from
`' '.join(f'{626+(m/8-0.5)*428/3.5:.2f},{404-102/(m/8):.2f}' for m in range(4,33))`.
The normalized linear graph uses ideal real arithmetic,
not a saved reference asset or a recorded trajectory.

| Check | Synthetic | Reference | Total |
| --- | ---: | ---: | ---: |
| PIG comparisons | 187 | 187 | 374 |
| PIG rejected by both | 1 | 1 | 2 |
| Physical force row comparisons | 5,580 | 5,580 | 11,160 |
| Source-selector comparisons (mutations) | 1,860 | 1,860 | 3,720 |
| Quick distance arithmetic comparisons | 3,197 | – | 3,197 |
| Force envelope comparisons | 39,200 | – | 39,200 |
| Snapshot row comparisons | – | 450 | 450 |
| Saved source comparisons | – | 1,769 | 1,769 |
| Oracle disagreements | 0 | 0 | 0 |

10,830 synthetic envelope rejections. All eight prior
summary outputs byte-identical to baseline; matching parser
accept/reject. One distinct compatible reference PIG,
eight of 30 physical rows have nonzero radius and positive
strength at some difficulty. 15 distinct compatible-layout
save tables (not necessarily fully valid save/level pairs);
zero potential selected force rows, so no positive active
reference explosion snapshot. Synthetic cases cover the
positive and negative branches. Archive and input copies
unchanged. 1402 PIG, 548 resource, 332 structure, 44 object,
26 lifetime C89/UBSan checks; 30 integrated groups including
23 new force cases. Extreme distance cases intentionally
use the resource-only entry because the point calculation
can reject earlier. Previous synthetic Smart creation,
Smart-parent and life-death oracle matrices were rerun.
CI separate; no Originalspiel runtime, no forward simulation.

### Next

Resolve the distinct player-death/wall producers and the
unguarded signed parent lookup; then exact geometric
visibility and candidate target/slot history, full rotational
arithmetic, saved powerup draw shape and newly spawned robots.

## Player death and exploding-wall producers (PR #173)

[PR #173](https://github.com/ixylon88/DescentMaster-Revival/pull/173),
Refs #54. The source selects two very different nonweapon producers.
They share the same radial effect routine with the weapon sources from
PR #172, but neither has a weapon-info row representing the whole
sequence. Do not infer the presence of a pending producer from the
existence of a saved fireball.

| Producer | Damage A | Radius R | Impulse B | Vclip | Parent |
| --- | ---: | ---: | ---: | --- | --- |
| Player death, radial | 50 | 40 | 150 | player stage 0 or default 2 | player slot |
| Player death, ordinary | 0 | 0 | 0 | same stage 0 | -1 (unused) |
| Wall, e mod 4 = 0 | 4 | 20 | 50 | 2 | -1 |
| Wall, other attempts | 0 | 0 | 0 | 2 | -1 (unused) |

Units are decoded 16.16 values. The earlier D=A(1-d/R) and
J=B(1-d/R) formulas apply for d<R, visibility and successful
allocation; the player-death and wall sources differ from weapons
in that B is not equal to A. The radial player source uses the
original ship size and links logical sound 11 only after allocation.
The ordinary source uses its scaled explosion size, copies physics
if active, and can perform the dying/debris/dead model path. Both
select stage 0 before the local object becomes a ghost. This is not
two radial damage events. The player damage function returns while
Player_is_dead is set; the radial translation and rotation calls
precede that damage-function guard.

### Local death clock and camera

Let Q=65536, T be the elapsed raw GameTime - Player_time_of_death,
and S be the raw object size. On entry from the pending-dead object
scan, the original sets Player_is_dead, clears thrust and rotational
thrust, saves control/render/flags and viewer, tries to allocate a
camera, selects letterbox, clears OF_SHOULD_BE_DEAD, sets CT_NONE
and sets object shields to 1000*Q (not the player-table shields).
Camera allocation is retried if the saved viewer is still in use.

For ordinary small nonnegative elapsed times the assigned values
are:

    f = max(0, 2*Q - T)
    rotvel = (trunc(f/4), trunc(f/2), trunc(f/3))
    camera_goal = S + min(8*T, 20*Q)

They are per-frame setpoints, not integrated angles or a measured
trajectory. The camera moves outward only when its Quick-Distance
is below the goal; the first ray uses the requested separation,
up to five further attempts use randomized directions and a
1.5-times longer test ray (zero radius, FVI flags 0). A clear
test moves the camera to the nearer point. The orientation is
rebuilt towards the player. The target therefore does not guarantee
the actual distance; it saturates at 2.5 s while the rotation
commands reach zero at 2 s.

For T <= 2*Q, rand() < 4*FrameTime can produce an attached small
fireball (clip 2, potentially sound 31). The first update with
T > 2*Q and Player_exploded false drops eggs (normal non-arcade),
sets Player_exploded, calls explode_badass_player then
explode_object(player,0), clears pending death, makes the ship
invisible and changes its type to OBJ_GHOST. The normal single-
player sequence waits for Death_sequence_aborted, not the 5-s
arcade timeout. Input handling first flushes inputs after the
explosion, then subsequent input can end the sequence.
DoPlayerDead ends the sequence, restores saved control/render
and viewer, releases the camera, and decrements lives in the
non-network branch; remaining actions depend on reactor/level
and remaining lives. No reproduction of the game or RNG stream
is attempted.

### Exploding walls

WALL.C marks **both** reciprocal wall sides WALL_BLASTED before
the time-dependent fireballs. If WCF_EXPLODES is set, the wall
slot receives a separate clock and sound 31. Ten slots exist,
initialized to segnum -1, taken until exhausted. During each
update, T advances by FrameTime and caps at Q (one second).
The final texture is selected strictly when T > 3*Q/4, before
this update's fireball creation; the slot frees at T >= Q.

For 0 <= T <= Q the exact integer count is

    q2 = floor(T*T/Q)
    N(T) = floor(32*q2/Q) = floor(32*T*T/(Q*Q))
    new attempts = N(new_T) - N(old_T)

The equality holds because 32 divides Q. Every index e from 0
through 31 is attempted exactly once for a complete noninterrupted
clock, independent of frame partition; allocation failures mean
fewer actual objects. First fireball is attempted when the count
first reaches 1, not at T=0. e divisible by 4 selects the radial
effect (8 attempts), other e select the visual effect (24).
Frame-dependent batching and object availability can change
actual outcomes.

Three side corners determine a nominal position; the public
source explicitly assumes a non-triangulated side. Define the
decoded random fractions a,b from 2*rand()/Q and side normal n:

    P = V1 + a*(V0 - V1) + b*(V2 - V1) + h(e)*n
    size(e) = 0x48000 + trunc(2*0x48000*e/32)  [raw]
    h(e) = trunc(size(e)*(32-e)/32)           [raw]

In decoded real units the size is 4.5*(1+e/16); the normal
offset is 4.5*(1+e/16)*(1-e/32), a concave quadratic.
Despite the source comment suggesting progressively closer
fireballs, the product initially increases from 4.5 to 5.0625
at e=8 and then decreases. This is a position-offset component,
not the perpendicular distance to a triangulated surface or a
recorded animation. The code uses stored normal[0] in the
matching DOS executable. Actual coordinates also depend on
the sampled side vectors and fixed-point scales.

### Parent -1: confirmed static bounds defect, runtime impact unknown

For a radial wall explosion the producer passes parent=-1 and
objp=NULL. The common producer allocates the fireball before the
damage loop. In that loop the robot target type test indexes
Objects[parent] before distance or visibility. The 264-byte
stride computed as (parent*33)*8 is used unconditionally on
the robot branch. Thus the wall's signed sentinel causes an
out-of-bounds object-type read one record before Objects[0],
and potentially an ID read. The player-target branch itself
guards parent > -1. This is a source-level bounds defect with
matching DOS instruction evidence, not proof of a crash, wrong
robot damage or any observed game symptom. It only occurs if
allocation succeeds and a robot slot is considered. Do not
translate the intentional wall sentinel to a forged saved
weapon parent or reject every saved level containing a
blastable wall. The earlier weapon parent and Smart-chain
checks stand unchanged. Further damage-attribution consumers
and exact visibility require their own research.

### Serialization boundary and conservative validator increment

STATE.C writes object/wall/active-door tables, side textures
and the other documented v7 sections. It does not serialize
Player_is_dead, Player_time_of_death, Player_exploded,
saved viewer/control state, or expl_wall_list (segment/side/
clock). Normal save-menu shortcut handling in GAME.C breaks
out of key processing while Player_is_dead before Alt+F2 can
reach state_save_all. The ordinary single-player level startup
resets Player_is_dead. The writer function itself does not
impose a death condition; other callers, debug/multiplayer and
modified executables are outside the normal shortcut proof.

The new resource-aware policy rejects a local object slot of
type OBJ_GHOST with diagnostic "local player death state".
The structural preview continues to accept it as a recognized
object type. Non-local ghosts are not rejected by this policy,
nor is OF_SHOULD_BE_DEAD alone: pending death can occur before
the unsaved sequence starts. A CT_NONE value alone is not used
as proof. This is a conservative unsupported-state refusal,
not proof that every accepted local-player record is valid,
and not an identity/edition or write-authorization change.
No PIG bytes, seeks, heap or table additions.

A wall state may include WALL_BLASTED and unfinished texture
frames during the unsaved wall clock. The fireballs already
created are saved objects; the future producer clock is not
recoverable from the saved wall/door tables alone. The source
initializes the list in init_game; do not assume an in-process
restore necessarily clears all prior process-local state.
No new inference of clock from the texture, no requirement of
final texture merely because the wall is blasted. Current
saved clips remain subject to existing validation. Direct
future player/wall resource payloads (including sound 31)
and full repeated-force envelopes remain separate from this
snapshot check.

### Public source and reproducible static evidence

Public repository videogamepreservation/descent, master, blob
IDs and source ranges:

    abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (765–795, 1559–1859)
    8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (150–318, 902–1016, 1141–1283)
    a8b96b8c0dab275761f8e181b8dd225f85a4e19d MAIN/GAME.C (562–579, 2959–2979, 3263–3283, 3568–3577, 3984–4014)
    5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f MAIN/GAMESEQ.C (571, 614, 1305–1343)
    49acde87f394f336ab9167b3970d701ad7494204 MAIN/STATE.C (567–590, 657–767, 874–899, 921–1014)
    1112ebf08c652a60a7de5b42269fd1e0400de4f9 MAIN/WALL.C (330–356)
    a2520988bda01a011d64565356276f25c4c0969e MAIN/WALL.H (WCF_EXPLODES, WALL_BLASTED)
    a1f69c859ffda308c8f0b5a688f857d7c70c600c MAIN/COLLIDE.C (1548–1594)
    f981f765a81a357c6ed611e7350fc3bd54f39df7 MAIN/SOUNDS.H (175,185)
    df1a468729f6179f07e87dc8578d070899e183e0 MAIN/VCLIP.H (141)
    8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (type, flag, controller definitions)

88 static instruction checks in one matching DOS executable:
0xd48c–0xd60f (clock, camera, shifts/IDIV and strict trigger);
0xd663–0xd6e1 (two explosions and ghost state);
0x17004–0x170a0 (player constants and parent-index division);
0x18270–0x183b8 (wall clock, final frame, fixed square and
integer count); 0x18410–0x184e6 (size, normal offset, e & 3,
wall constants and signed parent); 0x16bee–0x16c56 (parent
stride and unguarded robot filter). Static checks establish
instruction structure, not a runtime trace.

### Reproduction (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4.
Build the structure test with the existing C89/UBSan command
above, B=out/player-wall. Run the structure executable
and full integrated synthetic suite. The new script reuses
the existing archive reader, exact candidate layout probe and
registered instruction profile checker:

```bash
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_player_wall_explosion.py --figure docs/research/figures/d1-player-wall-explosion-timelines.svg
# Optional supplied private archive; aggregate results only:
python3 modern/tools/verify_d1_player_wall_explosion.py --archive "$A"
inkscape docs/research/figures/d1-player-wall-explosion-timelines.svg --export-type=png --export-filename="$B/timelines.png" --export-width=1120
```

The optional --inspect mode is local disassembly discovery only;
do not publish its raw output. The normal invocation verifies
anchors and emits anonymous aggregate counts only.

Results: 65,537 raw wall-clock values, 32 count crossings,
1,000 seeded frame partitions, 32 size/offset pairs and eight
death boundaries, all passed. 332 C89/UBSan structure checks,
31 integrated groups including five new local-death cases
(two also verify the less strict preview); no changed input bytes.
15 distinct exact candidate v7 save layouts, local slot of
type player in all 15, none ghost/CT_NONE/pending/exploding.
1,008 saved wall-side records, two marked blasted. No inference
of whether a wall clock was active in those samples; not a
fully validated asset/level pairing. Archive unchanged.
No in-game execution or new write authorization; CI separate.

Next: exact visibility and signed parent consumers, then
new robot and powerup payloads/slot history and future
player/wall resource validation.

## Exact visibility prerequisites: FVI masks and wall traversal (PR #174)

This extends the previous registered geometry/center model, not
the save write gate. The radial filter first compares the quick
distance with the damage radius (strictly less), then invokes
object-to-object visibility. The visibility source is the newly
created OBJ_FIREBALL, not the weapon or signed damage parent.

### Query and the effective radius

The wrapper supplies the centers A and B, A's declared segment,
the source object index, no ignore list, and radius 0x10 (16 raw
units = 1/4096 world units). FIREBALL.C requests FQ_TRANSWALL
(2), without FQ_CHECK_OBJS (1) or FQ_TRANSPOINT (4). The wall
collision policy in fvi_sub changes the radius to zero when
the source/wall CollisionResult is RESULT_NOTHING. COLLIDE.C
initializes all pairs to NOTHING and does not enable
OBJ_FIREBALL/OBJ_WALL; the normal radial explosion therefore
uses effective radius zero. Other users of the same wrapper
need not have this collision policy.

Only HIT_NONE (0) is accepted by object_to_object_visibility.
HIT_WALL (1), HIT_OBJECT (2) and HIT_BAD_P0 (3) are false.
The initial source center is checked at radius zero against
its declared segment. The destination segment is not a query
input, and the wrapper does not require a resolved hit segment.
Unrelated intervening objects do not block this query.

### Three different masks

For inward unit normal n, plane anchor q, raw point p and
nonnegative raw radius r, let Q=65536 and define

    d = floor(sum(n_i * (p_i-q_i))/Q)
    C_i = [d_i < -250]
    F_i = [d_i - r < -250] = [d_i < r - 250]

The dot operation shifts the accumulated products once. This
is the supported signed arithmetic domain of the existing
normal model; the new implementation also rejects signed
32-bit underflow in d-r. Do not replace refusal with wraparound
or claim it reproduces an overflowing engine result.

Quads use the smallest global vertex as anchor; the split
triangles use the smaller global diagonal vertex. A quad
occupies only even face bit 2s, s=0..5. A split side uses
bits 2s and 2s+1 independently. The side/center masks use
one bit per side. The existing fold comparison f (smaller
opposite vertex against the other triangle's normal) determines
the aggregation, independently of r:

    A_f(a,b) = a OR b   if f > 250
             = a AND b  otherwise
    face = sum(F_i * 2^(2s+i))
    side = sum(A_f(F_0,F_1) * 2^s)
    center = sum(A_f(C_0,C_1) * 2^s)

For a quad replace A_f by its single operand. At r=0
side equals center, but neither is the face mask: for an AND
fold, one outside triangle need not mark the side outside.
At nominal r=16, d=-250 through -235 sets the face bit but
not the center predicate. d=-234 is not outside; d=-251
sets both. For the radial fireball the nominal difference
band disappears, not the individual face bits.

FVI examines the endpoint's individual face bits and uses
the center mask for potential endpoint containment. Collapsing
the face bits into a side mask before intersection can lose
candidate triangles, including at effective r=0.
The existing C89 center functions delegate to the new
dms_d1_side_masks/dms_d1_point_masks at r=0. They retain their
success and output contracts; the resource and streaming
readers are unchanged. The new API exposes the three masks
without declaring the segment valid or the destination visible.

### Line-plane intersection and projected polygon

Let A,B be the original raw endpoints, q a plane anchor,
n its inward normal and D=B-A, w=A-q. The source forms

    N = dot(n,w) - r
    K = -dot(n,D)
    k = trunc(Q*N/K)
    P_i = A_i + trunc(D_i*N/K)

K=0 is rejected. The source checks the signs and upper bound
of the fraction and intermediate overflow; it does not impose
a generic k>=0 test. k is used for overflow checks. The
position uses vm_vec_scale2 with the original numerator and
denominator, not fixmul(D_i,k); a rounded k would lose
precision. The plane-normal displacement is then removed
from the intersection for nonzero r. The radial case r=0
uses P directly.

For the point-in-face predicate the code discards the axis
of the largest absolute normal component (tie priority
z, y, x). For a positive dominant component, projected axes
(i,j) for x,y,z are respectively (z,y),(x,z),(y,x);
a negative dominant component swaps the axes. Given each
projected directed edge e=V_next-V and u=P-V:

    E = floor(u_i*e_j/Q) - floor(u_j*e_i/Q)

E<0 sets that edge bit. Two independently shifted products
matter; do not substitute a real-valued determinant with
only one final shift. E=0 is accepted. The finite-radius
branch tests the first outside edge and closest point, with
special handling for endpoint/edge intersections; the
special starting-face branch includes a strict 3r/4 distance
test. Those branches, the exact overflow predicates and
recursive traversal are source research, not a new C89
ray-cast implementation.

### Wall semantics and traversal

The portal test is conditional on a geometrically intersected
face. WALL_IS_DOORWAY and wall_is_doorway classify it:

| Case (in source precedence) | WID | Radial visibility can cross |
| --- | ---: | --- |
| Child -1 (boundary), -2 (external) | 2, 8 | No |
| Real child and no wall; WALL_OPEN | 5 | Yes |
| WALL_ILLUSION off | 5 | Yes |
| Active illusion | 3 or 7 | Yes |
| Blastable, already blasted | 7 | Yes |
| Blastable, not blasted | 6 or 2 | If transparent |
| Other wall with WALL_DOOR_OPENED | 7 | Yes |
| Door opening | 6 | Yes |
| Other wall | 6 or 2 | If transparent |

The actual predicate is (WID & 1) or (WID == 6 and
FQ_TRANSWALL); the FQ_TRANSPOINT pixel-sampling branch is
not used here. Texture transparency is not an individual
pixel check: when tmap_num2 & 0x3fff is zero the primary
texture's resolved bitmap BM_FLAG_TRANSPARENT is tested.
Otherwise the secondary texture's resolved bitmap
BM_FLAG_SUPER_TRANSPARENT is tested instead. The primary
flag is then irrelevant; upper orientation bits are masked
off. The live flags and cache/effect state must not be
inferred solely from a nominal bitmap resource index.

Traversal skips the entry segment and visits intersected
passable portals recursively with the original endpoints.
It compares actual Euclidean distance among wall hits.
It is neither unrestricted graph reachability nor simply
checking all six side masks once. A 100-entry visited table
caps exploration: the newly discovered index is stored
before the >=100 check. The initial hit type can survive
a radius-zero fallback when hit_seg remains -1; the retry
does not reset the global visited list or replace hit_type.
Consequently HIT_NONE alone is not proof of a valid target
segment or exhaustive geometric traversal. A possible
out-of-bounds visited-table write after an earlier cap is
a conditional static question, not an established gameplay
bug; no new save refusal is based on it.

Illustration: [FVI masks and wall crossing](../research/figures/d1-fvi-visibility-masks.svg).
It is schematic, not a captured game frame or full traversal.

### Sources and static evidence

Public videogamepreservation/descent, master, blob IDs and
source ranges:

    8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (150–198)
    4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (458–483)
    a1f69c859ffda308c8f0b5a688f857d7c70c600c MAIN/COLLIDE.C (1970–2032)
    8d58e7ec4decb4ea60e936fcca00799379361b96 MAIN/GAMESEG.C (427–621)
    b80747581e13ce2c2af220b410a66d2cd896d925 MAIN/FVI.C (261–656, 881–1001, 1094–1305)
    9072a48d9807be59597367b6133def832e4e8498 MAIN/FVI.H (query flags, hit codes)
    1112ebf08c652a60a7de5b42269fd1e0400de4f9 MAIN/WALL.C (175–259)
    a2520988bda01a011d64565356276f25c4c0969e MAIN/WALL.H (doorway flags, macro 211)
    7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4 VECMAT/VECMAT.ASM (vm_vec_scale2)

New static instruction checks in the matching registered
DOS profile: 0xe9d0–0xea5a wrapper (0x10, 264-byte object
index calculation, HIT_NONE); 0x26578–0x26830 masks (250,
-250, subtraction and fold); 0x2ebbc–0x2ee44 outer FVI
(start guard, first hit result, fallback with zero radius);
0x2ee44–0x2f750 recursive FVI (collision-policy zero radius,
face masks, wall bits 1, 2, 4 and WID=6, visited cap 100).
The collision-table initialization, plane and edge algorithms
are established here from source, not additionally anchored
in their individual DOS routines. Static evidence is not a
runtime trace.

### Reproduction (2026-12-15)

GCC 14.2.0, Python 3.12.16, GNU objdump 2.44, Inkscape 1.4.
Reuse the structure build command above with B=out/visibility:

```bash
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
mkdir -p "$B"
cc $flags modern/core/{dms_d1_normal,dms_d1_side,dms_d1_point}.c modern/tests/test_d1_point.c -o "$B/point"
"$B/point"
cc $flags -shared -fPIC modern/core/{dms_d1_normal,dms_d1_side,dms_d1_point}.c -o "$B/model.so"
python3 modern/tools/verify_d1_visibility_masks.py "$B/model.so"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
# Optional supplied private archive; publish aggregate results only:
python3 modern/tools/verify_d1_visibility_masks.py "$B/model.so" --archive "$A"
inkscape docs/research/figures/d1-fvi-visibility-masks.svg --export-type=png --export-filename="$B/visibility.png"
```

The synthetic oracle uses Python integer arithmetic and existing
independent plane reconstruction. The reference probe deduplicates
level candidates by content locally, parses compatible geometry
without publishing names, bytes, IDs or hashes, and queries four
deterministic points per segment with r=0 and r=16. Unsupported
level/container candidates are counted rather than claimed valid.
No exact asset/level pairing nor actual line-of-sight verdict is
tested against the game. Optional --inspect emits local raw
disassembly; do not publish it.

| Mask comparison | Count |
| --- | ---: |
| Synthetic side queries | 60,612 |
| Synthetic side/center difference (all radii; r=16 subset) | 11,827 (64) |
| Synthetic face set without aggregate side bit | 1,882 |
| Synthetic refused arithmetic (both models agree) | 4,749 |
| Supported distinct private level candidates | 177 |
| Segments in supported candidates | 81,453 |
| Reference segment queries | 651,624 |
| Reference side/center difference (all at r=16) | 35 |
| Reference at least one face set without corresponding side bit | 9,246 |
| Legacy center API comparisons at r=0 | 325,812 |
| Unsupported distinct level candidates / unreadable container candidates | 6 / 6 |
| New static instruction anchors / matching executable profiles | 47 / 1 |

Zero mismatches in 712,236 synthetic/reference mask queries;
44 point unit checks (13 new), 332 structure checks and 31
integrated groups passed under the C89/UBSan builds. Archive
unchanged. SVG rendered and inspected. CI separate;
no gameplay trace, new reads, new save rejection or
write authorization.

Next: exact plane, projected-edge and portal traversal
arithmetic as a separately tested diagnostic (including
radius-zero branches and visited limits), then signed
parent consumers and direct future resource payloads.

## Plane and projected-edge arithmetic diagnostics (PR #175)

Follow-up to #174. The C89 normal module now exposes a checked
line-plane calculation and a projected triangle/quad edge mask.
Both reuse the existing explicitly 32-bit limb arithmetic; no
64-bit C type, floating point, file read, allocation, additional
save refusal, or write-authorization change. These are independent
geometry diagnostics, not a replacement collision engine.

### Rational scaling and guard domain

With raw Q=65536, D=B-A, w=A-q, source-style saturating dot,
N=dot(n,w)-r and K=-dot(n,D), the tested source guards are:

    K == 0
    K > 0 and N > K
    K < 0 and N < K
    floor(abs(N)/32768) >= abs(K)
    abs(D_i * k) >= 2^47 for at least one component

Here k=trunc(Q*N/K) for the last guard. The positive-K
additional source test floor(-N/32768)>=K is subsumed by the
absolute-ratio guard on the supported signed domain after
the first three tests. The product guard follows the original
absolute values, IMUL, SAR EDX,15 and OR DX,DX: for signed
magnitudes below 2^31, those instructions test bit 47 or
above. There is deliberately no k>=0 test. Exact k=1 can
pass; a negative k can also pass. This is a line/plane
diagnostic, not necessarily a forward finite segment hit.

After the guards the coordinate calculation is per component:

    P_i = A_i + trunc(D_i*N/K)

The original executable uses IMUL EBX / IDIV ECX three times
at 0x670a9. It does not apply the rounded k to D. The returned
k is a diagnostic, not an input to coordinate scaling. The
C89 implementation uses magnitude multiplication and unsigned
limb division; signed results truncate toward zero. For
division, the denominator is at most 2^31, so a doubled
partial remainder plus one fits 32 bits. A signed quotient
or final coordinate outside the modeled range is refused.

For A=(0,0,1), B=(200000,0,-2), q=(0,0,0), n=(0,0,Q),
r=0: N=1, K=3, k=21845. The actual x is 66666, not the
rounded-parameter floor result 66665. Reversing the endpoints
gives x=66667 (truncation toward zero applied to a negative
displacement). The ideal x is 66666+2/3. This difference
is a raw coordinate unit (1/65536 world units in this case),
not proof of a gameplay defect. At r=16 the parallel offset
plane is used by this calculation; a later projection and
sphere/edge contact policy remain outside this API.

The API distinguishes POINT, NONE (the modeled engine guard)
and UNSUPPORTED (invalid inputs or unrepresentable arithmetic).
The latter refuses a zero normal, signed difference/negation
or abs(INT32_MIN) hazard, quotient/position overflow, or
radius outside [0,INT32_MAX]. No asserted output is published
on either failure. The existing saturating dot model remains
unchanged. This conservative domain is not an emulation of
wrapped or undefined original C arithmetic. The outputs
must not alias inputs.

### Projected edge arithmetic

Given a caller-selected ordered triangle or quad and normal
n, choose the largest |n|; ties favor z then y then x.
For positive dominant x,y,z the respective axes are
(z,y), (x,z), (y,x), swapped for negative dominant normal.
For each edge e and relative point u, the predicate is

    g = floor(u_i*e_j/Q)-floor(u_j*e_i/Q)
    edge bit = [g<0]

The DOS code at 0x2e376 and 0x2e384 performs two separate
IMUL/SHRD 16 operations, then subtracts and tests sign.
It does not compute one cross product and shift once. For
projected e=(3,2), u=(1,1) in raw units, the ideal difference
is 2-3=-1, while both shifted products are zero, so no edge
bit is set. A vertex or a point on a boundary is accepted
by that edge predicate (zero is not negative). Note this
does not validate polygon winding, area or geometry on its own.

The C89 implementation checks both projected differences,
each fixed product, and the subtraction for representability.
The binary SHRD narrows to 32 bits, whereas an out-of-range
mathematical product is refused by this API rather than
wrapped. This is independent of the saturating dot rule.
No unsupported case is treated as a successful mask.
The integer-axis choice and order are source-defined; the
binary confirms the tie branches and sign-dependent table
lookup, not additional data-table-byte checks.

### Binary/source evidence and reproduction

Public videogamepreservation/descent master blob IDs:

    b80747581e13ce2c2af220b410a66d2cd896d925 MAIN/FVI.C (239–397, 472–514)
    7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4 VECMAT/VECMAT.ASM (382–395, 660–696)

57 new static anchors in one matching executable profile:
0x2e100–0x2e240 (plane guards, fixed quotient and call to
rational scaling); 0x2e240–0x2e3c0 (axis ties, sign swap
and two shifted products); 0x2e504–0x2e624 (anchor selection,
plane call, optional normal projection, sphere-test call);
0x670a9–0x670ce (three pairs of IMUL/IDIV). These are static
instruction checks, not execution traces.

The existing verification script gains --intersections.
It shares the level-candidate parser with the previous mask
research; independent Python arbitrary-precision arithmetic
checks the C diagnostics. Tests use seeded synthetic inputs,
including small raw-coordinate edge tests, all axes and
ties, extreme differences and guard domains. Reference
queries select one side per segment (index modulo six),
iterate its ordered face(s), extend the line from the
segment center through the face centroid, and test plane
radius 0 and 16. At radius zero a successful intersection
and separately one face vertex are edge-tested. This probes
geometry on compatible level candidates, not observed
gameplay rays, nor a fully validated asset pairing.

```bash
B=out/fvi-intersections
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_normal.c modern/tests/test_d1_normal.c -o "$B/normal"
"$B/normal"
cc $flags -shared -fPIC modern/core/{dms_d1_normal,dms_d1_side,dms_d1_point}.c -o "$B/model.so"
python3 modern/tools/verify_d1_visibility_masks.py "$B/model.so"
python3 modern/tools/verify_d1_visibility_masks.py "$B/model.so" --intersections
# Optional private data, anonymous aggregate output only:
python3 modern/tools/verify_d1_visibility_masks.py "$B/model.so" --intersections --archive "$A"
# Reuse prior point/structure build commands; integrated self-test:
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
inkscape docs/research/figures/d1-fvi-intersection-rounding.svg --export-type=png --export-filename="$B/intersections.png"
```

GCC 14.2.0, Python 3.12.16, objdump 2.44, Inkscape 1.4.
Anonymized results (2026-12-15):

| Check | Synthetic | Reference |
| --- | ---: | ---: |
| Plane queries | 20,225 | 192,070 |
| Successful points | 10,770 | 192,065 |
| Source no-intersection guards | 7,516 | 5 |
| Unsupported plane arithmetic/input | 1,939 | 0 |
| Negative fraction (successful) | 6,670 | 1 |
| Rounded-parameter floor comparison differs | 8,686 | 150,319 |
| Projected edge queries | 16,729 | 192,068 |
| Zero edge mask | 1,578 | 191,862 |
| At least one real determinant sign differs | 2,131 | 0 |
| Unsupported edge arithmetic | 1,822 | 205 |

421,092 plane/edge queries, zero disagreements with the
independent arithmetic model, including conservative refusals.
177 compatible distinct level candidates, 81,453 segments;
six unsupported distinct level and six unreadable container
candidates counted separately. A negative fraction is not a
valid forward ray proof. None of these counts estimates a
population-level game-bug frequency. The rounded-parameter
comparison uses a fixed multiply with floor, not a second
actual engine implementation or measured gameplay discrepancy.
Archive unchanged.

36 C89/UBSan normal/plane/edge checks (15 new), 44 point
checks, 332 structure checks and 31 integrated groups passed.
Existing mask regression 60,612 synthetic queries unchanged.
SVG [rational precision and projected edges](../research/figures/d1-fvi-intersection-rounding.svg)
rendered and visually inspected. CI separately reported.
No new original game execution. Full recursive portal traversal,
special starting-face/sphere/edge logic, wall-state and visited
cap behavior still require separate validation.

## Ordered portal traversal audit and the visited-list boundary (PR #176)

Follow-up to #174/#175. This is an independent, bounded audit
of **preclassified** geometric candidates, not the original
FVI engine, not a save-validation gate. It does not resolve
live wall flags or bitmap transparency, simulate object
intersections, or guarantee ray visibility in a saved game.

### Ordering, endpoint and distance

For a query with original endpoints A and B and source
segment S, find_vector_intersection sets the visited list
to [S] and calls fvi_sub with entry_seg=-2. In each frame,
get_seg_masks(B,segment,r) supplies the 12-bit face mask
and six-bit center mask. The center mask equal to zero
initially identifies the frame as a potential endpoint.
Each candidate face is visited in side-major, triangle-minor
order: bit index b=2s+f, s=0..5, f=0..1.
A set bit selects a candidate; there must additionally
be a face contact. A reachable graph edge alone is not a
geometric contact.

Before geometry or wall classification, the source skips
a candidate whose child equals entry_seg. **Refinement of
the earlier WALL_IS_DOORWAY table:** external child -2
normally classifies as WID_EXTERNAL_FLAG (8, not passable).
However the root frame uses -2 as entry_seg, so an external
candidate in that frame is skipped before its WID is
consulted. Subsequent recursion uses the actual parent
segment ID; external -2 then does not match it. The
radius-zero retry also passes -2. Boundary child -1 is
not the root sentinel. This is an ordering fact, not proof
that an outward ray from a real root actually reaches it.

A matching start-face bit chooses the special face routine;
otherwise the normal face routine is called. When a real
passable child has a confirmed contact, the source checks
its ID against the **global** visited list, inserts an unseen
one, and visits it recursively with the **original A and B**.
The entry segment becomes the current segment. The next
face in the parent is not processed until the child returns.
The global visited set is not reset on child return.

For the wall-only radial case, nearest contact selection
compares d=vm_vec_dist(A,P) with best, initialized to
0x7fffffff:

    best_0 = INT32_MAX
    best_(j+1) = d_j if d_j < best_j; otherwise best_j
    selected_(j+1) = j if d_j < best_j; otherwise selected_j

This is the fixed Euclidean distance routine (not the
quick distance used for the radial explosion filter).
The child result is compared with the same original A,
not the portal crossing point and not an accumulated
distance along a graph path. Strict comparison means
equal distances retain the earlier selected wall. A
distance INT32_MAX does not beat the initial sentinel.
The audit receives distances already computed by the
caller; it does not introduce a new square-root model.

In a wall-free completed abstract walk the last encountered
zero center mask supplies an endpoint candidate. In the
source a child HIT_NONE with a resolved nonnegative segment
can update hit_none_seg; unresolved returns do not clear
a previously found candidate. Returning HIT_NONE without
a resolved segment is possible, and the outer function's
fallback and global hit metadata are separate. The audit
reports the last center candidate independently of the
nearest wall; that field is not the engine's resolved
hit_seg and is not a visibility guarantee. A discovered
wall dominates endpoint candidates in a completed walk.
It does not reproduce object hit metadata, FQ_GET_SEGLIST
or the outer hit-segment fallback.

### The 100-entry limit and the conditional index-100 witness

MAX_SEGS_VISITED=100, the global short array starts with
one entry. The original code scans for the child, then
stores at index n and increments n **before** comparing
n>=100. Consequently the 100th newly discovered segment
(index 99) is recorded but not entered. The source goto
quit_looking terminates the current recursive frame, not
all suspended callers. Earlier frames may resume later
faces with the shared count already equal to 100.

The static conditional witness uses an abstract graph
only: a chain of ordered candidate contacts from node 0
through node 99, plus a later sibling edge from node 0 to
previously unseen node 100. When node 98 discovers node 99,
entry 99 is stored and recursion stops at this frame.
After unwinding, root still has an unseen sibling. The
source ordering would next attempt the write at index
100, outside the 0..99 table. The Python test detects that
attempt *before* writing; no out-of-bounds write is actually
performed. The binary confirms the store/increment/compare
ordering and recursive return path. This is evidence of
a conditional unguarded access, not evidence of an
attainable ray in a real level, a fault in any supplied
save, or an observed crash. An actual in-game reproduction
would need separate evidence.

### Safe audit implementation and explicit limits

The new standalone C89 function dms_d1_portal_audit takes
an immutable table of preclassified nodes (at most 900),
not mine/save input streams. Input has a face and center
mask, children in local side order and disjoint subsets of
the face mask for confirmed through-portal contacts,
confirmed wall contacts and unknown contacts. Distance
fields are meaningful only for confirmed walls. An
unmarked candidate means the preclassifier definitively
found no contact. Validation is local to visited input
nodes and refuses overlapping masks, invalid IDs or a
pass to a sentinel, without claiming all unused nodes
are valid. No resource read, heap allocation, new
save rejection or write authorization.

The diagnostic uses a bounded explicit frame stack
(99 frames of three unsigned-short fields) and a
100-element visited array. It follows candidate face
order and strict nearest-distance comparison but avoids
the original local-cap hazard: discovery 100 returns
LIMIT globally, with 99 entered and no 100th frame.
The report can include partial evidence but LIMIT
and UNKNOWN are not definitive results. An unresolved
endpoint without a wall is a separate outcome; invalid
node input clears the report. No recursive C stack growth.
The root external entry-sentinel behavior is modeled.
These API results describe only the supplied classified
contacts; no call to the editor's read/write gate.

For the reference geometry probe, existing point and
intersection/edge models are composed **only as a
hypothetical radius-zero preclassifier** (Python). A
positive contact with zero projected edge mask is eligible,
whereas any unsupported arithmetic or nonzero outside
edge mask is UNKNOWN (not necessarily a miss). If the
start-face bit is set and its projected start point is
outside/unsupported, the special contact is also UNKNOWN.
The actual special routine's fallback to the ordinary face
case when projected start edge mask is zero is represented.
For r=0 a nonnegative special closest-distance value
cannot satisfy the strict 3r/4 threshold; however this
does not supply all arithmetic and ordinary edge-contact
semantics. The ordinary source checks the first outside
edge and accepts an edge contact with distance<=r, while
the endpoint-only case returns IT_NONE. Those exact
normalization/line-line/distance cases remain outside the
preclassifier. Live WID flags, textures and door history
are not read. Each real child is provisionally passable,
and both sentinels provisionally wall contacts. Root -2
is then skipped by traversal ordering. No actual
wall/visibility claim follows.

### Reproduction and evidence

Public source:
    b80747581e13ce2c2af220b410a66d2cd896d925 MAIN/FVI.C (401–463, 568–656, 853–855, 895–944, 1094–1308)
    4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (458–483)
    7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4 VECMAT/VECMAT.ASM (vm_vec_dist)

34 static control-flow anchors in one matching DOS profile,
including some previously verified anchors in a new
context: 0x2ec44 initial -2; 0x2f1f3–0x2f1f8 signed
child/entry comparison and skip; 0x2f224 / 0x2f24c
special/ordinary calls; 0x2f3a3–0x2f3d4 visited check
and store before cap; 0x2f40c recursive call; 0x2f424/
0x2f529 exact distance calls and strict nearest comparisons;
0x2f4d6–0x2f4db nonnegative child endpoint adoption.
Static instruction evidence is not a runtime trace.

```bash
B=out/fvi-portals
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/{dms_d1_normal,dms_d1_side,dms_d1_point}.c modern/tests/test_d1_point.c -o "$B/point"
"$B/point"
cc $flags -shared -fPIC modern/core/{dms_d1_normal,dms_d1_side,dms_d1_point}.c -o "$B/model.so"
python3 modern/tools/verify_d1_visibility_masks.py "$B/model.so" --portals
# Earlier regression modes:
python3 modern/tools/verify_d1_visibility_masks.py "$B/model.so"
python3 modern/tools/verify_d1_visibility_masks.py "$B/model.so" --intersections
# Optional supplied private archive, anonymous aggregates only:
python3 modern/tools/verify_d1_visibility_masks.py "$B/model.so" --portals --archive "$A"
# Reuse the earlier structure build command and integrated suite:
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
inkscape docs/research/figures/d1-fvi-portal-traversal.svg --export-type=png --export-filename="$B/portals.png"
```

GCC 14.2.0, Python 3.12.16, objdump 2.44, Inkscape 1.4.
Independent Python recursive oracle vs C explicit stack:
2,500 seeded abstract graph walks plus six boundary
walks, and one separate conditional index-100 witness.
Reference topology stress marks all real child links
as candidate/open (three distinct roots per level);
this is deliberately non-geometric. Four deterministic
neighboring-center rays per compatible level are
preclassified lazily by the independent geometry model;
unreached C table slots are deliberately invalid to detect
unexpected extra traversal. Counts are diagnostics with
hypothetical open links, not an actual visibility census.

| Outcome | Synthetic | Topology stress | Hypothetical r=0 rays |
| --- | ---: | ---: | ---: |
| Audits | 2,506 | 531 | 708 |
| Endpoint candidate | 4 | 4 | 570 |
| Wall | 1,660 | 0 | 0 |
| Unresolved | 1 | 2 | 0 |
| Limit | 649 | 525 | 0 |
| Unknown | 192 | 0 | 138 |
| Entered segments (including repeats across queries) | 149,167 | 52,249 | 1,359 |
| Skipped entry candidates | 16,401 | 31,596 | 0 |
| Skipped already visited children | 639,036 | 10,795 | 1 |

3,745 audits and report comparisons, zero mismatches.
177 compatible distinct level candidates, 81,453 segments;
six unsupported distinct levels and six unreadable
containers separately counted. The 525 cap hits in
topology stress are not 525 game bugs; geometrically
hypothetical rays did not reach the limit. The 138
unknown ray cases are not classified as clear.
One conditional abstract legacy index-100 attempt,
no unsafe execution. 59 C89/UBSan point checks (15 new),
332 structure checks and 31 integrated groups passed;
60,612 earlier synthetic mask and 36,954 earlier
synthetic plane/edge queries unchanged. Archive unchanged.
[Schematic SVG](../research/figures/d1-fvi-portal-traversal.svg)
rendered and inspected. CI separate. No in-game execution.

Next: keep the audit independent of save acceptance.
The remaining exact edge/special contact and wall-state
questions can be researched separately if needed, but
the next validation priority is signed parent identity
and slot lifecycle, with strict focus on fields relevant
to safe save editing rather than full engine simulation.

## Slot identity, signature reconstruction and index-only explosion targets (PR #177)

Follow-up to #176 and the Smart parent walk (#169). The
previous FVI boundary finding is now also tracked as a
suspected historical implementation defect in the separate
reference project. Its runtime reachability is unverified;
neither original 1.5 nor the separate graphics patch is
changed here.

### Allocation, deletion and restored identity

The registered object array has capacity 350. The packed v7
record is 264 bytes. Its signed 32-bit signature is at
offset 0; type 4, control 10, flags 13. In the weapon union,
signed parent_type is at 158 (2 bytes), parent_num at 160
(2 bytes), and parent_signature at 162 (4 bytes). In the
explosion union those same bytes describe different data:
spawn_time at 158 (4), delete_time at 162 (4), delete_objnum
at 166 (2). No separate target signature follows: the
remaining three shorts are the attachment links (168, 170,
172), not identity fields. Respect the active control union.

OBJECT.C manages the immediately reusable slots with
free_obj_list and num_objects (occupied count, not the
highest occupied index). Successful allocation reads the
free-list entry at n and increments n. Deallocation
decrements n and stores the released slot at the new n:

    alloc: i = F[n]; n' = n+1
    free:  n' = n-1; F[n'] = i

For ordinary sequential single allocation/free operations
this is LIFO; without intervening changes the next allocation
uses the just-released slot. At capacity allocation returns
-1 before the allocation counter or signature is advanced.
obj_create can also fail earlier for debris quota or bad
segment. After successful allocation the record is cleared
and gets the current Object_next_signature, which is then
incremented. obj_delete detaches/unlinks the object, makes
its type OBJ_NONE (255) and signature -1, then returns its
index to the free list. Merely setting OF_SHOULD_BE_DEAD
(bit 2) is not deallocation. The frame deletes pending
nonplayer objects before iterating occupied, non-pending
slots in increasing index order; a pending player instead
enters its special death sequence. The loop uses the
current high-water index, not a frozen copy of it.

On level data load, GAMESAVE.C resets the counter and
assigns fresh signatures to loaded objects. In contrast,
STATE.C reads the saved object prefix and relinks non-NONE
records with their saved signatures. It computes the next
counter as a signed maximum, starting with zero:

    S_next = 1 + max({0} union {s_i : type_i != OBJ_NONE})

A pending occupied record participates; an unused slot
does not. Negative signed values cannot exceed the initial
zero. The diagnostic returns no representable next value
if the maximum is INT32_MAX, rather than doing a signed
overflow. This is a mathematical diagnostic, not a claim
that the historical game handles overflow gracefully.
special_reset_objects rebuilds the free suffix by scanning
the entire 350-slot array in descending index order,
writing unused slots while decrementing the occupied
count. Consequently the first allocation after restore
chooses the lowest free index, not the pre-save LIFO history.
The previous free-stack order is not part of the DGSS
object table. Original identity is not just its array index.

### Different consumers of weapon parent fields

- LASER.C::laser_are_related (143–174) tests parent index
  plus signature for the direct weapon/parent relationship
  (not parent_type). The forward direction has a special
  proximity-bomb condition: creation_time + 2*F1_0 >=
  GameTime keeps that pair related, inclusive; the reverse
  direction returns related on a matching pair without that
  additional test. For two weapons, sibling recognition
  compares stored parent signatures (not parent indices),
  with the proximity-bomb exclusion. This is not one generic
  uniform equality rule for all contacts.
- LASER.C::Laser_create_new (305–319) records the parent's
  type, index and signature and overwrites those values while
  walking weapon parents to the reached slot. As #169
  established, that walk itself does not compare saved
  signatures against the current records; it has different
  safety requirements from collision filtering.
- COLLIDE.C::collide_robot_and_weapon (1302–1341) first
  compares parent signature with the robot signature to
  exclude the original shooter, uses saved parent_type and
  passes parent_num to damage attribution. Score attribution
  separately compares parent signature with ConsoleObject's
  signature. The wall, reactor and player consumers also
  have direct index or type tests (888–916, 1188–1203,
  1638–1646); a global requirement of matching both type and
  signature would not reproduce their behavior.
- Parent type is descriptive and can change while an
  occupied slot retains its signature (e.g. player/ghost
  transition). An actual historical parent can cease to
  exist, so a signature mismatch, free entry, or parent
  outside the saved prefix but within the 350-slot capacity
  is not inherently a malformed save.

An ideal generation handle (index, signature) distinguishes
ordinary reuse. It does not reconstruct history. In normal
monotonic weapon creation, the parent is already present and
its signature precedes the child's own signature. Thus for
a normally produced still-occupied weapon before signed
overflow:

    s_parent < s_weapon <= max(0, occupied signatures) < S_next

its old parent signature cannot be the first new signature
after restore. A deliberately inconsistent synthetic table
with a weapon of signature 41 referencing the now-free slot
1 with historical parent signature 42 (higher than the
weapon's own signature) illustrates only the information
limit: the next allocation could produce (1,42) again.
The underlying stored pair violates that ordinary creation
ordering. It is not an observed gameplay path, a confirmed
second defect, or evidence that a normal stale parent is
such a pair. The diagnostic does not invent a new strict
ordering rule for every original producer/profile or require
uniqueness in malformed fixtures.

### Explosion lifetime and target uncertainty

The normal delayed explosion producer (FIREBALL.C:954–1017)
creates an invisible placeholder with lifeleft=delay,
spawn_time=0, delete_time=-1 and delete_objnum=the hit
object's index. On success the target gets OF_EXPLODING and
CT_NONE; repeated explode_object calls return immediately
when OF_EXPLODING is already set. Ordinary robot targets
are not candidates for the free_object_slots pressure
reclamation (OBJECT.C:1301–1374); that routine prefers
debris and disposable fireballs then weapons, excluding
fireballs with an index-bound destruction target. The
intended target is therefore usually retained until its
next stage, not promptly reclaimed. CT_NONE suppresses
control but does not itself prevent lifetime countdown or
other events, and an already pending slot must be diagnosed
separately. Pending is not always equivalent to physical
deletion, notably for the player.

At the spawn threshold, do_explosion_sequence checks the
signed target index against the current Highest_object_index.
The source's type/segment checks are assertions, not
generation comparisons. It re-reads the current target's
position/type/model/content; after the secondary allocation,
its timer receives half the secondary life and its target
index is copied. If secondary creation fails, the producer
does not keep a nonexistent fireball; it invokes
maybe_delete_object immediately. On reaching delete_time it
resolves the index again, resets the timer and invokes
maybe_delete_object without a second index check in this
branch. Spawn precedes delete if both thresholds are reached
in the same invocation. The existing structural/resource
checks bound scheduled indices and selected model resources;
they cannot prove that the original index still names the
object intended when the timer was created.

The independent new C89 diagnostic works on two 264-byte
records supplied by the caller (no full object table or
extra stream pass). dms_d1_parent_identity distinguishes
inactive, invalid, not-saved, free, pending, mismatched
signature, changed type with equal signature, and matching
pair. The caller provides the actual target record at the
decoded referenced index, or NULL when not saved. Byte
equality compares the raw signature bits; status TYPE_CHANGED
is not a failed signature test. dms_d1_explosion_identity
uses the existing timer-activation helper and distinguishes
invalid target, free, pending and occupied-but-historically-
unverified. It does not infer an absent signature. Pending
sources are marked inactive for this snapshot diagnostic;
this is not the full within-frame simulation. Signature
maximum and bounded next helpers receive one record at a
time. No new input constraints or editor write gates,
no raw object allocator or engine simulation are introduced.

### Reproduction and verification

Public original sources at commit
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:

    abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (1023–1067, 1236–1285, 1301–1374, 1385–1423, 1524–1556, 1831–1858, 1918–1995, 2036–2061)
    8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (359–376, 403)
    60653fc8a80c4f41a5e799bbba13be31b3180f64 MAIN/GAMESAVE.C (1297–1312)
    49acde87f394f336ab9167b3970d701ad7494204 MAIN/STATE.C (928–970)
    4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (143–174, 305–319)
    a1f69c859ffda308c8f0b5a688f857d7c70c600c MAIN/COLLIDE.C (888–916, 1188–1203, 1302–1341, 1638–1646)
    8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (938–1017, 1033–1133)

79 matching static DOS executable anchors (some earlier
anchors revisited): allocation 0xcc14–0xcc47, record
signature assignment and increment 0xcf28–0xcf8f,
delete/free 0xd1b4–0xd1d3, rebuild 0xcac0–0xcb09,
restore signed max 0x5a152–0x5a23a, related pairs
0xe1a0–0xe29d, parent assignment 0xe5e8–0xe667, and
explosion index producer/consumers 0x17e48–0x18169.
The static control-flow evidence is not a runtime trace.

```bash
B=out/slot-identity
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
"$B/object"
cc $flags -shared -fPIC modern/core/dms_d1_object.c -o "$B/object.so"
python3 modern/tools/verify_d1_slot_identity.py "$B/object.so"
# Optional supplied private reference archive, aggregates only:
python3 modern/tools/verify_d1_slot_identity.py "$B/object.so" --archive "$A"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
"$B/structure"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
inkscape docs/research/figures/d1-object-slot-identity.svg --export-width=840 --export-filename="$B/identity.png"
```

GCC 14.2.0, Python 3.12.16, objdump 2.44, Inkscape 1.4.
Comparison with a direct independent Python signed-field
oracle: 400 seeded artificial tables plus two special
witness states, 29,846 synthetic slot records, two
classification comparisons per slot plus 402 counter
comparisons = 60,094. Random forensic tables intentionally
include impossible/inconsistent values and the signed-end
counter boundary; these are not rates of gameplay defects.
15 exact candidate DGSS v7 in-level layouts contain 1,769
saved slots (506 unused, 1,263 occupied), zero negative or
duplicate occupied signatures, and no unrepresentable next
counter. Four active weapon parent records: all matching
pairs and matching types, none with parent signature at or
above own signature. No active scheduled explosion target
in this sample. Two classifications for each slot and 15
counter comparisons = 3,553. Total 63,647 comparisons,
zero mismatches. Archive unchanged. No actual gameplay
or scheduler simulation conducted, no claims about
unobserved target reuse. 75 C89/UBSan object checks (31 new),
332 structure checks, all 31 integrated groups passed.
[SVG diagram](../research/figures/d1-object-slot-identity.svg)
rendered and inspected. CI separate.

Next: investigate concurrency/order of several scheduled
explosion targets, including overlapping timer events and
allocation failure; keep independent diagnostics distinct
from evidence-based editor write gates.

## Frame order, overlapping thresholds and allocation failure

The previous identity diagnostic is extended with a separate
read-only scheduling diagnostic, not a simulation of the engine.
In OBJECT.C the initial pressure cleanup and pending-object
deletion precede the increasing-index movement loop. The upper
bound is the current Highest_object_index, reread on iteration.
At each visit the engine skips OBJ_NONE and OF_SHOULD_BE_DEAD.
Let H denote Highest_object_index+1 (not occupied count), i the
current source index and d the nonnegative frame duration in
16.16 raw units. For an eligible CT_EXPLOSION record:

    q = L - d                       if L != IMMORTAL_TIME
    q = L                           otherwise
    L' = max(0, q)
    due_s = (T_s >= 0) && (L' <= T_s)
    due_d = (T_d >= 0) && (L' <= T_d)

IMMORTAL_TIME = 0x3fffffff. For q <= 0 the original marks
the source for deletion and clamps life to zero, but continues
both timer tests. Signed 32-bit subtraction outside the
representable range is reported as arithmetic underflow by the
diagnostic, not assigned speculative wraparound semantics.
The spawn test comes first, even when a larger delete threshold
would have been crossed earlier in continuous time. For example
L=10, T_s=2, T_d=4, d=8 gives L'=2, both due: spawn precedes
delete. These combined timers are deliberately artificial:
ordinary placeholder production sets only spawn=0, delete=-1;
ordinary secondary production sets spawn=-1, delete=floor(P/2)
for a nonnegative vclip play time P. Neither a normal combined
producer nor an observed combined timer is established here.

For a due spawn, the signed target index must lie in [0,H).
An invalid index makes the original return before the delete
test. A self-target within the prefix is not excluded by that
range guard, but is an unresolved alias for this diagnostic.
The original tries to create the second fireball; payload work
and sound continue even if creation returned NULL, then spawn
is disarmed and polygonal debris is handled as applicable.
On success the secondary inherits relevant physics and target
index, with life=P and delete=floor(P/2). On failure the existing
target is handled immediately by maybe_delete_object. In an
artificial combined case the old delete test still follows on
ordinary return, even after the failure fallback. The delete
branch itself has no equivalent target range guard; an attempted
delete is not proof of valid access, a successful deletion,
or a reachable gameplay defect. The existing editor's structural
target validation is unchanged. Model replacement, destruction
flags, and pending deletion are not synonymous with freeing a
slot; repeated target handling need not be idempotent.

If the newly allocated slot j is greater than i, it can be
visited later in the same movement pass; if j<i, that pass has
already visited it. The next eligible visit subtracts the full
FrameTime, not the residual time past the spawn threshold.
For P=10, d=6 the child therefore has L'=4 on its first
eligible visit and its delete threshold 5 is already due.
This example assumes no intervening callback or state mutation
prevents the visit. For two eligible sources in increasing
slots, with 349/350 occupied after initial cleanup and no
intervening allocation/free, the first successful secondary
allocation fills the pool and the second allocation fails.
Marking a target pending-dead does not immediately return its
slot. The initial placeholder allocation failure is a separate
path in explode_object: immediate target handling and return
before setting OF_EXPLODING/CT_NONE. It is not modeled as a
secondary allocation attempt.

dms_d1_explosion_schedule takes a single unchanged 264-byte
record, a duration, current prefix length H, source index and
explicit hypothetical allocation outcome (unknown/success/failure).
It returns status, clamped life, due mask, raw due target and
a sequence of at most four events. It neither allocates nor
dereferences another record, does not compute free-list
history, and stops at unknown allocation or source alias.
The events describe the timer branch order conditional on
ordinary callback return without changes to the current source;
not all callback, damage, direct demo explosion invocations,
or within-frame engine side effects are modeled. An eligible
visit is the unit of analysis, not an entire simultaneous
object-table update. The six placement/overlap witnesses are
conditional examples, not complete scheduler traces. There
are no new editor input restrictions or write gates.

### Reproduction and verification

Original public source commit f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:

    abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (1246–1285, 1524–1556, 1831–1858, 1918–1919, 1953, 1988–1995, 2036–2061)
    8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (object flags and limits)
    8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (147–169, 938–1017, 1033–1133)

82 static DOS executable anchors, including earlier evidence
revisited in this context: 0xdb27–0xdb92, 0xdbdf–0xdc0f,
0xdccc–0xdd3e, 0xcc14–0xcc47, 0x16b68–0x16bc7,
0x17dc0–0x17df0, 0x17f40–0x17fbf, 0x17fe8–0x180cc,
0x180eb–0x18164. Static control-flow confirmation is not a
runtime trace.

```bash
B=out/explosion-schedule
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
"$B/object"
cc $flags -shared -fPIC modern/core/dms_d1_object.c -o "$B/object.so"
python3 modern/tools/verify_d1_explosion_schedule.py "$B/object.so"
# Optional supplied private reference archive, aggregates only:
python3 modern/tools/verify_d1_explosion_schedule.py "$B/object.so" --archive "$A"
python3 modern/tools/verify_d1_slot_identity.py "$B/object.so"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
"$B/structure"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
inkscape docs/research/figures/d1-explosion-frame-order.svg --export-width=900 --export-filename="$B/frame-order.png"
```

GCC 14.2.0, Python 3.12.16, objdump 2.44, Inkscape 1.4.
90,552 systematic and 5,000 seeded random comparisons against an
independent signed Python oracle; six conditional witness
comparisons. Among the 95,552 synthetic cases: 27,607 both due,
32,199 early range returns, 1,165 fallback followed by delete,
11,512 delete attempts outside the prefix, 14,218 signed
underflow and 7,160 unresolved statuses (overlapping categories,
deliberately including inconsistent states). The previous
60,094 synthetic slot-identity comparisons still pass.
15 exact reference layout candidates, 1,769 saved slots,
four hypothetical durations per slot: 7,076 comparisons,
7,068 inactive, eight complete, two expiry events, two
CT_EXPLOSION records and no active scheduled targets.
Total 102,634 new comparisons, zero mismatches. No estimate
of gameplay defect frequency is possible from these cases.
Reference archive unchanged; no original gameplay executed.
101 C89/UBSan object checks (26 new), 332 structure checks,
all 31 integrated groups passed. CI separate.
[SVG](../research/figures/d1-explosion-frame-order.svg) rendered
and inspected.

Next: investigate further parent-reference consumers and
direct future player/wall resource consumers, preserving
the snapshot/temporal simulation boundary.

## Parent consumers: stored metadata, current slot and local attribution

Follow-up to the slot-identity and frame-order diagnostics. The
producer stores the descriptive parent type t (signed 16-bit,
offset 158), parent index p (signed 16-bit, 160) and parent
signature s (signed 32-bit, 162). If slot p is present in the
saved prefix, write T, I, S for its current type, type-dependent
object ID and signature. Independently let pL, iL, sL be the
local player object index, player number and console signature.

These are distinct partial predicates (not interchangeable):

    A = (t == OBJ_PLAYER)       stored type
    B = (T == OBJ_PLAYER)       current slot type
    C = (p == pL)              local slot
    D = (s == sL)              local signature
    E = (I == iL)              numeric ID only
    F = (s == S)               equality to current slot signature

The ordinary correct local-player parent satisfies A–F, but
even an equal signature does not establish a current type
(e.g. a player/ghost transition). A reused slot can have a
different signature with the same type or ID. No temporal
history is inferred from raw equality. There are no new write
gates.

| Consumer (conditional on earlier gates) | Parent information used |
|---|---|
| Initial homing, single-player | C: local index means rendered-list search; otherwise local uncloaked player |
| Initial homing, multiplayer | A: stored type selects candidate types |
| Complete homing scan | Candidate index equals p: skip; team branch checks current T and I |
| Lost-target periodic reacquisition | B: current type; mode and old target type additionally select search |
| Smart children | Stored type and p; team check reads current I, ancestry separately covered |
| Wall collision | B: forward I or -1 to wall_hit_process |
| Wall awareness | A && C, plus non-silent weapon |
| Reactor collision | A enters player-weapon branch; E can set early hit flag without type test |
| apply_damage_to_controlcen | Signed p in current prefix and B; network invulnerability and other gates follow |
| Robot direct collision | s == robot.signature skips; A enables player-weapon branch; C gives local awareness; D gives score conditional on kill |
| Robot radial explosion score | p == pL, with non-null explosion source and successful kill |
| Radial robot filter | Current T and I compared with robot type/ID |
| Direct player hit (nonradial) | p > -1 makes killer pointer, no signature check at this site |
| Coop FVI radius adjustment | Stored t == OBJ_PLAYER (other object types and mode checked separately) |
| Debris collision | A and not already exploding |

Wall forwarding is not a universal authorization: WALL.C
returns for non-walls, handles blastable damage **before**
checking playernum == Player_num and checks key/door conditions
afterwards. In the reactor path the first ID lookup occurs
before the separate range and current-player-type check in
apply_damage_to_controlcen. A robot may have numerical ID 0
without being player 0; hence E is not sufficient for actual
reactor damage. In the illustrative inconsistent snapshot
(t=PLAYER,p=12,s=42), slot 12 is a robot (I=0,S=99),
and local player is (pL=1,iL=0,sL=7). A and E are true,
B,C,D,F false. The wall forwards -1; the direct reactor
weapon branch could set its early hit flag, but the damage
callee rejects the current robot type, conditional on
normal callbacks and unchanged state. This is not a proved
reachable game fault. The previously documented negative
radial wall parent defect is separate; see Parent -1 above.

For two active weapon records a,b define

    K = (weapon_id_a == weapon_id_b)
    N = (p_a == p_b)
    Q = (s_a == s_b).

laser_are_related first tests directed parent index+signature
relationships (including the earlier proximity time exception).
If it reaches the sibling branch, it tests Q and excludes
either proximity ID; the source comment does not add K or N.
collide_weapon_and_weapon instead has a later early-return
shortcut K && N under the destroyable-resource gate, without Q.
For example same weapon ID and parent slot, signatures 42
and 99: K=N=true, Q=false. This does not establish that the
pair reaches either collision path in the original engine.
Conversely same signature with different indices or weapon
IDs can satisfy Q without K && N. The checks serve different
purposes and are not interchangeable.

dms_d1_parent_consumer_evidence returns an active bit and
raw stored/local evidence for a non-pending OBJ_WEAPON /
CT_WEAPON record, and current-slot evidence only if the
caller supplies the record at the decoded in-prefix index.
A zero mask means inactive/invalid arguments. It deliberately
retains raw current type, ID, signature, free and pending
bits even for free or flagged targets; absence of SLOT_SAVED
means unknown, not a failed current-type test. The caller
supplies independent local slot/ID/signature; the helper
does not find the console or player. dms_d1_weapon_pair_evidence
returns raw K/N/Q bits for two such weapon records. These
are not gameplay predicates on their own, do not imply
target dereference or callback outcome, and do not replace
dms_d1_parent_identity. Parent identity classification remains
unchanged. No collision, score, homing or wall behavior is
implemented; no absent slot is read. Earlier or later
consumers and multiplayer-specific conditions outside the
listed expressions are not modeled.

### Reproduction

Pinned original source commit f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:

    8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (359–362)
    4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (143–174, 534–605, 611–676, 681–734, 1270–1355)
    a1f69c859ffda308c8f0b5a688f857d7c70c600c MAIN/COLLIDE.C (862–940, 1089–1144, 1185–1209, 1233–1273, 1302–1346, 1548–1590, 1638–1647, 1807–1825, 1835–1847)
    1112ebf08c652a60a7de5b42269fd1e0400de4f9 MAIN/WALL.C (820–898)
    8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C (171–253, 288–302)
    b80747581e13ce2c2af220b410a66d2cd896d925 MAIN/FVI.C (835–848, 1065–1082)

63 checked static anchors in the matching DOS executable:
0xebe5–0xebf4 (initial SP index); 0xed89–0xedeb
(complete scan index/team), 0xeede–0xeefb (reacquisition
current type), 0x290f6–0x2911c (wall blastable before
local-player check), 0x2a0fd–0x2a141 (wall attribution),
0x2a50c–0x2a53b (reactor callee guard), 0x2a7a1–0x2a7d7
and 0x2a860–0x2a86d (reactor entry and forwarding),
0x2aade–0x2ab04 and 0x2ac3d–0x2ac5a (direct robot
signature checks), 0x2b44f–0x2b480 (player killer pointer),
0x2ba16–0x2ba29 (weapon ID/index shortcut). Other table
rows are source evidence or earlier findings, not newly
verified instruction sequences.

```bash
B=out/parent-consumers
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
"$B/object"
cc $flags -shared -fPIC modern/core/dms_d1_object.c -o "$B/object.so"
python3 modern/tools/verify_d1_parent_consumers.py "$B/object.so"
# Optional supplied private archive; only aggregate results are published:
python3 modern/tools/verify_d1_parent_consumers.py "$B/object.so" --archive "$A"
python3 modern/tools/verify_d1_slot_identity.py "$B/object.so"
python3 modern/tools/verify_d1_explosion_schedule.py "$B/object.so"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
"$B/structure"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
inkscape docs/research/figures/d1-weapon-parent-consumers.svg --export-width=900 --export-filename="$B/parents.png"
```

GCC 14.2.0, Python 3.12.16, objdump 2.44, Inkscape 1.4.
Independent signed-field oracle: 28,224 systematic + 5,000
seeded random single-source comparisons, 36,864 systematic
weapon-pair comparisons. 70,088 synthetic comparisons:
including 459 available-slot cases where stored/current
player tests differ, 818 local index/signature divergences,
48 pair cases with equal ID/index but different signatures
and 240 pairs with equal signatures but not equal ID/index.
These are deliberately inconsistent cases, not rates.
15 exact candidate layouts: 1,769 single-source comparisons,
four active weapon records, all current signatures match, no
stored/current-player or local-index/local-signature
disagreement; two within-layout active weapon pair
comparisons, no divergence of the compared criteria.
Total 71,859 comparisons, zero mismatches. 121 C89/UBSan
object checks (20 new), 332 structure checks, 31 integrated
groups passed. Earlier synthetic identity (60,094) and
explosion schedule (95,552 + six) comparisons still pass.
Archive unchanged; no original gameplay executed. The
[SVG](../research/figures/d1-weapon-parent-consumers.svg)
was rendered and inspected; CI separate.

Next: track_goal and last_hitobj — the target and previous
hit references carried by the weapon union — examine
eligibility, slot reuse, persistent-hit suppression and
their distinction from parent identity.

## Weapon target and last-hit references

### Representation and consumers

The 264-byte saved object has two signed 16-bit indices
without historical signatures: last_hitobj at byte 170 and
track_goal at byte 172. creation_time is a signed 32-bit
16.16 time at byte 166; PF_PERSISTENT is bit 0x20 of the
physics flags at byte 156. Compare the parent fields with
their separate signature, not with these raw indices.
obj_create clears the whole record, explicitly sets
last_hitobj to -1, copies persistence and creation time;
the resulting track_goal is initially zero. The homing
launch and Smart-child launch paths assign their chosen
goal, including -1. This is not an enumeration of every
producer or a claim that the initial zero is itself a bug.

object_is_trackable rejects -1 and cooperative mode before
accessing a target. Other checks include cloak (local
player or robot), dot >= Min_trackable_dot and visibility.
It is not the complete acquisition scan. The check does
not independently verify historical identity, bounds,
occupancy, pending deletion, self-exclusion or a generic
target-type whitelist. These omissions are source facts;
they do not establish reachability of invalid inputs.

Let C and G be signed raw creation and game times. LASER.H
defines HOMING_MISSILE_STRAIGHT_TIME as F1_0/8 = 8192.
The controller is eligible only after G > C + 8192,
subject to the preceding weapon expiry/deletion branches.
For Smart children IDs 19 and 29, PF_BOUNCE is cleared
in that branch before tracking. The LASER.C comment at
line 944 says half a second; the expression, header and
matching executable (add eax,0x2000; jge skip) establish
0.125 s, strictly exceeded. This corrects the prior
Smart-child timing, including both explanatory SVGs.
The diagnostic rejects signed addition overflow instead
of extrapolating original compiler behavior.

track_track_goal retains a trackable old goal. Otherwise
it searches only when ((FrameCount XOR weapon_slot) % 4)
equals zero; equivalently the two low two-bit residues
are equal. On other frames it returns -1. In a scheduled
reacquisition the current parent's type and old goal's
current type (or the -1 case) guide the choice. For a
non-player parent and available old goal it uses that
current old type, not an additional player/robot filter
on that type selection. Acquisition conditions still
apply separately. The return is assigned to the local
track_goal of Laser_do_weapon_sequence, used for player
warning/direction, but is not written back into the saved
weapon union. Example: w=2, g=12 remains untrackable,
frame 2 search hypothetically returns 24; frames 3,4,5
return -1, frame 6 may search. If g=12 becomes trackable
instead it can be retained on any frame. The example is
not evidence of actual target availability or a gameplay
defect.

For persistent robot/player contacts reaching their
respective last-hit checks, equality of the current
contact index with last_hitobj returns early; otherwise
the new contact index is stored before further checks.
In the robot handler the parent signature test follows
this guard (some boss/cheat processing precedes it).
In the player handler audio and damage follow it.
Thus A,A,B,A at indexes 7,7,9,7 with initial -1 yields
new,repeat,new,new; "new" does not guarantee damage or
survival. A replaced object in the same slot still
compares equal if the guard is reached, without a target
signature comparison. No timing/reachability of that
scenario is established. Other contact handlers are not
modeled as consumers. maybe_kill_weapon generally retains
persistent weapons (other destruction branches separate).
The physics movement's transient ignore list and retry
after collision (persistent surviving weapon or unchanged
velocity) are distinct from this serialized last-hit
value; the ignore list is not decoded from it.

### Diagnostic boundary

dms_d1_weapon_reference is active for a non-pending
OBJ_WEAPON/CT_WEAPON with caller-supplied homing 0/1 for
goal, or PF_PERSISTENT for last hit. It distinguishes -1,
physical invalidity (outside 0..349), missing saved
prefix, free, pending and occupied/unverified historical
identity. The caller supplies the record at a saved
index, if available; no lookup from untrusted bytes is
performed. The existing identity enum is extended at
the end, retaining earlier numeric values.

dms_d1_tracking_phase models a conditional controller
visit with signed game-time bits and raw frame bits,
known/unknown current trackability, and game mode from
its caller. It distinguishes inactive, invalid, overflow,
straight, unresolved, retain, coast (not a search frame)
and scheduled search. The -1 or coop case forces false.
Physical invalidity is conservative, not a claim of a
safe original-engine branch. No target selection,
steering, bounce mutation, movement or visibility test
is performed. dms_d1_persistent_contact evaluates only
the equality guard for a supplied in-prefix robot or
player contact; it does not write the last-hit slot or
establish that the handler reaches the guard. The
functions do not change existing validation/write gates.

### Reproduction

Pinned original source commit f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:

    8eba158be8a009a3813251c8ef04caabeb542788 MAIN/OBJECT.H (359–366)
    abecf7abceb472073d56a69375a301185520a731 MAIN/OBJECT.C (1417–1419, 1469–1475)
    4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (491–528, 681–734, 824–837, 939–1009, 1235–1265)
    a45d375468243db7f18c52c2623d6f363fea4e14 MAIN/LASER.H (219–224)
    a1f69c859ffda308c8f0b5a688f857d7c70c600c MAIN/COLLIDE.C (1168–1183, 1286–1303, 1597–1608)
    604b1fbc8448004ef84a8854af2d1d0951a66397 MAIN/PHYSICS.C (961–1016)

74 static instruction anchors in a matching DOS executable:
0xd09d–0xd0de, 0xea67–0xeaf4, 0xee9f–0xeed8,
0xef2e–0xef92, 0xf1e0–0xf1f3, 0xf40f–0xf456,
0xf461–0xf500, 0xfd66–0xfd7b, 0x2aaa9–0x2aae6,
0x2b33d–0x2b36b. Especially 0xf428 (add 0x2000),
0xf42f (signed jge), 0xf44b (clear bounce), 0xf435
(load old goal), 0xf456 (call), 0xf461/0xf463 (local
register results), 0xf4de and 0xf500 (use of result).
Physics ignore-list observation is source evidence only.

```bash
B=out/weapon-references
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
"$B/object"
cc $flags -shared -fPIC modern/core/dms_d1_object.c modern/core/dms_d1_pig.c modern/core/dms_d1_resources.c -o "$B/object.so"
python3 modern/tools/verify_d1_weapon_references.py "$B/object.so"
# Optional private archive; only aggregate results are published.
python3 modern/tools/verify_d1_weapon_references.py "$B/object.so" --archive "$A"
python3 modern/tools/verify_d1_slot_identity.py "$B/object.so"
python3 modern/tools/verify_d1_explosion_schedule.py "$B/object.so"
python3 modern/tools/verify_d1_parent_consumers.py "$B/object.so"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
"$B/structure"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
for x in d1-weapon-target-references d1-smart-child-creation d1-smart-child-speed-curve; do
  inkscape "docs/research/figures/$x.svg" --export-width=900 --export-filename="$B/$x.png"
done
```

GCC 14.2.0, Python 3.12.16, objdump 2.44, Inkscape 1.4.
Independent oracle: 9,320 reference, 23,900 phase,
10,188 contact synthetic comparisons (43,408 total).
Synthetic phase results include 378 searches, 1,522 coast
and 272 retain; contact results include 108 new and
18 repeat. These are not occurrence rates.

15 exact version-7 DGSS candidate layouts, 1,769 saved
slots: 3,538 reference and 7,076 phase comparisons
(hypothetical frame residues), 10,614 in total. One
distinct compatible homing/persistence resource table
was used for the comparisons, not a runtime association
of each save with its particular resources. Four active
weapon records, none homing or persistent; all reference
and phase cases were inactive. Active-case verification
rests on synthetic input and source/static instructions,
not live original gameplay. Total 54,022 comparisons,
zero mismatches. 74 static anchors; one distinct
matching executable; archive unchanged. 159 object
checks (38 new), 332 structure checks, 31 integrated
groups passed with C89/UBSan. Earlier 60,094 identity,
95,552 + six schedule and 70,088 parent synthetic
comparisons also passed. No statistical estimation of
defect frequency. New [diagram](../research/figures/d1-weapon-target-references.svg)
and corrected [creation](../research/figures/d1-smart-child-creation.svg)
and [speed](../research/figures/d1-smart-child-speed-curve.svg)
figures rendered and visually checked. CI separate.

Next: direct future player/wall resource consumers,
beginning with saved player equipment and weapon
selection/fire resource reachability, then saved powerups
and newly generated robots.
