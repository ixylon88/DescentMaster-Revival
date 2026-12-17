# Recovery-Entdeckung, Anzeige und bestätigte Rückführung (experimentell)

Ergänzt [Intent-Schema 1](D1_ACTIVATION_RECEIPT.md) und
[Handoff](D1_ACTIVATION_HANDOFF.md) für Issue #54. Keine Änderung des
DGSS-Formats, keine Schreibfreigabe, keine Integration in den Editor.
Der Test verwendet ausschließlich selbst erzeugte Ein-Byte-Dateien.

## Ein ausstehender Intent pro Verzeichnis

Als experimentelle Konvention wird genau ein fester, 8.3-kompatibler
Leaf `DMSRCV.BIN` je ausdrücklich ausgewähltem Save-Verzeichnis
reserviert. PR #200 verwendete im synthetischen Versuch noch
`receipt.bin`; das Schema bleibt unverändert. Es wird weder die
Festplatte noch ein fremdes Verzeichnis nach Belegen durchsucht.
Beim Editorstart ist erst nach Auflösung eines zulässigen
Installations-/Save-Verzeichnisses eine solche Prüfung sinnvoll;
bei Wechsel des Verzeichnisses und vor einer neuen Transaktion
muss sie erneut erfolgen. Ein vorhandener Intent wird nicht ersetzt.
Der View-Adapter darf keinerlei UI-Text oder Pfade aus ungeprüften
Receipt-Bytes ableiten.

| Feststellung | Anzeige/Vorschlag |
|---|---|
| Verzeichnis nicht verifiziert | HOLD; keine Interpretation |
| Receipt-Leaf beobachtet abwesend | Kein Intent beobachtet; **keine** Schreibfreigabe |
| Receipt-Leaf unzugänglich, nicht gewöhnlich, mehrverlinkt, ID unplausibel | HOLD; nicht mit Absenz verwechseln |
| falsche Länge, CRC, Schema oder Semantik | HOLD; Beleg unverändert bewahren |
| andere Verzeichnis-ID | HOLD; Beleg gehört nicht zum aktuellen Kontext |
| gültiger Beleg im beobachteten Verzeichnis | Klassifikator aus PR #199/#200 anwenden |

Der Review prüft die separate Datei-ID des Belegs: kein Alias
des Verzeichnisses oder der beiden belegten Dateien, gleiches Volume.
Die drei im Beleg genannten Leaves dürfen nicht (auch nicht unter
anderer ASCII-Groß-/Kleinschreibung) mit dem reservierten Leaf
kollidieren. Native 8.3-/Unicode-Alias- und Ancestor-Prüfung
bleibt ein eigener Produktionsauftrag. Nicht gefundener Beleg ist
eine Momentaufnahme: Ein vorher verlorener Beleg oder eine verwaiste
Stage lässt sich daraus nicht ausschließen.

## Zustandsanzeige und einziges Kandidatenangebot

O = ursprüngliches Objekt, S = validierte Stage des früheren
Vorgangs, X = anderes Objekt, – = beobachtet abwesend.
Diese Buchstaben sind Objektzuordnungen anhand ID, Größe und
SHA-256, keine Rückkehr zur Formatvalidierung allein aufgrund eines Namens.

| Slot | Backup | Temp | Anzeige | Kandidatenangebot |
|---|---|---|---|---|
| O | – | S | Original im Slot; Intent noch vorhanden | keines |
| – | O | S | Aktivierung unterbrochen | **Original zum leeren Slot zurückführen** |
| S | O | – | Stage im Slot; Intent noch vorhanden | keines |
| X | O | S | fremder Slot; nicht überschreiben | keines |
| unbekannt, uneindeutig, sonstige Kombination | | | HOLD | keines |

Diese bewusst enge erste Recovery-Policy bietet weder Vervollständigen
der früheren Bearbeitung noch Restore von einem anderen Backup an.
Sie verwirft keine Stage, entfernt keinen Beleg und akzeptiert
keinen Endzustand automatisch. Der nächste separate Schritt ist
die eindeutige Aufbewahrung/Archivierung des unveränderlichen Belegs
nach entsprechender fachlicher Terminalprüfung; erst dann kann der
reservierte Leaf wieder frei werden. Kein automatisches Löschen.

