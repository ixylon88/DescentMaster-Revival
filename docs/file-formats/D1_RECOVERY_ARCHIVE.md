# Archivierung des Recovery-Intents (experimentell)

Teil von Issue #54, setzt [PR #200s Intent-Schema](D1_ACTIVATION_RECEIPT.md)
und [PR #201s Recovery-Review](D1_RECOVERY_REVIEW.md) fort.
Keine Änderung des DGSS- oder Receipt-Wire-Formats und keine
Produktions-Schreibfreigabe. Das Schema bleibt genau 320 Byte lang.

## Welche Endzustände sind archivierbar?

O = ursprüngliches, S = vorbereitetes, X = anderes Objekt,
– = beobachtet abwesend. Zuordnung per belegtem Dateitupel.

| Slot | Backup | Temp | Archivangebot |
|---|---|---|---|
| O | – | S | Abbruch/Original beibehalten; Stage bleibt als Artefakt |
| S | O | – | Ergebnis/Stage beibehalten; Original bleibt im Backup |
| – | O | S | keines: erst Rückführung prüfen |
| X | O | S | keines: fremde Datei bewahren |
| unbekannt, falscher Beleg oder sonstige Kombination | | | keines |

Auch die beiden ersten Zeilen sind nur **Kandidaten**. Eine
separate fachliche Validierung der tatsächlich gehaltenen
Terminaldateien und der benötigten Ressourcen muss erfolgreich
sein. Der Review darf sie nicht allein aus der plausiblen
Namenszuordnung ableiten. Die experimentelle Schnittstelle
transportiert hierfür ausdrücklich eine externe Validierungsbeobachtung,
keinen Beweis und keine Capability. Sie wird nach dem Dialog
erneut ermittelt. Die native Probe validiert lediglich ihre
eigens erzeugten Ein-Byte-Objekte; eine vollständige Recovery-
Validierung mit DGSS/HOG/PIG ist noch nicht integriert.
Der [anschließende separate Paar-Diagnostikschritt](D1_RECOVERY_VALIDATION.md)
prüft echte DGSS-Kandidaten und Ressourcen; er erzeugt noch keinen
DMS_ARCHIVE_VALIDATED-Befund und ändert die Archivierungsprobe nicht.

## Archivname und ein einziges Move-Objekt

Der aktive Leaf `DMSRCV.BIN` wird im selben ausgewählten
Verzeichnis per handle-gebundenem **No-Replace-Rename** in
einen per Nummer bestimmten 8.3-Leaf umbenannt:

`DMSR0000.RCV` bis `DMSR9999.RCV`.

Die vier Ziffern sind eine lokale, endliche Namenskonvention,
kein Zeitstempel, keine globale Transaktions-ID.
Der C89-Namensgenerator erzeugt genau einen Namen für
\(0\le n<10000\). Ungültige Nummeren verändern den Ausgabepuffer
nicht. Der Aufrufer wählt und prüft eine konkrete Nummer; kein
globale Suche, kein automatischer Retry mit einer anderen Nummer,
kein Überlauf und keine Wiederverwendung durch Überschreiben.
Der Zielname muss beobachtet abwesend sein und darf nicht
ASCII-case-insensitiv einem der drei belegten Objekt-Leaves
entsprechen. Native Aliase und Vorfahrenbindung bleiben separat
zu prüfen. Belegte, unzugängliche oder unbekannte Ziele sperren
dieses Angebot; bei ausgeschöpftem Namensraum wird gehalten.

Einzig der Beleg ist Move-Operand. Original, Stage und Backup
werden weder umbenannt noch gelöscht. Es wird kein zweiter
Beleg geschrieben, kein Byte des alten Belegs geändert und
kein Copy/Delete-Fenster eingeführt. Der Archivname allein
bescheinigt weder Authentizität noch den historischen Ausgang
eines Vorgangs. Der unveränderte Intent bewahrt die beabsichtigte
Rotation und die früher beobachteten Identitäten; eine spätere
Änderung der Spielstanddateien kann die endgültige historische
Zuordnung unentscheidbar machen.

## Vorschau, Bestätigung und Endbefund

Die aus PR #201 bekannte Evidenz \(E\) wird nun um die konkrete
Nummer \(n\), Beobachtung der Zielabsenz \(A\) und separate
Validierungsbeobachtung \(V\) ergänzt.

\[
F=(E,n,A,V),\quad
\text{MATCHED}\iff \text{gewählter Endzustand passt}
\land F_0=F_1\land A=\text{abwesend}\land V=\text{validiert}.
\]

Der Benutzer bestätigt ausdrücklich **Original beibehalten**
oder **Stage beibehalten** entsprechend der angezeigten
Terminalzuordnung, oder bricht ab. Eine andere Nummer, ein
ausgetauschter Beleg, geänderte Dateien oder entfallene
Validierung machen die Bestätigung STALE. Beide Recovery-
Modelle verwenden denselben Vergleich der vollständig
bekannten Belege, Datei-IDs, Größen und Inhalte; keine
Strukturpadding-Vergleiche und kein Match unbekannter Beobachtungen.

MATCHED alleine ist kein Move-Recht. Der Adapter hält die
frischen Datenhandles, den verankerten Verzeichniskontext
und den Beleg-Handle mit DELETE-Zugriff (als Rename-Recht).
Der Move darf nur den ausgewählten freien Namen betreffen.
Eine zwischen Bestätigung und Rename auftretende Belegung
muss durch die native No-Replace-Operation abgefangen werden.

Der anschließende Endbefund prüft, dass:

- die archivierte Datei am ausgewählten Leaf dieselbe Beleg-ID
  und exakt dieselben 320 Bytes wie zuvor besitzt;
- alle drei Spielstand-Namensbeobachtungen einschließlich
  der beiden vorhandenen Dateiobjekte unverändert sind;
- der aktive Receipt-Leaf beobachtet abwesend ist;
- die Verzeichnis-ID weiterhin übereinstimmt.

Ist der aktive Name inzwischen wieder belegt oder nicht lesbar,
oder fehlt der Archivbeleg, wird kein abgeschlossener Endbefund
gemeldet. Auch ein erfolgreicher Endbefund ist nur eine
Momentaufnahme; er autorisiert keine neue Transaktion. Diese
benötigt erneut ihren vollständigen Validierungs- und
CREATE_NEW-Vertrag. Kein implizites Löschen verwaister Artefakte,
keine automatischen Rückversuche, keine Zusage zur Persistenz
bei Stromausfall oder zur Authentizität des Belegs.

## Native synthetische Probe

Der vorhandene Kindprozess endet abrupt an der gewählten Grenze
der ursprünglichen Aktivierung. Der getrennte Elternprozess
ermittelt zwei unabhängige Beobachtungen, simuliert die
ausdrückliche Entscheidung und öffnet für den zweiten Versuch
den Receipt-Handle mit DELETE. Ein einziger gemeinsamer
No-Replace-Helper rotiert wahlweise gehaltene Spielstandobjekte
(ältere Probe) oder den gehaltenen Receipt (diese Probe).

| Modus | Fall |
|---:|---|
| 0 | Original im Slot; bestätigte Archivierung |
| 1 | Stage im Slot; bestätigte Archivierung |
| 2 | Rename-Lücke; kein Angebot |
| 3 | Abbrechen |
| 4 | Archivziel schon belegt |
| 5 | Archivziel während Dialog belegt |
| 6 | Archivziel nach MATCHED unmittelbar vor Rename belegt |
| 7 | Beleg während Dialog durch identische Bytes mit anderer ID ersetzt |
| 8 | unabhängige Validierung nicht erteilt |
| 9 | neuer aktiver Leaf nach erfolgreichem Archiv-Rename: Abschluss gehalten |
| 10 | Archivziel wird exklusiv durch anderen Öffner blockiert |

Die Probe arbeitet ausschließlich mit festen synthetischen
Leaves und eigenen temporären Verzeichnissen. Erfolgreiche
Fälle halten beide Spielstandkopien, die Beleg-ID und Belegbytes
unverändert. Kollisionen lassen die fremde Datei unverändert.
Es wird kein Stromausfall und **kein Prozessabbruch während
der Archivierungsoperation selbst** simuliert; die vorherigen
Prozessabbruchgrenzen werden erneut durchlaufen. Das tatsächliche
Verhalten weiterer Dateisysteme und die dauerhafte Reihenfolge
der Namespace-Metadaten sind offen.

## Reproduktion

Linux GCC 14.2.0, strenges C89 mit UBSan:

```sh
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined \
    modern/platform/dms_activation_sequence.c modern/platform/dms_activation_receipt.c \
    modern/platform/dms_recovery_review.c modern/platform/dms_recovery_archive.c \
    modern/tests/test_recovery_archive.c -o recovery-archive-tests
./recovery-archive-tests
```

Lokal ausgeführt: 16034/16034 Archivmodellprüfungen.
Darunter sämtliche 10000 kanonischen Archivnamen und für beide
Operationen (Save/Restore) alle 125 Namensbeobachtungen
kombiniert mit zwei Validierungszuständen und drei Zielbefunden
(1500 Kombinationen); je Kombination Angebot, beide ausdrücklichen
Entscheidungen und Abbrechen. Weitere Tests betreffen Namensraum,
Alias, veränderte Evidenz und Endbefund.
Erneut lokal ausgeführt: 1289/1289 Recovery-Review-, 2922/2922
Receipt-Codec- und 966/966 Aktivierungsmodellprüfungen.
Native Tests und vollständige CI in
[modern-win32.yml](../../.github/workflows/modern-win32.yml).
Der [CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50010136968)
(Code-Commit 291e20b4f289ef6a5382b852e93e7a532cf1bee0) bestand auf
GCC/Linux 16034/16034 Archiv-, 1289/1289 Review-, 2922/2922
Codec- und 966/966 Aktivierungsmodellprüfungen; auf MSVC/x86
16034/16034 Archiv-, 1289/1289 Review-, 2921/2921 Codec-,
966/966 Modell-, 74/74 Lesekontext- und 401/401 native
Aktivierungsprüfungen (121 neu gegenüber PR #201).
Die elf Archivmodi 0–10 ergaben erwartungsgemäß die
Bestätigungscodes 3, 3, 1, 0, 1, 2, 3, 2, 1, 3, 1.
Dabei gelang der native Rename in den Modi 0, 1 und 9;
im letzten Fall verweigerte der Endbefund wegen der absichtlich
neu belegten aktiven Datei den Abschluss. Modus 6 erhielt zwar
MATCHED, doch die native Operation verweigerte den Rename
mit Win32-Fehler 183; der bisherige Intent, beide Spielstandobjekte
und der fremde Archivname blieben erhalten. Alle anderen
HOLD-/Abbruchfälle versuchten keinen Rename. Der
[Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50010137201)
war ebenfalls erfolgreich (ohne moderne native Prozessprobe).
Keine echten Spielstände oder Produktions-Archivierungen geprüft.
Quellen: [Archivmodell](../../modern/platform/dms_recovery_archive.c),
[gemeinsamer Evidenzvergleich](../../modern/platform/dms_recovery_review.c),
[Archivtests](../../modern/tests/test_recovery_archive.c),
[nativer Versuch](../../modern/tests/test_activation_win32.c).
