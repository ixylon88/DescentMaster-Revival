# FVI-09: Kann ein Geschoss eine Wand treffen, ohne sie zu berühren?

[PR #299](https://github.com/ixylon88/DescentMaster-Revival/pull/299) –
Fortsetzung von [FVI-08 / Texturkontakt](D1_FVI_TEXEL_KONTAKTPUNKT.md).
[Technische Detailreferenz und Reproduktion](../file-formats/D1_FVI_FOLDED_FACE_CONTACT.md).

## Flächen sind nicht immer eben

Eine Descent-Seite besitzt vier Eckpunkte, kann aber zwei räumlich
unterschiedliche Dreiecke enthalten. Jedes Dreieck hat dieselben
zugeordneten UV-Werte an der gemeinsamen Diagonale, ansonsten seine
eigene affine Abbildung. Die beiden lokalen Dreieckstypen 02 und 13
bezeichnen verschiedene Diagonalen; auf der Gegenseite eines Portals
kann sich die lokale Nummer bei identischer räumlicher Diagonale
ändern. In exakter Geometrie treffen sich die UV-Abbildungen stetig
entlang der gemeinsamen Kante. Die Fixkommarundung ist eine separate
Frage.

Für Flächentreffer im Inneren haben wir in FVI-08 bereits die falsche
Texel-Position nachgewiesen. An der Kante wird die Situation anders:
Dort befindet sich der normalprojizierte Punkt möglicherweise sogar
außerhalb des ausgewählten Dreiecks. Seine UV-Interpolation ist eine
Extrapolation; die alternative Dreiecksabbildung kann einen anderen
Texel liefern. Einfach alle Trefferpunkte entlang der Normalen zu
verschieben, wäre also keine saubere allgemeine Korrektur.

![Gefaltete Wand und geometrisch freier Kugelweg](figures/d1-fvi-folded-edge-clearance.svg)

## Der neue Fehler: verfrühter Durchlauf in die Kollisionslogik

Der erste Schritt der historischen Prüfung sucht den Kugelmittelpunkt
C an der um r versetzten Ebene. Danach wird der Punkt H auf die
Ebene projiziert. Liegt H außerhalb des Dreiecks, sucht Descent den
nächstgelegenen Punkt X auf der ersten verletzten Kante. Die
Entscheidung lautet: Abstand H–X höchstens r.

Dabei fehlt der bereits vorhandene **senkrechte Abstand r**. Für diesen
Kandidaten ist der tatsächliche Abstand vom Kugelmittelpunkt zur
Kante in exakter Geometrie

    Abstand(C,X)² = r² + Abstand(H,X)².

Das Problem ist nicht nur eine ungenaue Trefferzeit. Mit einer
synthetischen gefalteten, geschlossenen Portalwand zwischen zwei
Segmenten ist der vollständige Kugelweg frei:

| Größe | Wert |
|---|---|
| Kugelradius | 1/2 |
| Kleinster Abstand zum ebenen Dreieck | 9/16 = 0,5625 |
| Untere Abstandsschranke zum geneigten Dreieck | √(9/32) ≈ 0,5303 |
| Historischer Abstand des projizierten Punktes zur Kante | 23170/65536 ≈ 0,35355 |

Beide tatsächlichen Abstände sind **größer** als der Radius.
Trotzdem wird der gewöhnliche Kantentreffer akzeptiert. Der
Endpunkt setzt nur das einzelne erste Dreiecksbit, nicht das
zweite; die aggregierte Seitenmaske kann dabei frei bleiben.
Der zurückgegebene Mittelpunkt liegt noch im Ausgangssegment,
so dass kein Radius-null-Retry erforderlich ist.

Bei einer spielrelevanten Konfiguration könnte dies eine
Kollision an einer Stelle auslösen, an der geometrisch noch
genügend Platz ist. Eine konkrete Originalspielstelle haben wir
hier nicht gemessen.

## Warum der Bugfix nicht einfach ein weiterer Radiusvergleich ist

Eine Bewegung kann später tatsächlich eine Kante oder einen
Eckpunkt treffen. Ein pauschaler Ausschluss aller Kantentreffer
würde dann neue Fehler erzeugen. Die ursprüngliche gewöhnliche
Prüfung verwirft ausdrücklich den reinen Endpunktfall; die
Sonderroutine bei bereits gesetztem Startmaskenbit prüft dagegen
zwei geklemmte Näherungspunkte und liefert eine anders
hergeleitete Position. Bei normaler Waffenphysik ist diese
Sonderroutine deaktiviert. FVI-03 (unbelegte Parameter bei
fehlgeschlagenem Linienlöser) bleibt hiervon unabhängig.

Deshalb brauchen wir getrennte Begriffe für die Bewegung des
Kugelmittelpunkts, die getroffene geometrische Teilfläche
(Fläche, Kante, Ecke), den tatsächlichen Kontakt und die
Materialabtastung. Der bestehende Messzeuge soll diese Werte
später nur dort erfassen, wo sie wirklich gültig sind.

## Nachverfolgung und tatsächlich ausgeführte Prüfungen

- [DOS-Bug #52 – FVI-09](https://github.com/ixylon88/Descent/issues/52):
  eigener Befund für patch15a, ohne Änderung der 1.5-Referenz.
- [Win64-Audit #178](https://github.com/ixylon88/Descent-Win64/issues/178):
  erweitert um den tatsächlich reproduzierten Fall.
- Der lokale, unabhängig geschriebene [Python-Prüfer](../../modern/tools/verify_d1_fvi_folded_face.py)
  hat 22 exakte Quelltext-Blobs überprüft. Die Fixkommageometrie,
  das exakte Abstandszertifikat, UV-Eck- und Diagonalkontrollen und
  der extrapolierte UV-Fall bestehen.
- Der unveränderte gepinnte Win64-Kollisionskern wurde mit
  [einem synthetischen C++-Test](../../modern/tools/probe_d1_win64_folded_face.cpp)
  lokal unter GCC 14.2.0 und UBSan übersetzt und ausgeführt.
  Er meldet tatsächlich Wall am falschen Mittelpunkt.
  Drei Kontrollabfragen bestehen ebenfalls. Es wurden weder Windows-
  noch DOS-Spielprogramme gestartet.
- Die öffentliche Forschungs-CI erhält eine datenfreie
  Modellprüfung. Kein Workflow der privaten Spiel-Repositories
  wird gestartet.

Die echte DOS-Messung bleibt in [#50](https://github.com/ixylon88/Descent/issues/50)
vorgemerkt. Als Nächstes lohnt die geometrisch korrekte begrenzte
Kugel-Kanten-/Eckpunkt-Rechnung als unabhängige Referenz für
spätere Regressionstests, bevor wir irgendeine Verhaltensänderung
für 1.5a oder Win64 festlegen.

## Fortsetzung: unabhängige mathematische Referenz

[PR #300 – Endliche Kugelbewegung gegen Fläche, Kante und Ecke](D1_FVI_GEOMETRISCHE_REFERENZ.md)
verifiziert FVI-09 durch zwei unabhängige exakte Distanzformulierungen,
unterscheidet den falschen Treffer von tatsächlich späteren Treffern
und erfasst auch isolierte Tangentialkontakte.
