# Mehrspieler: Gegenstandsfreisetzung, Segmentwahl und Zufallszustand

[Vorher: verzögerte Explosionen](D1_VERZOEGERTE_EXPLOSIONEN_UND_OBJEKTLEBENSZYKLUS.md) ·
[Technische Referenz, Quellen und Testaufruf](../file-formats/D1_MULTIPLAYER_DROP_CONTRACTS.md)

Die Freisetzung von Roboterinhalten ist im Mehrspieler zeitlich anders
geordnet als im Einzelspieler. Der Eigentümer eines Roboters entscheidet
über seine Inhalte bereits beim Todesereignis, bevor die verzögerte
Sekundärexplosion entsteht. Feste Koop-Schlüssel werden hingegen lokal
freigesetzt und erhalten keine Startgeschwindigkeit. Die verzögerte
Einzelspieler-Freisetzung wird nicht nochmals ausgeführt.

Eine ganz andere Art der Freisetzung ist der Ersatz von Tarnung oder
Unverwundbarkeit nach deren Ablauf in einem nicht-kooperativen Spiel.

![Zwei Wege der Gegenstandsfreisetzung – Todesereignis oder Powerup-Ablauf](figures/d1-multiplayer-drop-contracts.svg)

## Segmentwahl: ein Graph, keine geometrische Entfernung

Die Suche soll ein Segment in 10 bis 19 Segmentverbindungen Entfernung
von einem verbundenen Spieler finden. Bei ausbleibendem Ergebnis wird
die gesuchte Distanz stufenweise bis sechs reduziert. Eine
Segmentverbindung kostet in der Suche immer einen Schritt, unabhängig
von ihrer metrischen Länge. Die Seitenreihenfolge wird jeweils durch
zwei Zufallsziehungen verändert.

Es gilt eine andere Türregel als bei der tatsächlichen Bewegung:
vorausgesetzt wird der Besitz aller Schlüssel. Versperrte Türen und
geschlossene Wände werden ausgeschlossen, aber das ist keine
momentane FVI-Sichtprüfung. Die Suche muss zudem eine tatsächlich
vorhandene Verbindung voraussetzen. Bei einer Breitensuche ist
die kürzeste Distanz des Startsegments immer null; der Start
darf nicht noch einmal als neu entdeckt eingereiht werden.
Der Zustand einer leeren Warteschlange muss ausdrücklich erkannt werden.
Auch ein vollständig erfolgloser Suchversuch ist kein Segment.

Für die anschließende Ortswahl wird ein Punkt vom Zentrum in
Richtung einer Ecke bestimmt. Der Rohwert der zweiten Zufallsziehung
entspricht im Festkommaformat einem Anteil von null bis knapp unter
einem Halb. Der Ersatzgegenstand wird an diesem Ort neu verknüpft und
mit Startgeschwindigkeit null abgelegt.

## Gleicher Seed ist nicht gleicher Zustand

Die normale Netzwerkfreisetzung trennt die Auswahl der Inhalte vom
eigentlichen Erzeugungsvorgang. Ein fester Startseed dient der
Wiederholbarkeit der Geburt; die zufällige Typauswahl verwendet
hingegen eine zeitbasierte Initialisierung. Weil DOS einen gemeinsamen
Zufallszustand verwendet, beeinflussen diese Resets auch andere
spätere Spielereignisse.

Ein fester Seed reicht für Konsistenz jedoch nicht aus: Der Ursprung
verwendet die Bewegung des Roboters, die rekonstruierende Instanz
startet mit einer Nullbewegung als Ausgangsgröße. Außerdem können
auf zwei Instanzen unterschiedlich viele Objektslots frei sein.
Selbst gleiche Zufallsziehungen und gleiche Sollanzahl garantieren
deshalb keine identische Bewegung oder tatsächliche Anzahl
erzeugter Objekte. Lokale Objektnummer und logische Identität sind
zu unterscheiden.

## Neue getrennte DOS-Befunde

| Befund | Bedeutung |
| --- | --- |
| [NET-01 / #71](https://github.com/ixylon88/Descent/issues/71) | Fehlende Wand zu spät erkannt. |
| [NET-02 / #72](https://github.com/ixylon88/Descent/issues/72) | Zulässigkeit der Wand ersetzt irrtümlich die Prüfung einer tatsächlichen Segmentverbindung. |
| [NET-03 / #74](https://github.com/ixylon88/Descent/issues/74) | Startsegment der Breitensuche nicht als entdeckt markiert. |
| [NET-04 / #80](https://github.com/ixylon88/Descent/issues/80) | Leere Suchwarteschlange wird nicht korrekt behandelt. |
| [NET-05 / #75](https://github.com/ixylon88/Descent/issues/75) | Keine definierte Kapazitätsregel bei voller Suchwarteschlange. |
| [NET-06 / #79](https://github.com/ixylon88/Descent/issues/79) | Fehlgeschlagenes Suchergebnis wird vor der Wiederholungsentscheidung als Segment behandelt. |
| [NET-07 / #77](https://github.com/ixylon88/Descent/issues/77) | Ersatzwahl erfüllt die beabsichtigte zulässige Segmentmenge nicht vollständig. |
| [NET-08 / #78](https://github.com/ixylon88/Descent/issues/78) | Erfolgreiche Teilallokationen bleiben ohne vollständige Identitätszuordnung. |
| [NET-09 / #76](https://github.com/ixylon88/Descent/issues/76) | Gemeinsamer Seed, aber unterschiedliche Ausgangsbewegung. |
| [NET-10 / #73](https://github.com/ixylon88/Descent/issues/73) | Feste Koop-Schlüssel können die Freigabe der Robotereigentümerschaft überspringen. |

Die Unterschiede sind statisch belegt, nicht im Originalspiel beobachtet.
Insbesondere wurde kein tatsächlicher Kapazitätsfehler eines ausgelieferten
Levels und kein konkreter Mehrspieler-Desync gemessen.

In Win64 gibt es bereits separate Zufallsströme und explizite Ergebnisse
der Einzelspieler-Freisetzung. Mehrspieler liegt aber außerhalb des
ersten Release-Umfangs: [Win64 #213](https://github.com/ixylon88/Descent-Win64/issues/213)
bündelt die späteren Prüfpflichten. Keine neue Port-Fehlerbehauptung;
die laufende Entwicklung benötigt keinen Mehrspielerumbau.

Der neue datenfreie Prüfer vergleicht 5120 Wurzelfälle kleiner Graphen
mit einer unabhängigen Distanzberechnung, 28 Seitentypen,
131072 Auswahlwerte, 125 Budgetkombinationen und 32 symbolische
Ereignisfolgen. Er prüft mathematische Verträge, keine Netzwerkverbindung
oder Originalausführung. Sechs bisherige Prüfer bestanden ebenfalls.

Nächster sinnvoller Schritt: **Objektidentität und Kontrollzustand beim
Levelwechsel, Respawn und Wiederherstellen** – zunächst ausschließlich
im Einzelspieler – als Abschluss der bisherigen Lebenszyklusketten
und Vorbereitung der Laufzeitvergleiche.
