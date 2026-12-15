# D1 PIG (Registered DOS): doppelte Sound-Zuordnungstabellen

Fortsetzung von [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54)
und der [sekundären Explosion](D1_EXPLOSION_TARGET_UNION.md).
Vor weiteren Sound-Verbrauchern muss die bereits vorhandene
ressourcenabhängige Prüfung die tatsächlich verwendete Tabelle adressieren.

![Zwei Lesevorgänge in dieselben Sounds- und AltSounds-Arrays](../research/figures/d1-sound-map-overwrite.svg)

## Befund und Herleitung

Im veröffentlichten DOS-Quelltext, [BM.C:118–186](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L118-L186),
liest `bm_read_all()` je 250 einzelne Bytes in `Sounds` und
`AltSounds` (126–127). Nach den variablen Modelldaten,
Gauge- und Modelltabellen, Objektbitmaps, dem Spielerschiff und den
Cockpitbitmaps wiederholen 172–173 exakt dieselben Lesezugriffe
in dieselben Arrays. Der Aufruf von `piggy_read_sounds()` erfolgt
erst nach der Initialisierung einschließlich beider Lesevorgänge
(113–114). Die zweite Kopie ist daher maßgeblich; die historische
Ursache der Duplizierung ist nicht dokumentiert.

Die Registered-DOS-EXE bestätigt die beiden Leseroutinen statisch.
Codeobjekt-relative Befehlsadressen (keine Dateioffsets):

| Lesevorgang | Sounds | AltSounds |
|---|---:|---:|
| Erstes Paar | 0x11ace–0x11adf | 0x11ae4–0x11af5 |
| Letztes Paar | 0x11d4d–0x11d5e | 0x11d63–0x11d74 |

Beide Paare verwenden dieselben Zieladressen, jeweils Elementgröße 1
und 0xfa Elemente. Die spätere Übersetzung sowie der Low-Memory-Ladescan
greifen auf diese Arrays zu. Die erste Kopie darf damit weder eine
Ablehnung auslösen noch eine ungültige zweite Kopie verdecken.

Sei D der am Dateianfang gespeicherte Offset des Ressourcenverzeichnisses.
Der bislang geprüfte PIG-Aufbau hat hinter den variablen Modelldaten
einen festen 6640-Byte-Block. Dessen Start ist D − 6640.

| Bestandteile vor dem zweiten Paar | Bytes |
|---|---:|
| Gauge-Bitmap-Indizes | 160 |
| Dying-/Dead-Modelltabellen | 680 |
| Objektbitmap- und Zeigertabellen | 840 |
| Spielerschiff | 132 |
| Cockpit-Anzahl | 4 |
| Cockpit-Bitmap-Indizes | 8 |
| **Summe** | **1824** |

Somit gilt für das Format:

- Erste Normal-/Alternativtabelle: 22408 / 22658.
- Zweite Normaltabelle: D − 6640 + 1824.
- Zweite Alternativtabelle: D − 6640 + 2074.

Die C89-Prüfung überspringt das erste Paar, liest die zweiten 500
Bytes vorab und kehrt zur Vclip-Position zurück. Die bestehenden
Verzeichnis- und Tail-Grenzprüfungen bleiben verpflichtend, insbesondere
die unabhängige Gleichheit von Modell-Payload-Ende und D − 6640.
Die Reserveprüfung benötigt keine zusätzlichen Metadatenbytes,
keinen neuen Puffer und keinen zusätzlichen Durchlauf. Zwei zusätzliche
absolute Positionierungen; weiterhin 500 tatsächlich ausgewertete
Sound-Tabellenbytes. Die alte Normal-/Low-Memory-Prüfpolitik bleibt
unverändert. Keine Schreiboperation auf PIG oder Spielstand.

Es wird **keine** Gleichheit beider Kopien vorausgesetzt. In den fünf
privat bereitgestellten passenden Referenzvorkommen gab es jedoch
insgesamt null Unterschiede in beiden Tabellen. Das erklärt, weshalb
die frühere Prüfung bei diesen Referenzen nicht auffiel.

