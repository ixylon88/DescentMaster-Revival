# PR #378 – Rettungszeitpunkt, Rückmeldung, Spielzeitgeber und Todesdatensatz

[PR #378](https://github.com/ixylon88/DescentMaster-Revival/pull/378) · [Technischer Feldvertrag](../../file-formats/D1_STOCK_OWNER_RESEARCH.md) · [Reproduktion](../../../modern/tools/D1_STOCK_OWNER_RESEARCH.md) · [Win64 #317](https://github.com/ixylon88/Descent-Win64/pull/317) · [Plan #177](https://github.com/ixylon88/Descent-Win64/issues/177)

![Zeitliche Trennung von Abholung, Rückmeldung, Simulationstakt und Robotertod](../figures/d1-stock-owner-timeline.svg)

## Warum ein einziger Zeitwert nicht ausreicht

Der Rettungszeitpunkt ist ein Ereignis im Minenzustand. Der Spieler hat nach dem Abholen einer Geisel einen zusätzlichen Passagier und 1000 Punkte. Der Effekt auf der HUD-Anzeige und der noch nicht zugestellte Ton sind davon getrennt. Das Leeren der Warteschlange durch die tatsächliche native Sound-Schnittstelle ändert weder Minenzeit noch Passagiere, Lebenspunkte oder Punktestand. Eine Zwischenphase von einer Nanosekunde verändert nur den Subtick-Rest.

Mit Tickzahl n und Rest r gilt bei einem Zeitschritt d in Nanosekunden:

`n' = n + floor((r + 60d) / 10^9)`, `r' = (r + 60d) mod 10^9`.

Die Spielzeit in rohen Q16.16-Einheiten ist `T(n) = floor(65536n / 60)`. Sie wird nicht doppelt gespeichert. Bei der realen Abholung in Mine 1 wandelt sich (n,r) von (1,999999980) zu (2,40); nach Soundzustellung und Wiederherstellung bleibt dies unverändert. Eine Nanosekunde ergibt (2,100), weitere 16666666 Nanosekunden (3,60). Die Rettung bleibt auf T(2)=2184, während die HUD-Zeit von 196608 auf 195516 fällt. Bei positiven Zusatzpunkten altert auch der Punkteanzeigetimer (131072 -> 129980); bei den beobachteten Abholungen ohne Zusatzpunkte bleibt der jeweilige Punkteanzeigetimer stehen. Diese Beobachtung ist kein neuer historischer DOS-Fehler.

Auch die Reihenfolge der Rückmeldungen ist relevant: Die Doppelabholung zeigt Energie vor Schild und die noch nicht zugestellten Töne [81,80]. Nach Zustellung und Wiederherstellung ist die Warteschlange leer; die HUD-Meldungen sind weiterhin erhalten.

## Tod ist nicht gleich Kill-Meldung

Ein gesonderter künstlicher Korridorversuch (kein Originalminenkampf) beginnt mit 1200 Punkten und sieben bereits gezählten Kills. Der native Schuss führt zum Tod eines Roboters mit 500 Punkten in Slot 1. Bei Tick 7 steht der Pilot bei 1700 Punkten und acht Kills. Der Todesdatensatz hält das Alter 1092, bei Tick 21 das Alter 16384 und bei Tick 36 den abgeschlossenen Zustand ohne Alter fest. Der Originalflug liefert einmal die Kill-Meldung; der wiederhergestellte Flug liefert keine neue Meldung. Die dauerhafte Bilanz und der abgeschlossene Todesdatensatz bleiben dabei unverändert. Ein leerer Slot allein wäre als Identitäts- und Abrechnungsnachweis ungeeignet.

## Beleg und Grenzen

Die neue native Linux-Ausführung (GCC 14.2.0) verwendet den unveränderten Win64-Quellbaum aus #317; 204 tatsächliche Compilerabhängigkeiten sind durch Git-Blobs abgesichert. Die unabhängige Python-Auswertung (3.12.16) prüft 30 Minenbasen, 16 Originalminen- und sechs synthetische persistente Forschungsprojektionen, 20 native Ablehnungen (17 mit gültigem Wiederholungsversuch; drei Nicht-Frisch-Empfänger) und 19 eigene Negativkontrollen. Die 22 Dateien umfassen 380–1052 Bytes; keine Aussage über Größen vollständiger Spielstände.

Der Ansatz trennt weiterhin überprüfbare Minenbasis, Eintrittspilot, logische Differenz und abgeleitete Felder. Für die spätere Bearbeitung sind die vollständigen Zustands- und Ressourcenprüfungen obligatorisch. Nicht enthalten: vollständige Kampf-Sounddaten, Boss- und erzeugte Roboter, terminale Todesphasen, alle anderen semantischen Besitzer und Aktivierung aus der Forschungsdatei in Win64. Keine neue Windows-/DOS-Ausführung, kein Fehlerfix, keine Schreibfreigabe. Die historischen Audit-Tickets bleiben daher unverändert.
