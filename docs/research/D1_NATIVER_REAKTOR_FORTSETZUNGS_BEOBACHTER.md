# Reaktor, Countdown und getrennte Ausgabeidentität

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_REACTOR_CONTINUATION_OBSERVER.md) · [Vorheriger Versuch: Monitorübergänge](D1_NATIVER_MONITOR_FORTSETZUNGS_BEOBACHTER.md)

Eine bereits erreichte Countdown-Phase ist nicht identisch mit der letzten an den Audio-Verbraucher ausgelieferten Phase. Dieselbe Mine mit identischer Uhr, Schiffsbewegung, Türzustand und vorhandenen Blitzen kann die erste Ansage entweder noch ausstehen haben oder bereits ausgegeben haben. Beide Historien sind legal. Der Win64-Checkpoint speichert daher eine separate Entnahmemarke (letzte Ansage, Sirenenzähler und Detonationsflag) und rekonstruiert den eigentlichen Countdown.

![Getrennte Reaktor-, Countdown- und Ausgabezustände, mit tatsächlicher Tick-Tabelle](figures/d1-native-reactor-continuation.svg)

## Tatsächlich geschossene Projektile und ausgelöste Türen

Künstlicher Vierraum-Korridor, Schiff in Raum 0 bei (3,0,8), Kontrollzentrum in Raum 1 bei (3,0,36), Radius 2Q, Levelparameter 2 (300Q Schild), zwei gegensätzliche Geschützrichtungen. Q=65536. Das offene Portal 0↔1 erlaubt native Sicht und Projektile. Dahinter liegen zwei verriegelte, nichtautomatische Türpaare. Reihenfolge der Kontrollzentrum-Links: [(3,5),(1,4)], Dauer der Türpaare Q/2 und 5Q/4, Framezahl 4/7. Künstliche Primärwaffe: 90Q Geschwindigkeit, 150Q Schaden je Bolzen, Lebenszeit 2Q. Kontrollzentrumswaffe: 8Q, Q Schaden, 2Q Lebenszeit. Zwei Konfigurationen (Schwierigkeit 4 mit Wrack und Schwierigkeit 2 ohne Wrack), kein isolierter Kausalvergleich des Wrack-Flags allein. Echte Primärsalven bei 11/52 bzw. 13/57, kein direkter Schadensinjektor.

Quelle nach Sichtung und negativem Feuerzeitgeber in Tick 2 gespeichert und zerstört. Erste echte gegnerische Kugel in Tick 3, Geschütz 1, Slot 0, Kontrollzentrum-Eigentümer. Nach dem ersten Trefferpaar besitzt der Reaktor genau null Schild bei Tick 27 bzw. 29 und lebt noch; Countdown und Punkte fehlen weiterhin. Erst Tick 68 bzw. 73: negativer Schild −150Q, 5000 Punkte, keine Roboter-Killgutschrift. Beide verknüpften Türen beginnen genau in diesem Tick; Reihenfolge [1,0], ausstehende Audio-IDs 62/61/30/31 (zwei Türen, Treffer, Zerstörung). Bis 90 Ticks danach beide Endframes 3/6, jeweils beide Richtungen passierbar, keine aktiven Türlisten-Einträge. Kein erneuter Score oder erneutes Türöffnen nach Restore.

In Konfiguration 4 ist das erste tatsächlich entstandene angehängte Wrackfeuer bei Tick 78 vorhanden (Wrack-RNG 2111915288 beim Ereignis), im gesamten Versuch 238 Wrackblitz-Meldungen. Konfiguration 2 hat keinen vorhandenen Wrackrumpf und keine Wrackblitz-Meldung. Tatsächliche Schiffsrotation ungleich null in beiden Versuchen, alle beobachteten Bewegungswerte stimmen kontinuierlich, einmalig frisch geladen und an jeder zulässigen Grenze wieder frisch geladen überein.

## Countdown: Ereignis, Lieferung und exakte Grenzwerte

Sei h der Tick der Zerstörung, T(n)=floor(nQ/60). Die unabhängig hergeleitete Uhr lautet t=T(n)−T(h−1)−1, weil die Zerstörung noch im selben Tick den ersten Countdown-Schritt auslöst. Limit L=(50−5d)Q. Sirenengrenzen liegen bei Vielfachen von floor(0,65Q)=42598 ab Index 8, nur vor L; Größe des einzelnen dazugehörigen Blitzes ist 10k **roh**, nicht 10 Welteinheiten. Jeder Blitz an der erwarteten Grenze mit Alter null und Zentrum von Raum 1 überprüft. Breite unabhängige Rechnung für zwei Zufallsziehungen pro Tick modulo 2^32, nächste Zufallszustände stimmen. Die Rotationskomponenten werden zwischen den Laufzeitspuren verglichen, nicht durch eine zweite Physiksimulation berechnet.

