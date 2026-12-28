# Vom freien Flug zum tatsächlich erreichten Wandkontakt

Fortsetzung von [PR #314](D1_NATIVER_TICK_BEOBACHTER.md).
[Technisches Protokoll und reproduzierbare Prüfungen](../file-formats/D1_NATIVE_CORRIDOR_OBSERVER.md).

Der gleiche portable Win64-Kern (0.0.116, 168901a8c828b7778c2eca6bf529c2859a42b497)
wurde um den vorhandenen künstlichen Korridor als Testumgebung ergänzt,
nicht um neue Produktionslogik. Zwei 40×40×40-Räume mit offenem
Portal bei z=20, äußere Stirnwand bei z=60, Seitenwand bei x=20,
Spielerkugel mit Radius 5. Alle Größen sind synthetisch; es werden
keine Originallevel oder Spieldaten verwendet.

![Freier Portalübergang und erreichte Wandkontakte](figures/d1-native-corridor-contact.svg)

Der zunächst als frei eingeplante Flug mit kontinuierlichem Schub
erreichte überraschend schnell die **echte Stirnwand**. Tatsächlich
wurde das Portal bei Tick 7 durchquert und die Stirnwand bei Tick 49
auf z=55 erreicht. Die ursprüngliche Annahme war falsch, nicht das
beobachtete Verhalten des Spielkerns. Wir behalten diesen Versuch
als positiven Kontaktfall und ergänzen eine Schubphase von zwölf
Ticks mit anschließendem freien Weiterflug sowie einen Seitenwandfall.

| Fall | Erste beobachtete Grenze | Kontakte in 120 Ticks |
| --- | --- | --- |
| Freier Flug | Segment 0 → 1 bei Tick 7 | 0 |
| Stirnwand | z=55, Tick 49 | 22 |
| Seitenwand | x=15, Tick 4 | 117 |

Bei keinem Fall wurde ein abgewiesener Bewegungsvorgang gemeldet.
Die Werte x=15 und z=55 sind die Mittelpunktsgrenzen bei Radius 5,
nicht die Wandkoordinaten. Der Report liefert Anzahl und
abgewiesene Bewegungen, keine Wandnormalen, Kollisionspunkte,
Teilversuche oder Zeitpunkte innerhalb eines Ticks.

## Lesen und Binden getrennt prüfen

Für jede der drei Eingabefolgen werden wiederum 120 Tick-Präfixe
kontrolliert. Ein beobachteter Lauf mit gebundenem Report wird
gegen zwei getrennte frische Läufe je Präfix verglichen:
gebundener Report, aber ohne Zwischenablesung; sowie ganz ohne
Reportbindung. Damit trennen wir die Wirkung des Ablesens von
der Wirkung einer Diagnose-Callback-Bindung. In der zweiten
Kontrolle ohne Report existiert kein Zählerwert, auch nicht null.

Der Vergleich umfasst die rohen Spielerzustände und die Zeit;
in den beiden gebundenen Varianten auch die kumulierten Reportwerte.
Alle 720 neuen Zustandsvergleiche und 360 zugehörigen
Reportvergleichspaare stimmten pro Build überein. Drei Geometriefälle × 120 Präfixe × zwei Kontrollwege
= 720 Zustandsvergleiche. Die 360 früheren geometriefreien
Vergleiche kommen unabhängig hinzu.

## Warum bleibt die normale Geschwindigkeitskomponente positiv?

Aus unserer historischen Untersuchung (#258) wissen wir:
Nach dem Kontakt wird die temporäre Gleitgeschwindigkeit
nicht einfach unverändert übernommen. Entscheidend für den
festgeschriebenen Tick-Endwert ist die gesamte Verschiebung.
Für diese beiden positiven Achsen mit Q=65536 gilt:

```text
dt = 1093
r = floor(Q² / dt) = 3929521
v_neu = floor((p_neu − p_alt) × r / Q)
```

| Fall / Achse | Rohe Position vorher → nachher | Rohe Endgeschwindigkeit |
| --- | --- | ---: |
| Stirnwand / z | 3564788 → 3604480 | 2379921 |
| Seitenwand / x | 965440 → 983040 | 1055291 |

Die unabhängig berechneten Werte stimmen **exakt** mit dem
beobachteten Endzustand überein. Das bedeutet nicht, dass die
Kugel die Wand durchdringt. Sie hat sich vor Erreichen der
Wand noch bewegt; daraus berechnet der Kern die Geschwindigkeit
über den ganzen Tick. Der temporäre innere Gleitvektor wurde
nicht beobachtet. Dieses Verhalten ist im Win64-Port bewusst
als historische Bewegungsrekonstruktion erhalten.

Normaler optimierter und optimierter UBSan-Build: jeweils alle
1080 Präfix-Zustandsvergleiche (360 bisherige und 720 neue),
360 Reportvergleichspaare, 30 lokale Vergleichsrecord-Mutationen
(24 bisherige und sechs neue), drei Report-Reset- und die
bisherigen Zeitgeberkontrollen bestanden. 79 gepinnte Git-Blobs,
42 Implementierungsdateien, vorab bytegenau bestätigt. Beide
Builds lieferten dieselben hier berichteten Messwerte.

**Einschränkung:** Kein echtes Save/Restore, kein Windows-Spieltest,
keine DOS-Ausführung, keine Türen oder Objektkollisionen und keine
innere FVI-Instrumentierung. Kein neuer unabhängiger DOS-Bug
oder Win64-Fehler belegt. Nächster Schritt: ein zustandsabhängiger
Geometrieeigentümer – eine bewegliche Tür, ihre Phasen und die
tatsächliche Durchgangsberechtigung am folgenden Tick.
