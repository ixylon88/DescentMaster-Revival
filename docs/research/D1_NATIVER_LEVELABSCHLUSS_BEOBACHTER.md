# Levelabrechnung, Geiseln, Extraleben und Pilotenübergabe

[PR #343](https://github.com/ixylon88/DescentMaster-Revival/pull/343) · [Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_LEVEL_SETTLEMENT_OBSERVER.md).

![Geiselaufnahme, Abrechnung und getrennte Zustände der nächsten Mine](figures/d1-native-level-settlement.svg)

## Eine Geisel ist beim Einsammeln noch nicht gerettet

Historisch bringt die Aufnahme sofort Punkte; erst der erfolgreiche (auch geheime) Ausgang erhöht die kampagnenweit gerettete Anzahl. Der Nenner für die Rettungsquote ist die Zahl beim Eintritt, nicht die Zahl verbleibender Geiselobjekte. Bei Tod verliert der Pilot seine Passagiere, ohne die bereits verdienten Punkte zurückzugeben. Die Identität entfernter Platzierungen, mitgeführte Passagiere, gerettete Gesamtzahl, ursprüngliche Anzahl und Score brauchen getrennte Besitzer.

In zwei synthetischen Flügen mit Pin 0.0.118-13 (7775e595a38558481e8e6347fb2cc49b171618a6) wird bei Tick 7 tatsächlich eine von zwei Geiseln aufgenommen. Start 49.000 Punkte, drei Leben; Aufnahme ergibt 50.000 und das vierte Leben. 54 frische Restores (je Normal-/Geheimroute) nach der Aufnahme, zwei zusätzliche vor Audioausgabe: ausstehender Geisel-Cue bleibt erhalten, abgeholter Cue wird nicht wiederholt. Pro Route wird eine fehlende Platzierungsidentität atomar abgelehnt, gültiger Retry erfolgreich. Ausgang bei Tick 61, kein weiterer Kontakt oder Capture im alten terminalen Flugbesitzer.

## Abrechnung

| Posten, Schwierigkeit 4 (gemessen) | Punkte |
|---|---:|
| Schild 125 | 6.250 |
| Energie 80 | 2.000 |
| Eine Geisel an Bord | 2.500 |
| Skill-Bonus für 1.000 im Level verdiente Punkte | 1.500 |
| Alle gerettet (nur 1 von 2 aufgenommen) | 0 |
| Summe | 12.250 |

Nach Gutschrift 62.250 Punkte, vier Leben. Normalausgang 10→11 oder geheimer Ausgang 10→−1. Neue Mine: Energie mindestens 100, Schildüberschuss 125, zwölf Concussions, Score als neue Eintrittsbasis, eigene Objektidentitäten und leere Geisel-/Feedback-Zustände. 15.120 unabhängige Formel-/Gutschriftfälle, 185 Routen- und 320 Übergabeprüfungen. Finaler Schiffsbonus entsteht aus der vor der Gutschrift vorhandenen Lebenszahl, nicht rekursiv aus den dadurch gewonnenen Leben.

Bei isoliert vorab ausgelöstem Countdown: Kontakt Tick 21, Weißbild Tick 2044. Bei Eintritt 49.000 Punkten und einem bzw. drei Leben entsteht durch die Geisel ein zusätzliches Leben, der Fehlschlag zieht eines ab. Score bleibt 50.000; Geiseln, Schild, Energie null. Teilbonus 1.500, neuer Score 51.500; im letzten Level zusätzlich 10.000 pro verbleibendem Leben trotz verfehltem Ausgang (historischer Kontrollfluss). Bei Eintritt 48.000, einem Leben, kein Zusatzleben: Game Over mit 49.000, keine Bonusgutschrift und keine Fortsetzung.

## SCO-01: Lebenszähler an der Grenze

[Historischer DOS-Fehler #111](https://github.com/ixylon88/Descent/issues/111), Ziel patch15a, und [Win64-Audit #256](https://github.com/ixylon88/Descent-Win64/issues/256). Restleben sind ein unsigned byte. Sowohl Score-/Bonusgutschrift als auch unmittelbare Extra-Life-Aufnahme sind ungeprüft: 255+1 ergibt 0. Zwei auf einmal bei 254 ergeben ebenfalls 0. Null beim lebenden Piloten ist nicht mit der Bedeutung „verbleibende Schiffe“ vereinbar; im DOS folgt beim späteren Tod das Dekrement vor der Nullprüfung. Im Win64 ist die Addition bewusst kompatibel definiert (nicht strukturell vermieden), die Abbuchung bei schon null dagegen geschützt. Grenzfall aus gültigem Bytewert, keine belegte Erreichbarkeit in der Standardkampagne und kein Originallauf oder Absturz behauptet. Separat: definierte Win64-Score-32-Bit-Randwerte, kein Schluss auf DOS-Laufzeitergebnis. Überlaufkappung bei 255 wäre eine gezielte Korrektur ohne Layoutänderung; noch keine Umsetzung oder Extension-Freigabe.

Optimiert und fail-fast UBSan bytegleich; sechs ältere Serien separat check-only geprüft. App-Menüs, Kampagnenstatistik, Sound- und tatsächliche Datei-/Levelübergabe nur statisch nachvollzogen: die Bestätigungsseite bucht einmal, erst bestätigter Übergang übergibt den neuen Pilotenzustand; DOS akkumuliert vorhandene Geiseln bei Eintritt, Win64 sammelt die Statistik beim Abschluss. DIFF braucht eine eindeutige Trennung von aktuellem Nenner und bereits abgeschlossenem Kampagnenaggregat. Nächster Schritt: normale Tod-/Respawn-Grenze ohne zerstörten Reaktor, bereits veränderte Mine, Zeit- und Scorezustände über mehrere Übergänge.
