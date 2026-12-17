# Experimenteller Recovery-Beleg (Schema 1)

Ergänzt [Handoff und Recovery-Klassifikator](D1_ACTIVATION_HANDOFF.md)
für Issue #54. Kein Produktionsformat, keine Schreibfreigabe, keine
Änderung des DGSS-Formats. Der Beleg ist ein *Intent*, kein Commit-Flag.

## Wire-Format

Genau 320 Oktette, alle 32-Bit-Zahlen Little Endian, keine C-Struktur
auf Platte. Der Beleg wird ausschließlich vor dem ersten Rename angelegt;
danach muss kein Statusbit mehr geändert werden.

| Offset | Länge | Inhalt |
|---:|---:|---|
| 0 | 4 | ASCII DMSR |
| 4 | 1 | Schema 1 |
| 5 | 1 | 1 Save / 2 Restore (separat validierte Kopie) |
| 6 | 2 | reserviert, null |
| 8 | 64 | Slot-Leaf |
| 72 | 64 | Backup-Leaf |
| 136 | 64 | Stage-Leaf |
| 200 | 12 | Verzeichnis-ID (Volume, Index high, Index low) |
| 212 | 52 | Original: ID (12), Größe high/low (8), SHA-256 (32) |
| 264 | 52 | Stage: ID (12), Größe high/low (8), SHA-256 (32) |
| 316 | 4 | CRC-32/ISO-HDLC über Bytes 0–315 |

ASCII-Leaves sind NUL-terminiert und bis 64 Byte mit Null aufgefüllt,
beginnen und enden mit einem ASCII-Buchstaben oder einer Ziffer und
dürfen dazwischen zusätzlich Punkt, Unterstrich und Bindestrich enthalten.
Keine Pfade, ADS, expliziten Tilde-Aliase oder klassischen DOS-Gerätestämme;
paarweise unterschiedlich bei ASCII-Groß-/Kleinschreibung. Das ersetzt
keine native Aliasprüfung: 8.3-Namensräume, abweichende
Dateisystemsemantik und die Sicherung des tatsächlichen Verzeichnisses
sind im Produktionsadapter separat abzuklären. Der Test verwendet nur
drei feste Leaves und einen vierten festen Receipt-Leaf.
IDs müssen nichtnullen Dateiindizes haben; alle drei Objekte auf
demselben Volume, eindeutige Identitäten. Nicht darstellbare Host-Wörter,
fremde Schema-/Operationswerte und nichtkanonische Belege werden verworfen.

CRC-32 nutzt Initialwert und abschließendes XOR 0xffffffff sowie das
reflektierte Polynom 0xedb88320. Bei jedem Bit:
`c = (c >> 1) XOR (0xedb88320, falls c & 1, sonst 0)`.
CRC erkennt Übertragungsfehler, ist **keine Authentifizierung**.
Auch SHA-256 ist kein Beweis, dass ein Angreifer den Beleg nicht
neu erstellt hat. Der Codec berechnet keine Datei-Hashes selbst.

## Bindung und Interpretation

Sei \(F(h)=(V,I,L,H)\) mit Volume \(V\), Dateiindex \(I\),
64-Bit-Länge \(L\) und SHA-256 \(H\) aus einem frisch geöffneten,
gegen gewöhnliche Schreib-/Löschzugriffe gehaltenen Handle.
Ein Objekt gehört genau dann zu Original oder Stage, wenn alle
vier Komponenten der entsprechenden belegten Beobachtung entsprechen.
Gleiche ID bei anderem Inhalt oder anderer Länge ergibt UNKNOWN;
gleicher Inhalt bei anderer ID auf demselben Volume ergibt OTHER.
Unzugängliche, nicht gewöhnliche, mehrverlinkte oder nicht
auswertbare Objekte sind UNKNOWN. Nur ERROR_FILE_NOT_FOUND nach
Verzeichnisbindung wird als beobachtete Absenz interpretiert.

| Slot | Backup | Temp | Klassifikation (nur Befund) |
|---|---|---|---|
| O | – | S | ORIGINAL_IN_SLOT |
| – | O | S | ORIGINAL_IN_BACKUP |
| S | O | – | STAGE_IN_SLOT |
| X | O | S | FOREIGN_SLOT |
| mindestens UNKNOWN | | | UNRESOLVED |
| jede andere bekannte Kombination | | | INCONSISTENT |
| Beleg fehlt, ist beschädigt oder gehört zu anderem Verzeichnis | | | UNVERIFIED |

Dies ist weder eine automatische Rückabwicklung noch eine Freigabe.
Datei-IDs können nach Löschen wiederverwendet werden; die Kombination mit
Inhalt und Verzeichnis verbessert die beobachtete Zuordnung, kann aber
weder historische Herkunft noch manipulationssichere Authentizität beweisen.
Auch die Beobachtung einer Absenz bleibt eine Momentaufnahme.

## Nativer Prozessversuch

Der Test erzeugt pro Fall ein eigenes temporäres Verzeichnis mit
Ein-Byte-Original O und Ein-Byte-Stage S. Nur der Test importiert CNG
(`bcrypt.lib`); SHA-256 wird aus den tatsächlich gelesenen Bytes
der gehaltenen Objekte berechnet und für O an einem unabhängigen
bekannten Vektor geprüft. Kein Import einer neuen API in den Editor.

