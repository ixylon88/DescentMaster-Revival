# Eine exakte geometrische Referenz für endliche Kugelbewegungen

[PR #300](https://github.com/ixylon88/DescentMaster-Revival/pull/300) –
Fortsetzung von [FVI-09 / gefaltete Wand](D1_FVI_GEFALTETE_WAND_KANTENTREFFER.md).
[Technische Detailreferenz, Beweise, Reproduktion](../file-formats/D1_FVI_SWEPT_TRIANGLE_REFERENCE.md).

Wir wollen noch keine historische FVI-Routine ersetzen. Stattdessen
benötigen wir eine unabhängige mathematische Antwort darauf, ob und wann
eine Kugel eine endliche Wandfläche tatsächlich berührt. Dann können
wir spätere Messungen aus Descent-DOS und Win64 einordnen, ohne eine
der beiden Implementierungen zur Wahrheit zu erklären.

![Echter später Kantentreffer und isolierter Tangentialkontakt](figures/d1-fvi-swept-triangle-reference.svg)

## Fläche, Kante und Ecke werden getrennt geprüft

Der Kugelmittelpunkt bewegt sich auf einer Strecke
P(t)=P0+t(P1-P0), wobei t zwischen 0 und 1 liegt. Für jedes geschlossene
Dreieck gibt es sieben geometrische Teilbereiche: Fläche, drei Kanten
und drei Eckpunkte. Zu jedem Bereich berechnen wir den orthogonalen
Fußpunkt und das Zeitintervall, in dem dieser tatsächlich zum
betrachteten Bereich gehört. Eckpunkte sind konstante Kandidaten.

Für einen gültigen Fußpunkt X(t) ist der tatsächliche Abstandstest

    g(t) = |P(t)-X(t)|²-r² <= 0.

Diese Funktion ist quadratisch. Ihre Koeffizienten und die Grenzen der
gültigen Zeitintervalle lassen sich exakt rational berechnen. Wir finden
die erste Nullstelle, ohne an allen Stellen der Bewegung abtasten zu
müssen. Berührung ist eingeschlossen; ein bereits am Anfang
überlappender oder gerade berührender Ball wird gesondert bezeichnet,
nicht automatisch als neuer Zusammenstoß.

Der wesentliche mathematische Trick: Statt nur den Endpunkt zu prüfen,
fragen wir, ob im gesamten **Präfix [0,T]** ein Kontakt existiert.
Diese Aussage ist monoton. Damit können wir auch eine irrationale erste
Kontaktzeit zwischen zwei exakt bestimmten rationalen Zeiten einklammern.
Bei 48 Halbierungsschritten beträgt die Intervallbreite 2^-48.
Ist die Zeit rational, erhalten wir sie exakt und können auch
Kugelmittelpunkt, Kontaktstelle und Dreieckszuordnung exakt bestimmen.
Bei nicht auflösbarer irrationaler Zeit geben wir bewusst keine
scheinexakte geometrische Kontaktposition aus.

## Zwei historische Verhaltensweisen lassen sich jetzt unterscheiden

| Versuch | Geometrische Referenz |
|---|---|
| FVI-09, vollständig freier Weg an gefalteter Wand | Kein Kontakt |
| Echter später Kantentreffer | Kontakt bei t=3/4, historisches Modell bei t=11/16 |
| Isolierter Tangentialkontakt am Eckpunkt | Kontakt exakt bei t=1/3, Endpunkte sind frei |

Der echte Kantentreffer ist bewusst mit exakt darstellbaren 16.16-Werten
konstruiert: Kugelradius 5/8, tangentialer Abstand 3/8. Im senkrechten
Schnitt ist der korrekte Höhenabstand bei Berührung daher 1/2,
nicht 5/8. Die historische gewöhnliche Routine trifft zu früh,
aber die Bewegung muss **nicht** vollständig zugelassen werden.
Das ist entscheidend für den späteren 1.5a-Fix: Wir dürfen nicht
einfach alle gewöhnlichen Kantentreffer unterdrücken.

Der Tangentialfall ist ebenfalls interessant. Für ein beliebiges
rationales mathematisches Beispiel mit Radius 1/2 ergibt sich
g(t)=(1-3t)². Die Funktion ist nur bei t=1/3 null und an beiden
Endpunkten positiv. Ein Test durch diskrete Abtastung könnte diese
Berührung vollständig übersehen. Das sagt noch nichts darüber aus,
welche Berührungen das historische Spiel als Impuls behandeln soll.

## Kontrolle mit einem anderen mathematischen Ansatz

Die neue Referenz wird nicht nur mit sich selbst verglichen.
Eine zweite Rechnung bestimmt direkt den minimalen räumlichen
Abstand zwischen der Bewegungsstrecke und einem Dreieck über einen
dreidimensionalen Parameterbereich (Dreiecksprisma). Sie löst
kleine exakte lineare Gleichungssysteme auf seinen Teilbereichen.
Damit prüft sie die Kontaktentscheidung unabhängig von der
quadratischen Zeitrechnung und der Halbierung.

240 deterministische synthetische Bewegungen, 960 Vergleiche der
Präfixentscheidung, zusätzliche Zeitintervallkontrollen und der
Vergleich bei umgekehrter Dreieckswindung bestanden:
157 vollständig frei, 29 am Anfang überlappend und 54 spätere
Treffer, von denen 53 irrationale Zeiten besitzen.
Die benannten Randfälle ergänzen die statistisch nicht getroffenen
Anfangsberührungen, Mehrfachkontakte, Nullradius und Nullbewegung.

## Was bedeutet das für unsere Forschung?

Das neue [Referenzprogramm](../../modern/tools/verify_d1_swept_triangle_reference.py)
arbeitet mit rationalen Zahlen und ist absichtlich kein
Spielcode für Watcom. Es setzt geschlossene zweiseitige Dreiecke
voraus. Türlogik, erlaubte Richtung, UV-Abtastung, Reaktion, Rundung
und eventuelle Kompatibilitätsregeln bleiben separate Fragen.
Mehrere gleichzeitig berührte Dreiecke oder Kanten werden nicht
durch eine willkürliche Reihenfolge auf einen Treffer reduziert.

Wir haben [DOS #52](https://github.com/ixylon88/Descent/issues/52)
und [Win64-Audit #178](https://github.com/ixylon88/Descent-Win64/issues/178)
damit um ein unabhängiges mathematisches Regressionskriterium ergänzt,
ohne einen neuen eigenständigen historischen Fehler zu behaupten.
Keine Änderung an den Spielrepositories oder am Schreibschutz des Editors.
Die neue datenfreie Prüfung wird in der öffentlichen Forschungs-CI
ausgeführt. Der reale DOS-Messlauf bleibt in [#50](https://github.com/ixylon88/Descent/issues/50)
vorgemerkt.

Als Nächstes lohnt die Zuordnung dieser geometrischen Referenz zur
tatsächlichen FVI-Ergebnis- und Reaktionslogik: welche Trefferzeiten,
Normalen und Kontaktidentitäten die Physik verwendet und welche
historischen Sonderfälle absichtlich beibehalten werden müssten.

**Fortsetzung:** [historische Kollisionsreaktion und verbleibende Frame-Zeit](D1_HISTORISCHE_KOLLISIONSREAKTION.md).
Die offenen historischen Laufzeitvergleiche werden in
[Research-Issue #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) gebündelt.
