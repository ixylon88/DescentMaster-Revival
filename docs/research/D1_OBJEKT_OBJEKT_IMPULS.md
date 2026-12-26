# Objekt-Objekt-Kollisionen und Impulsübertragung

Fortsetzung der [Wandreaktionen aus PR #303](D1_OBJEKT_MATERIAL_KOLLISION.md)
und Teil von [Research-Issue #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
Die [englische Detailreferenz](../file-formats/D1_OBJECT_CONTACT_IMPULSES.md)
enthält Quellstellen, Fixpunktarithmetik, Paar-Handler, Portvergleich,
Git-Blob-IDs und den reproduzierbaren Prüfer.

![Beispiel zweier gleich schwerer Objekte: volle und geviertelte Impulse, getrennte Phasen](figures/d1-object-contact-impulse.svg)

## Warum Descent beim Rammen nicht wie ein ideales physikalisches System reagiert

Die geometrische Trefferprüfung verkleinert zum Beispiel den
Kollisionsradius eines Nahkampfroboters auf drei Viertel.
Zwei Roboter werden nur als Kandidaten berücksichtigt, wenn beide
einen Angriffstyp ungleich null besitzen. Auch Spieler-/Koop-Paare
haben eine besondere Radiusregel. Der nachgelagerte Handlerpunkt
wird jedoch aus den **ursprünglichen** Objektgrößen und den
akzeptierten Mittelpunkten berechnet.

Für zwei physikalisch bewegliche Objekte lautet die ideale algebraische
Form des historischen Impulsausdrucks:

$$
\mathbf J=\frac{2m_0m_1}{m_0+m_1}(\mathbf v_0-\mathbf v_1).
$$

Die Formel benutzt die gesamte Relativgeschwindigkeit; der Anteil
in Normalenrichtung wird nicht separat projiziert. In der tatsächlichen
Fixpunktrechnung steht zunächst das gerundete Massenprodukt, dann eine
vorzeichenbehaftete ganzzahlige Multiplikation/Division je Komponente,
danach bei der Kraftanwendung die separat gerundete inverse Masse.

Bei gleicher Masse 4 und Geschwindigkeit des Roboters (8,4,0)
gegen einen ruhenden Spieler ergibt sich J=(32,16,0). Der Roboter
bekommt den vollen Gegenimpuls und kommt unmittelbar zum Stillstand.
Der Spieler bekommt nur ein Viertel und bewegt sich unmittelbar mit
(2,1,0). Der Gesamtimpuls beträgt vorher (32,16,0), danach (8,4,0).
Zwei ideal volle Empfänger würden dagegen die Geschwindigkeiten
vertauschen. Der Spielerschutz ist eine Verhaltensentscheidung,
kein allein aus der fehlenden Impulserhaltung ableitbarer Bug.

Persistente Objekte werden beim allgemeinen Kraftempfänger übersprungen.
Der Boss wird in diesem Rammstoßpfad nicht geschoben oder durch
diese Anwendung beschädigt. Bei unbeweglichen Hindernissen
wird die Bewegung des anderen Objekts direkt aufgehoben (bis auf
Fixpunktrundung), ohne den normalen zusätzlichen Kraftschaden.
Roboter erhalten getrennt eine Rotationswirkung abhängig von Schwierigkeit,
Masse und Stärke. Der Rammstoß des Spielers, Nahkampfschaden und
direkter Waffenschaden sind verschiedene Pfade.

Die so berechnete unmittelbare Geschwindigkeit ist noch nicht der
abgeschlossene Frame-Zustand: Durch die Ganzframe-Rekonstruktion kann
die Geschwindigkeit des gerade bewegten Objekts wieder aus seinem
tatsächlichen zurückgelegten Weg berechnet werden. Das andere Objekt
kann seinen eigenen Bewegungsschritt noch vor sich haben.

## Drei getrennte Identitäts-/Grenzfehler

* **COL-03 – [DOS #55](https://github.com/ixylon88/Descent/issues/55):**
  Ein durchschlagendes Projektil (z.B. Fusion) merkt sich nur den Slot
  des zuletzt getroffenen Objekts. Wird derselbe Slot zwischenzeitlich
  für ein neues Objekt verwendet, kann ein Treffer fälschlich
  unterdrückt werden. Das gewünschte Verhalten ist *aufeinanderfolgende*
  Treffer gleicher Identität zu unterdrücken, keine globale Trefferliste.
  Die tatsächliche DOS-Aufrufsequenz bleibt ungemessen.
* **COL-04 – [DOS #56](https://github.com/ixylon88/Descent/issues/56):**
  Bei tödlicher Kraftwirkung auf einen Roboter wird für die Punktevergabe
  die Waffeneigentümer-Signatur aus der Kontrollunion des anderen
  Objekts gelesen, selbst wenn es Spieler oder Roboter ist. Die Bytes
  eines KI-Objekts stehen für Pfadrichtung, Submodus, Zielseite und
  Tarnung, nicht für die Eigentümeridentität. Eine zufällige Gleichheit
  oder Ungleichheit kann die Entscheidung beeinflussen. Welche Fälle
  tatsächlich auftreten, ist zu messen. Abschusszähler und Punkte sind
  verschiedene Größen.
* **COL-05 – [DOS #57](https://github.com/ixylon88/Descent/issues/57):**
  Die Ignore-Liste für Wiederholungsabfragen reserviert 100 Integer
  einschließlich Terminator. Ein Treffer auf eine Proximity-Mine
  entlastet den normalen Retry-Zähler, aber es gibt keine entsprechende
  Kapazitätskontrolle beim Eintragen. Damit begrenzt die normale Zahl
  der Versuche nicht zwingend die Speicherbelegung. Belegt ist die
  fehlende Quellgrenze, **kein beobachteter Überlauf oder Absturz**.

Alle drei werden separat für patch15a geführt. Die genauen Bedingungen
und gewünschten Akzeptanztests stehen in den Issues.

## Vergleich mit Descent-Win64

Aktuelle Portquellen zeigen dieselbe Grundformel und getrennte
Spieler-/Roboterimpulse. Bei neuen Robotern wird im inspizierten Pfad
ein neuer Slot angehängt, nicht der alte wiederverwendet; künftig
benötigen Slot-Recycling und Restore erneut eine Identitätsprüfung.
Der Port benutzt dynamische Ignore-Vektoren und vermeidet damit die
spezifische feste DOS-Arraygrenze. Konkrete Retry-Bedingungen bleiben
zu vergleichen.

Besonders bemerkenswert: Die historische Punkteprüfung ist im Port
bereits **bewusst** nachgebildet. Der Code rekonstruiert die alten
KI-Bytes ohne typfremde Speicherinterpretation und vergleicht sie mit
der Spielersignatur. Eine Korrektur der Bewertungslogik ist daher eine
eigene Kompatibilitätsentscheidung, keine beiläufige technische
Bereinigung. Verknüpft mit [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156),
[#183](https://github.com/ixylon88/Descent-Win64/issues/183),
[#178](https://github.com/ixylon88/Descent-Win64/issues/178)
und [#141](https://github.com/ixylon88/Descent-Win64/issues/141).

## Prüfergebnisse und nächste Arbeit

240 datenfreie Impulsrechenfälle einschließlich Vorzeichen,
Rundungsgrenzen und Austausch bei gleicher Masse; 6 Empfängerregeln,
Kontaktpunkt-/Radiuskontrollen, 8 Retrybedingungen, Identitäts-,
Punkte- und Kapazitätskontrollen bestanden. Derselbe JavaScript-Prüfer
ist in der öffentlichen CI lauffähig. 9 historische und 6 Win64
Quelltexte aus gepinnten Revisionen und per Git-Blob-ID identisch
abgerufen. Die lokale Shell war nicht verfügbar: die Modelle liefen
im V8-Werkzeug, keine lokale Originalspielausführung und keine
eigenständige lokale SVG-Rasterprüfung. Laufzeitstatus bleibt offen.

Nächster statischer Schritt: Radialimpuls und Explosionsreichweite,
Sichtprüfung, Schadensabfall, Sekundärprojektile und Abschusszuordnung.
Dabei bleibt der bereits erfasste doppelte Explosionsaufruf beim
Waffenablauf ([DOS #48](https://github.com/ixylon88/Descent/issues/48))
als eigenständiger Fehler erhalten. Der ursprüngliche DOS-Messzeuge
[#50](https://github.com/ixylon88/Descent/issues/50) bleibt Voraussetzung
für die tatsächlichen Laufzeitvergleiche.

Die statische Fortsetzung zur [radialen Explosion und Sicht](D1_RADIALE_EXPLOSION_UND_SICHT.md)
liegt in PR #305 vor. Die lokale Nachprüfung des Prüfers und des SVGs
aus #304 erfolgte dort.
