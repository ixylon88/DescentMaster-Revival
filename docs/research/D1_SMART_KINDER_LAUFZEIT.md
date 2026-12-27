# Smartbomben-Kinder: Zielauswahl und Geburt im laufenden Frame

[PR #306](https://github.com/ixylon88/DescentMaster-Revival/pull/306) ·
[Englische Detailreferenz mit Quellstellen und Prüfer](../file-formats/D1_SMART_RUNTIME_CONTRACTS.md) ·
[Radiale Explosion und Sicht (#305)](D1_RADIALE_EXPLOSION_UND_SICHT.md).

![Reihenfolge der Smart-Kind-Erzeugung, Verteilung der Zielwahl und Referenzfehler](figures/d1-smart-runtime-contracts.svg)

## Eine Explosion und sechs Versuche

Die Explosionswirkung geht der Zielauswahl voraus. Nicht einmal
eine fehlgeschlagene Feuerballallokation verhindert den Aufruf
des Kindselektors. Der Kindselektor verwendet Position und Segment
des Smart-Projektils, nicht zwangsweise den expliziten Ursprung
der Radialwirkung (besonders bei der Volatil-Wand-Reaktion).
Die historischen doppelten Ablaufrufe (EXP-02 / DOS #48)
können zweimal sechs Versuche anfordern, nicht garantiert
zwölf erfolgreiche Kinder.

Es werden höchstens die ersten 30 geeigneten Objekt-Slots
aufgenommen, nicht die nächsten 30 im geometrischen Sinn.
Der schnelle Abstand muss strikt kleiner als 150 sein;
zusätzlich gilt die Explosionssicht durch ganze transparente
Wände (hier mit Waffenquelle, nicht Feuerball). Die Zielmenge ist
nicht von der Kamera abhängig. Tarnung, Urheber und Spielmodus
verändern die Zulassung. Das Kind prüft später erneut, ob es sein
ursprüngliches Ziel verfolgen kann.

Für Listenlänge N > 0 und 15-Bit-Zufallswert u gilt

    j = floor(u * N / 32768).

Bei N = 30 verteilen sich die Rohwerte auf acht Intervalle
mit 1093 und 22 mit 1092 ganzzahligen Werten. Das ist eine
Aussage über die Indexabbildung, keine Behauptung über
Unabhängigkeit aufeinanderfolgender Zufallswerte. Die Liste
bleibt für alle sechs Versuche gleich; ein Ziel darf mehrfach
gewählt werden.

Mit Ziel benötigt jeder Versuch unmittelbar eine Zielziehung
und drei Richtungsziehungen, ohne Ziel nur die drei
Richtungsziehungen. Damit ergeben sich bei normaler Rückkehr
24 bzw. 18 direkte Zufallsaufrufe, auch wenn erst danach die
einzelne Allokation scheitert. Nur Versuch 0 fordert den
Erzeugungston an. Im Mehrspielerbetrieb wird der gemeinsame
Zufallszustand sogar **vor** der Smart-ID-Prüfung bei Eintritt
in den Selektor auf 8321 gesetzt. Das kann also auch bei einer
anderen nicht-null Explosionsquelle vorkommen. Kein
automatischer Bug: mögliche Synchronisationsabsicht und
tatsächliche Folgen müssen gesondert beurteilt werden.
Win64 verwendet eine eigene Waffen-Zufallsfolge; gleiche
lokale Ziehungsanzahlen allein garantieren keinen gleichen Verlauf.

## Welches Kind bewegt sich zuerst?

DOS durchläuft die physischen Objektslots in aufsteigender
Reihenfolge. Ein während dieses Durchlaufs erzeugtes Kind
in einem späteren Slot kann sofort den ganzen FrameTime-Abzug
und eine Bewegung erhalten. Ein Kind in einem bereits besuchten
Slot muss bis zum nächsten Durchlauf warten. Beide besitzen
dennoch dieselbe Erzeugungs-Spielzeit dieser Explosion.
Bei Win64 können an die laufende Projektilliste angehängte
Kinder im selben Tick verarbeitet werden; der physische
DOS-Cursor ist nicht automatisch erhalten.

Ist S die nominale Geschwindigkeit, starten die Kinder mit
S/4, bei gesetztem Thrust zusätzlich halbiert (ganzzahlige
Abrundung für S >= 0). Der Bounce-Flag schützt anfangs vor
der üblichen Wandreaktion; nach dem strikt überschrittenen
Zeitfenster von 0,125 s wird er bei einem erreichten aktiven
Homing-Controller gelöscht. Keine allgemeine Immunität gegen
Objektkontakte. Eine neue Suche nach verlorenem Ziel ist
an die Modulo-4-Phase gebunden. Das lokal neu gewählte Ziel
wird nicht in die ursprüngliche Startreferenz zurückgeschrieben.
Die exakte erste Bewegung und erste Lenkung hängen daher
nicht allein vom Alter oder einem Bild ab.

## Drei eigenständige historische Befunde

- **SMT-01 – [DOS #61](https://github.com/ixylon88/Descent/issues/61)**:
  Bereits in #169 erkannte Elternketten-Falle. Die Erzeugung
  des neuen Kindes geht der Verfolgung der Elternkette
  voraus; deren gespeicherte Identität wird nicht überprüft.
  Bei Wiederbelegung kann falsche Eigentümerzuordnung
  entstehen; bei einer bedingten Selbstalias-Konstellation
  gibt es keine garantierte Terminierung. Kein beobachteter
  DOS-Hänger. Win64 traversiert diese Elternkette im
  untersuchten Spieler-Smart-Pfad nicht.
- **HOM-01 – [DOS #62](https://github.com/ixylon88/Descent/issues/62)**:
  Der gespeicherte Zielslot allein belegt kein fortbestehendes
  Ziel; sogar ein inzwischen freier Slot mit alter Position
  oder ein anderes Objekt kann bei passender Sicht und Richtung
  die Retention bestehen. Dies betrifft nicht den zuvor
  dokumentierten Renderlisten- oder Persistenztrefferfehler.
  Win64 benutzt in normalem Einzelspielerbetrieb stabile
  fortlaufend angehängte Roboter-Slots und einen Schilde-Filter;
  diese konkrete freie/wiederbelegte Zielslot-Situation
  entfällt. Wiederherstellung und künftige Wiederverwendung
  brauchen explizite Identitätsregeln.
- **SMT-02 – [DOS #63](https://github.com/ixylon88/Descent/issues/63)**:
  Die Radialwirkung kann einen Roboter töten, dessen
  Objektdatensatz während der verzögerten Explosion noch
  existiert. Die unmittelbar folgende Zielauswahl filtert
  negative Schilde und den Explosionszustand nicht. Ein
  bereits getöteter Roboter kann daher bei sonst gültiger
  Geometrie einen Listenplatz belegen und mehrfach gewählt
  werden – obwohl er noch seine ursprüngliche Identität
  besitzt! Der inspizierte Win64-Pfad verwendet Targetable
  mit Schilden >= 0 und vermeidet den konkreten Fall.
  Explodierende/besondere Empfänger separat qualifizieren.

Alle drei für patch15a und mit
[Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#178](https://github.com/ixylon88/Descent-Win64/issues/178),
[#177](https://github.com/ixylon88/Descent-Win64/issues/177)
verknüpft. Quellbefunde unter den beschriebenen Bedingungen,
keine beobachteten Originalflugbahnen oder Abstürze. Wir
ändern nicht unvermittelt den Spielcode oder das Speicherformat.

## Prüfungen und Fortsetzung

13 DOS- und 11 Win64-Blobs bytegenau bestätigt. Datenfreies
Modell: 960 Zulassungsfälle, sechs Reihenfolge-/Zustandskontrollen,
983040 Indexabbildungen, 192 Allokationsergebnismasken,
acht Wrapperbedingungen, 56 Slot-/Geburtsfälle, 20 Zeit-,
16 Startgeschwindigkeits-, 64 Suchphasen- und eine
lokale Zielaktualisierungskontrolle, acht Zielidentitäts-
und drei Elternkettenkontrollen bestanden. Die vier
bisherigen Kollisions-/Explosionsprüfer ebenfalls
lokal bestanden. Das neue SVG gerastert und kontrolliert.
Keine DOS- oder Win64-Spieleausführung, die vorhandenen
Win64-Trace-Tests nur inspiziert, nicht ausgeführt.
[#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
bleibt offen.

Als Nächstes: **verzögerte Explosionen, Zielobjektlöschung,
angehängte Effekte, Trümmer und Gegenstandsfreigabe**. Wir
trennen Geburt, Identitätsübergänge und Ereignisreihenfolge,
auch mit Blick auf das differentielle logische Speichern.

Weiter: [Verzögerte Explosionen und Objektlebenszyklus](D1_VERZOEGERTE_EXPLOSIONEN_UND_OBJEKTLEBENSZYKLUS.md).
