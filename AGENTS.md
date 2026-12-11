# Für jede Arbeit an DescentMaster-Revival

Lies bei einem neuen Chat oder Checkout zuerst die
[Projektübergabe](docs/project-handoff.md), die relevanten Formatdokumente
und das zugehörige Issue. Prüfe den aktuellen Stand von `dev` und offenen
PRs; ältere Chat-Aussagen sind kein Ersatz für den tatsächlichen Stand.

## Reproduzierbare Arbeit

Pflege **alle selbst geschriebenen Skripte und Hilfsprogramme**, die du
lokal für dieses Projekt einsetzt, im selben PR wie die zugehörige Arbeit.
Das gilt auch für einmalige Untersuchungen, Checkout-/Testvorbereitung,
Archiv- und Paketprüfungen, Mutationen, private Referenztests und
Diagnoseprogramme. Führe sie möglichst aus dem Checkout aus. Wenn eine
temporäre Kopie nötig ist, übernimm Änderungen vor der Übergabe.
Parametrisiere Eingabepfade; keine persönlichen Dateinamen, absoluten
Arbeitsverzeichnisse oder geschützten Spieldaten im Repository.

Dokumentiere Voraussetzungen, Werkzeugversionen, Bezugsquellen,
Prüfsummen (soweit verfügbar), Aufrufe und erwartete Ergebnisse in der
[Werkzeuganleitung](modern/tools/README.md) beziehungsweise der passenden
Bau-/Formatdokumentation. Bei einmaligen Shell-/Python-Befehlen muss die
reproduzierbare Fassung erhalten bleiben. Vermeide redundante Werkzeuge;
wenn ein neuer allgemeiner Helfer einen alten ersetzt, dokumentiere die
Zuordnung und teste den Ersatz.

**Vor jeder Übergabe** vergleiche die tatsächlich benutzten Fassungen mit
dem aktuellen PR-Commit auf GitHub (z. B. Git-Blob-IDs). Überprüfe die
lokalen Testresultate und die CI separat; behaupte nur tatsächlich
ausgeführte Tests. Kennzeichne fehlende frühere Arbeitsdateien, nicht
reproduzierbare Ad-hoc-Prüfungen, ungeprüfte Varianten und ausstehende
Integration ausdrücklich. Ein neuer Checkout mit separat bereitgestellten
privaten Referenzdaten soll denselben Ablauf ermöglichen.

## Architektur und Datensicherheit

- Die unabhängige Implementierung verwendet einen gemeinsamen,
  portablen ANSI-C89-Kern für die vorgesehenen DOS-, Win16- und Win32-
  Frontends. Halte UI, Formatlogik und Dateisystemoperationen getrennt;
  bevorzuge kleine gemeinsame Abstraktionen und begrenzten Speicherbedarf.
- Erkennung, lesbare Vorschau, vollständige Validierung und Schreibfreigabe
  sind getrennte Zustände. Kein Raten bei mehrdeutiger Formatidentität.
  Keine implizite Ersatzinterpretation beschädigter oder unbekannter Daten.
- Vor jeder Änderung: tatsächliche Eingabedatei vollständig validieren,
  geplante Byteänderungen unabhängig prüfen, tatsächlich geschriebene
  temporäre Datei erneut vollständig validieren und erst dann aktivieren.
  Gilt auch für Export/Kopie und Restore. Bei Fehler Original bewahren.
- Verwende passende Originalspielressourcen als unabhängige Referenz.
  Fehlende, beschädigte oder nicht unterstützte Level-/HOG-/PIG-Dateien
  führen zu gesperrter Bearbeitung mit konkreter Diagnose; keine stillen
  Fallbacks bei beschädigten höher priorisierten Ressourcen. Prüfe aktive
  Referenzen und respektiere legitime Sentinels und unbenutzte Felder.
- Teste positive und negative Fälle, echte Originaldaten und abschließend
  bearbeitete Kopien im Originalspiel. Dokumentiere den jeweiligen
  Testumfang. Keine Kompatibilitätszusage allein anhand eines Headers.
- Originalspielassets, private Spielstände, proprietäre ausführbare
  Dateien und rechtlich ungeklärte Rekonstruktionen nicht in den
  unabhängigen Quelltextbestand übernehmen.

Arbeite über PRs gegen `dev`, nicht direkt auf geschützten Branches.
Aktualisiere die Projektübergabe bei relevanten Architektur-, Status- oder
Werkzeugänderungen. Die vorstehenden Sicherheitsziele beschreiben auch
noch offene Arbeiten; sie sind keine Aussage, dass der aktuelle Editor
bereits alle Schreibpfade vollständig absichert.
