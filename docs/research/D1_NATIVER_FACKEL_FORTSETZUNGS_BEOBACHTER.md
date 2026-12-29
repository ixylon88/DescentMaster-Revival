# Haftende Leuchtfackeln: Kontaktfläche, Licht und Objektidentität

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_FLARE_CONTINUATION_OBSERVER.md) · [Wandexplosionen](D1_NATIVER_WANDEXPLOSIONS_FORTSETZUNGS_BEOBACHTER.md)

Der Positionsraum eines Projektils ist nicht zwingend der Raum, dessen Wand getroffen wird. Für exakte Wiederherstellung benötigen wir deshalb die tatsächliche Kontaktfläche und die Identität des noch lebenden Projektils. Dies kann gleichzeitig grafische und spielrelevante Konsequenzen haben. Win64 0.0.118-04 (#239) unterstützt die entsprechende Fortsetzung im Arbeitsspeicher. Im [Fehlerkatalog](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/docs/original-game-fixes.md#restoring-pending-effects) sind WST-01 und RST-04 bereits ausdrücklich in diesem begrenzten Sinn als strukturell vermieden gekennzeichnet; der Dateiloader bleibt offen.

![Dünner Raum, Kontaktfläche, Licht und Lebenszeit](figures/d1-native-flare-continuation.svg)

## A. Zwei gleichzeitig haftende Fackeln

Künstlicher Korridor mit vier Räumen. Raum 1 ist nur 1/8 Einheit tief, Fackelradius 1/4. Die erste Fackel wird in Tick 1, die zweite in Tick 22 tatsächlich geschossen. Die Kontakte bei Tick 12 und 33 liefern beide Positionsraum 0 und Kontaktfläche Raum 1/Seite 4, mit z=19,875. Ihre Slots 0 und 2 sowie Schussidentitäten 1 und 2 bleiben getrennt. Zwischen den zwei Abfeuerungen entsteht ein eigener Kontaktblitz im gemeinsamen Pool. Der Quellzustand wird nach erstem Kontakt gespeichert und zerstört; korrekt einmalig bzw. wiederholt frisch geladene Instanzen stimmen bis Tick 155 mit der ununterbrochenen Referenz überein.

Die weiter entfernte, unbeteiligte Tür (2↔3) wird nach Tick 44 in Öffnung gesetzt. Beide Fackeln bleiben gebunden. Die tatsächlich getroffene Tür (1↔2) wird nach Tick 58 von hinten in Öffnung gesetzt: Passage noch geschlossen und Fackeln noch gebunden, Freigabebedingung aber erfüllt. Dieser Zwischenzustand wird wiederhergestellt. Erst Tick 59 löst die beiden Verbindungen. Die Seite bleibt als Kennzeichen der stationären Fackel bestehen, das Wandsegment wird gelöscht. Lebenszeit beider Fackeln beträgt Q/4=16384.

| Tick | Lebenszeit Slot 0 / 2 (roh) | Licht Slot 0 / 2 (roh) | Kontaktblitze |
|---:|---:|---:|---:|
| 12 | 250853 / – | 279054 / – | 1 |
| 33 | 227916 / 206533 | 278000 / 282952 | 2 |
| 45 | 214808 / 193425 | 271464 / 280784 | 2 |
| 58 | 200609 / 179226 | 281222 / 271934 | 2 |
| 59 | 16384 / 16384 | 54046 / 49062 | 2 |
| 74 | 0 / 0 | 21278 / 16294 | 2 |
| 75 | gelöscht | – | 2 |
| 132 | gelöscht | – | 1 |
| 153 | gelöscht | – | 0 |

Q=65536. Die Lichtstärke ist ein getrennt gemessener Skalar, kein Renderergebnis. Die unabhängig aus der historischen LIGHTING.C-Formel geprüfte Funktion lautet L=2(min(2Q, Leben)+((Zeit XOR Phase[Slot mod 16]) mod 16384)); bei den tatsächlichen Slots unterscheiden sich die Phasen 0x1234/0x2468. Sogar bei derselben Position und demselben Restleben flackern beide unterschiedlich; auch bei genau null Leben existieren die Fackeln noch mit positiver Lichtstärke. Erst negative Lebenszeit führt zum Entfernen. Die Kontaktblitze sind unabhängige Effekte: Lebensdauer zwei Sekunden ab ihrem tatsächlichen Kontakt, auch nachdem beide Fackeln verschwunden sind. Separater Alters-/Größen-/Segment-/Anzahl-Prüfer.

Vier Start-/Kontakt-Cues und zwei spätere Tür-Cues bleiben in richtiger Reihenfolge erhalten und werden einmalig entnommen. Kein Wiederholen der beiden echten Kontakt- oder Türöffnungsereignisse bei Restore. Fünf isolierte ungültige zweite Fackeln abgelehnt: Positionsraum statt tatsächlichem Kontakt, fehlendes Wandsegment trotz langer Lebenszeit, fehlende Seite, ungültige Geschwindigkeit, doppelter Projektilslot; danach gültiger Retry auf unveränderter frischer Instanz.

## B. Restlebenszeit und Wiederverwendung desselben Slots

Eine getrennte Fackel hat bei Tick 235 nur noch 7278 rohe Zeiteinheiten Lebensdauer. Wird die Tür jetzt geöffnet, bleibt diese kürzere Lebenszeit erhalten, anstatt wieder auf eine Viertelsekunde erhöht zu werden. Die kontinuierlichen Kontrollläufe und frisch wiederhergestellten Instanzen stimmen überein. Bei Tick 242 läuft die Fackel mit und ohne Freigabe endgültig ab. Im geschlossenen Kontrollfall übernimmt ein im selben Tick tatsächlich abgefeuerter Laser den ehemaligen Slot 0 (neue Schussidentität 2 statt 1). Nach erneutem Restore wird nur die Tür dieser Instanz geöffnet; die beiden neuen Laserbolzen bleiben bis zwölf Ticks später identisch zum Kontrollfall mit geschlossener Tür (kein neuer Wandkontakt). Die frühere Verbindung darf nicht auf den neuen Besitzer überspringen. Das ist tatsächliche Slot-Wiederverwendung, keine künstliche Slotzuweisung.

## Historische Relevanz

PHYSICS.C registriert beim Kontakt die getroffene Wandseite; WALL.C führt die separate Wand-/Objekt-/Signaturtabelle. STATE.C speichert diese nicht. Bereits dokumentiert als [RST-04 DOS #91](https://github.com/ixylon88/Descent/issues/91), getrennt von COL-01 #53 und COL-02 #54. Historische Freigabe weist 1/4 Sekunde zu, während der bestehende Win64-Code die längere Restlebenszeit auf höchstens 1/4 Sekunde begrenzt. Dies ist eine überprüfte unterschiedliche Regel, keine neue Fehlermeldung. LIGHTING.C hängt zusätzlich von Objektindex und Uhrzeit ab. Native und DOS-Slotnummern werden nicht gleichgesetzt. Kein neuer unabhängiger DOS-Bug oder Originalspiel-Reload.

Für das logische DIFF: Kontaktfläche und Zustand (fliegend, haftend, freigegeben), Restlebenszeit, stillstehende Seite, stabile lebende Identität, Slot-/Phasenbezug, noch lebende Kontaktblitze und nicht konsumierte Cues getrennt erhalten bzw. nachweisbar rekonstruieren. Nicht die Wand aus dem Positionsraum raten, und nicht eine alte Verbindung an eine neue Slot-Generation übertragen.

467 neue explizite Fortsetzungsvergleiche, 151 erfolgreiche Loads, 5 abgelehnte Restores; alle bisherigen Fälle wiederholt. Optimiert und fail-fast UBSan erfolgreich, Ausgabe bytegleich. Keine privaten Workflows, realen Windows-/DOS- oder Datei-Reloads, Originalassets, Engine-/Formatänderungen. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) bleiben offen. Nächster Schritt: tatsächliche Fortsetzung des zerschossenen Monitors während seiner Animation (EFX-01), nach Integration/Pin der entsprechenden Win64-Checkpoint-Unterstützung.
