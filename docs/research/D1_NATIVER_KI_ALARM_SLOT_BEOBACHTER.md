# Alarm und Objekt-Slotnummer: Wann wird die KI tatsächlich aktualisiert?

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_AI_ALERT_SLOT_OBSERVER.md)
· [Vorheriger Versuch](D1_NATIVER_KI_SICHT_BEOBACHTER.md)

Wir verwenden weiterhin genau einen künstlichen Still-Wächter in
120 Einheiten Entfernung, keine Waffenabgabe und keine Bewegung.
Objekt-Slot 0–7 wird in getrennten Läufen durch echte freie
Platzhalter variiert. Der normale Flugtick führt die KI aus.

![Objekt-Slotabhängige Sichtprüfung und Alarmstärke](figures/d1-native-ai-alert-slot.svg)

## Objekt-Slot

Die Prüfuhr wird beim Besuch auf den negativen Wert
floor((Slot modulo 4) × dt/2) mit Minuszeichen zurückgesetzt.
Ohne Alarm und bei dieser Entfernung muss sie *mehr* als eine halbe
Sekunde auflaufen. Alle acht Slots erreichen den ersten Besuch bei
Tick 31, danach variieren die Zeitpunkte und die Rohzeitwerte.

| Slots | Rohreset bei 31 | Erster Besuch nach Schließung bei 361 |
| --- | ---: | ---: |
| 0/4 | 0 | 372 |
| 1/5 | −546 | 372 |
| 2/6 | −1092 | 381 |
| 3/7 | −1638 | 383 |

Die Paare gleicher Modulo-Klasse haben identische Besuchsanker und
Rohresetwerte. Unterschiedliche Klassen müssen nicht zwangsläufig
verschiedene Besuchsticks haben (hier 0 und 1). Eine dauerhafte
Objektidentität ist deshalb nicht lediglich ein Verweis, sondern
kann zur zeitlichen Fortsetzung beitragen.

## Alarmstärke und Zeitgeber

Vor Tick 361 wird ein bestimmtes Ereignis über den öffentlichen
Alarm-Eingang eingereiht. Kein physischer Treffer wird erzeugt.
Ein Schuss-/Wandalarm (Stufe 1/2) ändert den Alarmzeitgeber, aber
nicht die planmäßige Sichtprüfung. Ein Kontaktalarm (3) oder
lokaler Trefferalarm (4) erzwingt hingegen einen Besuch.

Der Kontaktalarm läuft durch die native Routine noch bis Tick 539.
Bei 540 wird er vor der Sichtentscheidung auf Stufe 2 herabgesetzt,
die Prüfpause gilt sofort wieder. Der direkte Trefferalarm wird
bei 361 als Teil der KI-Entscheidung auf Stufe 3 reduziert und
setzt den Timer erneut auf drei Sekunden; die besondere
Behandlung endet daher einen Tick später, bei 541.
Ein Trefferalarm im benachbarten Segment gelangt auch durch die
gesperrte Tür als Stufe 3 zum Roboter und bewirkt **keine** lokale
Treffer-Reaktivierung des Zeitgebers. Ein gleicher Kontaktalarm
bei 400 und schwächerer Wandalarm bei 401 verlängern die ursprüngliche
Frist nicht. Die Alarmbehandlung ist also von der Sichtprüfung
und den tatsächlichen Kollisionen zu unterscheiden.

Bei demselben Kontaktalarm in Tick 361 erfasst der ferne Wächter
im BAC-Verlauf (A noch frei) den Spieler und setzt Erinnerung
524288. ABC ist bereits gesperrt: Erinnerung null. Tick 362 sind
beide Sichtresultate 0, aber die BAC-Erinnerung beträgt 523196.
Das ist die tatsächliche Kombination aus Türreihenfolge und
Alarm-/Besuchslogik, nicht nur eine geometrische Abfrage.

Win64-Paket 34 (#227 gemergt) unterstützt inzwischen den begrenzten
Checkpoint mit beweglichen Türen; aktive Roboter und ausstehende
Alarme sind weiterhin ausgeschlossen. Hier wurde kein Restore
ausgeführt. 16 Fälle (acht Slot- und acht Alarmvarianten), 15680
neue Zustands- und 7840 Reportpräfixvergleiche, 1281 bestätigte
Besuchsanker, fünf Mutationen, 16 Resetkontrollen; optimiert und
mit UBSan identische Ausgabe. Kein neuer unabhängiger DOS-Bug,
keine tatsächliche DOS-Laufzeitmessung.
