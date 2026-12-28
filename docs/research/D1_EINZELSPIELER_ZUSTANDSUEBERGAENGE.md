# Objektidentitäten und Kontrollzustände im Einzelspieler

Die zentrale Erkenntnis: Levelwechsel, Respawn und Restore sind drei
verschiedene Zustandsübergänge. Ein neues Schiff im selben Level ist
nicht dasselbe wie ein neuer Level, und ein Spielstand ist nicht
automatisch ein exakter Mitschnitt des nächsten Simulationsschritts.
Die bisherige [Mehrspieler-Untersuchung](D1_MEHRSPIELER_GEGENSTANDSFREIGABE.md)
bleibt separat; hier geht es um die registrierte Einzelspielerversion 1.5.

![Drei Übergänge: Levelwechsel, Respawn und Restore mit verschiedenen Identitäts- und Zustandsgrenzen](figures/d1-single-player-transitions.svg)

## Was bleibt tatsächlich erhalten?

Beim Levelwechsel entsteht ein neuer Objektbestand mit neu vergebenen
Signaturen. Beim gewöhnlichen Respawn (Reaktor intakt, noch ein Leben)
bleibt die Mine dagegen erhalten: Schlüssel, bereits freigesetzte
Gegenstände, nicht explodierende Roboter und normale Proximity-Minen
bleiben; andere Projektile, Feuerbälle, Trümmer und explodierende
Objekte werden beseitigt. Ein noch nicht ausgeführter Freisetzungstimer
kann dabei entfallen. Das Spielerobjekt erhält ein neues Schiff, aber
nicht automatisch eine neue Objektsignatur. KI-Pfade werden
zurückgesetzt, Fabriken deaktiviert. Tod ohne verbleibendes Leben oder
nach Reaktorzerstörung sind gesonderte Zweige.

Beim Restore lädt DOS zuerst den Level und überlagert ihn anschließend
mit den gespeicherten Zuständen, darunter die ursprünglichen
Objektslots und ihre Signaturen. Der Spielername stammt weiterhin vom
aktiven Piloten. Der Allokator und die Segmentverkettungen werden
rekonstruiert; nicht jeder ehemalige Kontrollzustand wird exakt
erhalten. Fusion-Ladung und gewisse Waffenuhren werden neu initialisiert;
der vollständige Zufallszustand fehlt. Ein logischer DIFF benötigt daher
nicht nur Objektinhalte, sondern auch Identitäten, Löschungen, Geburten,
Reihenfolgen, Zeitgeber und noch ausstehende Aktionen.

Das historische Speichern selbst kann einen gerade morphenden Roboter
in der laufenden Welt vorzeitig fertigstellen. Das ist eine explizite
Normalisierung im Quelltext, keine neu behauptete Fehlfunktion. Für
Win64 wäre dagegen eine rein beobachtende Aufnahme des partiellen
Morph-Zustandes wünschenswert: Speichern und anschließendes Fortsetzen
soll bei gleicher Pause keinerlei zusätzliche Spielwirkung haben.

## Fünf neue, getrennt erfasste Quellbefunde

| Befund | Bedeutung |
| --- | --- |
| [RSP-01 / DOS #81](https://github.com/ixylon88/Descent/issues/81) | Bei anhaltend fehlgeschlagener Kameraerzeugung ist der Viewer nur ausgeliehen. Der Todesschritt benutzt und löscht ihn trotzdem wie eine eigene Kamera. Bedingter Quellfehler; kein beobachteter Absturz. |
| [LVL-01 / DOS #83](https://github.com/ixylon88/Descent/issues/83) | Der neue Level setzt Sekunden, aber nicht die bereits aufgelaufenen Levelstunden zurück. Bei einem Respawn darf die Levelzeit dagegen erhalten bleiben. |
| [RST-01 / DOS #82](https://github.com/ixylon88/Descent/issues/82) | Bei dem weiterhin eingelesenen historischen Zwischenlevel-Modus wird der neue Level vor Einlesen der gespeicherten Schwierigkeit initialisiert. Der normale Registered-1.5-Spielstand wird nicht in diesem Modus produziert. |
| [RST-02 / DOS #85](https://github.com/ixylon88/Descent/issues/85) | Die Prüfung, ob der Pilotfortschritt aktualisiert wird, verwendet vor Einlesen das alte statt des gespeicherten Cheat-Flags. |
| [RST-03 / DOS #84](https://github.com/ixylon88/Descent/issues/84) | Der Lunacy-Restore schaltet ein, aber bei gespeichertem Aus nicht entsprechend aus; alte Roboter-Firing-Parameter können im laufenden Spiel verbleiben. |

Alle fünf DOS-Issues tragen das Bug-Label und zielen auf patch15a;
die historischen Quellen bleiben unverändert. Win64-Audits
[#177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#183](https://github.com/ixylon88/Descent-Win64/issues/183),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141) und
[#176](https://github.com/ixylon88/Descent-Win64/issues/176) sind ergänzt.
Win64s Todessicht ist ein eigenständiger Zustand statt eines geliehenen
Objektpool-Slots. Die genaue Auswahl der beim Respawn verbleibenden
Projektile, Effekte, KI-Pfade und Pending Drops bleibt ein
Laufzeitvergleich, kein behaupteter beobachteter Fehler.

Die [technische Detailreferenz](../file-formats/D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md)
enthält Quellenstellen, die genaue Übergangsmatrix, Grenzen und den
reproduzierbaren Prüfaufruf. [Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
bleibt offen: historische Laufzeitbeobachtung und erste
Simulationsentscheidungen beim Übergang vergleichen. Keine
Originalspielausführung und keine neue Speicher-Schreibfreigabe.

Nächster Schritt: die konkreten Rücksetz- und Wiederherstellungspfade
der Wand-, Tür-, Trigger-, Reaktor- und Fabrikzustände einschließlich
abgeleiteter Seiteneigenschaften und aktiver Listen. Erst danach
übergreifend die Speichergrenzen zusammenführen.