1. Kindprozess öffnet und prüft beide Objekte und das Verzeichnis.
2. Beleg mit CREATE_NEW exklusiv anlegen, WriteFile vollständig
   prüfen, FlushFileBuffers und kanonisches Readback auf demselben
   Handle. Fehlschlag: kein Rename. Kein Überschreiben alter Belege.
3. Kind beendet sich mittels TerminateProcess ohne normalen Cleanup:
   nach Beleg, nach erstem Rename, nach zweitem Rename oder nach
   einer absichtlich verursachten Namenskollision.
4. Der getrennte Elternprozess wartet auf den erwarteten Exitcode
   und öffnet Verzeichnis, Beleg und Kandidaten neu; hält die Kandidaten
   bis zur Interpretation. Zwei lesende Inspektionen müssen denselben
   Befund ergeben. Nur im Test räumt der Elternprozess anschließend
   sein eigenes temporäres Testverzeichnis auf.

| Modus | Erwartung |
|---:|---|
| 0 | Beleg, kein Rename: ORIGINAL_IN_SLOT |
| 1 | erstes Rename: ORIGINAL_IN_BACKUP; exklusiv blockiertes Backup: UNRESOLVED |
| 2 | zweites Rename: STAGE_IN_SLOT |
| 3 | fremdes X an Slot: FOREIGN_SLOT, X bleibt erhalten |
| 4 | beschädigter Beleg: UNVERIFIED |
| 5 | Backup-Inhalt geändert bei gleicher ID: UNRESOLVED |
| 6 | fremdes O (gleiche Bytes, neue ID) an Slot: FOREIGN_SLOT |
| 7 | Beleg entfernt: UNVERIFIED |
| 8 | syntaktisch gültiger Beleg mit falscher Verzeichnis-ID: UNVERIFIED |
| 9 | erneuter Versuch bei vorhandenem Beleg verweigert: ORIGINAL_IN_SLOT |

Save/Restore wechseln als Operationskennzeichen; der Versuch bildet
noch keinen historischen Restore-Quellbackup ab.
Es handelt sich um Prozessabbruch bei weiterlaufendem Windows,
nicht um Stromausfall, OS-Absturz, Datenträger-/Cache-Verlust,
SMB-Race oder vollständige Recovery-Integration. Flush und Readback
allein beweisen insbesondere keine dauerhafte Verzeichnis-Metadaten-
Reihenfolge. Allgemeines Streaming-SHA-256, mehrfach unabhängige
gleichzeitige Prozesse, Reparse-/Ancestor-Sicherung, Beleglebenszyklus,
Belegentdeckung, Nutzung von ausschließlich lesenden Befunden im
Produktions-UI und DOS/Win16 bleiben offen.

## Reproduktion

Lokaler GCC 14.2.0, Linux, strenges C89 mit UBSan:

```sh
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined \
    modern/platform/dms_activation_receipt.c modern/tests/test_activation_receipt.c \
    -o receipt-tests
./receipt-tests
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined \
    modern/platform/dms_activation_sequence.c modern/tests/test_activation_sequence.c \
    -o activation-tests
./activation-tests
```

Lokal ausgeführt: Codec 2922/2922, Modell 966/966. Der Codec prüft
alle 2560 Einzelbitverfälschungen, 320 Verkürzungen, Überlänge,
unabhängige CRC-Vektoren einschließlich semantisch ungültiger
Belege mit korrekter CRC, kanonische Darstellung und Objektzuordnung.
Der LP64-spezifische Überlauf-Test entfällt bei 32-Bit unsigned long.
Native MSVC-/Prozessabbruchtests laufen separat in
[modern-win32.yml](../../.github/workflows/modern-win32.yml).
Die erste CI scheiterte beim Verknüpfen von bcrypt.lib, weil /TC
die Bibliothek als Quelldatei interpretierte; korrigiert durch
/link bcrypt.lib. Der
[zweite CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49942444671)
am Code-Commit c6bb5d0e387c7ffba4f42065dae912791288e580 bestand
auf GCC/Linux 2922/2922 Codec- und 966/966 Modellprüfungen,
auf MSVC/x86 2921/2921 Codec-, 966/966 Modell-, 74/74
Lesekontext- und 201/201 native Aktivierungsprüfungen.
Alle zehn Prozessversuchsmodi lieferten exakt den erwarteten Zustand
(2, 3, 4, 5, 0, 1, 5, 0, 0, 2 gemäß DmsRecoveryState).
Die beiden Fremddateien blieben erhalten; vorhandener Beleg und
blockiertes Dateiobjekt führten zur vorgesehenen Verweigerung.
Die native Suite enthält die 133 Prüfungen aus PR #199 und
68 neue Prüfungen. Der separate
[Open-Watcom-Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49942444654)
war ebenfalls erfolgreich; er führt den modernen CNG-Prozessversuch
nicht aus. Keine privaten Daten benötigt.

Microsoft-Referenzen: [FlushFileBuffers](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-flushfilebuffers),
[TerminateProcess](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-terminateprocess),
[CNG Hashing](https://learn.microsoft.com/en-us/windows/win32/seccng/creating-a-hash-with-cng).

**Fortsetzung:** [Schema 2](D1_ACTIVATION_RECEIPT_V2.md) ergänzt die
kanonische unabhängige Save-Absicht bzw. Restore-Quellbindung. Der
vorliegende Schema-1-Codec bleibt unverändert interpretierbar; keine
automatische Hochstufung bestehender Belege.
