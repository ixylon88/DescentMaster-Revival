# Für jede Arbeit an DescentMaster-Revival

Lies bei einem neuen Chat oder Checkout zuerst die
[Fortsetzung des Forschungsberichts mit aktuellem Projektstatus](docs/research/DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md),
die relevanten Formatdokumente und das zugehörige Issue. Die bisherige
[Projektübergabe](docs/project-handoff.md) bleibt als historischer Stand erhalten.
Prüfe den aktuellen Stand von `dev` und offenen PRs; ältere Chat-Aussagen sind kein Ersatz für den tatsächlichen Stand.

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

## Fortlaufender bebilderter Forschungsbericht

Bewahre [Band 1 – Descent – Technik und Mathematik der Engine](docs/research/DESCENT_TECHNIK_UND_MATHEMATIK.md)
bis PR #158 vollständig und unverändert. Pflege ausschließlich die
[Fortsetzung ab PR #159](docs/research/DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md)
als fortlaufenden deutschsprachigen Bericht mit Projektstatus.
Bei **jedem technischen PR**, in dem neue technische Erkenntnisse, Mathematik, Architektur,
Messungen, Testergebnisse oder erklärende Abbildungen an den Nutzer
berichtet werden, ergänze den Bericht **im selben PR vor der Übergabe**.
Das gilt auch für nachträgliche Erkenntnisse in einem bereits offenen PR.
Verlinke die PR-Nummer, genaue Quellen, technische Detaildokumente und
reproduzierbare Tests. Unterscheide ausgeführte Tests, historische
Berichte, Modelle, Vermutungen und offene Punkte.

Bewahre erklärende Skizzen und Diagramme als eigenständige, lesbare
SVG-Dateien unter `docs/research/figures/` auf (relative Markdown-Links
mit Alt-Text). Nicht nur flüchtige Chat-Abbildungen oder Links verwenden.
Anschauliche, auch spielerische Überblicksabbildungen sollen den
intuitiven Einstieg ermöglichen; technische Diagramme erklären danach
die genaue Struktur, den Algorithmus oder die mathematische Regel.
Bei didaktischem Mehrwert beide Darstellungen bewahren und in dieser
Reihenfolge im Forschungsbericht anordnen, statt eine durch die andere
zu ersetzen. Übernimm die im Chat erklärenden Details vollständig
(z. B. gestrichelte, unerreichbare Knoten, Beschriftungen und Legenden).
Vergleiche die gespeicherten Abbildungen mit der vermittelten Aussage.
Keine privaten Spielstände, Originalassets oder persönlichen Daten
einbetten. Korrekturen früherer Befunde transparent vermerken, nicht
still überschreiben.

Übernimm nach Möglichkeit die klare Bildsprache der Chat-Skizzen in die
SVGs: abgerundete Kästen, eindeutige Pfeile, ausreichend Freiraum und
helle, kontrastreiche Farbflächen. Verwende Farben konsistent und
funktional (z. B. Grau für Daten oder übersprungene Pfade, Gelb für
Entscheidungen, Grün für Prüfungen, Blau für Zuordnungen und Ergebnisse).
Entscheidungen als Rauten und übersprungene Pfade gestrichelt darstellen,
wenn dies die Aussage verdeutlicht. Bewahre die präzisen fachlichen
Beschriftungen und den erklärenden Berichtstext; Farbe allein darf
keine Bedeutung tragen. Die Eclip-Abbildungen dienen als Stilbeispiele. Die technischen Formatdokumente bleiben die
autoritative Detailreferenz; der Bericht ergänzt sie als verständliche,
chronologische Darstellung. Bei reinen nichttechnischen Änderungen
genügt ein Vermerk, falls kein neuer Forschungsbefund entsteht.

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
Aktualisiere den Projektstatus in der Fortsetzung bei relevanten
Architektur-, Status- oder Werkzeugänderungen; keine zweite Chronik in
der historischen Projektübergabe. Die vorstehenden Sicherheitsziele
beschreiben auch noch offene Arbeiten; sie sind keine Aussage, dass der aktuelle Editor
bereits alle Schreibpfade vollständig absichert.
