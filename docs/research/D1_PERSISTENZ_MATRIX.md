# Was muss eine wiederhergestellte Mine wissen?

Zusammenführung der Forschung bis [PR #311](D1_SPIELERZUSTAND_UND_RESTORE.md).
Die [technische Auswertung](../file-formats/D1_PERSISTENCE_CONSOLIDATION.md)
und die [vollständige Matrix](../file-formats/D1_PERSISTENCE_MATRIX.md)
sind über eine maschinenlesbare [TSV-Quelle](../file-formats/D1_PERSISTENCE_MATRIX.tsv)
und einen unabhängigen Prüfer verbunden. Es handelt sich um 86
Zustandsgruppen aus 13 Eigentümerdomänen. Diese Gruppen sind **keine**
86 Speicherblöcke oder vollständige Liste jedes C/C++-Members.

## 1. Was ein logischer DIFF leisten müsste

![Speichern und Fortsetzen als logischer Unterschied zur geprüften Levelbasis](figures/d1-logical-diff-continuation.svg)

Man lädt dieselbe geprüfte Mission und dieselben konkreten
Spieldaten mit demselben Regelstand. Gegen diese Basis werden nur
logische Unterschiede ermittelt: ein aufgesammelter Schlüssel
wird als entfernt markiert, ein freigesetzter Gegenstand erhält
seine eigene Identität, die geänderte Tür ihren Zustand und
ihre noch ausstehende Bewegung. Auch die Reihenfolge der kommenden
Entscheidungen zählt. Nach dem Wiederaufbau müssen bei gleichen
zulässigen Eingaben und Beobachtungen die weiteren Spielentscheidungen
übereinstimmen, nicht bloß das Bild direkt nach dem Laden.

Der DOS-Stand v7 schreibt beispielsweise den Spielerdatensatz und
die Objektliste, aber nicht die gesamte Geschichte des Allokators,
der Zielsuche oder der ausstehenden Waffenaktionen. Er kann sogar
bereits beim Speichern den Morph- und Renderzustand verändern.

| Klasse | Anzahl Gruppen | Bedeutung für den geplanten Win64-DIFF |
| --- | ---: | --- |
| Basis | 1 | Tatsächliche Ressourcen und Regeln verifizieren |
| Erhalten | 65 | Logische Zustände/Identitäten/Ordnung berücksichtigen |
| Ableitbar (Kandidat) | 6 | Nur weglassen, wenn die nächste Entscheidung gleich bleibt |
| Extern / Metadaten | 8 | Nicht mit dem eigentlichen Laufzeitzustand vermengen |
| Zulassungsgrenze | 3 | Nicht unterstützte Phase ausdrücklich abweisen |
| Offene Entscheidung | 3 | Ein explizites Verhalten für Feedback festlegen |

Diese Verteilung ist eine **vorläufige Forschungsentscheidung**.
Insbesondere sind die sechs Ableitungskandidaten keine sechs bereits
bewiesenen sicheren Einsparungen.

## 2. Die historische Zuordnung

46 direkte Schreibstellen des normalen v7-Writers (einschließlich der
beiden Thumbnail-Alternativen) und 18 des AI-Writers sind eindeutig
in der Matrix erfasst. Eine Schreibstelle kann ein ganzes Array
oder eine gepackte Struktur schreiben: Dies ist keine Vollständigkeit
pro Byte oder pro Laufzeitpfad. Die Detailreferenzen behalten ihre
Gültigkeitsbedingungen. Der Prüfer kann die Originalquellen optional
anhand exakter Git-Blob-IDs verifizieren.

Beispiele:

- Die gespeicherten next/prev-Links werden beim historischen
  Wiederherstellen rekonstruiert. Dieselbe Menge von Objekten muss
  nicht dieselbe Reihenfolge ergeben.
- Die gespeicherten KI-Pfadpunkte enthalten nicht den vollständigen
  Allokationszustand. Ein späterer Pfadaufbau ist ein eigener Test.
- Der Trümmerzähler kann im modernen Modell aus belegten Objekten
  ableitbar sein, auch wenn sie bereits zur Löschung markiert sind.
  Entscheidend ist die nächste Zulassung neuer Trümmer.
- Eine gespeicherte Seitentextur belegt nicht, welche Animation und
  welche Aktion noch aussteht.
- Die zuletzt veröffentlichten Homing-Kandidaten und die Menge der
  tatsächlich gezeichneten Roboter sind verschiedene logische
  Beobachtungen; ein Vorschaubild darf sie nicht ersetzen.
- Ein alter Punktehinweis ist kein Punktestand, ein zurückgegebener
  Soundbericht kein noch ausstehendes Spielereignis, ein Seed kein
  aktueller Zufallszustand.

Die Matrix verknüpft diese bekannten Fälle mit ihren bisherigen
Quellen und den ursprünglichen Audit- und Bug-Issues. Es wurden
keine neuen eigenständigen DOS-Fehler geltend gemacht.

## 3. Abhängigkeiten im Wiederaufbau

![Wiederaufbau in geprüftem Kandidaten vor Freigabe des nächsten Ticks](figures/d1-logical-restore-stages.svg)

Die fachlichen Voraussetzungen werden als azyklische Abhängigkeiten
zwischen Zustandsgruppen erfasst. Das heißt nicht, dass die
Objektbeziehungen selbst keine Zyklen haben dürfen: Es müssen zuerst
sämtliche Eigentümer und Identitäten existieren, bevor erlaubte
Referenzen gebunden werden. Erst danach lassen sich abhängige Werte
ableiten. Der laufende Zustand und der letzte gute Spielstand bleiben
bis zur erfolgreichen Kandidatenprüfung unangetastet.

## 4. Validierung und nächste Forschungsaufgabe

Der datenfreie [Prüfer](../../modern/tools/verify_d1_persistence_matrix.py)
bestätigt die Zuordnung aller 64 Schreibstellen, die Gruppen- und
Quellenreferenzen, die Abhängigkeiten, die deterministisch erzeugte
Markdown-Ansicht und elf absichtlich fehlerhafte Katalogmutationen.
Die abstrakten Gegenbeispiele illustrieren explizite Entfernung und
Identitätswechsel, unterschiedliche Trefferbindung bei gleicher
Sortiermenge, ausstehende gegenüber verbrauchten Aktionen,
Tick-Arithmetik und Zufallszustände.

Die Gegenüberstellung ist mit dem aktuellen
[Win64-Speicherplan #177](https://github.com/ixylon88/Descent-Win64/issues/177)
abgeglichen. Die 15 kontrollierten Versuchsgruppen sind in der
[Matrix](../file-formats/D1_PERSISTENCE_MATRIX.md#deferred-witness-families)
gebündelt und bleiben unter
[Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
offen. Keine neue Originalspielausführung, native Serializer-Tests
oder Editor-Schreibfreigabe. Als nächster Schritt sollte die
Zulassungs- und Vergleichsmethodik für den ersten wiederhergestellten
Tick konkretisiert werden, einschließlich stabiler Identitäten,
Vergleichsprojektionen, erlaubter Phasen und isoliertem Kandidaten.
