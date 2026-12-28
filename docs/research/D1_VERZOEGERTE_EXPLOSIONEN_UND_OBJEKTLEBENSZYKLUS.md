# Verzögerte Explosionen und Objektlebenszyklus (D1 1.5)

[Vorher: Smartbomben-Kinder](D1_SMART_KINDER_LAUFZEIT.md) ·
[Technische Referenz, Quellen und Testaufruf](../file-formats/D1_DELAYED_EFFECT_LIFECYCLE.md)

Der Zeitpunkt des tödlichen Treffers ist nicht der Zeitpunkt, zu dem
der Roboter aus der Welt verschwindet. Im normalen Einzelspielerpfad
wird ein unsichtbarer Zeitgeber erzeugt, die KI ausgeschaltet und der
Rumpf vorerst noch dargestellt. Ist der Zeitgeber abgelaufen, entsteht
die zweite Explosion an der **jetzigen** Position des Roboters.
Dann werden Inhalte freigesetzt, danach Trümmer erzeugt. Erst zur
Hälfte des zweiten Clips wird die Entfernung des Rumpfs veranlasst.
Das tatsächliche Freigeben eines Slots ist nochmals ein eigener Schritt;
ein zerstörtes Modell kann sogar erhalten bleiben.

![Zeitgeber, Freisetzung und Rumpfentfernung als getrennte Phasen](figures/d1-delayed-effect-lifecycle.svg)

## Timing und Objektspeicher

Bei konstantem Zeitschritt dt erreicht ein Zeitgeber mit anfänglicher
Restzeit L die Schwelle H beim ersten Update n=max(1, ceil((L-H)/dt)).
Die Viertelsekunde des unsichtbaren Zeitgebers und die halbe Cliplänge
der sichtbaren Explosion sind damit nicht identisch mit einer festen
Anzahl Bilder. Je nach vergebenem Slot läuft ein neues Objekt bereits
im Erzeugungsframe oder erst im nächsten Frame. Der Rest des überlaufenen
ersten Zeitschritts wird nicht als Zeitguthaben an den zweiten Timer
weitergereicht.

Zwei Fehlerfälle sind besonders wichtig:

- Kann der unsichtbare Zeitgeber nicht angelegt werden, wird die
  Entfernung sofort veranlasst. Die normale verzögerte Freisetzung
  entfällt.
- Scheitert erst die zweite Explosion, erfolgt die Freisetzung der
  Inhalte und der Versuch der Trümmererzeugung trotzdem; danach wird
  der Rumpf sofort zur Entfernung behandelt. Auch misslungene
  Trümmerallokationen verhindern nicht das Setzen der Rumpfmaske.

Ein angehängter Feuerball ist keine geometrische Kindtransformation.
Er besitzt einen eigenen Weltpunkt und seine eigene Lebensdauer.
Die Verknüpfung bestimmt, wann der Renderer ihn relativ zum Elternobjekt
aufruft. Verschwindet der Elternslot regulär, werden die Kinder
abgehängt, nicht zwangsläufig gelöscht.

## Trümmer und Gegenstände

Jedes erfolgreiche Bruchstück erbt Position, Orientierung, Texturwahl
und Ausgangsgeschwindigkeit. Es erhält eine zusätzliche zufällige
Geschwindigkeit mit Betrag 10–40, einen eigenen Radius, eine zur
Radiusrelation skalierte Masse und zwei Sekunden Lebensdauer.
Bei Platzmangel können Teile fehlen.

Explizite Roboterinhalte haben Vorrang. Andernfalls entscheidet eine
Zufallsziehung in 16 gleich großen Klassen über die Freigabe und eine
zweite Ziehung über die Stückzahl. Der gesamte Stapel kann unter
bestimmten Bedingungen unterdrückt oder in einen einzigen anderen
Gegenstand umgewandelt werden. Ein Gegenstand in zwei Segmentverbindungen
Entfernung zählt dabei auch hinter einer geschlossenen Tür — die Prüfung
benutzt Segmentnachbarschaft, nicht Sichtbarkeit. Der externe Ausgang
ist aber kein Segment. Genau hier befindet sich ein Quellfehler.

## Nachverfolgung

| DOS-Befund | Aussage |
| --- | --- |
| [#64 EXP-07](https://github.com/ixylon88/Descent/issues/64) | Verzögert zerstörtes Nichtroboterobjekt benutzt Roboterdaten für den Sound. |
| [#70 OBJ-01](https://github.com/ixylon88/Descent/issues/70) | Freigabeschleife kann zwei eigentlich freigebbare Trümmer nicht vollständig auswählen. |
| [#65 OBJ-02](https://github.com/ixylon88/Descent/issues/65) | Gespeicherte Trümmer bleiben vorhanden, aber ihr Zähler wird nach Restore nicht rekonstruiert. |
| [#68 DROP-01](https://github.com/ixylon88/Descent/issues/68) | Freigesetzter Roboter kann falschen Kollisionsradius behalten, abhängig vom Modell. |
| [#66 DROP-02](https://github.com/ixylon88/Descent/issues/66) | Unterdrückter Gegenstandsstapel liefert undefinierten Rückgabewert; Einzelspieleraufrufer ignoriert ihn. |
| [#69 DROP-03](https://github.com/ixylon88/Descent/issues/69) | Äußerer Ausgang (-2) wird in der Nachbarschaftssuche als Segmentindex behandelt. |
| [#67 ATT-01](https://github.com/ixylon88/Descent/issues/67) | Debug-Assertions der Abhängeliste vergleichen nicht, sondern weisen zu. |

Win64 überspringt negative Nachbarindizes und liefert definierte
Stapelresultate. Es verwendet eine eigene Belegungsrechnung und
Trümmervektorgröße; das geplante Speicherverfahren muss diese
Invarianten erhalten. Der historische Radius-Lookup wurde hingegen
bewusst übernommen, weshalb hierfür eine dokumentierte
Kompatibilitätsentscheidung erforderlich ist. Audits:
[#183](https://github.com/ixylon88/Descent-Win64/issues/183),
[#177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#184](https://github.com/ixylon88/Descent-Win64/issues/184).

Die Quellbefunde, synthetischen Modelle und zukünftigen Laufzeitmessungen
bleiben getrennt. Es wurden weder ein konkreter Originalspielabsturz
noch eine bestimmte sichtbare Abweichung im Port festgestellt.

Nächster sinnvoller Schritt: netzwerkabhängige Freisetzung,
Zufallsreihenfolge und Segment-/Tür-Auswahl getrennt vom
Einzelspielerpfad untersuchen; danach Bezug zu Wiederherstellung und
Objektidentitäten in den vorgesehenen Laufzeitvergleichen herstellen.

Weiter: [Mehrspieler: Gegenstandsfreisetzung, Segmentwahl und Zufallszustand](D1_MEHRSPIELER_GEGENSTANDSFREIGABE.md).
