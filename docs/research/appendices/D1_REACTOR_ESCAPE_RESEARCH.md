# Reaktorübergabe, Countdown, weiße Überblendung und Flucht

[Formatvertrag](../../file-formats/D1_REACTOR_ESCAPE_RESEARCH.md) · [Reproduktion](../../../modern/tools/D1_REACTOR_ESCAPE_RESEARCH.md) · [Win64 #322](https://github.com/ixylon88/Descent-Win64/issues/322)

![Zeitliche Trennung zwischen Reaktorschaden, Detonation, letzter Fluchtmöglichkeit und endgültigem Fehlschlag](../figures/d1-reactor-escape.svg)

## Zwei Quellen, ein Countdown

Der physische Reaktor hat im künstlichen Versuch auf Level 1 genau 250 Schildpunkte. Zwei Laserkontakte bei Tick 12 führen auf genau null, noch ohne Vernichtung oder Punkte. Erst die Unterschreitung bei Tick 42 zählt 5000 Punkte und öffnet die beiden verknüpften Türen genau einmal, in Reihenfolge [1,0]. Es wird kein Robotertod gezählt. Der getrennte Bossflug startet denselben Countdown dagegen erst bei Tick 373, nach dem Tod bei Tick 12 und der sechssekündigen Rolle.

Mit Q=65536, T(k)=floor(kQ/60), Starttick h und aktuell abgeschlossenem Tick k gilt

    timer = -1 + T(k) - T(h-1).

Der Countdown endet bei Schwierigkeit d rechnerisch nach L=(50-5d)Q. Die Detonation beginnt bei timer>=L, der endgültige Verlust aber erst bei floor(16(timer-L)/Q)>64. Die Ausgabe für Sekunden verwendet Ganzzahldivision gegen null. Der Countdown verbraucht in jedem aktiven Tick genau zwei Zufallsziehungen und erzeugt Rotationsimpulse. Sein interner Zustand lässt sich unabhängig aus Timer und exaktem Tickrest neu aufbauen. Die ursprünglichen Rotationsimpulse dürfen dabei nicht noch einmal ans Schiff gegeben werden! Das Schiff besitzt seine bereits veränderte Pose und Geschwindigkeit; die Tonzustellung, der Türzustand und das Wrack besitzen wiederum eigene Autorität.

## Versuchsreihe

| Schwierigkeit | Beginn | Detonation | Endgültiger Verlust | Wrackblitze |
|---:|---:|---:|---:|---:|
| 0 | 42 | 3042 | 3285 | 396 |
| 1 | 42 | 2742 | 2985 | 353 |
| 2 | 42 | 2442 | 2685 | 319 |
| 3 | 42 | 2142 | 2385 | 275 |
| 4 | 42 | 1842 | 2085 | 238 |

Weitere Versuche: letztes Leben (GameOver statt fehlgeschlagener Flucht, kein Wrack), Boss (Übergabe 373, Detonation 2173, Verlust 2416), Geheim-Ausgangsrezept ohne natürliche Bewegung. Die normale fehlgeschlagene Flucht bewahrt Punkte, reduziert die Leben und setzt Vorräte auf null. GameOver ist ein anderer Endzustand. Terminale Zustände lassen sich nicht als laufender Spielstand erfassen; zusätzliche Zeitanforderung wiederholt die Abrechnung nicht.

Bei Schwierigkeit 4 liegt der letzte lebende Tick bei 2084: Überblendung 64, Timer 2231500. Im ununterbrochenen stationären Flug steigt sie bei 2085 auf 65. In zwei getrennten Grenzversuchen (normaler oder geheimer Ausgang) setzen wir dagegen ausdrücklich die Schiffspose knapp vor die Portalebene und fahren mit zwei frischen Kandidaten über diese Grenze. Die tatsächliche Triggerüberquerung gewinnt vor der Countdown-Aktualisierung bei 2085. Dasselbe gelingt bei 1843 unmittelbar nach der Detonation. Alle vier Grenzproben sind kontrollierte Posen, keine natürlich erflogenen Fluchtrouten. Das Geheim-Exit setzt destroyed zurück, während der Timer im terminalen Beobachtungssatz erhalten bleibt.

Vier eigene Tonproben mit noch unzugestellten Meldungen bestätigen die einmalige Zustellung: Reaktorzerstörung 42; erste Sirene 353; Warnung 1077; Null-Wort und Detonationsgeräusch zusammen 1842. Der bereits zugestellte Cursor wird nicht aus der bloßen Uhrzeit erraten.

## Zweiter Fund dieser Reihe: unzulässiger Wrack-Zufallszustand

Beim intakten Reaktor wurde bei Tick 1 nur der gespeicherte Wrack-Zufallszustand von 1 auf 2 geändert. Es handelt sich nicht um einen gewöhnlichen Spielstand: Das Wrack existiert noch nicht und kann keine Zufallsziehung verbraucht haben. Dennoch akzeptiert der native Wiederhersteller den Feldwert. Nach gleichen Treffern und Zerstörung erzeugt er schon bei Tick 43 einen Wrackblitz anstelle von keinem; Zufallswerte 1775750268 statt 1103527590. Der Countdown-eigene Zufallszustand bleibt identisch. Auch für eine zerstörte Reaktorkonfiguration, die überhaupt kein Wrack besitzt, wird der unmögliche Wert angenommen.

[Win64 #322](https://github.com/ixylon88/Descent-Win64/issues/322) dokumentiert diesen Validierungsfehler. Vor der ersten möglichen Wrackziehung bzw. bei fehlendem Wrack muss der Anfangswert 1 gelten; für ein tatsächlich fortgeschrittenes Wrack muss der Zufallszustand dagegen erhalten bleiben. Keine Anpassung des Spielverlaufs durch stilles Zurücksetzen. Anders als bei #320 ist hier die **Eingabe absichtlich ungültig**; normale unveränderte Kandidaten sind im gemessenen Umfang gleich. Kein neuer historischer DOS-Fehler.

## Grenzen und Übertragung

202 Quellenabhängigkeiten exakt gepinnt, 20.011 verglichene Ticks in acht positiven Lanes, 231 persistente Teilprojektionen (227 reguläre und vier ausstehende Tonzustände); zehn native Ablehnungen mit gültiger Wiederholung und 1555 unabhängige Dateimutationen. Acht Endzustände, vier kontrollierte Fluchtproben und drei Audit-Beobachtungen werden gesondert abgelegt. Das Python-Modell rechnet Uhr, beide Zufallsströme, Wrackgrößen/-alter und die Türliste unabhängig; konkrete Positionen der Effekte und Schiffsbewegung bleiben native Messungen. Der normale Spielstand wird nicht dadurch freigegeben, dass dieses Modell eine begrenzte Projektion lesen kann. Keine neue Originalminen-, Windows- oder DOS-Ausführung, kein Test der Reaktorbewaffnung, keine vollständige Wiederherstellung aus einer Produktdatei. Als nächster Feldvertrag bieten sich die Todessequenz bzw. Rettungs- und Bonusabrechnung während einer begonnenen Flucht sowie die kampagnenweite Übergabe an die Folgemine an.

Der vollständige Boss-Zyklus aus #383 wurde erneut ausgeführt und bestanden, die nativen Messdaten sind byteidentisch.
