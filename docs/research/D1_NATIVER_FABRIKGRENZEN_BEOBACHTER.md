# Roboterfabriken: Produktionsquote, Objektbudget und Morph-Kontexte

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_FACTORY_LIMITS_OBSERVER.md) · [Vorheriger Versuch](D1_NATIVER_FABRIK_FORTSETZUNGS_BEOBACHTER.md)

![Zwei Geburtskohorten, fünf Morph-Kontexte und unabhängig alternde Gitter](figures/d1-native-factory-limits.svg)

## Drei unabhängige Grenzen

Die globale Quote ist **15 tatsächlich zusätzlich erzeugte Roboter ohne Abschüsse**. Die Animation belegt maximal fünf Morph-Kontexte, nicht fünf Roboterslots: Der sechste Roboter einer gleichzeitig erzeugten Gruppe erscheint ohne Morph bereits als reguläres Objekt. Ein drittes Limit, das logische Objektbudget von 350, zählt auch Pilot, Levelpräfix einschließlich Lücken und Gittereffekte. Die Fabrikkapazität ist eine weitere eigene Zustandsgröße.

Künstliche 18-Raum-Kette; stationärer Pilot in Raum 0, Fabrik i in Raum i+1, sechs leere Levelslots. Typ 2 mit künstlichem vierteiligem Morphmodell aus #335, absichtlich unbeweglich. Schwierigkeit 2: 5 Kapazität, 26Q Aktivierungszeit; Q=65536. Direkte öffentliche Aktivierung der ersten sechs Fabriken vor Tick 1, der nächsten zehn vor Tick 49, jeweils umgekehrte Reihenfolge; Aktualisierung der Fabriken aufsteigend. Echte Simulationsschritte, keine erneute Wandkreuzung oder künstliche Injektion von Robotern.

| Tick | Geburten gesamt | Morphs aktiv | Gitter | Bemerkung |
|---:|---:|---:|---:|---|
| 1 | 0 | 0 | 6 | Erste Gitter |
| 32 | 6 | 5 | 6 | Slots 6–10 morphend; 11 regulär |
| 49 | 6 | 5 | 16 | Zweite Gittergruppe |
| 79 | 6 | 5 | 16 | Zweite Gruppe exakt bei Q/2 |
| 80 | 15 | 5 | 16 | Erste Morphs fertig; Slots 12–16 morphend, 17–20 regulär; Fabrik 15 wartet |
| 121 | 15 | 5 | 10 | Erste Gitter abgelaufen |
| 128 | 15 | 0 | 10 | Restliche Morphs fertig |
| 169 | 15 | 0 | 0 | Zweite Gitter abgelaufen, Fabrik 15 wartet weiterhin |
| 1560 | 15 | 0 | 0 | Erste sechs Fabriken deaktiviert |
| 1608 | 15 | 0 | 0 | Auch Fabrik 15 deaktiviert, Formationsflag bleibt |

Ab Tick 80 bleibt bei letzter Fabrik der Timer **32768**, Kapazität **5**, RNG **2881533255**, während ihr Aktivierungsrest weiter bis null sinkt. Ein Zustand mit ausstehender Formation, aber ohne Gitter ist deshalb legitim. Der zweite Morph-Satz beginnt genau am Abschluss-Tick des ersten: Der Objekt-/Morph-Durchlauf geht der Stationsvisite voraus. Die unabhängige Uhr T(n)=floor(nQ/60) setzt beim Gitterstart null und prüft strikt >Q/2. Der RNG-Oracle rechnet vor der Quote bei allen wartenden Stationsvisiten mit axialer Distanz und 32-Bit-LCG; nach Erreichen der Quote gibt es keinen weiteren Zug. Das ist keine DOS-RNG-Gleichsetzung.

## Ein einziger Objektplatz entscheidet

| Präfix | Pilot | Gitter | Belegung vor Geburt | Ergebnis bei Tick 32 |
|---:|---:|---:|---:|---|
| 348 | 1 | 1 | 350 | Kein Roboter, Kapazität 4 |
| 347 | 1 | 1 | 349 | Roboter 347, Kapazität 4 |

In beiden Fällen wird der Erzeugungsversuch verbucht und die lokale Kapazität gesenkt. Nur bei erfolgreicher Anlage wächst die tatsächliche Geburtenzahl. In DOS wird vor dem Allokationsversuch die Roboterstatistik erhöht (KI-18 [DOS #25](https://github.com/ixylon88/Descent/issues/25)); dadurch kann sie später die Quote mit Phantomeinträgen blockieren. Win64 vermeidet dies in der ausgeführten Gegenprobe strukturell. Der Kapazitätsverbrauch selbst ist eine separate historische Eigenheit, kein neuer Bug. KI-16, der fehlerhafte vorzeichenbehaftete Hersteller-Tag ([DOS #28](https://github.com/ixylon88/Descent/issues/28)), bleibt als eigener Befund offen; hier weder stationäre Überlebensquote noch dessen Korrektur neu getestet.

## DIFF-Konsequenz und Grenzen

Erzeugung, lokaler Timer, Effektlebensdauer, tatsächlicher Roboterslot und aktive Morph-Daten dürfen nicht ineinander umgedeutet werden. Drei frische Spuren pro Fixture: Referenz ohne Capture/Restore, einmalige Rekonstruktion ab Tick 1 und wiederholte frische Restores (je Tick bis 170 bzw. 121, danach vier Deadline-Grenzen). 4121 Vergleiche, 421 Loads, zwei isolierte abgewiesene Restores (sechster aktiver Morph und sechzehnte Geburt), gültige Wiederholungen; kumulativ 23366/6913/82. Exakte Win64-Blobs, optimiert/UBSan identisch, altes Präfix unverändert. Kein neuer unabhängiger DOS-Bug festgestellt. Kein tatsächlicher DOS- oder Windows-Spiel-/Dateilauf, keine Audioausgabe, keine Assetdaten. Kill- und Boss-Owner sind vom aktuellen Checkpoint noch ausgeschlossen; nächste Untersuchung: Wiederaktivierung nach Ablauf, belegte Fabrik und Quotenfreigabe nach Abschuss. Verknüpft mit [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#156](https://github.com/ixylon88/Descent-Win64/issues/156), [#176](https://github.com/ixylon88/Descent-Win64/issues/176) und [#141](https://github.com/ixylon88/Descent-Win64/issues/141).
