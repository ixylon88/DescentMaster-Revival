# Sicht ist nicht gleich beobachtete Sicht: Der zeitabhängige KI-Zustand

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_AI_SIGHT_OBSERVER.md)
· [Vorheriger Versuch](D1_NATIVER_TUER_VERBRAUCHER.md)

Nun wird die Roboter-KI tatsächlich vom normalen Win64-Flugtick
ausgeführt. Ein künstlicher stationärer Wächter (Still, Slot 0) steht
im Ursprungssegment, der lebende ungetarnte Spieler im Nachbarsegment.
Die bekannte Mehrtürreihenfolge erzeugt bei Tick 361 die
Durchgangsmaske 100, 001 oder 000. Es werden keine echten
Spieldaten oder Waffen benötigt: Schussabgabe ist deaktiviert,
keine physische Bewegung oder Blockade verfälscht das Experiment.

![Geometrische Sicht, zeitversetzte KI-Sicht und Erinnerung](figures/d1-native-ai-sight-memory.svg)

## Nahe KI: letzte Sicht hinterlässt Erinnerung

Bei 40 Einheiten Entfernung und Feldgrenze 1/2 sieht der Roboter
den Spieler ab Tick 80. Die native KI wechselt in den logischen
Fire-Zustand, ohne tatsächlich zu schießen, und setzt die Erinnerung
auf 8 Sekunden. Im BAC-Verlauf erneuert sie die Erinnerung noch
bei Tick 361; ABC und ACB verlieren die Sicht bereits in diesem Tick.

| Tick | BAC (Sicht / Rohzeit) | ABC/ACB (Sicht / Rohzeit) |
| --- | --- | --- |
| 360 | 2 / 524288 | 2 / 524288 |
| 361 | 2 / 524288 | 0 / 523196 |
| 362 | 0 / 523196 | 0 / 522104 |
| 420 | 0 / 459844 | 0 / 458752 |

Obwohl bei 362 alle Türen gesperrt sind und beide Entscheidungsabsichten
Idle heißen, bleibt ein Unterschied von 1092 Rohzeiteinheiten. Der
getrennte Alarmzeitgeber ist an diesen Ankern gleich. Die Differenz
ist bis 420 nachgewiesen, nicht für beliebig viele weitere Ticks
oder eine spätere tatsächliche Schuss-/Pfadentscheidung.

## Zeitlich versetzte Sicht

Zwei weitere Reihen vergleichen dasselbe strenge Sichtfeld (Grenze
1, also geometrisch frei, aber Klassifikation 1) bei 40 bzw.
120 Einheiten. Beide bleiben ohne Alarm und Erinnerung. Der nahe
Wächter übernimmt die freie oder gesperrte Geometrie sofort, der
entfernte erst bei der nächsten zugelassenen KI-Sichtprüfung.
Bei Slot 0 muss seit der letzten Prüfung *mehr* als eine halbe Sekunde
vergangen sein; 32768 ist die Gleichheitsgrenze, welche noch
übersprungen wird. Tatsächlich besuchte Anker: 31, 62, 93, …, 403.

Bei Tick 80 ist die Geometrie frei, aber die distante Sicht bleibt
0 bis Tick 93. Bei 361 ist A (außer BAC) gesperrt, bei 362 in allen
Verläufen; die gespeicherte Sichtklasse 1 und Watch bleiben bis 371,
erst 372 folgt 0/Idle. Der Feuerzeitgeber läuft während der
ausgesetzten Sichtentscheidungen weiter. Ein Negativversuch mit
abgeschalteter KI bestätigt, dass geometrische Freigabe allein den
KI-Zustand nicht aktualisiert.

Das ist beabsichtigte Zeitverteilung, **kein neuer Bug**. Der historische
Quellcode enthält ebenfalls eine entfernungs- und alarmabhängige
Zeitverteilung. Die exakten Rohwerte stammen nur aus dem gepinnten
Win64-Kern. Der aktuelle statische Checkpoint schließt Türen und
aktive Roboter aus; die Entscheidung, welche logischen Daten künftig
erhalten oder gleichwertig rekonstruiert werden, bleibt offen.

Zehn künstliche Läufe à 420 Ticks, 8400 neue Zustands- und 4200
Reportpräfixvergleiche, neun zusätzliche Vergleichsmutationen,
39 entfernte Sichtbesuchsanker und zehn Resetkontrollen; optimiert
und mit UBSan identische Ausgabe. Kein privater Workflow,
Original-DOS-Lauf, tatsächlicher Restore oder Spielkernpatch.