Die Audioausgabe wird künstlich nur in jedem fünften Tick abgefragt, der Countdown-Verlauf und die Restores dagegen in jedem Tick. Alle tatsächlichen ausstehenden Countdown-Datensätze erhalten, alle bereits entnommenen bleiben nach einem weiteren Restore still. Innerhalb dieses begrenzten Abfrageintervalls (keine Garantie bei beliebig langem Viewer-Stillstand) sind die Stimmen 114,113,109,108,107,106,105,104,103,102,101,100 jeweils einmal vorhanden, danach folgt die Detonation im gleichen Ausgabeintervall wie die Null.

| Ereignis | Schwierigkeit 4 (30 s) | Schwierigkeit 2 (40 s) |
|---|---:|---:|
| Zerstörung h | 68 | 73 |
| Erste Ansage bereit | 128 | 133 |
| Erste Ansage ausgegeben (numerischer Cue) | 130 | 135 |
| Erste Sirene ausgegeben | 380 | 385 |
| Warnansage 113 ausgegeben | 1105 | 1710 |
| Null und Detonation bereit | 1868 | 2473 |
| Null, dann Detonation ausgegeben | 1870 | 2475 |
| Weißwert 64, noch laufendes Spiel | 2108 | 2713 |
| Weißwert >64, fehlgeschlagene Flucht | 2111 | 2716 |

Gültige Gegenprobe je Fall bei der ersten bereitstehenden Ansage: exakt derselbe gespeicherte Weltzustand, nur der Cursor wird auf den bereits erreichten Ereigniszustand gesetzt. Eine frisch geladene Instanz gibt den Cue nicht erneut aus; der normale ausstehende Zustand liefert ihn bei der nächsten Verbraucherabfrage. Keine Aussage über echte Audioausgabe oder Pixel.

Acht isolierte ungültige Restores pro Konfiguration: falsche Position, falsche Geschützzahl, lebende Schilde bei laufendem Countdown, vertauschte Baseline-Linkreihenfolge, Rohzeit +1, nicht erreichter Voice-Cursor 112, verfrühter Sirenencursor, verfrühte Detonation. Kandidat bleibt beobachtbar frisch, gültiger Retry erfolgreich. Beide Endzustände verlieren genau ein Leben (Capture danach abgelehnt); weitere Eingabe erzeugt keinen weiteren Lebensverlust.

Historischer Unterschied: Das DOS-v7-Format **speichert tatsächlich die Reaktoruhr** im FuelCenter-Datensatz, die gespeicherte verbleibende Sekundenzahl, Links, Feuer-/Sicht-/Trefferzustand und Objektindex. DOS benutzt RealFrameTime für den Countdown und gemeinsame RNG-Ziehungen; native feste Simulationsuhr und eigener RNG sind nicht dieselbe historische Sequenz. DOS stößt Sound direkt an einer erreichten Schwelle an, der native Liefercursor ist ein port-spezifischer Zustand. Quellen und exakte Hashes im [technischen Protokoll](../file-formats/D1_NATIVE_REACTOR_CONTINUATION_OBSERVER.md). RCT-01 [DOS #94](https://github.com/ixylon88/Descent/issues/94) betrifft separat den Größenabweichungsfall des Level-Lesers, keinen fehlenden Countdown-Timer. Kein neuer unabhängiger DOS-Bug.

**DIFF-Folgerung:** Breite Tick-Uhr + exakter Countdown-Timer + bekannte Baseline erlauben Rekonstruktion des Countdown-Zustands einschließlich nächster Zufallsziehung; separater Liefercursor entscheidet noch ausstehende Audioereignisse. Reaktorfeuer- und Wrackzufallszustände, vorhandene Effekte, Schiff und geordnete Türaktionen bleiben separat. Beim Rekonstruieren dürfen bereits auf das Schiff wirkende Impulse und alte Score-/Türaktionen keinesfalls erneut angewandt werden.

14.589 Fortsetzungsvergleiche, 4.943 erfolgreiche Loads (darunter zwei valide Gegenproben), 16 abgewiesene Restores, zwei zusätzliche abgewiesene terminale Captures, 24 Voice-, 93 Sirenen- und zwei Detonations-Cues. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) bleiben offen. Native synthetische, datenfreie Port-Ausführung; keine DOS-/Windows-Spiel- oder Datei-Wiederherstellung, keine echten Assets, kein Renderer, keine Audiowiedergabe, keine Boss-Übergabe, kein Fluchtausgang-vor-Weißwert-Rennen.
