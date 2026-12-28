# Türreihenfolge, Sichtabfragen und Rückkopplung mit der Schiffsphysik

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_DOOR_CONSUMER_OBSERVER.md)
· [Vorheriger Versuch](D1_NATIVER_MEHRTUER_BEOBACHTER.md)

Der bisherige Versuch hat gezeigt, dass unterschiedliche aktive
Türreihenfolgen bei sonst gleichen beobachteten Zuständen zu
verschiedenen Durchgangsmasken führen können. Nun werden die Masken
tatsächlich von den geometrischen Routinen und der Schiffsbewegung
konsumiert. Der bereits bekannte [DW-04 / DOS #42](https://github.com/ixylon88/Descent/issues/42)
ist im Win64-Kern kompatibel beibehalten; dies ist kein neuer
unabhängiger historischer Fehler.

![Sicht- und Bewegungsverbrauch der Durchgangsmasken, anschließend Rückkopplung](figures/d1-native-door-consumers.svg)

## Sicht und geometrischer Durchgang

In den drei stationären Versuchen mit kurzer Tür B und längeren Türen
A/C werden nach jedem abgeschlossenen Tick die Segmentmittelpunkte
auf beiden Seiten jeder Tür verbunden. Die tatsächlichen nativen
Routinen TraceSight, ObjectVisible, RobotSight, ReactorSight und Sweep
werden mit der aktuellen Durchgangstabelle aufgerufen.

| Tick | BAC | ABC | ACB |
| --- | --- | --- | --- |
| 360 | 101 | 101 | 101 |
| 361 | 100 | 001 | 000 |
| 362 | 000 | 000 | 000 |

Jedes Bit entspricht hier der tatsächlichen Sicht- und
Durchgangsabfrage für diese künstliche Geometrie, in beiden Richtungen.
Bei gesperrter Tür liegt der Punktkontakt auf der Portalebene, der
Kugelkontakt im Abstand des Radius 5 davor. Bei freiem Durchgang
erreicht die Abfrage das Zielsegment. Das ist noch kein vollständiger
KI- oder Renderdurchlauf.

## Tatsächlicher Flugtick

In gesonderten Versuchen startet das Schiff knapp vor der
Radiuskontaktgrenze von A (z=982784, 16.16-Rohwert, Grenze 983040).
Bis Tick 360 ist es stationär; nur in Tick 361 wird Vorwärtsschub
gegeben. Türaktualisierung und Bewegungsphase folgen der tatsächlichen
nativen Reihenfolge, keine künstliche Kontaktinjektion.

- BAC: A bleibt bei 64444/Frame 3 durchlässig. Das Schiff erreicht
  z=987150 ohne Kontakt. Bei Tick 362 verhindert seine neue Position
  das weitere Schließen: dieselbe Rohzeit 64444, gleicher Frame und
  freie Berechtigung. Der stationäre Vergleich wäre jetzt gesperrt.
- ABC/ACB: Die geschlossene Berechtigung erzeugt einen tatsächlichen
  Wandkontakt bei z=983040. Die Tür geht erneut in Opening,
  komplementiert die Zeit auf 65536 und fordert den Öffnungston an.
  Tick 362 erreicht Zeit 66628, bleibt aber noch gesperrt.

Das Schiff wechselt in keinem dieser drei kurzen Flugversuche das
Segment. Der direkte geometrische Sweep ist von der tatsächlichen
Schiffsbewegung zu unterscheiden.

Damit kann ausgelassene Türaktualisierung eine andere Bewegung
verursachen, die ihrerseits die nächste Türaktualisierung verändert.
Für die logische Fortsetzung muss die ergebnisrelevante Reihenfolge
erhalten oder gleichwertig rekonstruiert werden. Reihenfolge allein
ist noch kein vollständiges Persistenzmodell.

Win64-Paket 33 (#226) wurde neu gepinnt; die statische
Checkpoint-Zulassung schließt gebundene Türen ausdrücklich aus.
Kein Checkpoint-Restore ausgeführt. Lokale optimierte und UBSan-Läufe
sind identisch bestanden: 2520 zusätzliche unabhängige Abfragesätze
mit jeweils sechs Richtungen, 2172 neue Zustands- und 1086
Reportpräfixvergleiche, sieben zusätzliche Vergleichsmutationen.
Keine Aussage über tatsächliche historische DOS-Laufzeit.
