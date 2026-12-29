# Zufallsabhängige Inhalte, fehlgeschlagene Geburten und Generationen

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_OFFSPRING_OBSERVER.md) · [PR #339](https://github.com/ixylon88/DescentMaster-Revival/pull/339).

![Zufallsziehungen, Teilgeburten und Herkunftskette](figures/d1-native-offspring.svg)

## Keine Geburt kann drei verschiedene Ursachen haben

Bei einer maximalen Anzahl m und einer Wahrscheinlichkeit p in Sechzehnteln entscheidet zuerst ein 15-Bit-Wert r, ob überhaupt Nachkommen angefordert werden. Die Bedingung ist strikt r < 2048p. Nur bei Erfolg bestimmt der nächste Wert u die Anzahl q = 1 + floor(um/32768). Bei fest vorgegebener Anzahl entfällt beides.

Die drei Zufallsziehungen für die Streurichtung geschehen **vor** jedem Allokationsversuch. Scheitert ein Versuch, wird der Rest des Stapels abgebrochen, nicht später nachgeholt. Bei drei angeforderten Kindern unterscheiden sich vollständiger Erfolg und Teilerfolg mit zwei Kindern nur in der tatsächlichen Geburtenzahl: Beide verbrauchen elf Zufallsziehungen. Das letzte, gescheiterte Kind des zweiten Falls hat seine Streurichtung bereits gezogen.

| Situation | Anforderung | Tatsächliche Geburt | RNG-Ziehungen |
| --- | ---: | ---: | ---: |
| Keine Inhalte | 0 | 0 | 0 |
| Wahrscheinlichkeit verfehlt | 0 | 0 | 1 |
| Objektbudget ausgeschöpft | 3 | 0 | 5 |
| Ein Platz | 3 | 1 | 8 |
| Zwei Plätze | 3 | 2 | 11 |
| Drei Plätze | 3 | 3 | 11 |

Alle sechs Fälle wurden durch einen realen Lasertreffer und den tatsächlichen verzögerten Zerfall im Win64-Kern beobachtet. Das künstliche Objektbudget verwendet einen variablen, überwiegend leeren Levelslot-Präfix, nicht 348 gleichzeitig sichtbare Roboter. Der Versuch endet auch nach Ablauf der Explosion ohne nachgeholte Geburt. Der Zufallszustand muss beim Speichern also unabhängig von der Anzahl sichtbarer bzw. erzeugter Objekte bewahrt werden.

Im zweiten Versuch entsteht tatsächlich eine Kette 0 → 6 → 7 → 8. Die drei Nachkommen stammen jeweils vom unmittelbar vorherigen Roboter und besitzen dessen aktuelle Zerfallsposition als eigene Ursprungsinformation; die vierte Freisetzung scheitert an der exakten Wahrscheinlichkeitsgrenze. Getestet bis Tick 300, einschließlich Rumpfentfernung und Ablauf der Explosionen. Jeder Nachkomme verwendet seine eigenen Typdaten. Die geordnete Herkunft bleibt auch bei entfernten Elternobjekten erhalten.

## Historischer Fehler DROP-04: Ein neuer Roboter mit alter KI

Descent-DOS führt getrennte Tabellen für das eigentliche Objekt und seinen lokalen KI-Zustand. Beim Löschen und Wiederbelegen eines Slots wird der Objektdatensatz mit neuer Signatur vollständig neu aufgebaut. Der Nachkommenpfad initialisiert aber nur zwei Felder der separaten lokalen KI. Der Modus, vorherige Sichtbarkeit und Schusszeitgeber werden nicht erneuert; sogar ein zuvor unbenutzter Nullmodus entspricht Still und nicht der normalen Initialisierung zu Chase. Bei Wiederverwendung kann ein neuer Roboter daher Zustände eines fremden, längst entfernten Roboters übernehmen. Das ist ein belegter Quellenfehler, kein beobachteter DOS-Absturz oder quantifizierter Spieleffekt.

Win64 baut dagegen einen neuen Slot und einen frischen RobotState mit eigener Awareness und Pose auf. Die Messreihe bestätigt bei erzeugten Nachkommen Direct, leeren Pfad, frischen Schusszeitgeber, keine vorherige Sichtbarkeit und Hit/LOCK. **[DOS #108](https://github.com/ixylon88/Descent/issues/108)** erfasst den Fehler für patch15a; [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156) dokumentiert die strukturelle Vermeidung. Keine Korrektur des Spielkerns in diesem Forschungs-PR.

Insgesamt 2.228.228 direkte Zählprüfungen, 12.800 Erzeugungshelfer-Batches, 1.260 frische Restores aus tatsächlichen Ticks und 2.520 Zustandsvergleiche; drei manipulierte Herkunfts-/Todesdatensätze abgewiesen, gültige Retries erfolgreich. Kein DOS-Lauf und kein Dateiformatversprechen.
