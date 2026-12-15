# Descent – Technik und Mathematik der Engine

**Fortlaufender, bebilderter Forschungsbericht zum DescentMaster-Revival-Projekt**  
Erster zusammengestellter Stand: 12. Dezember 2026, PR #78.

Dieses Dokument bewahrt die technischen Erklärungen, Entdeckungen,
mathematischen Zusammenhänge und Abbildungen aus unserer gemeinsamen
Entwicklung des unabhängigen Spielstandeditors. Es wächst mit jedem
weiteren technischen Arbeitsschritt. Die einzelnen Abschnitte sind
historische Entwicklungsstände; ein späterer Befund kann eine ältere
Annahme korrigieren.

Die detaillierten englischen Formatdokumente, Quelltextverweise,
Prüfsummen und reproduzierbaren Testanleitungen bleiben die technische
Referenz. Die hier wiedergegebenen Testergebnisse stammen aus den
damaligen PR-Berichten und Forschungsdokumenten, nicht aus einem neuen
Testlauf zur Erstellung dieses Berichts. Die Abbildungen sind neu
gezeichnete, statische SVG-Versionen der erklärenden Chat-Skizzen,
keine Screenshots der Spielengine. Originalspieldaten werden nicht
mitgeliefert.

## Inhalt

- [1. About Descent – Ingenieurskunst von 1995](#1-about-descent--ingenieurskunst-von-1995)
- [2. Warum der Editor viel mehr verstehen muss, als er verändert](#2-warum-der-editor-viel-mehr-verstehen-muss-als-er-verändert)
- [3. Binäre Formate, Versionen und Waffenwerte](#3-binäre-formate-versionen-und-waffenwerte)
- [4. Spielstand, Mission und Level](#4-spielstand-mission-und-level)
- [5. Referenzen, Objekte und Ressourcen](#5-referenzen-objekte-und-ressourcen)
- [6. Topologie und Texturen](#6-topologie-und-texturen)
- [7. KI-Pfade](#7-ki-pfade)
- [8. Materialisierungszentren und historische Abweichungen](#8-materialisierungszentren-und-historische-abweichungen)
- [9. Räumliche Geometrie und Konvexität](#9-räumliche-geometrie-und-konvexität)
- [10. Stack, Heap und 16-Bit-Grenzen](#10-stack-heap-und-16-bit-grenzen)
- [11. Speichersparender Koordinatenzugriff](#11-speichersparender-koordinatenzugriff)
- [12. Festkomma-Normalen und Ebenenabstände](#12-festkomma-normalen-und-ebenenabstände)
- [13. Portable breite Arithmetik in ANSI C89](#13-portable-breite-arithmetik-in-ansi-c89)
- [14. Triangulierung und ihre Rücknahme](#14-triangulierung-und-ihre-rücknahme)
- [15. Aktueller Stand und nächste Schritte](#15-aktueller-stand-und-nächste-schritte)

**Aktuelle Forschungsabschnitte:**

- [PR #155 – Textur-Override und Teilmodellmaske](#pr-155)
- [PR #156 – Inneres Waffenmodell](#pr-156)
- [PR #157 – Modellwechsel bei Explosion und Zerstörung](#pr-157)
- [PR #158 – Teilmodellmaske nach dem Explosionspfad](#pr-158)

## 1. About Descent – Ingenieurskunst von 1995

Als *Descent* 1995 erschien, waren die verfügbaren Rechen- und
Speicherkapazitäten um Größenordnungen geringer als heute. Die
dreidimensionalen Minen und die sechs Freiheitsgrade des Schiffs
verlangen dennoch in Echtzeit geometrische Berechnungen, Kollisions-
und Sichtbarkeitsprüfungen.

Aus der Perspektive unserer Forschung erscheinen mehrere Entscheidungen
der ursprünglichen Entwickler ausgesprochen elegant:

- **Festkommaarithmetik:** Räumliche Rechnungen mit 16.16-Festkommazahlen,
  ohne von einer schnellen Gleitkommaeinheit abhängig zu sein.
- **Gemeinsam verwendete Eckpunkte:** Benachbarte Segmente referenzieren
  dieselben globalen Koordinaten, statt sie redundant abzulegen.
- **Segmentbasierte Welt:** Verbindungen zwischen sechsseitigen
  Segmenten ermöglichen örtlich begrenzte Sichtbarkeits- und
  Kollisionsberechnungen.
- **Bedingte Triangulierung:** Die Engine rekonstruiert Viereck- oder
  Dreiecksflächen abhängig von der Geometrie und ihren Toleranzen.
- **Feste Arraykapazitäten:** Vorhersehbarer Speicherbedarf für
  Eckpunkte, Segmente, Objekte, Pfadpunkte und andere Datenstrukturen.

Die Entscheidungen sind im veröffentlichten Quelltext nachvollziehbar.
Ob jede beobachtete Unregelmäßigkeit bewusst als Optimierung gewählt
wurde oder aus den damaligen Levelwerkzeugen stammt, lässt sich daraus
nicht ableiten.

Die alten Speicherrestriktionen interessieren uns besonders: Unser
Editor soll später ebenfalls unter DOS und Windows 3.x laufen. Das
verbindet die historische Forschung mit aktuellen Entwurfsentscheidungen.

Quellen: [ursprünglicher Descent-Quelltext](https://github.com/videogamepreservation/descent),
[Segmentstruktur](https://github.com/videogamepreservation/descent/blob/master/MAIN/SEGMENT.H),
[Geometrie](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESEG.C),
[PR #75](https://github.com/ixylon88/DescentMaster-Revival/pull/75).

## 2. Warum der Editor viel mehr verstehen muss, als er verändert

> **A savegame is a snapshot of the engine's state.**

Der Spielstand enthält nicht nur Schildenergie, Munition und Leben,
sondern einen erheblichen Teil des aktuellen Engine-Zustands. Das
Original schreibt zahlreiche interne C-Datenstrukturen mit
`fwrite` und liest sie beim Laden mit `fread`.

![Variable Abschnittsgrößen verschieben die Folgeabschnitte](figures/save-layout.svg)

Ein falscher Objektzähler kann dazu führen, dass der Lader Wanddaten
als Objekte, Segmentdaten als Wände oder KI-Zustände als etwas völlig
anderes interpretiert. Eine falsche Satzbreite in einer unterstützten
Formatvariante hat denselben Effekt.

Doch selbst eine strukturell korrekt aufgebaute Datei kann inhaltlich
inkonsistent sein.

![Vereinfachte Referenzen im Engine-Zustand](figures/state-dependencies.svg)

Ein Roboter kann einen existierenden Pfad und gültige Segmentnummern
referenzieren und dennoch einen unmöglichen Weg besitzen. Einzelne
gültige Werte bilden nicht zwangsläufig einen gültigen Zustand.

| Ebene | Fragestellung |
|---|---|
| Strukturell | Stimmen Header, Abschnittsgrößen, Zähler und Dateiende? |
| Referenziell | Existieren die verwendeten Datensätze und Ressourcen? |
| Semantisch | Stimmen ihre Beziehungen und Zustände mit den Engine-Regeln überein? |
| Kontextabhängig | Entsprechen sie der tatsächlich verwendeten Mission, Levelgeometrie und Installation? |

**Der Umfang einer Änderung bestimmt nicht den Umfang der notwendigen
Validierung.** Wir ändern beispielsweise vier Bytes für die
Schildenergie, wollen aber keine beschädigte Ausgabedatei veröffentlichen.
Eine unabhängige Byte-Differenzprüfung allein beweist nicht, dass der
Eingangszustand oder die ausgewählten Offsets korrekt waren.

Das Ziel für alle Schreibpfade lautet:

```text
Original vollständig prüfen
    → beabsichtigte Byteänderungen unabhängig prüfen
    → temporäre Ausgabedatei schreiben
    → tatsächliche Ausgabe vollständig erneut prüfen
    → erst dann veröffentlichen / ersetzen
```

Das gilt auch für Export und Wiederherstellung. Bei einem Fehler bleibt
das Original erhalten. Der Editor soll möglichst wenig verändern, aber
möglichst viel verstehen. Das Ziel ist keine komplette Neuimplementierung
der Engine und kein Beweis, dass jeder Zustand spielbar ist.

Eine ungewöhnliche Einstellung (etwa mehr Munition als im normalen
Spiel erhältlich) ist nicht automatisch inkonsistent. Die Grenze ist
das Verhalten der ursprünglichen Engine. Umgekehrt kann ein durch
Manipulation entstandener Absturz wie ein normaler Spielbug aussehen,
obwohl der betreffende Zustand auf regulärem Weg nie entsteht.

Referenzen: [PR #72](https://github.com/ixylon88/DescentMaster-Revival/pull/72),
[Issue #54 (D1)](https://github.com/ixylon88/DescentMaster-Revival/issues/54),
[Issue #55 (D2)](https://github.com/ixylon88/DescentMaster-Revival/issues/55),
[STATE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C).

## 3. Binäre Formate, Versionen und Waffenwerte

### Header sind keine ausreichende Typprüfung

Descent I und II unterscheiden Spielerdaten (`RLPD`) von
Spielständen (`DGSS`; bei D1 Shareware 1.4 auch `DSSS`). Die
Formatversionsnummer ist nicht die Versionsnummer des Spiels.

| Referenzedition | Pilot | Spielstand |
|---|---|---|
| D1 Shareware 1.0–1.3 | RLPD 4 | Kein separater Save belegt |
| D1 Shareware 1.4 | RLPD 5 | DSSS 5 |
| D1 Registered 1.0 | RLPD 7 | DGSS 6 |
| D1 Destination Saturn | RLPD 7 | DGSS 6 |
| D1 Registered 1.4/1.4a/1.5 | RLPD 7 | DGSS 7 |
| D2 Demo 1.0 | RLPD 17 | DGSS 19 |
| D2 Registered 1.2 | RLPD 24 | DGSS 22 |

Besonders interessant ist Destination Saturn: Seine Objektstruktur ist
261 statt 264 Byte groß, obwohl beide historischen Spielstände den
Header DGSS 6 besitzen. Bei 74 Objektslots ergibt das genau 222 Byte
Differenz. Ein automatischer Fallback auf das Registered-Layout wäre
gefährlich. Bei den frühen Formaten sind noch nicht alle Datenbereiche
verstanden. Auch gleichlautende Pilotheader garantieren keine identischen
Dateilängen.

PRs [#56](https://github.com/ixylon88/DescentMaster-Revival/pull/56),
[#62](https://github.com/ixylon88/DescentMaster-Revival/pull/62),
[#63](https://github.com/ixylon88/DescentMaster-Revival/pull/63);
[historische Formate](../file-formats/D1_HISTORICAL_FORMATS.md),
[Pilotdateien und Slots](../file-formats/PILOT_AND_SAVE_SLOTS.md),
[D2-Demo-Forschung](https://github.com/ixylon88/DescentMaster-Revival/issues/52).

### Raw, Type max und Game max

Ein 16-Bit-Munitionswert kann als vorzeichenlose Zahl 0–65.535
darstellen. Das ist der darstellbare Typbereich, nicht das normale
Spielmaximum. Wird dasselbe Bitmuster als signed short interpretiert,
erscheint 65.535 als −1. D1 und D2 behandeln bestimmte Anzeigen
unterschiedlich; das zugrundeliegende Bitmuster muss deshalb von der
angezeigten Interpretation unterschieden werden.

Ein konkreter D2-Befund aus den früheren Waffentests: Der reguläre
Munitionszähler verwendet eine schmale Anzeige mit Mindestfeldbreite
`%03d`. Das bedeutet nicht, dass drei Ziffern das numerische Maximum
sind. Beim separaten Bombenzähler kommt ein echtes Risiko hinzu:

```c
char txt[5];
/* Format: B:%02d */
```

`B:99` benötigt einschließlich Nullterminator fünf Byte.
`B:65535` benötigt acht. Der veröffentlichte Code besitzt eine
99er-Grenze nur in einem Nicht-Release-Zweig; daher begrenzt der
Editor das Erzeugen solcher D2-Bombenwerte konservativ auf 99.
Das ist kein nachgewiesener Absturz in allen Retail-Binaries, und
das Originalspiel wird nicht gepatcht.

Ein weiterer Befund: Waffenbesitz, ausgewählter Waffenslot, Laser-Rohwert
und Projektil-ID sind verschiedene Konzepte. Bei D2 werden Laser-Rohwerte
ab 4 nach der untersuchten Zuordnung auf Projektil-ID raw + 26
abgebildet. Die Referenz-HAMs besitzen 62 (Registered) bzw. 53 (Demo)
Waffeneinträge; der exakte frühe Demo-EXE-Pfad ist separat zu prüfen.
D1 Shareware-Waffendaten stammen aus dem versionspassenden
`BITMAPS.BIN` im HOG, nicht aus einer bloßen Übertragung der
Registered-Tabelle.

Referenzen: [Issue #33 – Bombenzähler](https://github.com/ixylon88/DescentMaster-Revival/issues/33),
[Waffenforschung für fünf Editionen](../../modern/WEAPONS.md),
[Feldinterpretation](../file-formats/FIELD_READER.md).
Die Waffentabellen und historischen VB3-Befunde bleiben in ihren
bestehenden Dokumenten; sie werden hier nicht vollständig dupliziert.

### Ergänzung: alle gelieferten historischen D1-Waffenressourcen

Die erneute Archivuntersuchung vom 12. Dezember 2026 (Ergänzung zu
[#78](https://github.com/ixylon88/DescentMaster-Revival/pull/78))
vergleicht jetzt sämtliche bereitgestellten D1-Haupteditionen, nicht
nur Shareware 1.0/1.4 und Registered 1.5. Dabei zeigt sich erneut,
warum eine Save-Formatnummer keine eindeutige Ressourcen- oder
Editionsidentität garantiert.

| Editionen | Befund |
|---|---|
| Shareware 1.0–1.3 | BITMAPS.BIN byteidentisch; 28 Deklarationen, 23 konfiguriert |
| Shareware 1.4 | Beim Vergleich der sechs dargestellten Physikfelder ändert sich ID 19: Stärke 60 auf allen Stufen → 22/24/26/28/30 |
| Registered 1.0 | Frühe PIG ohne die spätere Metadatentabelle; 30 Deklarationen im HOG/BITMAPS.BIN, davon 29 konfiguriert |
| Registered 1.4, 1.4a, Anniversary, 1.5 | Vollständige PIGs byteidentisch (4.920.305 Byte) |
| Destination Saturn | Gleiches gepacktes 30 × 115-Byte-Layout wie Registered 1.5, andere Stärkeparameter bei drei IDs |

| Projektil-ID | Registered 1.0 und Saturn | Registered 1.4/1.4a/Anniversary/1.5 |
|---|---:|---:|
| 14 – Fusion shot | 30 (alle) | 60 (alle) |
| 28 – Boss mega missile | 120/120/120/159/199 | 80/80/80/120/150 |
| 29 – Robot smart missile tracker | 22/24/26/28/30 | 11/12/13/14/15 |

Für Registered 1.0 wurden die sechs dargestellten numerischen
Parameter aller 29 konfigurierten Deklarationen aus BITMAPS.BIN
verglichen; es handelt sich nicht um einen kompletten Vergleich
der kompilierten Runtime-Strukturen. Bei Saturn wurden dagegen
alle 3.450 Byte der gepackten Waffentabelle verglichen: 27 Records
sind exakt identisch, bei drei unterscheiden sich ausschließlich
die fünf Stärke-Ganzzahlen. Die Originalarchive wurden nicht
verändert. Die alten D2-Tabellen sind unverändert und wurden
in dieser Ergänzung nicht aus Original-HAMs neu generiert.

Die erweiterte [Waffenreferenz](../../modern/WEAPONS.md) enthält
die Datei- und Tabellensummen, die ASCII-Fassung bleibt auf 78
Spalten begrenzt. Das Werkzeug
[extend_d1_weapons.py](../../modern/tools/extend_d1_weapons.py)
erzeugt den historischen Zusatz reproduzierbar aus den fünf
privaten Archiven. Identische Waffen- oder PIG-Daten beweisen
keine identische Laufzeitlogik. Die frühen EXEs bleiben separat
zu prüfen.

## 4. Spielstand, Mission und Level

### Das gepackte DGSS-v7-Layout

Beim ersten binären Abgleich stellte sich heraus, dass einige
angenommene Offsets um vier Byte verschoben waren. Der gepackte
Spielerdatensatz umfasst 116 Byte. Die ausgewählten Waffen befinden
sich bei `0x1431` und `0x1432`; der variable In-Level-Bereich beginnt
bei `0x143F` (5183).

| Bereich | Größe |
|---|---:|
| Fester Präfix | 5183 Byte |
| Objekte | 4 + 264 × O |
| Wände | 4 + 24 × W |
| Aktive Türen | 4 + 16 × D |
| Trigger | 4 + 54 × T |
| Segmentseiten | 36 × S |
| Reaktorzustand/-timer, Zentren, Trigger | Weitere feste und gezählte Abschnitte |
| KI-Zustand | 104.588 Byte |
| Automap | 900 Byte |
| Footer | 24 Byte |

Die Segmentseiten (6 Seiten × 3 16-Bit-Felder) enthalten keinen eigenen
Segmentzähler. Der Original-Lader lädt zuerst das Level. Aus seiner
Geometrie kennt er S. Das Ende der Datei zu erraten und von dort auf
eine passende Segmentanzahl zu schließen ist keine unabhängige Prüfung.

![Levelkontext aus dem Original-HOG](figures/level-context.svg)

Ein C89-Leser liest gezielt das HOG-Verzeichnis, den RDL-Header und
die benötigten Minendaten. Beispiel: `LEVEL02.RDL` mit 1.390
Eckpunkten und 403 Segmenten; Level 27 mit 1.120 und 313. Der
damalige Bericht dokumentiert 30/30 passende Originallevel und
77/77 synthetische Level-Tests.

### Die tatsächliche Mission auflösen

![Mission und Levelauflösung nach PR 59](figures/mission-resolution.svg)

Diese Abbildung rekonstruiert die beiden damaligen Schaubilder aus
PR #59: Zunächst wird die Mission und das richtige reguläre oder geheime
Level ermittelt; erst dann wird die konkrete Leveldatei in der
ursprünglichen Suchreihenfolge aufgelöst.


Bei der eingebauten Mission werden reguläre Level 1–27 und
Geheimlevel −1 bis −3 auf die entsprechenden RDL-Dateien abgebildet.
Bei benannten Missionen sind MSN-Deskriptor, die Levelreihenfolge
und gegebenenfalls das alternative HOG entscheidend. Das ursprüngliche
Suchprinzip lautet: lose Leveldatei → alternatives HOG → DESCENT.HOG.
Nur fehlende Datei oder fehlender Eintrag erlauben den vorgesehenen
Fallback. Ein beschädigtes höher priorisiertes HOG darf nicht durch
ein gleichnamiges anderes Level verdeckt werden.

### Ressourcenabhängige Validierungsarchitektur

![Architektur: Headererkennung, unabhängiger Spielkontext und Validierung](figures/validation-architecture.svg)

DGSS v7 identifiziert einen Layoutkandidaten, aber nicht eindeutig
eine konkrete Spielausgabe. Registered 1.4, 1.4a, Anniversary und
1.5 verwenden diesen Header. Sogar identische Ressourcendateien
können die genaue Patch-Version mehrdeutig lassen. Daher sind
Formaterkennung, Auswahl eines nachweislich passenden Ressourcen-
und Layoutprofils, Prüfung der tatsächlichen Save-Inhalte und
Schreibfreigabe getrennte Aufgaben. Ohne passende Ressourcen
kann der ungezählte Segmentblock nicht unabhängig validiert werden.
Ein exakt identifiziertes EXE allein beweist umgekehrt nicht, dass
eine konkrete Mission oder ein Save unverändert und korrekt ist.

Die inzwischen implementierten Forschungs-APIs nehmen die
unabhängig ermittelte RDL-Segmentzahl und, in den tieferen Modi,
die passende RDL- und PIG-Datei entgegen. Der Resolver und die
tieferen Prüfungen müssen für die Produktionsfreigabe noch in einem
durchgehenden gemeinsamen Ablauf verbunden werden. Die Grafik
markiert die geplante Schreibintegration entsprechend.

Die zwischen-Level-Variante ist bisher nur strukturell untersucht.
Eine strukturell lesbare Vorschau ist keine Schreibfreigabe.

Quellen und damalige Testergebnisse:
[PR #56](https://github.com/ixylon88/DescentMaster-Revival/pull/56),
[#57](https://github.com/ixylon88/DescentMaster-Revival/pull/57),
[#58](https://github.com/ixylon88/DescentMaster-Revival/pull/58),
[#59](https://github.com/ixylon88/DescentMaster-Revival/pull/59),
[DGSS-v7-Formatforschung](../file-formats/D1_REGISTERED_VALIDATION.md).

## 5. Referenzen, Objekte und Ressourcen

Die Strukturprüfung verwendet einen gemeinsamen C89-Parser mit
kleinen Lesepuffern und begrenzten Datensatzanzahlen. Sie wird
schrittweise um semantische Prüfungen erweitert statt durch eine
zweite, leicht abweichende Implementierung ersetzt.

Wichtig ist die Unterscheidung zwischen aktiven und unbenutzten
Feldern. Objektdatensätze besitzen je nach Typ unterschiedliche
Union-Inhalte. Leere Slots, inaktive Daten, neu aufgebaute Links und
legitime Sentinels können alte Bytes enthalten. Eine Regel für einen
aktiven Roboter darf nicht auf eine unbenutzte Union angewendet werden.

Zu den bisherigen Prüfungen gehören Objekt- und Spielerreferenzen,
Wandzuordnung und gegenseitige Wandlinks, Türen, Trigger,
Kontrollzentrum, aktive KI-Pfade, Elternobjekte von Geschossen und
angehängte Explosionen. Der damalige Objektbericht erfasste
1.903 Slots, darunter 1.523 aktive Objekte, 7 Geschosse, 13 Explosionen
und 9 angehängte Feuerbälle; alle 24 gezielten Referenzmanipulationen
wurden laut dokumentiertem Test abgewiesen.

### PIG: Ressourcen müssen existieren

![Gemeinsamer C89-Validator aus Save, Level und PIG](figures/resource-validation.svg)

Die eigentliche Bedeutung vieler Indizes findet sich in DESCENT.PIG.
Ein Index muss nicht nur in das numerische Feld passen, sondern in
einen existierenden Ressourceneintrag.

| Metadaten der Referenz-PIG | Anzahl |
|---|---:|
| Texturen | 584 |
| Roboter | 24 |
| Waffen | 30 |
| Powerups | 28 |
| Polygonmodelle | 78 |
| Definierte Vclip-Slots | 53 |
| Definierte Wandclips | 24 |

Der Vclip-Zähler enthält sogar 0, obwohl 53 Slots tatsächlich definiert
sind. Die Wandclip-Tabelle hat 24 definierte Slots bei einem angegebenen
Zähler von 26. Damit ist ein einfacher Bereichstest gegen einen
Zähler unzureichend: Tabellen können Lücken besitzen. Auch muss etwa
eine Homing-Zielreferenz nur dann geprüft werden, wenn das Geschoss
tatsächlich ein Homing-Geschoss ist.

Der beschränkte Metadatenleser lädt nicht sämtliche Texturen, Modelle
oder Sounds. Er prüft die benötigten Tabellen und Grenzen; eine
vollständige PIG-Validierung oder Editionsidentität ist damit noch
nicht bewiesen.

Referenzen: [PR #60](https://github.com/ixylon88/DescentMaster-Revival/pull/60),
[#65](https://github.com/ixylon88/DescentMaster-Revival/pull/65),
[DGSS-Referenzprüfungen](../file-formats/D1_REGISTERED_VALIDATION.md),
[PIG-Metadaten und Tests](../file-formats/D1_PIG_METADATA.md).

## 6. Topologie und Texturen

### Warum eine ungültige Textur nicht immer ein Fehler ist

Bei 17 Spielstand/Level-Paaren wurden 40.278 Seiten untersucht.
16 Seiten enthielten die Textur-ID 1056, obwohl die PIG 584 definierte
Texturen enthält. Die Werte waren bereits in den ursprünglichen
RDLs vorhanden: Abyss 1.0 (2), Cavern 1.1 (2), Sechrist (2),
Observatory 1.3 (8), Serenity (2).

![Wann die ungültige Textur-ID 1056 tatsächlich relevant ist](figures/texture-1056.svg)

Alle 16 betrafen acht gegenseitige interne `WALL_OPEN`-Paare. Das
Original verwendet diese Texturen nicht zum Rendern oder Paging der
offenen Durchgänge. Ein pauschaler Indexbereichstest hätte intakte
Referenzdaten abgewiesen. Dagegen müssen potenziell später wieder
sichtbare Türen oder andere Wände weiterhin gültige Texturen
referenzieren. Die 34 gezielten Textur-Negativtests wurden abgewiesen.

Bei der Archivuntersuchung wurden außerdem drei unabhängig davon
beschädigte HOG-Dateien dokumentiert (BDROME10.HOG, DEEPFRST.HOG,
HD.HOG). Sie wurden nicht für diese 17 Referenzlevel verwendet; die
Ursache der Beschädigung ist nicht geklärt.

### Gegenseitige Segmentverbindungen

![Gemeinsame Fläche zweier Segmente](figures/reciprocal-faces.svg)

Ein internes Segment A, das auf B verweist, benötigt eine eindeutige
Rückverbindung. Die gemeinsame Fläche besitzt vier identische globale
Eckpunktindizes. Aus entgegengesetzter Blickrichtung verläuft die
zyklische Reihenfolge umgekehrt; der Startpunkt darf variieren.

Die bisherigen 17 Referenzen enthielten 17.528 gerichtete interne
Verbindungen, also 8.764 gegenseitige Paare (mit wiederholten
Levelvorkommen). Die 25 synthetischen Geometrieprüfungen bestanden,
17 absichtlich unterbrochene Rückverbindungen wurden erkannt.

Die ursprüngliche temporäre Tabelle benötigte 28 Byte je Segment,
höchstens 25.200 Byte bei 900 Segmenten, und wurde danach wieder
freigegeben. Die spätere KI-Erweiterung nutzt die Nachbarindizes
weiter und vermeidet deren redundante Speicherung.

Referenzen: [PR #66](https://github.com/ixylon88/DescentMaster-Revival/pull/66),
[#67](https://github.com/ixylon88/DescentMaster-Revival/pull/67),
[Geometrie- und Texturforschung](../file-formats/D1_SEGMENT_GEOMETRY.md).

## 7. KI-Pfade

### PR #60 – KI-gesteuerte Objekte und Roboterpfadvalidierung

![Aktive KI-Objekte, lokale KI-Daten, Pfadpool und Bitmasken](figures/ai-object-pool.svg)

Der gepackte Objektdatensatz enthält ab Offset +158 die Control-Union.
Nur ein lebendes Objekt mit CT_AI besitzt in dieser Union interpretierbare
KI-Daten. Der gespeicherte lokale KI-Zustand umfasst unabhängig davon
350 Datensätze zu je 184 Byte, der gemeinsame Pfadpool 2.500
Datensätze zu je 16 Byte. Aktive Referenzen und unbenutzte Kapazität
müssen getrennt betrachtet werden.

Der erste KI-Validator (#60) prüft Verhalten, lokalen Modus,
Pfadstart, Länge, Cursor und Richtung sowie die Segmentindizes
referenzierter Punkte. Zwei Bitmasken (44 Byte für die Objektslots,
313 Byte für die Pfadpunkte, zusammen 357 Byte) markieren die
benötigten Einträge; der Parser konsumiert alle gespeicherten Bytes,
ignoriert aber nicht referenzierte Daten. Der Sentinel -1 oder eine
Länge von 0 bedeutet kein aktiver Pfad.

Der damalige PR dokumentiert 248 integrierte und 25 fokussierte
KI-Prüfungen (273 Tests), neun Originalspielstände, davon sieben
neue mit 326 aktiven CT_AI-Datensätzen und 20 belegten Pfaden.
19 private Negativkopien mit falschem KI-Modus, außerhalb des
Levels liegendem Segmentindex oder überlaufender Pfadlänge
scheiterten an der Referenzprüfung, obwohl die reine Strukturprüfung
sie akzeptierte. Das ist ein konkreter Beleg für den Unterschied
zwischen Dateistruktur und semantischer Konsistenz.

Quellen: [PR #60](https://github.com/ixylon88/DescentMaster-Revival/pull/60),
[AI.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/AI.C),
[AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/AISTRUCT.H),
[DGSS-v7-Referenzprüfungen](../file-formats/D1_REGISTERED_VALIDATION.md).

### PR #70 – Pfade gegen die tatsächliche Topologie prüfen

![Gültige und ungültige topologische Pfadübergänge](figures/ai-paths.svg)

Nach dem Vorbild der ursprünglichen `validate_path`-Funktion dürfen
aufeinanderfolgende aktive Pfadpunkte dasselbe oder unmittelbar
benachbarte Segmente referenzieren. Zwei getrennte Pfade dürfen dagegen
nicht allein deshalb verbunden werden, weil ihre Einträge im selben
Pfadpool hintereinander stehen.

Eine zusätzliche Bitmaske mit 2.500 Bits (313 Byte) markiert genau
die Übergänge, die tatsächlich zu mindestens einem aktiven Pfad
gehören. Damit bleibt der Prüfvorgang sequenziell; es muss kein
vollständiger zusätzlicher Pfadpool im Arbeitsspeicher gehalten werden.

| Dokumentierter Befund (#70) | Anzahl |
|---|---:|
| Aktive Pfade | 52 |
| Zu prüfende Pool-Übergänge | 173 |
| Davon im selben Segment | 57 |
| Davon in direkt benachbarten Segmenten | 116 |
| Manipulierte, in-range, nicht benachbarte Übergänge erkannt | 10/10 |
| Fokussierte KI- und Geometrietests | 70/70 |

Die räumlichen Koordinaten der Pfadpunkte und die momentane
Passierbarkeit (z. B. geschlossene Türen) sind damit noch nicht
validiert.

Referenzen: [PR #70](https://github.com/ixylon88/DescentMaster-Revival/pull/70),
[AIPATH.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/AIPATH.C),
[Geometrie- und KI-Dokumentation](../file-formats/D1_SEGMENT_GEOMETRY.md).

## 8. Materialisierungszentren und historische Abweichungen

Die integrierte Prüfung von #70 akzeptierte zunächst nur 15 der 17
Originalspielstände. Die beiden anderen scheiterten an einer älteren
Regel für die Roboterzentren, nicht an den KI-Pfaden:

| Mission | Original-RDL: Segment | Save: Segment | Tatsächlicher Standort der Station |
|---|---:|---:|---:|
| Sechrist | 0 | 0 | 58 |
| Observatory 1.3 | 0 | 0 | 10 |
| Observatory 1.3 | 0 | 0 | 26 |

Das Original lädt die 16-Byte-Datensätze der Roboterzentren aus dem
RDL, rekonstruiert den Stationsindex und belässt das gespeicherte
Segmentfeld. Bei der Materialisierung greift es über den Stationseintrag
auf den tatsächlichen Standort zu.

Die korrigierte Regel prüft das ursprüngliche Segmentfeld gegen den
RDL-Datensatz, die Station dagegen gegen die aus der Levelgeometrie
rekonstruierte Zuordnung. Das ist keine pauschale Ausnahme für 0.

Im darauf folgenden Bericht (#71) bestanden erstmals alle 17
Originalspielstände die bis dahin implementierte integrierte Prüfung
bis zum exakten Dateiende; 44 gezielt veränderte Zentrum-/Stationsfelder
und die 10 KI-Manipulationen wurden abgewiesen. Die fokussierten
Geometrie- und Level-Tests umfassten 36 + 88 Prüfungen. Die konkrete
Geometrieprüfung ist auf den untersuchten RDL-Spieldatenheader v25
beschränkt.

Das ist ein schönes Beispiel für **präzisere Validierung statt
großzügigerer Validierung**: Die historische Abweichung wird nicht
ignoriert, sondern unabhängig bestätigt.

Referenzen: [Issue #69](https://github.com/ixylon88/DescentMaster-Revival/issues/69),
[PR #71](https://github.com/ixylon88/DescentMaster-Revival/pull/71),
[FUELCEN.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/FUELCEN.C),
[GAMESAVE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESAVE.C).

## 9. Räumliche Geometrie und Konvexität

![Konvexes und verformtes Segment](figures/convexity.svg)

Topologie sagt uns, welche Eckpunkte und Flächen verbunden sind.
Geometrie sagt uns, wo sie sich befinden. Konvexität ist mathematisch
die Eigenschaft, dass die Verbindungsstrecke zwischen je zwei
Punkten eines Körpers vollständig im Körper liegt.

Bei einem ideal konvexen Polyeder befinden sich alle Eckpunkte in
den passenden inneren Halbräumen seiner Flächen. Descent verwendet
jedoch eine eigene Repräsentation mit leicht nichtplanaren
Vierecken, Rundungstoleranzen und teilweise triangulierten Seiten.
Eine zu strenge mathematische Regel ist deshalb nicht automatisch
eine passende Engine-Invariante.

![Planare und verformte Seitenflächen](figures/planarity.svg)

Der Originalquelltext verwendet eine Ebenentoleranz von 250
Festkommaeinheiten. In 16.16-Darstellung sind das
250 / 65536 ≈ 0,003815 Welteinheiten. Oberflächennormalen und
Seitentypen werden aus den ursprünglichen Eckpunkten abgeleitet.
Die ursprüngliche Prüfung auf degenerierte Segmente ist zudem
teilweise an den Editor-Build gebunden.

### Erste exakte mathematische Untersuchung (#73)

| Beobachtung | 17 Levelvorkommen | 11 unterschiedliche RDL-Inhalte |
|---|---:|---:|
| Segmente | 6.713 | 5.003 |
| Seiten | 40.278 | 30.018 |
| Innerhalb der mathematischen Ebenentoleranz | 29.073 | 20.979 |
| Außerhalb der mathematischen Ebenentoleranz | 11.205 | 9.039 |
| Zusammenfallende Eckpunktkoordinaten | 0 | 0 |
| Verschwindende kanonische Normalen | 0 | 0 |
| Seiten mit flächenlosem Kandidatendreieck | 0 | 0 |
| Seiten mit nichtpositiver Mittelpunktorientierung | 7 | 7 |
| Segmente mit Außenpunkt relativ zu Kandidatendreiecksebene | 1.312 | 1.120 |

Rund 27,8 % der untersuchten Seiten lagen außerhalb der mathematischen
Ebenentoleranz. Bei 1.312 Segmentvorkommen lagen Eckpunkte außerhalb
mindestens eines Kandidatendreieck-Halbraums. Darunter sind reguläre
Level. Das ist **keine Feststellung von 1.312 fehlerhaften Segmenten**:
Das Modell bildet die endgültige Engine-Geometrie noch nicht ab.

Der erste exakte C89-Baustein prüft Kollinearität ohne Kreuzprodukt-
Überlauf: Die Komponenten eines Richtungsvektors werden durch ihren
größten gemeinsamen Teiler geteilt; Länge und Umkehr der Richtung
spielen danach keine Rolle. Übereinstimmende primitive Richtungen
bedeuten Kollinearität. Bei zusammenfallenden Punkten ist ebenfalls
keine eindeutige Dreiecksnormalenrichtung gegeben.

Der damalige Bericht nennt 13 gezielte C89-Tests, 20.000 erzeugte
Vergleiche und 120.834 Vergleiche mit realen Dreieckskandidaten,
jeweils ohne Abweichung gegenüber exakter Python-Ganzzahlarithmetik.
Das allein beweist noch nichts über die gerundete Engine-Normale.

Referenzen: [PR #73](https://github.com/ixylon88/DescentMaster-Revival/pull/73),
[räumliche Geometrieforschung](../file-formats/D1_SPATIAL_RESEARCH.md).

## 10. Stack, Heap und 16-Bit-Grenzen

![Stack und Heap mit unterschiedlichen Lebensdauern](figures/stack-heap.svg)

Bei einem Funktionsaufruf verbleiben die lokalen Daten der aufrufenden
Funktionen gewöhnlich auf dem Stack, bis deren Aufruf zurückkehrt.
Bei verschachtelten Aufrufen summiert sich der Bedarf. Der Heap
erlaubt explizit reservierte Speicherblöcke mit eigener Lebensdauer,
beispielsweise durch `malloc` und `free`.

Eine scheinbar harmlose Deklaration in C:

```c
void validate_geometry(void)
{
    unsigned char vertices[3600][12];
    /* ... */
}
```

kann allein 43.200 Byte Stack-Speicher belegen. Auf einem modernen
PC oft unproblematisch, unter 16 Bit potenziell verheerend.

| Angenommene Stackgröße | Allein durch die Tabelle belegt |
|---|---:|
| 4 KiB | 1.055 % |
| 8 KiB | 527 % |
| 16 KiB | 264 % |
| 64 KiB | 66 % |
| 1 MiB | 4,1 % |

Eine dynamische Reservierung entlastet den Stack, benötigt aber
weiterhin verfügbaren Heap-Speicher. Hinzu kommen die maximal
64 KiB großen klassischen x86-Speichersegmente und das
Compiler-Speichermodell. Eine 16-Bit-Anwendung kann insgesamt mehr
Speicher adressieren, muss dabei aber die Segmentgrenzen
berücksichtigen.

Die Konsequenz für unser Projekt sind kleine Puffer, Bitmasken,
begrenzte Tabellen und klar definierte Lebenszeiten. Ein
Allokationsfehler muss von einem Geometriefehler unterscheidbar sein;
der betreffende Teil der Fehlerweitergabe und deterministische
Speicherausfalltests sowie echte DOS-/Win16-Messungen bleiben in
[Issue #68](https://github.com/ixylon88/DescentMaster-Revival/issues/68)
erfasst.

Ein interessanter Bezug zur modernen GPU-Programmierung: Auch dort
sind Speicherbandbreite, Cache, Datenanordnung und Verzweigungen
entscheidend. Bei 4K (3840 × 2160) und 120 FPS sind es 995.328.000
Bildpunkte pro Sekunde, noch ohne Mehrfachberechnungen. Die
Optimierungsziele haben sich verändert, nicht die Bedeutung
hardwarenaher Kenntnisse. Diese Analogie ist keine GPU-Implementierung
des Editors.

## 11. Speichersparender Koordinatenzugriff

![Acht Cacheblöcke mit je acht Eckpunkten](figures/vertex-cache.svg)

Ein räumlicher Eckpunkt besteht aus drei 32-Bit-Koordinaten (12 Byte).
Statt die maximal 3.600 Eckpunkte vollständig zu speichern, nutzt
unser eigenständiger C89-Leser 8 Cacheblöcke mit je 8 Eckpunkten:
64 × 12 = 768 Byte Nutzdaten. Die Verwaltung kommt hinzu (824 Byte
für den gesamten Kontext auf dem dokumentierten Linux-x86-64-Host).

Der Leser behält den bestehenden FILE-Zeiger bei, merkt die aktuelle
Dateiposition und stellt sie nach einem Cache-Miss wieder her. Ein
Cache-Hit benötigt keinen zusätzlichen Streamzugriff. Eine teilweise
gefüllte letzte Seite bleibt durch die Eckpunktzahl begrenzt; ein
fehlgeschlagener Lesevorgang wird nicht gecacht.

| Blöcke × Eckpunkte | Nutzdaten | Logische Blockladungen |
|---|---:|---:|
| 1 × 1 | 12 B | 53.583 |
| 4 × 4 | 192 B | 16.478 |
| 4 × 8 | 384 B | 9.677 |
| 4 × 16 | 768 B | 5.691 |
| 4 × 32 | 1.536 B | 3.494 |
| **8 × 8** | **768 B** | **6.709** |
| 8 × 16 | 1.536 B | 3.997 |
| 8 × 32 | 3.072 B | 2.134 |
| 16 × 4 | 768 B | 9.482 |

Der gewählte Kompromiss spart 98,2 % des maximalen Tabellen-
Nutzdatenvolumens und rund 87,5 % der logischen Ladevorgänge
gegenüber Einzelzugriffen mit einem Ein-Eckpunkt-Cache. Er ist
keine empirisch bewiesene Laufzeitoptimierung für DOS; echte
Festplattenzugriffe und die Standardbibliothekspufferung wurden
in diesem Schritt nicht gemessen.

Dokumentiert sind 26/26 synthetische Tests und 53.704 bytegenaue
Koordinatenvergleiche bei unveränderter Dateiposition. Der Leser
reserviert selbst keinen dynamischen Speicher; der Aufrufer legt
die Speicherlebenszeit seines Kontexts fest. Er ist noch nicht
in den vollständigen räumlichen Validator eingebunden.

Referenzen: [PR #74](https://github.com/ixylon88/DescentMaster-Revival/pull/74),
[Messaufbau und alle Cache-Varianten](../file-formats/D1_SPATIAL_RESEARCH.md),
[Werkzeuganleitung](../../modern/tools/README.md).

## 12. Festkomma-Normalen und Ebenenabstände

![Normalenkonstruktion aus zwei Kanten](figures/normal-construction.svg)

### Mathematische Grundlage

Für drei Punkte A, B und C verwendet Descent die aufeinanderfolgenden
Kantenvektoren

$$
\mathbf u=B-A,\qquad \mathbf v=C-B.
$$

Eine normierte Flächennormale ist bei nichtverschwindendem Kreuzprodukt

$$
\mathbf n=\frac{\mathbf u\times\mathbf v}{\lVert\mathbf u\times\mathbf v\rVert}.
$$

Für eine Ebene mit Normaleneinheitsvektor n und einem Punkt A in der
Ebene ist der vorzeichenbehaftete Abstand eines Punkts P mathematisch

$$
d=\mathbf n\cdot(P-A).
$$

Das Vorzeichen beschreibt die Seite der Ebene. Bei exakten
Rechnungen verändert positive Skalierung der beiden Kanten die
Richtung der normierten Kreuzproduktnormale nicht.

### Das Original rechnet anders als ideale Mathematik

16.16-Festkommazahlen stellen reelle Werte als signed 32-Bit-Rohwert r
mit der Skalierung r / 65536 dar. Der darstellbare Bereich ist
−32768 bis 32768 − 1/65536, die Auflösung ist 1/65536.

Die veröffentlichte x86-Implementierung skaliert beide Kanten vor
dem Kreuzprodukt **separat**, damit Über- und Unterläufe vermieden
werden. Sie verwendet dabei die bitweise ODER-Verknüpfung der
Beträge der drei Komponenten, nicht bloß ihr Maximum.
Anschließend erfolgen Kreuzprodukt, Vektorlänge und Normierung.

Bitverschiebung und Division runden verschieden: Der arithmetische
Rechtsshift entspricht einer Abrundung negativer Zahlen in Richtung
−∞, während die signed x86-Division in Richtung 0 abschneidet.
Die ursprüngliche Quadratwurzelroutine verwendet Newton-Iteration
mit tabellarischer Startschätzung und optimierten Schleifendurchläufen.

Eine synthetische, mathematisch nichtkollineare Punktfolge kann
nach der Skalierung eine Nullnormale ergeben, wenn ihre kleine
positive senkrechte Komponente weggerundet wird. Die entsprechende
negative Komponente kann dagegen durch den arithmetischen Shift
erhalten bleiben. Die exakte Kollinearitätsprüfung ersetzt die
gerundete Normalenberechnung also nicht.

### Kampagnenweiter Abgleich (#76)

Die dokumentierte Untersuchung umfasst alle 30 eingebetteten RDLs
der bereitgestellten Registered-Installation, einschließlich drei
Geheimlevel (15.333 Segmente, 91.998 Seiten).

| Beobachtung | Anzahl |
|---|---:|
| Mathematisch außerhalb der absoluten Ebenentoleranz | 16.538 |
| Im Festkomma-Referenzmodell außerhalb | 16.648 |
| Unterschiedliche anfängliche Schwellenentscheidungen | 394 |
| Exakt innerhalb, Modell außerhalb | 252 |
| Exakt außerhalb, Modell innerhalb | 142 |
| Verschwindende kanonische Normalen (beide Ansätze) | 0 |

Beispiel: Level 1, Segment 108, Seite 3 (nullbasiert) ist
mathematisch innerhalb, im Modell ergibt sich +258.
Geheimlevel 3, Segment 51, Seite 0 liegt mathematisch außerhalb,
im Modell ergibt sich +201.

Eine mathematisch genauere Rechnung kann also zu einem anderen
Ergebnis führen als die ursprüngliche Rechnung. Die Zahlen beziehen
sich auf die **erste** Ebenenentscheidung, nicht auf den später
endgültig festgelegten Seitentyp.

Das Python-Referenzmodell wurde aus den veröffentlichten
Assemblerquellen hergeleitet. Die damaligen Berichte nennen
15 gezielte Tests und 120.000 Quadratwurzel-Vergleiche ohne
Abweichung zur unabhängigen Nächstwert-Formel. Die ursprünglichen
Assemblerfunktionen bzw. das Retail-EXE wurden hierbei nicht
ausgeführt; es handelt sich nicht um einen bitgenauen
Original-EXE-Nachweis.

Referenzen: [PR #76](https://github.com/ixylon88/DescentMaster-Revival/pull/76),
[VECMAT.ASM](https://github.com/videogamepreservation/descent/blob/master/VECMAT/VECMAT.ASM),
[FIX.ASM](https://github.com/videogamepreservation/descent/blob/master/FIX/FIX.ASM),
[FIX.INC](https://github.com/videogamepreservation/descent/blob/master/FIX/FIX.INC),
[ausführliche Arithmetikforschung](../file-formats/D1_SPATIAL_RESEARCH.md).

## 13. Portable breite Arithmetik in ANSI C89

![Breite Arithmetik aus zwei Wörtern](figures/wide-arithmetic.svg)

Das Original nutzt breite Zwischenresultate für Festkommaprodukte.
Unser portabler Kern soll weder `long long` (nicht ANSI C89) noch
eine Gleitkommaeinheit voraussetzen. Daher stellt er einen 64-Bit-
Zwischenwert als zwei explizit auf 32 Bit begrenzte Wörter dar:

```c
typedef struct Wide {
    unsigned long hi, lo;
} Wide;
```

Multiplikation erfolgt mit 16-Bit-Teilprodukten, Additionen mit
expliziten Überträgen. Die Maskierung ist auch auf Hosts wichtig,
auf denen `long` 64 Bit groß ist. Negative Rundungsrichtungen sind
explizit implementiert, da bestimmte negative Operationen in C89
nicht portabel definiert sind.

Für die beschränkte Vektorlänge verwendet der portable Baustein
eine binäre Suche nach der nächsten ganzzahligen Quadratwurzel
statt einer direkten Nachbildung der Newton-Schleife. Eine
Übereinstimmung ist im untersuchten Bereich getestet, nicht für
sämtliche theoretisch möglichen Zwischenwerte bewiesen.

Der damalige #77-Bericht dokumentiert:

| Vergleich | Anzahl |
|---|---:|
| Gezielte C89-Tests auf Linux (breiteres long) | 21/21 |
| Erzeugte Normalen-/Distanzvergleiche | 60.000 |
| Kanonische Normalen der Kampagne | 91.998 |
| Ebenenabstände der Kampagne | 91.998 |
| Gesamte Modellvergleiche | 243.996 |

Keine Abweichung gegenüber dem Python-Referenzmodell; ASan und
UBSan bei den fokussierten Tests ohne gemeldeten Fehler. Die
i386-Objektkompilierung wurde berichtet, lokale 32-Bit-Ausführung
war mangels libc-Entwicklungsbibliotheken nicht möglich.
Die beiden Windows-CI-Pipelines von #77 waren erfolgreich.
Echte DOS-/Win16-Tests und der Vergleich mit ausgeführtem
Original-Assembler stehen noch aus.

Der Baustein benötigt keine dynamische Speicherallokation und
ist noch nicht in die produktive räumliche Save-Validierung
eingebunden.

Referenz: [PR #77](https://github.com/ixylon88/DescentMaster-Revival/pull/77),
[Implementierungs- und Testdetails](../file-formats/D1_SPATIAL_RESEARCH.md).

## 14. Triangulierung und ihre Rücknahme

![Triangulierung und erneute Einstufung als Viereck](figures/detriangulation.svg)

Die Engine kann eine Seitenfläche als Viereck oder als zwei Dreiecke
darstellen, getrennt durch eine der Diagonalen 0–2 oder 1–3.
Die kanonische Normale wird anhand der drei kleinsten globalen
Eckpunkt-IDs konstruiert; die Orientierung wird anschließend angepasst.
Das soll Rundungsunterschiede bei umgekehrter Umlaufrichtung
reduzieren.

Wird eine Seite zunächst als nichtplanar eingestuft, wählt die
Engine bei internen Verbindungen die Diagonale über den kleinsten
globalen Eckpunkt. Bei äußeren Seiten bestimmt ein Skalarprodukt
die Wahl. Anschließend werden die beiden gegenüberliegenden
Punkte gegen die jeweils andere Dreiecksebene geprüft.
Die später verwendete Vorzeichenklassifikation lautet:

| Vorzeichen | Bedingung für Rohabstand d |
|---|---|
| +1 | d > 250 |
| 0 | −251 ≤ d ≤ 250 |
| −1 | d < −251 |

Ist eines der beiden Vorzeichen null oder sind die Vorzeichen
verschieden, kehrt die Seite zur Viereckrepräsentation zurück.
Die Toleranz ist wegen der Festkommarundung asymmetrisch.

### Zwei Varianten der Normalenverwaltung

Der Originalquelltext besitzt eine Variante mit gespeicherten
Normalen und eine mit `COMPACT_SEGS`. Sie berechnen die
Dreiecksnormalen interner Verbindungen teilweise in unterschiedlicher
Eckpunktreihenfolge. In exakter Mathematik wäre das häufig
unproblematisch; in Festkommaarithmetik entstehen unterschiedliche
Rundungsresultate.

| Modellbefund, 30 Kampagnenlevel | Gespeicherte Normalen | COMPACT_SEGS |
|---|---:|---:|
| Seiten | 91.998 | 91.998 |
| Endgültiges Viereck | 75.918 | 75.919 |
| Endgültige Diagonale 0–2 | 8.075 | 8.074 |
| Endgültige Diagonale 1–3 | 8.005 | 8.005 |
| Zurückgenommene Triangulierung | 568 | 569 |
| Verschwindende endgültige Normale | 0 | 0 |

Bei 17 Seiten unterscheiden sich die endgültigen Seitentypen,
bei 2.704 Seiten mindestens eine Normalenkomponente. Die zehn
synthetischen Modelltests enthalten auch einen gezielten
profilabhängigen Fall. Diese Zahlen sind Vergleiche zwischen zwei
quelltextbasierten Modellen, keine festgestellten Engine-Fehler.
Das konkrete Profil des veröffentlichten DOS-EXE ist noch
unabhängig zu bestätigen. Das Modell rekonstruiert noch keine
Cache-Historie, späteren Reparaturen oder Kollisionsmasken.

Referenz: [PR #78](https://github.com/ixylon88/DescentMaster-Revival/pull/78),
[GAMESEG.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESEG.C),
[räumliche Geometrieforschung](../file-formats/D1_SPATIAL_RESEARCH.md).

## 15. Aktueller Stand und nächste Schritte

Bis zu diesem archivierten Stand sind die Struktur-, Ressourcen-,
Textur-, Topologie-, KI-Pfad- und Stationsprüfungen in einem gemeinsamen
Forschungsvalidator zusammengeführt. Der zuletzt dokumentierte
integrierte Lauf (#71) umfasst 17/17 Originalspielstände am exakten
Dateiende und die gezielten Manipulationen. Die folgenden räumlichen
Bausteine und Referenzmodelle sind **noch separat**.

Die noch offenen Punkte sind insbesondere:

- Originales DOS-Buildprofil und Vergleich mit ausgeführter
  Originalarithmetik, danach portable C89-Seitenkonstruktion.
- Räumliche Segmentgrenzen, tatsächliche Punkt-in-Segment-Regeln
  sowie Objekt- und KI-Punktkoordinaten.
- Übrige aktive Zustands-/Ressourcenregeln, zwischen-Level-Fälle,
  eindeutige Installations-/Missionsidentität.
- Vollständiges gemeinsames Sicherheitskonzept für Eingabe und
  tatsächliche Ausgabe, Restore, Export und Originalspiel-Rundläufe.
- Echte DOS-/Win16-Speicher- und Laufzeitmessungen, klare
  Fehlerdiagnosen bei Speichermangel (#68).

Für die manuellen Windows-95-/XP-Tests ergänzt #78 ein separates
Legacy-CI-Paket mit Normalen-, Koordinaten- und Kollinearitätstests.
Die erwarteten Testzahlen sind 20, 26 und 13, also zusammen 59
Prüfungen ohne Fehler auf 32-Bit-long-Hosts. Ein erfolgreiches
CI-Build auf einem modernen Windows-Host ist nicht dasselbe wie
eine bestätigte Ausführung unter historischen Windows-Versionen.
Die genaue Anleitung steht im [Werkzeug-README](../../modern/tools/README.md).

**Fortschreibung:** Bei jedem weiteren technischen PR wird dieser
Bericht im selben PR um die neue Erklärung, relevante Mathematik,
Diagramme, Befunde, Testumfang und offene Grenzen ergänzt. Frühere
Abschnitte werden nicht stillschweigend überschrieben; Korrekturen
werden nachvollziehbar vermerkt. Der Bericht und die Abbildungen
sollen ohne Zugriff auf frühere Chats verständlich bleiben.

### Weiterführende technische Quellen

- [D1 Registered DGSS v7](../file-formats/D1_REGISTERED_VALIDATION.md)
- [Historische Formate](../file-formats/D1_HISTORICAL_FORMATS.md)
- [PIG-Metadaten](../file-formats/D1_PIG_METADATA.md)
- [Segmentgeometrie und Referenzen](../file-formats/D1_SEGMENT_GEOMETRY.md)
- [Räumliche Geometrie, Cache und Festkomma](../file-formats/D1_SPATIAL_RESEARCH.md)
- [Waffenreferenz](../../modern/WEAPONS.md)
- [Reproduzierbare Forschungs- und Testwerkzeuge](../../modern/tools/README.md)
- [Projektübergabe](../project-handoff.md)


## 16. Welche Normalenverwaltung steckt im ausgelieferten Descent?

Die offene Frage aus Abschnitt 14 ist für die originale DOS-Version
Registered 1.5 (5. Januar 1996) geklärt: **Sie speichert die Normalen
direkt in jeder Segmentseite.** Das folgt nicht nur aus dem Makefile,
sondern aus einer statischen Untersuchung der bereits zuvor per
SHA-256 identifizierten Original-EXE.

![Vergleich der beiden möglichen Seiten- und Segmentlayouts](figures/released-normal-layout.svg)

Ein Vektor besteht aus drei 32-Bit-Festkommazahlen, also 12 Bytes.
Zwei Normalen benötigen 24 Bytes. Die normale Seite ist 80 Bytes
groß, die kompakte wäre 56 Bytes groß. Die Differenz bei sechs Seiten
eines Segments beträgt 144 Bytes. Bei 900 reservierten Segmentplätzen
entspricht das 129.600 Bytes bzw. 126,5625 KiB, ohne den Cache der
kompakten Alternative zu berücksichtigen.

Der Binärbefund ist wesentlich stärker als ein bloßer Größenvergleich:
Die Seitenkonstruktion schreibt im Viereckpfad denselben Vektor an
Offset 56 und Offset 68. Auch die Rücknahme einer Triangulierung
schreibt beide Vektoren. Segment- und Seitenzugriffe verwenden
520 bzw. 80 Bytes Abstand. Das entspricht der gepackten
nicht-EDITOR-Struktur mit gespeicherten Normalen.

Die früheren 17 Typ- und 2.704 Normalenunterschiede bleiben
Modellvergleiche; wir haben nun aber die passende Variante für die
nächste C89-Implementierung identifiziert. Es ist nicht nötig, das
gesamte Original-Segmentarray in den Editor zu übernehmen. Wir
können die jeweils benötigte Seite lokal konstruieren.

Referenzen: [PR #87](https://github.com/ixylon88/DescentMaster-Revival/pull/87),
[technischer Nachweis und Reproduktion](../file-formats/D1_SPATIAL_RESEARCH.md#released-dos-registered-15-profile--binary-confirmation),
[Werkzeug-README](../../modern/tools/README.md),
[Originalstruktur](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SEGMENT.H),
[Original-Seitenkonstruktion](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C).
Fünf synthetische Prüffälle sowie der statische Referenzlauf bestanden;
keine Originalspielausführung, keine C89-Seitenkonstruktion und keine
neue Schreibfreigabe in diesem Schritt. Der frühere offene Profilpunkt
in Abschnitt 15 ist damit für diesen Fingerabdruck erledigt; der
Laufzeitvergleich bleibt offen.

## 17. Die Seitenkonstruktion in portablem C89

Für das in #87 bestätigte Stored-Normals-Profil gibt es jetzt einen
eigenständigen Baustein. Er bekommt vier globale Eckpunktnummern und
ihre Koordinaten sowie die Information, ob ein Nachbarsegment
existiert. Er liefert den zunächst gewählten und den endgültigen
Seitentyp sowie zwei Normalen. Die schon getestete Festkommaarithmetik
wird wiederverwendet; es ist kein globales Normalenarray erforderlich.

![Die drei möglichen Seitenrepräsentationen](figures/c89-side-types.svg)

Die erste Ebenenprüfung benutzt das symmetrische Intervall
[-250,250]. Für die Rücknahme einer Triangulierung werden hingegen
die beiden gegenüberliegenden Punkte gegen die jeweils andere
Dreiecksebene geprüft und nach [-251,250] klassifiziert. Nur zwei
gleiche, von null verschiedene Vorzeichen behalten die Triangulierung.
Dieser Unterschied ist beabsichtigt und kommt aus den ursprünglichen
Regeln der Engine.

| Lokaler Vergleich | Anzahl | Abweichungen |
|---|---:|---:|
| Gezielte C89-Tests, mit Sanitizern | 15 | 0 |
| Generierte Seiten, beide Verbindungsarten | 40.000 | 0 |
| Seiten der 30 Original-Kampagnenlevel | 91.998 | 0 |

Dabei wurden jeweils beide Seitentypen und alle sechs
Normalenkomponenten gegen das bisherige Python-Modell geprüft.
Das ist ein erfolgreicher Modellvergleich, aber kein Nachweis
der Laufzeitgleichheit mit der Original-EXE. Die neue Funktion
ist noch nicht in den Produktionsvalidator eingebunden.
DOS-/Win16-Laufzeit und Speicherbedarf bleiben separat zu messen.
Die räumliche Punktklassifikation ist der nächste Schritt.

Quellen: [PR #88](https://github.com/ixylon88/DescentMaster-Revival/pull/88),
[technische Dokumentation](../file-formats/D1_SPATIAL_RESEARCH.md),
[Werkzeuganleitung](../../modern/tools/README.md) und
[GAMESEG.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C).

## 18. Punkt-in-Segment: zwei Ebenen, zwei logische Regeln

Die Originalfunktion get_seg_masks in GAMESEG.C unterscheidet
zwei Faltungsarten. Für eine Dreiecksseite sei A bzw. B die Aussage
d >= -250 für die jeweilige nach innen orientierte Ebene. Der
kleinere globale Eckpunkt auf der gemeinsamen Diagonale ist der
Bezugspunkt. Der kleinere der beiden gegenüberliegenden Eckpunkte
wird gegen die andere Dreiecksebene geprüft.

![Logische Verknüpfung der Halbebenen](figures/point-containment.svg)

Ist dessen Abstand größer als +250, gilt A UND B für innen;
sonst A ODER B. Die numerische Toleranz beträgt 250/65536
Welteinheiten. Die Grenze -251 ist bei der Punktprüfung bereits
außen, anders als bei der früheren Rücknahme einer Triangulierung.
Ein Segment liefert sechs Bits: Ein gesetztes Bit kennzeichnet eine
verletzte Seitenbedingung. Eine leere Maske ist nicht dasselbe
wie ein fehlgeschlagener Aufruf.

| Lokale Prüfung | Ergebnis |
|---|---:|
| C89-Prüfungen mit Sanitizern | 17/17 |
| Generierte Seiten-Punkt-Vergleiche | 40.000 ohne Abweichung |
| Originallevel | 30 |
| Segment-Punkt-Vergleiche | 45.999 ohne Abweichung |

Alle 15.333 Eckpunktmittelwerte liegen nach dem Modell innerhalb.
25 Proben des jeweils ersten lokalen Eckpunkts werden jedoch als
außerhalb eingestuft. Alle 15.333 gezielt weiter außen liegenden
x-Proben werden als außerhalb klassifiziert. Das ist ein wichtiger
Unterschied zwischen mathematischer Geometrie und gerundeter
Engine-Repräsentation; die Ursachen der Eckpunktbefunde sind noch
zu untersuchen. Diese Ergebnisse sind keine Schreibfreigabe.

Quellen: [PR #89](https://github.com/ixylon88/DescentMaster-Revival/pull/89),
[GAMESEG.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C),
[technische Dokumentation](../file-formats/D1_SPATIAL_RESEARCH.md),
[Werkzeuganleitung](../../modern/tools/README.md).
Noch keine Prüfung gespeicherter Objekt- oder KI-Koordinaten,
keine Laufzeitausführung der Original-EXE und keine Integration
in den Produktionsvalidator.

## 19. Erste räumliche Prüfung gespeicherter Spielzustände

![Vom gespeicherten Punkt zur Segmentmaske](figures/saved-point-validation.svg)

Nach #89 werden erstmals die tatsächlichen gespeicherten Positionen
gegen die jeweilige Originallevelgeometrie geprüft. Dazu werden
Objektmittelpunkte aus den gepackten 264-Byte-Objektdatensätzen
und die von lebenden KI-Objekten referenzierten 16-Byte-Pfadpunkte
gelesen. Nicht belegte Objektplätze und unreferenzierte Pfadpunkte
können alte Daten enthalten und werden nicht als aktive Positionen
interpretiert.

Zehn ausdrücklich zugeordnete DGSS-v7-Spielstand/Level-Paare ergeben
922 aktive Objekte und 103 referenzierte KI-Pfadpunkte. Alle 1.025
Positionen werden in ihrem angegebenen Segment akzeptiert; C89 und
Python stimmen in jeder sechs Bit breiten Maske überein. Für zehn
Objekte und sechs KI-Punkte wurde jeweils nur die 12-Byte-Position
in einer Arbeitsspeicherkopie verändert. Alle 16 Veränderungen
erzeugen eine von null verschiedene Maske. Die Originaldateien
blieben unverändert. Sieben synthetische Extraktionstests bestehen.

Das ist noch keine produktive Ablehnungsregel. Die originale Engine
kann über find_point_seg und update_object_seg ein Objekt neu
zuordnen; fix_object_segs kennt außerdem eine Reparaturposition.
Ein Pfadpunkt auf einer gemeinsamen Seite kann zu mehr als einem
Segment passen. Die frühere Eckpunktbeobachtung aus Abschnitt 18
bleibt ebenfalls offen. Die jetzige Stichprobe umfasst nur zehn
der früheren 17 Referenzpaare und verwendet das bestätigte 1.5-Modell
auch diagnostisch für ältere v7-Speicherstände; sie bestätigt nicht
deren jeweilige EXE-Variante. Keine Laufzeitprüfung des Originalspiels.

Das nächste Ziel ist die Integration des bereits vorhandenen
begrenzten Koordinatenlesers in die gemeinsame C89-Prüfung.
Bis dahin ist der neue Python-Helfer ein Forschungswerkzeug, das
die bestehende C89-Punktfunktion aufruft, kein Teil des Schreibpfads.

Quellen: [PR #90](https://github.com/ixylon88/DescentMaster-Revival/pull/90),
[OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C),
[GAMESEG.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C),
[technische Details und Messwerte](../file-formats/D1_SPATIAL_RESEARCH.md),
[Werkzeug-README](../../modern/tools/README.md).

## 20. Vom Forschungsmodell zur gemeinsamen Streaming-Prüfung

![Datenfluss der gemeinsamen räumlichen Diagnose](figures/streaming-position-check.svg)

Der gemeinsame C89-Parser erhält einen optionalen Diagnosepfad.
Die bisherige Topologieprüfung darf hierfür ihre Eckpunktnummern
behalten. Aus dem bereits geöffneten und geprüften RDL- bzw.
HOG-Datenstrom werden die Koordinaten über den bestehenden Cache
gelesen. Es wird nur ein Segment mit acht Punkten aufgebaut,
nicht das gesamte Normalen- oder Koordinatenarray der Engine.

Die 900 möglichen Segmentplätze erfordern im Index maximal
900 × 8 × 2 = 14.400 Bytes auf den vorgesehenen 16-Bit-short-Zielen.
Der Cache enthält 768 Bytes Nutzdaten; dazu kommen Verwaltungsdaten,
lokale Vektoren und der bestehende Parser. Dies ist eine Berechnung
der Datenstruktur, keine gemessene Spitzenbelegung. Bei kleineren
Leveln reserviert der neue optionale Index mehr als die bisherige
temporäre, an die Segmentanzahl angepasste Topologietabelle.

Ein gültiger Diagnoseaufruf kann außerhalb liegende Punkte melden.
Ein Fehler bei der Koordinatenbeschaffung oder Festkommarechnung
ist hingegen ein Fehlerstatus, keine leere gültige Maske. Der
Bericht enthält die Anzahl geprüfter Objekte und aktiver KI-Punkte
sowie Anzahl, ersten Datei-Offset und Seitenmaske der Auffälligkeiten.
Bei einem späteren Parserfehler werden Teilergebnisse verworfen.
Die Ergebnisse autorisieren noch keine Schreiboperation.

Ein synthetisches Würfellevel mit zwei Objekten und zwei aktiven
KI-Punkten wurde lokal mit dem bisherigen Modell überprüft. Vier
Originalpositionen des Fixtures wurden akzeptiert, zwei veränderte
Koordinaten ergaben jeweils die Maske 0x08. Der neue Python-Helfer
ist kompiliert; seine Git-Blob-ID stimmt mit dem PR überein.
Sieben vollständige Integrationstests sind in der CI vorbereitet,
aber noch nicht ausgeführt. Der neue gemeinsame C89-Pfad und
die früheren privaten Referenzpaare wurden hier noch nicht lokal
durchlaufen. Keine Aussagen über tatsächliche DOS-/Win16-Laufzeit.

Quellen: [PR #91](https://github.com/ixylon88/DescentMaster-Revival/pull/91),
[technische Details](../file-formats/D1_SPATIAL_RESEARCH.md),
[Werkzeuganleitung](../../modern/tools/README.md), [PR #90](https://github.com/ixylon88/DescentMaster-Revival/pull/90).

## 21. Warum ein Originaleckpunkt außerhalb liegen kann

![Auswertung der Eckpunktmasken](figures/corner-mask-audit.svg)

Nun wurden alle acht Eckpunkte jedes der 15.333 Kampagnensegmente
untersucht. Von 122.664 lokalen Eckpunktvorkommen werden 326 im
eigenen Segment als außerhalb klassifiziert; darunter erneut die
25 lokalen Eckpunkte null. Bei 315 akzeptiert ein direkter Nachbar
die Position, bei drei ein anderes Segment mit derselben globalen
Eckpunkt-ID. Acht finden selbst bei vollständiger Modellprüfung
des Levels kein akzeptierendes Segment.

Von 329 verletzten Seitenbedingungen betreffen 327 Vierecke,
davon 316 nach einer zurückgenommenen Triangulierung. Bei einem
solchen Viereck wird eine einzige Ebene für vier möglicherweise
nicht koplanare Punkte verwendet. Von den 327 Viereckbefunden
liegen 139 nach dem idealen, ganzzahlig berechneten Ebenenabstand
noch innerhalb der Toleranz. Das ist keine neue Validierungsregel:
Die Originalarithmetik entscheidet nicht immer wie die ideale
Ebene. Das erklärt einen Teil der Abweichungen, ohne die Geometrie
als fehlerhaft zu deklarieren.

Die Originalquelle unterscheidet die Suche nach dem passenden
Segment, das Umhängen von Objekten und die Reparaturposition.
KI-Sicherheitsstützpunkte erhalten zusätzlich einen Versatz
von 1/16 in Richtung des Zielsegments. Ein Modellbefund
darf weder automatisch als Reparaturauftrag noch als Beweis
eines beschädigten Spielstands behandelt werden.

Die CI von #91 bestätigt sieben integrierte synthetische Fälle
und 258 bestehende Strukturtests; alle drei Compilerjobs waren
erfolgreich. Die neue Eckpunktuntersuchung stimmt für alle
122.664 Masken zwischen Python und C89 überein. Fünf synthetische
Ebenenprüfungen bestanden; Original-HOG unverändert. Keine
Originalspielausführung und keine neue integrierte private
Spielstandprüfung. Ein Linux-Testartifact mit eigener CLI und
Punktbibliothek ist für den privaten Streaming-Test vorgesehen.

Quellen: [PR #92](https://github.com/ixylon88/DescentMaster-Revival/pull/92),
[technische Details](../file-formats/D1_SPATIAL_RESEARCH.md),
[Werkzeuganleitung](../../modern/tools/README.md), [PR #91](https://github.com/ixylon88/DescentMaster-Revival/pull/91),
[GAMESEG.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C),
[OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C),
[AIPATH.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C).

### Nachtrag: 21 echte Spielstände im integrierten Validator

Mit dem neuen privaten Variantenbestand und dem verifizierten
Linux-CI-Artefakt aus #92 ist die zuvor offene integrierte Prüfung
ausgeführt worden. Die beiden Archive enthalten 22 Pilotendateien
und 34 Spielstanddateien als Vorkommen. Davon gehören 21 zum
DGSS-v7-Format; die anderen Formate bleiben hier unvalidiert.

| Teilbestand | Spielstände | Objektmittelpunkte | Aktive KI-Pfadpunkte |
|---|---:|---:|---:|
| Hauptarchiv | 14 | 1.196 | 169 |
| Besondere Zustände | 7 | 601 | 122 |
| Gesamt | 21 | 1.797 | 291 |

Alle 2.088 Positionen wurden im angegebenen Segment akzeptiert;
alle 21 Dateien wurden bis zum exakten Dateiende verarbeitet.
Eine unabhängige Extraktion bestätigt die Anzahlen aktiver
Datensätze. Die sieben besonderen Zustände wurden mit den
bereitgestellten Registered-1.5-Ressourcen als ausdrücklich
gewählter Referenz geprüft. Darunter ist ein Geheimlevel.

In 35 getrennten temporären Negativtests (21 Objekte, 14 KI-Punkte)
wurde nur die x-Koordinate geändert, ohne Segmentnummer oder andere
Datensatzbytes zu ändern. Der gemeinsame C89-Parser meldete in
jedem Fall genau die betreffende Position mit korrektem Datei-Offset
und nichtleerer Seitenmaske. Die Originalarchive blieben unverändert.
Der Diagnosemodus meldet solche Befunde; er ist keine Schreibsperre.

Quellen und Reproduktion:
[PR #92](https://github.com/ixylon88/DescentMaster-Revival/pull/92),
[technische Details](../file-formats/D1_SPATIAL_RESEARCH.md),
[Werkzeuganleitung](../../modern/tools/README.md),
[Linux-CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/48996016061).
Keine erneute Ausführung des Originalspiels und keine vollständige
Validierung anderer Speicherformate. Die genaue Identität und
Spielzustandsbedeutung der sieben Spezialfälle sowie die Laufzeit
historischer Varianten bleiben separat zu bestätigen.

## 22. Vier räumliche Diagnosezustände

![Begrenzte Suche nach einem akzeptierenden Segment](figures/bounded-position-lookup.svg)

Die bisherige Maske beantwortet lediglich, ob der gespeicherte
Mittelpunkt im angegebenen Segment akzeptiert wird. Die neue
optionale C89-Suche prüft bei einer Abweichung zunächst direkte
Nachbarn und dann die übrigen Segmente, bis ein Kandidat gefunden
ist. Die gespeicherte Segmentnummer hat Vorrang, selbst wenn ein
Punkt auf einer gemeinsamen Fläche auch zu einem Nachbarn passt.

Es gibt vier Zustände: angegebenes Segment akzeptiert, alternatives
Segment akzeptiert, kein Kandidat und Berechnungsfehler. Der dritte
Zustand setzt voraus, dass alle nötigen Prüfungen erfolgreich
ausgeführt wurden. Ein Berechnungsfehler wird nicht als räumliche
Ablehnung interpretiert. Die Suche benötigt höchstens 900 Abfragen
pro Position; ohne Rekursion und zusätzliche Besuchstabelle.
Das ist eine Existenzsuche, nicht die originale rekursive
Suchreihenfolge oder eine Kollisionsprüfung.

Die bisherigen Schnittstellen bleiben erhalten; der zusätzliche
Aufruf --locate-positions liefert die neuen Zähler und je Kategorie
den ersten alternativen Segmentkandidaten mit Koordinatenoffset.
14 neue C89-Tests und sieben synthetische Integrationstests
sind erfolgreich; insgesamt 31 Punktprüfungen. GCC/Linux, MSVC
und Open Watcom bestanden die CI. Lokal wurden die neue
Punktfunktion und ihre Tests mit Sanitizern gegen die bereits
vorhandene Arithmetikbibliothek kompiliert und geprüft. Das neue
verifizierte Linux-CI-Artefakt lief außerdem lokal gegen alle 21
Referenzspielstände: 1.797 Objektpositionen, 291 KI-Pfadpunkte,
keine Originalabweichung. Alle 35 gezielten Koordinatenmutationen
wurden als ohne Segmentkandidaten gemeldet. Die Originalarchive
blieben unverändert. Positive Alternativen wurden synthetisch,
nicht in den privaten Originalspielständen beobachtet. Die beiden abschließenden
CI-Läufe von #92 waren erfolgreich. Es findet keine Reparatur,
kein Umhängen und keine neue Schreibsperre statt.

Quellen: [PR #93](https://github.com/ixylon88/DescentMaster-Revival/pull/93),
[technische Details](../file-formats/D1_SPATIAL_RESEARCH.md),
[Werkzeuganleitung](../../modern/tools/README.md), [PR #92](https://github.com/ixylon88/DescentMaster-Revival/pull/92).

## 23. Räumliche Diagnose und Bearbeitungsfreigabe trennen

![Räumliche Voraussetzung für die spätere Schreibfreigabe](figures/position-prerequisite.svg)

Bisherige Ergebnisse beantworten die geometrische Frage. Nun gibt es
eine getrennte, konservative C89-Entscheidung für die spätere Freigabe.
Wenn alle aktiven Objektmittelpunkte und KI-Pfadpunkte im gespeicherten
Segment akzeptiert werden, ist die räumliche Voraussetzung erfüllt.
Eine alternative Zuordnung oder ein fehlender Kandidat führt zunächst
zu einem Prüfvorbehalt. Ein Berechnungs- oder Parserfehler bedeutet,
dass die Prüfung nicht möglich war, und hat immer Vorrang.

Das bedeutet nicht, dass ein solcher Originalspielstand beschädigt
sein muss. Die ursprüngliche Engine kennt Korrekturen von
Objektzuordnungen; die KI erzeugt eigene Pfadstützpunkte. Unsere
21 Referenzspielstände zeigen keine räumliche Abweichung, während
die Eckpunktuntersuchung legitime Originalgeometrie mit nichtleeren
Masken gefunden hat. Deshalb keine pauschale größere Toleranz,
keine automatische Reparatur, kein stiller Ausnahmefall.
Die Entscheidung ist für beide Datensatzarten konservativ gleich,
die Diagnose bleibt getrennt.

Lokal bestanden 32 gezielte C89-Prüfungen mit Sanitizern. Sieben
zusätzliche Aufrufe der synthetischen integrierten Prüffälle sind
in der CI eingerichtet; der private Batch kann die Entscheidung
nun mit dem Diagnosebericht vergleichen. Die vollständigen neuen
CLI-/Privattests sind noch nicht lokal ausgeführt. Die eigentliche
Bearbeitungsfreigabe muss zusätzlich Format, Ressourcenidentität,
alle weiteren Zustandsprüfungen und die unabhängige Prüfung
der geplanten und tatsächlich geschriebenen Bytes umfassen.

Quellen: [PR #94](https://github.com/ixylon88/DescentMaster-Revival/pull/94),
[technische Details](../file-formats/D1_SPATIAL_RESEARCH.md),
[Werkzeuganleitung](../../modern/tools/README.md),
[PR #93](https://github.com/ixylon88/DescentMaster-Revival/pull/93),
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C),
[OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C),
[AIPATH.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C).

## 24. Änderungsplan und tatsächliche Bytes unabhängig prüfen

![Unabhängiger Soll-Ist-Vergleich beim Speichern](figures/edit-integrity.svg)

Der bisherige Schreiber prüft, ob die fertige Datei genau dem
Änderungsplan entspricht. Ein Fehler im Plan könnte damit trotzdem
unerkannt bleiben. Deshalb gibt es jetzt eine getrennte C89-Prüfung,
die aus dem unveränderten Original und der unabhängig übergebenen
Benutzeranforderung das erwartete Bytebild für den gepackten
D1-Spielerblock bestimmt. Sie ruft den vorhandenen Planer nicht auf.

Für die Eingabewerte wird genau die beabsichtigte Gruppe berücksichtigt:
Leben, Energie/Schild, Besitzmasken, Inventar, Munition, zeitliche
Effekte und der rohe Laserwert. Nicht ausgewählte Felder sowie
unbekannte Bits bleiben erhalten. Insbesondere ändert das Abschalten
eines zeitlichen Effekts nicht dessen historischen Zeitstempel.
Nur eine ausdrücklich gewünschte Erneuerung übernimmt GameTime.
Der Sollplan enthält ausschließlich tatsächlich verschiedene Bytes
(bei D1 höchstens 36). Jede Abweichung oder ausgelassene Änderung
führt zu einem Fehler.

Die zweite Prüfung vergleicht die tatsächlich erzeugte temporäre
Datei mit dem unabhängigen Sollbytebild und sämtlichen unveränderten
Bytes des Originals. Zwei 155-Byte-Fenster und zwei 256-Byte-Puffer
genügen für diese feste Datenstruktur; keine vollständige Datei im
Speicher erforderlich. Das ist keine gemessene Spitzenbelegung
unter DOS oder Win16. Die vollständige strukturelle und semantische
Prüfung bleibt eine separate Voraussetzung.

Lokal: 38 gezielte C89-Prüfungen mit ASan/UBSan bestanden. Die
vorhandenen Planer erhalten in der CI zusätzliche Vergleichstests
mit getrennt formulierten Anforderungen. Diese wurden noch nicht
lokal ausgeführt. Der Produktionsschreiber bleibt unverändert;
kein Originalspielstand wurde bearbeitet. D2 und Spielstände
zwischen Leveln sind nicht Teil dieser neuen Prüffunktion.

Quellen: [PR #95](https://github.com/ixylon88/DescentMaster-Revival/pull/95),
[gepacktes DGSS-v7-Format und technische Details](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuganleitung](../../modern/tools/README.md), [PR #94](https://github.com/ixylon88/DescentMaster-Revival/pull/94).

### Nachtrag: Änderungen an 21 privaten Referenzspielständen

Die CI von [PR #95](https://github.com/ixylon88/DescentMaster-Revival/pull/95)
bestand mit GCC, MSVC und Open Watcom. Die tatsächlichen Planer und
Erweiterungen wurden mit synthetischen Fixtures gegen den unabhängigen
Prüfer verglichen. Mit dem verifizierten Linux-Artefakt und der lokal
kompilierten Integritätsbibliothek wurden außerdem alle 21 privaten
v7-Spielstände erneut geprüft. Je Spielstand entstanden acht temporäre
Kopien (eine unverändert, sieben mit unterschiedlichen Änderungsgruppen).
Alle 168 Kopien bestanden die unabhängige Plan-/Byteprüfung und die
erneute integrierte räumliche Voraussetzung; die Diagnoseausgabe blieb
identisch. 21 ausgelassene Planbytes und 63 manipulierte, verkürzte oder
verlängerte Ausgaben wurden abgelehnt. Die Archive blieben unverändert.
Die privaten Pläne stammen aus einem separaten Python-Testencoder;
die Originalspielausführung und die vollständige Produktionsfreigabe
stehen weiterhin aus. Details und Reproduktion:
[D1-Validierung](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49019679855).

## 25. Ein gemeinsamer Prüfer für Original und Ausgabedatei

![Gemeinsame Vorher-/Nachher-Prüfung](figures/common-validation-review.svg)

Die bereits entwickelten Bausteine werden im gemeinsamen C89-Kern
zusammengeführt, ohne Geometrie oder Integritätsprüfung zu duplizieren.
Die Kandidatenprüfung liest die Datei mit der vorhandenen Struktur-,
Ressourcen- und Positionsdiagnose. Der Plan wird anschließend unabhängig
von der Erzeugung geprüft. Nach dem Schreiben einer separaten temporären
Datei werden ihre Bytes unabhängig kontrolliert und **dieselbe**
Kandidatenprüfung wird auf die tatsächliche Ausgabedatei angewendet.
Bei einem Fehler wird die restliche Prüfkette nicht durchlaufen.

Es gibt bewusst noch keinen positiven Schreibfreigabestatus: Sind
alle implementierten Prüfungen erfolgreich, lautet das Ergebnis
INCOMPLETE. Die noch offene eindeutige Ressourcenidentität und die
restliche Semantik werden ausdrücklich als zwei offene Voraussetzungen
geführt. Auch Restore-Kandidaten können dieselbe Leseprüfung nutzen;
die Backup-Identität und Aktivierung sind noch nicht implementiert.
Die plattformabhängige Sicherung der Dateiidentität und der unveränderten
Datenströme ist weiterhin Pflicht des späteren Schreibpfads.

Lokal bestanden 29 C89-Orchestrierungsprüfungen mit ASan und UBSan.
Die echte Byte- und räumliche Entscheidungsprüfung war eingebunden;
der vorhandene Positionsparser wurde gezielt durch einen Teststub
ersetzt, um Fehler in beiden Phasen zu simulieren. Zehn integrierte
Prüffälle mit dem echten Parser sind in der CI eingerichtet, aber noch
nicht als ausgeführt bestätigt. Keine neue Originalspielstandprüfung
und kein Schreibzugriff im produktiven Editor.

Quellen: [PR #96](https://github.com/ixylon88/DescentMaster-Revival/pull/96),
[technische Details](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuganleitung](../../modern/tools/README.md),
[PR #95](https://github.com/ixylon88/DescentMaster-Revival/pull/95).

## 26. Semantische Grenzen der Spieleinstellungen

![Drei sicherheitskritische Indizes im gespeicherten Einstellungsblock](figures/settings-indices.svg)

Die ausgewählte Primär- und Sekundärwaffe sind gespeicherte
Arrayindizes, nicht die Projektil-ID oder der Laserlevel. Die
Original-Engine benutzt fünf Waffenslots je Kategorie und fünf
Schwierigkeitsgrade. Die Grenzen 0 bis 4 sind deshalb eine
Sicherheitsprüfung und keine Einschränkung der zulässigen Cheats
oder ungewöhnlicher Munitionswerte. Die vier Bytes des
Schwierigkeitsgrades werden vollständig geprüft; ein Wert mit
ungültigen oberen 16 Bits darf nicht durch einen verkürzten
Vergleich akzeptiert werden.

Der gemeinsame Parser prüft diese drei Felder vor der Objekttabelle.
Der reine Strukturtest bleibt unverändert. Fehler erhalten eine
eigene Diagnose und verhindern die nachfolgende Planprüfung.
Cheat- und Turbo-Flags werden hier bewusst noch nicht auf die
kanonischen Werte 0/1 eingeschränkt. Es findet keine Korrektur statt.

Die 21 privaten v7-Spielstände wurden lokal hinsichtlich ihrer
Einstellungsbytes inventarisiert: alle drei Indizes liegen in den
zulässigen Bereichen, zwei Cheat-Flags sind gesetzt, alle Turbo-Flags
sind null. Die Originalarchive blieben unverändert. Die neuen
C89-/Integrationstests sowie die private Grenzwert-/Negativmatrix
sind vorbereitet, noch nicht als ausgeführt bestätigt. PR #96
bestand die abschließende CI einschließlich 29 Orchestrierungs-
und zehn Integrationstests. Die vollständige Semantik bleibt offen.

Quellen: [PR #97](https://github.com/ixylon88/DescentMaster-Revival/pull/97),
[technische Details](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuganleitung](../../modern/tools/README.md), [PR #96](https://github.com/ixylon88/DescentMaster-Revival/pull/96),
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C),
[WEAPON.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.C),
[AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C).

## 27. Spielerblock und referenziertes Spielerobjekt

![Konsistenz von Levelnummer und Spielerobjekt](figures/player-identity.svg)

Der gespeicherte Spielerblock enthält einerseits die Levelnummer
als vorzeichenbehaftetes Byte, andererseits einen Index auf das
zugehörige Objekt. Die Levelnummer steht zusätzlich als 32-Bit-Wert
im Spielstand. Beide Darstellungen müssen im laufenden Level
übereinstimmen; insbesondere entspricht das Byte 0xff dem
Geheimlevel -1, nicht dem Level 255. Ein Vergleich nur der unteren
Bits wäre unzureichend.

Das bisher geprüfte Spielerobjekt muss außerdem die lokale
Einzelspieler-ID 0 besitzen. Objektindex und Spieler-ID sind
unterschiedliche Felder. Die bestehende Behandlung von Ghost-Typen
bleibt unverändert; eine vollständige Todeszustandsprüfung ist
noch offen. Die Identität des Spielers ist auch nicht mit der
Identität der zugehörigen Installation oder Mission gleichzusetzen.

Alle 21 privaten v7-Spielstände erfüllen die beiden neuen Regeln
in der unabhängigen Inventarisierung. In allen steht das
Spielerobjekt an Index 0 und hat Typ 4, ID 0, Steuerung 4,
Bewegung 1 und Render-Typ 1. Ein Spielstand hat allerdings den
Verbindungsstatus 3 statt 0. Dieser Wert wird nicht pauschal
abgelehnt. Die Originalarchive blieben unverändert. Die
übernommene Pilotenkennung wird beim Laden vom aktuellen
Spielernamen ersetzt; kein Namensabgleich als Identitätsbeweis.

Die abschließende CI von #97 war erfolgreich. Das verifizierte
Linux-Artefakt bestand lokal 301 Strukturprüfungen sowie die
private Einstellungs-Matrix mit 21 Originalen, 42 Grenzwertkopien
und 147 erwarteten Ablehnungen. Die neuen Spielerregeln haben
zusätzliche synthetische und private Tests vorbereitet, deren
C89-Ausführung noch separat zu bestätigen ist. Keine neue
Schreibfreigabe.

Quellen: [PR #98](https://github.com/ixylon88/DescentMaster-Revival/pull/98),
[technische Details](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #97](https://github.com/ixylon88/DescentMaster-Revival/pull/97),
[PLAYER.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H),
[GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C),
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C).

## 28. Zeitabhängige Effekte: Zeitstempel sind keine Ablaufzeiten

![Zeitachse und Zeitüberlaufrisiko](figures/effect-timing.svg)

Die Engine prüft aktive Tarnung und Unverwundbarkeit anhand der
Differenz zwischen GameTime und gespeichertem Startzeitpunkt. Erst
eine Differenz größer als 30 Sekunden beendet den Effekt. Der
ursprüngliche Unverwundbarkeitscheat kann den Start um 1000 Sekunden
in die Zukunft verschieben. Ein gesetztes Flag mit einem abgelaufenen
oder zukünftigen Start ist deshalb kein allgemeiner Ablehnungsgrund.
Bei deaktiviertem Effekt bleibt sein Zeitstempel unberücksichtigt.

Die neue C89-Zeitdiagnose unterscheidet fünf Zustände und mögliche
Überläufe bei der Ablaufprüfung und den HUD-Ausdrücken. Ein solcher
arithmetischer Befund führt in der gemeinsamen Kandidatenprüfung zu
einem Prüfvorbehalt, nicht zu einer Behauptung eines Spielabsturzes.
Der Vergleich nutzt vorzeichengetreu geordnete unsigned 32-Bit-Werte,
ohne überlaufende signed Subtraktion. Keine automatische Reparatur.
Der bestehende Erneuerungsmodus von #30 bleibt unverändert.

25 C89-Zeitprüfungen und 39 Orchestrierungsprüfungen mit Sanitizern
bestanden lokal; 10338 Vergleiche mit exakter Python-Arithmetik
stimmten überein. In 21 privaten Spielständen fanden sich zwei
regulär aktive Tarnungen, je ein abgelaufener Effekt mit gesetztem
Flag und eine Unverwundbarkeit mit zukünftigem Start. Keine der
42 Effektbeobachtungen hatte ein untersuchtes Rechenüberlaufrisiko.
Die Archive blieben unverändert. Die fünf zusätzlichen integrierten
Prüffälle warten auf die neue CI. Originalspieltests bleiben offen.

Quellen: [PR #99](https://github.com/ixylon88/DescentMaster-Revival/pull/99),
[Issue #30](https://github.com/ixylon88/DescentMaster-Revival/issues/30),
[technische Details](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C),
[GAUGES.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C).

## 29. Reaktor-Countdown und Bosszustände

![Aktive Reaktor-Referenz und Countdown-Arithmetik](figures/reactor-countdown.svg)

Der gespeicherte Countdown ist nicht immer aktiv. Zwei private
Referenzspielstände zeigen 48 bzw. 31 Sekunden bei zerstörtem
Reaktor, ein intakter Reaktor dagegen −4 Sekunden. Die Engine
verwendet die alte Sekundenzahl für das Taumeln des Schiffs nur
bei zerstörtem Reaktor und einer entsprechenden Station. Die
Multiplikation 65536 · (16 − fc) passt bei fc ≥ −32751 in einen
vorzeichenbehafteten 32-Bit-Wert, nachdem fc nach oben auf 16
begrenzt wurde. Der nächste negative Wert −32752 überschreitet
die Grenze. Wir prüfen nur diesen konkreten aktiven Ausdruck,
keine pauschale Timerober- oder -untergrenze.

Die Referenz auf das zerstörte Objekt ist bei vorhandenem
Reaktor und positiven Restsekunden aktiv; dann darf sie nicht
auf einen unbenutzten Objektplatz zeigen. Der bereits geführte
Objektstatus genügt, ohne zusätzliche Tabelle. Ein Boss kann
den Countdown hingegen ohne solche Objektreferenz auslösen.
Die Boss-Zeitwerte sind inventarisiert, noch ohne neue strikte
Regel: In keinem der 21 Originale ist die Boss-Todessequenz aktiv.

Die unabhängige Inventarisierung und die erneute Prüfung aller
21 Originale mit dem verifizierten #99-Artefakt waren erfolgreich
(INCOMPLETE, keine Timing-Holds); 332 Strukturtests bestanden.
Die neuen C89- und Mutationstests sind vorbereitet, noch nicht
als ausgeführt bestätigt. Die Originalarchive blieben unverändert.
Keine automatische Reparatur oder Schreibfreigabe.

Quellen: [PR #100](https://github.com/ixylon88/DescentMaster-Revival/pull/100),
[technische Details](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md), [PR #99](https://github.com/ixylon88/DescentMaster-Revival/pull/99),
[FUELCEN.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C),
[CNTRLCEN.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C),
[AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C).

## 30. Boss-Kennung aus den Spielressourcen

![Ressourcenabhängige Boss-Erkennung und Todeszeitprüfung](figures/boss-activation.svg)

Die Bedeutung der Roboter-ID ergibt sich aus den Roboterdaten
in DESCENT.PIG. Die Engine unterscheidet im KI-Zweig die Kennungen
0 (gewöhnlicher Roboter), 1 (Boss) und 2 (Superboss). Im gepackten
DOS-Roboterdatensatz liegt dieses Byte an Position 298 von 486.
Der vorhandene PIG-Metadatenleser übernimmt nun diese Kennung;
wir codieren keine festen Boss-IDs im Parser.

Die 21 privaten Ressourcenzuordnungen ergeben übereinstimmend ID 17
mit Kennung 1 und ID 23 mit Kennung 2. Ein Spielstand enthält einen
KI-gesteuerten Superboss, keiner eine aktive Boss-Todessequenz.
Nur wenn ein KI-Boss vorhanden und das Todessequenz-Flag gesetzt
ist, prüfen wir zwei belegte Ausdrücke: die Zeitdifferenz zum
Todesbeginn und den Endzeitpunkt sechs Sekunden danach. Das sind
konservative arithmetische Grenzen, keine vollständige Simulation.
Eine unbekannte aktive Boss-Kennung wird als Ressourcenfehler
behandelt. Andere Boss-Timer und ungenutzte Werte bleiben offen.

Die abschließende CI von #100 und die zuvor offene private
Reaktormatrix sind erfolgreich: 332 Strukturprüfungen, 21
Originale, 105 zulässige Kopien und 63 erwartete Ablehnungen.
Die neue Boss-Inventarisierung ist lokal ausgeführt, die C89-
und privaten Mutationstests für diesen Schritt sind vorbereitet.
Keine neue Produktionsfreigabe oder Aussage über Originalspiel-
verhalten bei extremen Zeitwerten.

Quellen: [PR #101](https://github.com/ixylon88/DescentMaster-Revival/pull/101),
[technische Details](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md), [PR #100](https://github.com/ixylon88/DescentMaster-Revival/pull/100),
[ROBOT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.H),
[AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C).

## 31. KI-Zustandsübergänge und Schussindizes

![Grenzen der KI-Zustandsübergangstabelle](figures/ai-transition-indices.svg)

Die Engine benutzt eine Zustandsübergangstabelle mit vier Ereignissen
und sieben aktuellen bzw. Zielzuständen. Der Fehlerzustand 7 kann
als Ergebnis entstehen, wird dann aber durch den Ruhezustand ersetzt.
Als gespeicherter Tabellenindex ist 7 nicht zulässig. Aufmerksamkeit
0 bedeutet, dass die Tabelle nicht abgefragt wird; 1 bis 4 wählen
die vier Ereignisse. Der aktuelle Schussindex wird außerdem für die
zehn Plätze der lokalen Zustandsarrays benutzt. Negative Indizes
und Werte ab 10 sind dort unzulässig. Das bedeutet noch nicht, dass
jeder Roboter zehn Geschütze besitzt; die tatsächliche Geschütz- und
Gelenkzuordnung ist ein eigener ressourcenabhängiger Prüfschritt.

Die neuen Grenzen gelten nur für aktive CT_AI-Objekte und deren
lokale Datensätze. In 21 Referenzspielständen wurden 918 solche
Objekte bzw. 3672 Feldwerte inventarisiert. Keiner lag außerhalb
der neuen Grenzen. Unbenutzte Objektplätze und inaktive Unions
bleiben weiterhin unberücksichtigt.

PR #101 ist gemergt und die abschließende CI war erfolgreich.
Das verifizierte Artefakt bestand lokal 332 Strukturprüfungen,
21 Originalprüfungen sowie 103 zulässige und zwei erwartungsgemäß
abgelehnte Boss-Mutationen. Der neue KI-Prüfschritt hat lokale
Inventarisierung und vorbereitete C89-/Integrationstests;
die neue C89-Ausführung und 252 private Mutationen sind noch offen.
Keine Originalspielausführung oder neue Schreibfreigabe.

Quellen: [PR #102](https://github.com/ixylon88/DescentMaster-Revival/pull/102),
[technische Details](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md), [PR #101](https://github.com/ixylon88/DescentMaster-Revival/pull/101),
[AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H),
[AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C),
[ROBOT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.C).


## Roboterwaffen und Gelenkgruppen (PR #103)

Ein Robotertyp enthält bis zu acht Waffenpositionen, aber neun mögliche
Animationsgruppen: Die Gruppe mit Index n_guns gehört zum übrigen
Körper. Jede Gruppe hat fünf Zustände. Die Gelenklisten beschreiben
jeweils einen Ausschnitt der gemeinsamen Gelenktabelle.

![Kleiner Roboter mit zwei Waffenarmen und drei Animationsgruppen](figures/d1-robot-animation-overview.svg)

Die anschauliche Figur zeigt die Zuordnung am Beispiel eines Roboters
mit zwei Waffen. Die folgende technische Darstellung erklärt dieselbe
Zuordnung und die Verweise in die Gelenktabelle genauer.

![Waffen- und Körpergruppen eines beispielhaften Roboters](figures/d1-robot-joint-groups.svg)

Didaktische Ergänzung in [PR #109](https://github.com/ixylon88/DescentMaster-Revival/pull/109);
die technische Abbildung aus #103 bleibt unverändert erhalten.

Für eine nichtleere Liste mit Offset o und Anzahl n ist die physische
Tabellengrenze durch 0 <= o und 0 <= n <= 600 - o beschrieben.
Ein Gelenkindex muss separat zur Winkelarray-Kapazität passen.
Die tatsächlich deklarierte Gelenkanzahl und die Zahl der Submodelle
sind zusätzliche, davon zu unterscheidende Bezugsgrößen. Die Originalengine
kann einen zu großen Waffenindex auf null zurücksetzen; daher wird
kein pauschales Verbot solcher gespeicherten Werte eingeführt.

Quellen und genaue Feldpositionen:
[D1 PIG metadata](../file-formats/D1_PIG_METADATA.md), dort auch die
Grenzen des Modells. [PR #103](https://github.com/ixylon88/DescentMaster-Revival/pull/103).
Acht synthetische Tests des neuen
[Diagnosewerkzeugs](../../modern/tools/inspect_d1_robot_joints.py)
wurden lokal mit Python 3.13.5 ausgeführt. Die Zeichnung ist ein Modell,
kein Messergebnis. Der nachträgliche Archivtest ergab 23 PIG-Vorkommen
mit 13 unterschiedlichen Prüfsummen; fünf Vorkommen entsprachen
bytegenau der bekannten Registered-Referenz. Darin sind 24 Robotertypen,
78 Modelle und 500 deklarierte Gelenke enthalten. Die Zahl der Waffen
verteilt sich auf 0: 2, 1: 6, 2: 12, 3: 1, 4: 3 Robotertypen.
Alle 345 untersuchten Listen (105 leer) und 500 Gelenkverweise waren
unter den geprüften Grenzen unauffällig. Die 345 ergeben sich aus
5 mal (24 Körpergruppen + 45 Waffenpositionen). Das Archiv blieb
unverändert. Andere PIG-Fingerprints wurden nicht interpretiert.
Integration in C89 und Laufzeitverhalten sind noch nicht verifiziert.
Keine neue Schreibfreigabe.

Nachtrag zu #102: Das Linux-Diagnoseartefakt 16641172325 wurde anhand
der ZIP- und internen Dateiprüfsummen verifiziert und lokal ausgeführt:
332 Strukturtests, kein Fehler. Der private Mutationstest wurde noch
nicht wiederholt; siehe [Projektübergabe](../project-handoff.md).


## Physische Grenzen der Roboteranimation (PR #105)

Die in #103 unabhängig untersuchten Felder sind nun teilweise in
unserem gemeinsamen C89-PIG-Leser abgesichert. Die Anzahl der Waffen
muss zwischen 0 und 8 liegen, ihre aktiven Submodellindizes zwischen
0 und 9. Eine Gelenkliste verweist auf einen Ausschnitt der physischen
600-Einträge-Tabelle.

![Physischer Ausschnitt der Gelenktabelle](figures/d1-joint-list-capacity.svg)

Ein leerer Ausschnitt darf bei Offset 600 beginnen; ein nichtleerer
Ausschnitt darf nicht darüber hinausreichen. Der Leser prüft erst den
Offset und dann die Anzahl gegen 600 minus Offset; dadurch ist keine
potenziell überlaufende Addition nötig. Das ist bewusst noch keine
Prüfung der tatsächlich deklarierten Gelenkanzahl, der einzelnen
Gelenkindizes oder der konkreten Modelle. Die normale KI überspringt
die Animation von Robotern ohne Waffen; unbenutzte Listen werden in
diesem Schritt nicht interpretiert.

Lokaler strikter GCC-C89-Test mit ASan/UBSan: 64 Prüfungen, kein Fehler.
Python: acht synthetische Tests. Das bekannte Original-PIG und
93 zulässige Testvarianten (einschließlich möglicher No-ops) wurden
angenommen, 180 gezielt ungültige Varianten zurückgewiesen; 274
Durchläufe insgesamt. Originalarchiv unverändert. Kein neuer
Schreibpfad, keine vollständige Schreibfreigabe und kein Nachweis
des Laufzeitverhaltens der Originalengine. Weitere Quellen, exakte
Feldgrenzen, Testumfang und reproduzierbare Aufrufe:
[D1 PIG metadata](../file-formats/D1_PIG_METADATA.md),
[Werkzeuganleitung](../../modern/tools/README.md),
[PR #105](https://github.com/ixylon88/DescentMaster-Revival/pull/105).


## Referenzierte Gelenkindizes und Bitmaske (PR #106)

Eine Animationsliste beschreibt einen Ausschnitt der Gelenktabelle.
Die vorherige Prüfung sichert nur dessen Lage. Jetzt müssen auch
die tatsächlich referenzierten Gelenknummern in das physische
Winkelarray mit zehn Einträgen passen. Die Vereinigung aller
relevanten Ausschnitte wird in einer Bitmaske gespeichert:
600 Bits / 8 = 75 Bytes. Mehrfachverweise setzen dasselbe Bit;
leere Listen setzen keines.

![Bitmaske der referenzierten Gelenke](figures/d1-joint-reference-bitmap.svg)

Anschliessend wird die Gelenktabelle einmal sequentiell gelesen.
Nur markierte Datensätze werden interpretiert: Gelenkindizes 0
bis 9 sind erlaubt, negative und groessere Werte werden abgewiesen.
Die physische Kapazitaet ist nicht die tatsaechliche Submodellzahl.
Die Referenzdaten enthalten 485 verschiedene markierte Slots und
115 unmarkierte physische Slots. Die 500 Referenzen aus #103
bezogen auch die Koerpergruppen der Null-Waffen-Roboter ein;
dieser Schritt folgt der engeren normalen KI-Animationsroutine.

Lokal: 92 C89-Pruefungen mit ASan/UBSan und acht Python-Tests
bestanden. Die bisherige PIG-Kapazitaetsmatrix (94/180) blieb
unveraendert erfolgreich. Neue Stichprobe: 42 markierte und zwei
unmarkierte Slots, je vier Werte (0, 9, 10, 65535), insgesamt
92 erwartete Annahmen und 84 erwartete Zurueckweisungen.
Originalarchiv unveraendert. Die nachgeholte private #102-KI-Matrix
bestand auf den verifizierten #102- und #105-Linux-Artefakten
jeweils mit 21 Originalen, 918 aktiven KI-Objekten, 84 akzeptierten
Grenzfaellen und 168 erwarteten Ablehnungen. Beide privaten Archive
blieben unveraendert. Details: [PIG-Format](../file-formats/D1_PIG_METADATA.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #106](https://github.com/ixylon88/DescentMaster-Revival/pull/106).
Keine neue Schreibfreigabe; die neue Gesamtintegration und
DOS/Win16-Laufzeitmessungen sind offen.


## Modellabhaengige Gelenkgrenzen (PR #107)

Die physische Grenze 0..9 genuegt nicht: Ein Modell mit vier
Submodellen besitzt nur die Indizes 0..3. Fuer jeden Robotertyp mit
Waffen bestimmen wir aus den Waffen- und Gelenkverweisen die kleinste
notwendige Submodellanzahl. Bei gemeinsamem Modell gilt das Maximum
aller Anforderungen. Die echte Modellgroesse muss mindestens so gross
sein. Das ist eine Konsistenzpruefung der Roboterdaten in der PIG,
noch keine Pruefung des im Spielstand gespeicherten Modells.

![Modellbezogene Anforderungen aus Waffen und Gelenken](figures/d1-model-relative-joint-bounds.svg)

Der bisherige 75-Byte-Bitvektor wird durch einen 600-Byte-Cache fuer
die Gelenkindizes und 85 Bytes Modellanforderungen ersetzt. Ein
begrenzter Vorgriff auf die Gelenktabelle erlaubt die Auswertung
jedes Roboterdatensatzes mit nur einem physischen Lesevorgang pro
Datensatz. Der zusaetzliche Speicherbedarf der beiden Arrays
betraegt 610 Bytes. Keine Messung auf DOS/Win16, kein Performancebeleg.

Lokal bestanden: 142 C89-Pruefungen mit ASan/UBSan und 11 Python-Tests.
Die Referenz-PIG hat 22 verschiedene Modelle von Robotern mit Waffen.
Alle 804 Testlaeufe entsprachen der Erwartung: 291 Annahmen (inklusive
Original und moeglicher No-ops), 513 Ablehnungen. Von den bisherigen
physisch zulaessigen Faellen werden 22 Waffen- und 42 Gelenkgrenzfaelle
wegen der kleineren tatsaechlichen Modellgroesse nun abgewiesen.
Originalarchiv unveraendert. #106 CI und der anschliessende private
Test auf dem verifizierten #106-Artefakt waren erfolgreich:
332 Strukturtests, 92 PIG-Tests, die 274/176 PIG-Matrixlaeufe sowie
21 Originalspielstaende und 252 KI-Mutationen. Details:
[PIG-Format](../file-formats/D1_PIG_METADATA.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #107](https://github.com/ixylon88/DescentMaster-Revival/pull/107).
Die neue Gesamtintegration, Elternketten der Submodelle und das
gespeicherte Robotermodell sind noch nicht geprueft.


## Elternketten der Waffenpositionen (PR #108)

Die Originalroutine calc_gun_point wandert von der Waffenposition
ueber die Elternindizes zur Wurzel 0. Jeder Schritt transformiert
die Koordinaten in das uebergeordnete Submodell. Ein Modell mit
n Submodellen hat hoechstens n-1 verschiedene Nichtwurzelknoten
auf einer solchen Kette. Ist die Wurzel nach n-1 Schritten nicht
erreicht, kann die Kette nicht gueltig sein. Ein erreichbarer
Zyklus oder ein Index ausserhalb des Modells wird abgewiesen.

![Gültige Elternkette und erreichbarer Zyklus mit gestrichelt dargestellter unerreichbarer Wurzel 0](figures/d1-gun-parent-chains.svg)

Abbildung in #109 ergänzt: Die Wurzel 0 existiert auch im rechten
Beispiel, ist dort aber nicht erreichbar; keine Kante verbindet sie
mit dem Zyklus. Die technische Aussage von #108 bleibt unverändert.

Geprueft werden bewusst nur die von definierten Waffenpositionen
aus erreichbaren Ketten, nicht der gesamte Modellgraph. Der
Elternwert der Wurzel ist fuer diese Routine bedeutungslos.
Pro Modell genuegt eine Zehn-Bit-Maske der Startpositionen.
Die C89-Implementierung verwendet einen begrenzten Schrittzaehler;
das Python-Referenzmodell unabhaengig davon eine Menge besuchter
Knoten. Die 85 Masken benoetigen auf einem 16-Bit-ABI 170 Bytes,
auf einem 32-Bit-ABI 340 Bytes, zusaetzlich zehn Elternbytes;
keine gemessene Stack-Aussage.

Die bekannte PIG enthaelt 45 Waffenpositionen: 7 direkt an der
Wurzel, 9 mit einem und 29 mit zwei Elternschritten. 64
verschiedene Modell/Knoten-Elternverweise werden erreicht.
Lokal: 182 C89-Pruefungen mit ASan/UBSan, 13 Python-Tests und
1144 private PIG-Testlaeufe (410 Annahmen, 734 Ablehnungen).
Die neue Elternkettenmatrix umfasst 340 Faelle (119/221);
Originalarchiv unveraendert. #107 CI und verifiziertes Artefakt
waren ebenfalls erfolgreich: 332 Strukturtests, 142 PIG-Tests,
804 PIG-Matrixfaelle, 21 Originalspielstaende und 252 KI-Mutationen.
Beide Archive unveraendert. Quellen und genaue Reproduktion:
[PIG-Format](../file-formats/D1_PIG_METADATA.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #108](https://github.com/ixylon88/DescentMaster-Revival/pull/108).
Die neue Gesamtintegration, andere Elternkettenverbraucher und
das gespeicherte Robotermodell bleiben offen.

## Gespeichertes Robotermodell und PIG-Definition (PR #109)

![Zwei verschiedene Ladepfade für das Robotermodell](figures/d1-saved-robot-model.svg)

Beim Laden eines Levels setzt verify_object die Modellnummer eines
Polygonroboters anhand seiner Robotertypdefinition neu. Beim Laden
eines Spielstands wird hingegen die gespeicherte Objektstruktur
übernommen. Die Wiederherstellung der Objektverkettung ersetzt
dabei nicht das Modell. Außerdem kann die Originalengine während
der Zerstörung eines Objekts ein anderes Modell wählen und die
Steuerung auf CT_NONE umstellen. Eine pauschale Forderung nach
identischen Modellnummern wäre daher nicht gerechtfertigt.

Die unabhängige Inventarisierung mit exakt zugeordneten Ressourcen
erfasst 918 lebende, belegte Roboterobjektplätze in 21 v7-Spielständen.
Alle haben CT_AI und RT_POLYOBJ, 909 haben Waffen laut Definition,
neun sind waffenlos. In allen 918 Fällen ist die gespeicherte
Modellnummer gleich der Nummer aus robot_info. Kein Originalfall
mit abweichendem Modell oder anderem Steuer-/Rendertyp vertreten.
Drei synthetische Python-Tests bestanden; beide privaten Archive
blieben unverändert. Diese Stichprobe beweist keine universelle
Gleichheitsregel. Als nächstes die Modell- und Renderkompatibilität
für aktive KI-Verbraucher getrennt von anderen Objektzuständen prüfen.
Keine neue Ablehnungsregel, keine C89- oder Schreibpfadänderung.

#108 wurde gemergt, beide CI-Workflows erfolgreich. Mit den
prüfsummenverifizierten Artefakten bestanden 332 Strukturprüfungen,
182 PIG-Prüfungen, 13 Python-Tests und alle 1144 PIG-Matrixläufe;
21 Originalspielstände und die 252 KI-Mutationen wurden erneut
erfolgreich geprüft. Beide Archive unverändert. Quellen und
Reproduktion: [Formatdetails](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #109](https://github.com/ixylon88/DescentMaster-Revival/pull/109).

## Modellabhängige Gelenkprüfung im Spielstand (PR #110)

![Intuitiver Vergleich zweier Modelle für dieselben Gelenke](figures/d1-saved-model-joint-compatibility.svg)

Ein Roboter besitzt laut seiner Definition beispielsweise ein
Gelenk mit Index 3. Sein gespeichertes Modell muss mindestens vier
Submodelle haben, damit die normale KI-Animation dieses Gelenk
berücksichtigen kann. Ein anderes Modell mit vier oder mehr
Submodellen erfüllt diese einzelne Bedingung ebenfalls. Das ist
kein Beweis, dass beide Modelle geometrisch gleichwertig sind.

Die genaue Regel für belegte OBJ_ROBOT/CT_AI/RT_POLYOBJ-Datensätze:
m = 1 + maximaler referenzierter Gelenkindex (m = 0 ohne
Gelenkverbrauch); die Submodellanzahl des gespeicherten Modells
muss mindestens m betragen. Die Waffenpositionen werden hier
nicht in m eingerechnet, da calc_gun_point das Definitionsmodell
verwendet. Andere Steuer- und Renderzustände bleiben außerhalb
der neuen Prüfung. Die Originalroutine überspringt ein Gelenk
oberhalb der Modellgrenze; unsere Ablehnung ist deshalb ein
konservatives Konsistenzkriterium, keine Absturzbehauptung.

Der PIG-Leser speichert zusätzlich 30 Mindestgrößen und 85
Modellgrößen in Byte-Arrays; 115 Byte zusätzliche Metadaten,
keine zusätzlichen Datensatzlesevorgänge. Lokal: 184 PIG- und
31 Ressourcenprüfungen mit ASan/UBSan, vier Python-Tests, alle
1.144 bisherigen PIG-Varianten sowie 918 Original-Roboterrecords.
Für jeden dieser Records wurden alle 78 Modellnummern eingesetzt
(71.604 In-Memory-Varianten, davon 15.652 angenommen und 55.952
abgelehnt); alle Ergebnisse entsprachen der unabhängigen Python-
Referenz. Beide private Archive unverändert. Das ist ein
Komponententest, keine vollständige Spielstandprüfung oder
Spielausführung. Drei integrierte Prüfungen vorbereitet, CI
noch offen. Quellen und Details: [Format](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #110](https://github.com/ixylon88/DescentMaster-Revival/pull/110).

## Objektzustände und vorübergehendes Morphing (PR #111)

![Ein neu entstehender Roboter wird vor dem Speichern fertiggestellt](figures/d1-morph-save-overview.svg)

Ein Roboter kann während seiner Entstehung in einem besonderen
Animationszustand sein. Die Engine schreibt diesen Zustand
normalerweise nicht unverändert in den Spielstand. Sie beendet
die Morphing-Phase vorher. Fehlen die temporären Morph-Daten,
wird das Objekt stattdessen bewegungs- und steuerungslos und
zur Löschung markiert.

![Technischer Ablauf der Morphing-Normalisierung vor dem Schreiben](figures/d1-morph-save-flow.svg)

Die neue gemeinsame Objektprüfung weist deshalb die gespeicherten
Morph-Selektoren CT_MORPH (11) oder RT_MORPH (6) in belegten
Objektplätzen zurück. Sie repariert nichts und lässt unbenutzte
Objektplätze weiterhin außer Betracht. Andere Steuerungs-,
Bewegungs- und Renderkombinationen bleiben unverändert.

In den 21 Originalspielständen befinden sich 1.797 belegte
Objektplätze mit zwölf verschiedenen Kombinationen. Ein
Ghost-Objekt hat beispielsweise Steuerungstyp 16 (Reaktor),
58 Geiseln verwenden Typ 13 (Powerup-Steuerung). Das sind
Beobachtungen, keine vollständige Typmatrix. Eine bloß aus den
Bezeichnungen oder aus der Stichprobe abgeleitete Whitelist
wäre daher nicht ausreichend. Kein belegtes Objekt enthält
einen Morph-Selektor.

Lokal bestanden: 32 C89-Prüfungen mit ASan/UBSan und fünf
Python-Tests; in der privaten Objekttabellenmatrix 21 Originale,
21 erlaubte Änderungen an unbenutzten Slots und 63 erwartete
Ablehnungen belegter Morph-Zustände. Beide Archive unverändert.
Die fünf neuen integrierten Fälle sind vorbereitet, noch nicht
ausgeführt. #110 CI und verifiziertes Artefakt bestanden
einschließlich 332 Strukturprüfungen, 184 PIG-Prüfungen, 1.144
PIG-Varianten, 71.604 Modellvarianten und 252 KI-Mutationen.
Quellen und genaue Typmatrix:
[Formatdetails](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #111](https://github.com/ixylon88/DescentMaster-Revival/pull/111).
Keine neue Schreibfreigabe oder Originalspiel-Laufzeitprüfung.

## Der unsichtbare Reaktor auf Boss-Leveln (PR #112)

![Normaler Reaktor und ausgeblendeter Reaktor auf einem Boss-Level](figures/d1-ghost-reactor-overview.svg)

Das ungewöhnliche Ghost-Objekt aus #111 ist kein zufälliger
Typfehler. Die Originalengine blendet bei der Initialisierung
eines Boss-Levels den gewöhnlichen Reaktor absichtlich aus.
Der Boss übernimmt die Rolle des Reaktors für den Levelabschluss.
Der ausgeblendete Reaktor behält seine Steuerungskennung, seine
Steuerungsroutine beendet sich aber sofort, wenn die globale
Reaktorpräsenz null ist.

![Technischer Ablauf von Levelinitialisierung, Ghost-Umwandlung und Steuerungsaufruf](figures/d1-ghost-reactor-flow.svg)

Bei der Wiederherstellung wird zunächst das Level initialisiert,
dann werden die gespeicherten Objekte und globalen Reaktorfelder
separat eingelesen. Die Präsenz des Reaktors ist dabei nicht
gleichbedeutend mit seiner Unversehrtheit. In 18 unserer 21
Originalspielstände existiert ein normaler, unzerstörter Reaktor;
in zwei weiteren ist der Reaktor zerstört, aber weiterhin als
vorhanden gekennzeichnet. Im letzten Fall, dem eingebauten
Level 27, finden wir genau einen Ghost-Reaktor, keine physische
Reaktorinstanz und einen Robotertyp mit Boss-Flag 2. Präsenz und
Zerstörungsflag sind beide null, der Index des zerstörten Reaktors
ist -1.

Sechs Python-Tests und die Inventarisierung aller 21 Originale
bestanden; beide Archive blieben unverändert. Die #111-CI war
erfolgreich, und das verifizierte Linux-Artefakt bestand lokal
332 Struktur-, 184 PIG- und 32 Objektprüfungen, sämtliche
integrierten Testgruppen einschließlich der fünf Morphing-Fälle,
105 private Morphing- und 71.604 Modellvarianten.
Die früheren privaten PIG- und KI-Mutationen wurden diesmal nicht
erneut ausgeführt. Keine neue C89-Ablehnungsregel: Wir kennen
noch nicht alle möglichen Level- und Objektzustände. Insbesondere
muss ein Boss nicht in jedem späteren Spielstand noch vorhanden
sein. Für eine strengere Konsistenzprüfung benötigen wir den
unabhängigen Abgleich mit den ursprünglichen Levelobjekten.
Quellen und genaue Feldpositionen:
[Formatdetails](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #112](https://github.com/ixylon88/DescentMaster-Revival/pull/112).

## Geiseln und Powerups: gemeinsame Bildanimation (PR #113)

![Geisel und Powerup verwenden dieselbe Animationsroutine](figures/d1-hostage-powerup-overview.svg)

Beim Laden eines Levels setzt die Originalengine für Geiseln
ausdrücklich CT_POWERUP und RT_HOSTAGE. Dieselbe Steuerung
aktualisiert bei gewöhnlichen Powerups die Bildanimation.
Die Geisel wird jedoch als Geisel gezeichnet und über eine
eigene Kollisionsroutine gerettet. Steuerung, Rendering und
Spielbedeutung sind also bewusst getrennt.

![Unabhängiger Steuerungszugriff auf die Vclip-Tabelle](figures/d1-powerup-clip-consumers.svg)

do_powerup_frame liest den gespeicherten Vclip-Index auch dann,
wenn der Renderingtyp RT_NONE ist. Deshalb prüfen wir nun bei
jedem belegten CT_POWERUP-Objekt, ob der Index auf einen
definierten Clip in der physischen 70-Einträge-Tabelle verweist.
Unbenutzte Slots bleiben unberücksichtigt. Die bisherige
Bildindexprüfung der Renderingroutine wird nicht pauschal
auf unsichtbare Objekte ausgeweitet.

In 21 Originalspielständen fanden wir 58 Geiseln und 753
Powerups mit dieser Steuerung. Alle Geiseln verwenden Vclip 33
mit acht Bildern. Die Bilddauer beträgt 12288 / 65536 = 0,1875
Sekunden; ein Durchlauf dauert damit 1,5 Sekunden.
Die 753 Powerups verwenden 22 andere Clips. Insgesamt sind
23 Clips referenziert, bei allen ist die Ressourcendauer positiv.
Die Dauer und mögliche Überläufe der Zeitrechnung sind noch
nicht Teil der neuen Regel.

39 lokale C89-Prüfungen mit ASan/UBSan und sieben Python-Tests
bestanden. Für jedes der 811 Originalobjekte wurden alle 72
Clipwerte von -1 bis 70 bei abgeschaltetem Rendering eingesetzt:
58.392 Fälle, davon 42.983 erwartungsgemäß angenommen und 15.409
abgewiesen. Zusätzlich bestanden 811 unveränderte Objektprüfungen,
811 Varianten mit inaktiver Union und die früheren 71.604
Modellvarianten. Beide Archive unverändert. #112 CI erfolgreich;
das unveränderte #111-Diagnoseartefakt bestand erneut 332
Struktur-, 184 PIG- und 32 Objektprüfungen sowie die acht
integrierten Testgruppen. Die neue Gesamtintegration mit fünf
zusätzlichen Fällen ist vorbereitet, nicht ausgeführt.
Quellen und Details: [Format](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #113](https://github.com/ixylon88/DescentMaster-Revival/pull/113).
Keine neue Schreibfreigabe.

## Terminierung der Bildanimation (PR #114)

Die gemeinsame Geisel-/Powerup-Steuerung zieht zuerst die vergangene
FrameTime von der gespeicherten Restzeit ab. Solange die Restzeit
negativ ist, addiert sie die Bilddauer aus der Vclip-Ressource.
Für eine Restzeit t0 nach der Subtraktion und eine Bilddauer d
gilt nach k Schleifendurchläufen t(k) = t0 + k*d.

![Fortschritt der Animationsschleife bei positiver, null und negativer Bilddauer](figures/d1-vclip-duration-termination.svg)

Ist t0 negativ und d positiv, endet die Schleife nach
ceil(-t0/d) Additionen, sofern die vorherige Subtraktion definiert
war. Bei d = 0 bleibt die Restzeit stehen, bei d < 0 bewegt sie
sich weiter von null weg (bis gegebenenfalls ein Unterlauf
eintritt). Die Addition eines positiven d zu einer negativen
32-Bit-Restzeit kann nicht überlaufen. Die Subtraktion von FrameTime
muss dagegen separat betrachtet werden. Selbst d = 1 kann bei
großer negativer Restzeit eine praktisch sehr lange Schleife
erzeugen.

Der PIG-Leser merkt sich 70 zusätzliche Byte-Flags für definierte
Clips mit positiver Bilddauer. Nur bei belegtem CT_POWERUP-Objekt
wird dieses Flag verlangt, unabhängig vom Rendering. Eine rein
zeichnende oder inaktive Union erhält keine neue Zeitregel.
Die 811 gespeicherten Restzeiten in 21 Originalspielständen
waren sämtlich positiv (roh 18 bis 12192), keine überschritt ihre
jeweilige Bilddauer. Das ist eine Beobachtung, keine pauschale
Gültigkeitsregel für alle gespeicherten Timer.

Lokal bestanden: 44 C89-Prüfungen mit ASan/UBSan, acht Python-Tests,
350 PIG-Kopien mit je vier Objektprüfungen (1.400 Prüfungen,
1.071 Annahmen und 329 Ablehnungen). Die früheren 58.392
Clip- und 71.604 Modellvarianten bestanden ebenfalls. Beide
Originalarchive blieben unverändert. Diesmal wurden beide
C-Quelldateien der Host-Ressourcenbibliothek neu kompiliert.
Die #113-CI und die neun integrierten Testgruppen ihres verifizierten
Artefakts waren erfolgreich. Fünf weitere integrierte Zeitfälle sind
vorbereitet, noch nicht ausgeführt. Keine neue Schreibfreigabe,
keine Originalspielausführung. Quellen und Reproduktion:
[PIG-Format](../file-formats/D1_PIG_METADATA.md),
[Validierungsdetails](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #114](https://github.com/ixylon88/DescentMaster-Revival/pull/114).

## Zeitgrenzen und Kosten der Animationsschleife (PR #116)

Die veröffentlichte Originalengine begrenzt die normale
FrameTime auf 65536/150 bis 65536/5, also 436 bis 13107
Rohwerteinheiten. Die Turbo-Skalierung geschieht vorher; die
Debug-Überschreibung danach. Arcade halbiert den Wert.
Die neue Regel bezieht sich ausschließlich auf die gewöhnliche
nichtnegative, begrenzte Spielzeit.

![Untergrenze des gespeicherten Animationstimers und berechnete Schleifendurchläufe](figures/d1-animation-timer-bounds.svg)

Damit s-f bei jedem gewöhnlichen f von 0 bis 13107
darstellbar bleibt, muss s mindestens -2147483648+13107 =
-2147470541 betragen. Wir erkennen den gefährdeten Bereich
direkt anhand der unsigned Kodierung, ohne den Ausdruck
selbst auszuwerten. Die Regel gilt nur für belegte Objekte
mit CT_POWERUP. Leicht negative und große positive Timer
werden nicht pauschal verworfen. Es wird kein zusätzlicher
Speicher benötigt.

Bei positiver Bilddauer d ist die Anzahl der Additionen
max(0, ceil((f-s)/d)). In einem synthetischen Extremfall
mit d=1 kann selbst eine terminierende Schleife 2^31
Durchläufe benötigen. Wir berechnen diese Anzahl analytisch,
statt die Schleife auszuführen. Die 811 Originalobjekte
benötigen bei maximaler gewöhnlicher FrameTime höchstens
sechs Durchläufe (1:54, 2:298, 3:226, 4:84, 6:149).
Das ist eine Modellrechnung, kein gemessener Zeitverbrauch.
Eine allgemeine Kostenobergrenze wird noch nicht erzwungen.

Lokal: 52 C89-Prüfungen mit ASan/UBSan, neun Python-Tests,
1050 kleine Vergleiche der Formel mit expliziter Schleife.
Alle 7299 aktiven Timer-Varianten (5677 Annahmen, 1622
Ablehnungen) und je 811 inaktive bzw. unbenutzte Varianten
entsprachen der Referenz. Die früheren 58.392 Clip-, 71.604
Modell- und 1.400 Bilddauer-Objektvarianten bestanden erneut.
Beide Originalarchive unverändert. Die lokale Bibliothek
verwendete den verifizierten, unveränderten #114-PIG-Leser.
#114 CI und Artefaktprüfungen erfolgreich; sieben neue
integrierte Fälle sind vorbereitet, noch nicht ausgeführt.
Keine neue Schreibfreigabe oder Originalspielausführung.
Die älteren privaten Roboter-PIG- und KI-Matrizen wurden in
diesem Schritt nicht wiederholt.
Quellen und Reproduktion:
[Validierungsdetails](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #116](https://github.com/ixylon88/DescentMaster-Revival/pull/116).

## Bildnummern und lebensdauerabhängiges Rendering (PR #117)

![Zyklischer Bildindex und drei Vclip-Zugriffswege](figures/d1-vclip-render-paths.svg)

Die gespeicherte Bildnummer ist ein signed char. Bei gültigem
Anfangsindex i und n Bildern entspricht die Fortschaltung um k
Schritte genau (i+k) mod n. Für nichtkanonische Werte gilt das
nicht allgemein. Negative Werte können bestehen bleiben; beim
Übergang von 127 auf 128 ist die Konvertierung zum signed char
implementierungsabhängig. Die bestehenden sichtbaren
Bildindexprüfungen bleiben unverändert.

Die Engine besitzt außerdem drei verschiedene Zugriffswege:
Geisel/Powerup aus der gespeicherten Render-Union, Feuerball aus
object.id bei positiver Restlebensdauer, Waffengrafik aus
Weapon_info[id].weapon_vclip. Der letzte Weg verwendet eine
Schleife, die die gesamte Clipdauer p von der Restlebensdauer
L abzieht, solange L > p. Bei L > p > 0 gilt exakt
k = floor((L-1)/p); bei L <= p sind es null Durchläufe.
Anschließend berechnet eine weitere Routine den Bildindex mittels
Festkommamultiplikation und -division. Die Division durch die
Clipdauer und die Grenzen dieser Ausdrücke sind eigenständige
Prüfaufgaben.

Die 21 Originalspielstände enthalten 811 kanonische Bildindizes,
neun Waffengrafiken (IDs 5, 6, 27; Clips 56 und 64, je fünf
Bilder, Gesamtdauer 0,5 s) und 14 Feuerbälle. Vier Feuerbälle
werden aufgrund ihrer Restlebensdauer nicht gezeichnet. Alle
19 aktiven lebensdauerabhängigen Referenzen zeigen definierte
Clips mit positiver Gesamtdauer. Alle neun Waffen benötigen
mindestens eine Umwicklung der Clipzeit. Elf Python-Tests,
darunter 28.365 Vergleiche der Moduloformel, bestanden lokal.
Beide Archive unverändert.

#116 CI und verifizierte Linux-Artefakte erfolgreich:
332 Struktur-, 184 PIG-, 32 Objektprüfungen, neun frühere
Python-Tests und alle neun integrierten Testgruppen, darunter
17 Powerup-Fälle. Die privaten Mutationsmatrizen wurden
diesmal nicht erneut ausgeführt. Dieser Schritt ist Forschung,
keine neue C89-Ablehnungsregel oder Schreibfreigabe.
Quellen und Reproduktion:
[Validierungsdetails](../file-formats/D1_REGISTERED_VALIDATION.md),
[PIG-Format](../file-formats/D1_PIG_METADATA.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #117](https://github.com/ixylon88/DescentMaster-Revival/pull/117).

## Versionsbanner und EXE-Identität (PR #118)

Ein Versionsbanner ist kein eindeutiger Fingerabdruck. Die
beiden Registered-1.4a-Builds vom 2. und 15. Mai 1995 besitzen
dieselbe Versionsnummer, aber unterschiedliche SHA-256-Werte.
Venture und Anniversary verwenden im untersuchten Archiv hingegen
byteidentische EXE-Dateien vom 2. Mai. Auch Descent II besitzt
verschiedene 1.2-Builds. Bei D2 werden Edition, Datum und Uhrzeit
aus getrennten Stringfragmenten gewonnen; die Formatzeichenkette
enthält Platzhalter für die Versionsnummer.

Der Maintainer meldet eine weitere D1-Variante, Test Flight,
Shareware 1.5 (3-Level), datiert 7/5/95. Diese EXE ist in
unseren bislang vorliegenden Archiven nicht enthalten. Der neue
Scanner erkennt die gemeldete Zeichenkette im synthetischen Test;
das ist noch kein unabhängiger Nachweis der Binäridentität oder
eines weiteren Speicherformats.

Lokal: vier Python-Tests und die lesende Inventarisierung
aller 66 EXE-Vorkommen (42 unterschiedliche Prüfsummen).
24 Vorkommen lieferten passende Bannerfragmente, 42 keine.
Beide Archive unverändert. Die genaue Übersicht mit Daten und
Fundpositionen steht in den
[historischen Formatdetails](../file-formats/D1_HISTORICAL_FORMATS.md);
[Werkzeuge](../../modern/tools/README.md).
[PR #118](https://github.com/ixylon88/DescentMaster-Revival/pull/118).
Keine EXE ausgeführt, keine vollständige Versionsressourcenanalyse
oder Änderung der Schreibfreigabe. Neue CI ausstehend.

Nachtrag zu #118: Die aktualisierte private Sammlung enthält nun
Test Flight tatsächlich. In DCNTSHR.EXE wurde der String
`Version 1.5  (3-LEVEL) 7/5/95` gefunden; der Versionsbanner und
die Installationsbezeichnung sind getrennte Nachweise. Der Pilot
(RLPD 5, 472 Byte) und der Spielstand (DSSS 5, 121982 Byte)
entsprechen den Kennungen und Größen von Shareware 1.4. Mit den
unabhängig aus level01.sdl ermittelten 285 Segmenten erreicht der
historische Probe dieselbe KI-Grenze 35994. Die restlichen 85988
Byte sind noch nicht vollständig verstanden. Der gleich große PIG
hat eine andere Prüfsumme. Weder vollständige Format- noch
Waffengleichheit wird behauptet. 69 EXE-Vorkommen, 45 verschiedene
Hashes, 25 Vorkommen mit passenden Strings, 44 ohne. Vier
Scanner-Tests erneut bestanden. Die vollständige
[EXE-Tabelle](../file-formats/EXE_VERSION_INVENTORY.md) und
Kompatibilitätsdokumentation ersetzen veraltete Versionsübersichten.
Keine Änderung des C89-Kerns oder der Schreibfreigabe.

Nachtrag: Der Maintainer hat die XP-Batch-Datei ausgeführt.
Das private Log enthält 19 vollständige DOS-Versionsbanner
(13 D1 und sechs D2), alle mit Exitcode 0. Damit sind auch die
zuvor nur aus Installationsnamen abgeleiteten D2-Versionsnummern
durch die tatsächliche Programmausgabe belegt. Die Win95-EXE
liefert keinen Konsolenbanner und endet mit Exitcode 13; die
Ursache ist ungeklärt. Das Log enthält keinen abschließenden
Sitzungsmarker. Die aktualisierte EXE-Inventarisierung zählt
68 Vorkommen und 44 unterschiedliche Hashes; gegenüber dem
vorigen Archiv fehlt eine separate Windows-EXE, alle übrigen
94 Scanner-Zeilen stimmen überein. Die ausführliche Tabelle,
Batch-Datei und Reproduktionsanleitung sind im selben PR
erhalten, nicht aber das private Log. Keine neue Schreibfreigabe.

CI-Nachtrag zu #118: Die C89-Prüfungen und die Windows-Builds
waren erfolgreich. Der Dokumentationstest erwartete noch die
alte, mit Bindestrichen zusammengesetzte Versionsangabe. Der
Test prüft nun den Laufzeitbanner in der Waffenreferenz und im
EXE-Inventar sowie die Abgrenzung zum HAM-Dateiformat. Beide
Generatoren wurden auf denselben Dokumentationsstand gebracht;
keine Waffenwerte verändert. Die beiden Python-Generatoren
kompilieren lokal, die vollständige CI-Wiederholung steht aus.

## Vclip-Ressourcen für Feuerbälle und animierte Waffen (PR #119)

![Feuerball und Waffe verwenden unterschiedliche Ressourcenreferenzen](figures/d1-lifetime-vclip-consumers.svg)

Feuerbälle beziehen ihre Vclip-ID aus object.id, animierte
Waffen hingegen aus Weapon_info[id].weapon_vclip. Die
gespeicherte Render-Union bestimmt diese beiden Clip-IDs nicht.
Die neue gemeinsame C89-Prüfung verlangt einen definierten
Clip mit positiver Gesamtdauer play_time. Bei Feuerbällen
gilt die neue Dauerregel nur für positive Restlebensdauer;
der bisherige Indexcheck bleibt auch für abgelaufene
Feuerbälle erhalten. Der Waffen-Renderer besitzt diese
Lebensdauer-Abfrage nicht. Unbenutzte Objektplätze sowie
andere Renderpfade erhalten keine neue Regel.

![Zwei Wege zur Vclip-Tabelle und ihre aktiven Bedingungen](figures/d1-lifetime-vclip-validation.svg)

Die Gesamtdauer play_time ist nicht die Einzelbilddauer
frame_time. Die Waffengrafik benötigt play_time zum
wiederholten Abziehen der Clipdauer und die gemeinsame
Bildberechnung als Divisor. Null und negative Werte sind
daher keine zulässige Voraussetzung für diesen aktiven
Verbraucher. Positive Werte allein garantieren allerdings
noch keine sichere Festkommadivision oder akzeptable Laufzeit.
Die neue Metadatenstruktur benötigt 100 zusätzliche Bytes.

Mit dem wieder hinzugefügten Venture-Spielstand umfasst die
ausgewählte Referenzmenge nun 22 v7-Spielstände. 957 Roboter
und 837 Powerup-/Geiselobjekte, davon 60 Geiseln; weiterhin
neun animierte Waffen und 14 Feuerbälle, zehn davon mit
positiver Restlebensdauer. Alle 23 tatsächlichen
lebensdauerbezogenen Objektprüfungen bestanden.

Lokal: 14 neue C89-Sanitizerprüfungen, 11 Python-Tests,
590 PIG-Kopien und 1880 Objektprüfungen (1157 Annahmen,
723 Ablehnungen) stimmen mit der unabhängigen Referenz
überein. Auch die vergrößerten Modell- (74646), Clip-
(60264), Timer- (7533) und Bilddauer-Matrizen (1400)
bestanden. Beide Originalarchive unverändert. Die beiden
aktuellen C-Quelldateien wurden lokal neu kompiliert; 14
Quell-/Test-/Werkzeug-Blobs abgeglichen. Elf neue integrierte
Fälle vorbereitet, syntaxgeprüft, noch nicht ausgeführt.
#118 CI und verifiziertes Artefakt bestanden. Keine neue
Schreibfreigabe oder vollständige Validierung des neuen
Venture-Spielstandes. Keine Originalspielausführung.
Quellen und Details:
[Format](../file-formats/D1_REGISTERED_VALIDATION.md),
[PIG](../file-formats/D1_PIG_METADATA.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #119](https://github.com/ixylon88/DescentMaster-Revival/pull/119).

Nachtrag zum Versionslog: Der Maintainer bestätigt in einem
separaten XP-Versuch, dass die D2-Win95-Version grundsätzlich
keinen Konsolenbanner ausgibt. Das Fehlen des Banners ist
daher kein eigenständiger Fehlernachweis. Exitcode 13 und die
eigentliche Versionsanzeige bleiben separat zu klären.

## Vom Feuerball zur Bildnummer: Festkommadivision (PR #120)

![Schematische Explosion mit fünf Einzelbildern](figures/d1-lifetime-frame-sequence.svg)

Sei n die Anzahl der Bilder, p die Gesamtspieldauer und t die
Restlebensdauer in Rohwerteinheiten. In VCLIP.C berechnet die
Originalengine zunächst x = (n-1)*t. Darauf folgt fixdiv(x,p),
also der vorzeichenbehaftete Quotient q = trunc(65536*x/p).
Die nächste Operation f2i ist der arithmetische Rechtsshift
um 16 Bit.

Für gewöhnliche nichtnegative Restzeiten lautet die allgemeine
Formel für den nullbasierten Bildindex:

$
\boxed{i=n-1-\left\lfloor(n-1)\frac{t}{p}\right\rfloor}
$

| Variable | Bedeutung |
|---|---|
| $n$ | Anzahl der Einzelbilder |
| $p$ | Gesamtdauer der Animation |
| $t$ | Verbleibende Lebensdauer |
| $i$ | Berechneter Bildindex |
| $\lfloor\cdot\rfloor$ | Abrunden auf die nächstkleinere ganze Zahl |

$p$ und $t$ stehen in denselben Einheiten; ihr Quotient ist
dimensionslos. Bei $t=p$ ergibt sich das erste Bild ($i=0$),
bei $t=0$ das letzte ($i=n-1$). Bei einem Feuerball wird dieser
letzte mathematische Endpunkt aufgrund der Lebensdauerabfrage
nicht mehr gezeichnet. Die Formel setzt die gültige arithmetische
Auswertung aus #120 voraus; außerhalb des normalen Zeitbereichs
gelten die dort beschriebenen Clamp- und Skip-Regeln.

![Zwei unabhängige arithmetische Grenzen und die Bildauswahl](figures/d1-lifetime-fixed-division.svg)

Ein gültiger positiver Divisor ist notwendig, aber nicht
hinreichend: Das erste Produkt und danach der Quotient müssen
in signed 32 Bit passen. Der veröffentlichte FIX.H benutzt
IDIV auf EDX:EAX; die Division kann trotz eines gültigen
Divisors einen Divide Error auslösen. Die Grenze ist asymmetrisch:
-2147483648 ist darstellbar, +2147483648 nicht.
Unser C89-Prüfer kontrolliert beide Grenzen mit unsigned
Beträgen und Divisionen, ohne selbst eine gefährliche
Multiplikation oder eine native 64-Bit-Zahl zu benötigen.
Der PIG-Leser behält nun die tatsächlichen Gesamtdauern
statt der bisherigen positiven Flags (netto 210 weitere Bytes).

Bei animierten Waffen zieht die Engine die Clipdauer ab,
solange die Restlebensdauer größer als p ist. Das ist nicht
einfach L mod p: Bei einem exakten positiven Vielfachen bleibt
p übrig. Wir berechnen für L>p deshalb ((L-1) mod p)+1
in konstanter Schrittzahl, ohne die möglicherweise teure
Originalschleife auszuführen. Feuerbälle werden nicht
zyklisch umgewickelt. Die neue Regel begrenzt nur die
arithmetische Darstellbarkeit, nicht die praktische Laufzeit
der ursprünglichen Engine.

Lokal bestanden 26 C89-Sanitizerprüfungen und 12 Python-Tests.
In 11230 unabhängigen Grenzfällen stimmten die Entscheidungen
mit exakter Python-Arithmetik überein: 8733 zulässig,
1288 scheitern am Produkt, weitere 1209 am IDIV-Quotienten.
Alle 23 tatsächlichen Waffen-/Feuerballobjekte und die
gesamte frühere private Referenzmatrix mit 22 Spielständen
bestanden ebenfalls. Beide Archive unverändert. Die #119-CI
und das verifizierte Artefakt bestanden; sieben zusätzliche
integrierte Fälle sind vorbereitet, noch nicht im neuen
Gesamtparser ausgeführt. Keine neue Schreibfreigabe oder
Originalspielausführung.
Quellen und Reproduktion:
[Validierung](../file-formats/D1_REGISTERED_VALIDATION.md),
[PIG](../file-formats/D1_PIG_METADATA.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #120](https://github.com/ixylon88/DescentMaster-Revival/pull/120).

## Türanimationen und Schleifenkosten (PR #121)

![Schematische Tür mit fünf Animationsbildern in beide Richtungen](figures/d1-door-animation-sequence.svg)

Die Türanimation verwendet nicht die Restlebensdauer des Objekts,
sondern die verstrichene Zeit $T$ aus ActiveDoors. Die
Gesamtspieldauer $p$ und Bildzahl $n$ stammen aus WallAnims,
nicht aus der Vclip-Tabelle. WALL.C dividiert zuerst ganzzahlig
die Gesamtspieldauer durch die Bildzahl (hier alle Zeiten als
16.16-Rohwerte):

$$
d=\left\lfloor\frac{p}{n}\right\rfloor
$$

Für nichtnegative verstrichene Zeit und positiven Divisor folgt:

$$
\begin{aligned}
i_{\mathrm{öffnen}}&=\left\lfloor\frac{T}{d}\right\rfloor\\
i_{\mathrm{schließen}}&=n-1-\left\lfloor\frac{T}{d}\right\rfloor
\end{aligned}
$$

![Ganzzahldivision und gültige Türdauer](figures/d1-door-frame-duration.svg)

Die Engine benötigt $d\geq1$ im Rohwertformat. Eine positive
Gesamtdauer allein reicht nicht: Wenn $0<p<n$, entsteht der
Divisor null. Daher prüft der gemeinsame C89-Ressourcenleser
nun bei jeder gespeicherten Tür (auch geschlossenen oder
wartenden Türen, die später animiert werden können):

$$
\boxed{p_{\mathrm{raw}}\geq n}
$$

Das Vorzeichen der 32-Bit-Gesamtdauer muss positiv sein.
Zerstörbare Wände verwenden die Bildzahl anders und erhalten
keine neue Zeitregel; für sie bleibt die bisherige Indexprüfung.
Unbenutzte Wandclip-Ressourcen werden nicht pauschal abgelehnt.
Die Metadaten enthalten nun 120 weitere Bytes (30 Rohdauern).
Die nächste Untersuchung betrifft die gespeicherte Türzeit,
ihre Erhöhung je Türteil und die Umkehr beim Öffnen/Schließen.
Die obigen Indexformeln sind kein Nachweis gültiger Zustände
bei negativen Türzeiten, und noch keine Prüfung der Türzeit.

### Wie teuer sind die Originalschleifen?

Für animierte Waffen mit Restlebensdauer $L$ und Gesamtspieldauer
$p>0$ ist die exakte Zahl der Abzüge (alle Größen in Rohwerten):

$$
k_{\mathrm{Waffe}}=\max\left(0,\left\lfloor\frac{L-1}{p}\right\rfloor\right)
$$

Für die Powerup-Schleife mit gespeichertem Timer $s$, positiver
Einzelbilddauer $d$ und FrameTime $\Delta$ (sofern die erste
Subtraktion darstellbar ist):

$$
k_{\mathrm{Powerup}}=\max\left(0,\left\lceil\frac{\Delta-s}{d}\right\rceil\right)
$$

Die ganzzahligen Modelle zählen die Durchläufe ohne die
Originalschleifen auszuführen. Bei den neun ursprünglichen
animierten Waffen beobachteten wir 1, 5, 12, 15, 16, 16, 18,
19 und 19 Abzüge. Die 837 Powerup-/Geiselobjekte benötigen
bei maximaler normaler FrameTime höchstens sechs Schritte.
Das sind Referenzbefunde, keine universellen Grenzen.
Arithmetisch zulässige Extremwerte können wesentlich teurer
sein (bei Rohdauer 1 bis zu 2147483646 Waffenabzüge bzw.
2147483648 Powerup-Schritte nach gültiger erster Subtraktion).
Es wird noch kein willkürliches Laufzeitlimit eingeführt.
EFFECTS.C enthält einen weiteren Timer- und Frame-Loop;
Ressourcen-/Laufzeitkontext und aktive Verbraucher müssen
separat geklärt werden.

### Referenzbefunde und Tests

22 ausgewählte v7-Spielstände enthalten 1404 Wanddatensätze,
darunter 738 Türwände, 58 zerstörbare Wände und 6 aktive
Türdatensätze (alle mit einem Teil). Alle 1404 Wandprüfungen
bestanden. Die aktive Türzeit reicht von 0 bis 291096 Rohwerten;
Wartezeiten sind nicht mit dem laufenden Öffnen gleichzusetzen.
Die Wände verwenden 19 verschiedene Türclips. Bei den
Originaltüren liegt die Gesamtspieldauer zwischen 52428 und
72089 Rohwerten, die Bildzahl zwischen 5 und 15.
15 fokussierte C89-Sanitizerprüfungen, 13 Python-Tests
(darunter 2520 Vergleiche der Waffenschleifenformel mit der
direkten Schleife), 630 PIG-Mutationen und 1890 Wandprüfungen
(1230 Annahmen, 660 Ablehnungen) bestanden lokal.
Die vollständige vorherige private Komponentenmatrix wurde
erneut ausgeführt und bestand. Beide Originalarchive sind
unverändert. Die neun neuen Integrationsfälle sind syntaxgeprüft
und mit dem alten #120-Parser als Baseline ausgeführt
(alle neun vor der neuen Regel angenommen). Die neuen
Ablehnungsentscheidungen im Gesamtparser und die angepasste
alte Ressourcen-Testfixture warten auf CI. Keine neue
Schreibfreigabe und keine Originalspielausführung.
Die frühere #120-CI bestand einschließlich 18 integrierter
Vclip-Fälle; das verifizierte Artefakt wurde lokal erneut geprüft.

Quellen: [WALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L575-L765),
[WALL.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H),
[VCLIP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/VCLIP.C),
[EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C),
[Validierungsdetails](../file-formats/D1_REGISTERED_VALIDATION.md),
[PIG](../file-formats/D1_PIG_METADATA.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #121](https://github.com/ixylon88/DescentMaster-Revival/pull/121).

## Richtungsumkehr und gespeicherte Türzeit (PR #122)

![Eine schließende Tür wird wieder geöffnet](figures/d1-door-reversal.svg)

Wenn eine schließende Tür erneut geöffnet wird, startet die
Animation nicht von vorn. WALL.C verwendet die bisher
verstrichene Zeit $T$ und die Gesamtspieldauer $p$ des Clips
der angesprochenen Wand:

$$
\boxed{T_{\mathrm{neu}}=\max(0,p-T)}
$$

Für $0\leq T\leq p$ gilt beim kontinuierlichen Modell:
Der bereits erreichte Öffnungsgrad $1-T/p$ beim Schließen
entspricht genau $T_{\mathrm{neu}}/p$ beim erneuten Öffnen.
Die diskrete Bildauswahl aus #121 benutzt dagegen eine
abgerundete Einzelbilddauer und eine ganzzahlige Bildnummer.
Deshalb ist eine exakt identische Textur im Umkehrmoment
nicht garantiert. Bei $T>p$ setzt der Originalcode die
Zeit auf null zurück. Der Clamp erfolgt erst nach der
Subtraktion; eine darstellbare Subtraktion ist Voraussetzung.

![Zustandsabhängige Erhöhung des gemeinsamen Türtimers](figures/d1-door-clock-budget.svg)

Die Engine liest den Zustand der ersten Vorderwand eines
ActiveDoors-Eintrags. Wartende Türen erhöhen die Zeit einmal
je Frame, öffnende oder schließende Türen innerhalb der
Schleife je durchlaufenem Türteil. Für die normale FrameTime
$\Delta$ gilt im veröffentlichten GAME.C der obere Rohwert
$D=\lfloor 65536/5\rfloor=13107$. Sei $m$ die Zahl der
Türteile (eins oder zwei), und $k=1$ für Warten, $k=m$ für
Öffnen und Schließen. Wir verlangen für aktive Timer:

$$
\boxed{0\leq T_{\mathrm{raw}}\leq 2^{31}-1-kD}
$$

Das ist eine konservative Schranke für alle geplanten
Additionen eines normalen Frames. Eine Zustandsänderung,
das Entfernen eines Eintrags oder ein blockierter Schließweg
kann tatsächlich weniger Additionen bewirken. Der Prüfer
simuliert diese Verzweigungen nicht. Die nichtnegative
Zeit ist eine eigene semantische Voraussetzung: Die Engine
initialisiert den Timer bei null und begrenzt die Umkehr
nach unten auf null. Bei nichtnegativem $T$ und positivem
Clip-$p$ aus #121 ist auch $p-T$ als signed 32 Bit darstellbar.
Eine Zeit größer als die Clipdauer bleibt erlaubt; gerade
wartende Türen können solche Werte aufweisen. Geschlossene
Einträge (Zustand 0) haben in wall_frame_process keinen
Timerverbraucher; ihr Zeitwert bleibt durch diese neue
Regel ungeprüft. Das bedeutet nicht, dass ihre übrige
Listenkonsistenz bewiesen wäre.

Der Streaming-Parser speichert zusätzlich 175 Zustandsbytes
der Wandtabelle und liest die Zeit bei +12 im 16-Byte-
ActiveDoors-Datensatz. Es werden keine zusätzlichen
PIG-Metadaten benötigt. Die neue Referenzdiagnose lautet
"door timer"; sie ist unabhängig von der PIG-Datei.

In unseren 22 Referenzspielständen finden sich sechs aktive
Türdatensätze, alle einteilig: ein öffnender (39321), drei
wartende (139498, 268918, 291096) und zwei schließende
(0, 17317). Alle sechs bestehen die neue Regel. 240 C89-
Sanitizerprüfungen, 14 Python-Tests und 20640 unabhängige
Grenzfallvergleiche (5676 Annahmen, 14964 Ablehnungen)
bestanden lokal. Die gesamte bisherige private
Komponentenmatrix einschließlich 1404 Wänden wurde
erneut erfolgreich ausgeführt; beide Archive unverändert.
Elf neue Gesamtparser-Fälle wurden mit #121 als Baseline
ausgeführt (alle noch akzeptiert); die neuen Entscheidungen
warten auf CI. Beide #121-Workflows und die bisherigen
Integrationsgruppen bestanden. Die zwei Türteile sind
in den isolierten Grenzfallprüfungen abgedeckt, nicht in
einem echten Originalspielstand oder neuen integrierten
Zweiteiler. Keine neue Schreibfreigabe.

Quellen: [WALL.C, Richtungsumkehr](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L420-L476),
[Öffnen und Schließen](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L575-L759),
[Zustandsdispatch](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L948-L971),
[GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C),
[Validierungsdetails](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #122](https://github.com/ixylon88/DescentMaster-Revival/pull/122).

## Türlisten und gegenüberliegende Segmentseiten (PR #123)

![Zwei Türseiten verbinden benachbarte Segmente](figures/d1-door-face-pairs.svg)

Eine Tür besteht in der gespeicherten Welt aus zwei Wanddatensätzen,
je einem auf jeder Seite des Durchgangs. Ein ActiveDoors-Eintrag
verwaltet bis zu zwei solche Paare. Die Engine ermittelt die
gegenüberliegende Seite über Segments[seg].children[side] und
find_connect_side; zwei gültige Wandnummern allein beweisen deshalb
noch nicht, dass sie tatsächlich zusammengehören.

Seien $f=(a,s)$ und $b=(b,t)$ die beiden Segmentseiten und $c$
die Kindsegment-Abbildung. Für jedes aktiv verarbeitete Paar
verlangen wir mit der unabhängig gelesenen Leveltopologie:

$$
c(a,s)=b,\qquad c(b,t)=a.
$$

Die bisherige Prüfung der Segmentseiten stellt außerdem sicher,
dass jede gespeicherte Wand ihrer angegebenen Seite zugeordnet ist.
Die neue Paarprüfung greift nur, wenn die Leveltopologie vorliegt
und die erste Vorderwand einen aktiven Zustand hat. Eine
geschlossene Listeintragung wird dadurch nicht neu eingeschränkt.
Die Referenzdiagnose lautet "door face pair".

![Türzustand und Mitgliedschaft in der aktiven Liste](figures/d1-door-membership.svg)

Bei der Richtungsumkehr einer schließenden Tür sucht WALL.C den
Wandindex unter den Vorder- und Rückseiten aller aktiven Teile.
Fehlt er, ist die Suchvoraussetzung nicht erfüllt. Sei $A$ die
Menge der Wandnummern, die in den aktiven Listeneinträgen vorkommen.
Für jede Türwand $w$ im Zustand CLOSING verlangen wir daher

$$
w\in A.
$$

Der Parser besitzt bereits die Mitgliedschaftsmarkierungen door_seen;
die neue Prüfung nach der Türliste benötigt keinen zusätzlichen
Speicher. Diagnose: "door reversal membership".

Wichtig ist die Ausnahme beim Öffnen: Eine nichtautomatische Tür
wird nach Abschluss der Öffnungsanimation aus ActiveDoors entfernt,
ohne dass WALL.C dabei zwingend den Öffnungszustand zurücksetzt.
Ebenso ändert der Übergang vom Warten zum Schließen zunächst nur
den Zustand der ersten Vorderwand. Daher verlangen wir weder eine
pauschale Mitgliedschaft aller nichtgeschlossenen Wände noch
identische Zustände der beiden Wandseiten.

### Warum Vorder- und Rückwand verschiedene Zustände haben können

Der sichtbare Durchgang und seine beiden gespeicherten Wandseiten
sind unterschiedliche Betrachtungsebenen. Die Türtextur kann zwei
symmetrische Türblätter oder mehrere grafische Teilflächen zeigen.
Die beiden Wanddatensätze entsprechen dagegen den gegenüberliegenden
Segmentseiten, nicht jeweils einem beweglichen Türblatt. Auch die
bis zu zwei Türteile eines ActiveDoors-Eintrags sind Paare von
Wandseiten, keine Aussage über die Zahl der sichtbaren Türblätter.

![Drei Phasen einer Tür: beide Seiten warten, nur die Vorderwand schließt, anschließend schließen beide Seiten](figures/d1-door-state-asymmetry.svg)

Seien $S_{\mathrm{v}}$ und $S_{\mathrm{h}}$ die Zustände der
Vorder- bzw. Hinterwand. Für den Zustandspaarvektor schreiben wir

$
\mathbf S=(S_{\mathrm{v}},S_{\mathrm{h}}).
$

Mit $W=\mathrm{WAITING}=2$ und $C=\mathrm{CLOSING}=3$
zeigt der veröffentlichte Originalcode den folgenden möglichen
Ablauf:

$
(W,W)\longrightarrow(C,W)\longrightarrow(C,C).
$

Die mittlere Phase ist kein physischer Widerspruch, sondern eine
Asymmetrie der gespeicherten Zustandsvariablen. In
[WALL.C, wall_frame_process](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L948-L971)
wird zunächst die erste Vorderwand als $w$ ausgewählt. Nach
Ablauf der Wartezeit ändert der Code nur ihren Zustand.
Kurzer Originalquelltextauszug zur Erläuterung:

```c
if (d->time > DOOR_WAIT_TIME) {
    w->state = WALL_DOOR_CLOSING;
    d->time = 0;
}
```

Die Rückwand bleibt bei diesem Übergang unverändert. Mit der
verstrichenen Wartezeit $T$ nach der Timererhöhung und der
Wartezeitschwelle $T_{\mathrm{wait}}$ gilt:

$
T>T_{\mathrm{wait}}
\quad\Longrightarrow\quad
(\mathbf S,T)\mapsto((C,W),0)
$

für den Ausgangszustand $\mathbf S=(W,W)$. Der entsprechende
Zweig führt in demselben Aufruf nicht bereits die Schließroutine
aus. Sobald die anschließende Schließroutine tatsächlich ein
Zwischenbild zeichnet ($i>0$), aktualisiert sie beide Seiten.
Siehe [WALL.C, do_door_close](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L740-L759),
insbesondere die beiden Originalanweisungen:

```c
Walls[seg->sides[side].wall_num].state = WALL_DOOR_CLOSING;
Walls[csegp->sides[Connectside].wall_num].state = WALL_DOOR_CLOSING;
```

Bei einem blockierten Durchgang kann die Schließroutine zuvor
zurückkehren; bei erreichtem Animationsende kann sie beide Seiten
direkt auf CLOSED setzen. Die drei gezeichneten Phasen sind daher
ein möglicher Ablauf, keine Garantie dreier aufeinanderfolgender
Frames. Der unterschiedliche Zustand allein erzeugt auch keine
unterschiedliche Türtextur: [wall_set_tmap_num](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L308-L325)
weist beim normalen Spielbetrieb beiden Seiten denselben
ausgewählten Texturindex zu (primäre oder sekundäre Textur):

$
\tau_{\mathrm v}\gets\tau_i,\qquad
\tau_{\mathrm h}\gets\tau_i.
$

Diese gemeinsame Zuweisung ist keine Behauptung, dass sämtliche
Textur- und Zustandsfelder zu jeder Zeit identisch sind. Die
Textur zeigt einen zusammenhängenden Durchgang, während die
Steuerungsvariablen kurzzeitig auseinanderlaufen können.

Die zunächst naheliegende Gleichheit

$
S_{\mathrm v}=S_{\mathrm h}
$

ist folglich **keine Invariante** der Originalengine. Unser
bereits in #123 untersuchter Originalspielstand enthält genau
das Paar $(C,W)=(3,2)$. Der Quelltext erklärt dessen Erreichbarkeit;
er beweist nicht den konkreten zeitlichen Entstehungsverlauf
dieses einzelnen Spielstands. Das ist ein besonders anschauliches
Beispiel dafür, warum wir die tatsächliche Zustandsmaschine
untersuchen und nicht eine idealisierte physikalische Welt
als Validierungsmaßstab verwenden.

| Gespeicherter Zustand einer Türwand | In ActiveDoors | Nicht in ActiveDoors |
|---|---:|---:|
| Geschlossen | 0 | 716 |
| Öffnend | 2 | 10 |
| Wartend | 7 | 0 |
| Schließend | 3 | 0 |

Alle sechs aktiven Paare in den 22 Originalspielständen liegen
auf gegenüberliegenden Segmentseiten. Drei Paare haben Zustand
(2,2), eines (1,1), eines (3,3) und eines (3,2). Die tatsächliche
Asymmetrie (3,2) bleibt zulässig. Es gibt keine gespeicherten
zweiteiligen aktiven Türen oder gesetzten linked_wall-Verweise
bei Türwänden in dieser Referenzmenge. Die neuen synthetischen
Fälle decken zwei Teile, vertauschte Gegenwände, asymmetrische
Zustände und fehlende Einträge ab. Die Bezeichnung zweiteilig
beschreibt hier die ActiveDoors-Struktur, nicht eine vollständig
nachgewiesene ursprüngliche linked_wall-Topologie.

Lokal wurden die 22 Originale lesend mit dem unabhängigen Python-
Inventar ausgewertet; die sechs Paare und alle drei schließenden
Wandseiten erfüllen die neuen Bedingungen. 14 Python-Tests
bestanden, beide Archive unverändert. Zehn neue integrierte
Fälle wurden mit dem vorherigen #122-Parser als Baseline
ausgeführt und angenommen. Die neue C89-Parserfassung ist
noch nicht lokal gebaut, ihre erwarteten drei Ablehnungen und
sieben Annahmen sind Aufgabe der neuen CI. Die früheren privaten
Mutationsmatrizen wurden diesmal nicht erneut ausgeführt.
Die #122-CI und das verifizierte Diagnoseartefakt bestanden
alle bisherigen Integrationsgruppen. Keine Schreibfreigabe.

Quellen: [WALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L420-L638),
[Zustandsdispatch](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L948-L971),
[Formatdetails](../file-formats/D1_REGISTERED_VALIDATION.md),
[Reproduktion](../../modern/tools/README.md),
[PR #123](https://github.com/ixylon88/DescentMaster-Revival/pull/123).

Nachtrag (PR #124): Die beiden #123-CI-Workflows sind erfolgreich;
auch die zehn neuen integrierten Türlistenfälle bestanden.
Die zusätzliche Abbildung und Erläuterung ändern keine Parserregel.

## Gekoppelte Türen: zwei Durchgänge, eine Steuerung (PR #125)

![Zwei getrennte Durchgänge werden über linked_wall gekoppelt](figures/d1-linked-door-pair.svg)

Die Vorder- und Rückwand einer Tür gehören zu einem einzigen
Durchgang. Der zusätzliche Verweis linked_wall verbindet dagegen
ausgewählte Wandseiten zweier verschiedener Türen. Er ist nicht
mit dem Kindsegment-Verweis oder den sichtbaren Türblättern zu
verwechseln. Ein ActiveDoors-Eintrag kann bei einer Kopplung zwei
Teile und damit vier Wandnummern enthalten.

Der veröffentlichte Originaleditor
[MEDWALL.C, wall_link_doors](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EDITOR/MEDWALL.C#L1121-L1152)
prüft die Türtypen der beiden ausgewählten Wände und setzt
gegenseitige Verweise. Die zentrale Originalzuweisung lautet:

```c
w1->linked_wall = w2-Walls;
w2->linked_wall = w1-Walls;
```

Mit der Menge $V$ der Wandindizes und der partiellen Abbildung
$\ell:V\rightharpoonup V$ (der Sentinel -1 bedeutet undefiniert)
lässt sich eine Kopplung schreiben als

$$
\boxed{\ell(u)=v,\qquad\ell(v)=u,\qquad u\ne v}
$$

Auf der Definitionsmenge ist $\ell$ also eine fixpunktfreie
Involution: $\ell(\ell(u))=u$. Die bisherigen Prüfungen
erzwingen diese gegenseitigen Referenzen und schließen
Selbstverweise bereits aus.

![Unterschied zwischen geometrischem Gegenüber und logischer Kopplung](figures/d1-linked-door-graph.svg)

Die geometrische Beziehung sei $g(u)$, die Wandseite des
gegenüberliegenden Segments, sofern die entsprechende Wand
vorhanden ist. In der veröffentlichten
[WALL.C, wall_open_door](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L479-L515)
wird für den zweiten Teil die gekoppelte Wand ausgewählt und
deren Gegenüber separat über die Levelgeometrie bestimmt.
Schematisch lauten die beiden Teile

$$
(u,g(u)),\qquad(v,g(v)),\quad v=\ell(u).
$$

Eine Kopplung darf deshalb nicht einfach auf die Gegenwand des
eigenen Durchgangs zeigen. Andernfalls würde der Aufbau beide
Wandseiten nochmals als den zweiten Teil eintragen und der
bestehende Eindeutigkeitscheck von ActiveDoors wäre verletzt.
Diese zusätzliche Voraussetzung gilt für gekoppelte Türwände
auch im geschlossenen Zustand, da die Engine sie später öffnen
kann. Aus dem editorseitigen Türtypcheck und dem Laufzeitverbrauch
leiten wir die neuen Bedingungen ab:

* Ein definierter linked_wall-Verweis einer Tür muss auf eine
  weitere Tür zeigen.
* Bei unabhängig geprüfter Leveltopologie müssen beide
  ausgewählten Seiten interne Segmentverbindungen sein.
* Die ausgewählten Seiten dürfen nicht die reziproken Seiten
  desselben Durchgangs sein.

Der Parser vergleicht die bereits gespeicherten Segment- und
Seitenindizes mit der unabhängig gelesenen Kindsegment-Tabelle.
Es ist kein zusätzlicher Speicher nötig. Diagnose bei falschem
Zieltyp: "linked door type"; bei ungeeigneten oder identischen
Durchgangsseiten: "linked door faces". Referenzprüfung ohne
Levelgeometrie prüft den Typ, nicht die Geometrie. Die Regeln
für Verweise zwischen Nichttüren bleiben unverändert.

Die Prüfung beweist noch nicht, dass alle Gegenwände existieren,
die ursprüngliche Kopplung vollständig mit ActiveDoors
übereinstimmt oder alle Zustandsübergänge sicher sind. Sie
verlangt weder die Kopplung auch der Rückseiten noch eine
bestimmte Orientierung oder räumliche Nachbarschaft der beiden
Türen. Der Originaleditor verknüpft ausgewählte Seiten; er
garantiert nicht, dass jede denkbare Verknüpfung sinnvoll ist.

### Referenzbefunde und Tests

In den 22 ausgewählten v7-Spielständen finden sich weiterhin
738 Türwände, davon keine mit gesetztem linked_wall. Die
neue Regel hat daher keine echte gekoppelte Tür als
Positivreferenz; das unabhängige Inventar bestätigt lediglich,
dass die beobachteten Türwände von der neuen Regel nicht
ausgeschlossen werden. Beide Archive blieben unverändert.

Neun neue synthetische Gesamtparserfälle unterscheiden
ungekoppelte Türen, drei Orientierungen einer Verbindung
zwischen unterschiedlichen Durchgängen, die falsche Kopplung
der Vorder-/Rückseite derselben Tür, zwei falsche Zieltypen,
eine unveränderte Nichttür-Verknüpfung und eine Randseite.
Alle neun bestanden den Lauf mit dem alten #123-Parser als
Baseline. Für den neuen Parser sind fünf Annahmen und vier
Ablehnungen vorgesehen. Python-Syntaxprüfung bestanden;
das tatsächlich getestete Skript stimmt mit dem Git-Blob
überein. Der neue C89-Parser wurde nicht lokal kompiliert.
Die abschließende CI steht aus. Die bisherigen privaten
Mutationsmatrizen wurden nicht erneut ausgeführt.

Beide #123-CI-Workflows waren erfolgreich. Das verifizierte
Diagnoseartefakt bestand lokal erneut 332 Struktur-, 184
PIG-, 32 Objektprüfungen, 14 Python-Selbsttests und alle
13 bisherigen integrierten Gruppen. Keine neue
Schreibfreigabe und keine Originalspielausführung.

Quellen und Reproduktion:
[WALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L479-L515),
[MEDWALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EDITOR/MEDWALL.C#L1121-L1174),
[Validierung](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #125](https://github.com/ixylon88/DescentMaster-Revival/pull/125).

## Gegenwandbesitz und Reserveplatz der Türliste (PR #126)

![Gekoppelte Türen benötigen tatsächlich eingetragene Gegenwände](figures/d1-linked-door-ownership.svg)

Der Kopplungspartner einer Tür ist seit #125 auf einen
anderen internen Durchgang beschränkt. Doch allein die
geometrische Verbindung beweist nicht, dass auf der
gegenüberliegenden Seite auch eine Wand vorhanden ist.
WALL.C wall_open_door verwendet den Wandindex der
Gegenseite beim Aufbau des ActiveDoors-Eintrags.

Sei $c(a,s)$ der Nachbar des Segments $a$ über Seite $s$,
und $W(a,s)$ die tatsächlich im Spielstand eingetragene
Wandnummer oder der Sentinel $\bot$. Sei $(b,t)$ die
eindeutige reziproke Seite in der unabhängig geprüften
Leveltopologie. Für eine gekoppelte Tür verlangen wir

$$
c(a,s)=b,\quad c(b,t)=a,\quad
W(b,t)\ne\bot,\quad
\operatorname{type}(W(b,t))=\mathrm{WALL\_DOOR}.
$$

Das gilt für beide ausgewählten Kopplungspartner. Ein
vorhandener Wanddatensatz ohne tatsächlichen Seitenbesitz
reicht nicht. Die vorhandene Streaming-Prüfung der
Segmentseiten kennt bereits die Wandnummer und ihre
tatsächliche Seite. Sie übernimmt den aufgelösten
Seitenindex in das vorhandene Reader-Array, auch wenn im
Wanddatensatz ein Seitensentinel steht. Nach Abschluss
des Seitenabschnitts prüft sie den Gegenwandbesitz mit
diesen Informationen. Keine zusätzliche persistente
Metadatenstruktur; eine begrenzte Suche in höchstens
175 Wanddatensätzen pro gekoppelter Wand genügt.
Diagnose: "linked door opposite". Die neue Regel ist
auf gekoppelte Türen mit unabhängig geprüfter Geometrie
beschränkt. Sie legt keine neuen Regeln für ungekoppelte
Wände oder die Gleichheit der Türzustände fest.

### Physische Kapazität ist nicht gleich sicherer Listengrenze

![50 Arrayplätze mit einem benötigten Reserveplatz](figures/d1-door-list-reserve.svg)

[WALL.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H)
definiert MAX_DOORS als 50; WALL.C reserviert entsprechend
ActiveDoors[MAX_DOORS]. Bei $N=50$ sind die gültigen
Arrayindizes $0,\ldots,49$. Die gespeicherte Anzahl $m$
bestimmt das aktive Präfix mit Indizes $0,\ldots,m-1$.

Die Originalroutinen verwenden jedoch auch den Platz
unmittelbar hinter der aktiven Liste. Kurzer Originalauszug
aus [WALL.C, do_door_open](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L619-L635):

```c
ActiveDoors[Num_open_doors].time = 0;
```

Dasselbe Muster findet sich beim Schließen; beim Entfernen
eines Eintrags kopiert die Verschiebeschleife bis zum
Index Num_open_doors. Auch die Originalassertion nach
Anlegen eines Eintrags verlangt Num_open_doors < MAX_DOORS.
Die notwendige Reservebedingung für diese Zugriffe lautet:

$$
\boxed{0\le m<N}
$$

Die reine Formatprüfung behält die physische Grenze
$m\le N$; die Referenz-/Ressourcenprüfung verlangt
konservativ $m\le49$. Bei 50 Einträgen meldet sie
"door list capacity"; 51 bleiben ein struktureller
Zählfehler. Die Regel fordert die Reserve unabhängig von
den aktuellen Zuständen und simuliert nicht, ob eine
bestimmte Routine den Platz im nächsten Frame tatsächlich
benutzt. Auch eine Liste mit 49 Einträgen garantiert
nicht, dass zukünftige Türöffnungen sicher bleiben.
Es ist keine Reparatur der Originalengine.

### Referenzbefunde und Tests

#125 ist gemergt, beide CI-Workflows waren erfolgreich.
Das verifizierte Diagnoseartefakt bestand lokal 332
Struktur-, 184 PIG-, 32 Objektprüfungen, 14 Python-Tests
und alle 14 bisherigen Integrationsgruppen einschließlich
der neun Kopplungsfälle.

Die 22 ausgewählten v7-Originale wurden erneut unabhängig
inventarisiert: 738 Türwände, keine gesetzte Türkopplung,
insgesamt sechs aktive Einträge. Die neue Kapazitätsgrenze
schließt keines dieser Originale aus. Beide Archive blieben
unverändert. Eine echte gekoppelte Tür fehlt als Referenz.

Neun neue synthetische Fälle wurden mit dem vorherigen
#125-Parser als Baseline ausgeführt, einschließlich eines
tatsächlich zugeordneten Gegenwanddatensatzes mit Sentinel,
eines nicht zugeordneten Datensatzes und der Kapazitäten
49, 50 und 51. Alle erwarteten Baseline-Ergebnisse und die
Byteerhaltung bestanden. Für den neuen Parser sind fünf
Annahmen und vier Ablehnungen vorgesehen; die neue
C89-Fassung wurde nicht lokal kompiliert. CI steht aus.
Die früheren privaten Mutationsmatrizen wurden nicht
erneut ausgeführt; keine neue Schreibfreigabe.

Quellen:
[WALL.C, Aufbau und Entfernen](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L439-L564),
[Öffnen](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L619-L635),
[Schließen](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L747-L758),
[Validierung](../file-formats/D1_REGISTERED_VALIDATION.md),
[Werkzeuge](../../modern/tools/README.md),
[PR #126](https://github.com/ixylon88/DescentMaster-Revival/pull/126).

## Spezialeffekte: eine Animation für viele Flächen ([PR #127](https://github.com/ixylon88/DescentMaster-Revival/pull/127))

Ein Lüfter muss nicht als geometrisch rotierendes Objekt gebaut werden.
Mehrere Bilder derselben Textur erzeugen die Bewegung. Die Engine kann
die Zuordnung einer Textur-ID zu einem Bitmap zentral ändern. Alle
Flächen, die diese Textur-ID verwenden, zeigen dann das neue Bild.
Dasselbe Prinzip gilt für animierte Objekttexturen.

![Schematischer Lüfter und zentrale Bitmap-Zuordnung](figures/d1-eclip-shared-texture.svg)

Ein Eclip ist eine 130 Byte große Ressourcenstruktur mit eingebettetem
82-Byte-Vclip, aktuellem Bildindex, Zeitgeber, Zielindizes und
Verweisen für kritische beziehungsweise zerstörte Zustände. Im
ursprünglichen [EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C)
wird der Zeitgeber zunächst durch die vergangene Frame-Zeit verringert,
danach solange negativ um die Bilddauer erhöht. Kurzer Originalauszug
(Parallax Software, Copyright 1993–1998): `ec->time_left -= FrameTime;`

Für einen laufenden zyklischen Clip mit gültigem Startindex und ohne
Einmal- oder Stopp-Übergang seien $s$ der vorherige Restzeitgeber,
$D$ die Frame-Zeit, $d>0$ die Dauer eines Bildes und $n>0$ die
Anzahl Bilder. Alle Zeiten sind rohe 16.16-Festkommawerte.
Die Anzahl nachzuholender Bildwechsel lautet mathematisch:

$$
q=\max\left(0,\left\lceil\frac{D-s}{d}\right\rceil\right),
\qquad s'=s-D+qd,\qquad k'=(k+q)\bmod n.
$$

Beispiel (schematische Rohwerte): $s=3,D=14,d=5,n=4,k=2$.
Dann $q=3$, $s'=4$, $k'=1$. Der Zeitgeber bleibt bei genau null
stehen, da die Schleife strikt negative Werte prüft. Die Formeln
beschreiben das mathematische Modell, keine Zusicherung über
Überlaufsicherheit oder praktische Laufzeit des Originalcodes.

![Textur, Effektclip, Bitmap, kritischer und zerstörter Zustand](figures/d1-eclip-resource-paths.svg)

Die zweite Textur einer Segmentseite enthält 14 Bits Textur-ID
und zwei Orientierungsbits. [COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C)
verwendet die Textur-ID, um den zugehörigen Eclip zu bestimmen.
Bei einem zerstörbaren Effekt kann ein separater Explosions-Vclip
und ein Einmal-Eclip gestartet werden. Nach Ablauf ersetzt letzterer
die zweite Textur der betroffenen Seite durch die zerstörte Textur,
unter Erhaltung der ursprünglichen Orientierung:

$$
u'=b\mathbin{\mathrm{OR}}(u\mathbin{\mathrm{AND}}\mathtt{0xc000}).
$$

Dabei ist $u$ die alte kodierte Textur und $b$ die Zieltextur-ID,
nicht die Bitmap-ID. Kritische Alternativclips hingegen werden nach
Zerstörung des Reaktors zur Bildauswahl benutzt. Nicht jeder
Rohverweis ist in jedem Zustand aktiv. Die Initialisierung erfolgt
aus den Ressourcen; die Eclip-Tabelle wird nicht als eigener
DGSS-v7-Block wiederhergestellt (siehe
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
und [GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C)).
Gespeicherte Textur-IDs und der Reaktorstatus können die späteren
Verbraucher dennoch beeinflussen.

**Binärbefund:** In 24 PIG-Vorkommen finden sich fünf identische
Exemplare der bekannten Referenz-PIG. Eine Auswertung ergibt 55
deklarierte Effekte, davon 37 mit Wandtexturziel, neun mit
Objekttexturziel und neun ohne Ziel. 293 Bildreferenzen in den
46 Zielclips, 37 Textur-zu-Eclip-Verweise und 18 kritische
Rohverweise. Keine Auffälligkeit unter den bisherigen
Inventarprüfungen. Keine der drei Flag-Bits ist im Anfangsbestand
gesetzt. 12 synthetische Prüfungen des Inventarwerkzeugs bestanden;
das private Archiv blieb unverändert. Keine Originalspielausführung,
keine neue C89-Regel oder Schreibfreigabe. Kritische und
Zerstörungs-Verbraucher sowie Zeitüberläufe sind noch getrennt
zu untersuchen. Die [Formatreferenz](../file-formats/D1_PIG_METADATA.md)
enthält die Bytepositionen, die [Werkzeuganleitung](../../modern/tools/README.md)
den reproduzierbaren Aufruf.

## Spezialeffekte: sichere direkte Bildreferenzen ([PR #128](https://github.com/ixylon88/DescentMaster-Revival/pull/128))

Für eine Wand- oder Objekttextur muss ein deklarierter Eclip zunächst
ein sinnvolles Ziel und eine gültige Bildfolge besitzen. Die Engine
verwendet dabei nicht die Zahl aller belegten Einträge, sondern die
physisch vorhandenen Arrays. Die Ziele können einzeln den Sentinel
-1 haben; wenn beide -1 sind, überspringt die gewöhnliche direkte
Animation den Datensatz. Auch ein zunächst gestoppter Clip mit Ziel
muss geprüft werden, da reset_special_effects ihn wieder freigibt
und seinen Bildindex verwendet. Ein kritischer Clip kann ebenfalls
beim Reset direkt gelesen werden.

![Ein Durchlauf durch die Eclips mit nachgelagerter Bitmap-Grenze](figures/d1-eclip-streaming-validation.svg)

Seien $w$ und $o$ die Wand- und Objekttexturziele, $n$ die Anzahl
Bilder, $d$ die rohe 16.16-Bilddauer und $k$ der Anfangsbildindex.
Für direkt adressierte Clips gilt als konservative Voraussetzung:

$$
w\in\{-1,0,\ldots,799\},\quad
o\in\{-1,0,\ldots,209\},\quad
1\le n\le30,\quad 1\le d\le 2^{31}-1,\quad 0\le k<n.
$$

Für die registrierte Bitmapanzahl $N$ muss jeder verwendete
Bitmapindex $b_j$ im Bereich $0,\ldots,N$ liegen. Warum inklusive
$N$? [PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C)
registriert vor den im PIG-Verzeichnis enthaltenen Bitmaps noch
einen internen Ersatzbitmap-Eintrag an Position null.

Die PIG-Bitmapanzahl wird im Reader erst später gelesen. Anstatt
alle Bildindizes aufzubewahren oder die Eclips erneut zu lesen,
genügt der maximale Index $B$:

$$
B=\max(\{0\}\cup\{b_j:\text{direkt adressierte Eclips},\,0\le j<n\}),
\qquad B\le N.
$$

Da die Bitmapindizes vorzeichenlos sind, ist diese Prüfung
äquivalent zur Prüfung jedes einzelnen Index gegen die obere Grenze.
Die laufende Aktualisierung benötigt nur einen Zähler und den
Maximalwert; die temporäre Datensatzgröße ist 130 Byte. Keine
zusätzliche dauerhaft gespeicherte Metadatentabelle, kein
zusätzlicher Seek und keine Heap-Allokation.

Quellen: [EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C),
[EFFECTS.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.H),
[BM.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.H),
[PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C).
Die [Formatreferenz](../file-formats/D1_PIG_METADATA.md) und
[Werkzeuganleitung](../../modern/tools/README.md) dokumentieren den
genauen Geltungsbereich und die Reproduktion.

**Ausgeführte lokale Tests:** 224 C89-Prüfungen mit ASan/UBSan ohne
Fehler, darunter 40 neue Prüfungen einschließlich Fixture-Mutationen.
33 synthetische unabhängige Varianten (15 akzeptiert, 18 abgelehnt)
und 1207 Versuche mit der Referenz-PIG (517 akzeptiert, 690 abgelehnt)
entsprachen den Erwartungen. Fünf übereinstimmende PIG-Vorkommen,
eines untersucht; Archiv unverändert. Neue vollständige CI und
Originalspieltests stehen aus. Indirekte kritische Clip-Verweise,
Zerstörungslogik und die eigentliche Zeitgeberarithmetik sind noch
nicht durch diese Regel abgedeckt. Keine neue Schreibfreigabe.

## Spezialeffekte: kritische Alternativclips ([PR #129](https://github.com/ixylon88/DescentMaster-Revival/pull/129))

Nach der Reaktorzerstörung kann eine Textur ihre Animation wechseln.
Dafür hält ein Eclip einen weiteren Eclip als Alternative bereit.
Wichtig ist die Unterscheidung zwischen der Bildauswahl zur Laufzeit
und dem Vorladen von Wandtexturen: Beide lesen denselben Verweis,
aber nicht dieselben Felder des Zielclips.

![Zwei unabhängige Verbraucher eines kritischen Alternativclips](figures/d1-eclip-critical-consumers.svg)

In [EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C)
wird nach der Reaktorzerstörung das aktuelle Bild des Alternativclips
verwendet. Sei $A$ der Ursprungsclip, $B$ sein Alternativclip,
$k_B$ dessen aktueller Bildindex und $F_B$ sein Bitmap-Array.
Die Bildauswahl ist schlicht

$$ b=F_B[k_B]. $$

Dagegen lädt [PAGING.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PAGING.C)
für eine benutzte Wandtextur gegebenenfalls die deklarierte Bildfolge
des Alternativclips vor. Sei $n_B$ die vorzeichenbehaftete Bildanzahl.
Es werden die Indizes $0\le j<n_B$ gelesen; bei $n_B\le0$ läuft
die Schleife gar nicht. Bei einem positiven Wert über 30 würde
die physische Bildtabelle verlassen. Ein Objekttexturziel hat
keinen entsprechenden Alternativ-Paging-Zugriff in dieser Funktion.

Beide Operationen benötigen nur einen Verweisschritt. Selbst wenn
$A$ auf $B$ und $B$ auf $A$ verweist, folgt aus diesen Verbrauchern
keine rekursive Schleife: Der Bildzugriff liest nicht erneut
`crit_clip`. Deshalb ist ein allgemeines Zyklenverbot nicht
begründet.

![Zyklische Eclip-Verweise A und B ohne rekursiven Zugriff](figures/d1-eclip-critical-cycle.svg)

Bei gegenseitigen Verweisen gilt für die kritische Bildauswahl
(sofern beide Ursprungsclips die Laufzeitbedingungen erfüllen):

$
b_A=F_B[k_B],\qquad b_B=F_A[k_A].
$

Keiner der beiden Zugriffe verfolgt den nächsten `crit_clip`-Verweis.
Der Zyklus ist daher für diese Verbraucher allein kein Fehler.

Ein Clip ohne eigenes Ziel kann trotzdem indirekt
gelesen werden; für ihn erzwingen wir keine nicht konsumierte
Bilddauer. Bei einem direkten Ziel bleiben die Prüfungen aus
#128 vollständig erhalten.

Wir prüfen konservativ alle deklarierten Wandziele als mögliche
Paging-Quellen, ohne bereits zu behaupten, dass die jeweilige
Wandtextur im aktuellen Level sichtbar ist. Der Zielindex muss
einen deklarierten Eclip bezeichnen. Für vorwärts und rückwärts
gerichtete Verweise genügen pro Slot eine Bedarfsmaske und zwei
temporäre Maxima (aktuelles Bild und Paging-Bildfolge).
60 Byte plus 120 unsigned-int-Werte, auf 16-Bit-Systemen
300 Byte insgesamt, auf 32-Bit-Systemen 540 Byte; kein Wachstum
der dauerhaft gespeicherten Metadaten und kein zusätzlicher Seek.

**Befund:** Die 18 rohen kritischen Verweise aus #127 führen bei
den hier betrachteten Verbrauchern zu neun potentiell gelesenen
Verweisen auf sieben verschiedene Zielclips; alle sieben haben
ein eigenes Texturziel. Die beiden Zugriffsmengen enthalten
dieselben neun Verweise. Das ist eine Ressourceninventur, keine
Messung tatsächlich ausgeführter Spielzustände.

**Tests:** 273 lokale C89-Prüfungen mit ASan/UBSan ohne Fehler.
Der vollständige unabhängige Python-Vergleich mit dem uninstrumentierten
strikten C89-Build ergab 31 synthetische Fälle (19 akzeptiert, 12
abgelehnt) und 1668 Referenzvarianten (894 akzeptiert, 774 abgelehnt).
Alle erwartungsgemäß; privates Archiv unverändert. Der instrumentierte
Matrixlauf erreichte zuvor das Zeitlimit. Keine neue Schreibfreigabe,
kein Originalspieltest. Zerstörungsreferenzen, übrige Verbraucher
und Zeitgeberarithmetik bleiben offen. Siehe
[Formatreferenz](../file-formats/D1_PIG_METADATA.md) und
[Werkzeuganleitung](../../modern/tools/README.md).

## Spezialeffekte: zerstörbare Monitore ([PR #130](https://github.com/ixylon88/DescentMaster-Revival/pull/130))

Ein Monitor kann zunächst eine zyklisch animierte Textur zeigen,
dann für kurze Zeit eine eigene Zerstörungsanimation abspielen
und schließlich als dauerhaft zerstörte Textur zurückbleiben.
Anders als bei der gemeinsamen Bitmap-Zuordnung eines normalen
Eclips wird dabei die Textur-ID einer konkreten Segmentseite
geändert. Zusätzlich entsteht beim Treffer ein separates
Explosionsobjekt.

![Schematische Monitorzerstörung in drei Zuständen](figures/d1-eclip-destruction-overview.svg)

Die drei Ressourcentypen sind zu unterscheiden:

| Feld (Eclip-Offset) | Bedeutung |
|---|---|
| dest_bm_num (+102) | Index in Textures, nicht direkt in GameBitmaps |
| dest_vclip (+106) | Vclip des Explosionsobjekts |
| dest_eclip (+110) | Optionaler Eclip der einmaligen Wandanimation |

[COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C)
beginnt mit der zweiten Textur der getroffenen Fläche. Für den
16-Bit-Wert $u$ sind die unteren 14 Bits die Textur-ID $t$ und
die oberen beiden Bits die Orientierung $r$:

$$
t=u\mathbin{\mathrm{AND}}\mathtt{0x3fff},\qquad
r=u\mathbin{\mathrm{AND}}\mathtt{0xc000}.
$$

Über TmapInfo gelangt die Engine zum zugehörigen Eclip. Ist
dieser zerstörbar, nicht als Einmal-Effekt markiert und trifft
der Schuss tatsächlich einen nichttransparenten Bildpunkt
(Palettenindex ungleich 255), wird die Explosion ausgelöst.
[FIREBALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C)
initialisiert die Lebenszeit des neuen Explosionsobjekts aus
Vclip.play_time. Das ist ein anderer Verbraucher als die
Animation der Wandtextur.

![Ressourcenverweise und alternative Übergänge bei der Monitorzerstörung](figures/d1-eclip-destruction-consumers.svg)

Der Einmal-Eclip ist nur verwendbar, wenn er vorhanden und gerade
keiner Segmentseite zugeordnet ist (segnum = -1). Für einen freien
Zielclip setzt COLLIDE.C die Restzeit auf die Bilddauer, den
Bildindex auf null, trägt Segment und Seite ein und setzt
EF_ONE_SHOT. Die zerstörte Textur wird dem Zielclip übergeben.
Ist kein Ziel vorhanden oder ist es bereits belegt, wird direkt
die endgültige Textur zugewiesen.

Seien $a$ die temporäre Textur-ID des Einmal-Eclips, $b$ die
endgültige zerstörte Textur-ID. Unter der Voraussetzung gültiger
Textur-IDs gilt:

$$
u_{\mathrm{temp}}=a\mathbin{\mathrm{OR}}r,\qquad
u_{\mathrm{final}}=b\mathbin{\mathrm{OR}}r.
$$

[EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C)
setzt bei Abschluss des Einmal-Eclips die endgültige Textur und
gibt den Eclip wieder frei. Zwei gleichzeitige Treffer müssen
also nicht zwei Instanzen derselben Animation erzeugen; ein
belegter Zielclip führt zum direkten Übergang. Die Skizze ist
ein schematisches Modell, keine gemessene Spielsequenz.

[PAGING.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PAGING.C)
benutzt unabhängig davon jeden nichtnegativen Zerstörungsverweis
eines passenden Wand-Eclips zum Vorladen. Ein nichtnegativer
dest_vclip kann also auch dann gelesen werden, wenn der Eclip
gar nicht zerstörbar ist. Umgekehrt wird bei der tatsächlichen
Zerstörung der Explosions-Vclip ohne Sentinel-Prüfung benutzt.
Wir müssen daher die beiden Verbraucher getrennt behandeln.

**Binärbefund:** 37 potenzielle Wand-Paging-Quellen besitzen
37 Vclip-, neun Textur- und neun Eclip-Verweise. Über die
deklarierten, von null verschiedenen Textur-IDs lassen sich neun
potenzielle Zerstörungsquellen ermitteln. Alle neun besitzen einen
Einmal-Eclip-Verweis. Die Auswertung beweist keine Sichtbarkeit im
aktuellen Level und keine tatsächlichen Treffer. Unter den
untersuchten Kandidatenprüfungen keine Auffälligkeiten.

**Ausgeführte Tests:** 14 synthetische Fälle des unabhängigen
Python-Inventars bestanden, fünf identische PIG-Vorkommen im
privaten Archiv (eine PIG ausgewertet), Archiv unverändert.
Siehe [Formatreferenz](../file-formats/D1_PIG_METADATA.md) und
[Werkzeuganleitung](../../modern/tools/README.md).
Noch keine C89-Implementierung für diese Zerstörungsreferenzen.
Sound, Bildabmessungen, UV-/Transparenz-Zugriff, Zeitgeber und
vollständige Level-Erreichbarkeit bleiben getrennte Fragen.
Keine Originalspielausführung und keine neue Schreibfreigabe.

## Spezialeffekte: die Zerstörungsbilder vorladen ([PR #131](https://github.com/ixylon88/DescentMaster-Revival/pull/131))

Die beim Treffer sichtbare Monitorzerstörung benötigt verschiedene
Bilder. Damit diese beim Spielen möglichst rechtzeitig bereitstehen,
kennt die Engine bereits beim Vorladen drei getrennte Verweise.
[PAGING.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PAGING.C)
prüft jeden der drei Verweise eines passenden Wand-Eclips einzeln
auf Nichtnegativität. Die Animation oder Zerstörung muss dafür
noch nicht stattgefunden haben.

![Drei Zerstörungsreferenzen und gemeinsamer Bitmap-Grenzwert](figures/d1-destruction-paging-validation.svg)

Bei der zerstörten Textur gelangen wir über den Texturindex
$t$ zur tatsächlichen Bitmap. Bei der Explosion (Vclip $v$)
oder der Einmal-Animation (Eclip $e$) wird eine Bildfolge gelesen.
Seien $T$ die Texturtabelle, $V_v$ die Bitmapfolge des Vclips,
$F_e$ die Bitmapfolge des Eclips und $N$ die Zahl der im
PIG-Verzeichnis enthaltenen Bitmaps. Für die potenziell benutzten,
nichtnegativen Verweise genügt wiederum ein gemeinsames Maximum:

$$
B=\max\bigl(\{0\}\cup
\{T[t]\}\cup
\{V_v[j]:0\le j<n_v\}\cup
\{F_e[j]:0\le j<n_e\}\bigr),\qquad B\le N.
$$

Die Mengen eines negativen Verweises entfallen vollständig.
Das ist wichtig: Die Laufzeitlogik behandelt manche negativen
Werte anders, aber das Vorladen benutzt sie nicht. Bei einer
leeren Bildfolge wird ebenfalls kein Bitmap-Index gelesen.
Die bereits vorhandenen Strukturregeln für die Vclip-Tabelle
bleiben unverändert. Ein Eclip ohne direkte Animation darf
als Paging-Ziel eine leere Bildfolge haben. Die Textur-ID null
ist für das Vorladen nicht neu verboten; der Trefferpfad ist
eine andere Frage.

Wir lesen die separate Textur-Bitmap-Tabelle mit 1600 Byte
und bilden 70 Vclip-Maxima aus den ohnehin durchlaufenen
Datensätzen. Diese temporären Summaries werden nur während der
Effekt-Ressourcenphase gebraucht. Zusätzliche temporäre
Tabellen: 1740 Byte bei 16-Bit- bzw. 1880 Byte bei 32-Bit-unsigned-int,
zuzüglich 70 Byte im Vclip-Lesehelfer während seiner Ausführung.
Keine zusätzliche Seek-Operation, keine dynamische Allokation
und kein Wachstum der dauerhaft gespeicherten Metadaten.
Der tatsächliche maximale Stackbedarf auf DOS/Win16 ist noch
nicht gemessen.

**Tests:** Der strikte C89-Reader mit UBSan bestand 39 synthetische
Varianten (27 akzeptiert, 12 abgelehnt) und 1092 private
Referenzvarianten (722 akzeptiert, 370 abgelehnt) im Vergleich
mit einem unabhängigen Python-Modell. Auch die Ausgabe bei
Fehlern wurde geprüft. Beide Matrixläufe vor und nach der
Leseoptimierung waren erfolgreich. Fünf übereinstimmende
PIG-Vorkommen, Archiv unverändert. Neue feste C89-Regressionsfälle
warten noch auf CI; kein Originalspieltest oder neuer Schreibpfad.
Die [Formatreferenz](../file-formats/D1_PIG_METADATA.md) und
[Werkzeuganleitung](../../modern/tools/README.md) enthalten die
genauen Grenzen und reproduzierbaren Aufrufe. Die tatsächliche
Trefferlogik in COLLIDE.C, insbesondere das Erzeugen der Explosion
und die Übernahme eines freien Einmal-Eclips, folgt getrennt.

## Spezialeffekte: Ressourcen beim Monitor-Treffer ([PR #132](https://github.com/ixylon88/DescentMaster-Revival/pull/132))

Beim Treffer ist nicht entscheidend, ob ein Eclip eine eigene
Texturanimation besitzt. Entscheidend ist vielmehr, ob eine
Sekundärtextur über TmapInfo auf ihn verweist. Die Engine liest
diesen Verweis in [COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C).
Auch ein Eclip ohne eigenes Animationsziel kann so einen
Zerstörungsprozess auslösen.

![Potenzielle Monitor-Trefferquellen und benötigte Ressourcen](figures/d1-monitor-hit-validation.svg)

Für die deklarierte Texturmenge $T$ und die Zuordnung $g(t)$
(TmapInfo.eclip_num) bilden wir die Menge möglicher Quellen:

$$
S=\{g(t):t\in T,\ g(t)\ne-1\}.
$$

Dabei muss jeder Verweis in $S$ einen deklarierten Eclip bezeichnen.
Auch Textur-ID null wird konservativ berücksichtigt: Der kodierte
Sekundärtexturwert kann durch die oberen Orientierungsbits
ungleich null sein. Die tatsächliche Verwendung in einem Level
ist damit noch nicht bewiesen.

Für einen Eclip aus $S$ mit dest_bm_num ungleich -1 muss die
endgültige zerstörte Textur gültig und ungleich null sein. Ebenso
müssen die Ursprungs- und Zielzuordnungen im Bitmap-Verzeichnis
liegen. Die Explosion benötigt einen definierten Vclip mit
positiver Gesamtdauer und gültigen Bildreferenzen. Beim Erzeugen
des Explosionsobjekts wird diese Gesamtdauer zur Lebenszeit
(siehe [FIREBALL.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C)).

Der Einmal-Eclip bleibt optional. Für einen vorhandenen Zielclip
muss dessen Wandtexturziel deklariert und ungleich null sein;
die vorherigen direkten Animationsprüfungen sichern seine
Bildfolge und Bilddauer ab. Anders als beim Vorladen ist -1
der einzige Sentinel für einen fehlenden Einmal-Eclip. Eine
anfängliche EF_ONE_SHOT-Markierung ist keine dauerhafte Ausnahme,
weil die Engine sie beim Reset löscht.

Der Reader ermittelt für jeden Eclip die Menge seiner verweisenden
Texturen durch ein Flag und den maximalen Bitmap-Index dieser
Quellen. Er prüft später nur die für den Trefferpfad benötigten
Maxima; die bestehende Bedarfsmaske markiert auch Einmal-Ziele.
Zusätzlich temporär 240 Byte auf 16-Bit- bzw. 360 Byte auf
32-Bit-unsigned-int-Systemen, zuzüglich 26 Byte im TmapInfo-Leser
während dessen Laufzeit. Keine zusätzlichen Seek-Operationen
oder dauerhaft gespeicherten Metadaten.

**Ausgeführte Tests:** Lokaler strikter C89-Reader mit UBSan
gegen #131 plus unabhängiges Python-Modell: 60 synthetische Fälle
(26 akzeptiert, 34 abgelehnt) und 3874 Referenzvarianten (1897
akzeptiert, 1977 abgelehnt). Alle erwartungsgemäß, fünf identische
PIG-Vorkommen, privates Archiv unverändert. Nach Korrektur der
gemeinsamen synthetischen Fixture (fehlende Verweise = -1)
erneut 60/60. Neue feste C89- und korrigierte Integrationsfixtures
warten auf CI. Die [Formatreferenz](../file-formats/D1_PIG_METADATA.md)
und [Werkzeuganleitung](../../modern/tools/README.md) enthalten
Geltungsbereich und Aufrufe. Keine vollständige Simulation der
Treffer, keine neuen Sound-, UV-, Zeitgeber- oder Eigentumsregeln,
kein Originalspieltest und keine neue Schreibfreigabe.

## Spezialeffekte: Besitz und Zeitsteuerung der Einmal-Eclips ([PR #133](https://github.com/ixylon88/DescentMaster-Revival/pull/133))

Ein Einmal-Eclip ist keine zusätzliche Instanz pro getroffener Wand.
Die Engine benutzt einen bereits vorhandenen Ressourcendatensatz,
ordnet ihn vorübergehend einer Segmentseite zu und gibt ihn beim
ersten vollständigen Bildumlauf wieder frei. Ein weiterer Treffer
mit demselben bereits belegten Ziel führt direkt zur zerstörten
Textur auf der weiteren betroffenen Seite.

![Einmal-Eclip: Belegung, Abschluss und direkter Ersatz bei belegtem Ziel](figures/d1-eclip-ownership.svg)

Die Zeitsteuerung ist vom Besitz zu unterscheiden.
In [GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C)
ruft init_game die Initialisierung der Spezialeffekte auf.
[EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C)
setzt dabei die Restzeit auf die Bilddauer.
[COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C)
initialisiert zusätzlich den Bildindex auf null, wenn ein
Einmal-Eclip neu belegt wird. Der Level-Reset in EFFECTS.C
löscht dagegen Besitz- und Stopp-Markierungen, nicht jedoch
den Zeitgeber und Bildindex. Das ist ein wichtiger Unterschied
zwischen den anfänglichen Rohdaten und dem Laufzeitzustand.

Seien $s$ die Restzeit, $d$ die positive Bilddauer, $D$ die
vergangene Frame-Zeit, $n$ die Bildanzahl und $k$ der Bildindex.
Ein normal initialisierter, laufender Clip besitzt die Invariante

$$0\le s\le d,\qquad 0\le k<n\le30.$$

Für gewöhnliche Frame-Zeiten $0\le D\le13107$ und
$1\le d\le 2^{31}-1$ bleibt die Subtraktion
$s-D$ im vorzeichenbehafteten 32-Bit-Bereich. Die Schleife
addiert $d$ ausschließlich zu einem negativen Wert.
Auch diese Addition kann unter der Invariante nicht
überlaufen. Die Bildanzahl begrenzt die Indexerhöhung vor
jedem Umlauf. Nach dem Update gilt die Invariante erneut.

Wie zuvor ist die Anzahl der Bildwechsel

$$q=\max\left(0,\left\lceil\frac{D-s}{d}\right\rceil\right).$$

Der erste Umlauf eines aktuell belegten Clips erfolgt genau
dann, wenn $q\ge n-k$. Der Besitz wird dabei gelöscht.
Weitere Umläufe im selben Schleifendurchlauf dürfen den
Einmal-Abschluss daher nicht wiederholen.

Bei einer neuen Belegung gilt $s=d$ und $k=0$. Sei $E$
die kumulierte verarbeitete Zeit eines ununterbrochen laufenden
Clips seit der Belegung. Die Engine beendet die Animation beim
ersten verarbeiteten Zeitpunkt mit

$$E>nd.$$

Das strikte Größerzeichen ist wesentlich: Die Schleifenbedingung
in EFFECTS.C lautet (kurzer zugeschriebener Originalauszug,
Parallax Software, Copyright 1993–1998) "while (ec->time_left < 0)".
Bei $E=nd$ ist die Restzeit null und das letzte Bild noch
ausgewählt. Die Multiplikation $nd$ dient hier der mathematischen
Erklärung; sie muss in der Engine nicht als 32-Bit-Produkt
berechnet werden.

![Strikter Abschlusszeitpunkt am Beispiel von vier Bildern](figures/d1-eclip-clock-boundary.svg)

**Befund aus der Referenz-PIG:** 46 direkt animierte Eclips,
Bilddauer 72 bis 16384 rohe Einheiten. Alle 46 anfänglichen
Restzeitwerte unterscheiden sich von der Bilddauer, keiner ist
negativ. Die sieben unterschiedlichen Einmal-Zielclips besitzen
Produkte $nd$ von 32766 bis 32768, also etwa eine halbe Sekunde.
Für einen direkten Referenzclip sind bei einem maximalen
normalen Frame höchstens 183 Bildwechsel nötig (analytische
Schranke, keine gemessene Laufzeit). Allgemein ist
$q\le\lceil13107/d\rceil\le13107$. Eine beliebige
Laufzeit-Obergrenze als zusätzliche Ablehnungsregel ist daraus
nicht abzuleiten.

**Für den Spielstandeditor:** [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
speichert die Sekundärtextur der Segmentseite, aber nicht die
Eclip-Besitztabelle. Beim Wiederherstellen wird das Level
zuerst gestartet und danach die gespeicherte Textur gelesen.
Damit ist denkbar, dass eine während eines Einmal-Eclips
gespeicherte temporäre Textur ihren damaligen Besitzer beim
Wiederherstellen nicht mehr hat. Ob und wie das im Spiel
sichtbar wird, bleibt zu untersuchen. Das ist keine
nachgewiesene Fehlfunktion und keine Ablehnungsregel.

**Tests:** 22.376 lokale Python-Vergleiche des geschlossenen
Modells mit einer direkten Schleifeniteration sowie vier
zusätzliche explizite Abschlussfälle bestanden. Fünf passende
PIG-Vorkommen, eines ausgewertet, Archiv unverändert.
Beide SVGs lokal gerendert und kontrolliert. Die
[Formatreferenz](../file-formats/D1_PIG_METADATA.md) und
[Werkzeuganleitung](../../modern/tools/README.md) dokumentieren
Voraussetzungen und Reproduktion. Das Modell liefert für den
untersuchten normalen initialisierten Zeitgeber keinen Grund
für eine neue Ablehnung der rohen PIG-Restzeit. Keine
C89-Änderung, Originalspielausführung oder neue Schreibfreigabe.

## Spezialeffekte: Einmal-Texturen im Spielstand ([PR #134](https://github.com/ixylon88/DescentMaster-Revival/pull/134))

Wir hatten im vorherigen Schritt die Frage aufgeworfen, ob eine
Monitor-Zerstörungsanimation beim Speichern ihre Zuordnung verlieren
kann. Nun vergleichen wir den Original-Level mit dem tatsächlichen
Spielstand, statt allein aus der Textur-ID auf eine laufende
Animation zu schließen.

In [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C)
wird die Sekundärtextur jeder Segmentseite gespeichert und beim
Laden wieder gelesen. Der Level-Start erfolgt davor.
[GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C)
ruft beim Start reset_special_effects auf; diese Funktion löscht
in [EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C)
die Belegung. Der Spielstand enthält keinen eigenen Eclip-
Besitzblock, der diese Zuordnung wiederherstellen könnte.

![Hypothetischer Wiederherstellungsablauf und tatsächlicher Referenzbefund](figures/d1-oneshot-restore.svg)

Das bedeutet nicht, dass jede Textur mit der Rolle eines
Einmal-Eclip-Ziels auf eine unterbrochene Animation schließen lässt.
Sei $P$ die Menge der aus der passenden PIG abgeleiteten Tripel
$(a,t,b)$ aus Ursprungstextur, temporärer Textur und Endtextur.
Für jede betrachtete Segmentseite vergleichen wir

$$
x=u_{\mathrm{RDL}}\mathbin{\mathrm{AND}}\mathtt{0x3fff},
\qquad y=u_{\mathrm{DGSS}}\mathbin{\mathrm{AND}}\mathtt{0x3fff}.
$$

Ein neuer Kandidat für die temporäre Phase erfüllt
$x=a$, $y=t$ und $x\ne y$ für mindestens ein Tripel in $P$.
Ein Kandidat für die Endphase erfüllt $x=a$, $y=b$.
Dies sind beobachtete Texturzuordnungen, keine Rekonstruktion
der tatsächlichen Trefferhistorie. Wenn hingegen $x=y=t$,
war die betreffende Textur bereits im ursprünglichen Level
vorhanden. Zusätzlich vergleichen wir in diesem Fall den
vollständigen kodierten Wert inklusive der Orientierung.

Wir verwenden die unabhängig aufgelöste Level-Geometrie und
den exakten DGSS-v7-Layoutabgleich. Innere Flächen ohne eine
Wand im ursprünglichen oder gespeicherten Zustand werden
nicht als Kandidatenflächen ausgewertet. Die PIG muss den
bekannten Referenzfingerabdruck besitzen.

| Beobachtung | Anzahl |
|---|---:|
| Originalspielstände | 22 |
| Unterschiedliche zugeordnete RDLs | 11 |
| Alle gespeicherten Segmentseiten-Datensätze | 50.244 |
| Betrachtete Kandidatenflächen | 29.952 |
| Temporäre Texturrollen in der PIG | 7 |
| Ursprung/Endtextur-Paare | 9 |
| Temporäre Texturrolle im RDL | 6 |
| Temporäre Texturrolle im Save | 6 |
| Davon vollständig unveränderte kodierte Textur | 6 |
| Ursprung zu neuer temporärer Textur | 0 |
| Sonstige neue temporäre Textur | 0 |
| Ursprung zu Endtextur (Kandidaten) | 4 |

![Vergleich der beobachteten Texturübergänge zwischen Original-Level und Spielstand: 6 unveränderte temporäre Texturen, 0 neue temporäre Texturen, 4 Endtextur-Kandidaten](figures/d1-oneshot-texture-comparison.svg)

Die Zählungen sind Beobachtungen über Spielstände und können
dieselbe Level-Fläche mehrfach enthalten. Besonders die sechs
unveränderten Beobachtungen sind wichtig: Die Original-Level
verwenden solche Texturen bereits unabhängig von einem
gespeicherten Monitor-Treffer. Eine pauschale Ablehnung würde
damit zulässige Originaldaten betreffen.

**Ausgeführte Tests:** Neun synthetische Prüfungen des Vergleichs
und der Layoutgrenzen bestanden. Beide privaten Archive blieben
unverändert. Die benötigten Skripte wurden aus dem verifizierten
#133-CI-Skriptpaket übernommen, das neue Werkzeug und die
Abbildung anhand ihrer Git-Blobs abgeglichen. Das SVG wurde
lokal gerendert und visuell geprüft. Siehe
[Formatreferenz](../file-formats/D1_REGISTERED_VALIDATION.md) und
[Werkzeuganleitung](../../modern/tools/README.md).

Ein tatsächlich während einer Monitorzerstörung erzeugter
Spielstand fehlt weiterhin in diesem Korpus. Ob nach dem
Wiederherstellen eine Animation ohne Abschluss weiterläuft,
stehen bleibt oder durch andere Vorgänge beendet wird, muss
im Originalspiel untersucht werden. Keine neue C89-Regel,
keine automatische Reparatur und keine neue Schreibfreigabe.

## Spezialeffekte: Die Geräusche einer Wand ([PR #135](https://github.com/ixylon88/DescentMaster-Revival/pull/135))

Bildanimation und Geräusch einer Wand sind verschiedene Ressourcen.
Beim Levelstart untersucht [GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C)
alle Segmentseiten mit von null verschiedener kodierter Sekundärtextur.
Über TmapInfo wird der Eclip bestimmt. Ist dessen sound_num
(32 Bit, Offset +118) nicht -1, fordert die Engine ein dauerhaftes
Positionsgeräusch am Mittelpunkt der Seite mit halber maximaler
Lautstärke an. Eine Render- oder Wandprüfung findet hierbei nicht statt.

Bei einem erfolgreichen Treffer liest
[COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C)
dagegen den sound_num (16 Bit, Offset +16) des separaten
Explosions-Vclips. Das kurze Geräusch wird am Trefferpunkt ohne
Dauerschleife und mit voller angeforderter Lautstärke angefordert.
Falls der Quell-Eclip ein Geräusch besitzt, wird das Ende dieses
Geräuschs für die Segmentseite angefordert. Die mögliche
Einmal-Animation der Wand verwendet eine andere Ressource.

![Wandgeräusch beim Levelstart und separater Explosionssound beim Treffer](figures/d1-eclip-sound-consumers.svg)

Zwischen logischer Sound-ID und physischer Sounddatei liegen zwei
Tabellen mit je 250 Byte: Sounds und AltSounds.
[BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C) lädt sie nacheinander.

**Quellengrenze:** Laut [README.TXT](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/README.TXT)
fehlt in der 1998 veröffentlichten Quelle fremder Low-Level-Soundcode.
Die historische Übersetzungslogik und Positionsfunktionen in
[DIGI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/DIGI.C) sind auskommentiert beziehungsweise
durch Stubs ersetzt. Das folgende Modell ist daher keine
Bestätigung des Retail-Treibers.

Seien $S$ und $A$ die beiden Tabellen und $s$ eine logische
Sound-ID mit $0\le s<250$. Das historische Modell verwendet

$$
p_{\mathrm{normal}}(s)=S[s],\qquad
p_{\mathrm{low}}(s)=
\begin{cases}
\varnothing & A[s]=255,\\
S[A[s]] & 0\le A[s]<250.
\end{cases}
$$

Die Werte 250 bis 254 sind keine gültigen Alternativindizes.
Für eine registrierte Sounddatei gilt mit der Zahl $N$ der
Sounddateien $0\le p<N$. Sounddatei null ist der erste
Verzeichniseintrag (anders als bei den Bitmaps). Der explizite
Auslassungswert 255 in A darf nicht pauschal mit einem fehlenden
physischen Soundverweis in S gleichgesetzt werden.

![Zweistufige Sound-ID-Zuordnung und Vergleich der gelesenen Nutzdaten](figures/d1-eclip-sound-mapping.svg)

[PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C) scannt im Low-Memory-Modus alle
Alternativplätze, sodass unterschiedliche logische IDs denselben
physischen Sound verwenden können. Für $R=\{0,\ldots,N-1\}$
gilt die Menge ausgewählter Ressourcen:

$$
L=\{S[A[s]]\mid0\le s<250,\ A[s]<250\}\cap R.
$$

Sind $l_i$ die Nutzdatenlängen, so beträgt der Umfang der
ausgewählten Daten normalerweise $\sum_{i\in R}l_i$, im
Low-Memory-Modus $\sum_{i\in L}l_i$.

| Aggregierter Referenzbefund | Normal | Low-Memory |
|---|---:|---:|
| Ausgewählte Sounddateien | 98 | 35 |
| Ausgewählte Nutzdaten (Byte) | 1.291.749 | 414.467 |
| Wandgeräusch des einen verknüpften Eclips | zugeordnet | ausgelassen |
| Explosionsgeräusch des gemeinsamen Vclips | zugeordnet | zugeordnet |

Das entspricht 67,9 % weniger gelesenen Sound-Nutzdaten. Die
veröffentlichte Quelle reserviert den Puffer trotzdem anhand
der Gesamtlänge aller Dateien (plus 16 Byte). Keine Messung
der entsprechenden Arbeitsspeicherersparnis.

Für den Editor ist außerdem die Begrenzung des Soundverzeichnisses
wichtig. Mit Verzeichnisoffset $D$, Bitmapanzahl $B$, Soundanzahl
$N$ und Dateigröße $F$ ist die Basis der Nutzdaten
$P=D+8+17B+20N$. Für relativen Offset $o_i$ und Länge $l_i$
prüfen wir ohne die möglicherweise überlaufende Addition:

$$
0\le o_i\le F-P,\qquad 0\le l_i\le F-P-o_i.
$$

Alle 98 Sound-Header der Referenz erfüllen diese Grenzen.
Von 37 über deklarierte Texturen erreichbaren Eclips hat einer
ein Wandgeräusch; neun mögliche Zerstörungsquellen verwenden
denselben Explosions-Vclip. Keiner dieser neun Eclips besitzt
ein eigenes zu stoppendes Geräusch. Die Rolle allein beweist
keine konkrete Benutzung im Spiel. Beim Restore erfolgt die
Sound-Initialisierung beim Levelstart vor dem Lesen der
gespeicherten Seitentexturen; ein nach dem Restore fälschlich
fortgesetztes Geräusch ist nicht im Spiel nachgewiesen.

**Ausgeführte Prüfungen:** elf Übersetzungsfälle, elf gezielte
Mutationen und sechs Inventar-/Grenzprüfungen bestanden.
Referenzdatei unverändert, beide SVGs lokal gerendert und
visuell geprüft. Siehe [Formatreferenz](../file-formats/D1_PIG_METADATA.md)
und [Werkzeuganleitung](../../modern/tools/README.md).
Keine Änderung des C89-Parsers oder Schreibpfads, kein
Originalspieltest. Als Nächstes folgen die sichere Prüfung
des Soundverzeichnisses und der Alternativindizes, danach
UV-/Bitmap-Sicherheit und restlicher Level-Kontext.

## Spezialeffekte: Sound-Verzeichnis sicher einlesen ([PR #136](https://github.com/ixylon88/DescentMaster-Revival/pull/136))

Nach der Untersuchung der Geräuschzuordnung im vorherigen PR
übertragen wir jetzt ausschließlich die belegten Grenzen des
PIG-Loaders in den gemeinsamen C89-Kern. Dazu ist es nicht nötig,
auch nur ein einziges Sound-Sample zu lesen oder wiederzugeben.

![Alternativtabelle, Sound-Nutzdatengrenzen und sichere Puffergröße](figures/d1-sound-directory-bounds.svg)

### Alternativtabelle

[PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C) untersucht für die
Low-Memory-Auswahl die vollständige AltSounds-Tabelle. Für jedes
Byte $a$ ist eine der beiden Möglichkeiten erforderlich:

$$a\in\{0,\ldots,249\}\cup\{255\}.$$

Die fünf Werte 250 bis 254 würden außerhalb der 250 Einträge
von Sounds zugreifen; 255 dagegen ist die absichtliche Auslassung.
Dieser potenzielle Verbraucher ist nicht auf Eclips beschränkt.
Wir prüfen daher alle 250 Plätze, unabhängig vom aktuellen
Spielstand. Die normale Tabelle und die noch offene
Sound-ID-Semantik werden nicht neu eingeschränkt.

### Dateigrenzen und Puffergröße

[CFILE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/CFILE/CFILE.C) benutzt vorzeichenbehaftete
32-Bit-Dateigrößen und Positionen der DOS-Version. Daher gilt
$F\le M=2^{31}-1$ auch auf einem 64-Bit-Host.

Seien $D$ der Verzeichnisoffset, $B$ die Bitmapanzahl und $N$
die Soundanzahl. Die vorhandene Verzeichnisprüfung sichert
$P=D+8+17B+20N\le F$ ab. Der Reader überspringt die Bitmap-Header
und liest nur die 20 Byte jedes Sound-Headers, nicht die
Nutzdaten. Für Offset $o_i$ und Länge $l_i$ gilt:

$$
o_i\le F-P,\qquad l_i\le F-P-o_i.
$$

Die beiden Felder werden in C89 als unsigned long aus den vier
Little-Endian-Bytes zusammengesetzt. Wegen der vorher geprüften
Dateigröße fällt auch jede negative 32-Bit-Kodierung aus dem
zulässigen Bereich. Die Subtraktion erfolgt erst nach der
vorherigen Grenzprüfung; weder $o_i+l_i$ noch $P+o_i+l_i$ müssen
berechnet werden.

Der Original-Loader summiert sämtliche Längen (auch bei
überlappenden Nutzdatenspans) und addiert 16 Byte für den Puffer.
Damit ist außerdem erforderlich:

$$
\sum_{i=0}^{N-1}l_i+16\le M.
$$

Für die laufende Summe $T$ prüft unser Reader daher zuerst
$l_i\le M-16-T$ und addiert erst dann. Die Grenze ist eine
arithmetische Voraussetzung, keine Garantie einer erfolgreichen
Speicherallokation. Null-Längen, überlappende Datenspans und
abweichende data_length-Werte (vom DOS-Leser nicht benutzt)
werden nicht pauschal abgelehnt. Die tatsächliche Nutzung
einzelner Geräuschverweise bleibt eine eigene Prüfung.

### Ausgeführte Tests

| Prüfung | Anzahl | Ergebnis |
|---|---:|---:|
| C89-Festtests mit UBSan (bisher 352) | 394 | 0 Fehler |
| Synthetische Matrix gegen alten Reader und unabhängiges Modell | 1.289 | 775 akzeptiert / 514 abgelehnt |
| Puffergrenze inklusive +16 | 2 | 1 / 1 |
| Dateigröße bei 2³¹−1 bzw. 2³¹ Byte (Sparse-Datei) | 2 | 1 / 1 |
| Referenz-PIG-Mutationsmatrix | 2.537 | 1.447 / 1.090 |

Alle erwarteten Entscheidungen stimmen überein; auch die
frühere synthetische Eclip-Basismatrix (33 Fälle) blieb grün.
Der Fingerabdruck der unveränderten Referenz-PIG wurde erneut
bestätigt. Das neue Werkzeug ist in der
[Werkzeuganleitung](../../modern/tools/README.md) reproduzierbar
beschrieben. Siehe [Formatreferenz](../file-formats/D1_PIG_METADATA.md).
Kein Wachstum dauerhaft gespeicherter Metadaten, 250 zusätzliche
temporäre Bytes für die Alternativtabelle und 20 Byte pro
Sound-Header (separate Funktionen). Keine vollständige
Originalspiel-/Treiberprüfung, kein neuer Schreibpfad.

## Spezialeffekte: Sound-Übersetzung der Registered-DOS-EXE

Die Untersuchung in #135 stützte sich auf die veröffentlichten,
teilweise auskommentierten Funktionen. Nach der Loader-Prüfung in
#136 haben wir nun die tatsächlich übersetzte Registered-EXE
(Jan 5, 1996) statisch mit GNU objdump untersucht. Der
EXE-Fingerabdruck und die Codeobjekt-Offsets stehen in der
[Formatreferenz](../file-formats/D1_PIG_METADATA.md).
Die beiden 250-Byte-Tabellen sind durch die aufeinanderfolgenden
Lesevorgänge identifizierbar; die separate Übersetzungsroutine,
die positionsgebundene Wiedergabe und das Stoppen verwenden
dieselben Tabellen. Der Low-Memory-Loader scannt tatsächlich 250
Plätze. Die Positionswiedergabe prüft das Ergebnis auf negative
Werte und anschließend den Datenzeiger, jedoch nicht vorher auf
eine positive obere Indexgrenze.

![Sound-Zuordnung der zwei erreichbaren Referenzfelder](figures/d1-retail-sound-reference.svg)

### Mathematische Unterscheidung der Grenzen

Mit $I=\{0,\ldots,249\}$, $R=\{0,\ldots,N-1\}$ und
$N\le250$ ist die sichere Auswertung der Tabellen definiert durch

$$
p_{\mathrm{normal}}(s)=S[s],\quad
p_{\mathrm{low}}(s)=S[A[s]]\quad(s\in I,\ A[s]\in I).
$$

Negative Eingaben ergeben −1 (der Aufrufer überspringt speziell
−1); $A[s]=255$ bedeutet im Low-Memory-Modus ebenfalls Auslassung.
Dagegen ist $S[s]=255$ in der Original-EXE **kein** solcher
Auslassungswert: der Bytewert wird zu einer positiven Ganzzahl.
Die Datenzeigerprüfung der positionsgebundenen Wiedergabe greift
auf einen 8-Byte-Record mit Datenzeiger bei Offset +4 zu.
Für die physische Arraygrenze gilt daher $p\in I$;
$p\in R$ ist zusätzlich die Vollständigkeit des Verweises auf ein
registriertes Sample. Die beiden Voraussetzungen sind nicht
gleichwertig. Ein innerhalb des Arrays liegender, unregistrierter
Slot hat nach der veröffentlichten Initialisierung einen
NULL-Zeiger; die tatsächlich beobachtete Positionsroutine
bricht bei NULL ab. Diese Initialisierung ist hier nicht
zusätzlich in der EXE nachgewiesen. Der Stop-Aufruf vergleicht
den übersetzten Index, ohne in der untersuchten Funktion den
Sample-Record zu lesen.

| Referenz | Normal | Low-Memory |
|---|---|---|
| Wandgeräusch Eclip 3, s=121 | p=42 | A[121]=255, absichtlich ausgelassen |
| Explosionsgeräusch Vclip 3, s=157 | p=60 | A[157]=20, p=1 |
| Geräusch stoppen bei Zerstörung | 9-mal −1 | 9-mal −1 |

Alle tatsächlich zugeordneten Indizes liegen in den 98
registrierten Records. Die neun potenziellen Zerstörungsquellen
teilen sich den Explosions-Vclip. Die 37 potenziellen Ambient-
Quellclips ergeben nur einen expliziten Soundverweis.
Das sagt noch nicht aus, welche Seite in einem Level erreicht
oder zerstört wird. Es ist auch keine Wiedergabemessung.

**Quellenabgleich:** veröffentlichte
[BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C),
[DIGI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/DIGI.C),
[GAMESEQ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C),
[COLLIDE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C)
und [PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C).
Die fehlenden proprietären Low-Level-Treiber bleiben ununtersucht.

**Tests:** 17 synthetische Klassifikationen, 72 statische
Instruktions-Prüfpunkte in neun Bereichen, ein EXE- und fünf
PIG-Fingerabdrucktreffer, Archiv unverändert. Grafik lokal
gerendert und geprüft. Das Werkzeug ist in der
[Werkzeuganleitung](../../modern/tools/README.md) dokumentiert.
Kein neuer C89-Validierungsschritt oder Schreibpfad, keine
Originalspiel-Ausführung und keine erneute private
Spielstand-Mutationsmatrix. Nächster Schritt: aktive
Sound-ID-Grenzen im C89-Kern, nicht pauschal alle ungenutzten
normalen Tabellenwerte, anschließend UV-/Bitmap-Prüfung.

## Spezialeffekte: aktive Sound-IDs in C89 ([PR #138](https://github.com/ixylon88/DescentMaster-Revival/pull/138))

Jetzt übertragen wir die nachgewiesenen Grenzen in den gemeinsamen
Metadaten-Reader. Nicht jeder Eintrag der normalen Soundtabelle
muss auf eine gültige Ressource zeigen: entscheidend ist, ob
der untersuchte Verbraucher ihn überhaupt erreichen kann.

![Aktive Soundverweise und vorberechnete physische Grenzen](figures/d1-active-sound-bounds.svg)

### Einmalige Berechnung, gezielte Anwendung

Nach der bereits aus #136 bekannten Prüfung aller Alternativwerte
berechnen wir für jedes logische $s\in\{0,\ldots,249\}$ genau
einen Gültigkeitswert:

$$
G_s=(S[s]<250)\land\bigl(A[s]=255\;\lor\;S[A[s]]<250\bigr).
$$

Die zweite Tabellenabfrage wird nur ausgewertet, wenn der
Alternativwert ein zulässiger Index ist (0 bis 249). Der Test
des normalen Pfads bleibt erforderlich, auch wenn $A[s]=255$
den Low-Memory-Sound absichtlich auslässt. Ein falsch gewordener
Gültigkeitswert allein führt noch nicht zur Ablehnung der PIG.
Für eine aktive vorzeichenbehaftete Sound-ID $s$ gilt:

$$
\mathrm{safe}(s)=
\begin{cases}
\mathrm{wahr},&s<0,\\
G_s,&0\le s<250,\\
\mathrm{falsch},&s\ge250.
\end{cases}
$$

Negative Werte werden in der DOS-EXE vor dem Tabellenzugriff
abgefangen. C89 prüft zur portablen Auswertung die
Little-Endian-Bitmuster: ab 0x80000000 beim 32-Bit-Eclip-Sound
bzw. ab 0x8000 beim 16-Bit-Vclip-Sound ist das Vorzeichen negativ.
Der Vclip-Sound wird aus dem ohnehin eingelesenen Record bei +16
entnommen und für alle 70 physischen Vclips zusammengefasst.
Die eigentliche Ablehnung erfolgt erst, wenn ein
TmapInfo-verknüpfter, zerstörbarer Eclip mit diesem Vclip
eine mögliche Explosion auslöst. Der Sound des Eclips selbst
(+118) wird für jede potenzielle texturverknüpfte Ambient-Quelle
geprüft, also auch bei Textur null mit Rotations-/Orientierungsbits
und ohne direkte Animation. Das eingebettete Vclip-Soundfeld
eines Eclips, das reine Paging eines Vclips und ungenutzte
Effekte begründen keine zusätzliche Sound-Prüfung.

Die Grenze 250 betrifft die physische Laufzeittabelle;
der registrierte Bereich $0\le p<N$ ist eine separat zu
untersuchende Vollständigkeitsanforderung. Insbesondere wird
ein noch nicht registrierter, aber physisch gültiger Index
nicht fälschlich als Arrayüberlauf behandelt.

### Tests und Ressourcenbedarf

| Lokale Prüfung | Anzahl | Ergebnis |
|---|---:|---:|
| C89-Festtests mit UBSan (bisher 394) | 463 | 0 Fehler |
| Synthetische Vergleichsmatrix | 4.356 | 3.752 akzeptiert / 604 abgelehnt |
| Referenz-PIG-Vergleichsmatrix | 4.231 | 3.490 akzeptiert / 741 abgelehnt |
| Früherer Eclip-Basistest (synthetisch) | 33 | 15 / 18 |
| Früherer Sound-Verzeichnis-Test (synthetisch) | 1.289 | 775 / 514 |
| Frühere Allokations- und Sparse-Dateigrößengrenzen | 4 | 2 / 2 |

Alle Entscheidungen stimmen mit dem unabhängigen Modell
und der jeweiligen Baseline überein; bei Akzeptanz ist die
ausgegebene Metadaten-Zusammenfassung unverändert. Die fünf
passenden PIG-Vorkommen wurden über denselben Fingerabdruck
identifiziert, das Archiv ist unverändert. Lediglich 250
zusätzliche Bytes werden aus der normalen Mapping-Tabelle
gelesen; 320 Byte temporäre Zusammenfassungen, kein
dauerhaft größerer Metadaten-Record, keine zusätzlichen Seeks
und keine Audio-Nutzdaten gelesen. Die vorige 250-Byte-Hilfs-
tabelle wird durch den 250-Byte-Puffer für die normale Tabelle
ersetzt; reale Legacy-Stack-Nutzung wurde nicht gemessen.

Quellen und EXE-Befunde in der [Formatreferenz](../file-formats/D1_PIG_METADATA.md)
und im vorherigen Forschungsabschnitt. Reproduzierbare
Aufrufe siehe [Werkzeuganleitung](../../modern/tools/README.md).
Keine vollständige Prüfung sämtlicher Sound-Aufrufer,
Privatspielstand-Mutationsmatrix oder Originalspiel-Wiedergabe
in diesem Schritt. Keine neue Schreibfreigabe. Nächster
Schritt: UV-/Bitmap-Dimensionen und Zugriff bei Rotation.

## UV-Koordinaten, Bitmap-Größe und Texturrotation ([PR #139](https://github.com/ixylon88/DescentMaster-Revival/pull/139))

Im dreidimensionalen Raum definieren X, Y und Z die Position
eines Punkts. Die zweidimensionalen Texturkoordinaten U und V
bestimmen, welcher Teil der Textur an der Oberfläche erscheint.
Descent ergänzt den Beleuchtungswert L (UVL).

![UV-Koordinaten verbinden eine zweidimensionale Textur und eine geneigte 3D-Oberfläche](figures/d1-uv-coordinates.svg)

### Warum UV nicht auf das Einheitsintervall beschränkt ist

Im veröffentlichten DOS-Quelltext
[GAMEMINE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMEMINE.C)
werden die beiden vorzeichenbehafteten 16-Bit-Werte einer
kompilierten RDL-Seite mit 32 multipliziert (16.16-Festkomma),
der vorzeichenlose Beleuchtungswert mit 2. Der normierte UV-Wert
ist somit $u=q/2048$ für den Rohwert $q$.
[NTMAP.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/TEXMAP/NTMAP.C)
skaliert U,V mit 64. Die zwei Multiplikationen zusammen ergeben
$q\cdot2048$, das für alle 65536 möglichen signierten Rohwerte
im 32-Bit-Festkomma darstellbar bleibt. Der untersuchte affine
Assemblerzugriff
[TMAP_LIN.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/TEXMAP/TMAP_LIN.ASM)
extrahiert jeweils die sechs periodisch wiederkehrenden
ganzzahligen Bits. Modell für Texel X:

$$x=\left\lfloor64u\right\rfloor\bmod64
  =\left\lfloor q/32\right\rfloor\bmod64.$$

V analog. Das ist ein Modell der affinen Texel-Adressierung,
kein Beweis, dass jede perspektivische Interpolation ohne
Überläufe oder Division durch null abläuft. Im untersuchten
perspektivischen Assemblerpfad
[TMAP_PER.ASM](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/TEXMAP/TMAP_PER.ASM)
werden die ganzzahligen Quotienten ebenfalls auf sechs Bits
reduziert (nicht dieselbe Rundungsregel wie im affinen Fall).
Der Zugriff liegt damit im 64×64-Raster; negative oder mehrfach
wiederholte UV-Werte sind beabsichtigt.

![Periodische Texel-Koordinate und vier Orientierungen der zweiten Wandtextur](figures/d1-wall-texture-rotation.svg)

Die obere Textur wird bei einer nichtnull kodierten Sekundär-ID
mit der Grundtextur zusammengefügt. Die unteren 14 Bits bestimmen
die Textur-ID, die oberen zwei die Orientierung r. Die Formeln
aus den aktiven Super-Transparent-Schleifen in
[TEXMERGE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/TEXMERGE.C)
liefern für jeden Zielpunkt $(x,y)$ genau einen Quellpunkt der
oberen Textur; für alle vier Orientierungen ist die Zuordnung
bijektiv. Der normale Merge verweist auf Assembler-Funktionen,
dessen historische auskommentierte Schleifen passen dazu.
Der Index $64y+x$ liegt damit in $[0,4095]$. Eine kodierte
Sekundär-ID mit Textur null, aber gesetzten Orientierungsbits,
ist nicht das Auslassungssentinel null.

### Bitmap-Größen und Low-Memory-Modus

[PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C)
liest die Breite und Höhe aus den 17-Byte-Headern; Breite und
Zeilenbreite werden über das Large-Bit um 256 erweitert.
Der Page-in verwendet bei reduziertem Speicher genau eine
Bitmap-Übersetzung über GameBitmapXlat (außer beim eingebauten
Bitmap null). Der übersetzte Bitmap-Descriptor wird zurückkopiert.
Auch die spezielle Textur-RLE-Expansion in
[RLE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C)
erwartet 64 Zeilen und ein 64×64-Ziel. Die normale Bitmap-
Verzeichnisprüfung muss jedoch andere Formate zulassen, etwa
für andere Bildrollen. Eine Größe von 64×64 ist eine
konservative Layoutvoraussetzung für Wandtexturen, nicht allein
eine Garantie korrekter Nutzdaten oder sicheren Renderings.

Bei einem Verzeichnisoffset D, B Bitmap- und N Sound-Headern
beginnen die Daten bei $P=D+8+17B+20N$. Rohbitmaps erfordern
$wh$ verfügbare Bytes; bei RLE wird die vorangestellte
32-Bit-Länge $z$ und anschließend $z-4$ Byte geladen.
Die 64×64-Abtastung sagt noch nichts über gültige Einzelzeilen,
RLE-Terminierung oder Cache-Überläufe aus; dies bleibt ein
eigener Validierungsschritt.

### Referenzdaten und Tests

| Bitmap-Gruppe | Anzahl |
|---|---:|
| Alle Verzeichnis-Records | 1.555 |
| Davon 64×64 | 998 |
| Andere Größen | 557 |
| Eindeutige potenzielle Wand-Bitmaps, Normalmodus | 765 |
| Eindeutige Ziele dieser Gruppe, Low-Memory | 592 |

Alle 765 bzw. 592 Ziele sind registriert und 64×64. Grundlage
sind deklarierte Texturen, Wand-Eclip-Frames und mögliche
kritische Ersatzframes, nicht alle Verbraucher.
Alle 1.555 Header-Offsets und einfachen Page-in-Spans waren
in der Datei; die RLE-Daten wurden nicht dekodiert.
1472 komprimierte Records, davon 548 mit anderen Dimensionen.
Die Referenz-PIG wurde per Fingerabdruck identifiziert.

In den fünf zugeordneten PIG/HOG-Installationsvorkommen
(2 unterschiedliche HOG-Fingerabdrücke, 30 unterschiedliche
kompilierte RDLs) fanden wir:

| UV-/Rotationsinventar | Ergebnis |
|---|---:|
| Gespeicherte UVL-Flächen | 58.502 |
| Flächen mit UV außerhalb [0,1] | 56.932 (97,32 %) |
| Einzelne U-/V-Komponenten | 468.016 |
| Davon negativ | 124.744 |
| Davon größer als 1 | 82.095 |
| Normalisiertes Minimum / Maximum | −10,0635 / 11,2471 |
| Nichtnull-Sekundärtexturen | 8.243 |
| Orientierung 0 / 1 / 2 / 3 | 4.949 / 676 / 1.722 / 896 |

Ein Verbot von UV-Werten außerhalb des Einheitsintervalls
würde also beinahe alle Flächen dieses Referenzmaterials
fälschlich beanstanden. Die Daten stammen aus den Original-
RDLs, nicht aus privaten Spielständen. Keine Bitmap-Pixel,
Originallevels oder Rohdateien veröffentlicht, Archiv unverändert.

**Ausgeführte Prüfungen:** alle 65.536 möglichen gespeicherten
UV-Werte (affines Bitmodell und initiale Festkomma-Skalierung),
vier Bijektionen mit je 4096 Koordinaten, sechs Dimensions-/
Translationsfälle, elf Verzeichnis-/Kandidatengrenzprüfungen,
kompilierte synthetische Flächen inkl. kodierter Textur null
und Eckenzuordnung. Beide SVGs lokal gerendert und geprüft.
[Detailreferenz](../file-formats/D1_PIG_METADATA.md) und
[Werkzeuganleitung](../../modern/tools/README.md).
Kein neuer C89- oder Schreibpfad, kein erneuter Originalspiel-
oder EXE-Lauf, keine gesamte private Spielstand-Mutationsmatrix.
Nächster Schritt: die eng begrenzten Bitmap-Verzeichnis-,
Wandkandidaten- und Übersetzungsprüfungen in C89; RLE-Zeilen
gesondert absichern.

## C89: Bitmap-Verzeichnis, Dateigrenzen und Wandtexturen (PR #140)

[PR #140](https://github.com/ixylon88/DescentMaster-Revival/pull/140)
überträgt die eng begrenzten Voraussetzungen aus PR #139 in den
gemeinsamen C89-PIG-Leser. Die Analyse stützt sich weiterhin auf
den gepinnten veröffentlichten DOS-Quellstand
([PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C),
[EFFECTS.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C),
[TEXMERGE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/TEXMERGE.C),
[RLE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C)).
Keine neue EXE-Disassemblierung.

![Zwei getrennte Bitmap-Prüfpfade](figures/d1-bitmap-bounds.svg)

**1. Dateigrenzen:** P = D + 8 + 17B + 20N ist der gemeinsame
Nutzdatenanfang für B Bitmap- und N Sound-Einträge. Mit Dateigröße
F und relativem Offset o muss 0 <= o <= F−P gelten. Unkomprimiert
muss Breite × Höhe <= F−P−o sein. Bei RLE ist zunächst Platz für
das vier Byte lange Größenwort z nötig; es gilt
4 <= z <= F−P−o. Das Größenwort alleine beweist nicht, dass die
komprimierten Zeilen gültig sind.

**2. Wandtexturen:** Sei S die Menge aller potenziellen Wand-
Bitmap-IDs: Texturzuordnungen, direkt wandgebundene Eclip-Frames,
bei nichtkritischen Wandquellen auch der Laufzeit-Ersatz des
kritischen Effekts. Beim Ersatz mit eigenem Animationsziel sind
alle Frames möglich, anderweitig nur der aktuelle. Eine bloße
Paging-Referenz ist kein Wandtextur-Verbraucher. Für den
Low-Memory-Modus ist L = {xlat[i] | i in S, i != 0}.
Für jede positive ID in S vereinigt mit L verlangen wir eine
registrierte Bitmap mit Breite = Höhe = 64. Bitmap null ist der
eingebaute Platzhalter, keine Verzeichniszeile. Es gibt keine
rekursive Übersetzung und keinen Dimensionszwang für andere
Bitmaps. Das lässt insbesondere die 557 anders dimensionierten
Bitmaps der bekannten Referenzdatei zu.

**Speicher:** Zwei temporäre 1800-Bit-Mengen (je 225 Byte) und
kleine Leseblöcke; keine zusätzliche dauerhaft gespeicherte
Metadatenstruktur. Der Leser liest keine Pixel oder komprimierten
Zeilendaten. Kein Schreibpfad und keine UV-Beschränkung geändert.

**Prüfungen:** 565 C89/UBSan-Prüfungen ohne Fehler (vorher 463),
302 synthetische Differenztests (205 akzeptiert, 97 abgelehnt),
730 auf einer temporären Kopie der bekannten Registered-PIG
(394 akzeptiert, 336 abgelehnt). Akzeptierte Metadatenausgaben
sind gegenüber dem vorherigen Leser identisch. Fünf Vorkommen
mit identischem Fingerprint, Archiv unverändert. Frühere
synthetische Eclip-, Sound-Verzeichnis- und Sound-ID-Tests
erneut bestanden. SVG gerendert und visuell geprüft, keine
Spielgrafiken, Rohdateien oder private Spielstände im PR.
[Detailreferenz](../file-formats/D1_PIG_METADATA.md),
[Reproduktion](../../modern/tools/README.md).
Nicht getestet: vollständige private Save-Matrix, Originalspiel-
Lauf oder Windows-Build lokal. Nächster Schritt: RLE-Zeilentabelle,
Token und exakt dekodierte Zeilenlänge quellengestützt untersuchen.

## Wie Descent I Bitmap-Zeilen komprimiert (PR #141)

[PR #141](https://github.com/ixylon88/DescentMaster-Revival/pull/141)
untersucht die RLE-Struktur (Run-Length Encoding), ohne den
C89-Leser bereits zu ändern.
[Quellbasis: RLE.C, Decoder](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L111-L154),
[Encoder und Kompression](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L281-L401),
[Texturdecoder](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L502-L520),
[allgemeine Blitter](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/BITBLT.C#L930-L992)
und [Paging](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C#L871-L894).
D1 verwendet eine Byte-Tabelle, keine hier aus D2 abgeleitete
Erweiterung.

### Prinzip und Beispiel

Jede Bildzeile wird unabhängig kodiert. Einzelne Werte 00h–DFh
benötigen nur ein Byte. E1h–FFh stehen für 1–31 Wiederholungen
des nachfolgenden Bytes. Dieser Wert kann beliebig sein, auch
E0h: Nur E0h an der Position eines Tokens beendet die Zeile.

**Anschaulich (ergänzt in [PR #142](https://github.com/ixylon88/DescentMaster-Revival/pull/142)):**
Sechzehn aufeinanderfolgende Farbwerte — acht gleiche, danach
vier gleiche und nochmals vier gleiche — werden in drei
Wiederholungsgruppen gespeichert. Idealisiert benötigen die
Gruppen nur sechs Bytes statt 16. Bei D1 kommen E0 als
Endmarker, ein Byte Zeilenlänge und vier Bytes Gesamtgröße
hinzu. Die vollständige synthetische 16×1-Bitmap hat daher
12 gespeicherte Bytes. Die Farbwerte 11h, 22h und 33h sind
rein illustrativ; kein Originalpalettenausschnitt. E8h ist
binär 111 01000: Die oberen drei Bits kennzeichnen RLE,
die unteren fünf ergeben acht Wiederholungen des folgenden
Farbwertes. 00h–DFh bleiben direkt kodierbare Einzelwerte.
RLE ist verlustfrei und leicht zu dekodieren, lohnt aber
nicht bei beliebig wechselnden Farbwerten.

![Intuitiver RLE-Einstieg: 16 Pixel und Bitfelder](figures/d1-rle-intuition.svg)

![Synthetische Bitmap mit zwei RLE-Zeilen](figures/d1-rle-rows.svg)

Für die synthetische 8×2-Bitmap im Bild betragen die kodierten
Zeilenlängen 6 und 3 Bytes. Die 4-Byte-Gesamtgröße z enthält
auch sich selbst und die zwei Tabellenbytes: z = 4+2+6+3 = 15.
Die erste Zeile ergibt 1+6+1 = 8 Pixel, die zweite ebenfalls 8.
Keine Spielgrafik ist dafür notwendig.

### Drei unabhängige Prüfungen

Mit h als Höhe, w als Breite und L[i] als Länge der i-ten Zeile:

1. **Blockgrenze:** z = 4 + h + Summe L[i], mit 1 <= L[i] <= 255.
   Beginn der Zeile i: 4+h + Summe der vorherigen Zeilenlängen.
   Die Dateigrenze aus PR #140 bleibt Voraussetzung.
2. **Zeilengrenze:** Der Endmarker muss genau am letzten Byte
   liegen; jedes Wiederholungstoken braucht sein Wertbyte innerhalb
   derselben Zeile.
3. **Ausgabegrenze:** Die Summe der erzeugten Pixel muss genau w
   sein; bereits beim Zählen darf w nicht überschritten werden.

Der Original-Texturdecoder erhält keine solche Eingabegrenze:
Er dekodiert bis zum Marker, während sein Aufrufer unabhängig
die nächste Zeile anhand der Tabelle findet. Für eine 64×64-
Textur erwartet er exakt 64 Ausgabebytes je Zeile. Das erklärt,
weshalb ein gültiges Größenwort alleine nicht genügt. Generische
Bitmap-Ausgabe benutzt dagegen die gespeicherte Höhe und kann
auf Teilbereiche begrenzen; daraus folgt keine vollständige
Gültigkeit aller komprimierten Zeilen.

Aus der maximalen Zeilenlänge von 255 folgt z <= 4+256h,
also z <= 65284 für h <= 255. Aus dem Tokenmodell folgt für
eine 64×64-Textur die mathematische Spanne 516–8324 Bytes.
Der Original-Kompressor entscheidet zusätzlich, ob Kompression
überhaupt lohnt: Größer als das Rohbild wird nicht gespeichert.
Ein größerer, aber strukturell gültiger Block ist damit nicht
automatisch ein Decoderfehler. Wir prüfen die Struktur, nicht
ob die Kodierung exakt so vom Original-Kompressor gewählt wurde.

### Messung an der bekannten Registered-PIG

| Gruppe (Mengen überlappen) | RLE-Bitmaps | Zeilen | Zeilenbytes min–max |
|---|---:|---:|---:|
| Alle | 1472 | 85020 | 3–252 |
| 64×64 | 924 | 59136 | 7–82 |
| Andere Dimensionen | 548 | 25884 | 3–252 |
| Wandkandidaten normal | 696 | 44544 | 7–81 |
| Wandziele Low Memory | 528 | 33792 | 7–81 |

Alle 85.020 Zeilen sind strukturell gültig; 83 unkomprimierte
Bitmaps liegen außerhalb dieser Prüfung. Die Referenz besitzt
fünf identische PIG-Vorkommen (ein Fingerprint), deren Archiv
unverändert blieb. Für die 1.472 komprimierten Bitmaps entsprechen
2.755.893 gespeicherte Bytes einschließlich Tabellen und Größenworten
5.858.546 Bytes unkomprimiert. Das sind 47,04 % der Rohgröße bzw.
52,96 % Einsparung. Tatsächliche Einzelblockgrößen 36–21.160 Bytes;
für 64×64-Texturen 516–4090 Bytes. Keine Original-Bilddaten im PR.

**Reproduzierbare Prüfungen:** 77.130 kleine Grammatik/Breiten-
Vergleiche zwischen unabhängiger regulärer Grammatik und
begrenztem Zählmodell, 256 Literal-Fälle, alle 7.936 möglichen
Laufanzahl/Wert-Kombinationen, 1.024 erzeugte Zeilen mit jeweils
drei Vergleichen sowie 8 gültige und 15 ungültige synthetische
Blöcke. Darunter ein Block mit unverändertem Größenwort, aber
verschobener Zeilengrenze, ein 65.284-Byte-Grenzfall und das
Beispiel im SVG. SVG gerendert und visuell geprüft.
[Formatdetails](../file-formats/D1_PIG_METADATA.md) und
[Werkzeuganleitung](../../modern/tools/README.md).

Dies ist ein Forschungs- und Diagnoseschritt: kein neuer
C89-Prüfpfad, keine neue EXE-Disassemblierung, kein Originalspiel-
oder kompletter privater Spielstandtest. Keine Aussage über den
gesamten Cache-Lebenszyklus, alle Renderingpfade oder Schreibfreigabe.
Nächster Schritt: C89-Implementierung mit kleiner Zeilentabelle,
begrenztem Lesen und Zählen statt Bilddekodierung; Differenztests
mit veränderten temporären Dateien.

## C89: Komprimierte Bildzeilen zählen statt dekomprimieren (PR #142)

[PR #142](https://github.com/ixylon88/DescentMaster-Revival/pull/142)
überträgt PR #141 in den gemeinsamen C89-Kern. Quellen:
[Token und kompletter Zeilendecoder](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L111-L154),
[Kompressor und Längentabelle](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L281-L401),
[64×64-Texturdecoder](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/2D/RLE.C#L502-L520)
und [Paging](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C#L871-L894).
Die zusätzliche anschauliche Skizze aus unserem Gespräch steht
vor dem technischen 8×2-Beispiel im vorherigen Abschnitt; beide
Beispiele sind nun echte C89-Tests.

### Algorithmus und Speicherbedarf

Nach der Dateigrenzenprüfung lesen wir zuerst die h Längenbytes.
Jede Länge wird vom verfügbaren Rest subtrahiert. Null ist keine
gültige kodierte Zeilenlänge; negative Reste oder ein Rest
ungleich null am Ende der Tabelle führen zum Abbruch. Erst dann
lesen wir die Zeilen nacheinander, höchstens 255 Bytes auf einmal.
Farbwerte werden nie rekonstruiert. Ein Literal zählt 1, ein
Wiederholungscode zählt token − E0 (1 bis 31) und überspringt
genau ein Wertbyte. Invariant vor jedem Schritt: 0 <= Pixelzahl
<= w; der nächste Beitrag darf w − Pixelzahl nicht übersteigen.
Nur ein Endmarker in Tokenposition an der letzten Stelle der
Zeile mit Pixelzahl = w ist gültig.

Die C89-Implementierung benötigt zwei temporäre Bytefelder zu
je 255 Bytes, also 510 Byte plus Skalare, und keine
Bildpuffer/zusätzliche dauerhafte Metadaten. Der bestehende
Kopfzeilen-Leseblock aus PR #140 und die Cursor-Wiederherstellung
bleiben erhalten. Für die bekannte Referenz werden logisch
2.750.005 zusätzliche Bytes gelesen (RLE-Größenwörter waren
bereits in #140 erfasst); tatsächliche Datenträgerzugriffe
hängen vom stdio-Puffer ab. Keine zusätzlichen Dateiseeks
innerhalb der RLE-Prüfung.

Strukturell mögliche, aber nicht unbedingt vom Originalkompressor
erzeugte Folgen bleiben zulässig: z > Rohgröße, benachbarte
gleichwertige Literale oder Wiederholungen mit Anzahl 1.
Auch wird keine allgemeine positive Dimensionsregel erfunden.
Wandkandidaten müssen weiterhin 64×64 sein. Rohbilder werden
weiterhin nur auf Dateigrenzen geprüft. Schreibpfad unverändert.

### Prüfergebnis

| Test | akzeptiert | abgelehnt | Gesamt |
|---|---:|---:|---:|
| RLE synthetisch gegen #141 | 124 | 302 | 426 |
| RLE Referenz gegen #141 | 178 | 527 | 705 |
| Bitmap + RLE synthetisch gegen #139 | 203 | 99 | 302 |
| Bitmap + RLE Referenz gegen #139 | 338 | 392 | 730 |

Alle erwarteten Ergebnisse stimmen mit dem unabhängigen
Python-Modell überein. Gültige Ausgaben des Diagnoseprogramms
bleiben identisch; manipulierte Zeilenlängen können selbst bei
unverändertem Größenwort abgewiesen werden. Das synthetische
Maximum von 65.284 Blockbytes und 511 Pixel Breite werden
getestet. Lokale GCC-C89/UBSan-Unit-Tests: 603 Prüfungen,
0 Fehler (zuvor 565). Frühere synthetische Eclip- und
Sound-Prüfungen erneut erfolgreich. Fünf identische PIG-Vorkommen,
temporäre Kopien vollständig wiederhergestellt, Archiv
unverändert. Kein Originalbild, keine Rohdatei oder private
Savegame-Daten im PR.

[Formatreferenz und Grenzen](../file-formats/D1_PIG_METADATA.md),
[Reproduzierbare Tests](../../modern/tools/README.md).
Das SVG wurde gerendert und visuell geprüft. Nicht lokal
ausgeführt: Windows-, DOS-/Win16-Build, Originalspiel-Lauf,
gesamte private Spielstand-Mutationsmatrix. Die Prüfung ist
kein vollständiger Beweis des Paging-/Cache-Lebenszyklus oder
aller anderen Bitmap- und Modellverbraucher.

## PR #143 — Modelltexturen, gemeinsame Animationen und Low Memory (2026-12-15)

Nach der C89-RLE-Prüfung untersuchen wir den anderen großen
Texturverbraucher: Polygonmodelle. Die PIG speichert keine
eigene Bitmap-Liste für jedes Modell, sondern zwei indirekte
Tabellen mit je 210 Einträgen (uint16).

![Modelltexturen und gemeinsam genutzte Animationen](figures/d1-object-bitmap-indirection.svg)

### Warum zwei Tabellen?

Ein Modell besitzt einen Startindex f und n lokale
Texturplätze. Für jeden lokalen Index i gilt

```text
p = f + i
o = ObjBitmapPtrs[p]
b = ObjBitmaps[o]
```

Im synthetischen Bild verwenden Modell A und B beide den
ObjBitmaps-Eintrag 5, obwohl ihre Zeigerpositionen verschieden
sind. Ändert ein Eclip den Eintrag von 42 auf 43, sehen beide
Modelle sofort Bitmap 43. Im Low-Memory-Modus wird beim
Nachladen genau einmal xlat[43] = 42 nachgeschlagen. Die
synthetischen Zahlen und Zuordnungen sind im Test enthalten,
nicht aus Originalbildern entnommen.

Die sichere Verarbeitung der Modellbereiche verlangt bei
n > 0: n <= 50, f < 210 und n <= 210 − f; jeder tatsächlich
verbrauchte Zeiger muss < 210 sein. Bei n = 0 wird f nicht
verwendet. Die Bitmap-ID muss registriert sein (ID 0 ist der
eingebaute Platzhalter, positive ID <= B und < 1800).
Der ursprüngliche Erzeuger verwendet n < 50, die physische
Verbraucherliste fasst 50. Unbenutzte Tabellenplätze stellen
keine zusätzliche pauschale Gültigkeitsbedingung dar.

T = 61754 + 734*M + Summe der Modell-Payloadgrößen, D = T + 6640.
ObjBitmaps beginnt bei T+840, ObjBitmapPtrs bei T+1260.
Die Modellfelder n und f stehen bei +730 bzw. +731 im
734-Byte-Deskriptor. Der Texmapper verlangt dieselbe
64×64-Form wie bei Wandtexturen; dazu gehören auch alle
möglichen Frames eines Eclips, der einen verbrauchten
ObjBitmaps-Eintrag schreiben kann, und die entsprechenden
kritischen Ersatzframes (je nach deren Taktquelle).
Nicht jeder Sprite und nicht jeder reine Paging-Verweis
hat diese Formverpflichtung.

### Referenzmessung: Registered 1.5

| Menge verschiedener Bitmap-IDs | Normal | Low Memory |
|---|---:|---:|
| Anfängliche Modelltexturen | 59 | 59 |
| Direkte Objekt-Eclip-Frames | 72 | 42 |
| Vereinigungsmenge normaler Modelle | 122 | 92 |
| Zusätzliche Multiplayer-Farbtexturen | 14 | 14 |
| Objekttexturen insgesamt | 136 | 106 |
| Davon RLE | 131 | 101 |
| Wand- und Objekttexturen zusammen | 898 | 695 |

78 Modelle, davon 24 ohne Texturplätze, maximal 6 pro
Modell. 177 belegte Plätze über die Modelllisten, 171
verschiedene Zeigerstellen und 152 verschiedene
ObjBitmaps-Einträge. Die getrennte Mehrspieler-Farbzuordnung
belegt zusätzlich 14 Zeigerstellen (7 Spielerfarben mit je
2 Ersatztexturen) und 14 Objekt-Einträge. 25 Zeigerplätze und
44 ObjBitmaps-Einträge werden von beiden Mengen nicht
verbraucht. Neun direkte Objekt-Eclips, keine kritischen
Ersatzkandidaten im Referenzfall. 24 LOD-Verweise,
längste Kette aus drei Modellen. Alle Kandidaten und
ihre Übersetzungsziele sind 64×64, positive registrierte
IDs. Wand/Objekt-Überschneidung jeweils 3.

### Cache und Grenzen des Befunds

Für positive registrierte Bitmap-IDs gibt es 456
nichtidentische Low-Memory-Übersetzungen. Alle Ziele sind
registriert, gleich dimensioniert und fix unter xlat.
244 Tabellenwerte für nichtregistrierte Ausgangs-IDs
liegen außerhalb des Verzeichnisses; daraus folgt
keine neue pauschale Gültigkeitsregel.

Unter der RLE-Regel aus #142 benötigt ein 64×64-Bild
roh 4096 Bytes und komprimiert maximal

```text
4 + 64 + 64 × (2 × 64 + 1) = 8324 Bytes
50 × 8324 = 416200 Bytes
2 × 416200 = 832400 Bytes < 2 MiB
```

Zwei Lade-Durchläufe für eine Modellliste passen somit
unter diesen Annahmen in das 2-MiB-Budget (validierte
stabile Deskriptoren, korrekte Cache-Abrechnung, keine
weiteren dazwischenliegenden Allokationen). Für die
Referenz beträgt die konservative Summe der größten
möglichen gespeicherten Bitmapgröße je Texturplatz
maximal 20480 Bytes (20 KiB), auch mit Low Memory;
für die Mehrspieler-Farbvarianten 18145 Bytes. Duplikate
sind eingerechnet. Das sind modellierte Dateibyte-Summen,
keine Laufzeitmessung. Der originale Pager kopiert
Deskriptoren nach dem Nachladen und setzt beim Flush
Pagingzustand und Datenzeiger zurück; damit ist dessen
gesamter Lebenszyklus noch nicht bewiesen.

### Quellen, Tests und nächster Schritt

Quellen mit festen Revisionen, alle Offsets und
Verbrauchergrenzen stehen in
[der PIG-Formatreferenz](../file-formats/D1_PIG_METADATA.md).
Die unabhängige Python-Inventur erläutert die einzelnen
Mengen und ihre Überschneidungen:
[inspect_d1_object_bitmaps.py](../../modern/tools/inspect_d1_object_bitmaps.py).
41 synthetische Layout-, Modell-, Zeiger-, Animations-,
LOD- und Übersetzungsprüfungen bestanden. Fünf identische
fingerprint-geprüfte PIG-Vorkommen; Archiv-SHA-256
unverändert, SVG gerendert und visuell überprüft.
[Reproduzierbarer Aufruf und Git-Blob-IDs](../../modern/tools/README.md).

Als Nächstes übertragen wir die normalen Modellbereiche
und verbrauchten Objekt-Eclip-Kandidaten in C89 mit
kleinen festen Tabellen bzw. Bitsets. Den bestehenden
Wandkandidaten-Bitset um die Objektkandidaten erweitern,
nach der Zuordnung die einschlägigen Eclips erneut
begrenzt lesen und wieder den einmaligen xlat-Pfad
prüfen. Mehrspieler-Farbzuordnung, LOD-/Override-
Kompatibilität, tatsächliche Modellbefehle und Cache-
Lebenszyklus sind eigene Prüfaufgaben. Kein C89- oder
Schreibpfad geändert; keine Originaldaten veröffentlicht,
kein Originalspiel-Lauf, Plattform-Build oder erneuter
Durchlauf der gesamten privaten Savegame-Matrix.

## PR #144 — C89-Prüfung der Modelltexturen (2026-12-15)

Die in [PR #143](https://github.com/ixylon88/DescentMaster-Revival/pull/143)
hergeleitete normale Modelltextur-Zuordnung wird nun im
gemeinsamen portablen C89-Kern geprüft.

![Zwei Modelle nutzen eine gemeinsame animierte Textur](figures/d1-object-bitmap-indirection.svg)

### Kleine Mengen statt großer Kopien

Für die 210 möglichen Zeigerstellen und 210 Objektbitmap-
Einträge benötigen wir jeweils ceil(210/8) = 27 Bytes.
Beim Lesen der Modelldeskriptoren werden ausschließlich
die verbrauchten Zeiger markiert. Bei n = 0 wird der
Startindex nicht ausgewertet; sonst gelten n <= 50,
f < 210 und n <= 210 − f (Überlaufschutz auch bei
16-Bit-unsigned-int). Nach dem variablen Modelldatenblock
müssen genau 6640 Bytes bis zum Verzeichnis verbleiben.
Wir lesen die beiden festen Tabellen nacheinander in
denselben 420-Byte-Puffer:

```text
P = Vereinigung aller normal verbrauchten Modell-Zeigerplätze
O = { ObjBitmapPtrs[p] | p aus P }
B = { ObjBitmaps[o] | o aus O }
```

Jeder benutzte Objektindex muss kleiner als 210 sein,
jede positive ID registriert und kleiner als 1800.
Unbenutzte Tabellenfelder sind nicht Gegenstand der neuen
Prüfung; ID 0 ist der eingebaute Platzhalter.

Dann werden die Eclips erneut gelesen, aber nur solche
Objekt-Ziele als Modelltextur-Kandidaten betrachtet, die
in O liegen. Direkte Animation: alle Frames. Nichtkritischer
Eclip mit kritischem Ersatz: alle Frames des weiterlaufenden
Zielclips bzw. nur der aktuelle Frame beim statischen
Zielclip. Ein 8-Byte-Bitset (60 mögliche Eclips) sammelt
die Ersatzclips für gezielte zweite Lesezugriffe.
Die schon geprüften Wand- und neuen Objektkandidaten
verwenden jetzt dasselbe Bitmap-Bitset: ein gemeinsamer
Übersetzungsschritt für Low Memory (genau ein xlat-
Zugriff pro ursprünglicher positiver ID), anschließend
64×64-, Dateigrenzen- und RLE-Zeilenprüfung.

Keine dauerhaft zusätzlichen Metadaten, keine Bildpuffer,
kein neuer Schreibpfad. Auf dem tiefsten zusätzlichen
Aufrufpfad liegen 615 neue Arraybytes (einschließlich
der 420-Byte-Tabellenkopie und eines 130-Byte-Eclip-
Lesepuffers) plus Skalaren und Compiler-Stacklayout.
Ohne verbrauchte Modelltexturen werden weder die
beiden Tabellen noch die Eclips erneut gelesen.
Das ist eine Analyse der logischen Lesezugriffe, keine
Messung der tatsächlichen Festplattenzugriffe.

### Prüfergebnisse

| Prüfung | akzeptiert | abgelehnt | geprüft |
|---|---:|---:|---:|
| Synthetische Modell-/Objekttextur-Mutationen | 343 | 113 | 456 |
| Registered-1.5-PIG-Mutationen | 908 | 595 | 1503 |

Alle erwarteten Ergebnisse stimmen mit dem unabhängigen
Python-Modell aus #143 und der bisherigen C89-Prüfung
überein. Über alle 78 Modelldeskriptoren hinweg wurden
Anzahl und Startindex mutiert; zusätzlich ausgewählte
gebrauchte und freie Tabellenplätze, Anfangs-IDs,
Eclip-Zuordnungen, Frames, kritische Links und
Low-Memory-Ziele. Die Diagnoseausgabe aller akzeptierten
Dateien ist identisch mit dem bisherigen Reader.

Lokaler GCC-C89/UBSan-Prüflauf: 735 Prüfungen und null
Fehler (vorher 603). Dazu die 41 synthetischen
Forschungsprüfungen aus #143 und die bisherigen
synthetischen Bitmap-, RLE-, Sound- und Eclip-Matrizen
erfolgreich wiederholt. Fünf identische PIG-Vorkommen,
Archiv-SHA-256 unverändert. Sämtliche Mutationen an
temporären Kopien; keine Originaldaten im PR.

[Technische Details und Quellen](../file-formats/D1_PIG_METADATA.md),
[reproduzierbare Tests](../../modern/tools/README.md).
Noch nicht geprüft: Mehrspieler-Farbpfad, LOD- und Override-
Listenkompatibilität, die eigentlichen Polygonbefehle und
der gesamte Cache-Lebenszyklus. Kein Originalspiel-Lauf,
Plattform-Build oder vollständiger privater Savegame-
Mutationsdurchlauf in diesem Arbeitsschritt. Das ist
kein Abschluss von #54.

## PR #145 (documentation follow-up) — Polygonmodelle als kleine Programme (2026-12-15)

Descent speichert die Modelldaten nicht als reine
Dreiecksliste. Der DOS-Interpreter verarbeitet einen
Befehlsstrom mit neun Opcodes. Die PIG enthält zuerst
die Deskriptoren, dann die jeweiligen IDTA-Payloads.
Die Adressen im Modell beziehen sich auf dessen
eigenen Datenblock, nicht auf die gesamte PIG.

![Synthetischer Polygonbefehlsstrom mit Aufrufen und Rückkehr](figures/d1-polygon-command-stream.svg)

### Neun Befehle

| Opcode | Name | Aufgabe | Bytes |
|---:|---|---|---:|
| 0 | EOF | Aktuelle Liste beenden | 2 |
| 1 | DEFPOINTS | Punkte ab Index 0 definieren | 4+12n |
| 2 | FLATPOLY | Einfarbige Polygonfläche zeichnen | 30+2q |
| 3 | TMAPPOLY | Texturierte Polygonfläche zeichnen | 30+2q+12n |
| 4 | SORTNORM | Zwei Teilbefehlslisten sortiert aufrufen | 32 |
| 5 | RODBM | Stabförmige Bitmap zeichnen | 36 |
| 6 | SUBCALL | Unterobjekt mit eigenem Transformationskontext aufrufen | 20 |
| 7 | DEFP_START | Punkte ab vorgegebenem Index definieren | 8+12n |
| 8 | GLOW | Beleuchtungswert für nächste passende Texturfläche auswählen | 4 |

n ist die Anzahl der Punkte bzw. Polygon-Eckpunkte,
q = 2 floor(n/2) + 1 die Anzahl der 16-Bit-Indexwörter
einschließlich eines Füllwortes bei gerader Anzahl.
Bei drei Punkten haben FLATPOLY und TMAPPOLY 36 bzw.
72 Bytes; bei vier Punkten 40 bzw. 88 Bytes.

Die PIG enthält 78 Modelle, die gemeinsam 6491
verschiedene erreichbare Befehle enthalten:
1529 EOF, 525 FLATPOLY, 3464 TMAPPOLY, 671 SORTNORM,
109 SUBCALL, 187 DEFP_START, 6 GLOW; keine Opcode-1-
oder RODBM-Befehle in dieser Referenz. Beide Befehle
wurden synthetisch geprüft.

### Ein SORTNORM ist kein exklusiver Sprung

Beide Teillisten werden ausgeführt. Die Normale
bestimmt nur ihre Reihenfolge relativ zur Blickrichtung.
Im Bild liegt SORTNORM bei Byte 40. Die beiden
relativen Aufrufe lauten +34 und +72, also zu Byte 74
bzw. 112. Nach beiden Rückkehrbefehlen wird bei
40+32 = 72 fortgesetzt. EOF beendet die aktuelle
Liste, nicht notwendigerweise den gesamten Payload.
Dieses genaue Beispiel wurde synthetisch getestet.

Die relativen Aufruf-Offsets sind unsigned 16 Bit.
Ein positiver Offset führt im Datenstrom nach vorne;
auch die Fortsetzung liegt strikt weiter hinten.
Der daraus entstehende gerichtete Graph kann keinen
Zyklus enthalten. Der Rücksprung erfolgt über den
Aufrufkontext, nicht durch einen gespeicherten
negativen Sprung. Ein azyklischer Graph kann durch
mehrfach aufgerufene Teilgraphen trotzdem exponentielle
Ausführungskosten haben. Unsere Inventur dekodiert
jede Adresse einmal und berechnet die Kosten von
hinten nach vorne, ohne die Ausführung zu expandieren.

### Zwei verschiedene Einstiegspunkte

Alle 187 separat angegebenen Untermodell-Einstiege
beginnen mit einer Punktdefinition und werden ebenfalls
vom Gesamteinstieg erreicht. Aber bei 23 Modellen
beginnt der Gesamteinstieg bei Byte 0 mit SORTNORM,
nicht dem ersten separaten Untermodell. Von 109
SUBCALLs zeigen 43 zunächst auf eine SORTNORM-
Umschließung; alle 43 erreichen danach den jeweils
passenden separaten Untermodell-Einstieg. Ein Vergleich
der beiden Adressen auf Gleichheit würde daher
gültige Originalmodelle verwerfen.

397170 von 397544 Payloadbytes sind erreichbare
Befehle. Die verbleibenden 374 Bytes liegen in 187
Lücken von je zwei Bytes. Deshalb keine pauschale
Annahme, dass jeder Datenbyte ein Befehlsbyte oder
das letzte EOF das Ende der Allokation sein muss.

### Punktdefinitionen und Speichergrenzen

In einem gemeinsamen Punktepuffer müssen alle
potenziell gelesenen Punktindizes vorher definiert
sein. Für jede Liste berechnen wir zwei Mengen:
R (bei Eintritt benötigte Punkte) und D (während
der Liste definierte Punkte). Beim nacheinander
Ausführen von A und B gilt:

```text
R(A;B) = R(A) ∪ (R(B) ∖ D(A))
D(A;B) = D(A) ∪ D(B)
```

Bei SORTNORM vereinigen wir die erforderlichen Mengen
für beide Reihenfolgen, denn nur die Blickrichtung
entscheidet. Alle 78 Gesamt- und 187 separaten Einstiege
in der Referenz benötigen nach diesem Modell keine
vorher definierten Punkte. Das beweist keine korrekte
geometrische Transformation.

| Größe | Maximum in der Referenz |
|---|---:|
| Payload eines Modells | 31168 Bytes |
| Ausgeführte Befehle je Einstieg | 457 |
| Verschachtelte Interpreteraufrufe | 32 |
| Verschachtelte SUBCALL-Kontexte | 4 |
| Punkte je Definition | 407 |
| Eckpunkte eines Polygons | 10 |
| Lokaler Texturindex | 5 |

Die physischen Grenzwerte sind davon zu unterscheiden:
1000 normale transformierte Punkte, 25 Zeiger pro
Polygon (Debug-Prüfung strenger), zehn Animationswinkel,
maximal 50 lokale Texturstellen. SORTNORM verwendet
den Interpreter-Aufrufstack, verändert aber nicht
den 3D-Instanzstack. Dieser hat fünf Plätze, von denen
der äußere normale Modellaufruf bereits einen nutzt.

### Morphing: nicht alle Modelle haben dieselben Grenzen

Der Morph-Renderer besitzt eigene Felder für 200
Punkte. Acht separate Punktdefinitionen der Referenz
überschreiten diese Grenze; wir wissen noch nicht,
ob die betreffenden Modelle überhaupt morphbar sind.
Die Dreiecksfächer-Variante des Texturmappers liest
nach dem letzten Teil-Dreieck noch ein zusätzliches
UV-Paar, das nicht für eine weitere Zeichnung verwendet
wird. Von 1808 texturierten Nicht-Dreiecken würden
18 bei diesem hypothetischen Morph-Pfad über das
jeweilige Payloadende hinauslesen. Das ist ein
Quelltext-/Dateigrenzenbefund, keine reproduzierte
Spielstörung. Keine pauschale Ablehnung der
normalen Modelle daraus ableiten.

### Reproduktion und nächste Arbeit

76 synthetische Prüfungen bestanden; fünf identische
fingerprint-geprüfte PIG-Vorkommen und unveränderte
Archiv-SHA-256. Die Abbildung wurde gerendert, visuell
geprüft und ihre Beispieladressen im Test benutzt.
Alle Offsets, Operanden, Quelllinks, weitere Messwerte
sowie die Grenzen der Befunde:
[Formatreferenz](../file-formats/D1_PIG_METADATA.md),
[Werkzeuganleitung](../../modern/tools/README.md).

Als Nächstes übertragen wir die begrenzte normale
Befehlsdekodierung und Aufrufverfolgung in C89, ohne
die Referenzmaxima als universelle Formatgrenzen zu
verwenden. Datenfluss, GLOW-/Instanzkontexte,
Morph-Berechtigung, LOD/Overrides/Netzpfad, vollständige
Geometrie- und Cachevalidierung bleiben gegebenenfalls
eigene Schritte. Kein C89- oder Schreibpfad geändert,
kein Originalspiel-Lauf, kein Plattform-Build und
kein vollständiger privater Savegame-Durchlauf.


## C89 — Die Struktur der Polygonprogramme prüfen (nach #145/#146)

[Das Beispiel aus der Untersuchung](figures/d1-polygon-command-stream.svg)
besteht aus sieben Befehlen in 186 Bytes. Die C89-Validierung
prüft jetzt genau diesen Befehlsstrom und alle neun Opcodes.
Die Deskriptoren geben die Nutzdatenbereiche jedes Modells vor.
Kein Befehl darf aus seinem eigenen Bereich hinauslesen.

Statt SORTNORM und SUBCALL rekursiv auszuführen, sammeln wir
alle noch zu prüfenden Adressen in einer sortierten Liste.
Die kleinste Adresse wird zuerst bearbeitet. Weil jeder Aufruf
und jede Fortsetzung im Payload vorwärts zeigt, kann eine
bereits bearbeitete Adresse nicht erneut erreicht werden.
Mehrere Aufrufe mit demselben Ziel werden zusammengefasst.
Zieladressen innerhalb des vorherigen Befehls sind dagegen
ein Fehler, denn dann wären zwei Befehlsbereiche überlappend.

Damit ist auch eine Lücke zwischen zwei Befehlslisten erlaubt.
Bei EOF bearbeiten wir einfach die nächste noch offene Adresse.
Beim Beispiel beginnt die Prüfung bei 0 und läuft über
40, 72, 74, 110, 112 und 184. Das ist die Prüf-Reihenfolge,
nicht die tatsächliche Zeichenreihenfolge.

### Begrenzter Speicher

Wir lesen nur die benötigten Befehlsheader und Indexfelder;
Vektor- und UVL-Bereiche werden auf ihre Länge geprüft.
Die zusätzliche feste Adressliste hat 128 Plätze, pro Modell
werden maximal 65536 verschiedene Befehle geprüft.
Das sind bewusst gewählte Grenzen unseres Validators,
keine Grenzen des Originalformats. In der Referenz benötigen
wir höchstens 17 offene Adressen und 457 Befehle.
Die neuen temporären Arrays belegen bei 32-Bit-long 644 Bytes
(512 für Adressen, 52 für Deskriptor, 80 für Befehlsheader)
zuzüglich Skalaren und Stacklayout. Keine rekursive Traversierung,
kein modellgroßer Speicherpuffer, keine neuen dauerhaft
gespeicherten Metadaten und kein geänderter Schreibpfad.

### Ergebnisse

| Prüfung | akzeptiert | abgelehnt | gesamt |
|---|---:|---:|---:|
| Synthetische Mutationen | 90 | 167 | 257 |
| Validator-Grenzen | 2 | 2 | 4 |
| Registered 1.5 | 812 | 1701 | 2513 |

871 C89/UBSan-Prüfungen bestanden; gegenüber bisher 735.
Alle erwarteten Dateientscheidungen und akzeptierten
Diagnoseausgaben stimmen mit dem unabhängigen Python-Modell
in Verbindung mit dem alten Leser überein.
Fünf identische Referenzvorkommen, SHA-256 des Archivs
unverändert; keine Originaldaten veröffentlicht.
Auch die älteren synthetischen Regressionstests sind grün.

Eine gültige physische Punktnummer heißt noch nicht, dass
der Punkt vorher definiert wurde. Als Nächstes untersuchen
wir die C89-Umsetzung der Mengen R und D mit Bitsets
unter einem expliziten Speicherbudget. GLOW, Instanzstacks,
Morph, LOD, alternative Texturlisten, Geometrie und
Cache-Lebensdauer sind weiterhin getrennte Prüfaufgaben.
Kein Originalspiel-Lauf, kein Plattform-Build und kein
vollständiger privater Savegame-Durchlauf in diesem Schritt.
[Formatreferenz](../file-formats/D1_PIG_METADATA.md) ·
[Reproduktion](../../modern/tools/README.md).


## [PR #148](https://github.com/ixylon88/DescentMaster-Revival/pull/148) — Ein gültiger Punktindex ist noch kein definierter Punkt (2026-12-15)

Ein Polygon kann beispielsweise Punkt 0 lesen, obwohl dieser
noch nie transformiert wurde. Die bisherige Strukturprüfung
kannte nur die physische Grenze von 1000 Punkten. Jetzt prüfen
wir auch die Reihenfolge der Definitionen und Verwendungen,
unabhängig von alten Inhalten im gemeinsamen Punktepuffer.

![Beide möglichen SORTNORM-Reihenfolgen mit einem fehlenden Punkt](figures/d1-sort-point-definitions.svg)

Die Abbildung entspricht einem synthetischen C89-Fall: Vor
SORTNORM sind die Punkte 1, 2, 3 definiert, A definiert 0, 1, 2,
und B benötigt 0, 1, 2. Die Reihenfolge A → B gelingt, B → A
nicht. Die Blickrichtung kann aber beide Reihenfolgen auslösen.
Daher müssen alle Anforderungen beider Listen schon vor dem
Paar erfüllt sein. Sind Punkt 0, 1, 2 stattdessen vorher
definiert, bestehen beide Varianten.

### Mengenrechnung mit genau 125 Bytes pro Menge

Für jede Liste halten wir R (vorher benötigte Punkte) und D
(garantiert während der Liste definierte Punkte) als Bitsets.
Bei nacheinander ausgeführten Listen gilt wie in #145:

```text
R(A;B) = R(A) ∪ (R(B) ∖ D(A))
D(A;B) = D(A) ∪ D(B)
```

Für SORTNORM gilt aufgrund beider Reihenfolgen vereinfacht:

```text
R(SORTNORM) = R(A) ∪ R(B)
D(SORTNORM) = D(A) ∪ D(B)
```

Danach folgt die Fortsetzung im Aufrufer. Definiert eine
Unterliste Punkte, stehen sie dort zur Verfügung. Eine
spätere Definition macht einen früheren undefinierten
Zugriff nicht ungeschehen. Ein vollständiger oder separat
aufgerufener Modelleinstieg muss R = ∅ haben. Das ist
eine konservative Annahme; keine Aussage darüber, ob die
Koordinaten auch zur richtigen Transformation gehören.

### Speicher statt rekursiver Ausführung

Im ersten Durchlauf sammeln wir nur Einstiegs- und
Aufrufzieladressen, nicht alle Polygonbefehle. Die
Zusammenfassungen entstehen im zweiten Durchlauf in
absteigender Reihenfolge dieser Adressen: Die Ziele
liegen weiter hinten und sind schon berechnet.
Innerhalb jedes Abschnitts lesen wir vorwärts.
Wird ein weiterer Einstieg erreicht, übernehmen wir
dessen Zusammenfassung für den Rest der Liste.

Zu jedem Ziel zählen wir seine Verbraucher. Nach dem
letzten Verbraucher kann sein Speicherplatz sofort
wiederverwendet werden. Eine leere Zusammenfassung
braucht keinen eigenen Platz. Selbst ein oft aufgerufenes
Ziel wird so nicht rekursiv vervielfacht. Jeder erreichbare
Befehl wird höchstens zweimal dekodiert.

Die C89-Implementierung benutzt einen festen, wiederverwendeten
Heap-Arbeitsbereich (etwa 11 KiB bei 32-Bit-long; genaue
ABI-Abhängigkeit in der Formatdokumentation). Er hat Platz
für 256 Einstiegsadressen und 32 gleichzeitig benötigte
nichtleere Zusammenfassungen. Die 78 Originalmodelle brauchen
höchstens 115 und 14. Beide Grenzen sind bewusst gewählte
Validierungsrichtlinien, keine Originalformatgrenzen.

### Ergebnisse

| Prüfung | akzeptiert | abgelehnt | gesamt |
|---|---:|---:|---:|
| Synthetische Modellmutationen | 103 | 253 | 356 |
| Erzeugte Graphen, geteilte Aufrufe und Kapazitätsgrenzen | 107 | 198 | 305 |
| Registered 1.5 | 776 | 1737 | 2513 |

974 C89/UBSan-Prüfungen bestanden, zuvor 871.
Die 300 zufällig (mit festem Seed) erzeugten kleinen
Graphen wurden zusätzlich direkt mit beiden möglichen
SORT-Reihenfolgen ausgeführt und mit der Mengenrechnung
verglichen. Eine getrennte Probe mit 64 Ebenen doppelt
aufgerufener Teillisten testet, dass wir den exponentiellen
Aufrufbaum nicht expandieren.
36 zuvor strukturell akzeptierte Referenzmutationen
werden jetzt abgelehnt. Alle Originalmodelle bestehen;
fünf Archivvorkommen mit identischem Fingerprint,
Archiv-SHA-256 unverändert. Frühere synthetische
Regressionen ebenfalls bestanden. SVG gerendert und
visuell mit dem C89-Fall verglichen.

[Quelltext des ursprünglichen Interpreters](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L214-L509) ·
[Formatreferenz](../file-formats/D1_PIG_METADATA.md) ·
[Reproduktion](../../modern/tools/README.md).

Als Nächstes untersuchen wir die getrennten Ressourcen
des tatsächlichen Interpreters: Aufrufkosten, Instanzstack
und GLOW-Kontext. Morphing, LOD, alternative Texturlisten,
Netzpfad, Geometrie und Cache-Lebensdauer bleiben offen.
Kein Originalspiel-Lauf, kein Plattform-Build und kein
vollständiger privater Savegame-Durchlauf in diesem Schritt.


## [PR #149](https://github.com/ixylon88/DescentMaster-Revival/pull/149) — Wie teuer ist ein Polygonprogramm? (2026-12-15)

Ein Befehl in der Datei ist nicht dasselbe wie eine Ausführung
dieses Befehls. Besonders bei SORTNORM können zwei Aufrufe
auf dieselbe Teilliste zeigen. Der Validator muss sie nur einmal
dekodieren; der Renderer führt sie trotzdem zweimal aus.

![Ein kleiner Befehlsgraph mit vielen Ausführungen und der physische Instanzstack](figures/d1-polygon-execution-budgets.svg)

Im oberen Teil ist die Blattliste GLOW, EOF zwei ausgeführte
Befehle lang. Jede weitere SORTNORM-Ebene zählt ihren eigenen
SORTNORM- und EOF-Befehl dazu und ruft die tiefere Liste zweimal.
Damit gilt:

```text
C(0) = 2
C(k) = 2 + 2 C(k-1) = 4 · 2^k - 2
```

14 Ebenen ergeben bereits 65534 Ausführungen. Zwei zusätzliche
GLOW-Befehle in der äußeren Fortsetzung erhöhen diese Zahl auf
65536, obwohl nur 32 verschiedene Befehlsadressen vorliegen.
Drei zusätzliche GLOWs ergeben 65537 und überschreiten unsere
bewusst gewählte Ausführungsgrenze. Beide Fälle wurden geprüft.
Die Wahl vergrößert nicht die Anzahl der gleichzeitigen
Instanzen: Hier gibt es keinen SUBCALL.

### Aufrufstack und Instanzstack

Der ursprüngliche Interpreter nutzt für die Fortsetzung einen
Sprung, für SORTNORM und SUBCALL dagegen echte Aufrufe.
Die Aufrufe zweier SORTNORM-Kinder erfolgen nacheinander und
kehren jeweils zurück. Deshalb lautet die zweite Kennzahl
H (maximale Verschachtelung), nicht die Summe aller Aufrufe.

Nur SUBCALL reserviert zusätzlich eine neue Instanz, um die
vorherige Ansichtstransformation zu sichern. Der DOS-Code hat
fünf Plätze für Matrix plus Vektor, also 5 × 48 = 240 Bytes.
Im normalen Gesamtmodell belegt der äußere Aufruf bereits
einen davon. Beim separat aufgerufenen Untermodell sind es
zwei. Somit bleiben vier bzw. drei interne SUBCALL-Kontexte.
Das ist eine physische Grenze des untersuchten normalen
Renderpfades. Zusätzliche äußere Kontexte müssten gesondert
berücksichtigt werden. Der fünfte interne SUBCALL beim
Gesamtmodell wäre ein sechster Eintrag in einem Fünferfeld.

Wir benutzen die vorhandenen Einstiegs-Zusammenfassungen:
Aufrufkosten werden addiert, beide Stapeltiefen dagegen
mit einem Maximum kombiniert. Bei einem echten Aufruf wird
die Interpreter-Tiefe um eins erhöht und nur bei SUBCALL
auch die Instanztiefe. Bei einer Fortsetzung gibt es keinen
zusätzlichen Stapelrahmen. Ein Ziel mit leerer Punktmenge hat
trotzdem seine eigenen Aufrufkosten (selbst EOF kostet eins).

| Messgröße | Gesamtmodell | Separater Einstieg |
|---|---:|---:|
| Maximal ausgeführte Befehle | 457 | 457 |
| Maximal verschachtelte Interpreteraufrufe | 32 | 32 |
| Maximal verschachtelte interne SUBCALL-Instanzen | 4 | 0 |
| Instanzen inklusive normaler Aufrufer | 5 | 2 |

Für die Interpreterverschachtelung setzen wir ein konservatives
Budget von 64, für die ausgeführten Opcodes 65536 pro Einstieg.
Beides sind Validatorrichtlinien, keine Originalformatgrenzen
und keine Messung der Rechenzeit oder der CPU-Stackkapazität.
Die fünf physischen Instanzplätze stammen dagegen direkt
aus dem Originalquelltext. Da die Kennzahlen in denselben
Zusammenfassungen wie die Punktmengen entstehen, benötigen
wir keinen weiteren PIG-Lesedurchlauf. Bei gewöhnlichem
32-Bit-long wächst der Heap-Arbeitsbereich um 1024 Bytes
auf 12132 Bytes.

### Prüfergebnisse

| Prüfung | akzeptiert | abgelehnt | gesamt |
|---|---:|---:|---:|
| Synthetische Modellmutationen | 138 | 323 | 461 |
| Erzeugte Graphen und Ausführungsgrenzen | 119 | 197 | 316 |
| Registered 1.5 | 767 | 1746 | 2513 |

1007 C89/UBSan-Prüfungen bestanden (vorher 974).
300 kleine mit festem Seed erzeugte Graphen zusätzlich
direkt für beide globalen SORT-Reihenfolgen ausgewertet.
Alle 78 Originalmodelle bestehen. Neun zuvor akzeptierte
Referenzmutationen werden jetzt abgelehnt. Fünf identische
Archivvorkommen; Archiv-SHA-256 unverändert. Alle älteren
synthetischen Regressionstests bestanden. Die Abbildung
wurde gerendert und mit den Grenzfalltests verglichen.

[Interpreter-Quelltext](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L414-L509) ·
[Instanzstack](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INSTANCE.ASM#L65-L125) ·
[Aufrufkontexte](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L584-L613) ·
[Formatreferenz](../file-formats/D1_PIG_METADATA.md) ·
[Reproduktion](../../modern/tools/README.md).

Als Nächstes: GLOW. Der gespeicherte Wert ist ein Index mit
einem besonderen Aufruferkontext und kann abhängig von
Sichtbarkeit über mehrere Befehle ausstehen. Wir müssen
prüfen, wann er tatsächlich gelesen wird, bevor wir daraus
eine neue C89-Regel ableiten. Morphing, LOD, alternative
Texturlisten, Netzpfad, Geometrie und Cache-Lebensdauer
bleiben offen. Kein Originalspiel-Lauf, Plattform-Build
oder vollständiger privater Savegame-Durchlauf.


## [PR #150](https://github.com/ixylon88/DescentMaster-Revival/pull/150) — GLOW: eine ausstehende Beleuchtungszuweisung (2026-12-15)

Der Befehl ist besonders schön, weil er den normalen
Texturinterpreter um eine sehr kleine Zustandsmaschine
erweitert. Er verändert nicht sofort eine Fläche, sondern
speichert einen Index für die nächste passende Texturfläche.

Der normale Objektaufrufer berechnet einen einzelnen
Festkommawert für den Triebwerks-Glow. Er beginnt bei etwa
20 % und erhöht ihn je nach Schub des lokalen Spielers oder
Geschwindigkeit des Physikobjekts. In normierter Schreibweise
(mit Rundung der Original-Festkommaarithmetik):

```text
G = 1/5 + (4/5) · Verhältnis
```

Das Verhältnis ist Schubbetrag/maximaler Schub oder
Geschwindigkeitsbetrag/50; ohne Physik bleibt die Grundhelligkeit.
Der Code enthält an dieser Stelle keine zusätzliche Begrenzung
auf 100 %. Beim normalen texturierten Polygon entsteht die
Beleuchtung ansonsten aus Modelllicht und Flächennormale:

```text
L = Modelllicht · (1/4 + 3/4 · (−dot(Blickrichtung, Normale)))
```

Bei aktivem GLOW wird stattdessen L aus dem Glow-Wert gelesen
und in die Lichtkomponente der UVL-Daten jedes Eckpunkts
geschrieben. Dadurch lässt sich beispielsweise eine
Triebwerksfläche unabhängig von der normalen Schattierung
heller darstellen. Das ist keine eigene dynamische Lichtquelle
und kein moderner Bloom-Filter.

Ein vier Byte langer Befehl (zwei Byte Opcode, zwei Byte Index)
genügt, um die nächste passende Texturfläche statt mit ihrer
gewöhnlichen Schattierung mit dem Triebwerkswert zu beleuchten.
Für G = 0,2 + 0,8 · r ergibt sich beim lokalen Spieler für
r = 0, 0,5 und 1 idealisiert G = 0,2, 0,6 und 1. Bei anderen
Physikobjekten ist r der Geschwindigkeitsbetrag geteilt durch
50. Die Abbildung ist keine Messung der Pixelfarbe; die
Festkommarechnung rundet und der Quelltext begrenzt den Wert
hier nicht zusätzlich. Das Triebwerk kann in einem dunklen
Gang hell aussehen, ohne dass GLOW selbst den Gang beleuchtet.

![Drei schematische Triebwerkshelligkeiten bei 0, 50 und 100 Prozent Schub](figures/d1-glow-thrust.svg)

![Ausstehender GLOW-Index, bedingter Zugriff und beide SORTNORM-Reihenfolgen](figures/d1-glow-pending-state.svg)

### Wann wird der Index tatsächlich verwendet?

Beim Eintritt in den normalen Interpreter steht der interne
32-Bit-Index auf −1 (aus). Ist der übergebene Glow-Zeiger NULL,
wird GLOW ignoriert. Andernfalls speichert der Interpreter
den unsigned 16-Bit-Operanden. Achtung: 0xffff ist deshalb
65.535, **nicht** der interne −1-Sentinel.

Nur wenn TMAPPOLY der Kamera zugewandt ist, wird der
ausstehende Index benutzt und dann zurückgesetzt. Bei
einer abgewandten Fläche bleibt er für später erhalten.
FLATPOLY, RODBM und Punktdefinitionen verbrauchen ihn nicht.
Ein weiteres GLOW überschreibt ihn; EOF darf ihn ungenutzt
zurücklassen. Jeder neue unabhängige normale Aufruf
initialisiert den Zustand erneut, eine SUBCALL-Unterliste
teilt ihn dagegen mit dem Aufrufer.

Der Objektaufrufer übergibt die Adresse genau eines
Beleuchtungswerts. Daher ist nur Index 0 bei einem tatsächlichen
Glow-Zugriff gültig. Der Validator betrachtet konservativ
die skalare Aufruferart für jedes Modell, auch wenn manche
Modelle womöglich nur ohne Glow-Zeiger gezeichnet werden.
Eine geometrisch unmögliche Blickrichtung kann er noch
nicht ausschließen.

### Drei Zustände reichen

Wir unterscheiden lediglich N (aus), Z (Index null),
B (Index ungleich null). E bezeichnet einen möglichen
Fehler. Jeder Befehlsabschnitt beschreibt für jede der
drei Eingangsarten eine Menge möglicher Ausgänge.

| Operation | N | Z | B |
|---|---|---|---|
| GLOW 0 | Z | Z | Z |
| GLOW ≠ 0 | B | B | B |
| TMAPPOLY | N | N oder Z | B oder E |
| Andere hier betrachtete Nicht-Aufrufbefehle | N | Z | B |

Ein Fehler bleibt ein Fehler. Eine spätere Zuweisung
kann einen bereits möglichen fehlerhaften Zugriff nicht
ungeschehen machen. Zwei Abschnitte werden wie Relationen
hintereinander zusammengesetzt. Bei SORTNORM müssen wir
A → B und B → A getrennt komponieren, bevor wir die
Ausgangsmengen vereinigen. Die Zeichnung oben entspricht
genau einem C89-Grenzfall. Auch derselbe zweimal aufgerufene
Kindabschnitt kann beim zweiten Aufruf den vom ersten
hinterlassenen Index lesen.

Die Prüfung startet für jeden unabhängigen Einstieg mit N.
Sie lehnt nur ab, wenn E erreichbar ist; ein am Ende
ungenutzter ungültiger Index ist erlaubt. Die drei kleinen
Bitmasken passen in die bestehende Eintragstabelle. Bei
32-Bit-long und üblicher Ausrichtung steigt der feste
Heap-Bedarf um 1024 Bytes auf 13156 Bytes. Kein weiterer
Lesedurchlauf, lediglich zwei zusätzliche gelesene Bytes
pro erreichbarem GLOW-Befehl.

### Originaldaten und Prüfergebnisse

In der Registered-1.5-PIG finden wir sechs GLOW-Befehle
in drei Modellen, alle mit Operand null. Bei konservativer
Betrachtung von Blickrichtung und Aufrufreihenfolge können
drei Gesamteinstiege und vier deklarierte Untermodelleinstiege
am Ende noch den gültigen Index null gespeichert haben.
Bei jedem der sechs Befehle wurde der Operand einzeln auf
0, 1, 32767, 32768 und 65535 geändert. Alle 24 nichtnull
Mutationen führen zu einem potenziell fehlerhaften Lesezugriff;
alle sechs Originalwerte bleiben gültig.

| Prüfung | akzeptiert | abgelehnt | gesamt |
|---|---:|---:|---:|
| Synthetische Modellmutationen | 151 | 356 | 507 |
| Erzeugte Graphen und gezielte GLOW-Fälle | 205 | 164 | 369 |
| Alle sechs Referenz-GLOW-Operanden | 6 | 24 | 30 |
| Registered-1.5-Mutationsmatrix | 763 | 1750 | 2513 |

1132 C89/UBSan-Prüfungen bestanden (vorher 1007).
350 kleine erzeugte Graphen mit festem Seed wurden zusätzlich
direkt mit konkreten Operanden, allen SORT-Reihenfolgen und
beiden möglichen Sichtbarkeitsentscheidungen ausgewertet.
Alle 78 Originalmodelle bestehen; vier zuvor akzeptierte
Fälle der allgemeinen Referenzmatrix werden zusätzlich
abgelehnt. Fünf Fingerprint-Vorkommen und unveränderte
Archiv-SHA-256. Frühere synthetische Regressionen bestanden.
Die Abbildung wurde gerendert und visuell geprüft.

[Originaler GLOW- und Texturhandler](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L299-L362) ·
[Originale Glow-Berechnung und Aufrufer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L613-L674) ·
[Formatreferenz](../file-formats/D1_PIG_METADATA.md) ·
[Reproduktion](../../modern/tools/README.md).

Als Nächstes ist der andersartige Morph-Interpreter an der
Reihe: Welche Objekte werden tatsächlich gemorpht und
welche ihrer separaten Einstiegspunkte und Punktlisten sind
dabei aktiv? Erst nach der Klärung können wir die spezifischen
200-Punkte-Grenzen und zusätzlichen Lesezugriffe bewerten.
LOD, alternative Texturlisten, Netzpfad, Geometrie und
Cache-Lebensdauer bleiben offen. Kein Originalspiel-Lauf,
Plattform-Build oder vollständiger privater
Savegame-Durchlauf in diesem Schritt.



## [PR #151](https://github.com/ixylon88/DescentMaster-Revival/pull/151) — Morphing: ein eigener Punktvorrat und die tatsächlichen Kandidaten (2026-12-15)

### Wie ein Roboter Gestalt annimmt

Ein normaler Polygonzugriff dreht die fest gespeicherten
Modellpunkte in den Betrachtungsraum. Bei der Materialisierung
werden stattdessen alternative Punkte pro Objekt vorgehalten.
Die Engine hat fünf Morph-Slots, je 200 Punkte mit
Geschwindigkeitsvektoren und Restzeiten. Beginnt ein Morph,
wird die Hauptform aus einer kleinen Begrenzungsbox entfaltet.
Erst nach Abschluss einer Teilform starten deren Kinder aus
ihrem lokalen Ursprung. Fertige Teile bleiben sichtbar.

In idealisierter kontinuierlicher Schreibweise, bei Zielpunkt
p, Startpunkt q und Rate v = 3 Einheiten/s:

```text
d = |p − q|
T = d / v
x(t) = q + min(1, t/T) · (p − q)     für d > 0
x(t) = p                             für d = 0
```

Das Original verwendet approximierte Normierung und
16.16-Festkommaarithmetik, integriert pro Frame und setzt
den Punkt bei Ablauf des Timers exakt auf den Zielwert.
Nach Abschluss der gesamten Hierarchie werden normale
Steuerung, Bewegung, Physik und Rendering wiederhergestellt.
Sogar beim Speichern beendet die Engine den Morph-Vorgang
vor dem Schreiben der Objekttabelle (bei fehlenden
Morph-Daten wird das Objekt zur Entfernung markiert).
Die PIG-Modellbefehle bleiben unverändert.

![Vom PIG über die Robotertabelle und Levelmasken zu belegten Morph-Kandidaten und den UV-Ausnahmen](figures/d1-morph-eligibility.svg)

Der Unterschied ist für unsere C89-Prüfung entscheidend:
Die normale Tabelle umfasst 1000 transformierte Punkte.
Die Morph-Punktquelle umfasst nur 200. Bei der PIG-weiten
Inventur hatten wir acht Punktbereiche oberhalb dieser
Grenze gefunden. Eine pauschale Einschränkung auf 200
würde also gültige normale Modelle verwerfen.

Wir können diese Fälle präziser einordnen: Roboterfabriken
wählen Roboter-IDs aus der 32-Bit-Maske ihrer Leveldatensätze,
der Endgegner aus einer vorgegebenen Tabelle. Die Robotertabelle
ordnet jede dieser IDs dem Polygonmodell zu. Von den 78
Modellen der Registered-1.5-PIG gehören 24 zu den 24
Roboterdefinitionen. In zwei zugehörigen HOGs mit 30
unterschiedlichen RDLs und 79 Fabrikdatensätzen sind 18
Robotertypen durch die Masken belegt; die 13 Typen der
Boss-Tabelle sind darin enthalten. Das sind mögliche
Materialisierungen, keine im Spiel beobachteten Ereignisse.
Auch die sechs weiteren Robotermodelle bleiben für eigene
Level konservative Kandidaten.

| Eigenschaft | Alle Modelle | Roboter | Fabrik-/Boss-Kandidaten |
|---|---:|---:|---:|
| Modelle | 78 | 24 | 18 |
| Separate Einstiege | 187 | 124 | 94 |
| Größtes exklusives Punktende | 407 | 160 | 142 |
| Punktbereiche über 200 | 8 | 0 | 0 |
| Textur-Fächer (eindeutige Befehle) | 1808 | 667 | 525 |
| Unbenutzte UV-Nachlesefälle jenseits des Modellendes | 18 | 5 | 4 |

Die acht großen Punktbereiche gehören alle zu fünf
Nicht-Robotermodellen (40, 42, 43, 44, 45).
Alle 187 separaten Einstiege starten mit einer
Punktdefinition; keine weiteren Definitionen oder SUBCALL
sind von diesen Einstiegen erreichbar. Alle Parent-Bäume
sind gewurzelt, alle Punktbereiche innerhalb eines
Modells disjunkt. Der Morph-Interpreter ersetzt die
Punktdefinitionen sowie die zwei Polygonhandler. Er liest
alternative Punkte ab dem Startindex des **aufrufenden**
Untermodells, schreibt aber ab dem Zielindex der jeweiligen
Definition. Die anderen Handler bleiben geteilt.
Bei den Robotereinstiegen werden weder GLOW noch RODBM
erreicht.

### Ein historischer unnötiger Lesezugriff

Beim Morph-Rendering wird ein Vieleck als Dreiecksfächer
gezeichnet: (0,1,2), (0,2,3), … mit insgesamt n−2
Dreiecken. Die alte Schleife liest nach jeder Iteration
den nächsten Index und bei Texturflächen das nächste U/V-Paar,
auch nach dem letzten gezeichneten Dreieck. Drei-Eck-Polygone
haben einen eigenen Pfad ohne diesen Nachlesevorgang.
Das letzte U/V-Paar liegt ab Befehlsende; es werden acht
Bytes gelesen, obwohl sie für diesen Fächer nicht mehr
verwendet werden. Bei vier der 18 belegten möglichen
Spawnmodelle (14, 18, 24, 34) reicht der Zugriff bis zu
vier Bytes über das logische Modellende. Bei allen Roboter-
modellen kommt Modell 7 hinzu. Das Original reserviert
genau die deklarierte Modellgröße; mögliche Heap-Polster
sind keine zugesicherten Formatbytes. Dass dieser Lesezugriff
existiert, beweist weder einen beobachteten Absturz noch
eine fehlerhafte Originaltextur.

Für eine unabhängige sichere Implementierung lässt man die
letzte unnötige Fortschaltung aus. Unsere Formatprüfung
soll deswegen nicht die echten Originalmodelle ablehnen.
Die Untersuchung führt noch keine neue C89-Sperre ein.
Als nächstes werden die spezifischen Morph-Quellbereiche,
Parent-Hierarchie und Instanzgrenzen kandidatenspezifisch
bewertet, ohne die normalen Modelle auf 200 Punkte zu
beschränken.

51 synthetische Prüfungen, fünf Fingerprint-Übereinstimmungen,
unverändertes Archiv. Die bisherigen Polygon-, Objektbitmap-
und Wandbitmap-Inspector-Selbsttests bestanden. Beide SVGs
wurden gerendert und visuell geprüft. Keine Originalassets,
kein Spiel-Lauf, kein Plattform-Build und keine Änderung am
Editor oder C89-Kern.

[Morph-Implementierung](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C) ·
[Alternative Interpreterhandler](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L708-L989) ·
[Robotermaterialisierung](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L719-L774) ·
[Boss-Tabelle](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L399-L401) ·
[Formatreferenz](../file-formats/D1_PIG_METADATA.md) ·
[Reproduktion](../../modern/tools/README.md).



## [PR #152](https://github.com/ixylon88/DescentMaster-Revival/pull/152) — C89: Morph-Punktquelle und Instanzstack (2026-12-15)

Der wichtigste Unterschied zum normalen Polygoninterpreter ist
jetzt im Validator verankert: Nicht jedes Polygonmodell ist ein
Morph-Modell. Alle **deklarierten Roboter** aus der Robotertabelle
sind Kandidaten, auch solche ohne Geschütze oder solche, die in
den 30 untersuchten Originalleveln nicht materialisiert werden.
Ein eigenes Level kann sie über seine Fabrikmaske auswählen.
Die PIG-Werte der normalen Modelle bleiben auf den bisherigen
1000-Punkte-Rahmen geprüft, nicht auf 200 beschränkt.

### Zwei verschiedene Punktebereiche

![Initialisierter Morph-Quellbereich, spätere Definitionen und Zusammenrechnung des Instanzstacks](figures/d1-morph-validation.svg)

Jeder Untermodell-Einstieg muss mit einer nichtleeren
Punktdefinition beginnen. Sie reserviert in der Morph-Quelle
einen Bereich [b, b+n). Die physische Kapazität ist 200,
also b+n ≤ 200; das Original enthält eine strengere Debug-
Assertion b+n < 200. Unsere Prüfung verwendet ausdrücklich
die physische Grenze und akzeptiert den exklusiven Endwert
200. Die Bereiche der Untermodelle dürfen sich nicht
überschneiden, denn fertige Untermodelle bleiben beim
Materialisieren der Kinder sichtbar.

Die Besonderheit lautet: Alle Punktdefinitionen, die während
eines Morph-Interpreter-Aufrufs erreicht werden, lesen ab
dem **Startpunkt b des aufrufenden Untermodells**, nicht ab
dem Zielindex der jeweiligen Definition. Sie dürfen andere
transformierte Zielpunkte definieren, sogar solche nahe
Index 999. Aber sie dürfen nicht mehr alternative Punkte
lesen, als der Einstieg initialisiert hat. Im obigen
schematischen Beispiel sind vier Quellpunkte initialisiert:
Eine spätere Definition von drei Punkten ist möglich, eine
von fünf nicht, obwohl ihr Zugriff physisch noch in der
Tabelle läge. Fremde Teildaten können zu diesem Zeitpunkt
noch uninitialisiert sein.

Wir führen dafür eine weitere skalare Zusammenfassung M ein:

```text
M = max(Anzahl aller erreichbaren Punktdefinitionen)
M ≤ n
```

Statt jeden Aufruf einzeln auszuführen, übernehmen wir die
bereits vorhandene Tabellenstruktur. Bei aufgerufenen Listen
und Fortsetzungen wird das jeweilige Maximum einbezogen,
auch bei beiden SORT-Zweigen oder mehrfach benutzten
Unterlisten. Werte über 200 werden auf 201 gesättigt, weil
mehr als 200 Punkte niemals in eine erlaubte Morph-Quelle
passen. Ein Byte je Eintrag genügt und passt auf den
betrachteten ABIs in die bestehende Strukturauffüllung.
Der geschätzte feste Heap-Bedarf bleibt bei 13156 Bytes auf
der üblichen 32-Bit-long-Ausrichtung, ohne zusätzliche
Heap-Allokation. Ein kleiner 25-Byte-Bitvektor prüft pro
Modell die disjunkten Quellbereiche. Der Zusatz liest
nur zehn Parent-Bytes pro Kandidat und die kurzen
Einstiegsköpfe erneut; höchstens 1232 logische Bytes für
die Referenz, kein dritter vollständiger Modelldurchlauf.

### Instanzgrenze über zwei Hierarchien

Die Morph-Zeichnung läuft rekursiv durch die sichtbare
Parent-Hierarchie und kann danach im Polygoninterpreter
weitere SUBCALLs ausführen. Die beiden Verschachtelungen
greifen auf denselben fünf Plätze großen Instanzstack zu.
Bei einer Tiefe d im Parent-Baum und maximal I verschachtelten
SUBCALLs muss gelten:

```text
1 + d + I ≤ 5
```

Das erste 1 ist die Instanz des Objekts, jede Parent-Kante
fügt eine weitere hinzu. Bei Objekt → Kind → Enkel plus
zwei SUBCALLs sind genau fünf Kontexte belegt. Ein weiterer
SUBCALL wäre nicht zulässig. Geschwister-Aufrufe geben
vor der Rückkehr ihren Platz wieder frei. Ein SORT-Befehl
legt selbst keinen Instanzkontext an. Der Parent-Baum muss
bis zum Wurzelindex 0 führen; der Parent-Wert der Wurzel
darf auf keinen der deklarierten Knoten zeigen. Ein Zyklus
oder ein verwaister Knoten scheitert. Die frühere normale
Zwei-Kontext-Prüfung für separate Polygonzeichnungen bleibt
unverändert bestehen.

### Prüfergebnisse

| Matrix | akzeptiert | abgelehnt | gesamt |
|---|---:|---:|---:|
| Normale synthetische Polygonfälle | 151 | 356 | 507 |
| Gezielte Morph-Grenzfälle | 31 | 30 | 61 |
| Erzeugte Morph-Programme | 110 | 290 | 400 |
| Gezielte Registered-Referenzmutationen | 419 | 1309 | 1728 |
| Allgemeine Registered-Polygonmutationen | 496 | 2017 | 2513 |

1203 strikte C89/UBSan-Prüfungen bestanden (vorher 1132).
Die 400 erzeugten Programme vergleichen den C89-Validator
mit einem unabhängigen Python-Orakel auf der Grundlage des
vorherigen Validators. Alle 78 Originalmodelle bestehen
weiterhin, fünf identische Fingerprint-Vorkommen und
unverändertes Referenzarchiv. Die allgemeine Matrix weist
267 zuvor akzeptierte, jetzt abgelehnte Mutationen auf.
Auch die historischen synthetischen Regressionsmatrizen
für Objektbitmap, Eclip, RLE, Bitmap- und Soundverzeichnisse
und aktive Sounds stimmen unverändert. Die Abbildung ist
gerendert und visuell geprüft.

Die historischen UV-Nachlesefälle aus PR #151 bleiben
ausdrücklich zulässig. Wir prüfen tatsächlich initialisierte
Quellen und belegte Instanzplätze, nicht erfundene Padding-
Bytes hinter dem letzten Fächer. Die alte synthetische
Roboter-Vorlage mit leerem EOF-Modell wurde durch gültige
kleine künstliche Untermodelle ersetzt; reine Normalmodell-
Tests benötigen keine Roboterdefinition. Die früheren
Annahmen für unbenutzte Zero-Gun-Modellreferenzen und
nur von der Geschützlogik nicht erreichte Parent-Zyklen
sind bewusst verschärft.

[Morph-Quellbereiche](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L172-L274) ·
[Alternative Punktdefinitionen](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INTERP.ASM#L710-L737) ·
[Morph-Zeichnung der Hierarchie](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L455-L569) ·
[Instanzstack](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/INSTANCE.ASM#L65-L125) ·
[Formatreferenz](../file-formats/D1_PIG_METADATA.md) ·
[Reproduktion](../../modern/tools/README.md).

Kein Originalspiel-Test, kein Plattform-Build und keine
Änderung am Writer. Nächster Abschnitt: LOD/Simpler-Model-
Verweise und alternative Texturlisten im tatsächlichen
Aufruferkontext; außerdem bleiben Demo-/Netzpfad, Geometrie
und Cache-Lebensdauer offen. #54 bleibt geöffnet.


**CI-Nachtrag zu PR #152:** Der erste Linux-Integrationstest
scheiterte, da seine künstliche PIG 24 Roboter auf ein
Modell mit bloßem EOF verwies. Genau das weist die neue
Morph-Prüfung zu Recht ab. Die Testdaten enthalten nun
gültige synthetische Punktdefinitionen, disjunkte Bereiche
und einen Parent-Baum. Beim Test des gespeicherten
Modellwechsels wird ein vierter tatsächlich vorhandener
Untermodell-Einstieg freigegeben. Zwei zusätzliche
Negativfälle verifizieren, dass eine ungültige Punktdefinition
und eine auf sich selbst verweisende Wurzel als PIG-Ressourcenfehler
zurückgewiesen werden, ohne die Eingaben zu ändern. Der zuvor
rote vollständige GCC/C89-Core-Testschritt lief lokal anschließend
mit Exitcode 0 durch. Die Validierungsregeln des Kerns blieben
unverändert. [Reproduktion](../../modern/tools/README.md).


## PR #153 – LOD: Weniger Details, abhängig von der Blicktiefe

[PR #153](https://github.com/ixylon88/DescentMaster-Revival/pull/153)
· [Technische Formatdetails](../file-formats/D1_PIG_METADATA.md)
· [Reproduzierbares Werkzeug](../../modern/tools/README.md)

LOD steht für *Level of Detail*. Modelle werden im PIG nicht
durch einen neuen Vereinfachungsalgorithmus während des Spiels
erzeugt: Die vorbereiteten Varianten sind bereits vorhanden.
Ein Byte im Deskriptor verweist auf das nächste Modell
(Zielindex + 1, Null bedeutet Ende). Die Engine kann sich
dadurch mehrere Stufen Arbeit sparen, ohne das Spielobjekt
selbst auszutauschen.

### Die Mathematik hinter dem Wechsel

Aus der relativen Position p−e und dem vorwärts gerichteten,
bereits skalierten Matrixvektor f ergibt sich die Sichttiefe

$
\tilde z=(p-e)\cdot f.
$

Bei normalen, nicht überlaufenden 16.16-Rohwerten werden die
drei Produkte zunächst als 64-Bit-Summe zusammengefasst
und erst danach um 16 Bits verschoben. Das unterscheidet sich
vom euklidischen Abstand: Ein seitlicher Versatz muss die
Tiefe nicht verändern. Die Ansichtsmatrix kann auch Zoom-
und Aspekt-Skalierung enthalten.

Ist die Teilmodellmaske Null, prüft die Engine am aktuellen
Modell mit Radius r:

$
\tilde z > k\,s\,r,\qquad k=1,2,3,\dots
$

s ist die Detailstufe (2, 4, 8, 16 oder 50; Initialwert 5),
k beginnt bei jedem Zeichnen wieder bei 1. Bei Gleichheit
bleibt das aktuelle Modell erhalten. Bei Erfolg wechselt
die lokale Modellreferenz, und **der Radius des jetzt
gewählten Modells** gilt für die nächste Schwelle. Bei
Trümmern mit gesetzter Teilmodellmaske bleibt dagegen das
ursprüngliche Modell erhalten.

![Sichttiefe, tatsächliche Modellkette und alternative Texturlisten](figures/d1-lod-selection.svg)

Die abgebildete Kette 46 → 47 → 48 stammt aus der
fingerprint-geprüften Registered-PIG. Bei s=8 sind die
exakten Rohwert-Schwellen 931704 und 1863232; das entspricht
rund 14,2167 und 28,4307 Welteinheiten skalierten z-Abstands.
Es wird also beim Überschreiten der jeweiligen Grenze
gewechselt, nicht schon beim Erreichen.

Weitere interessante Konsequenz: Wäre die nächste
Schwelle kleiner als oder gleich der vorherigen, würde
die mittlere Stufe beim Überschreiten direkt übersprungen.
Formal gilt für das Erreichen der Stufe j:

$
\tilde z>\max_{1\leq i\leq j} T_i.
$

In der Referenz tritt dieser Fall nicht auf. Er ist
mathematisch aber zulässig; wir dürfen ihn nicht mit einem
beschädigten Modell verwechseln.

### Was bleibt, was ändert sich?

Das Objekt behält primäre Modell-ID, Größe und Winkel.
Nur die Zeichnung verwendet eine andere Polygonliste.
Alle Modelle werden beim Laden der PIG mit eigener
Payload eingelesen; LOD löst kein Nachladen von
Polygonmodellen aus. Texturen sind davon getrennt:
Normalerweise lädt die Zeichnung die Texturliste des
gewählten Modells.

Eine Ausnahme ist eine bereits vom Aufrufer befüllte
Ersatzliste: Bei einem Objekt-Override gibt es zehn
physische Elemente, aber nur so viele initialisierte
Einträge wie das ursprüngliche Modell Texturen hat.
Verlangt ein späteres LOD mehr Elemente, liest es einen
nicht initialisierten Eintrag. Der Multiplayer-Pfad hat
stattdessen sechs Elemente für die Schiffstexturen.
Das ist also nicht nur eine Frage physischer Kapazität,
sondern auch der Initialisierung – ähnlich wie vorhin
bei der Morph-Punktliste.

Der innere Teil einer Polygonwaffe wird separat in
Nähe des Betrachters gezeichnet. Hier wird der schnelle
räumliche Abstand mit zwei mal Detailfaktor verglichen,
und zwar strikt kleiner. Auch dieser Aufruf hat einen
eigenen LOD-Durchlauf. Override-, Netzwerk- und
Waffen-Zustände dürfen deshalb nicht durch eine einzige
globale Texturregel vermischt werden.

### Was zeigen die Originaldaten?

| Beobachtung | Ergebnis |
|---|---:|
| Modell-Deskriptoren | 78 |
| LOD-Verweise | 24 |
| Maximale Kettenlänge | 3 Modelle |
| Maximale Ketten mit exakt drei Modellen | 4 |
| Übergänge mit kleinerer Modell-Payload | 24 |
| Übergänge mit größerem Radius | 14 |
| Übergänge mit anderer Teilmodellzahl | 13 |
| Texturzahl sinkt / bleibt / wächst | 8 / 16 / 0 |
| Override-Grenzverletzungen in Referenz | 0 |
| Größte Schwelle bei Faktor 50 | 22710100 raw |

Weniger Polygonbefehlsdaten bedeuten also keineswegs
einen kleineren Radius! Hätten wir ungeprüft angenommen,
dass der Radius bei jedem Verweis kleiner werden muss,
würden wir 14 gültige Übergänge fälschlich abweisen.

Das Schiff hat die Kette 43 → 44 mit jeweils sechs
Texturen; die initialen Bitmap-IDs stimmen überein.
16 Waffentypen deklarieren Polygonmodelle, acht davon
auch ein separates inneres Modell. Ihre betreffenden
Modelle benötigen keine Texturliste. Nicht alle Bytes
der übrigen Waffen sind Modellverweise (Slot 7 hat
beispielsweise Renderart 0 und zwei Nullbytes).

34 synthetische Prüfungen bestanden, fünf identische
Fingerprint-Vorkommen, unverändertes privates Archiv.
Die älteren Bitmap-/Polygon-/Morph-Selbsttests liefen
ebenfalls erfolgreich. Das Diagramm wurde gerendert und
visuell kontrolliert. Es zeigt nur numerische Metadaten,
keine Originalgeometrie.

Quellen (gepinnt):
[Modellauswahl](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L527-L607),
[Sichttiefe](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/POINTS.ASM#L311-L338),
[Matrixskalierung](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/MATRIX.ASM#L103-L142),
[Detailstufen](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L420-L455),
[Aufrufer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L674),
[Netzwerk](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTI.C#L1909-L1936),
[Save-Restore](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L934-L954).
Weitere Quellen samt Blobs in der Werkzeuganleitung.

**Nächster Schritt:** C89-Grenzen für LOD-Verweise,
zyklusfreie Ketten und überlaufsichere Schwellwerte.
Die aufruferspezifischen Texturgrenzen folgen getrennt.
Der größte Faktor 50 und die tatsächliche Stufennummer
müssen bei der Prüfung gemeinsam berücksichtigt werden.
Kein neuer C89-Gate, kein Spieltest oder Plattform-Build
in diesem Forschungs-PR. #54 bleibt offen.


## PR #154 – C89: LOD-Ketten und überlaufsichere Schwellen

[PR #154](https://github.com/ixylon88/DescentMaster-Revival/pull/154) ·
[Formatreferenz](../file-formats/D1_PIG_METADATA.md) ·
[Reproduktion](../../modern/tools/README.md)

Aus der Untersuchung in #153 machen wir jetzt eine
kleine und unabhängige C89-Sicherheitsprüfung. Der
Polygon-Datenstrom bleibt unverändert. Geprüft wird
vor allem, ob die Engine beim Wechsel der Detailstufe
innerhalb der deklarierten Modelle bleibt und ihre
Schwelle überhaupt darstellen kann.

### Das Problem liegt manchmal erst in der dritten Stufe

Die größte mögliche Detailstufe hat Faktor 50. Bei
einer angenommenen Kette A → B → C → D und dem Radius
von C = 14316558 (16.16-Rohwert) hängt der Schwellwert
davon ab, *wo wir anfangen*:

| Startmodell | Stufe k bei C | k · 50 · 14316558 |
|---|---:|---:|
| C | 1 | 715827900 |
| B | 2 | 1431655800 |
| A | 3 | 2147483700 |

Die letzte Zahl ist um 53 größer als das Maximum
einer vorzeichenbehafteten 32-Bit-Ganzzahl (2147483647).
Nur die Verweise einzeln zu prüfen genügt also nicht.

![Dritte Stufe, sichere Division und begrenzte Ketten](figures/d1-lod-validation.svg)

Wir berechnen nicht das potenziell überlaufende Produkt,
sondern lösen die Ungleichung im nichtnegativen
Radiusbereich nach k auf:

$$
k\cdot 50\cdot r\leq 2^{31}-1
\quad\Longrightarrow\quad
k\leq\left\lfloor\frac{2^{31}-1}{50r}\right\rfloor.
$$

Bei r > 0 werden zwei Ganzzahldivisionen durchgeführt.
Da maximal 85 Modelle vorhanden sein können, genügt
ein auf 84 begrenzter Stufenwert. Bei r = 0 ist jede
mögliche Stufe zulässig; ein negativer aktiver Radius
liegt außerhalb unseres bewusst gewählten Prüfbereichs.
Ein terminales Modell (Link Null) verwendet seinen Radius
nicht für LOD; dessen andere Verwendungen sind separat
zu untersuchen.

Somit reichen genau zwei temporäre Bytes je Modell:
ein Link und eine maximal zulässige Stufennummer.
Für jede mögliche Start-ID gehen wir die Kette ab. Immer
wenn ein Verweis vorhanden ist, müssen Ziel und Stufe
innerhalb ihrer Grenzen liegen. Existieren N Modelle,
kann eine endende Kette höchstens N−1 Verweise enthalten.
Ein weiterer Verweis erfordert eine Wiederholung – ein
Zyklus. Das funktioniert auch bei Radius Null und ohne
rekursiven Aufruf oder zusätzliche Besuchsliste.

Beispiel-Grenzwerte aus den Tests:

| Stufe k | Größter zulässiger positiver Radius (raw) |
|---|---:|
| 1 | 42949672 |
| 2 | 21474836 |
| 84 | 511305 |

Jeweils genau ein Rohwert darüber muss scheitern.
Größere Modellradien in späteren Stufen und linksläufige
Modell-IDs sind **nicht** verboten, solange der jeweilige
Grenzwert und die Kettenstruktur eingehalten werden.
Auch wachsende normale Texturlisten bleiben erlaubt.
Die speziellen Aufrufergrenzen des Overrides sind
nicht Gegenstand dieses Gates.

Die 170 Bytes für beide Tabellen leben nur während
der Metadatenprüfung. Zusätzlich wächst der vorhandene
Deskriptor-Puffer um fünf Bytes. Kein neuer Heap-Bedarf
und kein zusätzlicher Deskriptor-Durchlauf. In der Referenz
lesen wir 390 zusätzliche logische Bytes; das ist kein
gemessener Festplatten-I/O-Wert.

### Prüfergebnisse

1265 strikte C89/UBSan-Prüfungen bestanden (1203 zuvor).
Zum unabhängigen Vergleich ermittelt Python die längste
Vorgängerkette eines Knotens in topologischer Reihenfolge
und multipliziert beliebig große Ganzzahlen, statt die
C89-Implementierung nachzubilden.

| Matrix | Akzeptiert | Abgelehnt | Gesamt |
|---|---:|---:|---:|
| Synthetische LOD-Ketten | 195 | 288 | 483 |
| Synthetische Polygonregression | 151 | 356 | 507 |
| Gezielte Registered-LOD-Mutationen | 784 | 409 | 1193 |
| Allgemeine Registered-Polygonmutationen | 496 | 2017 | 2513 |

Alle 4696 Vergleiche stimmen mit dem Orakel überein;
Ausgabe akzeptierter Fälle unverändert. Alle 78
Originalmodelle bestehen, fünf identische Fingerprint-
Vorkommen und unverändertes Referenzarchiv. Die allgemeine
Polygonmatrix ist mit 496/2017 identisch zu #152.

Auch die integrierte Ressourcendiagnose erhielt sechs
neue Fälle: zwei gültig, vier als PIG-Metadatenfehler
abgewiesen, ohne Eingabebytes zu verändern.
Alle 15 Gruppen ihrer synthetischen Streaming-Tests liefen
erfolgreich.

Quellen: [Modell-Deskriptor](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.H#L142-L161) ·
[LOD-Schleife](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L537-L555) ·
[Detailfaktor](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L423-L448) ·
[Benutzerdefinierter Faktor](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L515-L528).
Abbildung gerendert und visuell kontrolliert. Kein
Spieltest, kein lokaler DOS/Windows-Plattformbuild, kein
Writer-Eingriff. #54 bleibt offen.

**Nächstes Forschungspaket:** Kontextabhängige
Textur-Ersatzlisten beim gespeicherten Modell,
danach die inneren Waffenmodelle und optionalen
Netzwerkpfade.

<a name="pr-155"></a>

## PR #155 – C89: Textur-Override und Teilmodellmaske

[PR #155](https://github.com/ixylon88/DescentMaster-Revival/pull/155) ·
[Formatreferenz](../file-formats/D1_OVERRIDE_VALIDATION.md) ·
[Reproduktion](../../modern/tools/D1_OVERRIDE_VALIDATION.md)

Ein Detail aus der LOD-Forschung betrifft nicht das Modell
selbst, sondern die Liste, die der Aufrufer ihm übergibt.
Bei einem Texture Override besitzt der Aufrufer zehn
Bitmap-Index-Plätze, aber er befüllt davon nur so viele,
wie das **Startmodell** benötigt. Modell B darf normalerweise
eine andere Anzahl eigener Texturen besitzen als Modell A.
Wird jedoch dessen Ersatzliste verwendet, könnte B auf einen
Platz zugreifen, den A überhaupt nicht initialisiert hat.

![Ersatztexturen: initialisierte Einträge, Ganz- und Teilmodell](figures/d1-override-list-validation.svg)

Im synthetischen Beispiel braucht A drei Texturen und
B fünf. Bei der normalen Liste ist das erlaubt. Bei einem
Ganzmodell-Override dürfte B dagegen die Plätze 3 und 4
lesen: sie sind zwar physisch vorhanden, aber nicht
initialisiert. Bei einer gültigen Teilmodellmaske wird
LOD umgangen, sodass nur das aktuelle Modell berücksichtigt
werden muss. Null ist eine gültige Textur-ID; erst −1
bedeutet „kein Override“.

Sei n die Anzahl der deklarierten Teilmodelle und p der
vorzeichenlos interpretierte 32-Bit-Rohwert der Maske.
Wir verlangen unabhängig vom Override:

$$
0\leq p < 2^n,\qquad 1\leq n\leq 10.
$$

Sei c(m) die Texturanzahl des Startmodells m und S(m)
die Menge aus m und allen Nachfolgern seiner bereits
geprüften LOD-Kette. Beim aktiven Override gilt:

- Teilmodell (p ungleich Null): c(m) <= 10.
- Ganzmodell (p = 0): c(m) <= 10 und
  max(c(j) für j in S(m)) <= c(m).

Die zweite Bedingung betrachtet konservativ alle Ketten-
nachfolger, unabhängig vom aktuellen Blickpunkt. Die normale
Modellliste bleibt von dieser speziellen Grenze unberührt.
Das ist keine globale Forderung nach abnehmenden Texturlisten.

Der C89-Kern speichert zwei Bits in einem Byte je Modell
für die beiden Aufruferfälle. Er verwendet dafür die schon
vorhandene Deskriptor- und LOD-Schleife; 85 zusätzliche
temporäre Bytes und 85 logische Metadatenbytes je Instanz,
kein neuer Heap oder zusätzlicher Asset-Lesevorgang.
Die Bitmap-ID stammt aus der bereits geprüften Textures-
Tabelle und den zugehörigen Eclip- und Low-Memory-Kandidaten.
In der Referenz sind das zusammen 765 bzw. 592 verschiedene
Bitmap-Kandidaten, alle mit 64 x 64 Pixeln und gültiger ID.
Die Anzahl sagt nichts über die tatsächlich gezeichneten
Flächen oder Cache-Lebenszeiten aus.

#### Prüfungen

Die aus dem vorherigen Arbeitsstand wiederhergestellte
Implementierung wurde erneut lokal kompiliert und getestet.
1282 PIG-Prüfungen und 64 Ressourcenprüfungen in C89/UBSan
(gegenüber 1265 und 52 zuvor), keine Fehler. Das Python-
Orakel kombiniert den alten Validator mit einem unabhängig
formulierten Mengen-/Maskenprädikat.

| Matrix | Akzeptiert | Abgelehnt | Gesamt |
|---|---:|---:|---:|
| Synthetische Objektdatensätze | 3192 | 9038 | 12230 |
| Referenz-Objektdatensätze | 8593 | 15203 | 23796 |

Alle 36026 Vergleiche stimmen überein. Fünf passende PIG-
Vorkommen, 78 Modelle erlauben beide Override-Modi.
Von 1769 Objektplätzen in 15 unterschiedlichen, direkt
zur passenden Installation zugeordneten In-Level-Spielständen
sind 661 aktive Polygon-Objekte; alle bestehen, alle haben
Maske Null, neun verwenden eine Ersatztextur. Das ist eine
isolierte Objektprüfung, kein vollständiger Spielstandtest.
Die 12 neuen integrierten Fälle und alle 16 Gruppen der
Streaming-Selbsttests bestehen; Originalarchiv unverändert.
14 Python-Selbsttests des bisherigen Modellinspectors
bestehen ebenfalls. Abbildung gerendert und kontrolliert.

Quellen: [ursprünglicher Override-Aufrufer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L674) ·
[LOD und Teilmodellzeichnung](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L527-L607).
Kein Spieltest, kein lokaler Plattformbuild, keine
Schreibfreigabe. Die CI wird getrennt geprüft.
Nächster Schritt: innere Waffenmodelle, insbesondere der
tatsächlich gespeicherte Typ und Renderer sowie ihr eigener
LOD-/Teilmodell-Kontext. Modellwechsel, Netzwerk, numerische
Geometrie und Cache-Lebensdauer bleiben separat. #54 offen.

<a name="pr-156"></a>

## PR #156 – Inneres Waffenmodell: dieselbe Maske, andere Wurzelmenge

[PR #156](https://github.com/ixylon88/DescentMaster-Revival/pull/156) ·
[Formatreferenz](../file-formats/D1_INNER_WEAPON_VALIDATION.md) ·
[Reproduktion](../../modern/tools/D1_INNER_WEAPON_VALIDATION.md)

Das äußere Modell einer Waffe steht im gespeicherten
Objekt. Das optionale innere Modell stammt dagegen aus der
Waffendefinition. Der Zeichner kann bei geringem Abstand
beide nacheinander darstellen. Dabei übergibt er dieselbe
Teilmodellmaske und dieselben Winkel. Ein gültiger Index
für das äußere Modell ist also noch nicht notwendigerweise
ein gültiger Index für das innere.

![Zwei Modellkontexte mit derselben Teilmodellmaske](figures/d1-inner-model-validation.svg)

Seien a und i die Modell-IDs, n(m) die jeweilige Anzahl der
Wurzeln des Modells m und p die gespeicherte Teilmodellmaske.
Für eine mögliche Innenzeichnung gilt zusätzlich zur
äußeren Prüfung:

$$
0\leq i < N,\quad i<85,\quad
1\leq n(i)\leq 10,\quad 0\leq p<2^{n(i)}.
$$

Zusammen lautet die Maskengrenze
$p < 2^{\min(n(a),n(i))}$. Im Bild besitzt A vier und B zwei
Wurzeln. Die Maske p=4 wählt Wurzel 2: 4 < 16 gilt außen,
4 < 4 gilt nicht innen. Bei p=0 werden dagegen beide Modelle
als Ganzmodelle mit jeweils eigener LOD-Kette ausgewählt;
die normalen Texturlisten sind unabhängig. Eine Nichtnullmaske
umgeht die LOD-Auswahl in beiden Zeichnungen.

Die Prüfung folgt dem tatsächlich gespeicherten Objekttyp
und Renderer, nicht allein dem nominalen Waffentyp. Bei
einem Texture Override wird das Innenmodell gar nicht
gezeichnet. Negative innere IDs (nicht nur −1) überspringen
die zweite Zeichnung; Null dagegen ist ein gültiger
Modellindex. Wir betrachten den Nahsicht-Zweig konservativ
als erreichbar, ohne eine bestimmte Kameraposition
vorauszusetzen.

Im C89-Kern genügt dieselbe Teilmodell-Prüffunktion
für beide Aufrufe. Aus der ohnehin gelesenen Waffentabelle
werden 30 weitere Bytes in die Metadaten übernommen;
kein zusätzlicher Asset-Lesevorgang, keine zusätzliche
Heap-Allokation.

### Ergebnisse

| Matrix | Akzeptiert | Abgelehnt | Gesamt |
|---|---:|---:|---:|
| Synthetische Objektprüfungen | 12336 | 43599 | 55935 |
| Referenz-Objektvarianten | 901 | 318 | 1219 |
| Gezielte Referenz-Ressourcenmutationen | 7372 | 5732 | 13104 |
| Summe | 20609 | 49649 | 70258 |

Alle Vergleiche stimmen mit dem unabhängigen Python-Orakel
überein. 4430 zusätzliche Ablehnungen gegenüber #155.
1297 PIG- und 85 Ressourcenprüfungen bestanden.
14 neue integrierte Fälle, alle 17 Streaming-Testgruppen
und 14 Python-Tests bestanden. Die 36026 Vergleiche aus
#155 erneut ohne Abweichung.

Wichtig: Alle 661 Original-Polygonobjekte in 15 zugeordneten
In-Level-Spielständen bestehen zwar, aber nur eines ist ein
Polygon-Waffenobjekt und keines aktiviert das mögliche
Innenmodell. Wir haben somit noch kein positives originales
Innenmodell-Spielstandsbeispiel. Die gezielten synthetischen
Fälle und disponiblen Kopien liefern diesen Testumfang.
Keine vollständige Spielstandprüfung, kein Lauf des
Originalspiels und keine Schreibfreigabe.

Quellen: [OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L674) ·
[POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L532-L607) ·
[WEAPON.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.H#L140-L156) ·
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L948-L954).

**Nächstes Forschungspaket:** spätere Modellwechsel (insbesondere
dying/dead-Referenzen und ihr Masken-/Override-Kontext),
getrennt vom normalen Waffenmodell-Aufbau. Netzwerk,
numerische Geometrie und Cache-Lebensdauer bleiben offen.

<a name="pr-157"></a>

## PR #157 – Modellwechsel bei Explosion und Zerstörung

[PR #157](https://github.com/ixylon88/DescentMaster-Revival/pull/157) ·
[Formatreferenz](../file-formats/D1_MODEL_REPLACEMENT_VALIDATION.md) ·
[Reproduktion](../../modern/tools/D1_MODEL_REPLACEMENT_VALIDATION.md)

Ein Polygonobjekt kann im Laufe seiner Existenz ein anderes Modell
erhalten. Dying bezeichnet die Variante für die Explosion,
Dead dagegen das nach dem Zerstören verbleibende Modell. Beide sind
separate Tabellen mit 85 vorzeichenbehafteten 32-Bit-Indizes.
Der Wert −1 schaltet die jeweilige Ersetzung aus; die Null ist
ein gültiger Modellindex.

![Zwei Modellreferenzen und unterschiedliche Explosionspfade](figures/d1-model-replacements.svg)

Für N deklarierte Modelle prüfen wir die beiden Tabellen D (Dying)
und E (Dead) unabhängig von den gerade gespeicherten Objekten:

$$
0\leq N\leq 85,\qquad
\forall m\in\{0,\ldots,N-1\}:\quad
D[m],E[m]\in\{-1,0,\ldots,N-1\}.
$$

Nicht belegte Quellen sind hier nicht Gegenstand der Prüfung.
Anders als bei LOD wird keine Kette bis zum letzten Glied verfolgt;
Selbstverweise und Zyklen werden daher nicht allein aufgrund ihrer
Graphstruktur abgelehnt.

Der interessante Teil ist der Übergang selbst. Sei m das
Ausgangsmodell, p die Teilmodellmaske, n(d) die Zahl der Teilmodelle
der ausgewählten Explosionsvariante d:

$$
d=\begin{cases}m&D[m]=-1\\D[m]&\text{sonst},\end{cases}
\qquad
p'=\begin{cases}1&n(d)>1\\p&n(d)=1.\end{cases}
$$

Mehrere Teilmodelle führen zur Erzeugung von Trümmerobjekten: jedes
erhält einen eigenen Teilmodell-Bitwert und übernimmt den
Textur-Override des Elternobjekts; das Elternobjekt erhält Maske 1.
Bei nur einem Teilmodell bleibt die vorherige Maske unverändert.
Der nächste Wechsel (falls E[d] vorhanden ist) ändert nur das
Modell und das Destroyed-Flag. Es ist also nicht automatisch
E[m]! Bei einer fehlgeschlagenen Explosionsobjekt-Allokation
kann der direkte Pfad hingegen E[m] einsetzen, ohne p zu ändern.

Im nächsten Schritt muss deshalb die tatsächlich wirksame
Maske zum jeweiligen Zielmodell passen, beispielsweise
$p'<2^{n(E[d])}$ bei vorhandenem E[d]. Eine Nullmaske benutzt
die Ganzmodell- und LOD-Regeln; eine Nichtnullmaske die
Teilmodellregeln. Die Textur-Override-Prüfung benötigt ebenfalls
das tatsächliche Modell. Zusätzlich müssen gespeicherte
Explosionsziele untersucht werden: der Löschhelfer greift sogar
ohne Renderer-Prüfung auf die Polygon-Render-Union zu.

### Ergebnisse

| Vergleichsmatrix | Akzeptiert | Abgelehnt | Gesamt |
|---|---:|---:|---:|
| Synthetische PIG-Varianten | 4068 | 720 | 4788 |
| Referenz-PIG und Mutationen | 191 | 156 | 347 |
| Summe | 4259 | 876 | 5135 |

Alle 5135 Vergleiche stimmen mit dem unabhängigen Python-Orakel
überein; 876 zusätzliche erwartete Ablehnungen gegenüber #156.
Fünf passende Installationen enthalten bytegleiche Referenz-PIGs
mit 78 deklarierten Modellen, einem Dying- und zwei Dead-Verweisen.
Die privaten Referenzen wurden nur gelesen, Mutationen liefen
auf temporären Kopien; keine privaten Dateinamen oder Prüfsummen
werden veröffentlicht. 1351 C89-PIG- und 85 Ressourcenprüfungen
sowie 18 integrierte Testgruppen (12 neue Fälle) bestanden.
Kein Lauf des Originalspiels und keine vollständige Schreibfreigabe.

Quellen: [BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L153-L165),
[BMREAD.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1334-L1356),
[FIREBALL.C: Trümmer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L323-L350),
[Modellwechsel](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L919-L950),
[unmittelbare Explosion](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L954-L1018),
[zeitverzögerte Explosion](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1033-L1132).

**Nächstes Forschungspaket:** konkrete Aufrufpfade mit Modellwechseln,
Masken- und Override-Kompatibilität, gespeicherte Explosionsziele
und Trümmererzeugung. Danach weitere Objektproduzenten, numerische
Geometrie, Netzwerk und Cache-Lebensdauer.

<a name="pr-158"></a>

## PR #158 – Modellwechsel: Die Teilmodellmaske hängt vom Explosionspfad ab

[PR #158](https://github.com/ixylon88/DescentMaster-Revival/pull/158) ·
[Formatreferenz](../file-formats/D1_EXPLOSION_TARGET_MODELS.md) ·
[Reproduktion](../../modern/tools/D1_EXPLOSION_TARGET_MODELS.md)

Warum genügt eine gültige Modell-ID nicht? Die Teilmodellmaske ist
eine Menge von Bitpositionen, die Wurzeln des aktuell gewählten
Modells bezeichnet. Ein Wechsel kann diese Menge ungültig machen.

![Beispiel einer zurückgesetzten oder unveränderten Maske bei zwei Explosionspfaden](figures/d1-explosion-target-models.svg)

Im Beispiel bezeichnet p=8 ausschließlich Wurzel 3 des Modells A
mit vier Wurzeln. Ist das Explosionsmodell B zweigeteilt, erhält das
Elternobjekt anschließend q=1 (Wurzel 0), ein Trümmerobjekt die
Maske 2 (Wurzel 1). Ein zerstörtes Modell C mit nur einer Wurzel
kann q=1 darstellen. Der direkte Dead-Wechsel A→C behält hingegen
p=8 und verletzt die Grenze 8 ≥ 2¹.

Seien D[m] die Dying- und E[m] die Dead-Referenzen. Eine vorhandene
Referenz wird als ID, eine fehlende als −1 dargestellt. Die
gemeinsame Zeichenprädikatsfunktion P(m,p,v) prüft den Modellindex,
die zulässigen Wurzeln und ggf. die Texturliste für Override v
(einschließlich der bisherigen Auswahl des inneren Waffenmodells).
Für eine bereits geplante Explosion gilt:

$$
d=\begin{cases}m&D[m]=-1\\D[m]&\text{sonst},\end{cases}
\qquad q=\begin{cases}1&n(d)>1\\p&n(d)=1.\end{cases}
$$

- Spawn: P(d,q,v) und bei vorhandenem E[d] zusätzlich P(E[d],q,v).
- Delete: bei vorhandenem E[m] zusätzlich P(E[m],p,v).

Bei n(d)>1 passen alle Trümmer-Bits, da 2^i < 2^n(d) für
1 ≤ i < n(d). Die Nichtnullmasken verwenden dieselbe
Teilmodell-Override-Kapazität; Trümmer haben kein inneres
Waffenmodell. Bei Nullmaske gilt dagegen die Prüfung für das
ganze Modell einschließlich möglicher LOD-Auswahl.
Override, Geometrie und Submodellmaske sind unterschiedliche
Prüfbedingungen. Die Prüfung deckt nur die Zeichen-Kontexte ab,
nicht die vollständige Erzeugung oder Physik der Trümmer.

Wir verfolgen nur im Spielstand aktiv vorgesehene Übergänge:
CT_EXPLOSION mit nichtnegativem Spawn- oder Delete-Timer, jeweils
bezogen auf ein derzeit vorhandenes, nicht zum Löschen markiertes
Polygon-Zielobjekt. Sind beide Stufen für ein Ziel aktiv, werden
beide Pfade konservativ vom gespeicherten Ausgangszustand geprüft.
Zeitliche Reihenfolge, wiederholte Modellwechsel, Ziel-Lebensdauer
und nichtpolygone Union-Zugriffe sind noch nicht bewiesen.

Beide Tabellen benötigen 170 zusätzliche logische Metadatenbytes;
je 44 Bytes genügen, um die beiden Zielmengen während des
Objektlesens zu markieren. Danach wird nur jedes markierte Ziel
einmal nachgelesen, ohne zusätzliche Heap-Allokation und ohne
einen zweiten vollständigen Lesedurchlauf.

### Ergebnisse

| Vergleichsmatrix | Akzeptiert | Abgelehnt | Gesamt |
|---|---:|---:|---:|
| Synthetische Zeichenübergänge | 40421 | 48334 | 88755 |
| Hypothetische Varianten auf Referenz-Polygonobjekten | 15864 | 13881 | 29745 |
| Summe | 56285 | 62215 | 118500 |

Alle Vergleiche stimmen mit dem unabhängigen Python-Orakel überein.
In 4948 synthetischen Fällen bestand das Ausgangsobjekt die bisherige
Ressourcenprüfung, aber der geplante Modellwechsel nicht. Die 5135
Vergleiche aus #157 stimmen ebenfalls weiterhin exakt überein.
1357 PIG-, 104 Ressourcen-, 332 Struktur- und 32 Objektprüfungen
bestanden in C89/UBSan, zusätzlich 19 integrierte Testgruppen
(28 neue Fälle) und 14 Python-Tests.

**Wichtige Einschränkung:** Die fünf passenden Installationen
und 15 verschiedenen zugeordneten Originalspielstände enthalten
661 aktive Polygonobjekte, jedoch **keine gespeicherte aktive
Explosionsstufe**. Die 29745 Referenzvarianten sind deshalb
hypothetische Stufen und Masken/Overrides auf temporären
Objektkopien, keine beobachteten ursprünglichen Explosionen.
Keine neuen Ablehnungen bei bisher gültigen aktuellen
Objektvarianten dieser Referenzmatrix. Das private Archiv blieb
unverändert und wird nicht veröffentlicht.

Quellen: [FIREBALL.C 919–950](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L919-L950),
[Trümmer 323–350](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L323-L350),
[verzögerte Stufen 1033–1132](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1033-L1132),
[OBJECT.C 2034–2059](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2034-L2059).

**Nächstes Forschungspaket:** aktive Explosionsziele außerhalb des
Polygon-Renderers, insbesondere der unbedingte Zugriff des
Löschhelfers auf die Render-Union. Lebensdauer, Ziel-ID/-Slot,
mehrere Stufen sowie nicht bereits gespeicherte Explosionspfade
bleiben gesondert zu untersuchen. Kein Originalspieltest oder
Schreibfreigabe.
