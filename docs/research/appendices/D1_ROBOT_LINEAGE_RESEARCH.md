# PR #380 – Tod erzeugter Roboter und dauerhafte Identitäten über mehrere Generationen

[PR #380](https://github.com/ixylon88/DescentMaster-Revival/pull/380) · [Feldvertrag](../../file-formats/D1_ROBOT_LINEAGE_RESEARCH.md) · [Reproduktion](../../../modern/tools/D1_ROBOT_LINEAGE_RESEARCH.md) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

![Logische Nachkommenkette und getrennte Belegung des Objektpools](../figures/d1-robot-lineage.svg)

## Eine logische ID ist kein belegter physischer Objektplatz

Der Port reserviert den vollständigen ursprünglichen Präfix P und hängt G erzeugte Roboter in einer unveränderlichen Reihenfolge an. Der logische Adressumfang ist P+G. Eine einmal erzeugte Identität bleibt auch nach dem Tod und der Entfernung seines Rumpfs vorhanden. Für das physische Objektbudget zählt stattdessen der aktive Rumpf; zusätzlich sind Pilot, temporäre Explosionen, Schüsse und andere Belegungen zu berücksichtigen. Daher kann P+G den für gleichzeitig verwendete Plätze geltenden Wert 350 sinnvoll überschreiten, ohne einen Überlauf zu verursachen.

Wir haben zwei ausdrücklich künstliche Korridorversuche eingerichtet. Der ursprüngliche Roboter (Slot 1) enthält ein Kind, dieses wiederum ein Kind usw. Das sechste Kind ist der Endknoten. Nichtbewegliche Zieltypen mit absichtlich künstlicher Dämpfung ermöglichen echte native Waffentreffer auf jede Generation; die erste Abwurfgeschwindigkeit wird trotzdem zum Geburtszeitpunkt beobachtet. Dies ist kein Verhalten einer Originalmine oder reale Typdämpfung.

Im ersten Versuch mit reserviertem Präfix 346 werden in sechs aufeinanderfolgenden Vorgängen die IDs 346–351 vergeben. Selbst die jenseits der 350er-Grenze liegenden IDs bleiben nach der Entfernung ihrer Rümpfe gültig und werden nativ wiederhergestellt. Die höchste Belegung an den gemessenen Zuständen beträgt 350; am Ende sind nur Präfix und Pilot (Budgetbelegung 347) übrig, obwohl der logische Adressumfang 352 beträgt. Ein vollständiger Spielstand darf diese Identitäten deshalb weder bei der Wiederherstellung verwerfen noch auf die physischen Plätze umnummerieren.

## Tod, Explosion, Freigabe und Geburtsversuch

Der ursprüngliche Roboter erhält seinen Tod bei Tick 7, den Zerfall bei Tick 21, die Rumpfentfernung bei Tick 36 und das Ende des unabhängigen Explosionsdatensatzes bei Tick 141. Bei jedem nachfolgenden erzeugten Roboter wird dieselbe zeitliche Trennung beobachtet: 14 Takte vom Tötungsschnappschuss zum Zerfall, 15 weitere bis zur Rumpfentfernung, insgesamt 120 Takte vom Zerfall bis zum Ende der Explosion. Wir warten vor dem nächsten Schuss bis zur vollständigen Freigabe der vorherigen Effekte. Eine logische Todesreferenz bleibt auch nach Ende des Effekts erhalten; dessen eigener Platz kann unabhängig wiederverwendet werden.

Der zweite Versuch (Präfix 347) erzeugt zunächst Kind 347. Beim Tod dieses Kindes belegen sein Rumpf, die neue Explosion und der Pilot die drei letzten Plätze. Der Enkelversuch schlägt fehl. Trotzdem werden drei Zufallswerte verbraucht – genau wie bei dem erfolgreichen Einzelversuch. Später gibt die Entfernung erst den Rumpf- und dann den Effektplatz frei, aber der bereits abgearbeitete Geburtsversuch wird nicht wiederholt. Bei Tick 341 ist noch immer lediglich ein historischer erzeugter Roboter vorhanden. Aus dem RNG allein ist demnach auch nicht rekonstruierbar, ob tatsächlich ein Kind erzeugt wurde.

| Zustand | Kette | Blockierter Gegenversuch |
| --- | ---: | ---: |
| Erzeugte Identitäten | 6 | 1 |
| Logische IDs | 346–351 | 347 |
| Todesdatensätze | 7 | 2 |
| Aktive erzeugte Rümpfe am Ende | 0 | 0 |
| Maximal beobachtete Budgetbelegung | 350 | 350 |
| Logischer Adressumfang am Ende | 352 | 348 |
| Budgetbelegung am Ende (Präfix + Pilot) | 347 | 348 |
| Kampagnen-Kills (Start 7) | 14 | 9 |
| Punktestand (Start 1200) | 3110 | 1910 |
| RNG (Start 1) | 3535774167 | 2516284547 |

## Konsequenz für die logische Differenz

Die append-only-Liste der erzeugten Roboter, ihre expliziten Elternreferenzen und die separate Todesliste bleiben erhalten. Die ID wird aus der Position in der Liste plus Präfix abgeleitet; der aktive Rumpf dagegen aus dem jeweiligen Todesdatensatz. Dadurch muss weder die ID noch die abgeleitete Belegungsinformation redundant gespeichert werden. Die einmalige Kill- und Geburtsmeldung ist keine zweite Autorität. Zeit, Score/Kills und RNG werden anhand unabhängiger Verträge geprüft.

Die 350er-Grenze ist für die native logische Identität keine gültige pauschale Dateivalidierung. Der spätere vollständige Decoder benötigt stattdessen eine eigene begrenzte Dateigröße/Datensatzanzahl und geprüfte Referenzen; die physische Kapazitätsprüfung bleibt separat. Der aktuelle Forschungsdecoder besitzt ein explizites 32-KiB-Limit und lässt nur die beiden endlichen künstlichen Ketten zu.

## Belege und Grenzen

203 geprüfte native Compilerabhängigkeiten (GCC 14.2.0), zwei synthetische Flugläufe, 1389 dazwischenliegende ausgewählte Taktvergleiche und 40 frische Wiederherstellungen. 40 unabhängige persistente Teilprojektionen (40 verschiedene Prüfsummen, 217–1010 Bytes), acht native Negativkontrollen mit gültiger Wiederholung und 27 unabhängige Negativkontrollen. Der vollständige erneute Regressionstest #379 ist bestanden (203 Compilerabhängigkeiten, 35 Teilprojektionen, 9 native und 27 unabhängige Ablehnungen). Die unabhängige Prüfung rekonstruiert logische IDs, Rumpfstatus und die ausgewählten Zustandsfelder, nicht die native Physik oder vollständige Kampf-KI. Der ausgewählte native Explosionsbesitzer wird geprüft, nicht als vollständiger Effektzustand aus der Forschungsdatei geladen. Keine Originalminen-Kampfbeobachtung, kein neuer historischer Fehler, keine neue Windows-/DOS-Ausführung, keine vollständige native Disk-Aktivierung oder Schreibfreigabe. Fabrik-/Gate-Erzeugung, gleichzeitige Geschwisterereignisse und umfangreiche KI bleiben eigene nächste Prüffälle.