## Bestätigung ist keine bloße Zustandsnummer

Der Dialog erhält eine beobachtete Kopie \(E_0\), keine
umbenennenden Handles. Nach der ausdrücklich bestätigten Aktion
muss der Adapter \(E_1\) neu beobachten und die dazugehörigen
Handles bis nach der Aktion offen halten. Bei Abbrechen wird nie
ein Move-Kandidat freigegeben. Bei Änderungen ist die Bestätigung
verbraucht; neu anzeigen und erneut bestätigen.

\[
E=(D,R,W,O_0,O_1,O_2)
\]

mit Verzeichnis-ID \(D\), Beleg-Datei-ID \(R\), den vollständigen
kanonischen 320 Belegbytes \(W\) und den drei frischen
Namens-/Objektbeobachtungen \(O_i\). Für anwesende Objekte
vergleichen wir dabei Volume, Dateiindex, Länge und SHA-256,
nicht die Speicherrepräsentation von C-Strukturen. Bei beobachteter
Absenz gibt es kein Objekt-Tupel. Die Identität des Belegs ist
ausdrücklich separat von seinem Inhalt.

\[
\operatorname{Matched}\iff
\text{explizit ReturnOriginal}\land
\text{Angebot}(E_0)=\text{Angebot}(E_1)=\text{ReturnOriginal}
\land E_0=E_1.
\]

Der C89-Review ist ein reines Modell. MATCHED besagt nur,
dass die bestätigte Auswahl noch zu der erneut beobachteten Evidenz
passt. Der Vergleich verweigert auch denselben Snapshot-Zeiger
als angeblich neue Beobachtung; verschiedene Adressen beweisen
natürlich kein tatsächliches erneutes Datei-I/O. Die produktive
Schnittstelle muss die frischen Belege und gehaltenen Handles
vertrauenswürdig koppeln, alle nötigen Originalspielressourcen
und die konkrete Rückführung unabhängig validieren, die gesamte
Verzeichnisbindung absichern und den einzigen möglichen Move
handle-gebunden und **no replace** ausführen. Sollte nach der
erneuten Prüfung ein fremder Slot auftauchen, muss die native
Operation selbst das Überschreiben verweigern.

## Nativer synthetischer Versuch

PR #200s Prozessprobe wird weiterverwendet. Das Kind endet abrupt
nach dem ersten Rename. Der getrennte Beobachter hält den
Verzeichnishandle, liest den festen Receipt-Leaf und die drei
ausschließlich synthetischen Objekt-Leaves exklusiv und schließt
die Datenhandles vor der modellierten Benutzerauswahl. Für die
erneute Beobachtung wird ein neuer Satz Handles geöffnet; der
Backup-Handle erhält DELETE für den begrenzten Test-Move.
Bei bestätigter, identischer Evidenz werden O und S nochmals
als genau ein Byte und anhand ihrer Namen/IDs geprüft und das
Original per dem in PR #198 getesteten No-Replace-Verfahren
zum freien Slot zurückgeführt. Kein Stage- oder Beleg-Cleanup.
Alle Artefakte werden erst am Ende vom Test in seinem eigenen
temporären Verzeichnis entfernt. Keine echten Save-Pfade zugelassen.

| Modus | Ereignis | Erwartung |
|---:|---|---|
| 0 | Abbrechen | CANCELLED, keine Umbenennung |
| 1 | explizit bestätigen, frische Evidenz identisch | MATCHED; O → Slot; S und Beleg bleiben |
| 2 | fremder Slot zwischen Anzeige und Bestätigung | STALE; X bewahren |
| 3 | Beleg durch Datei mit exakt denselben Bytes ersetzt | STALE trotz erneut sichtbarem Angebot |
| 4 | Backup-Inhalt bei gleicher ID geändert | STALE; UNRESOLVED |
| 5 | fremder Slot erst nach MATCHED vor Move | No-Replace verweigert; O, S, X, Beleg bleiben |
| 6 | kein Intent vorhanden | NO_RECEIPT, keine Aktion, keine verwaiste Stage löschen |
| 7 | Receipt-Handle durch anderen Öffner blockiert | RECEIPT_UNREADABLE, kein Angebot |