## Historische Fehlerklassifikation (Arbeitshypothese)

Die Schreibseite bestätigt die Redundanz: Der veröffentlichte
[BMREAD.C:1929–1995](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1929-L1995)
enthält in `bm_write_all()` zwei Serialisierungen derselben Arrays
(1937–1938 und 1981–1982). [PIGGY.C:1041–1048](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C#L1041-L1048)
ruft diese Funktion beim Aufbau der PIG auf und bestimmt anschließend
den Verzeichnisoffset. Pro Datei entstehen so **500 redundante Bytes**.
Der Leser und der Schreiber stimmen in diesem Format überein.

Wir klassifizieren den Befund vorläufig als **vermuteten historischen
Serialisierungs-/Formatfehler (Redundanz)**, nicht als nachgewiesenen
Spielablauffehler. Beide Lesevorgänge und beide Schreibvorgänge sind
belegt; ob die Redundanz unbeabsichtigt entstand, ist unbekannt.
Ein früherer Formatübergang oder bewusst beibehaltene
Kompatibilitätsfelder bleiben mögliche Erklärungen.

- Informeller Schätzwert für die Hypothese einer unbeabsichtigt
  entstandenen Redundanz: **80 %**.
- Subjektiver Plausibilitätsbereich: **60–95 %**; kein statistisches
  Konfidenzintervall und keine kalibrierte Wahrscheinlichkeitsangabe.
- Statistisches 95-%-Konfidenzintervall: **nicht bestimmbar**.
  Die Mutationstests und übereinstimmenden Referenzvorkommen belegen
  das beobachtbare Verhalten, nicht die historische Absicht. Es gibt
  keine unabhängige Stichprobe solcher Designentscheidungen oder ein
  geeignetes Stichprobenmodell.

Die Klassifikation ist im DOS-Referenzprojekt als Untersuchungsaufgabe
erfasst. Eine Änderung des historischen Dateiformats wird daraus nicht
abgeleitet: Beide Plätze und die nachfolgenden Offsets müssen erhalten
bleiben. Ein Entfernen der ersten Leseaufrufe ohne entsprechenden
positionswahrenden Skip würde das Parsen verschieben. Künftige Änderungen
sollten widersprüchliche synthetische Kopien in beiden Richtungen,
Grenzen, beide Sound-Modi und unveränderte Verzeichnispositionen in der
CI prüfen. Es wurde hierfür noch kein neuer DOS-Lauf ausgeführt.

## Reproduktion

Vergleichsbasis: gemergter Stand #159, Commit
`e5fec2fdea1cb30a44b1f993fdfe65c6918e26be`.
Linux Bash, GCC 14.2.0, Python 3.12.16, Git 2.56.1,
GNU objdump 2.44, libarchive 3.7.4 via ctypes, Inkscape 1.4 (optional).
Alle synthetischen Prüfungen benötigen keine Originaldateien.
Vom Kandidaten-Checkout aus:

```sh
OLD=/path/to/pr159
B=out/sound-map-copies
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
cc $flags -shared -fPIC modern/core/{dms_d1_pig,dms_d1_resources}.c -o "$B/reader.so"
cc $flags -shared -fPIC "$OLD/modern/core/dms_d1_pig.c" "$OLD/modern/core/dms_d1_resources.c" -o "$B/baseline.so"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
cc $flags modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
"$B/pig"; "$B/resources"; "$B/object"; "$B/structure"
python3 modern/tools/inspect_d1_eclip_sounds.py --self-test
python3 modern/tools/inspect_d1_retail_sound.py --self-test
python3 modern/tools/inspect_d1_saved_models.py --self-test
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
python3 modern/tools/verify_d1_sound_map_copies.py "$B/baseline.so" "$B/reader.so"
# Optional: separat bereitgestellte passende Registered-Dateien.
# Keine fest eingebauten Referenz-Fingerabdrücke im neuen Werkzeug.
python3 modern/tools/verify_d1_sound_map_copies.py "$B/baseline.so" "$B/reader.so" --pig "$PIG" --exe "$EXE"
inkscape docs/research/figures/d1-sound-map-overwrite.svg --export-type=png --export-filename="$B/map.png" --export-width=1120
```

Die unabhängigen Python-Orakel lesen die jeweiligen Tabellen direkt.
Die Differenzprüfung erwartet für die Basis die erste Kopie, für den
Kandidaten die zweite. Je Mutation werden beide Leser mit dem jeweiligen
Orakel verglichen; bei Akzeptanz muss die veröffentlichte
Metadatenstruktur unverändert bleiben, bei Ablehnung vollständig
genullt sein. Temporär erzeugte Kopien werden wiederhergestellt.
Die zwei synthetischen Aufbauten unterscheiden sich in Modellgröße
und damit in der Position des zweiten Paars.

Die älteren fingerprint-spezifischen Sound-Inventar- und Mutationswerkzeuge
bleiben unverändert und sind bezüglich der Tabellenwahl historisch. Sie
werden nicht als Orakel für den neuen Leser ausgeführt; die neue Matrix
prüft unabhängig die tatsächliche Tabellenwahl. Das neue Werkzeug verlangt
für optionale Referenzprüfungen explizit vom Anwender ausgewählte lokale
Dateien und enthält keine Referenz-Fingerabdrücke. Die Prüfung der 16
Befehlsanker erkennt eine Abweichung, identifiziert aber keine EXE-Version.
Die Grenze zwischen physischer Sound-Array-Kapazität und registrierten
Verzeichniseinträgen ändert sich nicht.

## Lokale Resultate (2026-12-15)

| Eingabe | Mutationen | Beide akzeptieren | Beide ablehnen | Nur Basis akzeptiert | Nur Kandidat akzeptiert |
|---|---:|---:|---:|---:|---:|
| Synthetisch, alle 250 Indizes | 5024 | 3982 | 6 | 518 | 518 |
| Synthetisch, andere Modellgröße | 84 | 63 | 3 | 9 | 9 |
| Hypothetische Mutationen einer passenden Referenz | 164 | 127 | 3 | 17 | 17 |
| Summe | 5272 | 4172 | 12 | 544 | 544 |

Kein Orakelwiderspruch. Fünf passende Referenzvorkommen, null
abweichende Tabellenbytes, Archiv lokal unverändert. Ein passendes
Executable, 82 verifizierte statische Befehlsanker (davon 16 für beide
Tabellenpaare). C89/UBSan: 1371 PIG-, 394 Ressourcen-, 32 Objekt-,
332 Strukturprüfungen ohne Fehler. 20 Streaming-Gruppen, 14
Python-Modelltests und beide historischen Sound-Inventar-Selbsttests bestanden.
Vorheriger Spawn-Index: 1.032.192 synthetische Vergleiche,
vorheriger Nichtpolygon-Übergang: 242.970; unveränderte Resultate.

Quellen: gepinnter [veröffentlichter DOS-Quelltext](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN).
Öffentliche Quellcode-Git-Blob-IDs:

```text
07f0c5dc309cbe5afad84d82c0836b707683d99e MAIN/BM.C
f7273a9c56838545bba463ddcac219e1513ce3bb MAIN/BMREAD.C
5a360a4e069d426021efd2bb24d38490fc646410 MAIN/PIGGY.C
f981f765a81a357c6ed611e7350fc3bd54f39df7 MAIN/SOUNDS.H
8dcc41ebacbeb04e8ae41509917326d725779b84 MAIN/FIREBALL.C
```

Nicht abgedeckt: Prüfung des konkret gelesenen `exp2_sound_num`
und der secondary-explosion-Vclip-Auswahl, vollständige zeitliche
Simulation, Ausführung des Originalspiels, Windows-/Legacy-Laufzeit.
