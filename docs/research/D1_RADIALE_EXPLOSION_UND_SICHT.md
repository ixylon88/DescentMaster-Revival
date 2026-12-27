# Radiale Impulsübertragung und Sichtbarkeit von Explosionen

Fortsetzung von [PR #304 – Objekt-Objekt-Impuls](D1_OBJEKT_OBJEKT_IMPULS.md)
und Teil von [Research-Issue #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
Die [englische Detailreferenz](../file-formats/D1_RADIAL_EXPLOSION_EXPOSURE.md)
enthält den genauen Quellstand, Fixpunktarithmetik, Lebenszyklus,
Sichtvertrag, Eigentümerbedingungen und Prüfergebnisse.

![Sichtbarkeit einer Explosion durch Gitter und Türen, linearer Schadensabfall und Rotationsinput](figures/d1-radial-exposure-and-visibility.svg)

## Eine Explosion ist keine Kugel im streng euklidischen Sinn

Eine radiale Explosion erzeugt zunächst ein Feuerballobjekt. Erst wenn
dieses erzeugt werden konnte und die maximale Schadensstärke positiv
ist, folgt die radiale Schleife. Ihre sichtbare Größe und Vclip-Lebenszeit
bestimmen nicht die Reichweite des Schadens. Die Schleife durchläuft
aktuell lebende beziehungsweise noch vorhandene Slot-Datensätze,
prüft die Empfängertypen, den Abstand der Mittelpunkte und die Sicht.

Der Abstand ist die schnelle Vektornorm der historischen Engine.
Für sortierte Absolutwerte a ≥ b ≥ c ergibt sich näherungsweise

$$
d_q = a + \frac{3}{8}b + \frac{3}{16}c.
$$

Exakt werden die Zwischenwerte b/4 und c/8 ganzzahlig abgerundet
und der Summand um seine abgerundete Hälfte erhöht. Ein Vektor
(4,3,0) besitzt euklidische Länge 5, aber schnellen Abstand 5,125.
(3,3,3) besitzt dagegen schnellen Abstand 4,6875, weniger als seine
euklidische Länge. Die schnelle metrische Näherung ist eine bewusste
Eigenschaft der historischen Engine, kein allein dadurch belegter Bug.

Wenn d_q < R und die Sichtprüfung erfolgreich ist, gilt idealisiert:

$$
D(d_q)= D_{\max}(1-d_q/R),\quad
F(d_q)= F_{\max}(1-d_q/R).
$$

Die exakte Rechnung erfolgt mit Fixpunkt-Multiplikation und -Division.
Bei d_q = R ist der Empfänger ausgeschlossen. Der radiale Richtungsvektor
wird mit derselben schnellen Norm normalisiert. Der Impuls ist
instantan; die Geschwindigkeit ändert sich durch die inverse Masse,
nicht noch einmal durch FrameTime. Bei einem exakt gemeinsamen
Mittelpunkt erhält das Objekt den maximalen Schaden, aber keine
translatorische Richtungswirkung, da der Verschiebungsvektor null ist.

Beispiel Spielertod-Explosion: maximale Stärke 50, Radius 40,
maximaler Kraftbetrag 150. Bei schnellem Abstand 20 ergeben sich
25 Schaden und 75 Kraft. Ein schwereres Objekt erhält bei demselben
Richtungsimpuls eine geringere Geschwindigkeitsänderung.
Ein Boss kann im Gegensatz zum Rammstoßpfad auch hier geschoben und
gedreht werden, selbst wenn andere Schadensbedingungen eine Wirkung
auf die Schilde verhindern.

## Weshalb ein Gitter nicht zwingend vor Explosionen schützt

Die historische Explosionssicht verwendet FQ_TRANSWALL statt
FQ_TRANSPOINT. Eine als transparente Wand klassifizierte Seite ist
damit vollständig passierbar, unabhängig vom getroffenen Texturpixel.
Eine öffnende Tür kann diese Klasse sogar ohne gesetztes
Transparenzflag erhalten, bevor sie physisch durchfliegbar ist.
Eine andere undurchsichtige Wand auf der weiterführenden Sichtlinie
blockiert allerdings. Andere Roboter oder Gegenstände sind keine
Sichtblocker dieser Abfrage. Durch passierbare Wände entsteht keine
zusätzliche Abschwächung; die Sicht ist ein Ja/Nein-Prädikat.

Ein wesentlicher Unterschied: Die allgemeine Sichtfunktion fordert
einen Radius von 16 Fixpunkt-Rohwerten an. Weil das Feuerballobjekt
keine Wandkollision aktiviert, setzt FVI dessen **wirksamen** Radius
auf null. Ein Projektil als Quelle derselben Sichtfunktion behält
die 16 zunächst. Die aktuell geprüfte Win64-Sichtfunktion verwendet
bei einer Explosion dagegen weiterhin 16. Das ist ein belegter
Vertragsunterschied, kein bereits beobachteter Win64-Fehler.
Ein gezielter Grenzvergleich geometrischer Treffer bleibt ausstehend.

## Drei getrennte historische Befunde

- **[EXP-04 / DOS #58](https://github.com/ixylon88/Descent/issues/58):**
  Die bereits in #172 bemerkte historische Achsen-Asymmetrie hat nun
  ein eigenes Bug-Issue. Durch eine fehlende Klammerung werden beim
  eigenen Explosionsurheber die Komponenten Y und Z des Rotationsinputs
  geviertelt, X nur halbiert. Bei fremdem Urheber werden alle
  geviertelt, ohne Urheber alle halbiert. Die translatorische Wirkung
  bleibt in allen drei Fällen vollständig. Win64 bildet das historische
  Verhalten ausdrücklich nach. Eine symmetrische Korrektur ist für
  patch15a vorgesehen und für den Port als Kompatibilitätsentscheidung
  zu behandeln.
- **[EXP-05 / DOS #59](https://github.com/ixylon88/Descent/issues/59):**
  Der Explosionsfilter verwendet Typ und Roboter-ID im aktuellen
  Eigentümerslot statt die gespeicherte Identität zu prüfen. Wird ein
  Schütze gelöscht und derselbe Slot neu belegt, kann die Explosion
  deshalb eine andere Menge von Robotern als betroffen einstufen.
  Andere Generation trotz gültigem Index – unabhängig vom bereits
  erfassten eigentümerlosen EXP-01 (#45). Die konkrete historische
  Laufzeitfolge wurde nicht beobachtet. Im geprüften Win64-Pfad werden
  Roboter angehängt und ihre Metadaten bleiben erhalten.
- **[EXP-06 / DOS #60](https://github.com/ixylon88/Descent/issues/60):**
  Wenn eine akzeptierte tödliche Schadenswirkung keinen Urheber hat,
  subtrahiert der ursprüngliche Code den Nullzeiger von der Basis des
  Objektarrays. Das ist keine zulässige Ermittlung eines Objektindex;
  der dokumentierte Sentinel wäre -1. Die nachgelagerte Netzwerk-
  Behandlung des Sentinels muss separat qualifiziert werden.
  Kein ursprünglicher Absturz oder bestimmter resultierender Index
  behauptet. Im inspizierten Win64-Schadenspfad existiert dieser
  Nullzeiger-Indexausdruck nicht.

Alle drei einzeln für patch15a erfasst und mit
[Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183),
[#178](https://github.com/ixylon88/Descent-Win64/issues/178),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182) und
[#156](https://github.com/ixylon88/Descent-Win64/issues/156) verknüpft.

## Prüfergebnisse

13 DOS- und 7 Win64-Quellblobs bytegenau bestätigt. Datenfreies Modell:
648 Abstands-/Sicht-/Abfallfälle, 184 Normierungs- und Symmetriefälle,
16 Wandklassifikationen, 32 Sichtfälle, 16 Materialfälle, 8 Radius-
und Abstandsgrenzkontrollen, 1029 Rotationsinputs sowie Eigentümer-,
Attributions- und Allokationskontrollen. Die bisherigen drei
Kollisionsprüfer von #302–#304 wurden ebenfalls lokal erfolgreich
ausgeführt. Das SVG aus #304 konnte nach Rückkehr der Shell nun
nachträglich gerastert und kontrolliert werden. Auch das neue SVG wurde gerastert und kontrolliert. Keine DOS-/Win64-
Spieleausführung, keine Veränderung am Editor oder Spiel.

Als Nächstes: **Smartbomben-Kinder** – Auswahl nach erfolgter
Radialwirkung, Sicht, Zufallsreihenfolge, Weitergabe des Eigentümers,
Kapazität, anfänglicher Abprall und Zielaktualisierung.
Dabei bleiben EXP-01 (#45) und EXP-02 (#48) erhalten. Der äußere
Explosionswrapper kann den Kindselektor auch bei fehlgeschlagener
Feuerballallokation anfordern; die Anforderung ist nicht gleich der
tatsächlich erfolgreichen Kinderschöpfung. Die tatsächlichen Vergleiche
bleiben in #301 offen, erster lokaler DOS-Messzeuge #50.

Die statische Fortsetzung zur [Smart-Kind-Erzeugung und
Zielidentität](D1_SMART_KINDER_LAUFZEIT.md) liegt in PR #306 vor.
