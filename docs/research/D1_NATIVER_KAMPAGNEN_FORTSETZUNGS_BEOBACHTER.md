# Native Fortsetzung einer späteren Mine und Bonusabrechnung

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_CAMPAIGN_RESUME_OBSERVER.md) ·
[Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) ·
[Win64 Savegame-Plan #177](https://github.com/ixylon88/Descent-Win64/issues/177).

![Getrennte Eintrittsbasis, Kampagnenaggregat und aktive Mine](figures/d1-native-campaign-resume.svg)

## Ergebnisse

Wir vergleichen den gemergten Win64-Stand 0.0.118-16 mit dem zum Beginn
der Untersuchung noch offenen Kandidaten 0.0.118-17 ([#266](https://github.com/ixylon88/Descent-Win64/pull/266)).
Jeweils 126 exakt gepinnte Blobs, GCC 14.2.0/Linux x86-64, optimiert und
fail-fast UBSan mit je identischer Ausgabe; keine Originalspieldaten,
kein Windows- oder DOS-Retail-Lauf.

Eine synthetische Mine 10 endet per Secret Exit mit 12.698 Punkten;
ein Kill und eine von zwei Geiseln sind verbucht. Die Folge-Mine −1
beginnt mit dieser Eintrittsbasis. Bei Tick 25 betragen der aktuelle Score
13.821, die kumulierten Abschüsse 2, die an Bord befindlichen Geiseln 1.
Die echte FlightCheckpoint-Wiederherstellung in frischen Besitzern und
die ununterbrochene Folge stimmen in der gemessenen Projektion bis zum
normalen Ausgang bei Tick 61 überein. Nach weiteren 748 unabhängigen
Fluchtticks führt der reale Result-Owner einmal zur Folge-Mine 11.

| Variante | Endscore | Skillbonus | Killquote | Erster Slot |
|---|---:|---:|---:|---:|
| Ununterbrochen / korrekt wiederhergestellt | 25.396 | 1.600 | 100 % | 10 |
| Eintrittsscore fälschlich 0 | 44.496 | 20.700 | 100 % | 10 |
| Frühere Kampagnenbuchung fehlt | 25.396 | 1.600 | 200 % | −1 |

Der falsche Eintrittsscore passiert die aktuelle In-Process-Prüfung.
Erst bei der tatsächlichen Bonusrechnung entstehen **19.100 Punkte**
Differenz. Falsche Eintrittskills beziehungsweise ein verfälschter
Checkpoint-Killzähler werden hingegen abgewiesen; ein unveränderter
Empfänger akzeptiert anschließend den gültigen Checkpoint. Bei fehlendem
Aggregat bleibt der Endscore richtig, aber zwei Kills werden durch nur
einen initialen Roboter geteilt. Die Rettungsquote bleibt hier zufällig
50 %, obwohl beide absoluten Zahlen halbiert sind. Gezeugte Roboter
können auch regulär Quoten über 100 % verursachen; eine isolierte
Prozentprüfung ist daher keine ausreichende Validierung.

Der Kandidat übernimmt die Fluchtzeit erstmals mit seinem separaten,
einmaligen Result-Commit: nach Mine −1 870 statt 122 Ticks (14 statt
2 Sekunden). Ein separater synthetischer Finalminenkontrolllauf (Slot 27,
kein behaupteter direkter Sprung von 11 nach 27) bestätigt einmaliges
Ending, 30.000 Schiffsbonus, 68.094 Gesamtpunkte ohne Folge-Mine; 1.679
statt 183 Kampagnenticks. Der gemergte Stand bucht konventionsgemäß
einmal über den Koordinator, der Kandidat weist zu frühe/doppelte
Commit-Aufrufe selbst ab. Kein Checkpoint nach terminalem Flug.

## Konsequenz für DIFF und DescentMaster

Historisches Registered v7 speichert den Spieler mit `last_score`,
`score`, kumulierten Zählern und Zeit; im üblichen In-Game-Restore wird
dieser Datensatz nach der Mineninitialisierung eingelesen. Die Werte
sind nicht voneinander ableitbar. Eine gezielte Score-Änderung kann die
spätere Skillprämie bewusst verändern; nicht ohne Auftrag Eintrittsscore
oder Statistik mitverändern. Auch einen scheinbar plausiblen Highscore
nicht als Ersatz für den vollständigen Spielzustand verwenden.

Der zukünftige Win64-Kampagnencheckpoint benötigt die drei Teile B
(Eintrittsbasis), C (bereits abgeschlossene Kampagnenbuchungen), L
(Live-Minen-DIFF). Erst gemeinsam prüfen, dann publizieren; getrennte
Profil-/Options-/Highscore-Besitzer nicht implizit überschreiben.
Bonus und Fluchtzeit genau einmal gutschreiben. Die kontrollierten
Fehlkonfigurationen belegen eine Caller-Verpflichtung für #177, keinen
bereits veröffentlichten fehlerhaften Win64-Dateilader. Kein neuer
DOS-patch15a-Bug ohne zusätzlichen belegten Fehler; bestehende
RST-01/02/09 und SCO-Befunde gelten unverändert.

Als Nächstes: historische Laufvergleiche priorisieren und eine spätere
Originalmine mit nichttrivialem Eintrittsscore und Statistik bis zur
Bonusabrechnung beobachten. Kein neuer Dateivertrag oder Schreibpfad.
