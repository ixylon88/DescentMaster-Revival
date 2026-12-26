# Wie Descent auf einen Treffer reagiert

Fortsetzung der [exakten Geometriereferenz](D1_FVI_GEOMETRISCHE_REFERENZ.md).
[PR #302](https://github.com/ixylon88/DescentMaster-Revival/pull/302) ·
[Research-Issue #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) ·
[Detailreferenz mit Reproduktion und Quellen](../file-formats/D1_WALL_RESPONSE_BOUNDARIES.md).

Bislang haben wir untersucht, **ob und wann** eine bewegte Kugel eine
Wand trifft. Die Physik muss anschließend entscheiden, was daraus
folgt. Ein geometrischer Treffer, das Reaktionsmodell und schließlich
der gespeicherte Spielzustand sind drei verschiedene Ebenen.

![Kantennormalen und Reaktionsphasen](figures/d1-wall-response-boundaries.svg)

## Die Normale an der Kante

Aus PR #300 kennen wir eine Kugel mit Radius 5/8. Beim echten
Kantentreffer liegt der Mittelpunkt seitlich 3/8 von der Kante und
1/2 über der Ebene entfernt. Der Richtungsvektor vom Berührpunkt
zum Mittelpunkt hat deshalb die Einheitsnormale (0,-3/5,4/5).
Die historische lokale FVI liefert dagegen die gespeicherte
Dreiecksnormale (0,0,1), auch wenn die Kantenprüfung den Kandidaten
liefert (FVI.C:1123–1249). Der historische Kandidat liegt darüber
hinaus zu früh, bei t=11/16 statt t=3/4.

Für eine normierte einfallende Geschwindigkeit v=(0,0,-1) erhalten
wir in exakter reeller Mathematik:

| Reaktion | Dreiecksnormale | Radiale Kantennormale |
| --- | --- | --- |
| Gleiten v - (v·n)n | (0,0,0) | (0,-12/25,-9/25) |
| Spiegeln v - 2(v·n)n | (0,0,1) | (0,-24/25,7/25) |

Das ist kein automatisch zu korrigierender Fehler. Die
Kantennormale ist das mathematische Kugelmodell, die Dreiecksnormale
Teil der historischen Reaktionsregel. Für einen gefalteten
einseitigen Minenraum müssten auch angrenzende Wände und gemeinsame
Kontakte berücksichtigt werden.

## Die Zeit ist nicht die Trefferzeit des Geometriemodells

PHYSICS.C:838–898 rekonstruiert die verbleibende Zeit aus der
realisierten und versuchten Weglänge. Mit T als bisher verbleibender
Zeit, A als versuchtem Weg und H als akzeptiertem Weg berechnet
der native Code T' = trunc(T(A-H)/A). Beim rückwärts gemeldeten
Wandkontakt werden Position und Segment zurückgenommen und T
bleibt erhalten. Eine ungültige Restzeit führt zum Zeit-Reset,
nicht automatisch zum Positions-Reset. Die ursprüngliche
Trefferposition bleibt für den Callback verfügbar.

Aus dem tatsächlich akzeptierten Weg und der verbrauchten Zeit
wird die positive normale Aufprallgeschwindigkeit bestimmt; sonst
wird die Scrape-Routine gerufen. Auch ein Treffer ohne zurückgelegten
Weg kann daher eine Wirkung auslösen. Bei Waffen und Trümmern
kann die Scrape-Routine zur eigentlichen Wandreaktion weiterleiten.
Ein lebendes Objekt klebt, gleitet oder prallt anschließend ab.
Die Reaktion verwendet die **Geschwindigkeit nach dem Callback**.
Für gleitende/reflektierende Objekte kann eine weitere Abfrage mit
der Restzeit folgen; die Grenze zählt belastete Versuche, nicht
ausnahmslos alle Abfragen (Proximity-Treffer sind ausgenommen).

## Was ein falscher FVI-Treffer bewirken kann

Wir nehmen den vollständig freien synthetischen Weg aus FVI-09
und setzen ausschließlich für diese Rechnung F=1/16 s, v_z=-25
und den historisch falsch gemeldeten Mittelpunkt z=1/2 ein. Die
unabhängige Geometrie endet frei bei z=7/16. Für die falsche Meldung
beträgt der akzeptierte Weg 24/25 des versuchten Weges.

Bei unveränderter Geschwindigkeit nach dem Callback, einem
überlebenden Objekt und freier anschließender Restbewegung:

| Ergebnis | Sofortiges v_z nach Reaktion | Im Frame gespeichertes v_z |
| --- | ---: | ---: |
| Kein Treffer | -25 | -25 |
| Gleiten | 0 | -24 |
| Abprallen | +25 | -23,005… |
| Kleben (separate Flag-Variante) | 0 | 0 |

Das negative gespeicherte v_z beim Abprallen ist kein Rechenfehler
der Tabelle: Wie schon PR #258 gezeigt hat, berechnet Descent
außer beim Kleben die Geschwindigkeit aus dem **gesamten Weg
des Frames**, nicht aus der unmittelbar reflektierten Geschwindigkeit.
Die anschließenden Positionskorrekturen können sogar den zuletzt
gespeicherten Ort noch ändern, ohne diese Rekonstruktion zu
wiederholen. Darum brauchen wir beim Laufzeitvergleich getrennte
Messpunkte vor/nach dem Callback, nach der Reaktion, am Ende der
Restbewegung und nach den späten Positionskorrekturen.

Ein weiterer bedingter Befund: Die schädliche Scrape-Funktion
verwendet das ursprüngliche FrameTime je erreichtem Callback.
Zwei hypothetische Aufrufe bei Schadensrate 8 und F=1/16 ergeben
je 1/2 Schaden vor den weiteren Filtern. Erst die Untersuchung
tatsächlich erreichter Aufrufsequenzen kann zeigen, ob und wie
dies praktisch ins Gewicht fällt.

## Stand und Vergleich

Python-Prüfung: sieben Original- und ein aktueller Win64-Git-Blob,
102401 axiale Kontaktpositionen mit je drei bedingten Reaktionen,
exakte Normalen- und Kontrollfälle, bestehende unabhängige
Geometrieprüfung aus #300 (240 Sweeps, 960 Präfixprüfungen).
Keine tatsächliche DOS- oder Win64-Ausführung der Reaktion;
keine Originalspieldaten. Win64s aktueller gemeinsamer
MoveBody-Quelltext enthält ausdrücklich die historische
Ganzframe-Rekonstruktion; die konkrete Handler- und Flag-Zuordnung
wird separat untersucht.

Der neue [übergeordnete Research-Tracker #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
hält die ausstehenden Vergleiche zusammen. FVI-09 bleibt
[DOS #52](https://github.com/ixylon88/Descent/issues/52),
[Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178)
bleibt das Audit; die tatsächliche historische Messung hängt
weiter am lokalen [DOS #50](https://github.com/ixylon88/Descent/issues/50).
Kein neu belegter eigenständiger DOS-Bug, keine Verhaltensänderung
oder Schreibfreigabe. Nächster Schritt: tatsächliche
objekt- und ressourcenabhängige Callbackpfade, insbesondere
Wandmaterial, Türreaktionen, Objektkollision und Retry-Entscheidung.

Die folgende [objekt- und materialabhängige Fortsetzung](D1_OBJEKT_MATERIAL_KOLLISION.md)
behandelt die Wand-Callbacks und zwei neu belegte DOS-Identitätsfehler
getrennt von den ausstehenden Objekt-Objekt-Impulsen.