Der dritte Fall hält den verdrängten Beleg unter einem separaten
synthetischen Namen weiter am Leben, damit seine ID nicht
unmittelbar wiederverwendet werden kann. Alle Fälle mit vorhandener
und nicht blockierter Receipt-Datei lesen nach der Bestätigung/
dem Move erneut; Beleg-ID und Bytes müssen unverändert bleiben.
Die bisherigen zehn Prozessversuchsmodi werden mit dem neuen Review
erneut ausgeführt. Die fachliche Validierung vollständiger DGSS-Dateien
und Ressourcen während Recovery, Dateisystem-/Legacy-Kompatibilität,
allgemeines Streaming-Hashing, Produktions-UI, sichere externe
Verzeichnisbindung, Receipt-Archivierung und Stromausfälle bleiben offen.

## Reproduktion

Linux GCC 14.2.0, C89, UBSan:

```sh
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined \
    modern/platform/dms_activation_sequence.c modern/platform/dms_activation_receipt.c \
    modern/platform/dms_recovery_review.c modern/tests/test_recovery_review.c \
    -o recovery-review-tests
./recovery-review-tests
```

Lokal ausgeführt: 1289/1289 Review-Prüfungen, 2922/2922 Codec-
und 966/966 Zustandsmodellprüfungen. Für Save und Restore
werden je alle \(5^3=125\) Kombinationen der Namensbeobachtungen
gegen die unabhängige Erwartungstabelle geprüft, inklusive
Bestätigen, Abbrechen und geänderter Evidenz. Zusätzliche Tests:
verwechselte Verzeichnis-/Beleg-ID, reservierte Namen, Byte- und
ID-Substitution und Wiederverwendung des angezeigten Snapshot.
CI: [modern-win32.yml](../../.github/workflows/modern-win32.yml)
führt den C89-Review und den nativen synthetischen Versuch auf
Windows aus. Der erste Lauf bestand die Modellprüfungen, scheiterte
aber an einem Zeilenumbruch in der neuen nativen printf-Anweisung.
Der [zweite CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49949157337)
(Code-Commit 89a6ad53eae936468ea9e31f72ce7302b104307f) bestand auf
GCC/Linux 1289/1289 Review-, 2922/2922 Codec- und 966/966
Modellprüfungen; auf MSVC/x86 1289/1289 Review-, 2921/2921 Codec-,
966/966 Modell-, 74/74 Lesekontext- und 280/280 native
Aktivierungsprüfungen (79 neu gegenüber PR #200). Die zehn
früheren Restart-Modi ergaben erneut die erwarteten Zustände.
Die sechs Bestätigungsmodi 0–5 ergaben die Codes 0, 3, 2, 2, 2, 3
(CANCELLED, MATCHED, dreimal STALE, MATCHED). Im letzten Fall
verweigerte die tatsächliche No-Replace-Operation den Move
mit Win32-Fehler 183; Original und Stage blieben an ihren
bisherigen Namen, der fremde Slot blieb erhalten. Im erfolgreichen
Modus 1 wurde O nativ in den leeren Slot zurückgeführt; S und
Intent blieben erhalten. Auch Modus 6 (kein Intent) und 7
(blockierter Beleg) bestanden die separaten Discovery-Prüfungen.
Der [Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49949157347)
war erfolgreich; er führt die moderne CNG-Probe nicht aus.
Keine Originalspieldaten oder echten Recovery-Vorgänge geprüft.
Quellen:
[dms_recovery_review.c](../../modern/platform/dms_recovery_review.c),
[test_recovery_review.c](../../modern/tests/test_recovery_review.c),
[test_activation_win32.c](../../modern/tests/test_activation_win32.c).
