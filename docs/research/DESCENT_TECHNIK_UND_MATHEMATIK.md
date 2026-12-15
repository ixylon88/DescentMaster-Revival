# Descent – Technik und Mathematik der Engine

Fortlaufender, bebilderter Forschungsbericht und Projektübergabe
für DescentMaster-Revival. Stand: 15. Dezember 2026.

## Archiv und Leseweg

Der vollständige historische Forschungsbericht bis PR #158 bleibt
im unveränderlichen Git-Stand vom 15. Dezember 2026 erhalten:
[Band 1 – vollständiger illustrierter Bericht bis PR #158](https://github.com/ixylon88/DescentMaster-Revival/blob/754c3216244aa9f788f8d172c514987877e185ec/docs/research/DESCENT_TECHNIK_UND_MATHEMATIK.md).
Auch die
[historische Projektübergabe bis PR #158](https://github.com/ixylon88/DescentMaster-Revival/blob/754c3216244aa9f788f8d172c514987877e185ec/docs/project-handoff.md)
bleibt vollständig abrufbar. Beide Links fixieren genau den
bisherigen Git-Inhalt, inklusive der relativen Links und Abbildungen
dieses Standes.

Ab PR #159 wird der Bericht hier zusammen mit dem aktuellen
Projektstatus weitergeführt. Alte Befunde sind historische Stände
und nicht zwangsläufig der heutige Stand. Die Formatdokumentation
bleibt die autoritative Detailreferenz für Quelltext, Mathematik,
Binärformat, Werkzeuge und reproduzierbare Prüfungen. Keine
doppelte chronologische Pflege in der Projektübergabe.

## Einstieg und aktueller Arbeitsstand

- [AGENTS.md](../../AGENTS.md): Arbeitsablauf, Datensicherheit und
  Reproduzierbarkeit.
- [Projektübersicht](../../README.md) und
  [unabhängiger ANSI-C89-Editor](../../modern/README.md):
  historisches VB3-Projekt, unabhängiger Nachfolger und vorgesehene
  Zielplattformen unterscheiden.
- [Formatdokumentation](../file-formats/README.md) und
  [Werkzeuge](../../modern/tools/README.md): autoritative
  Detailreferenzen, lokale Aufrufe und Grenzen.
- [Issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54):
  vollständige DGSS-v7-Validierung vor Schreibfreigabe.
- Vor der Fortsetzung GitHub-Stand von dev, offene PRs und CI prüfen.
  Die geplante vollständige Validierung ist keine bereits erteilte
  Schreibfreigabe. Keine Aussage über ungetestete Originalspiel-,
  DOS- oder Win16-Laufzeitkompatibilität.

## Band 2 – Fortsetzung ab PR #159

### PR #159 – Nichtpolygonale Explosionsziele und physische Roboterslots

[PR #159](https://github.com/ixylon88/DescentMaster-Revival/pull/159) ·
[Formatdokument](../file-formats/D1_EXPLOSION_TARGET_UNION.md) ·
[Reproduktion](../../modern/tools/D1_EXPLOSION_TARGET_UNION.md).

![Modellwechsel im Render-Union](figures/d1-explosion-target-union.svg)

Ein nichtpolygonales Ziel kann ebenfalls den Zugriff auf die Dead-Tabelle
auslösen. Die Engine interpretiert anschließend dasselbe gespeicherte
Union-Feld gemäß dem aktiven Renderer. Die Prüfung unterscheidet den
aktuellen Zustand von einem möglichen Zustandswechsel; bei inaktivem
Union-Feld werden keine zusätzlichen Clip-Grenzen erfunden.

![Physische Robotertabelle und geplante Spawn-Stufe](figures/d1-explosion-spawn-robot-index.svg)

Beim aktiven Spawn wird die Robotertabelle unabhängig vom eigentlichen
Objekttyp adressiert. Die unsigned Objekt-ID i muss physisch in 0 bis
29 liegen. Für einen echten Roboter bleibt die zusätzliche Grenze
i < N (deklarierte Robotertypen) bestehen. Direktes Delete allein löst
diesen Zugriff nicht aus. Die Prüfung nutzt die vorhandene gezielte
Objektlesung; keine neue Schreibfreigabe.

Historischer Prüfbericht: 1.057.452 Vergleiche des Spawn-Index-Prädikats,
keine Abweichung. Keine tatsächlichen aktiven Explosionsstufen in den
damals geprüften Referenzspielständen. Details im verlinkten Format-
und Werkzeugdokument; kein neuer Testlauf für diese Konsolidierung.

### PR #160 – Welche Sound-Tabelle gilt tatsächlich?

[PR #160](https://github.com/ixylon88/DescentMaster-Revival/pull/160) ·
[Formatdokument und Reproduktion](../file-formats/D1_SOUND_MAP_COPIES.md).

![Zwei Lesevorgänge und dieselben Zieltabellen](figures/d1-sound-map-overwrite.svg)

Die beiden Paare aus Sounds und AltSounds werden nacheinander in
dieselben Tabellen geladen. Die zweite Kopie überschreibt die erste
und bestimmt damit die effektive Zuordnung. Die Validierung verwendet
die zweite Kopie, behandelt den übersprungenen Bereich aber weiterhin
als Teil der geprüften PIG-Struktur. Kein zusätzlicher vollständiger
Dateidurchlauf und keine Änderung des PIG-Formats.

Historischer Prüfbericht: 5.272 Vergleichsfälle ohne Abweichung.
16 statische Anker im passenden ausführbaren Programm. Kein tatsächlicher
Originalspiel-Laufzeittest.

### PR #161 – Ist die doppelte Sound-Tabelle ein Bug?

[PR #161](https://github.com/ixylon88/DescentMaster-Revival/pull/161) ·
[Leser- und Schreiber-Evidenz](../file-formats/D1_SOUND_MAP_COPIES.md).

Auch der historische Schreiber serialisiert zweimal dieselben
Zuordnungstabellen. Daraus ergibt sich die Klassifikation als vermuteter
historischer Formatfehler (Redundanz), nicht als bewiesener Laufzeit-Bug.
Die dokumentierten 80 % mit 60–95 % Plausibilitätsbereich sind
eine subjektive Einschätzung, kein statistisches Konfidenzintervall.
Die bestehenden Dateioffsets bleiben erhalten.

### PR #162 – Sekundäre Explosion: Sound und Vclip

[PR #162](https://github.com/ixylon88/DescentMaster-Revival/pull/162) ·
[Formatdokument, Formeln und Reproduktion im geprüften PR-Stand](https://github.com/ixylon88/DescentMaster-Revival/blob/c79b31909505b8c0ed3c27fb1f9d3a5e1616957a/docs/file-formats/D1_EXPLOSION_TARGET_UNION.md).
GitHub zeigt den aktuellen Integrationsstand an.

Die Sound-Auswahl ist typunabhängig, die Vclip-Auswahl typabhängig.
Ein negativer Soundwert bedeutet Stille; ein negativer Vclip-Wert
führt zu Standardclip 2. Nicht-Roboter können einen Robotersound
auslösen, verwenden aber nicht dessen Roboter-Vclip. Geprüft werden
beide Sound-Modi, die physische Clip-Auswahl, die Frame-Anzahl
sowie die konsumierte initiale Lebensdauer und Frame-Arithmetik.

![Sekundäre Explosion: getrennte Sound- und Vclip-Auswahl](https://raw.githubusercontent.com/ixylon88/DescentMaster-Revival/c79b31909505b8c0ed3c27fb1f9d3a5e1616957a/docs/research/figures/d1-secondary-explosion-references.svg)

Das SVG liegt im geprüften PR-Stand, damit der Verweis auch vor
Integration in dev funktioniert. Nach der Integration sind beide
Dokumente über die regulären Pfade des Repository erreichbar.

Historischer Prüfbericht: 88.896 hypothetische Objektvergleiche
(50.952 synthetisch, 37.944 Referenzvarianten), keine Abweichung;
46 neue integrierte Prüffälle und 29 statische Anker. Beide
[GitHub-C89/Win32](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49544326673)-
und [Legacy-Win32-Workflows](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49544326662)
waren für diesen Commit erfolgreich. Kein Originalspiel-Laufzeittest.
Dieses Journal übernimmt nur bereits veröffentlichte anonymisierte
Prüfergebnisse, keine privaten Referenzdaten.

## Nächste Forschungsarbeit zu Issue #54

Nach Integration von PR #162:

1. Tatsächlich verwendete Vclip-Frame-Bitmap-Referenzen und Paging prüfen.
2. Den Pfad zur Erzeugung enthaltener Objekte untersuchen.
3. Ziel-Lebensdauer, Zielidentität und Reihenfolge mehrfacher
   Explosionsstufen prüfen.
4. Abgrenzung zu zeitlicher Simulation und zu noch nicht untersuchten
   Konsumenten dokumentieren.

Die Untersuchung ist eine ressourcenabhängige Snapshot-Validierung,
keine vollständige Engine-Simulation. Verwendete Originalspieldaten
verbleiben privat; veröffentlichte Werkzeuge müssen Eingabepfade
parametrisieren. Neue Befunde, Diagramme und belegte Testergebnisse
werden im selben technischen PR hier ergänzt und mit ihren
Detailreferenzen verknüpft.
