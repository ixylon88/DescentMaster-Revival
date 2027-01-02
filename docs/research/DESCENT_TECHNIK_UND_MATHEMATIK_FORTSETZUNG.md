# Descent – Technik und Mathematik der Engine: Fortsetzung

Fortlaufender, bebilderter Forschungsbericht und Projektübergabe
für DescentMaster-Revival. Stand: 2. Januar 2027.

## Leseweg

[Band 1 – vollständiger bebilderter Forschungsbericht bis PR #158](DESCENT_TECHNIK_UND_MATHEMATIK.md)
bleibt unter seinem bisherigen Dateinamen unverändert und vollständig
lesbar. Auch die [bisherige Projektübergabe](../project-handoff.md)
bleibt als historischer Stand bis PR #158 unverändert erhalten.

Ab PR #159 werden ausschließlich in dieser Fortsetzung der laufende
Forschungsbericht und der aktuelle Projektstatus gepflegt. Die frühere
Projektübergabe wird nicht als zweite Chronik fortgeschrieben.
Die Aufteilung in zwei Bände ist eine Übergangslösung: Der vorhandene
Volltext wird nicht gekürzt, ersetzt oder erneut übertragen.
Alte Befunde sind historische Stände, nicht zwangsläufig heutige
Erkenntnisse. Die Formatdokumente bleiben die autoritative
Detailreferenz für Quelltext, Mathematik, Format, Werkzeuge und
reproduzierbare Prüfungen.

## Einstieg und aktueller Arbeitsstand

- [AGENTS.md](../../AGENTS.md): Arbeitsablauf, Datensicherheit und
  Reproduzierbarkeit.
- [Projektübersicht](../../README.md) und
  [unabhängiger ANSI-C89-Editor](../../modern/README.md):
  historisches VB3-Projekt, unabhängiger Nachfolger und vorgesehene
  Zielplattformen unterscheiden.
- [Formatdokumentation](../file-formats/README.md) und
  [Werkzeuge](../../modern/tools/README.md): autoritative
  Detailreferenzen, lokale Aufrufe und Grenzen.
- [Issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54):
  vollständige DGSS-v7-Validierung vor Schreibfreigabe.
- [KI-Referenzverbraucher](../file-formats/D1_AI_CONSUMER_REFERENCES.md):
  bestehende Gefahrenslot-Grenze, lesende Tür-/Stationsdiagnostik;
  nächster Schwerpunkt phasenabhängige Zeit-/Festkommaarithmetik.
- Vor der Fortsetzung GitHub-Stand von dev, offene PRs und CI prüfen.
  Die geplante vollständige Validierung ist keine bereits erteilte
  Schreibfreigabe. Keine Aussage über ungetestete Originalspiel-,
  DOS- oder Win16-Laufzeitkompatibilität.

## Band 2 – Fortsetzung ab PR #159

### PR #159 – Nichtpolygonale Explosionsziele und physische Roboterslots

[PR #159](https://github.com/ixylon88/DescentMaster-Revival/pull/159) ·
[Formatdokument](../file-formats/D1_EXPLOSION_TARGET_UNION.md) ·
[Reproduktion](../../modern/tools/D1_EXPLOSION_TARGET_UNION.md).

![Modellwechsel im Render-Union](figures/d1-explosion-target-union.svg)

Ein nichtpolygonales Ziel kann ebenfalls den Zugriff auf die Dead-Tabelle
auslösen. Die Engine interpretiert anschließend dasselbe gespeicherte
Union-Feld gemäß dem aktiven Renderer. Die Prüfung unterscheidet den
aktuellen Zustand von einem möglichen Zustandswechsel; bei inaktivem
Union-Feld werden keine zusätzlichen Clip-Grenzen erfunden.

![Physische Robotertabelle und geplante Spawn-Stufe](figures/d1-explosion-spawn-robot-index.svg)

Beim aktiven Spawn wird die Robotertabelle unabhängig vom eigentlichen
Objekttyp adressiert. Die unsigned Objekt-ID i muss physisch in 0 bis
29 liegen. Für einen echten Roboter bleibt die zusätzliche Grenze
i < N (deklarierte Robotertypen) bestehen. Direktes Delete allein löst
diesen Zugriff nicht aus. Die Prüfung nutzt die vorhandene gezielte
Objektlesung; keine neue Schreibfreigabe.

Historischer Prüfbericht: 1.057.452 Vergleiche des Spawn-Index-Prädikats,
keine Abweichung. Keine tatsächlichen aktiven Explosionsstufen in den
damals geprüften Referenzspielständen. Details im verlinkten Format-
und Werkzeugdokument; kein neuer Testlauf für diese Konsolidierung.

### PR #160 – Welche Sound-Tabelle gilt tatsächlich?

[PR #160](https://github.com/ixylon88/DescentMaster-Revival/pull/160) ·
[Formatdokument und Reproduktion](../file-formats/D1_SOUND_MAP_COPIES.md).

![Zwei Lesevorgänge und dieselben Zieltabellen](figures/d1-sound-map-overwrite.svg)

Die beiden Paare aus Sounds und AltSounds werden nacheinander in
dieselben Tabellen geladen. Die zweite Kopie überschreibt die erste
und bestimmt damit die effektive Zuordnung. Die Validierung verwendet
die zweite Kopie, behandelt den übersprungenen Bereich aber weiterhin
als Teil der geprüften PIG-Struktur. Kein zusätzlicher vollständiger
Dateidurchlauf und keine Änderung des PIG-Formats.

Historischer Prüfbericht: 5.272 Vergleichsfälle ohne Abweichung.
16 statische Anker im passenden ausführbaren Programm. Kein tatsächlicher
Originalspiel-Laufzeittest.

### PR #161 – Ist die doppelte Sound-Tabelle ein Bug?

[PR #161](https://github.com/ixylon88/DescentMaster-Revival/pull/161) ·
[Leser- und Schreiber-Evidenz](../file-formats/D1_SOUND_MAP_COPIES.md).

Auch der historische Schreiber serialisiert zweimal dieselben
Zuordnungstabellen. Daraus ergibt sich die Klassifikation als vermuteter
historischer Formatfehler (Redundanz), nicht als bewiesener Laufzeit-Bug.
Die dokumentierten 80 % mit 60–95 % Plausibilitätsbereich sind
eine subjektive Einschätzung, kein statistisches Konfidenzintervall.
Die bestehenden Dateioffsets bleiben erhalten.

### PR #162 – Sekundäre Explosion: Sound und Vclip

[PR #162](https://github.com/ixylon88/DescentMaster-Revival/pull/162) ·
[Formatdokument, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md).
Dieser PR ist inzwischen in dev integriert.

Die Sound-Auswahl ist typunabhängig, die Vclip-Auswahl typabhängig.
Ein negativer Soundwert bedeutet Stille; ein negativer Vclip-Wert
führt zu Standardclip 2. Nicht-Roboter können einen Robotersound
auslösen, verwenden aber nicht dessen Roboter-Vclip. Geprüft werden
beide Sound-Modi, die physische Clip-Auswahl, die Frame-Anzahl
sowie die konsumierte initiale Lebensdauer und Frame-Arithmetik.

![Sekundäre Explosion: getrennte Sound- und Vclip-Auswahl](figures/d1-secondary-explosion-references.svg)

Historischer Prüfbericht: 88.896 hypothetische Objektvergleiche
(50.952 synthetisch, 37.944 Referenzvarianten), keine Abweichung;
46 neue integrierte Prüffälle und 29 statische Anker. Beide
[GitHub-C89/Win32](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49544326673)-
und [Legacy-Win32-Workflows](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49544326662)
waren für diesen Commit erfolgreich. Kein Originalspiel-Laufzeittest.
Dieses Journal übernimmt nur bereits veröffentlichte anonymisierte
Prüfergebnisse, keine privaten Referenzdaten.

### PR #164 – Bitmap-Referenzen und Paging der sekundären Explosion

[PR #164](https://github.com/ixylon88/DescentMaster-Revival/pull/164).

[Technische Details, öffentliche Quellen, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#secondary-explosion-frame-bitmaps-and-direct-restore-paging).

![Bitmap-Referenzen und Paging der sekundären Explosion](figures/d1-secondary-explosion-bitmap-paging.svg)

Ein Vclip enthält 30 physische Bitmap-Wörter, von denen n aktive
Frames konsumiert werden. Beim Wiederherstellen des Spielstands
lädt die Engine nach dem Verknüpfen der Objekte die Level-Bitmaps:
Ein Roboter mit nichtnegativem sekundären Selector löst bereits
jetzt die Vorladung aus, selbst wenn keine sekundäre Spawn-Stufe
geplant ist. Negativ heißt hier **überspringen**; erst der
spätere Explosionsselector benutzt in diesem Fall Vclip 2.
Der Spieler verwendet die Schiffsreferenz bereits beim Vorladen.

Für den möglichen Draw bei positiver Fireball-Lebensdauer kommen
die Anforderungen des Renderers hinzu. Ein Blob darf nichtquadratisch
sein (positive Dimensionen; Skalierung mit dem Seitenverhältnis).
Ein texturierter Rod benutzt dagegen den 64×64-Texturmapper.

![Blob und Textured Rod: Seitenverhältnis und Texturgröße](figures/d1-secondary-explosion-blob-vs-rod.svg)

Für beide Darstellungsarten und die Vorladung gilt die physische
Bitmap-Referenz in beiden Modi: i in 0..N; im Low-Memory-Modus
j = GameBitmapXlat[i], ebenfalls in 0..N. Bitmap 0 ist der eingebaute
64×64-Platzhalter und wird nicht übersetzt.

Diese Unterscheidung wird in der gemeinsamen C89-Validierung
mit zwei getrennten Diagnosen umgesetzt. Ein optionaler
170-Byte-Summary erhält die beiden bisherigen Metadaten-ABIs.
9340 weitere Bytes aus den beiden kleinen Tabellen, kein zusätzlicher
vollständiger Dateidurchlauf, keine implizite Schreibfreigabe.

Lokal: 110.180 Clip-Vergleiche und 159.104 Zielobjekt-Vergleiche
(je zwei Prädikate), 1.601 PIG-Vergleiche, 47 statische DOS-Anker;
keine Oracle-Abweichungen. 39 neue integrierte Fälle,
bestehende Sound-/Vclip-Prüfungen weiterhin bestanden. Nur
anonymisierte Ergebnisse; privates Archiv unverändert.
Kein Originalspiel-Laufzeittest. Statische lokale
Low-Memory-Zuordnung, keine vollständige Cache-Alias-Simulation;
andere Vorlade-/Draw-Konsumenten bleiben offen.

### PR #165 – Sekundäre Explosion: enthaltene Objekte

[PR #165](https://github.com/ixylon88/DescentMaster-Revival/pull/165) ·
[Detailreferenz, Quellen, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#secondary-explosion-contained-object-producer).

![Auswahl und initiale Ressourcen enthaltener Objekte](figures/d1-secondary-explosion-contents.svg)

Ein explodierendes Objekt kann bereits einen Inhalt gespeichert
haben. Die Engine bevorzugt ihn bei positivem **signed** Count.
Nur wenn er nicht positiv ist und das Ziel ein Roboter ist, kommt
die Robot_info-Vorlage zum Zuge. Ein positiver Wahrscheinlichkeitswert
q wird gegen 16 mögliche Zufalls-Buckets (0 bis 15) geprüft:
bei gleichverteilten Buckets ist die Auswahlwahrscheinlichkeit
min(16,max(0,q))/16, sofern der Vorlagen-Count nicht null ist.
Der zweite Zufallswert s (0 bis 32767) ergibt mit c als
Vorlagen-Count die Anzahl floor(s·c/32768)+1. Selbst ein negativer
Vorlagen-Count kann beim Wert s=0 noch einen Gegenstand ergeben.
Das ist eine Kandidatenanalyse, keine Vorhersage einer konkreten
Zufallsfolge.

Powerups können in Abhängigkeit von Inventar und Umgebung ausfallen
oder durch Energie bzw. Vulcan-Munition ersetzt werden. Der neue
Prüfpfad betrachtet alle möglichen Kandidaten (mit Ausnahme sicher
unterdrückter Energie bei Boss-Gating) und deren initialen Clip
einschließlich Frame-Zeit. Er simuliert nicht den tatsächlichen
Inventar- oder Zufallsverlauf.

Bei enthaltenen Robotern ist ein überraschender separater Zugriff
im Originalcode und im DOS-Binary nachweisbar: Für den Anfangsradius
wird ObjId[2] verwendet; das gezeichnete Modell des neuen Roboters
kommt aus Robot_info[Kind-ID]. Wir prüfen beide Referenzen, verlangen
aber nicht ihre Gleichheit. Daraus allein folgt kein bewiesener
historischer Bug.

Die neue 150-Byte-Erweiterung lässt die bisherigen Metadaten-ABIs
unverändert. Höchstens 237 zusätzlich gelesene Bytes, kein weiterer
vollständiger Datei- oder Objektpass. Keine neue Schreibfreigabe.

Lokal: 65.394 Kandidaten- und 408 PIG-Vergleiche, keine
Oracle-Abweichung; 45 statische DOS-Anker. 15 neue C89-Ressourcen-
und 48 integrierte Prüfungen in beiden Objekt-Reihenfolgen bestanden.
Vorherige synthetische Bitmap-/Payload-Matrizen ebenfalls bestanden.
Anonymisierte Prüfergebnisse; privates Archiv unverändert. Kein
Originalspiel-Laufzeittest, keine Simulation mehrfacher Spawns.

### PR #166 – Sekundäre Explosion: Bitmap-Referenzen erzeugter Powerups

[PR #166](https://github.com/ixylon88/DescentMaster-Revival/pull/166) ·
[Detailreferenz, Quellen, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#powerup-bitmap-consumers-after-secondary-explosions).

![Vorladen und späteres Zeichnen von Powerups](figures/d1-powerup-bitmap-consumers.svg)

Beim Laden führt die Engine zwei Schleifen über alle deklarierten
Powerup_info-Typen aus. Dazwischen liegen Waffen-Vorladezugriffe.
Beide Schleifen haben dieselbe Auswahlregel: nichtnegative
Vclip-Selektoren und deren aktive Bitmap-Referenzen. Dies ist
auch dann relevant, wenn gar kein entsprechendes Objekt vorhanden
ist. Die Cache-Historien müssen nicht gleich sein; kein belegter Bug.
Gespeicherte RT_POWERUP-Objekte laden ihren eigenen Selektor,
und der feste Verschwinde-Clip 62 wird immer vorgeladen.

Ein neu erzeugtes Powerup startet mit Frame 0 und positiver
Frame-Zeit Δ. Bei verbleibender Zeit t und verstrichenem
FrameTime F werden r = max(0, ceil((F-t)/Δ)) Frames weitergeschaltet;
die verbleibende Zeit ist t-F+r·Δ, der Frame-Index (k+r) mod n.
Genau bei null erfolgt noch kein Wechsel. Alle aktiven Frames
sind mögliche Draw-Eingaben.

Der entscheidende Unterschied: draw_powerup() ruft unabhängig
von VF_ROD direkt draw_object_blob() auf. Für Original und
direkten Low-Memory-Ersatz sind deshalb positive Breite und
Höhe erforderlich, aber kein Quadrat und keine feste Größe
64 × 64. Reines Vorladen benötigt hingegen nur gültige
Bitmap-Referenzen. Der neue Pfad berücksichtigt sämtliche
möglichen Powerup-Kandidaten aus PR #165 und trennt diese
Draw-Prüfung von der globalen Vorladung.

Die optionale 71-Byte-Zusammenfassung entsteht im bestehenden
PIG-Pass, ohne zusätzliche Lese-Bytes oder Seeks; bestehende
Metadaten-ABIs unverändert. Keine neue Schreibfreigabe.

Lokal: 572 PIG-, 36.540 Clip-, 30.708 Kind-Kandidaten- und
19.312 gespeicherte Vorlade-Vergleiche, null Oracle-Abweichungen;
33 statische DOS-Anker. 15 neue C89-Ressourcenprüfungen und
52 neue integrierte Fälle bestanden. Die bisherigen Bitmap- und
Inhaltsmatrizen bestanden ebenfalls. Ausschließlich anonymisierte
Resultate, privates Archiv unverändert. Kein Originalspiel-
Laufzeittest oder vollständige dynamische Cache-Simulation.

### PR #167 – Powerups: Verschwinde-Effekt und Lebensdauer

[PR #167](https://github.com/ixylon88/DescentMaster-Revival/pull/167) ·
[Detailreferenz, Quellen, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#powerup-disappearance-effect-expiry-clip-and-sound).

![Lebensdauer und Verschwinde-Effekt eines Powerups](figures/d1-powerup-expiry.svg)

Nur vier durch den untersuchten Erzeuger abgelegte Powerup-Typen
erhalten eine endliche Lebensdauer: Energie (1), Schild (2),
einzelne Missile (10), vier Missiles (11). Für den Zufallswert
s = 0..32767 gilt L₀ = 64·(3·65536+s), also L₀/65536 Sekunden:
192 bis knapp 224 Sekunden; im Mehrspielermodus die Hälfte.
Andere Kindtypen behalten den exakten IMMORTAL_TIME-Sentinel
0x3FFFFFFF. Im gespeicherten Objekt entscheiden dagegen
CT_POWERUP, Lebenswort und aktive Objektflags, nicht die ID.
Auch ein Hostage-Controllerpfad kann dieses Verhalten auslösen.

Bei L ≤ 0 entsteht ein kleiner Fireball an der bisherigen
Objektposition (Radius 3,5, kein Schaden durch diesen Erzeuger).
Vclip 62 liefert play_time als Lebensdauer und den signed
sound_num. Der Sound ist bei einem negativen Wert stumm;
sonst gelten die wirksamen zweiten Sounds/AltSounds-Mappings.
Er wird an das alte Objekt gebunden, auch bei fehlgeschlagener
Fireball-Allokation. Anders als beim Powerup selbst entscheidet
beim kleinen Fireball VF_ROD wieder zwischen Rod und Blob.

Eine interessante Grenzbedingung: Der allgemeine Objektpfad
markiert erst bei L < 0 zur Entfernung. Trifft ein Update
genau null und überlebt das Objekt dieses Update, kann beim
nächsten Update ein zweiter Verschwinde-Effekt entstehen.
Quelltext und DOS-Binary bestätigen die verschiedenen
Vergleiche; kein Laufzeitnachweis einer konkreten Doppelung.

Direkt danach steht ein weiterer überraschender Zugriff:
Weapon_info[obj->id].damage_radius ohne Objekttyp-Prüfung
(auch im DOS-Binary). Der separate mögliche Schadenspfad
bleibt Gegenstand der nächsten Untersuchung.

Die neue optionale Zusammenfassung umfasst nur **ein Byte**
für den Sound-Referenzstatus des festen Vclips. Die bisherigen
Fireball-Arithmetik-, Bitmap- und Kind-Auswahlprüfungen werden
wiederverwendet. Kein zusätzliches Lesen, keine weiteren
Seeks, keine neuen Schreibberechtigungen. Der globale Vclip-62-
Vorladepfad bleibt unabhängig.

Lokal: 246 PIG-, 242 Ablauf-Prädikat-, 26.136 gespeicherte
und 17.048 Kind-Kandidaten-Vergleiche, null Oracle-Abweichungen;
46 statische DOS-Anker. 23 neue C89-Ressourcenprüfungen und
44 integrierte Fälle bestanden. Vorige Bitmap- und Inhalts-
Matrizen bestanden. Ausschließlich anonymisierte Testergebnisse;
privates Archiv unverändert. Kein Originalspiel-Laufzeittest.

### PR #168 – Negatives lifeleft: generische Schadensexplosion

[PR #168](https://github.com/ixylon88/DescentMaster-Revival/pull/168) ·
[Technische Detailreferenz, Quellen, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#generic-negative-life-weapon-payload).

![Zwei mögliche Schadensexplosionspfade und ihre Ressourcen](figures/d1-life-death-routing.svg)

Der allgemeine Objektpfad und der CT_WEAPON-Controller können
bei L < 0 beide dieselbe Schadensexplosion aufrufen. Der
Controller kehrt zum allgemeinen Objektpfad zurück; eine
zweite Ausführung ist daher statisch möglich, nicht als
Laufzeitereignis nachgewiesen. CT_EXPLOSION begrenzt die
Lebensdauer dagegen auf null. Die Unterscheidung zum festen
Powerup-Verschwinde-Effekt bei L ≤ 0 bleibt bestehen.

Die generische Funktion verwendet den Objekt-ID-Wert direkt
als Index in die **30 physischen Waffenzeilen**, auch bei
Nichtwaffen und nicht deklarierten Zeilen. Radius null
unterbindet die Schadensexplosion; bei ungleich null gelten
Impact-Vclip, Impact-Größe, der schwierigkeitsabhängige
Stärkewert S und der überlagerte Parent-Index. Die Sound-ID 11
ist fest vorgegeben, unabhängig vom Vclip-Sound. Der ideale
Schadens- und Kraftabfall bei positivem Radius R ist
S·(1−d/R), vor weiteren Zielmodifikationen und unter
Sichtbarkeitsbedingungen. Der physische Parent-Index muss bei
positiver Stärke oder Smart-ID 17 in den 350 Objekt-Slots
liegen. Dynamische Identität, Smart-Kinder und numerische
Schadens-/Kraftberechnung sind noch nicht validiert.

Besonders interessant: Im untersuchten Referenzprofil haben
**0 von 4** endlich lebenden Powerup-Kindtypen einen
überlagerten Waffenradius ungleich null. Ihr normaler
Verschwinde-Effekt wählt damit über diese anfänglichen IDs
keinen zusätzlichen Schadenspfad. Das erklärt den statischen
Befund, ist aber kein Originalspiel-Laufzeitnachweis.

Der unabhängige globale Vorladepfad läuft dagegen nur über
deklarierte Waffen und überspringt negative Impact-Clip-
Selektoren. Die neue optionale 61-Byte-Zusammenfassung liest
720 zusätzliche logische Bytes und benötigt 60 zusätzliche
Seeks im bestehenden PIG-Pass. Vorige API-Ausgaben bleiben
unverändert. Keine neue Schreibfreigabe.

Lokal: 364 PIG-, 10.920 Zeilen-, 364 Vorlade-, 725.296
gespeicherte und 20.570 Kind-Kandidaten-Vergleiche, null
Oracle-Abweichungen; 42 statische DOS-Anker. 29 neue
C89-Ressourcenprüfungen und 44 integrierte Fälle bestanden;
vorige vier synthetische Matrizen bestanden. Ausschließlich
anonymisierte Ergebnisse, Referenzarchiv unverändert.

### PR #169 – Smart-Kinder: Zielkandidaten und Parent-Kette

[PR #169](https://github.com/ixylon88/DescentMaster-Revival/pull/169) ·
[Technische Detailreferenz, Quellen, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#smart-child-selector-and-weapon-ancestry).

![Smart-Kind-Auswahl und Parent-Kette](figures/d1-smart-parent-chain.svg)

Bei Smart-ID 17 versucht die Engine sechs Kinder zu erzeugen,
auch wenn der Fireball nicht allokiert werden konnte. Der
gespeicherte signed parent_type (Offset 158) wählt bei
OBJ_PLAYER (4) die Waffenzeile 19, sonst Zeile 29. Beide sind
im Referenzprofil deklariert. Die Engine ersetzt eine nicht
deklarierte Zeile durch 0; unsere strikte Validierung
autorisiert diesen Ersatz nicht.

Die Liste enthält höchstens 30 geeignete Ziele in
Objekt-Slot-Reihenfolge, nicht die 30 nächstgelegenen.
Spieler und nicht getarnte Roboter werden unter den
Herkunfts-/Multiplayer-Filtern, Quick-Distance < 150 und
FQ_TRANSWALL-Sichtbarkeitsprüfung aufgenommen. Bei N > 0
und Rohzufallswert u = 0..32767 lautet der Index
j = ⌊u·N/32768⌋, also 0 ≤ j < N. Die Auswahl kann dasselbe
Ziel mehrfach treffen. N = 0 führt zu Goal −1, einer
zufälligen Richtung. Das ist eine statische Beschreibung,
keine Simulation der Zielwahl.

Eine wichtige Referenzfalle: Laser_create_new verfolgt
parent_num (Offset 160), solange der aktuelle Slot
OBJ_WEAPON enthält – ohne Signaturprüfung und ohne
Schleifenbegrenzung. Der neue Schuss erhält beim Traversieren
Nummer, Typ und Signatur des erreichten Vorfahren. Auch
ein nicht passender Controller in einer Waffe verhindert
diesen Zugriff nicht. Bei Selbstreferenz oder Zyklus erreicht
die Schleife keine Nichtwaffe. Zusätzlich kann der vor der
Traversierung angelegte Schuss einen freien Parent-Slot
wiederverwenden: Damit ist selbst ein ursprünglich
terminierender Pfad nicht unbedingt sicher.

Die strikte Snapshot-Prüfung folgt nur den möglichen
Smart-Waffenquellen (Ablauf oder Kollision, auch bei
immortal life). Nichtwaffen mit überlagerter Smart-ID
können den Kind-Selektor erreichen, nicht jedoch die
Waffen-Parent-Schleife. Außerhalb der gespeicherten Slots,
bei Zyklen, freien und zur Entfernung markierten Slots
melden wir konservativ eine unsichere Kette. Das ist kein
Nachweis eines konkreten Laufzeitfehlers; diese Vorsicht
kann spielbare Zustände zurückweisen. Ein Pfad durch n
verschiedene Slots muss nach höchstens n Prüfungen
terminieren. Keine Signatur- oder Besitzgarantie.

Implementierung: 700 Byte Parent-Kanten und 44 Byte
Quellen-Bitset beim bestehenden Objektpass, keine zusätzlichen
PIG-Lesebytes, keine neuen Seeks, unveränderte Metadaten-ABI.
Keine neue Schreibfreigabe.

Lokal: 60 PIG-Mutationen, 138.240 Selektor-/Payload- und
11.564 Parent-Graph-Vergleiche, null Oracle-Abweichungen.
15 Referenz-Speichertabellen, vier gültige Waffenketten,
keine potentielle echte Smart-Waffenquelle; deren
Grenzfälle sind synthetisch abgedeckt. 44 statische
DOS-Anker, 27 neue C89-Prüfungen und 30 neue integrierte
Fälle bestanden. Vorige Negativ-Lebensdauer-Matrix
bestanden. Ausschließlich anonymisierte Ergebnisse,
Referenzarchiv unverändert. Kein Originalspiel-Laufzeittest.

### PR #170 – Smart-Kinder: Darstellung, Sound, Lebensdauer und Physik

[PR #170](https://github.com/ixylon88/DescentMaster-Revival/pull/170) ·
[Technische Detailreferenz, Quellen, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#smart-child-creation-render-sound-lifetime-and-physics).

![Smart-Kind-Erzeugung und Flug](figures/d1-smart-child-creation.svg)

Beide deklarierten Kindzeilen des Referenzprofils verwenden
Vclip-Darstellung. Der Erzeugungspfad unterstützt außerdem
keine Darstellung (−1), Blob (1) und Polygonmodell (2);
der alte Render-Modus 0 wird nicht als neue Instanz
autorisiert. Vclip-Draw wiederholt die Animation anhand
der Restlebensdauer und verwendet VF_ROD unabhängig
vom Waffen-Render-Modus. Für die positiven Rohwerte L
und P ist der reduzierte Zeitwert 1 + ((L−1) mod P);
exakte Vielfache bleiben P. Produkt und Fixdivision
müssen jeweils in signed 32 Bit passen. Auch negative
Reste bis zum nächsten Entfernen werden konservativ geprüft.

Der erste Erzeugungsversuch hat das Sound-Flag gesetzt,
selbst bei einer Waffenquelle; die weiteren fünf nicht.
Eine Waffenquelle oder der Viewer unterdrückt hingegen
den Mündungsblitz. Eine Nichtwaffenquelle kann den
Blitzpfad erreichen. Sound-Map, Flash-Clip und Draw
sind deshalb getrennte Ressourcenprüfungen.

Die Startgeschwindigkeit ist besonders interessant:
Mit S als Sollgeschwindigkeit der Schwierigkeit gilt
v₀ = trunc(S/4), bei Thrust T ≠ 0 zusätzlich
v₀ = trunc(v₀/2). Es gibt keine vererbte Parent-
Geschwindigkeit wie bei der Proximity Mine. Frische
Kinder beginnen mit PF_BOUNCE. Ist Homing aktiv, wird
der Bounce-Flag erst strikt nach 0,125 Sekunden entfernt.
(Korrektur in PR #180: LASER.H und der DOS-Maschinencode
bestätigen F1_0/8; der Kommentar in LASER.C nennt 0,5 s.)
Beim Verfolgen eines gültigen Ziels kann sich der Betrag
der Geschwindigkeit bis S erhöhen; Kurven können bis
zu 4·FrameTime zusätzlich an Lebensdauer kosten
(Code und Kommentar unterscheiden sich hier).
Eine gesetzte Thrust-Vektorgröße allein setzt bei der
normalen Waffenerzeugung noch nicht PF_USES_THRUST.

![Schematischer Geschwindigkeitsverlauf eines Smart-Kindes mit Bounce- und Homing-Phase](figures/d1-smart-child-speed-curve.svg)

Nachtrag [PR #171](https://github.com/ixylon88/DescentMaster-Revival/pull/171):
Die blaue Kurve illustriert den Start bei S/4 (T = 0),
das anfängliche Bounce-Fenster und die mögliche Beschleunigung
bis zur Sollgeschwindigkeit S bei erfolgreicher Zielverfolgung.
Sie ist keine gemessene oder berechnete Flugkurve; tatsächliches
Tempo hängt unter anderem von Drag, Kollisionen, Zielwahl und
FrameTime ab. Bei T ≠ 0 startet das Kind stattdessen bei S/8
(jeweils mit trunc in Rohwerten). Die Zeitachse nach dem
0,125-s-Übergang ist nicht quantitativ skaliert (Zeitgrenze
in PR #180 korrigiert).
Das SVG wurde mit Inkscape 1.4 gerendert und visuell geprüft:

```bash
inkscape docs/research/figures/d1-smart-child-speed-curve.svg --export-type=png --export-filename=smart-child-speed-curve.png --export-width=960
```

Die neue strikte Prüfung verlangt für den ausgewählten
Schwierigkeitsgrad u. a. nichtnegative Geschwindigkeit,
positive Masse mit darstellbarem Kehrwert, Drag zwischen
0 und 1 und darstellbare Fixdivision T/v₀ bei T ≠ 0.
Diese konservativen Grenzen sind keine Simulation.
Das unabhängige Paging der beiden deklarierten Zeilen
prüft Picture, Flash-, Wall- und Render-Ressourcen,
auch wenn im Save kein Smart-Produzent existiert.
Die bestehende Impact-Clip-Prüfung bleibt erhalten.

34 Byte optionale Zusatzmetadaten; +138 logische Bytes
und −6 Seeks im bestehenden PIG-Pass. Alte ABI und
struktur-only Modus unverändert; keine Schreibfreigabe.

Lokal: 480 PIG-, 944 Zeilen-, 14.160 Erzeugungs- und
472 Paging-Vergleiche, null Oracle-Abweichungen.
38 neue statische DOS-Anker; 13 neue C89-Prüfungen,
43 integrierte Fälle in insgesamt 29 Prüfgruppen.
Ein kompatibles Referenzprofil; ausschließlich
anonymisierte Ergebnisse, Referenzarchiv unverändert.
Kein Originalspiel-Laufzeittest.

### PR #172 – Explosionen: Schadensabnahme, Impuls und Rotation

[PR #172](https://github.com/ixylon88/DescentMaster-Revival/pull/172) ·
[Technische Detailreferenz, Quellen, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#radial-explosion-damage-and-instantaneous-impulse).

![Lineare Schadens- und Impulsabnahme sowie inverse Massewirkung](figures/d1-explosion-damage-force.svg)

Bei einer erfolgreich angelegten Schadensexplosion mit
positivem Maximalschaden A werden Spieler, Kontrollzentren
und Roboter betrachtet. Stammt die Explosion von einem
Roboter, werden Roboter **derselben Roboter-ID** ausgeschlossen.
Waffen sind keine Zielobjekte dieser Schleife. Die Engine
prüft die Entfernung und anschließend Sichtbarkeit mit
FQ_TRANSWALL. Undurchlässige Wände blockieren, durchfliegbare
und entsprechend als transparent klassifizierte Seiten
können durchlaufen werden. Keine pixelweise Transparenz-
oder Objektabschirmung in diesem Aufruf. Die eigentliche
FVI-Geometrie wird hier noch nicht simuliert.

Die Distanz ist besonders interessant: Die Engine verwendet
keine euklidische Wurzel, sondern die Quick-Distance. Sortiere
die absoluten rohen 16.16-Komponenten des Abstandsvektors
a ≥ b ≥ c ≥ 0. Mit ganzzahligen Shifts gilt exakt:

    q = floor(b/4) + floor(c/8)
    d = a + q + floor(q/2)

Damit approximiert die Engine d ≈ a + 3b/8 + 3c/16.
Die Wirkung ist nicht exakt kugelsymmetrisch. Die letzte
Kommentarzeile der Assembler-Routine sagt irrtümlich 3b/4;
die Befehlsfolge im passenden DOS-Programm bestätigt 3b/8.

Für d < R und freie Sicht beträgt die ideale lineare
Schadensabnahme D = A·(1−d/R) und der Impuls
J = B·(1−d/R). Bei Waffenexplosionen gilt A = B =
strength[Difficulty_level]. Die Engine berechnet die
Rohwerte mit nur einer Multiplikation/Division:

    D = A − trunc(d·A/R)
    J = B − trunc(d·B/R)

Bei d = R wird das Ziel bereits ausgeschlossen. Die
Partikelgröße ist nicht der Schadensradius. Die Quick-
Normierung des Abstandsvektors liefert die Richtung
des Impulsvektors j; bei zusammenfallenden Zentren ist
dieser Null, auch wenn der skalare Schaden maximal ist.

Die Geschwindigkeit eines MT_PHYSICS-Objekts ändert sich
unmittelbar um Δv = j/m. Es gibt keinen zusätzlichen
FrameTime-Faktor. Mit Q = 65536 und m als roher Masse
ergibt sich der Kehrwert k = trunc(Q²/m), dann
v′ = v + fixmul(j,k). Die inverse Massenkurve illustriert
den mathematischen Zusammenhang, keine Laufzeitmessung.

Roboter erhalten den vollen linearen Impuls. Ihr Drehvektor
ist entgegengesetzt und wird pro Komponente mit
−2·(7−Schwierigkeit)/8 skaliert; ein Kontrollzentrum
erhält nur Schaden. Beim Spieler wird der lineare Impuls
ebenfalls nicht halbiert. Nur seine Drehwirkung wird
verändert. Ein bemerkenswerter statischer Befund:
Die unvollständige Klammerung im Originalcode ist auch
im DOS-Binärprogramm vorhanden.

| Parent bei Spielerrotation | x | y | z |
| --- | ---: | ---: | ---: |
| negativ | 1/2 | 1/2 | 1/2 |
| ConsoleObject | 1/2 | 1/4 | 1/4 |
| anderer gültiger Parent | 1/4 | 1/4 | 1/4 |

Ob die Achsen-Asymmetrie beabsichtigt oder ein bemerkbarer
Bug ist, bleibt offen. Die Rotation selbst ist kein
mechanischer Drehmoment-Integrator: Ein aus Masse und
Vektorbetrag abgeleiteter Drehzeitparameter steuert
Pitch/Heading zur Zielrichtung und setzt Bank-Geschwindigkeit
auf null. Die genaue Rotation bei Morph-Objekten,
wiederholt wirkenden Impulsen und veränderten Zielslots
ist noch nicht vollständig abgesichert.

Die neue ressourcenabhängige Prüfung behält im bisherigen
PIG-Pass 720 Byte Rohwerte (fünf Stärke-Werte und Radius
je physischer Waffenzeile). Es kommen **keine zusätzlichen
logischen Lesebytes, Seeks oder PIG-Pässe** hinzu. Sie
sammelt im bereits vorhandenen Objektpass Koordinaten-
Extrema und minimale Reserven für Größe, Massenkehrwert
und Geschwindigkeit. Für positive Radius-/Schadenswerte
gelten konservativ:

- Die Quick-Distance der Bounding-Box-Spannen muss in
  signed 32 Bit passen.
- size + d muss auch für das im Original berechnete, aber
  nicht weiter verwendete pos_hit darstellbar sein.
- Physikmasse muss als Rohwert mindestens 3 sein.
- Jede mögliche Geschwindigkeitskomponente muss die
  maximale positive oder negative Impulsaddition vertragen.
- Die Roboterdrehung darf nicht schon beim Produkt
  2·(7−Schwierigkeit)·A überlaufen.

Geprüft werden mögliche gespeicherte Quellen, ausgewählte
Smart-Kinder sowie endliche Powerup-Nachfolger aus der
vorherigen Erzeugungsprüfung. Das ist ein konservativer
Snapshot-Rahmen, keine Vorhersage zukünftiger Geometrie.
Einzelne spielbare Zustände können deshalb abgelehnt
werden; keine neue Schreibfreigabe. Spieler-Todes- und
Wandexplosionen haben eigene Konstanten und bleiben
separat zu prüfen. Insbesondere der Wandproduzent
übergibt im öffentlichen Code Parent −1, während der
Robotertypfilter ungeprüft auf Objects[parent] zugreift;
dieser mögliche Fehlerpfad benötigt weitere Untersuchung.

Lokal: 374 PIG-, 11.160 Zeilen-, 3.720 Selektor-,
3.197 Quick-Distance- und 39.200 Hüllgrenzen-Vergleiche.
Zusätzlich 450 Snapshot-Zeilen und 1.769 gespeicherte
Quellenvergleiche. Null Oracle-Abweichungen, 74 neue
statische DOS-Anker, 15 neue C89-Prüfungen und 23
integrierte Fälle in 30 Prüfgruppen. Die 15 kompatiblen
Referenz-Speichertabellen enthalten keine ausgewählte
positive Explosionsquelle; echte aktive Explosionsfälle
fehlen, synthetische Fälle decken die Grenzwerte ab.
Das private Referenzarchiv wurde nicht verändert.
Kein Originalspiel-Laufzeittest.

### PR #173 – Spielertod und Wandexplosion: zwei Zeitgeber

[PR #173](https://github.com/ixylon88/DescentMaster-Revival/pull/173) ·
[Technische Detailreferenz, öffentliche Quellen, Formeln und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#player-death-and-exploding-wall-producers-pr-173).

![Vier Kurven: Rotationsvorgaben und Kameraziel beim Spielertod, kumulative Wandfeuerbälle sowie Größe und Normalversatz](figures/d1-player-wall-explosion-timelines.svg)

Der Spielertod besitzt einen eigenen, nicht im v7-Save
gespeicherten Zeitgeber. Beim Start werden Schub und
Drehschub auf null gesetzt; die Engine versucht ein
Kameraobjekt zu erzeugen, schaltet ins Letterbox-Cockpit,
sichert Rendertyp, Steuerung und Viewer und setzt
das Schiff auf CT_NONE. Die Objekt-Schildvariable erhält
vorübergehend 1000 (nicht der Spieler-Schildwert).

Mit t = verstrichener Zeit in Sekunden und r = Schiffsgröße
liefert OBJECT.C die Rotationsvorgaben und den Kamera-
Zielabstand:

    f(t) = max(0, 2 − t)
    ωx = f/4,  ωy = f/2,  ωz = f/3
    d_Ziel = r + min(8t, 20)

Die exakte rohe 16.16-Auswertung mit Q=65536 lautet
f=max(0,2Q−T), jeweils ganzzahlige Division; der
Kamerawert ist S+min(8T,20Q). Das sind Sollwerte, keine
integrierten Winkel oder gemessenen Flugbahnen. Die Kamera
testet die Geometrie (bis zu sechs Versuche), mit zufälligen
Alternativrichtungen und 1,5-fach verlängerter Prüfreichweite
nach einem Treffer. Tatsächlich kann sie näher bleiben;
sie blickt auf das Schiff und das Soll erreicht bei 2,5 s
sein Maximum.

Bis einschließlich 2 s können zufällig kleine am Schiff
angehängte Feuerbälle (Vclip 2, eventuell Sound 31)
entstehen. Erst strikt nach 2 s und einmalig werden die
normalen Inventar-Powerups abgelegt und zwei Explosionen
angestoßen:

| Produzent | Max. Schaden A | Radius R | Impuls B |
| --- | ---: | ---: | ---: |
| Spielertod (radial) | 50 | 40 | 150 |
| Spielertod (gewöhnlich) | 0 | 0 | 0 |
| Wand (jeder vierte Versuch) | 4 | 20 | 50 |
| Wand (übrige Versuche) | 0 | 0 | 0 |

Beide Spielerexplosionen verwenden den Schiffs-Vclip
(Stage 0, falls negativ Standard 2). Die radiale Explosion
verwendet den eigenen Objektindex als Parent und Sound 11
bei erfolgreicher Erzeugung. Die zweite bewirkt u. a. die
Modellzerlegung: Sie ist **keine zweite Schadensexplosion**.
Die Engine setzt das Schiff anschließend unsichtbar und
wandelt es in OBJ_GHOST. Der gültige Parent unterscheidet
sich von der Wand. Der Spieler-Schadenspfad überspringt
bereits laufende Todessequenzen, nicht jedoch die unmittelbar
vorher ausgeführten Impulsroutinen. Bei normalem Einzelspiel
beendet nach dem ersten Input-Flush eine weitere Eingabe
die Sequenz; dann wird das Leben abgezogen. Die 5-s-Grenze
betrifft den Arcade-Zweig, nicht den gewöhnlichen Einzelspieler.

**Die Wandexplosion ist quadratisch.** Die Engine setzt
WALL_BLASTED auf beiden Wandseiten sofort, bei WCF_EXPLODES
startet einer von zehn separaten Zeitgebern mit Sound 31.
In einer Sekunde ergibt sich die kumulierte Anzahl der
Erzeugungsversuche:

    N(t) = floor(32 t²),   0 ≤ t ≤ 1
    N(T) = floor(32 floor(T²/Q)/Q) = floor(32 T²/Q²)
    ΔN = N(T_neu) − N(T_alt)

Der Index e = 0…31 wird bei vollständig durchlaufenem
Timer jeweils einmal versucht: acht ausgewählte radiale
Explosionen (e mod 4 = 0), 24 gewöhnliche. Alle verwenden
Vclip 2; Objekterzeugung kann fehlschlagen. Die letzte
Wandtextur wird strikt nach 0,75 s gesetzt, bevor die
aktuellen Feuerbälle erzeugt werden. Die Zeitverteilung
wurde vollständig über 65.537 rohe Zeitwerte geprüft.

Die Größe s und der Versatz h entlang der Seitennormale
sind (in decodierten Einheiten, exakt für diese 32 Indizes):

    s(e) = 4,5 (1 + e/16)
    h(e) = s(e) (1 − e/32)

Mit den Eckpunkten V0,V1,V2, zufälligen Anteilen a,b und
Seitennormale n lautet die nominale Position
P=V1+a(V0−V1)+b(V2−V1)+h·n. Die nicht triangulierte Seite
ist eine Quellcodeannahme. Anders als der Kommentar
vermuten lässt, steigt der Normalversatz erst von 4,5 auf
5,0625 (e=8) und fällt danach; die Größe nimmt monoton zu.
Der Graph zeigt den Versatzanteil, keine gemessene Entfernung
zur realen Seitenfläche.

**Ein belegter statischer Grenzfehler:** Die Wand übergibt
Parent −1 und keinen Quellobjektzeiger. Im radialen Pfad
wird für Robotertypen trotzdem Objects[parent].type bereits
vor Entfernungs- und Sichtprüfung gelesen. Das Original-
Assembler multipliziert den Parent mit 264 (33·8) und liest
damit im betreffenden Fall außerhalb des Objektarrays,
im hypothetischen vorangehenden Record.
Ein tatsächlich sichtbarer Fehler oder Absturz wurde nicht
beobachtet oder getestet. Die Instruktionen bestätigen
den fehlenden Bounds-Guard, nicht seine Laufzeitfolge.
Wir ändern die Original-Engine hier nicht.

**Konsequenz für DGSS v7:** Der normale Save-Hotkey kann
während Player_is_dead nicht zum Save-Aufruf gelangen.
Der Writer speichert weder den Todessequenz-Timer noch
Viewer-/Cockpit-Sicherungen oder die expl_wall_list.
Er speichert dagegen die bereits erzeugten Objekt-Records,
Wände, ActiveDoors und Seitentexturen. Eine bereits als
WALL_BLASTED markierte Wand kann noch eine ältere Textur
haben. Daraus darf man weder einen beschädigten Save noch
eine berechenbare Rest-Explosionszeit ableiten.

Die neue konservative Ressourcenprüfung verweigert den
lokalen OBJ_GHOST mit konkreter Diagnose; die strukturelle
Vorschau bleibt unverändert lesbar. Nichtlokale Ghosts und
ein bloßer OF_SHOULD_BE_DEAD-Flag werden von dieser neuen
Regel nicht erfasst (er kann der Sequenz vorausgehen).
CT_NONE allein ist ebenfalls kein Beweis. Kein zusätzlicher
PIG-Pass, keine Schreibfreigabe, keine Simulation der
nicht gespeicherten Zeitgeber. Die Gültigkeit der direkten
zukünftigen Ressourcen (u. a. Sound 31) bleibt separat.

Lokal: 65.537 Zeitwerte, 32 Stufensprünge, 1.000
Frame-Zerlegungen, 32 Größen-/Versatzpaare, acht
Todeszeit-Grenzen; 88 statische DOS-Anker.
332 C89/UBSan-Strukturprüfungen und 31 integrierte
Prüfgruppen, davon fünf neue Fälle. 15 genau passende
Layout-Kandidaten: 15 lokale Spielerobjekte, kein lokaler
Ghost, kein CT_NONE oder gespeichertes Pending-Death-Flag;
1.008 Wandseiten, zwei mit WALL_BLASTED. Nur anonymisierte
Statistik; keine Aussage, dass alle Ressourcenpaare vollständig
validiert wurden. Archiv unverändert; kein Originalspiel-
Laufzeittest. SVG deterministisch aus dem Prüfskript erzeugt
und mit Inkscape gerendert/visuell kontrolliert.

### PR #174 – Sichtbarkeit: Warum ein Segmentgraph nicht genügt

[PR #174](https://github.com/ixylon88/DescentMaster-Revival/pull/174) ·
[Formatdokument und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#exact-visibility-prerequisites-fvi-masks-and-wall-traversal-pr-174).

![Sichtlinie durch zwei Segmente und strikte Festkomma-Masken](figures/d1-fvi-visibility-masks.svg)

Eine Explosion umfasst nicht automatisch sämtliche Objekte in
ihrem Schadensradius. Nach der Quick-Distance-Prüfung fragt die
Engine FVI (Find Vector Intersection) nach der Sichtlinie vom
neu erzeugten Feuerball zum Zielmittelpunkt. Die allgemeine
Sichtfunktion übergibt 0x10 als Radius, also 16/65536 =
0,000244140625 Welteinheiten. **Für die radiale Explosion
reduziert die Kollisionsmatrix den Radius jedoch auf null**:
Feuerballobjekte besitzen keine Wandkollision. Der Radius im
Aufruf ist daher nicht der eigentliche Schnittradius. Andere
Objekte blockieren die Sichtlinie nicht (kein FQ_CHECK_OBJS).

**Drei verschiedene Masken.** Für Q=65536, inward-Normale n,
Ebenenanker q und Mittelpunkt p lautet der rohe Abstand

$$
d=\left\lfloor \frac{\sum_j n_j(p_j-q_j)}{Q}\right\rfloor
$$

$$
C_i=[d_i<-250],\qquad F_i=[d_i-r<-250].
$$

Der Center-Test ist unabhängig von r. Bei r=16 wäre das
Face-Bit bereits für d<-234 gesetzt, der Center-Test erst
für d<-250. Bei d=-234 ist das Face-Bit nicht gesetzt.
Für eine Explosion entfällt diese Differenz, doch an einer
gefalteten Seite bleibt die Unterscheidung entscheidend:
Zwei Face-Bits (je eines pro Dreieck, Bits 2s und 2s+1)
werden abhängig von der Faltung mit OR oder AND zu einem
Side-Bit zusammengefasst:

$$
S_s=\begin{cases}
F_0\lor F_1 & f>250,\\
F_0\land F_1 & f\le250.
\end{cases}
$$

Die Center-Maske verwendet dieselbe Faltung mit C statt F.
Bei einer ungeteilten Seite ist nur der gerade Face-Bit
belegt. **FVI prüft die einzelnen Face-Bits**, nicht nur die
aggregierte Seitenmaske. Bei einem AND-Fold kann daher eine
einzelne Fläche als Schnittkandidat markiert sein, obwohl
die Seiten- und Center-Maske kein Bit setzen.

**Geometrie der Sichtlinie.** Mit A,B als ursprünglichen
Endpunkten, D=B−A und N=dot(n,A−q)−r, K=−dot(n,D)
berechnet die Engine zunächst k=trunc(Q N/K). Bei zulässiger
Arithmetik gilt für den Schnittpunkt komponentenweise:

$$
P_j=A_j+\operatorname{trunc}\left(\frac{D_j N}{K}\right).
$$

Das ist nicht dasselbe wie eine vorab auf 16.16 gerundete
Multiplikation mit k. Das öffentliche VECMAT.ASM zeigt
das elegante IMUL/IDIV-Verfahren: je Komponente direkt
den vollen Zähler multiplizieren und durch K teilen.
Anschließend projiziert die Engine den Schnittpunkt und
die Eckpunkte auf zwei Achsen. Sie lässt die betragsmäßig
größte Normalkomponente weg (Gleichstand: z vor y vor x),
kehrt bei negativer Komponente die Achsenfolge um und
berechnet pro orientierter Kante e und u=P−V:

$$
E=\left\lfloor\frac{u_i e_j}{Q}\right\rfloor-
\left\lfloor\frac{u_j e_i}{Q}\right\rfloor.
$$

Ein negatives E markiert eine außerhalb liegende Kante,
null ist zulässig. Die getrennten Fixed-Multiplikationen
und die genaue Wahl der Projektionsachsen sind wesentlich.
Der endliche Radius und die besonderen Randfälle sind
weiterhin Gegenstand der nächsten Implementierung.

Bei einem passierbaren geometrischen Schnitt durchsucht
FVI das nächste Segment rekursiv mit den ursprünglichen
Endpunkten. Die Explosion erlaubt WID_FLY oder exakt
WID_TRANSPARENT_WALL (6) mit FQ_TRANSWALL. Dafür ist
nicht die Transparenz eines einzelnen Pixels entscheidend:
Ohne Sekundärtextur zählt das Transparenzflag der
Primärbitmap, sonst das Super-Transparenzflag der
Sekundärbitmap. Auch eine gerade öffnende Tür erhält
WID=6. Das Ergebnis HIT_NONE genügt der Sichtfunktion;
sie prüft keinen Zielsegmentindex. Die 100er-Besuchsliste
und der Radius-null-Fallback haben Sonderfälle, die nicht
durch bloße Erreichbarkeit ersetzt werden dürfen.

**C89 und Belege.** Die gemeinsame Geometrie stellt nun
alle drei Masken bereit. Die bisherigen Center-APIs nutzen
r=0 und behalten ihre Semantik; keine zusätzliche Lese-
oder Schreibfreigabe und keine komplette Raycast-Simulation.
47 statische Instruktionsanker bestätigen Wrapper, Masken,
Radius-Nullsetzung, Wandprüfung und Rekursionsgrenze im
passenden DOS-Profil; Kollisionsmatrix, Ebenen- und
Kantenschnitt wurden hier aus dem öffentlichen Quellcode
hergeleitet, nicht separat als Laufzeitspur bestätigt.

44 C89/UBSan-Punktprüfungen (13 neu), 332 Strukturprüfungen,
31 integrierte Gruppen. 60.612 synthetische Seitenabfragen
und 651.624 Segmentabfragen über 81.453 Segmente aus 177
unterschiedlichen kompatiblen Levelkandidaten, keine
Abweichung vom Python-Maskenmodell; 325.812 zusätzliche
Vergleiche des bisherigen Center-API. In 9.246
Referenzabfragen war mindestens ein Face-Bit gesetzt,
das entsprechende Side-Bit dagegen nicht. 35 Abfragen
zeigten die Side-/Center-Differenz bei nominal r=16.
Sechs nicht unterstützte Level- und sechs nicht lesbare
Container-Kandidaten separat gezählt. Nur anonymisierte
Zahlen; Archiv unverändert, SVG gerendert und geprüft.
Keine Aussage über tatsächliche Sichtbarkeit eines
konkreten Spielobjekts und kein Originalspiel-Laufzeittest.

### PR #175 – IMUL/IDIV und die Präzision des Schnittpunktes

[PR #175](https://github.com/ixylon88/DescentMaster-Revival/pull/175) ·
[Formatdokument, Quellcodebelege und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#plane-and-projected-edge-arithmetic-diagnostics-pr-175).

![Rationale Schnittpunktberechnung und projizierter Kantentest](figures/d1-fvi-intersection-rounding.svg)

Die vorige Untersuchung zeigte, welche einzelnen Flächen
FVI überhaupt prüft. Jetzt ist auch die dort beschriebene
Ebenen- und Kantenarithmetik in einem unabhängig geprüften
C89-Diagnosemodell vorhanden.

Mit Q=65536, D=B−A, N=dot(n,A−q)−r und K=−dot(n,D)
berechnet die Engine k=trunc(QN/K) für die
Überlaufprüfungen. Die Schnittpunktkoordinate selbst wird
**direkt mit dem ursprünglichen Zähler und Nenner** gebildet:

$$
P_i=A_i+operatorname{trunc}left(rac{D_iN}{K}
ight).
$$

Der DOS-Code bei 0x670a9 bestätigt drei IMUL/IDIV-Paare.
Für A=(0,0,1), B=(200000,0,−2) und die Ebene z=0
sind N=1, K=3 und k=21845. Ein vorab gerundetes k
mit Fixed-Multiplikation ergäbe x=66665; die Engine
berechnet x=66666. Interessant: Bei vertauschten
Endpunkten ergibt sich x=66667. IDIV rundet gegen null,
also in Abhängigkeit vom Vorzeichen der Verschiebung.
Der ideale Schnittpunkt ist x=66666⅔. Die Zahlen
sind Rohkoordinaten, keine gemessenen Spielpositionen.

Eine weitere elegant formulierte Originalprüfung verwendet
nach der Betragsbildung IMUL, SAR EDX,15 und OR DX,DX:

$$
|D_i k|ge 2^{47}quadRightarrowquad
	ext{kein Schnitt nach Engine-Guard}.
$$

Parallelität, N/K>1 und der konservative
Betragsquotient floor(|N|/32768)≥|K| führen ebenfalls
zur Ablehnung. Ein negatives k kann dagegen zulässig
sein. Die Diagnose ist also kein Beweis eines Treffers
auf dem vorwärts gerichteten Geradenstück. Außerhalb
des unterstützten signed-32-Bit-Bereichs verweigert
unser Modell eine Auswertung, anstatt Überläufe zu
simulieren. Die schon vorhandene Dot-Sättigung bleibt
erhalten.

**Kantenprüfung:** Nach Auswahl zweier Achsen (Gleichstand
der Normalkomponenten z > y > x) berechnet die Engine
pro Kante den diskreten Test

$$
g=leftlfloorrac{u_i e_j}{Q}
ight
floor-
  leftlfloorrac{u_j e_i}{Q}
ight
floor .
$$

Das sind zwei getrennte IMUL/SHRD16-Operationen im
Originalassembler. Beispielsweise liefern e=(3,2) und
u=(1,1) in Rohkoordinaten die unskalierte Differenz −1,
aber beide Fixed-Produkte sind null. Das Edge-Bit bleibt
daher ungesetzt. Bei g=0 wird die Grenze akzeptiert.
Diese Diskretisierung und die Bitmaske dürfen nicht
durch eine reelle Determinante ersetzt werden.

Die neue gemeinsame C89-Arithmetik nutzt die vorhandenen
32-Bit-Limbs, keine 64-Bit-C-Erweiterung und keine
Gleitkommazahlen. Die Diagnose unterscheidet Treffer,
originalen No-hit-Guard und nicht unterstützte
Arithmetik. Eine Edge-Maske allein beweist keine
gültige Polygonfläche. Keine neue Leseoperation,
keine Schreibfreigabe, keine vollständige Raycast-Engine.

57 zusätzliche statische DOS-Anker in einem passenden
Profil bestätigen Guard-, Schnittpunkt-, Projektions-
und Kantencode. Die genaue Quellenzuordnung und Adressen
stehen im Formatdokument. 421.092 Ebenen-/Kantenabfragen
(Synthetik und anonymisierte Levelgeometrie) stimmen mit
dem unabhängigen Python-Arithmetikmodell überein;
36 Normal-/Schnitt-/Kantentests (15 neu), 44 Punkt-,
332 Strukturprüfungen und 31 integrierte Gruppen.
60.612 frühere synthetische Maskenabfragen unverändert.

Aus 177 kompatiblen Levelkandidaten wurden über 81.453
Segmente 192.070 Ebenen- und 192.068 Kantenabfragen
gebildet. 150.319 der erfolgreichen Ebenenabfragen
weichen vom Vergleichswert mit vorab gerundetem k
und Fixed-Multiplikation ab. Getestet wurden konstruierte
Linien vom Segmentzentrum durch eine ausgewählte
Fläche, nicht tatsächliche Spielverläufe; 205
Kantenabfragen verweigerten die nicht unterstützte
Arithmetik in beiden Modellen. Sechs nicht unterstützte
Level- und sechs unlesbare Containerkandidaten separat
gezählt. Archiv unverändert, SVG gerendert und geprüft.
Keine Laufzeit- oder Sichtbarkeitsgarantie.

### PR #176 – Portalrekursion, Besuchsliste und bedingte Indexgrenze

[PR #176](https://github.com/ixylon88/DescentMaster-Revival/pull/176) ·
[Formatdokument, Quellcodebelege und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#ordered-portal-traversal-audit-and-the-visited-list-boundary-pr-176).

![Geometrische Portalrekursion, Distanzminimum und globale Besuchsgrenze](figures/d1-fvi-portal-traversal.svg)

Die drei bisherigen Geometriebausteine (Masken,
Ebenenschnitt, projizierte Kanten) erklären die Auswahl der
Portal-Kandidaten. Nun wird auch die Reihenfolge der bereits
klassifizierten Kontakte unabhängig geprüft. FVI untersucht
die gesetzten einzelnen Face-Bits in der Reihenfolge
b=2s+f, s=0…5, f=0…1. Es sucht nicht beliebig in
erreichbaren Nachbarsegmenten: Erst ein geometrischer
Kontakt und ein passierbares Portal führen zur Rekursion.
Die ursprünglichen Endpunkte bleiben bei jedem
rekursiven Aufruf identisch. Die globale Besuchsliste
verhindert, dass ein bereits besuchtes Kind erneut
betreten wird; die Eingangsseite wird davor übersprungen.

**Eine interessante Präzisierung zu PR #174:** Im ersten
Aufruf ist entry_seg=−2. Genau −2 ist aber auch der
Sentinel einer externen Seite. Falls ein solcher
Nachbar am Start ein Face-Kandidat ist, überspringt
die Engine ihn vor dem geometrischen Test und vor der
WID-Wandprüfung. In späteren Aufrufen wird das wirkliche
Elternsegment übergeben; dort greift der externe
Sentinel nicht als Eingangssegment. Dass eine externe
Wand normalerweise WID=8 ist, bleibt richtig; die
Prüfungsreihenfolge ist entscheidend.

**Nächstgelegener Wandkontakt.** Die Distanz wird vom
ursprünglichen Startpunkt der Sichtlinie berechnet,
nicht vom zuletzt durchquerten Portal. Es ist die
euklidische Distanz, keine Quick-Distance und auch
keine Summe von Portalabständen:

$$
d_	ext{best}^{(0)}=2^{31}-1,qquad
d_	ext{best}^{(j+1)}=
egin{cases}
d_j & d_j<d_	ext{best}^{(j)},\
d_	ext{best}^{(j)} & 	ext{sonst}.
end{cases}
$$

Bei Gleichstand bleibt der erste Kandidat der
Tiefensuche erhalten. Bei einem Wandtreffer und einem
vorhandenen Endpunktkandidaten hat der Wandtreffer
Vorrang. Kein Wandtreffer bedeutet im Original
jedoch nicht automatisch, dass ein Endsegment
ermittelt werden konnte; HIT_NONE kann auch mit einem
nicht aufgelösten Segment auftreten.

**Die globale 100er-Grenze.** Der Quellcode speichert
einen zuvor unbesuchten Nachbarindex in der Besuchsliste,
erhöht den Zähler und prüft erst dann n≥100. Die
100. Entdeckung steht daher noch in der Liste (Index
99), das Segment wird aber nicht mehr betreten.
Die Begrenzung ist global pro Suche, keine reine
Rekursionstiefengrenze.

Bei einer künstlichen Kette mit 100 Segmenten und einem
späteren, noch offenen Geschwisterzweig des ersten
Segments lässt sich die zuvor vermutete Reihenfolge
konkret zeigen: Beim Zurückkehren aus den rekursiven
Aufrufen bleibt n=100 erhalten; der nächste unbesuchte
Nachbar würde einen Schreibversuch an Index 100
auslösen. Der Prüfzeiger stoppt **vor** diesem Zugriff.
Der Originalassembler bestätigt die Reihenfolge.
Ein realer Spielstrahl, mit dem dieser bedingte
Out-of-bounds-Fall auftritt, wurde nicht nachgewiesen.
Es handelt sich deshalb nicht um einen beobachteten
Spielabsturz oder einen belegten Save-Defekt.

Die unabhängige C89-Diagnose führt die Tiefensuche mit
einem kleinen beschränkten expliziten Frame-Stack aus,
bricht beim Limit global ab und unterscheidet
Endpunktkandidat, Wand, nicht aufgelöstes Ziel,
Limit, unbekannten Kontakt und ungültige Eingabe.
Es ist ein Audit bereits klassifizierter Kontakte,
keine komplette FVI-Implementierung und kein
neuer Schreibfilter. Insbesondere die genaue
Normalisierung/Kantenkontaktlogik und die lebenden
Wandzustände werden nicht erraten.

**Belege.** 34 statische Kontrollfluss-Anker in
einem passenden DOS-Profil (teils frühere Anker
in neuem Kontext), 59 C89/UBSan-Punktprüfungen
(15 neu), 332 Strukturprüfungen, 31 integrierte
Gruppen. Die 3.745 abstrakten und geometrisch
vorklassifizierten Traversierungen stimmen mit dem
unabhängigen rekursiven Python-Modell überein.
Aus 177 kompatiblen Levelkandidaten und 81.453
Segmenten bilden wir 531 reine Topologie-Stresstests:
525 gelangen an die globale Grenze. Das ist eine
absichtlich ungeometrische Prüfung, keine
Häufigkeitsangabe für einen Originalspiel-Fehler.

Außerdem führen 708 hypothetische Radius-null-Strahlen
zwischen benachbarten Segmentzentren zu 570
Endpunktkandidaten und 138 unbekannten Kontakten;
keiner erreicht die Besuchsgrenze. Alle echten
Nachbarlinks wurden dabei hypothetisch als offen
angenommen; echte Türen, Bitmap-/Wandzustände,
Sonderkontaktfälle und Spielverläufe sind nicht
vollständig geprüft. Sechs nicht unterstützte
Level- und sechs unlesbare Container-Kandidaten
separat gezählt. Archiv unverändert, SVG gerendert
und geprüft. Die früheren synthetischen Masken-
und Schnittpunktprüfungen sind unverändert grün.

Die Untersuchung soll die sichere Editorvalidierung
unterstützen. Wir brauchen dafür keine vollständige
Rekonstruktion aller dynamischen Engine-Zustände;
die neu gewonnenen Geometrieerkenntnisse bleiben
als Diagnose und Forschungsgrundlage getrennt.

### PR #177 – Objektidentität, wiederverwendbare Slots und Signaturen

[PR #177](https://github.com/ixylon88/DescentMaster-Revival/pull/177) ·
[Formatdetails, Originalquellen, Tests und Reproduktion](../file-formats/D1_EXPLOSION_TARGET_UNION.md#slot-identity-signature-reconstruction-and-index-only-explosion-targets-pr-177).

![Objektindex, Signatur, verzögerte Explosion und Wiederherstellung des Signaturzählers](figures/d1-object-slot-identity.svg)

Zwei Objekte können zeitlich nacheinander denselben der
350 Speicherplätze belegen. Ein Slot ist eine Adresse,
nicht notwendigerweise die Identität des ursprünglichen
Objekts. In einem 264-Byte-DGSS-Objektrecord steht die
32-Bit-Signatur bei Offset 0. CT_WEAPON speichert
parent_type (158, 2 Byte), parent_num (160, 2 Byte) und
parent_signature (162, 4 Byte). Der Vergleich des Paars
(i, σ) unterscheidet gewöhnliche Slot-Wiederverwendung.
Ein Beispiel: Die Waffe erinnert sich an (17,42). Wird
Slot 17 freigegeben und erneut mit Signatur 43 belegt,
stimmt der Index weiterhin, die Signatur aber nicht.

**Allokation und Freigabe:** Bei der Freiliste F und
n belegten Slots gilt beim Erfolg i=F[n], n'=n+1.
Freigabe setzt OBJ_NONE und Signatur −1, dann n'=n−1,
F[n']=i. Der zuletzt freigegebene Platz ist ohne
zwischenzeitliche Änderungen der nächste Allocator-Treffer.
OF_SHOULD_BE_DEAD ist hingegen nur eine vorgemerkte
Entfernung. Der Spieler hat dabei einen eigenen Ablauf.
Ein voller Pool mit n=350 liefert −1, ohne den
Signaturzähler zu erhöhen.

**Laden eines Spielstands:** STATE.C übernimmt belegte
Signaturen und rekonstruiert den nächsten Wert als

    σ_neu = 1 + max({0} ∪ {σ_i | type_i ≠ OBJ_NONE}).

Der Vergleich ist vorzeichenbehaftet. Auch belegte,
zur Entfernung vorgemerkte Slots zählen mit; leere Slots
nicht. Die Freiliste wird rückwärts neu aufgebaut,
sodass nach dem Laden der kleinste freie Slot zuerst
belegt wird. Die frühere LIFO-Historie ist nicht im
Spielstand enthalten. Der Diagnosekern meldet den nicht
darstellbaren nächsten signed-32-Bit-Wert separat.

Bei normaler monotoner Erzeugung eines Projektils gilt
vor einem eventuellen Überlauf und ohne atypische
Referenzzuweisung

    σ_eltern < σ_waffe ≤ max(0, belegte σ) < σ_neu.

Eine gewöhnliche alte Elternsignatur kann somit nicht
allein durch Rücksetzen des Zählers zum unmittelbar
nächsten Wert werden, solange ihre Waffe noch belegt ist.
Ein bewusst widersprüchlicher synthetischer Datensatz
(Waffe 41 verweist auf den freien Slot 1 mit historischer
Signatur 42, rekonstruierter Zähler 42) illustriert
hingegen, dass das gespeicherte Paar keine Historie
beweist. Dieses Beispiel verletzt die normale
Erzeugungsreihenfolge und ist ausdrücklich kein
nachgewiesener weiterer Originalbug.

Die Konsumenten unterscheiden sich: laser_are_related
prüft Index plus Signatur (mit der bereits bekannten
Proximity-Zeitbedingung in Vorwärtsrichtung), Geschwister
vergleichen die Elternsignaturen und einige Kollisions-
bzw. Scorepfade prüfen nur Teile der Identität.
Die Smart-Kinder-Erzeugung folgt dagegen den aktuellen
Slotinhalten und prüft diese Signatur nicht. Ein
Typwechsel bei gleicher Signatur (etwa Spieler/Ghost)
ist nicht zwingend eine neue Objektidentität.

**Explosionen:** Die expl_info-Union speichert bei Offset
166 nur delete_objnum, keine Signatur des Ziels.
OF_EXPLODING und CT_NONE halten im normalen Ablauf
das Objekt bis zur nächsten Stufe vor; gewöhnliche
Roboter sind auch nicht in der Reclaim-Auswahl
für kurzlebige Effekte. Die zweite Feuerballstufe
bekommt bei Erfolg delete_time=lifeleft/2 und denselben
Zielindex; bei Allokationsfehler wird unmittelbar die
Zielbehandlung ausgeführt. Bei Ablauf liest sie den
Index erneut, ohne historische Identität nachzuweisen.
Ein belegter Slot ist folglich nur ein aktueller
Kandidat, keine Garantie, dass das ursprüngliche
Objekt noch dort ist. Wir diagnostizieren die
Unterscheidung unabhängig, ohne das originale Spiel,
seinen 1.5a-Grafikpatch oder die Editor-Schreibfreigabe
zu verändern.

**Ergebnisse:** 75 C89/UBSan-Objektprüfungen (31 neu),
332 Strukturprüfungen, 31 integrierte Testgruppen,
79 statische Assembleranker. Gegen einen unabhängigen
Python-Oracle: 402 künstliche Tabellen mit 29.846 Slots
(60.094 Vergleiche), 15 exakte private Layoutkandidaten
mit 1.769 Slots (3.553 Vergleiche); zusammen 63.647
Vergleiche ohne Abweichung. 506 Slots leer, 1.263
belegt, keine negativen oder doppelten belegten
Signaturen. Vier aktive Waffen-Elternreferenzen,
alle mit übereinstimmender Signatur und Typ;
keine aktiven geplanten Explosionsziele. Die privaten
Daten blieben unverändert; die synthetischen
Grenzfälle sind keine Stichprobe der Spielrealität
und liefern keine Häufigkeit von Bugs. Das SVG ist
gespeichert, gerendert und geprüft.

Der zuvor gefundene FVI-Listen-Grenzfall (PR #176)
ist außerdem als **vermuteter historischer
Implementierungsfehler** separat im Referenzprojekt
erfasst. Ein realer Spielablauf oder Absturz ist
nach wie vor nicht nachgewiesen; eine statistische
Auftretenswahrscheinlichkeit ist nicht schätzbar.

### PR #178 – Explosionszeitgeber, Frame-Reihenfolge und Allokationsgrenzen

[PR #178](https://github.com/ixylon88/DescentMaster-Revival/pull/178)

[Detailreferenz und reproduzierbare Prüfung](../file-formats/D1_EXPLOSION_TARGET_UNION.md#frame-order-overlapping-thresholds-and-allocation-failure)

![Zeitgeber, Slotreihenfolge und Allokation](figures/d1-explosion-frame-order.svg)

OBJECT.C durchläuft nach dem anfänglichen Cleanup die
Objekte in aufsteigenden Slotindizes. Die obere Grenze
Highest_object_index wird dabei erneut gelesen. Für einen
aktiven Feuerball und eine Frame-Dauer Δ gilt in 16.16-Rohwerten

    L' = max(0, L − Δ),
    S = (Tspawn ≥ 0) ∧ (L' ≤ Tspawn),
    D = (Tdelete ≥ 0) ∧ (L' ≤ Tdelete).

Der spezielle Wert IMMORTAL_TIME (0x3fffffff) überspringt
die Subtraktion. Bei nicht darstellbarem signed-32-Bit-Ergebnis
meldet unser Diagnosekern Unterlauf, statt Wraparound
anzunehmen. Beim Erreichen von null wird der Feuerball zur
Entfernung vorgemerkt; die Zeitgeber werden trotzdem geprüft.

FIREBALL.C prüft immer zuerst den Spawn-Zweig. Selbst bei
L=10, Tdelete=4, Tspawn=2 und Δ=8 kommt die Spawnprüfung vor
der Deleteprüfung, obwohl in kontinuierlicher Zeit die
Delete-Schwelle zuerst erreicht würde. Das ist ein künstlich
kombinierter Zustand: Die gewöhnlichen Produzenten aktivieren
jeweils nur einen der beiden Zeitgeber. Beim Spawn ist ein
Ziel außerhalb des aktuellen Indexpräfixes ein vorzeitiger
Return; somit wird der alte Delete-Zweig dann nicht erreicht.
Schlägt nur die sekundäre Allokation fehl, wird das Ziel
unmittelbar behandelt und die alte Delete-Prüfung folgt
bei normaler Rückkehr dennoch. Ein Delete-Versuch ist
nicht gleichbedeutend mit einer erfolgreichen Entfernung.
Hier ist kein weiterer Originalbug nachgewiesen.

**Neue Objekte altern gegebenenfalls noch im selben Frame.**
Für den aktuell bearbeiteten Slot i und einen neu belegten
Slot j gilt unter unveränderten Bedingungen:

    j > i: frühester weiterer Besuch im selben Frame,
    j < i: frühester weiterer Besuch im nächsten Frame.

Die neue Stufe startet mit der Clip-Spielzeit P und
Tdelete=floor(P/2). Beim ersten Besuch wird die gesamte
Frame-Dauer abgezogen, nicht die Restzeit nach dem
Spawn-Schwellenübertritt. Für P=10 und Δ=6 ergibt sich
L'=4 ≤ 5. Das Ziel wird somit schon beim ersten zulässigen
Besuch zur Halbzeit behandelt. Der tatsächliche Besuch
ist von Belegung, Flags und zwischenzeitlichen Eingriffen
abhängig; es handelt sich nicht um eine Laufzeitmessung.

**Poolgrenze:** Bei 349 von 350 belegten Slots nach
initialem Cleanup und zwei fälligen Quellen füllt die
erste erfolgreiche Sekundärallokation den Pool, die
zweite scheitert ohne intervenierende Freigabe. Das Flag
OF_SHOULD_BE_DEAD gibt den Slot nicht unmittelbar frei.
Die erste und die zweite Quelle können daher einen
unterschiedlichen Ablauf nehmen. Die Zielbehandlung kann
das Modell ersetzen, das Rendern deaktivieren oder die
Entfernung vormerken; sie muss nicht idempotent sein.

Der unabhängige C89-Diagnosekern beschreibt einen
einzelnen bedingten Timeraufruf mit explizit vorgegebenem
Allokationsergebnis. Er dereferenziert keine Zielobjekte
und simuliert weder Freiliste noch Callback-Seiteneffekte.
Die bisherigen Strukturgrenzen und Schreibfreigaben
bleiben unverändert.

**Prüfbefund:** 101 C89/UBSan-Objektprüfungen (26 neu),
332 Strukturprüfungen, alle 31 integrierten Gruppen.
82 statische DOS-Assembleranker. Gegen den unabhängigen
Python-Oracle: 90.552 systematische und 5.000 zufällige
synthetische Vergleiche, sechs bedingte Ordnungsbeispiele,
7.076 Vergleiche aus 15 privaten Layoutkandidaten mit
1.769 Slots und je vier hypothetischen Frame-Dauern.
Insgesamt 102.634 Vergleiche ohne Abweichung. Nur zwei
CT_EXPLOSION-Objekte, keine aktiven geplanten Ziele im
Referenzbestand. Die synthetischen Grenzfälle sind keine
Häufigkeitsstichprobe; die Originalspiel-Laufzeit wurde
nicht ausgeführt. Private Referenzdaten blieben unverändert.
Das SVG wurde gerendert und geprüft.

### PR #179 – Waffen-Eltern: welche Referenz prüft welcher Konsument?

[PR #179](https://github.com/ixylon88/DescentMaster-Revival/pull/179) ·
[Detailreferenz mit Quelltext- und Assemblerankern](../file-formats/D1_EXPLOSION_TARGET_UNION.md#parent-consumers-stored-metadata-current-slot-and-local-attribution)

![Waffen-Eltern: Typ, Index, Signatur und ID](figures/d1-weapon-parent-consumers.svg)

Die Elternreferenz besteht aus gespeichertem Typ t,
Index p und Signatur s. Der aktuelle Inhalt des Slots p
hat Typ T, typabhängige ID I und Signatur S. Für den
lokalen Spieler seien pL, iL, sL Index, Spielernummer und
ConsoleObject-Signatur. Sechs unterschiedliche Aussagen
werden in der Originalengine benutzt:

    A = (t == OBJ_PLAYER)    gespeicherter Typ
    B = (T == OBJ_PLAYER)    aktueller Typ
    C = (p == pL)            lokaler Index
    D = (s == sL)            lokale Signatur
    E = (I == iL)            numerische ID
    F = (s == S)             aktuelle Signaturgleichheit.

Eine gewöhnliche Elternreferenz auf den lokalen Spieler
erfüllt alle sechs. Bei einer Wiederbelegung oder einem
Typwechsel können sie auseinanderfallen. Eine ID ist
typabhängig: Roboter-ID 0 ist keineswegs Spieler 0.

**Homing:** Die erste Zielsuche im Einzelspielermodus
verwendet C, im Multiplayer A. Die vollständige
Zielsuche überspringt den Elternindex p ohne
Signaturprüfung. Bei Verlust des Ziels und fälliger
Neusuche wird stattdessen B geprüft; das Spiel sucht
abhängig von Spielmodus und bisherigem Zieltyp. Das
ist nicht dieselbe Auswahlregel wie bei der ersten
Zielsuche. Die Teamprüfung benutzt aktuelle Slotdaten.

**Wand und Reaktor:** Die Wandkollision übergibt die
aktuelle ID I, sofern B wahr ist, andernfalls −1.
Sprengbare Wände werden in wall_hit_process noch vor
dem Vergleich mit der lokalen Spielernummer behandelt.
Schlüssel und Türbedingungen folgen erst danach.
Der direkte Reaktortreffer benutzt zuerst A. Bei E
kann er das frühe Hit-Flag setzen, obwohl im späteren
Schadenspfad der Elternindex zusätzlich im aktuellen
Indexpräfix liegen und B wahr sein muss. Ein numerisch
gleiches Objekt-ID-Feld ist also kein Beweis für
Spieleridentität oder tatsächlichen Reaktorschaden.

**Punktevergabe:** Beim direkten Robotertreffer ist
nach erfolgreicher Zerstörung die Elternsignatur
maßgeblich (D); bei radialem Schaden ist der
Elternindex maßgeblich (C, bei vorhandenem
Explosionsquellobjekt). Auch die KI-Aufmerksamkeit
prüft den Index. Andere Bedingungen bleiben dabei
erhalten. Die Originalfunktionen sind keine einzige
einheitliche Identitätsprüfung.

**Zwei Projektile:** Sind K die Gleichheit der
Waffen-ID, N die Gleichheit der Elternindizes und Q
die Gleichheit der Elternsignaturen, dann prüft
laser_are_related im Geschwisterzweig Q (mit der
Proximity-Ausnahme). Die spätere Abkürzung in
collide_weapon_and_weapon prüft K ∧ N unter der
Destroyable-Vorbedingung. Für K=N=wahr, Q=falsch
sind die Aussagen offensichtlich verschieden.
Eine tatsächliche Kollision oder ein weiterer
historischer Bug ist aus dem synthetischen Beispiel
nicht nachgewiesen.

Der neue C89-Diagnosekern hält die Teilinformationen
getrennt, markiert fehlende aktuelle Slotdaten als
unbekannt und dereferenziert keine unsaved Indizes.
Auch freie bzw. zur Entfernung vorgemerkte Slots
bleiben als solche gekennzeichnet. Die bisherige
Identitätsdiagnose und die Schreibfreigabe bleiben
unverändert. Keine Implementierung von Spielphysik
oder vollständigem Homing-/Kollisionsablauf.

**Prüfbefund:** 121 C89/UBSan-Objektprüfungen (20 neu),
332 Strukturprüfungen, alle 31 integrierten Testgruppen,
63 statische Assembleranker. 70.088 synthetische
Vergleiche (33.224 Einzelquellen, 36.864 Paarfälle),
1.769 Einzelquellen- und zwei Paarvergleiche aus
15 privaten Layoutkandidaten: insgesamt 71.859 ohne
Abweichung. Bei den vier aktiven Waffen stimmen
die aktuellen Signaturen überein; keine Differenz
der gespeicherten/aktuellen Spielertyp-Prüfung oder
der lokalen Index-/Signaturprüfung. Zwei aktive
innerhalb desselben Layouts gebildete Waffenpaare,
keine Divergenz der verglichenen Kriterien. Keine
Aussage zur statistischen Fehlerhäufigkeit. Die
Referenzdaten blieben unverändert, keine Originalspiel-
Laufzeitmessung. Das SVG wurde gerendert und geprüft.

### PR #180 – Zielreferenzen und persistente Treffer: zwei Indexfelder ohne Signatur

[PR #180](https://github.com/ixylon88/DescentMaster-Revival/pull/180) ·
[Detailreferenz mit Quelltext- und Assemblerankern](../file-formats/D1_EXPLOSION_TARGET_UNION.md#weapon-target-and-last-hit-references)

![Homing-Zeitgrenze, periodische Zielsuche und persistente Treffer](figures/d1-weapon-target-references.svg)

Im 264-Byte-Objekt stehen last_hitobj (Offset 170) und
track_goal (Offset 172) als vorzeichenbehaftete 16-Bit-Indizes,
ohne die zugehörige historische Objektsignatur. Im Gegensatz
zur Elternreferenz kann ein inzwischen wiederbelegter Slot
dadurch nicht anhand dieser Felder als anderer Gegenstand
erkannt werden. −1 kennzeichnet die fehlende Referenz.
last_hitobj wird explizit auf −1 initialisiert; track_goal
ist nach der allgemeinen Nullinitialisierung zunächst 0.
Homing-Start und Smart-Kinder schreiben ihre Zielwahl
anschließend in track_goal. Das ist kein Nachweis, dass
jedes mögliche Erzeugungsszenario dieselbe Initialisierung
durchläuft; inaktives Homing liest das Feld nicht für diesen
Controller.

**Zeitgrenze:** Sei C die Erzeugungszeit und G die Spielzeit,
beide rohe signed 16.16-Werte. HOMING_MISSILE_STRAIGHT_TIME
ist F1_0/8, also 8192. Der Homing-Zweig ist erst bei

    G > C + 8192

erreichbar (sofern die davorliegenden Abbruchbedingungen
nicht greifen). Das entspricht 0,125 s; der Kommentar
in LASER.C nennt irrtümlich eine halbe Sekunde. Die frühere
Zeitangabe und beide Smart-Kind-SVGs sind in diesem PR
transparent korrigiert. Der ausführbare Code addiert 0x2000
und überspringt den Zweig bei größerer oder gleicher Summe.
Die Diagnose bewertet einen Überlauf der signed Addition
separat, nicht als Simulation eines Überlaufs der Engine.

**Zeitliche Zielsuche:** Ein noch verfolgbares altes Ziel wird
in jedem Frame übernommen. Bei nicht verfolgbarem Ziel findet
eine neue Suche nur statt, wenn für Waffenindex w und Frame F

    (F XOR w) mod 4 = 0  <=>  F mod 4 = w mod 4.

Dazwischen liefert die Funktion −1. Bei erneuter Suche werden
die aktuellen Typen von Eltern- und altem Zielslot benutzt,
nicht deren historische Identitäten. Die Trackability-Prüfung
behandelt −1 und Coop vor der Dereferenzierung; sie testet
unter anderem Tarnung, Richtungsprodukt und Sichtbarkeit.
Sie ist nicht die vollständige Kandidatenauswahl.

Besonders bemerkenswert: Das Suchresultat wird in
Laser_do_weapon_sequence nur einer **lokalen** Variablen
zugewiesen; kein Rückschreiben in den gespeicherten track_goal.
Hypothetisches Beispiel: Waffenindex 2, gespeichertes Ziel 12
bleibt unverfolgbar. Frame 2 findet Ziel 24; Frames 3, 4, 5
liefern −1, Frame 6 darf wieder suchen. Wird die gespeicherte
12 dagegen erneut verfolgbar, kann sie in jedem Frame
übernommen werden. Weder die konkrete neue Zielwahl noch
eine sichtbare Auswirkung sind durch den Snapshot bewiesen.

**Persistenz:** Die Robotertreffer- und Spielertrefferpfade
vergleichen bei PF_PERSISTENT den aktuellen Kontaktindex j
mit dem letzten Index L. Erreichen sie diese Prüfung, gilt:

    j = L:  abbrechen
    j != L: L := j; weitere Kollisionsbedingungen prüfen.

Die Speicherfolge für A=7, B=9 ist bei anfänglichem L=−1
also A, A, B, A → weiter, abbrechen, weiter, weiter.
Es ist ein Eintrag, keine Historie aller Treffer. Selbst
bei anderer Signatur unter demselben Index kann die Prüfung
abbrechen. Das ist eine bedingte Schlussfolgerung aus
der Indexgleichheit, kein beobachteter Slot-Reuse-Fehler.
Davon getrennt ist die temporäre Ignore-Liste einer
Physikbewegung; sie wird nicht in last_hitobj gespeichert.

Der C89-Diagnosekern unterscheidet inaktiv, keine Referenz,
physisch ungültig, nicht gespeichert, frei, vorgemerkt und
belegt bei ungeprüfter historischer Identität. Er untersucht
nur den übergebenen Slot, führt keine Originalsichtbarkeits-
oder Kollisionssimulation aus und ändert keine Schreibfreigabe.

**Prüfbefund:** 159 Objektprüfungen (38 neu), 332
Strukturprüfungen, 31 integrierte Gruppen, 74 statische
Assembleranker. 43.408 synthetische Vergleiche und 10.614
Vergleiche aus 15 exakten privaten Layoutkandidaten, zusammen
54.022 ohne Abweichung. Das Archiv blieb unverändert.
Wichtig: Die vier aktiven Waffen in diesen Layouts sind bei
der kompatiblen Ressourcentabelle weder homing noch persistent.
Die Referenzprüfungen liefern hier daher ausschließlich
inaktive Fälle; der aktive Kontrollfluss ist synthetisch
und statisch geprüft, nicht im laufenden Originalspiel.
Keine Schätzung einer Fehlerhäufigkeit. Alle drei SVGs
wurden gerendert und visuell geprüft.

### PR #181 – Spielerwaffen: Auswahl, Verbrauch und Projektil-ID

[PR #181](https://github.com/ixylon88/DescentMaster-Revival/pull/181) ·
[Detailreferenz mit Quelltext- und Assemblerankern](../file-formats/D1_PLAYER_WEAPON_RESOURCES.md)

![Waffenauswahl, getrennte Verbrauchs- und Projektilzeilen, Fallback und Schussbedingungen](figures/d1-player-weapon-routes.svg)

Die jeweils fünf gespeicherten Primär- und Sekundärwaffenplätze
sind keine direkten Indizes der Waffentabelle. Ihre Kostenzeilen
sind P = (0, 11, 12, 13, 14) und S = (8, 15, 16, 17, 18).
Für die Erzeugung verwendet Laser die rohe laser_level-Angabe ℓ
(normal 0 bis 3), Spreadfire hingegen die feste Zeile 20.
Bei Quad-Laser werden zwei zusätzliche Gun-Punkte mit derselben
ID benutzt. Spreadfire feuert drei Richtungen von Gun 6.
Alle übrigen normalen Slots verwenden ihre jeweilige Kosten-ID
auch als angeforderte Projektil-ID. Dazu kommen Flare (9) und
die eigene Bombentaste (16, temporär Sekundärslot 2).

Der Konstruktor ersetzt eine außerhalb der deklarierten Zahl
liegende ID durch 0. Nach erfolgreicher Erzeugung liest jedoch
der Aufrufer Laser_player_fire_spread_delay weiterhin
Weapon_info[laser_type].homing_flag mit dem **ursprünglichen**
Index. Für ℓ ≥ 30 liegt dieser außerhalb der physischen
30er-Tabelle, wenn der Pfad erreicht wird. ℓ=4 bis 29 dagegen
ist zwar ungewöhnlich, aber physisch adressierbar. Sie darf
nicht mit einem Index außerhalb des Arrays verwechselt werden.
Das ist ein konkreter Kandidat für die spätere Schreibfreigabe-
prüfung, kein gemessener Absturz im Originalspiel.

Seien O der Besitzbitwert (0/1), A die rohe Munition (u16),
E die signed 16.16-Energie, a die signed Byte-Munitionskosten
und e die signed 16.16-Energiekosten aus der Kostenzeile:

    H = O + 2·[max(E,0) ≥ e] + 4·[A ≥ a].

Manuelle Primärwahl erfordert (H & 5) = 5; Sekundärwahl H = 7.
Die ursprüngliche Funktion setzt dabei negative Energie im
Spielerzustand auf null; unser Diagnosekern verändert nichts.

Die spätere Primärschussbedingung im engeren Sinne ist eine
andere Aussage. Bei Schwierigkeit d=0/1 werden die Kosten
e_d = floor(e·(d+2)/4), sonst e_d=e, verwendet:

    B_P = (E ≥ e_d) ODER (Vulcan-Slot UND A ≥ a)
    B_S = A > 0
    B_Flare = E > 0.

Die erste Aussage enthält ausdrücklich ein ODER; Besitz und
Munition sind nicht durchgängig Bestandteil dieses unmittelbaren
Tests. Der separate Fusion-Ladepfad benötigt u.a. beim Start
zwei Energieeinheiten; die automatische Auswahl prüft H=7 und
überspringt Fusion. Die Reihenfolge dieser Überspringprüfung
lässt für einen hypothetischen nicht verfügbaren aktuellen
Fusion-Slot ohne Alternativen einen nicht terminierenden
Schleifenpfad zu; die Erreichbarkeit eines solchen Zustands
im normalen Originalspiel ist nicht nachgewiesen. Sekundär
wird unabhängig von a genau eine Munition abgezogen; die
Bombentaste benutzt diesen Pfad für Slot 2. Flare prüft positive
Energie vor dem Abzug der Kosten. Feuerrate, Dead/Timing,
Ladezustand, FVI, Allokation und tatsächliche Schussentstehung
sind getrennte Voraussetzungen. Ein erfüllter Teilausdruck
ersetzt niemals eine vollständige Ressourcenvalidierung.

Der neue optionale PIG-Metadatenblock gibt die vier rohen
Kosten-/Taktfelder aller 30 physischen Zeilen zurück (300 Byte).
Der C89-Diagnosekern liefert je Kandidatenaktion fünf Byte
an Routen- und Prüfinformationen. Die bisherigen ABI- und
Schreibfreigaberegeln bleiben unverändert. Keine neue dynamische
Waffen-, Energie- oder Schussphysik; die Modell-, Bitmap-,
Animations- und Soundvoraussetzungen der identifizierten
Zeilen bleiben als separate Ressourcenprüfungen zu übernehmen.

**Prüfbefund:** 100.295 synthetische Routenvergleiche und
180 Referenzvergleiche aus 15 exakten privaten Layoutkandidaten
(12 mögliche Aktionen je Layout); zusammen 100.475 ohne
Abweichung. Dazu 8 synthetische und 14 unterschiedliche
private PIG-Kandidaten, von denen eine private Tabelle
kompatibel ist; 210 physische Zeilenvergleiche. Alle 30
tatsächlich gespeicherten Auswahlen sind im gültigen Bereich,
besessen, manuell auswählbar und erfüllen ihre erste
Schussbedingung. Bei vier Layouts ist Laser ausgewählt und
der rohe Laserlevel außerhalb des gewöhnlichen Bereichs 0–3;
keine der angeforderten Zeilen liegt außerhalb des physischen
oder deklarierten Bereichs der kompatiblen Tabelle.
Die elementaren Auswahl- und Schussbedingungen unterscheiden
sich bei 45 normalen Kandidatenaktionen. Keine Fehlerquote
und keine tatsächliche Spielmessung, die Tabelle wurde
querverglichen und nicht laufzeitbezogen einzeln zugeordnet.
567 C89-Ressourcenprüfungen (19 neu), 1.418 PIG-Prüfungen (16 neu) und 332
Strukturprüfungen, 31 integrierte Gruppen, 69 neue statische
Assembleranker und frühere Force-Regressionsprüfungen
bestanden. Archiv unverändert. SVG gerendert und visuell
geprüft; CI separat.

### PR #182 – Spielerprojektile: Darstellungsressourcen und globales Paging

Die [direkten Ressourcenpfade](../file-formats/D1_PLAYER_WEAPON_RESOURCES.md#player-projectile-visual-resources-and-global-paging-pr-182)
(siehe [PR #182](https://github.com/ixylon88/DescentMaster-Revival/pull/182))
verbinden die in PR #181 ermittelten Zeilen mit den bereits
untersuchten Bitmap-, Vclip-, Polygonmodell- und Sound-Prüfungen.
Die Kostenzeile b liefert das Cockpitbild, während die
angeforderte Projektilzeile r das tatsächliche Modell, den
Bitmap-/Vclip-Index und den Schussklang liefert. Spreadfire
ist das anschauliche Beispiel b=12, r=20.

![Ressourcenpfade der Spielerprojektile](figures/d1-player-projectile-resources.svg)

Bei N deklarierten Waffenzeilen erfordern die direkten
Referenzen 0 ≤ b,r < N ≤ 30. Die Ersatzzeile 0 des
Konstruktors legitimiert eine ungültige angeforderte Zeile
nicht, insbesondere wegen des nachfolgenden Homing-Zugriffs
mit der ursprünglichen ID. Das Cockpitbild wird nur für die
gewöhnlichen zehn Kandidatenaktionen geprüft. Für
Mündungsfeuer werden die beiden möglichen Fälle mit/ohne
Flash getrennt betrachtet; Schussgeräusch ist nicht von
dieser Entscheidung abhängig.

Für Polygonprojektile mit Modellradius R und signed
16.16-Größenverhältnis q gelten die bereits hergeleiteten
Bedingungen:

    R_Projektil = trunc(R · 65536 / q)
    0 < R ≤ floor((2³¹−1)/2), q > 0
    0 < R_Projektil ≤ 2³¹−1.

Bei Vclip-Projektilen muss zusätzlich die signed
Animationsdauer T > 0 sein. Die Entwicklung von lifeleft,
die konkrete Frame-Auswahl und Flugphysik sind nicht Bestandteil
dieser neuen Diagnose. Die bisherige Smart-Kind-Prüfung
behält ihre spezifischen Physik- und Lebensdauerbedingungen.

Davon unabhängig lädt das Spiel alle deklarierten
Waffenzeilen vor. Sei P_x die jeweilige unmittelbare
Paging-Bedingung, dann

    P_gesamt = ∧_(0≤i<N) (P_Bild(i) ∧ P_Flash(i) ∧ P_Wand(i)
                          ∧ P_Darstellung(i) ∧ P_Treffer(i)),

wobei P_Treffer(i) für damage_radius=0 wahr ist, und
negative Animationsselektoren beim Paging übersprungen
werden. Das ist keine vollständige Draw-Prüfung.
Die deklarierten Zeilen werden einmal beim Lesen in einen
optionalen 540-Byte-Block zusammengefasst, ohne zusätzliche
PIG-Dateiöffnung. Keine Erweiterung des Schreib-Gates.

**Assembler:** 17 statisch geprüfte Anker (5 bereits bekannt,
12 neu). Das Cockpitbild wird mit Stride 115 und Offset 113
an 0x94f0–0x9521 gelesen; 0x55b81–0x55c4f belegt den
Paging-Pfad einschließlich der damage_radius-Bedingung
für den Robotertreffer. Details und öffentliche Blob-IDs
stehen in der obigen Detailreferenz.

**Prüfbefund:** 87.450 synthetische und 360 private
Kandidatenvergleiche, zusammen 87.810 ohne Abweichung.
7.944 deklarierte Zeilenvergleiche; 269 synthetische
PIG-Kandidaten (2 verworfen) und 14 private PIG-Kandidaten
(1 kompatibel); 268 globale Paging-Vergleiche, darunter
44 erwartete synthetische Ablehnungen.
Alle 360 Referenzkombinationen wurden akzeptiert
(15 exakte Layoutkandidaten × 12 Aktionen × 2 Flash-Fälle).
Es handelt sich um Queranwendung derselben kompatiblen
Tabelle, nicht um 360 gespielte Schüsse. 587 Ressourcen-,
1.432 PIG- und 332 Strukturprüfungen sowie 31 integrierte
Testgruppen bestanden; bisherige Smart- und Kostenrouten
ebenfalls regressionsgeprüft. Archiv unverändert;
SVG gerendert und visuell geprüft; CI separat.

### PR #183 – Wandressourcen: Wclip, Textur-Paging und Sounds

Die [Detailreferenz zu physischen Wclips](../file-formats/D1_WALL_RESOURCES.md)
(siehe [PR #183](https://github.com/ixylon88/DescentMaster-Revival/pull/183))
verbindet die vorhandenen Textur-, Bitmap-, Sound- und
Animationsprüfungen mit den 24-Byte-Wanddatensätzen der Spielstände.
Ein Wclip belegt 66 Byte, hat maximal 20 Animationsframes und
liefert **Textur-IDs**, nicht Bitmap-IDs. Die Zuordnung erfolgt
über die bereits vollständig nach ihren bisherigen Kriterien
geprüfte Texturtabelle.

![Wandressourcen und getrennte Verbraucher](figures/d1-wall-resource-routes.svg)

Sei c der signed Clip-Selektor einer Wand, n_c die Zahl
ihrer aktiven Frames, N_T die Zahl deklarierter Texturen
und t_(c,j) der signed Texturwert des j-ten Frames.
Für die direkte Vorladeprüfung gilt:

    P(c) = wahr, wenn c < 0;
    P(c) = falsch, wenn c ≥ 30;
    P(c) = ∧_(0≤j<n_c) [0 ≤ t_(c,j) < N_T], sonst.

Ist n_c = −1, hat die Konjunktion keine Elemente, das
Paging also keine Iteration. Eine solche Wclip-Zeile kann
aber keine Tür animieren. Die 30 physischen Plätze sind
weiterhin unabhängig von der lückenhaften Deklarationszahl.

Eine mögliche Öffnungs- oder Schließaktion erfordert zudem
1 ≤ n_c ≤ 20 und die aus PR #121 bekannte Bedingung
für den signed Rohwert T_c der gesamten Animationsdauer:

    Δ = floor(T_c/n_c) ≥ 1  ⇔  T_c ≥ n_c.

Bei gültiger, nichtnegativer verstrichener Zeit τ
errechnet der Originalcode den Frame bei Öffnung bzw.
Schließung (vor den jeweiligen Endzustandsbedingungen) als

    j_auf = floor(τ/Δ)
    j_zu  = n_c − floor(τ/Δ) − 1.

Bei Beschädigung/Explosion einer zerstörbaren Wand wird
n_c, aber nicht die Türdauer T_c verwendet.
Für WCF_TMAP1 (Bit 2) wird die Primärtextur auf beiden
Segmentseiten ersetzt, ansonsten die Sekundärtextur. Der
Quellcode erwartet im zweiten Fall einen nichtnulligen
Frame-Texturwert und eine bereits vorhandene Sekundärtextur.
Die erste Voraussetzung wird jetzt als lokale semantische
Bedingung geprüft, die zweite braucht die konkreten
gespeicherten Seiten. Im untersuchten Retail-Assembler
sind beide Zuweisungen ohne diese Quellcode-Assertion
sichtbar; ein tatsächlicher Fehler ist damit nicht belegt.

Öffnen und Schließen wählen je einen eigenen signed
Sound-Selektor. Dabei gilt: Jeder negative Wert bedeutet
keine Wiedergabe. Nichtnegative Werte benötigen die
bereits geprüften normalen und alternativen Sound-Zuordnungen.
Beim Schließen wird im Original nur für den ersten Teil
einer verbundenen Tür am Anfang der Aktion ein Sound
abgerufen. Wir diagnostizieren einzelne mögliche Aktionen,
nicht eine erzwungene Wiedergabesequenz.

Bei WCF_EXPLODES (Bit 0) benötigt der Zerstörungspfad
zusätzlich die festen Sound-IDs 31 und 11 und den kleinen
Explosionsclip 2, einschließlich seiner vorhandenen
Lebensdauer-/Darstellungsprüfung. Die Textur wird nach
t > 0,75 s durch den letzten Frame ersetzt. Diese Zeit
gehört zur festen Wandexplosion, nicht zur Türdauer.
Die Explosionsdynamik wurde nicht nochmals implementiert.

**Assembler:** 44 statisch geprüfte neue Anker: u. a.
0x56024–0x56085 bestätigt die signed Clip- und Frame-
Selektoren, den Wclip-Stride von 66 Byte und die
Textur-zu-Bitmap-Zuordnung. 0x28219–0x28259 bestätigt den
Bit-2-Test und die beiden seitenspezifischen 16-Bit-Stores
für Primär- bzw. Sekundärtextur. Weitere Anker belegen die
signed Türsounds, den Explosionszweig und die lange
Explosions-Sound-ID. Die vollständige Liste öffentlicher
Quellcode-Blob-IDs und Tests steht in der Detailreferenz.

**Prüfbefund:** 837 synthetische und 14 private PIG-Kandidaten
(16 bzw. 13 vom bestehenden Reader abgelehnt), 24.660
physische Wclip-Zeilenvergleiche, 6.310 Paging- und 18.746
Aktionsvergleiche ohne Oracle-Abweichung.
15 exakte private Spielstand-Layoutkandidaten wurden mit
der kompatiblen PIG-Tabelle querverglichen:
1.008 Wanddatensätze (870 nichtnegative Clip-Selektoren),
502 Türwand- und 44 zerstörbare Wanddatensätze. Alle 1.008
Paging-Prüfungen und 1.048 möglichen Aktionen bestanden;
alle 44 zerstörbaren Wanddatensätze sind dem Explosionspfad
zugeordnet. Die Zahlen beschreiben Datensätze bzw.
Kandidatenaktionen, nicht verschiedene physische Türen,
passende Installationen oder tatsächlich gespielte Szenen.
607 Ressourcen-, 1.452 PIG-, 15 Wandanimations- und
332 Strukturprüfungen, 31 integrierte Gruppen und 87.450
vorherige synthetische Projektil-Aktionsvergleiche bestanden.
Das Archiv blieb unverändert. SVG gerendert und visuell
geprüft; CI separat.

Der optionale 152-Byte-Wclip-Metadatenblock nutzt den
vorhandenen PIG-Durchlauf; bisherige ABI, Strukturdiagnose
und Schreibfreigabe bleiben unverändert. Die
Vorladeprüfung betrifft die gespeicherten Selektoren als
Diagnose; beim Original-Resume werden die Leveldaten
bereits vor den gespeicherten Wanddatensätzen geladen.

### Gespeicherte Sprites und neu erzeugte Roboter – direkte Ressourcenwege

Die bereits nachgewiesene Render-Union unterscheidet jetzt die
Verbraucher der Bitmap-Form: POWERUP.C ruft immer den Blob-Renderer,
HOSTAGE.C hingegen immer den beleuchteten texturierten Rod auf.
Beide beziehen die Frame-ID aus dem gespeicherten Vclip, nicht
aus der Powerup-Standardzeile. Das Flag VF_ROD ist für diese beiden
festen Renderer ohne Bedeutung.

![Direkte Sprite- und Roboterressourcen](figures/d1-actor-resource-routes.svg)

Sei \(v\) der gespeicherte Vclip-Selektor, \(n_v\) seine Framezahl
und \(f\) ein möglicher Frame der Animation. Für beide Bitmappfade
wird derselbe bereits geprüfte Tabellenzugriff verwendet:

\[
0\le f<n_v,\qquad b_f=Vclip[v].frames[f],\qquad
b'_f=T(b_f),\quad T(0)=0.
\]

\[
\begin{aligned}
\mathrm{Blob}(v)&=\bigwedge_{f=0}^{n_v-1}
 \bigwedge_{b\in\{b_f,b'_f\}} (w_b>0\land h_b>0),\\
\mathrm{Rod}(v)&=\bigwedge_{f=0}^{n_v-1}
 \bigwedge_{b\in\{b_f,b'_f\}} (w_b=h_b=64).
\end{aligned}
\]

Dabei muss \(n_v>0\) sein; Paging alleine erlaubt auch einen
undefinierten Clip mit leerer Schleife. Beim Powerup wird
ein negativer gespeicherter Selektor im Paging übersprungen,
bei einer Geisel nicht. Der Aufnahmesound ist darüber hinaus
ein unabhängiger Zugriff auf die Powerup-Zeile über die
Objekt-ID (signed 32-Bit-Sound bei +4). Die Schlüssel besitzen
einen direkten Soundpfad, zusätzlich zum gemeinsamen
Erfolgszweig; ein negativer Sound bleibt im DOS-Translator
dennoch stumm. Keine Simulation des Inventars.

**Roboter:** Der 486-Byte-Standarddatensatz liefert bei +0 das
Modell, +112/+116 die beiden Explosionsclips, +114/+118 die
Hit-/Death-Sounds sowie bei +120 die signed 16-Bit-Waffen-ID.
Die zuvor untersuchte historische Radiuswahl aus FIREBALL.C
bleibt unabhängig vom sichtbaren Kindermodell:

\[
r_{\rm egg}=Polygon\_models[Robot\_info[ObjId[2]].model].rad,
\qquad M_{\rm draw}=Robot\_info[id_{\rm child}].model.
\]

Die möglichen direkten Folgeaktionen verwenden die bestehenden
Gelenk-, Modell-, Clipzeit-, Sound- und Projektilbeweise. Bei
jedem der beiden Explosionsclips gilt für den rohen signed
Selektor \(s\):

\[
C(s)=\begin{cases}2&s<0\\s&s\ge0\end{cases},
\qquad
\mathrm{Paging}(s)=
\begin{cases}\mathrm{true}&s<0\\P(s)&s\ge0.\end{cases}
\]

Die negative Wahl bedeutet also nicht, dass die Explosion
unsichtbar ist. Der Hit-Sound entstammt einem möglichen
Waffenkontakt, der Death-Sound dem sekundären Explosionspfad.
Die direkte AI-Waffenindizierung wird vor dem Fallback des
Projektilkonstruktors als deklarierte Ressourcenzeile geprüft.
Materializer und Boss-Gate können denselben direkten
Roboter-ID-Prüfer nutzen; die Auswahl ihrer Kandidaten und
der Morph-Pfad sind getrennt von diesem Beweis.

**Assemblerabgleich:** 47 Instruktionsanker in einem passenden
DOS-Codeobjekt bestätigen unter anderem die beiden
Sprite-Aufrufe (0x1f550, 0x1f96f), den unterschiedlichen
Paging-Guard (0x55e03), den 16-Byte-Powerup-Soundzugriff
(0x20086, 0x2050e), die Robotertabelle mit Stride 486
(0x55cd0–0x55d46) und die anschließende AI-Waffenindizierung
mit Stride 115 (0x1b9cc–0x1b9de).
Quellcode-Provenienz, genaue Grenzen und reproduzierbare
Tests: [D1_ACTOR_RESOURCES.md](../file-formats/D1_ACTOR_RESOURCES.md).

**Prüfbefund:** 138 synthetische PIG-Kandidaten (1 vom
bisherigen Reader abgelehnt), 16.851 Actor-Feld-/Zeilen-,
4.247 direkte Roboter-, 9.723 Sprite-/Pickup- und
6.482 Drop-Vergleiche ohne Oracle-Abweichung. Von 14
privaten PIG-Kandidaten war derselbe eine kompatibel;
alle 24 deklarierten Roboter bestanden. 15 exakte
Spielstand-Layoutkandidaten wurden mit diesem Profil
querverglichen: 1.769 Objektdatensätze, darunter 596
Sprite-, 554 Powerup- und 631 Roboter-Beobachtungen
(überlappende Kategorien). Alle 5.307 Sprite-/Pickup- und
3.538 Drop-Routenvergleiche sowie die 631 direkten
Roboter-ID-Prüfungen bestanden. Keine Aussage über
tatsächlich gespielte Aktionen oder identische Installationen.
629 Ressourcen-, 1.470 PIG-, 332 Struktur- und 15
Wandanimationsprüfungen sowie 31 integrierte Gruppen und
die vorherigen Wand-, Projektil- und Drop-Oracles bestanden.
Nur anonymisierte Ergebnisse; das Referenzarchiv blieb
unverändert. CI ist separat.

Die neue optionale 309-Byte-Zusammenfassung entsteht im
bestehenden PIG-Durchlauf. Der bisherige Strukturreader und
die Schreibfreigabe bleiben bis zur nächsten Arbeit unverändert.

### PR #185 – Gemeinsamer Ressourcenprüfer für den Snapshot

[PR #185](https://github.com/ixylon88/DescentMaster-Revival/pull/185) ·
[Detailreferenz und reproduzierbare Prüfungen](../file-formats/D1_INTEGRATED_RESOURCES.md)

Die bisher getrennt erprobten Spieler-, Projektil-, Wand- und
Actor-Routen nutzen jetzt einen gemeinsamen optionalen Durchlauf.
13 Teilzusammenfassungen sowie das Morph-Sound-Prädikat entstehen
in demselben PIG-Metadatenlauf. Die erforderlichen gezielten
Dateizugriffe bleiben erhalten; das ist keine Aussage über
physische Leseoperationen. Der Strukturwalker liest die belegten
Snapshot-Felder und verwendet die bereits bewiesenen Teilprüfer.
Ein einmalig bestimmter Drop-Kandidat wird für die unterschiedlichen
Ressourcenprüfungen wiederverwendet.

![Gemeinsamer Ressourcenprüfer](figures/d1-integrated-resource-flow.svg)

**Materializer und Boss-Gate:** Eine 32-Bit-Maske \(m\) der
gespeicherten Factory definiert die Robotermenge

\[
F(m)=\{r\in\{0,\ldots,31\}\mid ((m\gg r)\mathbin{\&}1)=1\}.
\]

PAGING.C berücksichtigt beim Superboss die Menge

\[
G=\{0,1,8,9,10,11,12,15,16,18,19,20,22\}.
\]

Die 21 gewichteten Einträge der Erzeugungsliste in AI.C ergeben
dieselben 13 IDs. Für die Ressourcenunion sind ihre
Wahrscheinlichkeiten unerheblich:

\[
R=\begin{cases}
F(m)\cup G & \exists r\in F(m):\mathrm{boss}(r)=2,\\
F(m)&\text{sonst}.
\end{cases}
\]

Auch ein gespeicherter oder durch einen Drop ausgewählter
Superboss kann dieselbe Gate-Menge auslösen. Alle Kandidaten
müssen in den deklarierten Roboterslots liegen. Enthielte
\(G\) selbst einen Roboter mit Bossflag 2, würde der originale
rekursive Paging-Pfad erneut \(G\) aufrufen. Der Prüfer hält
diesen bedingten Zyklus an; kein nachgewiesener Originalspielabsturz.
Der gemeinsame Morph-Clip 10 (VCLIP.H) benötigt gültige Zeit-,
Bitmap-, Paging- und Soundressourcen, sogar bei einer leeren
Factory-Maske im Paging-Pfad.

Für einen stabilen Ressourcenstand genügt die Prüfung der
noch nicht erfolgreich geprüften IDs

\[
R_{\rm neu}=R\setminus C,\qquad
C_{k+1}=C_k\cup\{r_k\}\quad\text{nur nach erfolgreicher Prüfung}.
\]

Das ist ein begrenzter Mengenalgorithmus ohne Spielsimulation
und ohne rekursive Kandidatenerzeugung. Neu einbezogen werden
auch alle zwölf möglichen Spieleraktionen und mögliche
Öffnungs-/Schließ-/Sprengaktionen der Wände, unabhängig davon,
ob diese im aktuellen Augenblick oder überhaupt im Spiel
ausgelöst werden. Damit bleibt die Diagnose bewusst konservativ.

**Prüfbefund, lokal C89/UBSan:** 642 Ressourcen-, 1.480 PIG-,
332 Struktur- und 15 Wandanimationsprüfungen; 31 vorhandene
integrierte Prüfgruppen bestanden. 696 synthetische
Metadatenvergleiche bei 29 PIG-Versuchen (4 erwartete
Reader-Ablehnungen), 25 Snapshot-Vergleiche (16 erwartete
Beanstandungen) und 3 Geometrie-/Kandidatenvergleiche.
Die bisherigen Actor-, Wand-, Projektil- und Drop-Oracles
zeigten keine Abweichung. Quellenbasis für Factory/Gate:
öffentliches C; keine zusätzlichen DOS-Assembleranker behauptet.

Anonymisierter Vergleich: 336 Metadatenvergleiche bei 14
PIG-Kandidaten, davon 13 vom bestehenden Profilreader abgelehnt.
Von 15 exakten Layoutkandidaten bestehen bei bloßer Segmentzahl
13 beide Prüfer; zwei stoppen bereits bisher bei fuel centers.
Mit unabhängig über Missionsdefinitionen aufgelöster
RDL-Geometrie bestehen alle 15 beide Durchläufe. Alle 15
Positionsberichte sind identisch. Auch die Kandidatenpolicy
stimmt exakt überein: 15-mal räumlich akzeptiert und weiterhin
unvollständig (`candidate=1 pending=3 structure=0 spatial=1`).
Das ist keine bewiesene Identität der Originalinstallation.
CI separat; kein Spieltest, keine privaten Eingabedaten veröffentlicht.

Die neuen APIs sind explizit optional. Der bisherige
Editor-Schreibpfad und die Prüfung der Staging-Dateien bleiben
unverändert. Identitäts- und restliche Semantikprüfung sind
noch nicht abgeschlossen.

**CI-Nachtrag zu PR #185:** Der erste Legacy-Win32-Lauf
brach beim Linken des isolierten Validierungs-Orchestrierungstests
mit E2028 (fehlendes `dms_locate_d1_integrated_positions`) ab.
Die Produktivimplementierung war vorhanden, aber der isolierte
Test ersetzte nur den älteren Geometrie-Einstiegspunkt.
Denselben Fehler reproduzierte der lokale C89-Link. Beide
Test-Einstiegspunkte verwenden nun eine gemeinsame Stub-Logik;
der integrierte wird separat gezählt. Tests sichern die
unveränderte Legacy-Routenwahl und die neue integrierte
Kandidatenbewertung einschließlich Struktur-, Raum- und
Timing-Holds sowie fehlender Argumente. Lokal 50
Orchestrierungsprüfungen ohne Fehler (C89/UBSan), die zuvor
berichteten 2.469 Kernprüfungen erneut bestanden. Der
Produktivcode und die Schreibfreigabe bleiben unverändert.
[Erster CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49769426089)
und neuer CI-Lauf sind getrennt zu bewerten; kein Originalspieltest.

Hinweis zur Darstellung: In PR #186 wurden die beschädigten
LaTeX-Escapes im Abschnitt #185 wiederhergestellt; die mathematische
Aussage und Befunde bleiben unverändert.

### PR #186 – Verzeichnisbindung und Grenzen der Ressourcenidentität

[PR #186](https://github.com/ixylon88/DescentMaster-Revival/pull/186) ·
[Detailreferenz, Quellen und Reproduktion](../file-formats/D1_INSTALLATION_ASSOCIATION.md)

STATE.C speichert ab Offset 5028 den Between-Level-Flag,
bei 5032 den 9-Byte-Missionsbezeichner, bei 5041 und 5045
die beiden Levelnummern. Der Restore-Pfad ruft
load_mission_by_name auf und startet das entsprechende Level,
bevor die Snapshot-Daten darübergelegt werden. Eine
HOG-, RDL- oder PIG-Prüfsumme wird nicht mitgespeichert.

Auch `state_game_id` ist keine Ressourcenidentität:
MULTI.C erzeugt die Multiplayer-ID aus einem Timerwert
\(t\), der Spieleranzahl \(n\) und den ersten vier
Callsign-Bytes \(c_i\) als unsigned 32-Bit-Werte:

\[
g=t\oplus(n\ll4)\oplus\bigoplus_{i=0}^{n-1}c_i,
\qquad \mathrm{id}=\begin{cases}1&g=0\\g&g\ne0.\end{cases}
\]

Das ist ein Sitzungsbezeichner ohne Bezug zum Byteinhalt
der Level- oder PIG-Datei. Die veröffentlichten C-Quellen
sind in der Detailreferenz mit Blob-ID und Zeilen verknüpft;
keine zusätzlichen DOS-Assembleranker behauptet.

**Neue Kandidatenroute:** Aus Snapshot \(S\) und einem
explizit ausgewählten Spielverzeichnis \(D\) bestimmen wir
Missionsname und Level. Der bestehende Resolver sucht die
lose RDL-Datei, dann den Eintrag im Missions-HOG und zuletzt
in DESCENT.HOG. Nur Abwesenheit einer Datei/eines Eintrags
erlaubt den nächsten Schritt. Defekte und mehrdeutige
prioritäre Assets führen zum Halt. Der integrierte Prüfer
benutzt das konventionelle lose DESCENT.PIG desselben
Verzeichnisses; kein automatischer Wechsel zu externen
Missionssammlungen oder einer anderen PIG. Ausgewählte
Dateipfade müssen während aller Lesephasen stabil bleiben.
Spezielle PIG-Overrides und zwischen Leveln gespeicherte
Zustände sind hier nicht unterstützt.

![Verzeichnisbindung und Gegenbeispiel zur historischen Identität](figures/d1-installation-association.svg)

Die Unterscheidung ist wesentlich: Eine akzeptierte räumliche
und ressourcenbezogene Zuordnung beweist nicht, dass die
ursprüngliche Installation dieselben Bytes besaß. Im
synthetischen Würfel bewegen wir alle RDL-Vertices um einen
festen Betrag:

\[
v'_i=v_i+(\delta,0,0),\qquad \delta=\tfrac18\cdot 65536.
\]

Die Objekt- und AI-Positionen bleiben unverändert und
weiterhin innerhalb des Würfels. Für die vorhandene
Akzeptanzrelation \(A(S,R)\) ergibt sich das Gegenbeispiel

\[
R_1\ne R_2,\qquad A(S,R_1)=A(S,R_2)=1.
\]

Bei einer Verschiebung um \(10\cdot65536\) dagegen wird
die räumliche Zuordnung angehalten. Es wäre daher falsch,
aus dem ersten erfolgreichen Durchlauf die historische
Dateiidentität abzuleiten.

**Prüfbefund lokal:** 152 Missions-/Auflösungsprüfungen,
332 Struktur- und 50 Orchestrierungsprüfungen (C89/UBSan).
31 vorherige integrierte Gruppen sowie der synthetische
Ressourcen-Differenzialtest aus #185 (696 Metadaten-, 25
Snapshot- und 3 Geometrie-/Policyvergleiche) bestanden.
20 neue Installationsszenarien: 7 unvollständig akzeptiert,
13 erwartete Holds. Alle 7 expliziten Gegenvergleiche
stimmen überein, Eingabebytes blieben unverändert.

**Anonymisierte Referenz:** 13 Verzeichnisse mit
konventioneller PIG, 15 exakte in-level Layoutkandidaten,
195 Kombinationen. Jeweils nur Ressourcen aus demselben
Verzeichnis verwendet. 56 Kombinationen akzeptiert,
139 gehalten (59 Mission, 61 Level, 19 Ressourcen).
13 eindeutige Spielstände sind in jeweils mehr als einem
Verzeichnis akzeptiert; dabei können identische Ressourcen
mehrfach vorhanden sein. Bei den übrigen zwei liegt die
MSN-Definition zwar im Archiv, aber in keinem PIG-Verzeichnis.
Das ist kein Widerspruch zu den 15/15 aus #185: Dort waren
explizit zusätzliche Missionsdefinitionen in getrennten
Verzeichnissen als Forschungs-Quervergleich zugelassen.
Die neue Route zieht sie nicht stillschweigend hinzu.
Referenzdaten, private Namen und Prüfsummen bleiben privat.

Die Installationsbindung verbessert die Diagnose, entfernt
aber weder den Identitäts- noch den Semantikvorbehalt
(`pending=3`). Aufbau und CLI in beiden Windows-Bauskripten
berücksichtigt; CI separat. Originalspieltests und
Editor-Schreibfreigabe unverändert offen.

## Installationsgebundener Staging-Review (Issue #54)

Die integrierte Kandidatenprüfung wird mit der unabhängigen
Byteprüfung verknüpft. Der bisherige explizite Pfad und der
neue Installationspfad verwenden dieselbe Abfolge im C89-Kern
(dms_d1_review_common). Der Kandidaten-Callback bestimmt, wie
die Ressourcen ausgewählt werden. Der Editor bleibt unverändert.

![Vier Prüfphasen für eine bearbeitete Spielstandkopie](figures/d1-installation-review.svg)

Seien \(S\) die Quelle, \(T\) die tatsächlich vorliegende
Kopie, \(P\) der vorgeschlagene Patchplan und \(E(S,I)\) die
unabhängig aus dem Roh-Änderungswunsch \(I\) abgeleitete
Menge geänderter Bytes. Die Ist-Differenz ist

\[
\Delta(S,T)=\{(i,S_i,T_i)\mid S_i\ne T_i\}, \quad |S|=|T|.
\]

Notwendig sind ein integrierter Quellkandidat, die exakte
Übereinstimmung des Plans (einschließlich Reihenfolge und
alter Werte), die exakte Ist-Differenz, ein erneut
ausgewählter gleicher Ressourcenkontext und die integrierte
Prüfung der tatsächlichen Kopie:

\[
A(S,R_S)\land(P=E(S,I))\land
(\Delta(S,T)=E(S,I))\land(K_S=K_T)\land A(T,R_T).
\]

\(K\) enthält Missions-/Levelziel, alternativen HOG,
Quelldisposition und Eintrag, Segment-/Vertexanzahl sowie
die gewählten PIG- und Levelpfade. Die Gleichheit
\(K_S=K_T\) ist nur Gleichheit der Auflösungsmerkmale:
Sie beweist weder \(R_S=R_T\) auf Byte-Ebene noch eine
historische Zuordnung zur ursprünglichen Installation.
Stabile Dateiinhalte und physisch getrennte Kopien müssen
weiterhin vom Aufrufer gewährleistet werden. Nur identische
Pfadzeichenketten werden ausdrücklich abgewiesen.

**Gegenbeispiel:** Der Rohwert des Laserlevels liegt beim
D1-Registered-Layout an Offset \(0x13E7\). Ist der gewünschte
Wert 255, bestehen der unabhängige Plan- und Ist-Vergleich
trotzdem, sofern genau diese Änderung beabsichtigt war.
Erst der integrierte Ressourcenprüfer hält den Kandidaten
bei "player weapon physical row". Bytekorrektheit ist
also keine hinreichende semantische Bedingung.

**Prüfbefund lokal:** 109 Orchestrierungs-, 332 Struktur-
und 152 Missionsprüfungen (C89/UBSan). 20 vorherige
Installationsszenarien, 31 integrierte Gruppen und
696 Metadaten-, 25 Snapshot- und 3 Geometrie-/Policy-
Differenzialvergleiche bestanden erneut. Neuer synthetischer
Treiber: 8 Pläne und 8 tatsächlich geprüfte Kopien
(1 No-op, 7 Änderungen), 4 ungültige Pläne, 6 ungültige
Ausgaben, 1 bytekorrekte, aber ressourcenwidrige Kopie,
1 identischer Pfad und 1 fehlender Quellkontext. Fünf
künstliche Kontextabweichungen und fehlschlagende erneute
Auflösung sind zusätzlich im Orchestrierungstest abgedeckt.

**Anonymisierte Referenz:** 195 Kombinationen aus 13
Verzeichnissen und 15 unterschiedlichen Spielständen.
Die gleichen 139 Quell-Holds und 56 akzeptierten
Quellkombinationen wie zuvor; letztere betreffen 13
unterschiedliche Spielstände. Alle 448 Plan-Reviews und
448 Ist-Kopien (56 No-op, 392 bearbeitet) blieben
INCOMPLETE. Erwartete Holds: 224 ungültige Pläne,
336 ungültige Ausgaben, 56 bytekorrekte aber
ressourcenwidrige Kopien, 56 identische Pfade und
56 fehlende Quellkontexte. Eingabe-/Ressourcenbytes
und privates Archiv blieben unverändert. Keine
Privatnamen oder Prüfsummen veröffentlicht.

Auch bei Erfolg bleibt der bisherige Vorbehalt
(pending=3). Der Test beweist weder historische
Dateiidentität noch das Laden oder die Simulation
im Originalspiel. Einzelheiten und Reproduktion:
[D1_INSTALLATION_REVIEW.md](../file-formats/D1_INSTALLATION_REVIEW.md).
Windows-CI separat.

## Dateibindung über einen gemeinsamen Lesekontext (PR #188, Issue #54)

Ein gleicher Pfad ist noch keine gleiche Datei. Vorher hat der
installationsgebundene Review zwar bei erneuter Auflösung
gleiche Pfadzeichenketten und Metadaten verlangt, die Parser
aber jeweils separat per Pfad öffnen lassen. Ein Name kann
zwischen zwei Öffnungen auf ein anderes Objekt zeigen oder
zwei unterschiedliche Namen können dasselbe Objekt bezeichnen
(z. B. Hardlinks).

![Pfadsubstitution, gehaltenes Dateiobjekt und native Stabilitätsprüfung](figures/d1-read-scope.svg)

Für einen Pfad \(p\) und einen Zeitpunkt \(t\) bezeichnen
wir die native Identität des aufgelösten Dateiobjekts mit
\(J_t(p)\). Identische Pfadzeichenketten garantieren nicht
\(J_{t_0}(p)=J_{t_1}(p)\). Umgekehrt gilt für einen Hardlink
mit zwei verschiedenen Namen auch

\[
p\ne q,\qquad J_{t_0}(p)=J_{t_0}(q).
\]

Der neue optionale DmsReadAccess bindet alle Lesephasen
an einen gemeinsamen, nicht globalen Kontext. Der native
Adapter öffnet Quelle und Kopie vorab, hält die tatsächlich
benutzten MSN-, RDL-, HOG- und PIG-Streams und verwendet
denselben FILE-Zeiger nach Rückgabe und Rewind wieder.
Auch Versuche mit fehlender höherprioritärer Ressource
werden im Kontext gespeichert. Nur ENOENT erlaubt den
bisherigen Fallback; andere Öffnungsfehler halten an.
Acht Einträge genügen für die maximal sieben erwarteten
Pfade plus Reserve; keine stille Verdrängung.

Seien \(H_p\) das bei der ersten erfolgreichen Öffnung
gehaltene Dateiobjekt und \(M_t\) seine beobachteten
Metadaten. Der Abschluss verlangt für jeden geöffneten
Pfad

\[
J(H_p)=J_{t_1}(p),\qquad
M_{t_0}(H_p)=M_{t_1}(H_p)=M_{t_1}(p).
\]

Für jeden ursprünglich fehlenden Pfad wird erneut
Abwesenheit verlangt. Unterschiedlich benannte Objekte
mit gleicher nativer Identität werden konservativ
abgewiesen; insbesondere muss die Kopie physisch von
der Quelle getrennt sein. Die erfolgreiche Beobachtung
heißt STABLE_OBSERVED und ist unabhängig von INCOMPLETE
und pending=3 des semantischen Reviews.

**Native Adapter:** Linux (POSIX.1-2008) vergleicht Device,
Inode, Größe, mtime/ctime mit Nanosekunden und Linkzahl;
gehaltene Deskriptoren bleiben auch bei einer Pfadsubstitution
auf dem alten Objekt. Andere Prozesse können dennoch
in-place schreiben. Unter Win32 öffnet CreateFileA mit
GENERIC_READ und FILE_SHARE_READ, also ohne Freigabe für
gewöhnliche Schreib-/Löschzugriffe; Volumeseriennummer,
File Index, Größe, Zeitfelder und Linkzahl werden geprüft.
Der abschließende Win32-Namensvergleich verwendet zusätzliche
Handle-Öffnungen nur für Metadaten. Die portable ANSI-C89-
Formatlogik besitzt keine Abhängigkeit von OS-APIs; der
historische Watcom-Build erhält weiterhin den bisherigen
Pfadzugriff und keinen impliziten Stabilitätsnachweis.

Es handelt sich **nicht** um einen kryptographischen
Nachweis identischer Bytes, eine atomare Momentaufnahme
aller Dateien oder eine Sperre bis zur späteren Aktivierung.
Aliasprüfung und erneute Metadatenbeobachtung ersetzen
keine historische Ressourcenidentität. Die Editor-
Schreibfreigabe bleibt unverändert.

**Lokaler Prüfbefund:** GCC 14.2.0/C89/UBSan: 47 native
Scope-, 332 Struktur-, 109 Orchestrierungs- und 152 Missionsprüfungen
bestanden. Unter Linux wurden Dot-/Hardlink-/Symlink-Aliase,
gleichzeitiges Ausleihen desselben Streams, das Erscheinen
eines zuvor fehlenden Pfads, Namenssubstitution sowie
In-place-Größenänderung und gleichlange Überschreibung
gezielt geprüft. Beim Namensaustausch liest der gehaltene
Stream weiterhin das ursprüngliche Objekt; die abschließende
Identitätsprüfung hält an. Die Win32-spezifischen Sperrtests
sind separat in CI enthalten. Frühere 20 Installations-
szenarien, 31 integrierte Gruppen, 696 PIG-Metadaten-,
25 Snapshot- und 3 Geometrie-/Policy-Vergleiche bestanden.

Synthetischer Differenzialtest: 33 gleiche Prüfberichte/
Entscheidungen, 32 STABLE_OBSERVED, 121 Datenstream-
Öffnungen, 32 festgehaltene fehlende Pfade und 249
Wiederverwendungen. Zwei physische Quell-/Kopienaliase
werden zusätzlich vor dem Kandidatencheck gehalten. Drei
Missionsrouten prüfen die Anzahl der tatsächlich gebundenen
Abhängigkeiten (Basis-HOG, alternativer HOG, lose RDL).

**Anonymisierte Referenz:** Die 195 Kombinationen und
56 passenden Quellen aus PR #187 erneut verarbeitet.
Alle 448 Pläne und 448 Ist-Kopien blieben INCOMPLETE
(56 No-op, 392 bearbeitet); dieselben erwarteten Holds
(224 Plan, 336 Ausgabe, 56 Semantik, 56 identischer Pfad,
56 fehlender Kontext). Insgesamt 1.680 übereinstimmende
Entscheidungen/Berichte, davon 1.624 STABLE_OBSERVED.
6.048 Datenstreams wurden geöffnet, 1.674 fehlende Pfade
festgehalten und 11.758 Streams erfolgreich wiederverwendet.
Für die Datenstream-Zugriffe ergibt sich

\[
\frac{11758}{6048+11758}\approx 66{,}0\%.
\]

Das ist der Anteil der Wiederverwendungen unter erfolgreichen
Datenstream-Entleihungen, keine Laufzeitmessung und keine
Anzahl insgesamt vermiedener OS-Handles. Quelle, Kopien und
Ressourcen blieben während der Prüfungen unverändert;
private Archivdaten und Prüfsummen bleiben privat.

Quellen: [C89-Zugriffsvertrag](../../modern/core/dms_read_access.h),
[nativer Lesekontext](../../modern/platform/dms_read_scope.c),
[Scope-Tests](../../modern/tests/test_read_scope.c),
[Differenzialtreiber](../../modern/tools/verify_d1_guarded_review.py),
[technische Details und Reproduktion](../file-formats/D1_READ_SCOPE.md).
[PR #188](https://github.com/ixylon88/DescentMaster-Revival/pull/188).
CI separat; keine Originalspieltests und keine Editor-Aktivierung.

## Exkurs: Handle und Stream – DescentMaster und FileScope (PR #189)

Warum benutzt der neue DescentMaster-Lesekontext Streams,
während wir bei FileScope von der Ein-Handle-Strategie sprechen?
Beides sind keine Gegensätze: Sie bezeichnen unterschiedliche
Ebenen desselben Dateizugriffs. Ein nativer Handle ist eine
Betriebssystemreferenz auf ein geöffnetes Dateiobjekt (kein
Dateiname). Ein Stream stellt darauf eine Lese-/Schreib- und
Positionierungsschnittstelle bereit und kann puffern.

![Gegenüberstellung des ANSI-C89-Streams und des .NET-FileStream mit ihren nativen Windows-Handles](figures/streams-and-handles.svg)

Im neuen Win32-Diagnoseadapter öffnet DescentMaster den
Handle zunächst mit CreateFileA (GENERIC_READ und FILE_SHARE_READ).
Danach übergibt _open_osfhandle dessen Besitz an einen
C-Laufzeit-Dateideskriptor; _fdopen erzeugt daraus einen
binären FILE-Stream. Das ist eine Übernahme desselben
geöffneten Handles, keine weitere Dateiöffnung. Die Parser
benutzen fread, fseek und ftell des portablen ANSI-C89-Kerns,
ohne Windows-spezifische Aufrufe kennen zu müssen. Für
die native Identitätsprüfung lässt sich der zugrunde liegende
Handle über _fileno und _get_osfhandle wieder ermitteln.
fclose schließt am Ende die besitzende Kapsel. Unter Linux
entsteht der Stream entsprechend mit open und fdopen;
Dateideskriptor, FILE-Stream und Inode sind auch dort
unterschiedliche Ebenen. Der portable historische Pfad
bleibt wie zuvor auf fopen/fclose und ohne nativen Guard.

**Präzisierung anhand des tatsächlichen FileScope-Quellcodes:**
Auch dort ist nicht der nackte Windows-HANDLE die allgemeine
Leseschnittstelle. FileAnalysisService besitzt einen FileStream
pro Dateianalyse, geöffnet mit FileAccess.Read und FileShare.Read.
Hash-, Eigenschafts-, PE- und Signaturstrategien bekommen
denselben Stream bzw. seinen geliehenen SafeFileHandle.
Native Dateiinformationen sowie WinVerifyTrust können auf
dem gehaltenen Handle arbeiten. FileScope verwendet einen
128-KiB-Stream-Puffer und einen gemeinsamen Inhaltsdurchlauf
für die gewählten Prüfsummen. Die Analysephasen laufen
nacheinander, damit der verwaltete und der native Dateizeiger
nicht konkurrieren; vor PE-, Signatur- und Katalogprüfung
wird der Stream auf Position null zurückgesetzt. Native
Inspektoren können zusätzliche Daten lesen. Ein Handle bedeutet
also weder einen einzigen Read-Aufruf noch einen einzigen
Inhaltsdurchlauf für sämtliche Analysefunktionen.

| Aufgabe | Stream-Schnittstelle | Nativer Handle |
|---|---|---|
| Bytes lesen, Hash berechnen | Ja | Ja (mit nativer Lese-API) |
| Positionieren, Header parsen | Ja | Ja (mit nativer Seek-API) |
| Portable C89-Formatlogik | FILE* direkt geeignet | Betriebssystemabhängig |
| Native Dateiidentität (Volume/File Index) | Nicht durch ANSI-C89 definiert | GetFileInformationByHandle |
| Freigabemodus gegen gewöhnliche Schreib-/Löschzugriffe | Nicht durch ANSI-C89 definiert; FileStreamOptions bietet FileShare | CreateFileA/WinAPI |
| Windows-spezifische Signaturprüfung | FileStream kann den Handle liefern | Native Trust-API kann ihn ausleihen |

Beide Architekturentscheidungen folgen damit demselben
Prinzip: **Datei einmal für die tatsächlichen Datenleser
öffnen, die Bindung halten und geeignete Zugriffsebenen
ausleihen.** Bei DescentMaster ist der Lesekontext pro
Review zugleich eine Sammlung mehrerer abhängiger Dateien
(Quelle, Kopie, MSN, RDL, HOG, PIG). Der abschließende
native Namensvergleich unter Windows verwendet zusätzliche
reine Metadaten-Handle-Öffnungen; daraus darf keine pauschale
Ein-Handle-Garantie für alle Betriebssystemoperationen
abgeleitet werden. FileScope besitzt pro laufender
Dateianalyse den primären Datenstream; native Anbieter und
weitere Ressourcen sind von dieser Aussage nicht erfasst.

**Quellenstand:** [DescentMaster-Lesekontext](../../modern/platform/dms_read_scope.c)
(Blob e84952c69b12de8d4befefa10768db72458ba026),
[D1_READ_SCOPE.md](../file-formats/D1_READ_SCOPE.md);
öffentliches FileScope-Repository, Commit
[91620e7c](https://github.com/ixylon88/FileScope/commit/91620e7cad9599ae14521a09d48a51e7317bcd45):
[FileAnalysisService.cs](https://github.com/ixylon88/FileScope/blob/91620e7cad9599ae14521a09d48a51e7317bcd45/src/FileScope.Core/Services/FileAnalysisService.cs),
[StreamChecksumService.cs](https://github.com/ixylon88/FileScope/blob/91620e7cad9599ae14521a09d48a51e7317bcd45/src/FileScope.Core/Checksums/StreamChecksumService.cs),
[AnalysisContracts.cs](https://github.com/ixylon88/FileScope/blob/91620e7cad9599ae14521a09d48a51e7317bcd45/src/FileScope.Core/Abstractions/AnalysisContracts.cs),
[WindowsAuthenticodeInspector.cs](https://github.com/ixylon88/FileScope/blob/91620e7cad9599ae14521a09d48a51e7317bcd45/src/FileScope.Core/Signatures/WindowsAuthenticodeInspector.cs).
Die Gegenüberstellung ist ein Quellcodebefund, keine neue
Laufzeitmessung. [PR #189](https://github.com/ixylon88/DescentMaster-Revival/pull/189)
ändert nur Bericht und SVG; keine Editor-Aktivierung,
kein neuer Originalspieltest und keine Änderungen an FileScope.

## Originalspiel-Ladetests: Runde 1 (PR #190, Issue #54)

Jetzt folgt die empirische Prüfung im ursprünglichen DOS-Spiel, zunächst
Registered v1.5 (EXE-Banner 5. Januar 1996). Wir verwenden eine separate
VM-Installation mit einem neuen Testpiloten. Der Banner und die geprüften
Ressourcen beschreiben die gewählte Testumgebung, belegen jedoch nicht
rückwirkend die historische Herkunft eines Spielstands.

![Kontrollkopie, vier unabhängige Varianten und Ladetests im isolierten Originalspiel](figures/d1-original-load-tests.svg)

Sei \(S_0\) die unveränderte Eingangskopie. Jede Variante entsteht separat
durch eine Menge gezielter Byteersetzungen \(\Delta_i\):

\[
S_i = S_0 \oplus \Delta_i, \qquad \Delta_0 = \varnothing.
\]

Das Symbol \(\oplus\) bezeichnet hier die Anwendung der Byteersetzungen,
kein bitweises XOR. Der native Diagnoseadapter prüft für jede Variante
zuerst den Plan, anschließend die tatsächlich erzeugten Bytes unter
gehaltenem Lesekontext. Die Prüfung bleibt INCOMPLETE (drei ausstehende
Punkte); die Editor-Schreibsperre bleibt bestehen.

| Slot | Unabhängige Variante | Beobachtung im Originalspiel |
|---:|---|---|
| 1 | Unveränderte Kontrollkopie | Laden, HUD, Bewegung |
| 2 | Leben | HUD-Leben = Rohwert − 1 |
| 3 | Energie und Schild | Gerundete 16.16-Werte |
| 4 | Waffenbesitz, Laser, Munition | Laserlevel, Vulkan und Raketen auswählen und prüfen |
| 5 | Cloak und Invulnerability | Beide Effekte aktiv; Ablauf in Spielzeit beobachten |

Der öffentliche Quellcode liefert dafür konkrete Erwartungswerte:
Bei üblichen nichtnegativen Rohwerten ist
\(H(E)=\lfloor(E+32768)/65536\rfloor\) die HUD-Rundung für Energie
und Schild; der Laserlevel ist der Rohwert plus eins. Vulkan-Munition
wird mit \(\lfloor m\cdot(\mathtt{0x198300}/2)/65536\rfloor\)
angezeigt. Die beiden Zeiteffekte werden durch ihre Flags und die auf
die gespeicherte GameTime gesetzten Startzeiten erneuert; der Quellcode
sieht jeweils eine maximale Dauer von 30 Spielsekunden vor.

Erst der Lauf im Originalspiel beobachtet den Übergang vom Snapshot
zum lebenden Engine-Zustand \(X_i=L(S_i)\). Ein anschließendes
Speichern in einen separaten Slot liefert \(S'_i=W(X_i,t)\).
Dabei ist Bytegleichheit mit \(S_i\) **keine** sinnvolle Forderung:
Spielzeit, Position, KI und weitere Zustände können sich ändern.
Erst wenn die Kontrollkopie lädt, werden die vier bearbeiteten Kopien
getestet. Gleiche Slotbeschreibung und Vorschaubild sind beabsichtigt;
sie liegen außerhalb der gezielten Spieleränderungen.

**Ausgeführt (16.12.2026):** 47 native Lesekontextprüfungen und 332
Strukturprüfungen bestanden. Der synthetische Pakettest bestand.
In den privaten Referenzdaten wurden anonymisiert zwei geeignete
Kandidaten zur Prüfung herangezogen, einer zurückgestellt; fünf
Kopien (eine Kontrolle, vier Änderungen) bestanden die Plan- und
Staging-Prüfungen im Zustand INCOMPLETE. ZIP-Inhalt, CRC und
enthaltene Bytes geprüft; Eingabearchiv unverändert. Die privaten
Kopien und Prüfsummen bleiben außerhalb des Repositorys.

**Offen:** sämtliche fünf Laufzeittests in der originalen v1.5-VM,
optionale Re-Save-/Reload-Belege und Auswertung. Kein Schluss auf
eine vollständige Simulation oder Schreibfreigabe.

**Quellen und Reproduktion:** [PR #190](https://github.com/ixylon88/DescentMaster-Revival/pull/190),
[Originalspiel-Testprotokoll mit öffentlichen Quellcode-Blob-IDs](../file-formats/D1_ORIGINAL_GAME_LOAD_TESTS.md),
[Paketvorbereitung](../../modern/tools/prepare_d1_load_tests.py).

## Eine gemeinsame Lesesitzung bis zur geprüften temporären Kopie (PR #192)

Bisher endete die native Lesesitzung nach jeder einzelnen Prüfung.
Zwei einzeln stabile Prüfungen beweisen nicht, dass zwischen ihnen
dieselben Dateien gebunden waren. Der neue Diagnosepfad verbindet
Planprüfung, (noch nicht aktivierte) Kopie und vollständige Prüfung
der tatsächlich erzeugten Ausgabe in **einem** Lesekontext.

![Ein Lesekontext von Eingabe über Plan und temporäre Kopie bis zur unabhängigen Ausgabeprüfung](figures/d1-guarded-stage-preparation.svg)

Aus dem gehaltenen Quellstream entsteht die temporäre Datei
blockweise mit höchstens 4096 Bytes Puffer. Für den unabhängig
geprüften Plan \(\Delta\) gelten beim Kopieren:

\[
B_i = \begin{cases}
b_i & i\notin\Delta,\\
n_i & (i,b_i,n_i)\in\Delta.
\end{cases}
\]

Jede erwartete Altbyte-Belegung und der vollständige Verbrauch
aller Änderungen werden kontrolliert. Die Ausgabe wird exklusiv
als neue .tmp-Datei erzeugt, gespült und auf dieselbe native Identität
nach der Wiederöffnung geprüft. Das ist ein beobachteter Identitäts-
und Inhaltsnachweis, kein atomarer Namenswechsel. Quelldatei und
Ressourcen bleiben während des Ablaufs über denselben nativen
Lesekontext gehalten; eine fehlgeschlagene Zwischenprüfung wirkt
dauerhaft sperrend. Danach folgen die unabhängige Prüfung aller
Bytes und nochmals die integrierte semantische Ressourcenprüfung.

Ein besonders wichtiges Gegenbeispiel aus der Testreihe: Der
Rohwert 255 für den Laserlevel kann exakt geschrieben werden,
scheitert aber anschließend an der physischen Waffenreferenz.
Die temporäre Datei bleibt zur Diagnose unter Quarantäne; sie
wird nicht aktiviert. Auch eine ansonsten erfolgreiche Vorbereitung
bleibt INCOMPLETE mit beiden ausstehenden Prüfbits.

**Ausgeführt:** 50 native und 332 Strukturprüfungen, 33 bisherige
Differenzprüfungen (32 stabile Beobachtungen). Acht erwartungsgemäße
temporäre Kopien (eine unverändert), vier ungültige Pläne und zwei
ungültige Quell-/Kontextfälle vor Erstellung gehalten. Vorhandener
Zielpfad und Hardlink geschützt; Slotname verweigert. Eine bytegenau
erzeugte, semantisch ungültige Kopie blieb in Quarantäne.
Quelle und Ressourcen unverändert. Keine neue Spielausführung.

Der Nutzer bestätigte separat zwei erfolgreiche Ladevorgänge
vorhandener Spielstände und übereinstimmende gelesene Werte im
Vergleich zum historischen Editor ([Issue #54, Testbericht](https://github.com/ixylon88/DescentMaster-Revival/issues/54#issuecomment-7787419723)).
Dies ersetzt nicht die fünf kontrollierten Tests aus PR #190.

**Nächster Integrationsschritt:** Der Win32-Aktivierungspfad benötigt
eine eigene Identitäts- und Recovery-Abgrenzung, denn seine
Umbenennungs-/ReplaceFile-Operationen sind mit den momentan
gehaltenen, nur zum Lesen freigegebenen Handles nicht vereinbar.
Historische Herkunft, temporäre Namensänderungen und nicht
ausgeschlossene POSIX-Schreibzugriffe bleiben begrenzend.
Die Editor-Schreibsperre wurde nicht verändert.

**Reproduktion:** [PR #192](https://github.com/ixylon88/DescentMaster-Revival/pull/192),
[Staging-Protokoll](../file-formats/D1_GUARDED_STAGE_PREPARATION.md),
[synthetischer Prüftreiber](../../modern/tools/verify_d1_stage_preparation.py).

## Rückspeicherungen aus dem Originalspiel: fünf bestätigte Spielerzustände (PR #193)

Der Nutzer lieferte fünf im Originalspiel erneut gespeicherte
Testzustände. Der private Prüfhelfer verifizierte die Zuordnung zum
Testpaket, die Referenzressourcen und die darin dokumentierten
Prüfsummen. Anschließend verglich er die Spielerfelder und
wertete die vollständigen zurückgespeicherten Strukturen aus.

![Fünf Rückspeicherungen mit korrekten Spielerwerten, ein räumlicher KI-Pfad-Hold](figures/d1-original-roundtrip-results.svg)

| Prüfung | Beobachtung |
|---|---:|
| Verglichene Spieler-, Waffen- und Effektfelder wie erwartet | 5/5 |
| Punktestand unverändert | 5/5 |
| GameTime fortgeschritten | 5/5 |
| Erneut im Originalspiel geladen und verifiziert (Nutzerbericht) | 5/5 |
| Struktur und Ressourcen bis EOF konsistent | 5/5 |
| Räumliche Voraussetzung akzeptiert | 4/5 |
| Räumlich zurückgestellte Rückspeicherung | 1/5 |

Die GameTime stieg um 0,86 bis 2,02 Spielsekunden (gerundet).
Alle fünf Dateien sind gegenüber ihrer jeweiligen Eingangskopie
16 Bytes kürzer. Die Zähler für Objekte, Wände und Trigger blieben
gleich, während die Anzahl aktiver Türdatensätze um eins sank.
Das bekannte Format erklärt damit die Längendifferenz:

\[
\Delta L = 16\,\mathrm{Byte}\cdot\Delta n_{\mathrm{aktive\ T\ddot uren}}
          = 16\cdot(-1)\,\mathrm{Byte}=-16\,\mathrm{Byte}.
\]

Dies ist ein realer Beleg dafür, warum für
\(S'_i=W(L(S_i),t)\) keine Bytegleichheit mit \(S_i\) gefordert
werden kann. Die Dauer der Zeiteffekte über ihren gesamten Ablauf ist noch
nicht belegt. Der Nutzer bestätigte anschließend am selben Tag,
dass er alle fünf Rückspeicherungen erneut im Originalspiel
geladen und verifiziert hat. Das ist ein manueller Testbericht,
keine automatisierte Spielausführung durch den Prüfhelfer.

**Wichtiger neuer Gegenbefund:** Zwei aktive KI-Pfadpunkte in einer
Rückspeicherung liegen außerhalb ihrer gespeicherten Segmentzuordnung,
lassen sich aber geometrisch jeweils in einem anderen Segment
lokalisieren. Kein Objektzentrum und kein aktiver KI-Pfadpunkt
blieb unauffindbar. Sowohl die integrierte als auch die getrennte
Positionsdiagnose bestätigen den Fall. Der Validator hält die Datei
konservativ zurück (HOLD_ALTERNATIVE), während vier Kandidaten
weiterhin INCOMPLETE sind. Auch der zurückgestellte Spielstand
wurde laut Nutzer erfolgreich erneut geladen und verifiziert. Das ist weder ein nachgewiesener Defekt
des Originalspiels noch eine nachgewiesene Ursache durch unsere
Spieleränderung. Eine von der Engine erzeugte Momentaufnahme kann
sich bezüglich des KI-Pfadlayouts von der vorherigen unterscheiden.

Die nächste Untersuchung muss deshalb den Vertrag der ursprünglichen
KI-Pfaderzeugung und ihrer Segmentzuordnung genauer abgrenzen.
Erst danach ist zu entscheiden, ob und unter welchen Bedingungen
der Positions-Hold verfeinert werden darf. Kein automatisches
Umschreiben der Segment-IDs, kein pauschales Akzeptieren und
keine Editor-Schreibfreigabe.

**Reproduktion:** [PR #193](https://github.com/ixylon88/DescentMaster-Revival/pull/193),
[Originalspiel-Protokoll](../file-formats/D1_ORIGINAL_GAME_LOAD_TESTS.md),
[privater Vergleichstreiber](../../modern/tools/verify_d1_original_roundtrip.py).
Fünf Rückspeicherungen, fünf Zeitfortschritte, fünf unveränderte
Punktestände, vier unvollständige Kandidaten und ein räumlicher
Hold; sämtliche privaten Eingaben unverändert. CI enthält nur den
synthetischen Vergleichstest, keine Originalspieldaten.

## Exakte KI-Übergangspunkte zwischen Segmenten (PR #195)

Die beiden in PR #193 gefundenen Ausnahmen lassen sich **bitgenau**
mit dem ursprünglichen Pfadgenerator erklären. Die gespeicherte
Segment-ID eines KI-Übergangspunkts bezeichnet das Zielsegment
und nicht zwingend das Segment, das seine Koordinate geometrisch
enthält. Dies ist zunächst ein belegter Konstruktionsbefund,
keine pauschale Aussage über alle KI-Pfade und keine automatische
Schreibfreigabe.

![Gefaltete Eintrittsseite, gemittelte Ecke C und versetzter KI-Pfadpunkt R](figures/d1-ai-portal-constructor.svg)

Die Engine bildet die Zentren zweier Segmente A und B aus
je acht Eckpunkten, den Mittelpunkt C der verbindenden Seite
aus deren vier Eckpunkten:

\[
 P=\left\lfloor\frac{1}{8}\sum_{i=0}^7 a_i\right\rfloor,\qquad
 C=\left\lfloor\frac{1}{4}\sum_{i=0}^3 v_i\right\rfloor,\qquad
 Q=\left\lfloor\frac{1}{8}\sum_{i=0}^7 b_i\right\rfloor.
\]

Alles geschieht komponentenweise in vorzeichenbehafteten 16.16-
Rohwerten im geprüften überlauffreien Bereich. Bei aktiviertem
safety_flag fügt der Generator den Punkt

\[
 R=C-\operatorname{trunc}_0\!\left(\frac{P-C}{16}\right)
     \quad\approx\quad C+\frac{C-P}{16}
\]

ein. Bei der Mittelwertbildung rundet die vorzeichenbehaftete
Festpunktmultiplikation nach unten; die anschließende C-Division
durch 16 rundet gegen null. Die Unterscheidung ist bei negativen
Koordinaten wesentlich. Der gespeicherte Pfad wird

\[
 \big((A,P),(B,R),(B,Q)\big).
\]

Aus \(n\) ursprünglichen Mittelpunkten werden \(2n-1\) Punkte.
find_connect_side(B,A) gibt die Seite **in A** zurück; kein
vertauschter Seitenindex. Der Versatz R liegt in Richtung
des Übergangs, enthält aber keinen Nachweis der geometrischen
Zugehörigkeit zu B. Bei einer gefalteten, triangulierten Seite
kann bereits C außerhalb von B liegen und der kleine Versatz
zu kurz sein. Die Skizze illustriert genau dieses Prinzip,
nicht die privaten Originalkoordinaten.

| Prüfung | Fünf Eingangskopien | Fünf Rückspeicherungen |
|---|---:|---:|
| Aktive KI-Pfadspannen | 35 | 10 |
| Exakte reine Mittelpunktpfade | 20 | 6 |
| Exakte erweiterte Pfade | 15 | 4 |
| Aktive Poolpunkte (je Datei eindeutig gezählt) | 165 | 76 |
| Punkte außerhalb des zugeordneten Segments | 0 | 2 |
| Exakte Übergangspunkte in allen referenzierenden Pfaden, Vorgänger akzeptiert | 0 | 2 |
| Nur die Eintrittsseite verletzt; Seite trianguliert; C außerhalb des Ziels | 0 | 2 |

Eine entscheidende Gegenprobe: Bei beiden auffälligen Punkten
bleibt nach einer Änderung um nur einen 16.16-Rohwert in x
(1/65536 Welteinheit) die Zielsegmentmaske unverändert.
Der exakte algebraische Pfadnachweis ist dagegen verloren.
Eine großzügigere Toleranz oder die bloße Existenz eines
Nachbarsegments wäre daher keine ausreichende Regel.

Die Originalroutine zum Bewegen eines Objekts auf einen
Pfadpunkt bestimmt die tatsächliche Segmentzugehörigkeit
erneut und behandelt Abweichungen von der Ziel-ID ausdrücklich.
Die KI-Pooldaten werden vollständig gespeichert und restauriert.
Weder der daraus abgeleitete Konstruktionsnachweis noch der
erfolgreiche Reload beweisen alle zukünftigen Bewegungen oder
die Herkunft beliebiger Pfadpunkte. Eine Änderung des C89-
Prädikats gehört deshalb in den nächsten getrennten Schritt:
nur vollständig rekonstruierbare KI-Übergänge mit passendem
beidseitigem Portal und akzeptierendem Vorgänger erwägen;
Objektzentren, unauffindbare Punkte und unbewiesene Alternativen
bleiben davon unberührt. Die Rohbefunde sollen sichtbar bleiben.

**Reproduktion:** [PR #195](https://github.com/ixylon88/DescentMaster-Revival/pull/195),
[Quellcode-Blob-IDs, genaue Arithmetik und Aufrufe](../file-formats/D1_AI_PATH_GEOMETRY.md),
[unabhängiger Forschungsprüfer](../../modern/tools/verify_d1_ai_path_geometry.py).
10 synthetische Konstruktorprüfungen, 7 bestehende Layoutprüfungen
und zehn private Paare lokal geprüft; Python- und C89-Punktmasken
stimmen überein, Eingaben unverändert. CI enthält nur die
synthetischen Prüfungen. Kein neuer Testlauf im Originalspiel;
der HOLD_ALTERNATIVE aus PR #193 bleibt vorerst bestehen.

## Der KI-Konstruktionsnachweis im C89-Validator (PR #196)

Die in PR #195 hergeleitete Ausnahme ist nun im gemeinsamen
C89-Kern implementiert. Der geometrische Rohbefund bleibt
vollständig erhalten; die nachgewiesenen Übergänge werden
**zusätzlich** als Teilmenge der KI-Alternativen gezählt.
Es werden keine Spielstandkoordinaten oder Segment-IDs verändert.

![Einmaliger KI-Pool-Lesedurchlauf und getrennter mathematischer Nachweis](figures/d1-ai-portal-validator.svg)

Aus den validierten Objekten werden die aktiven Pfadspannen
(Start und Länge) aufgenommen. Ein Ring mit drei Punkten
\((P,R,Q)\) genügt, um beim ohnehin notwendigen Pool-Lesedurchlauf
die Konstruktion zu prüfen:

\[
R=C-\operatorname{trunc}_0\!\left((P-C)/16\right).
\]

Der Nachweis erfordert eindeutige gegenseitige Segmentverbindungen,
vier identische globale Eckpunkt-IDs der Portalseite und exakt
rekonstruierte Mittelpunkte sowie Übergänge. Bei einem Punkt
außerhalb des Zielsegments wird zusätzlich verlangt, dass nur
die triangulierte Eintrittsseite verletzt wird, dass ihr gemittelter
Mittelpunkt dieselbe Verletzung zeigt und dass der Vorgänger
die Koordinate akzeptiert. Das ist bewusst enger als eine
beliebige geometrische Nachbarschaft. Jeder referenzierende
Besitzer muss den **gesamten** erweiterten Pfad in seiner
relativen Phase belegen; ein nicht passender Besitzer entfernt
den Nachweis auch bei überlappenden Spannen. Ein Rohwert
Differenz genügt bereits für einen nicht exakten Pfad.

Drei Bitfelder mit je \(\lceil2500/8\rceil=313\) Byte, maximal
350 Start-/Längenpaare (1.400 Byte bei 16-Bit-short), ein
kleiner Drei-Punkte-Ring und ein temporäres Abdeckungsbitfeld
ersetzen eine Kopie des 40.000 Byte großen KI-Pools. Der
Pfadpool bleibt ein einziger Lesedurchlauf ohne zusätzliche
Spielstand-Seeks. Die bereits vorhandene RDL-Vertices-Struktur
liefert die Koordinaten. Rechnungen außerhalb des belegten
vorzeichenbehafteten 32-Bit-Bereichs ergeben keinen Nachweis.

Für vollständige und konsistente Struktur- und Ressourcenbefunde
seien \(A_O\) die alternativen Objektzentren, \(A_K\) die
alternativen KI-Punkte, \(U\) alle nicht lokalisierbaren Punkte
und \(W\) die exakten KI-Nachweise. Es gilt \(0\leq W\leq A_K\).
Nur die Bedingung für die räumliche Voraussetzung ändert sich:

\[
\text{ACCEPTED}\quad\Longleftrightarrow\quad
U=0\ \land\ A_O=0\ \land\ A_K-W=0 .
\]

Fehlende oder inkonsistente Nachweise haben Vorrang als
UNAVAILABLE; unauffindbare Punkte als HOLD_UNMATCHED;
übrige Alternativen als HOLD_ALTERNATIVE. Für die fünf
Rückspeicherungen erhalten wir jetzt:

| Befund | Vor PR #196 | Mit PR #196 |
|---|---:|---:|
| Geometrische KI-Alternativen | 2 | 2 |
| Belegte KI-Übergänge im C89-Kern | 0 | 2 |
| Räumlich akzeptierte Rückspeicherungen | 4/5 | 5/5 |
| Installationskandidaten INCOMPLETE | 4/5 | 5/5 |
| Freigegebene Schreibvorgänge | 0 | 0 |

Die unabhängige Python-Rechnung stimmt für alle zehn privaten
Paare (fünf Eingangskopien und fünf Rückspeicherungen) mit
der nativen C89-Prüfung überein. Beide um je einen Rohwert
veränderten privaten Arbeitskopien behalten ihre geometrischen
Alternativzähler, werden aber wieder als HOLD_ALTERNATIVE
zurückgestellt. Die Originaldateien und Referenzressourcen
blieben unverändert. Kein neuer Spieltest wurde ausgeführt.

**Reproduktion:** [PR #196](https://github.com/ixylon88/DescentMaster-Revival/pull/196),
[technisches Detail, Quellpins und reproduzierbare Aufrufe](../file-formats/D1_AI_PATH_GEOMETRY.md#native-c89-proof-and-positional-policy-pr-196),
[synthetische Portaltests](../../modern/tools/verify_d1_streaming_positions.py)
und [privater Native/Python-Vergleich](../../modern/tools/verify_d1_ai_path_geometry.py).
66 KI-, 37 Policy-, 332 Struktur-, 109 Orchestrierungs- (mit Stubs)
und 50 Lesekontextprüfungen
lokal ohne Fehler, zehn gezielte synthetische Portal-Fälle,
zehn native/private Vergleiche und zwei zurückgestellte
private Mutationen. Die übrigen lokal ausgeführten
Streaming-, Installations- und Guarded-Stage-Regressionen
bestanden ebenfalls. CI verwendet keine privaten Daten.

## PR #197 – Die temporäre Datei durchgehend gebunden halten

Die räumliche Voraussetzung ist nun für sämtliche fünf Rückspeicherungen
erfüllt. Für den nächsten Schritt zur sicheren Bearbeitung beseitigen
wir eine konkrete Unterbrechung in der bisherigen Vorbereitung:
Die neu erzeugte temporäre Datei wurde nach dem Schreiben geschlossen,
dann unter demselben Namen erneut geöffnet und ihre Identität verglichen.
Der Vergleich konnte eine dazwischenliegende Namensraumänderung nur
beobachten, nicht ausschließen.

![Durchgehender Handle statt Schließen und erneutem Öffnen](figures/d1-stage-retained-handle.svg)

Der native Kontext besitzt jetzt vom exklusiven Erzeugen bis zum
abschließenden Prüfen dieselbe Datei. Ein eigener interner Zustand
unterscheidet den noch nicht abgeschlossenen Schreiber von der
versiegelten, zur Prüfung ausleihbaren Stage. Der Wechsel im C-Update-Stream
erfolgt über `fflush`, `_commit` bzw. `fsync` und `fseek(..., 0, SEEK_SET)`.
Die unabhängige Byte- und Semantikprüfung liest anschließend die
tatsächlich geschriebene Datei über denselben FILE-Zeiger, nicht die
geplanten Änderungen oder den Kopierpuffer. Erst Finish schließt ihn.
Eine versuchte Parserausleihe vor Seal führt zur dauerhaften Sperre
des Vorgangs. Ein erfolgreiches Seal allein ist kein Prüferfolg.

Windows: CREATE_NEW mit GENERIC_READ | GENERIC_WRITE und Sharing 0
verhindert währenddessen gewöhnliche konkurrierende Datenöffnungen.
Eine kurzlebige reine Metadatenabfrage mit FILE_READ_ATTRIBUTES prüft
weiter die Namensbindung; sie lockert den exklusiven Datenhandle nicht.
Die Windows-Metadatenregel für die noch offene Stage berücksichtigt
die möglicherweise verzögerte Veröffentlichung des letzten
Schreibzeitpunkts; Datei-ID, Volume, Größe, Erstellungszeit und
Linkzahl werden weiterhin verglichen. Auf POSIX bleibt die vollständige
Metadatenprüfung erhalten, aber ein anderer Prozess kann die Datei
ändern oder ihren Pfad ersetzen. Die Diagnose hält den ursprünglichen
Dateiobjekt zur Prüfung; beobachtete Änderungen führen zur Sperre.
Keine Aussage über rückwirkende Herkunft oder spätere Aktivierung.

| Lokale Prüfungen (GCC 14.2, C89, UBSan) | Ergebnis |
|---|---:|
| Nativer Lesekontext | 86/86 |
| Struktur | 332/332 |
| Unabhängige Guarded-Review-Vergleiche | 33/33 |
| Synthetische vorbereitete, weiterhin unvollständige Stages | 8/8 |
| Bytekorrekte, semantisch zurückgehaltene Stage | 1/1 |
| Private Ladetest-Vorbereitung (eine Kontrolle, vier Änderungen) | 5/5 |
| Freigegebene Schreibvorgänge | 0 |

Der Ladetest-Generator prüft zusätzlich die vom nativen Kontext
erstellten temporären Dateien gegen seine unabhängig erwarteten
Bytes. Die private Wiederholung war eine Vorbereitung, kein neuer
Spieltest. Zwei Quellkandidaten wurden geprüft; einer wurde
zurückgestellt. Das Archiv und die Eingaben blieben unverändert.
Die synthetischen Streaming-, Installations-, Portal- und
Roundtrip-Regressionen bestanden ebenfalls. Windows-spezifische
Tests (konkurrierendes Lesen, Schreiben, Löschen, Umbenennen)
sind im CI-Testkorsett enthalten; die lokale Ausführung war POSIX.

**Reproduktion:** [PR #197](https://github.com/ixylon88/DescentMaster-Revival/pull/197),
[Technik und Aufrufe](../file-formats/D1_GUARDED_STAGE_PREPARATION.md#retaining-the-original-stage-stream-pr-197),
[nativer Kontext](../../modern/platform/dms_read_scope.c),
[interne Stage-Schnittstelle](../../modern/platform/dms_read_scope_stage_internal.h),
[Handle-Tests](../../modern/tests/test_read_scope.c),
[synthetische Vorbereitung](../../modern/tools/verify_d1_stage_preparation.py)
und [Ladetest-Generator](../../modern/tools/prepare_d1_load_tests.py).

## PR #198 – Aktivierung, Backup und Restore ohne Überschreiben fremder Dateien

Bei laufendem Originalspiel müssen wir drei verschiedene Situationen
auseinanderhalten. Ein geöffnetes Programm, das gerade keinen
Dateizugriff ausführt, hält womöglich keinen Handle auf den Spielstand.
Ein gleichzeitiger Schreib-, Lese- oder Löschzugriff kann dagegen
mit unserem exklusiven Zugriff kollidieren. Eine dritte, grundsätzlich
andere Situation ist der früher geladene Zustand im Arbeitsspeicher
des Spiels: Ein späterer Speichervorgang kann selbst nach einer korrekt
abgeschlossenen Editoränderung unsere Daten wieder überschreiben.
Ein Dateihandle kann diese beiden separaten Zustände nicht
synchronisieren. Empfehlung: Spiel vor der Bearbeitung schließen.
Bei einem Zugriffskonflikt niemals einen Schreibzugriff erzwingen;
bei beobachteten Änderungen des Originals oder seiner Abhängigkeiten
seit der Validierung den Vorgang abbrechen.

![Laufendes Spiel, Backup und Aktivierung ohne Überschreiben](figures/d1-activation-no-clobber.svg)

**Weshalb nicht einfach ReplaceFileA?** Die bisherige Win32-Rotation
benutzt den Dateinamen; die NTFS-Variante schützt zwar durch ein
unabhängig kopiertes Backup, benötigt aber die Freigabe für Löschzugriffe.
Ein Pfad kann zwischen Vergleich und systemseitiger Ersetzung wechseln.
Das bisherige exklusive Stage-Handle aus PR #197 zu schließen und
anschließend einen zur Umbenennung geeigneten Handle zu öffnen wäre
erneut eine Unterbrechung des Identitätsnachweises.

Das Experiment untersucht deshalb ab Windows Vista die Umbenennung
des bereits gehaltenen Dateiobjekts mit SetFileInformationByHandle,
FileRenameInfo und ReplaceIfExists=FALSE. Der erste
[Windows-CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49935814331)
ergab einen wichtigen negativen Befund: Der dokumentierte relative
Zielname mit RootDirectory wurde mit ERROR_INVALID_PARAMETER (87)
abgewiesen. Wir prüfen diese Fähigkeit nun isoliert und verwenden
für die übrigen nativen Versuche separat einen absoluten Zielpfad,
RootDirectory=NULL, unter einem gehaltenen und beobachteten
Zielverzeichnis. Das ist keine gleichwertige kernelseitige Bindung
des Zielpfads; insbesondere bleibt die sichere Behandlung seiner
Vorfahren offen. Kein automatischer Rückfall in demselben Vorgang.
Die benötigte DELETE-Berechtigung muss schon beim Erzeugen/Öffnen
vor der Validierung erworben werden. Sie ist nicht mit einer
DELETE-Freigabe für andere Prozesse gleichzusetzen. Wir verschieben
zunächst das Original (O) zum freien Backup-Namen, danach die
geprüfte Stage (S) zum inzwischen freien Spielstandnamen. Beide
Datenhandles bleiben gehalten. Die neue C89-Ablaufsteuerung ist
getrennt von der Formatvalidierung und noch nicht in den Editor
eingebunden.

Dieses Verfahren hat eine wichtige Eigenschaft und einen ebenso
wichtigen Nachteil. Im Modell ist die Zahl der Bindungen (N)
der einzelnen Objekte invariant:

\[
N(O)=N(S)=1.
\]

Das Original wird umbenannt, nicht unabhängig dupliziert. Die zwei
Operationen sind zusammen **nicht atomar**: Dazwischen ist der
Spielstandname frei. Legt das Spiel dort eine neue Datei (X) an,
darf weder Aktivierung noch Rollback diese Datei überschreiben.
Wir behalten dann (X) am Slot, (O) im Backup und (S) in
Quarantäne. Nur wenn die beobachteten Bindungen von Original und Stage
noch stimmen, darf bei fehlgeschlagener Aktivierung ein Rollback
über den Originalhandle versucht werden – wiederum ausschließlich
ohne Überschreiben. Bei widersprüchlichen Befunden keine automatischen
Wiederholungen oder Löschungen. Ein Wiederherstellungsvorgang benutzt
denselben Ablauf: aus dem historischen Backup wird eine neue
validierte Stage, während der bisherige aktuelle Spielstand in
ein frisches Backup übergeht. Das gewählte historische Backup
bleibt unverändert.

| Lokale Modell- und Regressionstests | Ergebnis |
|---|---:|
| Gezielte Zustandsübergänge und 704 Fehlerkombinationen | 715/715 |
| Native Lesekontextprüfungen (POSIX) | 86/86 |
| Strukturprüfungen | 332/332 |
| Unabhängige Guarded-Review-Vergleiche | 33/33 |
| Synthetische vollständige Stage-Vorbereitungen (weiter INCOMPLETE) | 8/8 |
| Reale Spielstände aktiviert | 0 |

Der separate moderne Win32-Fähigkeitstest arbeitet ausschließlich
mit synthetischen Ein-Byte-Dateien und prüft die tatsächlichen
kernelseitigen, handle-gebundenen Umbenennungen einschließlich
Kollisionen, Restore und Rollback. Die lokale Ausführung war Linux;
die native Ausführung erfolgt separat in CI. Keine Zusage für
alte Betriebssysteme, andere Dateisysteme, Stromausfall,
Verzeichnissubstitution oder eine vollständige dauerhafte
Wiederherstellung nach Prozessabbruch. Die Integration in den
Lesekontext und der persistente Recovery-Vertrag stehen noch aus,
die historische Identität und semantische Schreibfreigabe sind
weiterhin offen. Keine Änderung an bisherigen Schreibpfaden.

**Ausgeführte native Nachprüfung:** Im
[zweiten Windows-CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49936236085)
bestanden 715/715 Modellprüfungen und 36/36 native Prüfungen.
Die relative Form scheiterte reproduzierbar mit Fehler 87; die separat
untersuchte handle-gebundene Rotation mit absolutem Ziel, Backup,
Restore und Rollback bestanden. Vier Versuche mit belegtem Zielnamen
lieferten ERROR_ALREADY_EXISTS (183). Dies belegt die Fähigkeit auf
diesem CI-System, nicht die sichere Auflösung beliebiger
Produktionsverzeichnisse.

**Reproduktion:** [PR #198](https://github.com/ixylon88/DescentMaster-Revival/pull/198),
[technische Spezifikation und Microsoft-Quellen](../file-formats/D1_ACTIVATION_SEQUENCE.md),
[C89-Ablaufsteuerung](../../modern/platform/dms_activation_sequence.c),
[Modellprüfung](../../modern/tests/test_activation_sequence.c) und
[Win32-Fähigkeitstest](../../modern/tests/test_activation_win32.c).

## PR #199 – Gehaltene Validierungsstreams an die Rotation übergeben

Die getrennten Versuche aus PR #197 und #198 werden in einem
experimentellen nativen Lesekontext zusammengeführt. Die Berechtigung
DELETE für die spätere Umbenennung muss schon beim ersten
Öffnen des Originals bzw. beim Erzeugen der Stage erworben werden;
wir können sie nicht erst nach der Validierung durch erneutes
Öffnen gewinnen. Der explizite Win32-Kontext erhält für das
Original GENERIC_READ | DELETE, für die Stage GENERIC_READ |
GENERIC_WRITE | DELETE, beide mit Sharing 0. Die Ressourcen
behalten ihren gewöhnlichen Nur-Lesezugriff. Reparse-Dateien und
Mehrfachverlinkung werden bei den Rotationsobjekten zurückgestellt.
Auf POSIX wird diese exklusive Rotationsfähigkeit nicht behauptet.

![Geprüfte Handles und Recovery-Klassifikation nach Prozessabbruch](figures/d1-activation-handoff.svg)

Das terminale Handoff verlangt eine stabile Sitzung, einen
freigegebenen Originalstream und eine versiegelte Stage. Es liefert
die identischen FILE-Zeiger; über _get_osfhandle und _fileno kann
der native Versuch dieselben Handles für die No-Clobber-Umbenennung
benutzen. Die Besitzrechte verbleiben vollständig beim Kontext.
Ein erneuter Parserzugriff nach Handoff ist eine dauerhafte Sperre,
nicht ein erneutes Öffnen. Beim abschließenden Finish werden die
zwei beobachteten Endnamen gegen die ursprünglich gespeicherten
Dateiidentitäten und Metadaten geprüft; alle übrigen Ressourcen
und gemerkten Absenzen werden weiterhin unverändert kontrolliert.
Eine Namensänderung ist kein neuer Validierungs-Cache-Eintrag.
Ungewisse Endnamen werden zurückgestellt. Die Beobachtung
einer stabilen Dateibindung kann auch mit einer zurückgehaltenen
Aktivierung zusammenfallen, etwa wenn das Original im Backup,
die Stage temporär und ein neuer fremder Spielstand am Slot liegt.

**Abbruch und Neustart:** Mit dem Ende eines Prozesses endet auch der
Schutz seiner Handles. Ein zukünftiger persistenter, vor der ersten
Umbenennung exklusiv erzeugter und geflushter Beleg muss die
Namen, die beiden Objektidentitäten und unabhängige Inhaltsprüfungen
sowie den Installations-/Verzeichniskontext dokumentieren. Nach einem
Neustart muss alles mit neu gehaltenen Handles beobachtet werden.
Ein Name, Zeitstempel, eine alte Datei-ID oder ein gespeicherter
Phasenmarker beweist allein keine Identität. Der neue C89-Klassifikator
setzt einen bereits verifizierten Beleg voraus und liefert ausschließlich
eine Einordnung, keine Aktion.

Mit den fünf möglichen Beobachtungen (frei, Original O, Stage S,
fremd X, unbekannt) an drei Namen und zwei Zuständen der
Belegverifikation entstehen \(2\cdot5^3=250\) Kombinationen.
Nur vier vollständig beobachtete Formen mit verifiziertem
Beleg erhalten eine der spezifischen Einordnungen: Original am Slot
(vorher oder nach Rollback), Original im Backup bei freiem Slot,
Stage am Slot oder fremder Slot bei gesicherten Original- und
Stage-Dateien. Jede übrige Form bleibt ungeklärt,
inkonsistent oder unverifiziert. **Kein** Ergebnis löst automatisch
eine Umbenennung, einen Löschvorgang oder eine Freigabe aus.
Der persistente Beleg selbst, seine dauerhafte Ablage und Wiederaufnahme
nach tatsächlichem Prozessabbruch sind noch nicht implementiert.

| Lokale Prüfungen (GCC 14.2, C89, UBSan) | Ergebnis |
|---|---:|
| Rotationsmodell einschließlich 251 Recovery-Prüfungen | 966/966 |
| Nativer Lesekontext (POSIX) | 91/91 |
| Struktur | 332/332 |
| Unabhängige Guarded-Review-Vergleiche | 33/33 |
| Synthetische Stage-Vorbereitung | 8/8 |
| Synthetische Ladetest-Vorbereitung | 5/5 |
| Reale Spielstände aktiviert | 0 |

Die nativen Windows-Tests verwenden dieselbe zuvor getestete
No-Clobber-Rotation mit absolutem Ziel in isolierten Ein-Byte-Fixtures,
nun zusätzlich mit Original- und Stage-Streams aus dem Lesekontext.
Sie prüfen die drei Rotationsausgänge und terminale Parser-/Seal-/
Abhängigkeits-Sperren. Der lokale Lauf fand unter Linux statt;
der Windows-Befund wird separat über CI erfasst. Der erste gemeinsame
MSVC-Build stoppte aufgrund der bereits vorhandenen C4018-Warnung im
Vertex-Leser, die durch /WX zum Fehler wurde. Die nachgezogene explizite
long-Typumwandlung verändert das Produkt (maximal 43.200 Byte) nicht;
26/26 gezielte Vertex-Prüfungen bestanden.

Der darauf folgende native Lauf erreichte die Rotation; 120/121
Prüfungen bestanden. Eine terminale Metadatenprüfung wurde
zurückgestellt. Windows-Dateisysteme können beim erneuten Verwenden
eines Namens dessen frühere Erstellungszeit übernehmen (File
Tunneling; siehe Microsoft-Quellen im technischen Detaildokument).
Der nachgeschärfte Versuch misst nun vor und nach der Rotation
die Erstellungszeit beider gehaltenen Dateiobjekte und setzt
den Originalzeitpunkt gezielt auf einen deutlich anderen Wert.
Nur für tatsächlich unter einem anderen Namen beobachtete
Rotationsobjekte darf beim terminalen Finish die Erstellungszeit
vom ursprünglichen Wert abweichen, solange die beiden aktuellen
Beobachtungen übereinstimmen und Datei-ID, Volume, Größe, Linkzahl
und die bisherigen Schreibzeitregeln weiterhin erfüllt sind.
Ein eigenes Bitfeld weist eine solche Änderung aus. Keine Lockerung
vor Handoff oder für Ressourcen; der native Befund ist separat
zu verifizieren.

Die tatsächliche
Schreibfreigabe und die Absicherung beliebiger Verzeichnisvorfahren
bleiben offen; kein neuer Spieltest.

**Ausgeführte native Nachprüfung:** Der
[dritte Windows-CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49939548273)
bestand 74/74 native Kontext-, 966/966 Modell- und 133/133 native
Aktivierungsprüfungen. Beim erfolgreichen Umbenennen wurde tatsächlich
eine Änderung der Erstellungszeit der Stage beobachtet (Maske 2);
bei Kollision und Rollback blieb die Maske 0. Ursprüngliche
Dateiidentitäten, Größe, Linkzahl und Inhalte der gehaltenen
Ein-Byte-Objekte blieben erhalten. Das stimmt mit dem möglichen
File-Tunneling-Verhalten überein. Die drei getrennten Abschlussbefunde
waren stabil (je drei Datenöffnungen, eine gemerkte Absenz und eine
Stage-Wiederverwendung); die Kollision blieb trotzdem
RECOVERY_REQUIRED. Keine Schlussfolgerung über den dauerhaften
Recovery-Beleg oder reale Spielstände.

**Reproduktion:** [PR #199](https://github.com/ixylon88/DescentMaster-Revival/pull/199),
[technische Spezifikation](../file-formats/D1_ACTIVATION_HANDOFF.md),
[Lesekontext](../../modern/platform/dms_read_scope.c),
[interne Handoff-Schnittstelle](../../modern/platform/dms_read_scope_stage_internal.h),
[Recovery-Klassifikator](../../modern/platform/dms_activation_sequence.c),
[Modellprüfung](../../modern/tests/test_activation_sequence.c) und
[Win32-Fähigkeitstest](../../modern/tests/test_activation_win32.c).

### PR #200 – Persistenter Intent und Wiederanlauf nach Prozessabbruch

Ein abrupt beendeter Prozess verliert alle Handles und In-Memory-
Zustände. Der neue experimentelle Recovery-Beleg enthält deshalb
vor der ersten Umbenennung die drei vorgesehenen Dateinamen,
Verzeichnis-ID, ursprüngliche Datei-ID und Stage-ID, Dateigrößen
und die unabhängig vom Namen ermittelten SHA-256-Fingerabdrücke.
Das kanonische Schema benötigt genau

\[
8 + 3\cdot64 + 12 + 2\cdot(12+8+32) + 4 = 320\;\text{Byte}.
\]

Die letzte CRC-32 prüft zufällige Beschädigungen des Belegs, nicht
seine Authentizität. Der Beleg bleibt bei den Renames unverändert:
kein weiteres Statusflag, das selbst zwischen zwei Schreibvorgängen
inkonsistent werden könnte. Vor dem ersten Rename sind exklusives
Anlegen, vollständiges Schreiben, Flush und identisches Readback
erforderlich. Ein vorhandener Beleg wird nicht überschrieben.

![Persistenter Beleg und Namenszustände nach Prozessabbruch](figures/d1-activation-receipt.svg)

Für die Zuordnung eines Objekts zu Original oder Stage gilt

\[
F(h)=(V,I,L,\operatorname{SHA256}(\text{Bytes}(h))).
\]

Nur bei Gleichheit des ganzen Tupels darf ein frisch beobachtetes
Objekt als dasselbe belegte Objekt klassifiziert werden.
Gleiche Bytes mit anderer ID gelten als fremd; gleiche ID mit
abweichenden Bytes bleibt unbekannt. Der Recovery-Klassifikator
ist ausschließlich lesend, kein automatischer Rollback.

**Ausgeführt lokal:** strenges ANSI C89, GCC 14.2.0 mit UBSan:
2922/2922 Codec-Prüfungen und 966/966 Modellprüfungen.
Darunter sämtliche 2560 Einzelbitmutationen des 320-Byte-Belegs
und alle 320 Verkürzungen. Im separaten Win32-Fähigkeitstest
sind echte Kindprozessabbrüche vor/zwischen/nach Renames,
Namenskollisionen, fremde identische Bytes, beschädigte und
fehlende Belege, falsche Verzeichnis-ID, geänderte Inhalte
und ein Wiederholungsversuch mit vorhandenem Beleg vorgesehen.
Der Elternprozess öffnet nach dem Abbruch neue Handles und
interpretiert den Befund.

**Ausgeführte native Nachprüfung:** Im
[zweiten CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49942444671)
bestanden 2921/2921 Codec- (ein LP64-Sondertest entfällt),
966/966 Modell-, 74/74 Lesekontext- und 201/201 native
Aktivierungsprüfungen. Die 68 neuen nativen Prüfungen ergänzen
die bisherigen 133; alle zehn Prozessversuchsmodi lieferten den
vorgesehenen Zustand. Bei fremdem X **und** fremdem O mit
denselben Bytes wie das ursprüngliche Original blieb der Slot
unberührt (FOREIGN_SLOT). Ein blockiertes Backup ergab
UNRESOLVED. Fehlender, falscher oder beschädigter Beleg ergab
UNVERIFIED. Die Linux-CI wiederholte die lokalen Codec- und
Modellprüfungen erfolgreich; der
[Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49942444654)
war ebenfalls grün, ohne Ausführung der modernen Prozessprobe.
Im ersten CI-Lauf war lediglich die Linkeroption für bcrypt.lib
falsch gesetzt; die korrigierte Version wurde vollständig geprüft.

Ein Prozessabbruch ist kein Stromausfall; dauerhafte Reihenfolge
der Verzeichnis-Metadaten, Produktions-Verzeichnisbindung,
Beleglebenszyklus und Legacy-Dateisysteme bleiben offen.

**Reproduktion:** [PR #200](https://github.com/ixylon88/DescentMaster-Revival/pull/200),
[technischer Vertrag](../file-formats/D1_ACTIVATION_RECEIPT.md),
[Codec](../../modern/platform/dms_activation_receipt.c),
[Codec-Tests](../../modern/tests/test_activation_receipt.c),
[Win32-Prozessversuch](../../modern/tests/test_activation_win32.c).
Keine privaten Spielstände, keine zusätzliche Schreibfreigabe.

### PR #201 – Entdeckung, Recovery-Vorschau und explizite Bestätigung

Der Intent aus PR #200 ist keine automatische Wiederherstellung.
Wir benötigen einen separaten Lebenszyklus: Beleg im ausdrücklich
gewählten Save-Verzeichnis erkennen, den belegten Namenszustand
anzeigen, genau eine eng begrenzte Aktion anbieten und die
Bestätigung nach erneuter Beobachtung prüfen. Der reservierte
experimentelle Leaf `DMSRCV.BIN` ist 8.3-kompatibel; pro Verzeichnis
ist nur ein ausstehender Intent vorgesehen. Kein globaler Scan
und keine daraus abgeleitete Schreibfreigabe, wenn kein Beleg
gefunden wird. Unzugänglich, beschädigt, unbekannt und abwesend
sind unterschiedliche Befunde.

![Recovery-Review von der Entdeckung bis zur Bestätigung](figures/d1-recovery-review.svg)

Nur im Namenszustand (Slot abwesend, Backup = Original, Temp = Stage)
kommt die Rückführung des Originals in den leeren Slot als Angebot
in Betracht. Kein automatisches Fertigstellen der vorherigen
Bearbeitung, keine Entfernung einer Stage oder eines Belegs.
Bei einem Abbruch des Dialogs wird kein Move versucht.
Entscheidend ist der Vergleich der tatsächlich angezeigten und
erneut gewonnenen Evidenz, nicht nur der Zustandsnummer:

\[
E=(D,R,W,O_0,O_1,O_2),\qquad E_0=E_1.
\]

Dabei ist D die Verzeichnis-ID, R die eigene Datei-ID des
Belegs, W der vollständige kanonische 320-Byte-Beleg, und die
drei O-Tupel sind die Namensbeobachtungen samt Datei-ID, Länge
und SHA-256 bei anwesenden Objekten. Ein Beleg mit identischen
Bytes, aber anderer Datei-ID, macht die frühere Bestätigung
ungültig. Genauso eine neue fremde Datei, ein nicht mehr lesbarer
Name oder geänderte Daten.

MATCHED ist nur eine Bestätigung übereinstimmender Evidenz.
Die frischen Handles müssen für die separate Validierung und die
mögliche No-Replace-Rückführung gehalten bleiben. Eine fremde
Datei, die erst nach dem Vergleich auftaucht, darf auch dann
nicht überschrieben werden. Im nativen Test sind ausschließlich
synthetische Ein-Byte-Objekte vorgesehen. Beleg und Stage
bleiben nach dem Versuch erhalten; die sichere Archivierung
eines abgeschlossenen Intents ist ein anschließender Schritt.

**Ausgeführt lokal:** 1289/1289 C89-Review-Prüfungen (GCC 14.2.0
mit UBSan), 2922/2922 Codec- und 966/966 Modellprüfungen.
Je Save und Restore sämtliche 125 möglichen Kombinationen
der drei Beobachtungen; nur die eine Lücke bietet eine
Rückführung an. Acht zusätzliche native Szenarien prüfen
Abbruch, bestätigte Rückführung, Veränderungen während des
Dialogs, die Namenskollision unmittelbar vor dem Move, fehlenden
und blockierten Beleg.

**Ausgeführte native Nachprüfung:** Im
[zweiten CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49949157337)
bestanden 1289/1289 Review-, 2921/2921 Codec-, 966/966 Modell-,
74/74 Lesekontext- und 280/280 native Aktivierungsprüfungen
(davon 79 neu gegenüber PR #200). Alle zehn vorherigen
Restart-Modi blieben unverändert erfolgreich. Die neue
bestätigte Rückführung gelang mit den frisch gehaltenen
synthetischen Handles; Stage und Beleg behielten ihre
Zuordnung und Bytes. Die drei Änderungen zwischen Anzeige und
Bestätigung führten zu STALE, Abbrechen zu CANCELLED.
Im späten Kollisionsfall ergab der Vergleich zunächst MATCHED,
aber die native No-Replace-Operation verweigerte den Move
mit Fehler 183; O und S blieben im Backup bzw. Temp, X im
Slot. Fehlender und exklusiv blockierter Beleg wurden wie
vorgesehen getrennt behandelt. Die Linux-CI wiederholte
alle drei Modellreihen erfolgreich. Der
[Open-Watcom-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/49949157347)
war ebenfalls erfolgreich, ohne moderne Prozessprobe.
Der erste CI-Lauf scheiterte lediglich an einem Zeilenumbruch
in der neuen nativen Diagnoseausgabe; die Korrektur wurde
vollständig geprüft.

**Reproduktion:** [PR #201](https://github.com/ixylon88/DescentMaster-Revival/pull/201),
[Recovery-Review-Vertrag](../file-formats/D1_RECOVERY_REVIEW.md),
[Modell](../../modern/platform/dms_recovery_review.c),
[Review-Tests](../../modern/tests/test_recovery_review.c),
[Win32-Versuch](../../modern/tests/test_activation_win32.c).
Produktions-UI, vollständige Recovery-Validierung, Belegarchivierung,
Verzeichnisverankerung und Stromausfall bleiben offen.

### PR #202 – Sichere Archivierung des abgeschlossenen Recovery-Intents

Bisher blieb der aktive Beleg nach jedem Versuch erhalten.
Nun untersuchen wir, wie der reservierte Leaf freigegeben werden
kann, **ohne einen einzigen Beleg oder Spielstand zu löschen**.
Nur die beiden konsistent beobachteten Terminalzustände kommen
in Betracht: Original im Slot und Stage im Temp oder Stage im
Slot und Original im Backup. Die gehaltenen Terminaldateien
und benötigten Ressourcen müssen unabhängig fachlich validiert
werden; plausible Identitäten ersetzen diese Prüfung nicht.
Der Benutzer bestätigt ausdrücklich, welchen bereits beobachteten
Zustand er beibehalten will.

![Archivierung des Recovery-Intents ohne Veränderung der Spielstandkopien](figures/d1-recovery-archive.svg)

Der Beleg bleibt als Datei erhalten und wird selbst (mit seinem
ursprünglichen Handle) an einen konkreten freien 8.3-Namen im
gleichen Verzeichnis umbenannt. Die Konvention umfasst
`DMSR0000.RCV` bis `DMSR9999.RCV`, also genau
\(10^4\) mögliche Namen. Keine Nummer wird stillschweigend
ausgetauscht oder wiederverwendet; Kollisionen werden nicht
überschrieben. Der Vorschau-/Bestätigungsvergleich wird um
Zielnummer, beobachtete Absenz und unabhängige Validierung
erweitert:

\[
F=(E,n,A,V),\qquad F_0=F_1.
\]

Die beiden Modelle nutzen denselben Vergleich vollständig
bekannter Evidenz. Nach der ausdrücklichen Bestätigung
muss auch die native Operation selbst mögliche spät auftretende
Namenskollisionen verhindern. Nur das Receipt-Objekt wird
umbenannt, nicht die Spielstandobjekte. Anschließend werden
Archivname, Beleg-ID, exakt 320 Bytes, die unveränderten
Objektzuordnungen und die beobachtete Absenz des aktiven Leafs
erneut geprüft. Ist er inzwischen erneut belegt, bleibt der
Endbefund gehalten. Dies ist keine Erlaubnis zur neuen
Transaktion und kein Nachweis dauerhafter Namespace-Persistenz.
Das Archiv erhält den ursprünglichen Intent, nicht einen
manipulationssicheren historischen Abschlussnachweis.

**Ausgeführt lokal:** GCC 14.2.0 / C89 / UBSan:
16034/16034 Archivprüfungen, 1289/1289 Review-, 2922/2922
Codec- und 966/966 Modellprüfungen. Sämtliche 10000 Namen und
1500 Kombinationen aus Namensbeobachtungen, Operation, Validierung
und Zielbefund wurden geprüft. Der native Versuch enthält
elf neue Szenarien: zwei erfolgreiche Terminalzustände, Lücke,
Abbruch, belegtes oder blockiertes Ziel, Kollision während und
nach der Bestätigung, Belegsubstitution, fehlende Validierung
sowie erneute Belegung des aktiven Leafs nach Archivierung.

**Ausgeführte native Nachprüfung:** Der
[CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50010136968)
bestand 16034/16034 Archiv-, 1289/1289 Review-, 2921/2921 Codec-,
966/966 Modell-, 74/74 Lesekontext- und 401/401 native
Aktivierungsprüfungen, davon 121 neu. In beiden bestätigten
Terminalzuständen wurde der Beleg mit gleicher ID und gleichen
320 Bytes an den Archivnamen umbenannt, ohne ein Spielstandobjekt
zu verändern. Eine Kollision erst nach MATCHED wurde mit
Win32-Fehler 183 gehalten; der bisherige Intent und beide
Spielstandobjekte sowie der fremde Archivname blieben erhalten.
Beim erneuten Auftauchen des aktiven Leafs nach dem Rename
blieb der archivierte Beleg unverändert, der Endbefund war
aber nicht abgeschlossen. Alle elf Archivmodi ergaben exakt
die erwarteten Bestätigungs- und Endbefunde. GCC/Linux
wiederholte sämtliche vier Modellreihen erfolgreich. Der
[Open-Watcom-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50010137201)
war ebenfalls grün, ohne Ausführung der modernen Probe.

**Reproduktion:** [PR #202](https://github.com/ixylon88/DescentMaster-Revival/pull/202),
[Archivierungsvertrag](../file-formats/D1_RECOVERY_ARCHIVE.md),
[Archivmodell](../../modern/platform/dms_recovery_archive.c),
[Archivtests](../../modern/tests/test_recovery_archive.c),
[Win32-Fähigkeitstest](../../modern/tests/test_activation_win32.c).
Die Probe prüft nur synthetische Ein-Byte-Objekte. Vollständige
Recovery-Validierung mit DGSS/Ressourcen, Produktions-UI,
Verzeichnisbindung und Persistenz bei Prozessabbruch während
der Archivierung oder Stromausfall bleiben separat offen.

### PR #203 – Zwei echte DGSS-Kandidaten im gemeinsamen Lesekontext

Die Prozessabbruchversuche der vorherigen PRs haben die drei
Namenspositionen und den Receipt untersucht. Die Beispiele mit
je einem Byte konnten aber die fachliche Gültigkeit der beiden
Spielstandobjekte nicht nachweisen. Nun werden zwei tatsächliche
DGSS-Kandidaten (Original O und Stage S) vor dem ersten
Parserzugriff getrennt geöffnet und zusammen mit den Ressourcen
im selben nativen Lesekontext gehalten. Identische Pfade,
Hardlink-/Namensaliase oder fehlende Dateien werden zurückgestellt.
Die Rollen und die Operation sind noch explizite Diagnoseargumente,
nicht aus einem frisch gebundenen Receipt gewonnene Evidenz.

![Zwei unabhängige DGSS-Kandidatenprüfungen mit gemeinsamer Ressourcenbindung](figures/d1-recovery-pair.svg)

Beide Dateien gehen unabhängig durch die vorhandene Auflösung
von Mission und Level im gewählten Spielordner und denselben
integrierten Struktur-, Ressourcen-, Raumlagen- und Zeitwertprüfer.
Das ist wichtig bei **Restore**: Das Original kann z. B. aus
Level 5 stammen und die wiederherzustellende Kopie aus Level 3.
Die Level- und Ressourcenreferenzen der einen Datei einfach
für die andere wiederzuverwenden wäre falsch. Beim gewöhnlichen
**Save** dagegen darf sich der aufgelöste Kontext nicht ändern.
Die getrennten Befunde werden gemeinsam mit der abschließenden
Stabilitätsbeobachtung bewertet:

\[
B \land C(O) \land C(S) \land (\operatorname{Restore}\lor R).
\]

B steht für den stabil beobachteten Lesekontext, C für die
jeweilige gegenwärtige INCOMPLETE-Kandidatenprüfung und R für
gleichen Auflösungskontext. Ein positiver Ausdruck bedeutet
noch immer ausschließlich INCOMPLETE: Die beiden Pending-Bits
(historische Identität und verbleibende Semantik) bleiben
in beiden Berichten gesetzt (3/3).

Im äußersten Restore-Fall können zwei Save-Dateien je eine
andere Missionsbeschreibung (MSN), einen anderen losen
Level-Leaf und ein anderes Missions-HOG benötigen. Das
Basis-HOG und PIG werden gemeinsam verwendet. Deshalb steigt
der feste Cache von 8 auf genau 2+2+2+2+1+1 = 10 Bindungen,
inklusive gemerkter Absenzen. In der synthetischen Prüfung
mit zwei verschiedenen Missionen wurden acht Datenstreams
und zwei nicht vorhandene lose Level-Leaves gehalten.
Eine elfte Bindung erzeugt einen dauerhaften HOLD statt
eines stillen Cache-Verdrängens. Kein zusätzlicher vollständiger
HOG-/PIG-Durchlauf, keine neue Formatinterpretation.

**Ausgeführt lokal:** strenges C89, GCC 14.2.0 / UBSan,
Python 3.12.16. 332/332 Struktur-, 106/106 native
Lesekontextprüfungen (15 neu), 33/33 frühere Guarded-Review-
Vergleiche und die bisherige Stage-Vorbereitung bestanden.
Von 27 synthetischen Paarbeobachtungen waren 6 INCOMPLETE und
21 HOLD; 46 einzelne Kandidatenberichte stimmten mit der
bisherigen pfadbasierten Diagnose überein. Eine ungültige
Operationsangabe wurde separat abgewiesen. Der Vergleich
verwendet denselben fachlichen Parser, ist also keine zweite
unabhängige semantische Referenz.

| Private Referenzprüfung (nur Arbeitskopien) | Ergebnis |
|---|---:|
| Getrennte Installationsverzeichnisse mit PIG | 13 |
| Eindeutige DGSS-v7-Layout-Kandidaten | 15 |
| Original/No-op-Kopie-Paare | 195 |
| Davon INCOMPLETE | 56 |
| Davon gehalten | 139 |
| Eindeutige Saves mit mindestens einem INCOMPLETE-Paar | 13 |
| Jeweilige Original/Leben-Edit-Kopie-Paare | 56 INCOMPLETE |
| Jeweils abgeschnittene Stage | 56 HOLD |
| Unterschiedliche tatsächliche Kontexte als Save | 5 HOLD |
| Dieselben Paare als Restore | 5 INCOMPLETE |

Die privaten Testdaten und das Archiv bleiben unverändert;
die bearbeiteten Arbeitskopien wurden weder aktiviert noch
im Originalspiel neu geladen. Die Quelltexte, Treiber und
öffentlichen Prüfergebnisse befinden sich im selben PR;
keine Dateinamen, Inhalte oder privaten Prüfsummen veröffentlicht.

**Ausgeführte CI-Nachprüfung:** Der
[Linux-/Windows-CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50015213507)
für Code-Commit c4338c9885d5606889fb3dfcc3cfc35fd1e20ea6
bestand auf beiden Plattformen 332/332 Strukturprüfungen,
27/27 synthetische Paarbeobachtungen und 46/46 Komponentenvergleiche.
Die nativen Scope-Prüfungen bestanden mit 106/106 unter Linux
bzw. 89/89 unter Windows (plattformabhängige Fälle, je 15 neu).
Die 401/401 bisherigen Windows-Aktivierungsprüfungen sowie
16034/16034 Archivmodellprüfungen blieben erfolgreich.
Auch der [Legacy-Build mit Open Watcom](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50015213511)
war grün; er führt die neue moderne Paardiagnose nicht aus.

**Reproduktion:** [PR #203](https://github.com/ixylon88/DescentMaster-Revival/pull/203),
[technischer Vertrag und Befehle](../file-formats/D1_RECOVERY_VALIDATION.md),
[gemeinsame Kandidatenprüfung](../../modern/core/dms_d1_installation.c),
[nativer Lesekontext](../../modern/platform/dms_read_scope.c),
[Reproduktionswerkzeug](../../modern/tools/verify_d1_recovery_pair.py)
und [CI](../../.github/workflows/modern-win32.yml).
Die neue Diagnose erzeugt ausdrücklich kein DMS_ARCHIVE_VALIDATED.
Als Nächstes muss die fachliche Prüfung an die tatsächlich frisch
beobachteten Receipt-/Dateiidentitäten und dieselben durchgehend
gehaltenen Datenstreams gebunden werden. Der bisherige Receipt enthält
keinen nachträglich unabhängig verifizierbaren Edit-Plan bzw.
Backup-Bezug. Vollständige Semantik, historische Identität,
Verzeichnisbindung, produktive Integration und Dauerhaftigkeit
bei Stromausfall sind nicht durch diesen Befund erledigt.

## PR #204 – Receipt-Bindung: Identität und Prüfung auf denselben Streams

Der bisherige Paarprüfer nahm zwei Pfade und die gewünschte Operation
entgegen. Jetzt folgt der integrierte **rein lesende** Win32-Versuch:
Der ausgewählte Speicherordner wird gehalten, der aktive Receipt
validiert und seine drei Namen werden beobachtet. Für jedes vorhandene
Objekt mit gehaltenem Stream h entsteht der Fingerabdruck

\[
F(h)=(V,I,L,\operatorname{SHA256}(b_0\ldots b_{L-1})).
\]

V und I sind Volume und native Datei-ID, L ist die vollständige
64-Bit-Länge. Der Hash liest alle Bytes blockweise (4096 Bytes),
prüft Dateiende und Metadaten und setzt denselben Stream zurück.
Gleiche Bytes bei anderer ID genügen nicht; gleiche ID bei anderen
Bytes ebenfalls nicht. Nur drei Namenszustände ergeben ein Paar:

| Slot | Backup | Temporär | Original | Stage |
|---|---|---|---|---|
| O | – | S | Slot | Temporär |
| – | O | S | Backup | Temporär |
| S | O | – | Backup | Slot |

Alle anderen Zustände bleiben gesperrt. Save oder Restore stammt direkt
aus dem beobachteten Receipt. Beide Dateien werden über dieselben
gehaltenen Streams und die jeweils unabhängig aufgelösten Ressourcen
geprüft; anschließend wird das Receipt erneut gelesen und werden die
Dateien erneut vollständig gehasht. Ein verändertes Receipt darf dabei
keine neuen Namenszugriffe veranlassen. Die 12 Bindungen (gegenüber 10
im bisherigen Paarprüfer) schließen das Receipt und den dritten
Spielstandnamen ein. Native Schreib-/Löschzugriffe durch konkurrierende
gewöhnliche Handles sind währenddessen ausgeschlossen.

![Receipt, Rollenwahl, gemeinsame DGSS-Streams und erneute Beobachtung](figures/d1-recovery-binding.svg)

Der Rückgabewert bleibt höchstens INCOMPLETE, pending=3/3. Kein Move,
kein Archivieren und keine Schreibfreigabe. Die nun beobachtete
Verzeichnis- und Dateiidentität ist von historischer Provenienz zu
unterscheiden: Vorfahrenpfade, andersartige Dateisysteme und sämtliche
möglichen Mapped Writes sind noch nicht vollständig abgesichert.
Es wird kein historischer Änderungsplan bewiesen, die Ressourcen werden
nicht vollständig gehasht. Die zweite Beobachtung ist keine Nutzer-
Bestätigung; nach Ende der Diagnose sind alle Handles geschlossen.

**Lokale Prüfung:** 1558/1558 Modellprüfungen (269 zusätzliche,
einschließlich 250 Namens-/Operationskombinationen), strikt C89 mit
UBSan; 332/332 Struktur und 106/106 Linux-Scope-Prüfungen.
27/27 frühere synthetische Paarbeobachtungen und 46/46 unabhängige
Komponentenvergleiche bestanden erneut. Die bisherigen Guarded-Review-
und Stage-Preparation-Treiber bestanden. Der neue Windows-Treiber
konstruiert die Receipts unabhängig mit ctypes, hashlib und zlib;
Syntax lokal überprüft. Keine neue private Referenzmatrix oder
Ausführung im Originalspiel.

**CI-Befund:** Der [moderne CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50045194847)
für Code-Commit e89d62c2e7db838d613b768c9a832147e2c3fa68
bestand mit 40/40 neuen nativen Receipt-Paarprüfungen (9 INCOMPLETE,
31 erwartete Holds). Die 401/401 bisherigen Windows-Aktivierungsprüfungen
und 89/89 Windows-Scope-Prüfungen blieben erfolgreich. Beide Plattformen
bestätigten 1558/1558 Modell-, 332/332 Struktur-, 27/27 bisherige
Paarprüfungen mit 46/46 Komponentenvergleichen sowie 16034/16034
Archivmodellprüfungen; Linux bestätigte 106/106 Scope-Prüfungen.
Der [Legacy-Build mit Open Watcom](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50045194806)
war ebenfalls grün; er führt die moderne Receipt-Bindung nicht aus.

**Reproduktion:** [PR #204](https://github.com/ixylon88/DescentMaster-Revival/pull/204),
[technische Spezifikation](../file-formats/D1_RECOVERY_BINDING.md),
[Modell](../../modern/platform/dms_recovery_review.c),
[Win32-Bindung](../../modern/platform/dms_recovery_binding_win32.c),
[Hash-Helfer](../../modern/platform/dms_fingerprint_win32.c),
[Reproduktion](../../modern/tools/verify_d1_bound_recovery.py),
[CI](../../.github/workflows/modern-win32.yml).

## PR #205 – Unabhängige Save-Änderungsabsicht im Recovery-Lesekontext

Die korrekten Rezeptbelege aus #204 beweisen, welche Dateien und
Bytes vorliegen. Sie beweisen aber nicht, dass gerade diese Änderungen
beabsichtigt waren. Selbst eine unerwünschte Veränderung des
Vorschaubildes kann zu gültigen DGSS-Kandidaten und einem exakt
passenden Receipt führen. Deshalb kommt für Save die separat
übergebene Änderungsabsicht I hinzu: keine Rückrechnung aus Stage,
Receipt oder Patch-Plan. Für Original O, Stage S und den bekannten
Änderungsbereich W gilt wie bei der unabhängigen Edit-Prüfung:

\[
|S|=|O|,\qquad
S_i=\begin{cases}
E(O,I)_i,&i\in W,\\
O_i,&i\notin W.
\end{cases}
\]

Die erwarteten Bytes entstehen aus dem Original und dem unabhängigen
Nutzerwunsch. Der vorhandene C89-Verifizierer prüft die vollständige
Ausgabe einschließlich sämtlicher unberührter Bereiche und des
Dateiendes. Er wird jetzt auf denselben von #204 gehaltenen
Datenstreams aufgerufen, nachdem beide Kandidaten und Ressourcen
die vorhandenen Prüfungen bestanden haben. Die zusätzlichen zwei
Stream-Borrows öffnen keine Datenhandles. Danach erfolgen erneut
Receipt-, SHA-256- und Scope-Prüfung; ein Fehler hält auch dann,
wenn die vorhergehende Byteprüfung erfolgreich war.

![Unabhängiger Nutzerwunsch und vollständiger Bytevergleich im selben Scope](figures/d1-recovery-save-intent.svg)

Die separate Save-API fordert die unabhängige Absicht zwingend;
Restore darf sie nicht als Kopiernachweis verwenden. Der alte
Paarbefund bleibt unverändert verfügbar. Ein gültiges Receipt mit
passenden Hashes, aber falscher Stage relativ zum Wunsch, wird
jetzt als EDIT_HELD (7) gemeldet. Der beste Befund bleibt
INCOMPLETE mit pending=3/3. Eine Übereinstimmung beweist nicht,
dass der übergebene Wunsch historisch bei der Vorbereitung
erfasst wurde: die persistente unabhängige Aufzeichnung und
Restore-Quellbeziehung bleiben offen. Keine Produktionsintegration,
Schreibfreigabe, Archivierung oder Rückführung.

**Lokale Tests:** 38/38 unabhängige Edit-Prüfungen (GCC 14.2,
C89/UBSan); 332/332 Struktur- und 106/106 Scope-Prüfungen,
27/27 bisherige Paarbeobachtungen, 46/46 Komponentenvergleiche.
Guarded Review und Stage Preparation bestanden; Python-Syntax
geprüft. Keine neue private Referenzmatrix oder Originalspielausführung.

**CI-Befund:** Der [moderne CI-Lauf](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50047081728)
für Code-Commit a6361104958747f70ee26ea48c7365fed7b4b9f7
bestand mit 43/43 neuen Windows-Testbeobachtungen: 24 INCOMPLETE
(acht Modi, je drei Namenszustände), 16 erwartete Holds und drei
Syntax-/Argumentablehnungen. Die 402/402 nativen Aktivierungsprüfungen
(inklusive fehlender Absicht), 40/40 bisherigen Receipt-Beobachtungen
und 89/89 Windows-Scope-Prüfungen bestanden. Beide Plattformen
bestätigten 38/38 Edit-Integritätsprüfungen, 332/332 Struktur-,
1558/1558 Recovery-Modell-, 16034/16034 Archivmodell- sowie
27/27 Paarprüfungen mit 46/46 Komponentenvergleichen. Linux bestätigte
106/106 Scope-Prüfungen. Der
[Legacy-Build mit Open Watcom](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50047081740)
war grün, ohne die neue moderne Windows-Diagnose auszuführen.

**Reproduktion:** [PR #205](https://github.com/ixylon88/DescentMaster-Revival/pull/205),
[technischer Vertrag](../file-formats/D1_RECOVERY_SAVE_INTENT.md),
[Binding-Adapter](../../modern/platform/dms_recovery_binding_win32.c),
[unabhängige Edit-Prüfung](../../modern/core/dms_d1_edit_integrity.c),
[Reproduktionswerkzeug](../../modern/tools/verify_d1_bound_recovery.py)
und [CI](../../.github/workflows/modern-win32.yml).

## PR #206 – Unabhängige Restore-Quelle: vollständiger Kopiernachweis

Beim Restore unterscheiden wir drei physisch verschiedene Objekte:
Original O (Slot vor der Transaktion, gegebenenfalls im Rotationsbackup),
Stage S und die unabhängig ausgewählte historische Backup-Quelle B.
Das Rotationsbackup von O ist **nicht** die gewählte Restore-Quelle.
Auch zwei fachlich plausible, genau zum Receipt passende Spielstände
beweisen noch keine Kopierbeziehung. Dazu gilt

\[
\mathrm{copy}(B,S)\iff |B|=|S|\land
\forall i\in[0,|B|):\,B_i=S_i.
\]

Ein neuer portabler C89-Verifizierer vergleicht die beiden vollständigen
binären Streams blockweise zu 256 Bytes, einschließlich des
gleichzeitigen Dateiendebefunds. Er verwendet keine Dateigröße als
Ersatz für Inhaltsgleichheit und keine Hashgleichheit als Ersatz für
Bytegleichheit. Beliebige gleiche Bytearrays können isoliert bestehen;
der native Aufrufer verlangt separat die DGSS-/Ressourcenprüfung von
O und S. Bei exakter Kopie gilt deren Inhaltsbefund für S auch für B
in derselben gewählten Spielinstallation; keine dritte redundante
DGSS-Analyse.

![Restore-Quelle, exakte Stage-Kopie und wiederholte Beobachtung aller Objekte](figures/d1-recovery-restore-source.svg)

Der ausschließlich lesende Win32-Adapter verlangt den expliziten
Quellpfad B, hält zusätzlich dessen Elternverzeichnisleaf und
prüft den vollständigen Fingerabdruck (Datei-ID, 64-Bit-Länge und
SHA-256). Danach verifiziert er auf den bereits gehaltenen
Streams die Kopie und wiederholt die Receipt-, O-, S- und
B-Beobachtungen, einschließlich Namens-/Scope- und
Verzeichnisbefund vor Schließen. B muss von den Receipt-Objekten
und dem Receipt selbst physisch verschieden sein. Eine
zusätzliche Datenakquisition und drei Stream-Borrows; das
Restore-Limit steigt von 12 auf 13 Bindungen, die bisherigen
Diagnostik- und Rotationsgrenzen bleiben unverändert.

Ein unpassender oder nicht verfügbarer B-Kopiernachweis bei
ansonsten passender Paarbeobachtung ergibt RESTORE_HELD (8).
Frühere Sperren bleiben vorrangig. Restore ist kein Save;
die falsche Receipt-Operation darf die neue API nicht passieren.
Der beste Befund bleibt INCOMPLETE mit pending=3/3. Eine aktuell
identische Quelle beweist nicht, dass genau dieses Objekt ursprünglich
zur Wiederherstellung ausgewählt wurde. Persistente unabhängige
Absichts-/Quellbindung, produktive Bestätigung und Recovery-Ausführung,
historische Ressourcenidentität, vollständige Semantik und
Verankerung aller Vorfahrenpfade bleiben offen. Keine Schreibfreigabe,
kein Move, keine Archivierung.

**Lokale Tests:** 53/53 Edit-/Kopierprüfungen (15 neu),
2922/2922 Receipt-Codec-, 1558/1558 Recovery-Modell- und
16034/16034 Archivmodellprüfungen (GCC 14.2, C89/UBSan).
332/332 Struktur- und 106/106 Scope-Prüfungen,
27/27 Paarbeobachtungen, 46/46 Komponentenvergleiche.
Guarded Review und Stage Preparation bestanden.
Python-Syntax geprüft.

**CI (Code-Commit `70632f0ecac03e0728e2751affdbab2d8fc82757`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50065823145)
GCC/Linux und MSVC/x86 grün: beide 53/53 Edit-/Kopier-,
332/332 Struktur-, 1558/1558 Recovery- und 16034/16034
Archivmodellprüfungen. Linux zusätzlich 2922/2922 Receipt-Codec-
und 106/106 Scope-Prüfungen, Windows 89/89 Scope- und
403/403 native Aktivierungs-Fähigkeitstests. Die native Matrix:
40/40 Receipt-Paarfälle, 43/43 Save-Intent-Fälle und **34/34
Restore-Quellfälle** (8 INCOMPLETE, 23 HOLD, 2 Argument-Sperren,
1 CLI-Argumentablehnung).
[Experimenteller Open-Watcom/x86-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50065823010)
grün. Keine neue private Referenzmatrix oder Originalspielausführung.

**Reproduktion:** [PR #206](https://github.com/ixylon88/DescentMaster-Revival/pull/206),
[technische Spezifikation](../file-formats/D1_RECOVERY_RESTORE_SOURCE.md),
[Kopierprüfung](../../modern/core/dms_d1_edit_integrity.c),
[Binding-Adapter](../../modern/platform/dms_recovery_binding_win32.c),
[Reproduktionswerkzeug](../../modern/tools/verify_d1_bound_recovery.py)
und [CI](../../.github/workflows/modern-win32.yml).

## PR #207 – Receipt-Schema 2: persistierbare unabhängige Absicht

Die Ergebnisse aus #205 und #206 gelten für die gegenwärtig beobachteten
Streams und eine separat übergebene Nutzerauswahl. Nach einem Abbruch
lässt sich die ursprüngliche Auswahl nicht aus der Stage rückrechnen.
Wir ergänzen deshalb den experimentellen Receipt um eine unabhängige
operationsspezifische Absicht. Zunächst implementieren wir nur den
portablen Codec; der native Erzeugungs- und Recoverypfad folgt separat.

![Schema 2: gemeinsamer Receipt-Kopf, Save- oder Restore-Absicht und CRC](figures/d1-activation-receipt-v2.svg)

Das Wire-Format umfasst **384 Byte**: 316 Byte gemeinsamer Kopf
(DMSR, Versionsbyte 2, Operation, drei Leaves, Verzeichnis-ID,
O/S-Fingerabdrücke), 64 Byte genau einer Absicht und 4 Byte CRC-32 über
alle ersten 380 Byte. Die bisherigen 320-Byte-Belege behalten ihren
eigenen Codec; beide Decoder verweigern die jeweils andere Version.
Keine Rekonstruktion eines fehlenden Schema-2-Intents aus Schema 1.

Bei Save werden sechzehn Little-Endian-Wörter gespeichert: Gruppenmaske,
Leben, Energie, Schilde, Primär-/Sekundärbesitz, Inventar, Vulcan- und
fünf Sekundärmengen, Cloak-/Invulnerability-Modus und Laserlevel.
Nicht angeforderte Wörter sind auf Platte exakt null. Gruppenmasken
und Wertebereiche sind mit der unabhängigen Edit-Prüfung gemeinsam
genutzt; signed-32-Bit-Werte werden ohne hostabhängigen Signed-Cast
dekodiert. O und S müssen gleich lang sein. Die Form ist noch keine
inhaltliche Freigabe: aktive Waffen, unveränderte Bits und Effektzeit
müssen weiterhin am Original geprüft werden, ebenso alle tatsächlich
veränderten und unveränderten Bytes und Ressourcen.

Bei Restore speichert die Absicht die 12-Byte-Elternverzeichnis-ID und
52 Byte des tatsächlich ausgewählten Quellen-Fingerabdrucks
(Volume/Index, 64-Bit-Länge, SHA-256). Quelle und Elternverzeichnis
liegen auf demselben Volume, das vom O/S-Volume abweichen darf.
Die Quelle muss physisch von O/S und beiden Verzeichnissen verschieden
sein; Größe und Hash müssen mit S übereinstimmen. Ein anderes Objekt
mit gleichen Bytes ergibt damit einen anderen Beleg. Kein Pfad wird
gespeichert; bei späterer Auswahl eines Locators muss die native
Recovery die belegte Quellen- und Eltern-ID am gehaltenen Handle
bestätigen. Hashgleichheit ist kein Ersatz für den exakten Streamvergleich.

**Lokale Tests:** 7059/7059 neue Schema-2-Codec-/Intent-Prüfungen
(GCC 14.2, C89/UBSan), einschließlich aller 768 Verkürzungen und
6144 Einzelbitfehler beider Varianten, unabhängiger CRC-Nibble-Tabelle
mit bekanntem Prüfvorgabewert, 32 Gruppenmasken, korrekt neu versiegelter
ungültiger Felder, Alias-, Bereichs- und Kanonizitätsfälle sowie Prüfung
des dekodierten Intents an synthetischen Streams. 2922/2922 bisherige
Receipt-, 53/53 Edit-/Kopier-, 1558/1558 Recovery- und 16034/16034
Archivmodellprüfungen grün.

**CI (Code-Commit `868b1ead32ae80d6f264349c1afb556f99899885`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50070043098)
GCC/Linux 7059/7059 Schema-2- und 2922/2922 Schema-1-Codecprüfungen;
MSVC/x86 7056/7056 bzw. 2921/2921 (LP64-spezifische
Hostwortgrenzen entfallen). Beide 53/53 Edit-/Kopier-, 332/332
Struktur-, 1558/1558 Recovery- und 16034/16034 Archivprüfungen.
Linux 106/106 und Windows 89/89 Lesekontextprüfungen. Windows
403/403 Aktivierungs-Fähigkeitstests und die bestehende native
Schema-1-Matrix 40/40 Paar-, 43/43 Save-, 34/34 Restore-Fälle.
[Experimenteller Open-Watcom/x86-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50070043064)
grün; kein nativer Schema-2-Persistenztest.
Keine privaten Referenztests oder Originalspielausführung.

Der Codec allein belegt keine historische Authentizität und keine
Objektstabilität. Erst ein nativer Vorbereitungsadapter kann die
unabhängige Nutzerauswahl vor dem Plan/Kopieren übernehmen, den
vollständig geprüften Schema-2-Beleg exklusiv ablegen und auf demselben
Handle flushen/zurücklesen, vor dem ersten Rename. Die bisherige
Discovery, Bestätigung und Archivierung erkennen Schema 2 nicht als
gültigen Schema-1-Beleg. Stromausfall, manipulierte Belege, vollständige
Verzeichnisverankerung, historische Ressourcenidentität,
Produktionsintegration und Schreibfreigabe bleiben offen.

**Reproduktion:** [PR #207](https://github.com/ixylon88/DescentMaster-Revival/pull/207),
[Wire-Spezifikation](../file-formats/D1_ACTIVATION_RECEIPT_V2.md),
[Codec](../../modern/platform/dms_activation_receipt.c),
[gemeinsame Bereichsprüfung](../../modern/core/dms_d1_edit_intent_internal.h),
[Tests](../../modern/tests/test_activation_receipt_v2.c),
[CI](../../.github/workflows/modern-win32.yml).

## PR #208 – Native Ablage des Schema-2-Receipts vor jeder Rotation

Der portable Receipt-Codec aus #207 wird in einen getrennten
Win32-Vorbereitungsadapter eingebunden. Dieser erhält Originalslot,
Rotationsbackup-Leaf, **bereits vorhandene Stage**, Spielverzeichnis
und unabhängige Save-Absicht beziehungsweise ausgewählte Restore-Quelle.
Er prüft die ursprüngliche Absicht nicht durch Rückrechnung aus S.
Save-Werte werden vor jedem Streamzugriff kopiert, bei Restore
Quellpfad, Elternverzeichnis und voller Quellen-Fingerabdruck vor der
Kandidatenprüfung gebunden. Der Aufrufer muss die Auswahl unabhängig
vor der ursprünglichen Planung/Kopie erfasst haben; eine durchgehende
Bindung vom früheren Stage-Schreibhandle oder dessen Flush bis hierhin
wird noch nicht verwirklicht.

![Native Receipt-Vorbereitung in einem gehaltenen Lesekontext](figures/d1-activation-prepare-v2.svg)

Die kanonischen Leaves werden mit dem bestehenden Codec-Vertrag
geprüft, einschließlich getrenntem Verbot des reservierten
DMSRCV.BIN-Namens. Original und Stage sind physisch eigenständige
gehaltene Objekte; das Rotationsbackup muss wirklich fehlen. Ein
vorhandener oder nicht beobachtbarer aktiver Receipt sperrt früh.
Der reservierte Name wird **nicht** als fehlender Stream im Lesekontext
gecached; dessen CREATE_NEW ist ein eigener exklusiver Namensvorgang.
Die bisherige strikte Öffnungsart und maximal 12/13 Bindungen werden
wiederverwendet. Ein besetzter Backup-Leaf wird nicht gehasht.

In demselben Kontext prüfen wir beide DGSS-Kandidaten samt Ressourcen
und die unabhängige vollständige Bytebeziehung. Nur bei passender
Beziehung wird Schema 2 kodiert. Vor der Ablage folgen erneute volle
Fingerabdrücke der gehaltenen O/S und ggf. B und der Checkpoint aller
Ressourcen-, Metadaten-, Verzeichnis- und Absenzbindungen.

Die **einzige Schreiboperation** betrifft DMSRCV.BIN:
CREATE_NEW mit Sharing null, vollständige 384-Byte-Schreibung,
FlushFileBuffers, Seek auf null, Rücklesen bis maximal 385 Byte mit
exakt 384 Byte, Bytevergleich, Dekodierung und kanonische Rekodierung.
Der aktive Name wird am originalen Receipt-Schreibhandle mittels
Metadatenhandle auf dieselbe gewöhnliche Einzel-Link-Datei geprüft.
Der Writer bleibt beim erneuten Scope-Check und Finish geöffnet und
wird danach geschlossen. Konkurrenz am Receipt-Namen darf nie ein
vorhandenes Objekt überschreiben. Eine angelegte Datei bleibt auch
bei nachfolgenden Fehlern als gesperrtes Artefakt erhalten.
Kein Rename, keine Änderung der Stage, des Originals, der Quelle
oder der Ressourcen. INCOMPLETE (7) hat weiterhin pending 3/3 und
liefert **keine** Aktivierungsberechtigung.

**Lokale Tests:** GCC 14.2/C89/UBSan, 2922/2922 Schema-1- und
7059/7059 Schema-2-Codecprüfungen, 1558/1558 Recovery-Modell,
16034/16034 Archivmodellprüfungen. Python-Syntax geprüft.
Native Testmatrix in CI: Python-orakelte 384-Byte-Inhalte aus realen
Datei-IDs, hashlib und zlib, unveränderte Datei-IDs/Bytes,
alle Save- und Restore-Varianten, Negativfälle und
zwei konkurrierende Vorbereitungsprozesse. Kein Test echter
Geräte-/Flushfehler, Mid-Write-Kill oder Stromausfall. Native CI
jetzt ausgeführt, keine privaten Originaldaten oder Spielausführung.

**CI (Code-Commit `cb5275bbb5ef5b013776203aeb32524abb79398a`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50073230032)
GCC/Linux und MSVC/x86 grün. Native Vorbereitung **84/84
Beobachtungen**: 13 INCOMPLETE mit bytegenau oracle-geprüften Receipts,
13 Sperren bei erneuter Anlage, 13 Legacy-Reader-Sperren für V2,
1 abgewehrter konkurrierender Prozess, 42 direkte Sperren und
2 CLI-Argumentablehnungen. 405/405 native Aktivierungs-Fähigkeitstests
(2 neu: fehlende unabhängige Anforderung); alte Matrix 40/40 Paar-,
43/43 Save- und 34/34 Restore-Fälle. Beide Plattformen 53/53
Edit-/Kopier-, 332/332 Struktur-, 1558/1558 Recovery- und
16034/16034 Archivprüfungen; Linux 106/106 und Windows 89/89
Scope-Prüfungen. Codec V1/V2 Linux 2922/7059, Windows 2921/7056
(Hostwortgrenzfälle entfallen).
[Experimenteller Open-Watcom/x86-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50073230164)
grün, ohne neue native Win32-Diagnostik.

Die Schema-1-Discovery verweigert den neuen Beleg weiterhin;
Schema-aware Discovery, Recovery-Bestätigung, Archivierung und
Rotation auf gehaltenen Schreib-/DELETE-Handles bleiben separat
offen. Keine Aussage zur dauerhaften Verzeichnisreihenfolge oder
historischen Identität. Die Produktions-UI bleibt unverändert.

**Reproduktion:** [PR #208](https://github.com/ixylon88/DescentMaster-Revival/pull/208),
[Vorbereitungs-Vertrag](../file-formats/D1_ACTIVATION_PREPARE_V2.md),
[nativer Adapter](../../modern/platform/dms_recovery_binding_win32.c),
[Testtreiber](../../modern/tools/verify_d1_prepare_receipt_v2.py)
und [CI](../../.github/workflows/modern-win32.yml).

## PR #209 – Lesende Recovery mit gespeicherter Schema-2-Absicht

![Schema-2-Recovery: erneute Prüfung der gespeicherten Absicht](figures/d1-recovery-receipt-v2.svg)

Das O/S-Paar war in PR #204 bereits an seine tatsächlichen
Datei-IDs, Längen und Hashes gebunden; Schema 2 enthält zusätzlich
die unabhängige Absicht. Nun liest ein expliziter Schema-2-Reader
den vollständigen 384-Byte-Beleg. In allen drei bekannten
Namenszuständen (O im Slot, O im Backup bei leerem Slot, S im Slot)
werden dieselben physischen Objekte und Spielressourcen geprüft.

Bei Save wird die gespeicherte Änderungsabsicht erneut auf dem
Original ausgewertet und der gesamte Stage byteweise verglichen.
Bei Restore muss eine explizit ausgewählte Quelle dem gespeicherten
Parent- und Objektfingerabdruck entsprechen: Verzeichnis-ID,
Datei-ID, 64-Bit-Länge und SHA-256. Eine byteidentische Kopie mit
neuer Datei-ID wird abgelehnt; ein umbenannter Leaf desselben
Objekts im selben Parent ist möglich. Erst danach folgt der
unabhängige vollständige Kopiervergleich. Die Prüfung wiederholt
Receipt, Rollen, Objektfingerabdrücke und beobachtete Bindungen
innerhalb desselben Lesekontexts.

Kein Fallback auf V1, keine V2-Bestätigung oder Archivierung.
Ein CRC-korrekt neu geschriebener Beleg ist kein kryptographischer
Herkunftsnachweis. Auch bei Erfolg bleibt INCOMPLETE (pending 3/3):
keine Schreibfreigabe oder Rotation, kein neuer Produktions-UI-Pfad.

**Lokal:** GCC, striktes C89 mit UBSan, 2332/2332 Review- und
16038/16038 Archivprüfungen, V1/V2-Codecs 2922/7059 ohne Fehler;
Python-Syntax geprüft.

**CI (Code-Commit `1adfa4652d49d9cc5707e4e0663e590972c68d74`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50079128930)
GCC/Linux und MSVC/x86 grün. Native Schema-2-Recovery **89/89
Beobachtungen**: 24 Save INCOMPLETE, 6 Restore INCOMPLETE, 1
Restore INCOMPLETE mit umbenannter Quelle im identischen Parent,
31 Legacy-Reader-Sperren, 27 direkte Sperren. Beide Hosts
2332/2332 Review-, 16038/16038 Archiv-, 53/53 Edit-/Kopier- und
332/332 Strukturprüfungen. V1/V2 Codec Linux 2922/7059, Windows
2921/7056 (Wide-Host-Grenzfälle entfallen); Scope Linux 106/106,
Windows 89/89. Win32 405/405 Aktivierungs-Fähigkeitstests,
40/40 bisherige Paar-, 43/43 Save-, 34/34 Restore- und 84/84
Schema-2-Vorbereitungsbeobachtungen.
[Experimenteller Open-Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50079129088)
grün, ohne neue native Diagnose. Erste MSVC-/WX-Prüfung beanstandete
eine möglicherweise uninitialisierte lokale Struktur; explizite
Initialisierung vor Wiederholung behob die Warnung.
Keine privaten Spielstände und kein Originalspieltest in diesem Schritt.

**Reproduktion:** [PR #209](https://github.com/ixylon88/DescentMaster-Revival/pull/209),
[Formatvertrag](../file-formats/D1_RECOVERY_RECEIPT_V2.md),
[Adapter](../../modern/platform/dms_recovery_binding_win32.c),
[Testtreiber](../../modern/tools/verify_d1_bound_recovery_v2.py).

## PR #210 – Explizite Recovery-Bestätigung für Schema 2

![Zwei getrennte Recovery-Beobachtungen mit ausdrücklicher Entscheidung](figures/d1-recovery-confirm-v2.svg)

#209 hat die unabhängige gespeicherte Absicht im selben Lesekontext
nachvollzogen. Jetzt wird die überprüfte Lücke (Original im Backup,
Slot leer, Stage noch vorhanden) erst als nicht persistenter
Snapshot angeboten. Die Dateihandles werden vor der Entscheidung
geschlossen. Bei Abbruch oder fehlendem Angebot werden keine neuen
Dateien geöffnet. Eine ausdrückliche Rückführungsentscheidung startet
einen vollständig neuen gebundenen Lesekontext.

Die 384 Receipt-Bytes, Receipt-/Verzeichnis-IDs und die vollständigen
O/S-Fingerabdrücke müssen übereinstimmen. Zusätzlich wird die Identität
des Spielverzeichnisses verglichen; bis zu 13 Bindungen einschließlich
fehlender Ressourcenpfade werden mit Identität, Größe, Erstellungs-
und Änderungszeit, Linkzahl und Attributen gespeichert. Die Restore-
Quelle wird wieder an die gespeicherte Absicht gebunden; ihr Pfad
muss dem angebotenen Snapshot entsprechen. Eine bei der zweiten
Prüfung gültige, aber gegenüber der Vorschau ausgewechselte Ressource
führt somit ebenfalls zu STALE. Alle Ressourcenprüfungen werden neu
durchgeführt; HOG/PIG werden nicht zusätzlich vollständig gehasht.

Das Angebot wird unabhängig vom Ergebnis verbraucht; keine zweite
Bestätigung mit demselben Snapshot. MATCHED bedeutet nur, dass die
beobachteten Belege unverändert waren; pending 3/3 bleibt bestehen.
Keine Rotation, Archivierung, UI-Integration oder Schreibfreigabe,
kein Handle-Lease nach Rückkehr. Eine Ressourcenänderung unter
identischen beobachteten Metadaten, die alle gelesenen Prüfungen
übersteht, wird dadurch nicht ausgeschlossen. Historische Herkunft,
vollständige Verzeichnisverankerung und Stromausfall bleiben offen.

**Lokal:** GCC 14.2/C89/UBSan: 332/332 Struktur-, 106/106 Scope-,
2332/2332 Recovery-Review- und 16038/16038 Archivprüfungen.
Python-Syntax geprüft.

**CI (Code-Commit `c856fac96cec55c9365bcc3fab0a2a9f97118cd1`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50083542566)
GCC/Linux und MSVC/x86 grün. Native Bestätigung **49/49
Beobachtungen**: 8 Save MATCHED, 3 Restore MATCHED, 1 Restore MATCHED
mit maximalem Scope (13 Bindungen), 2 CANCELLED, 10 UNAVAILABLE,
25 STALE. Bei jedem Versuch bestanden auch die Prüfungen auf
unveränderte Bytes/Datei-IDs und auf Verbrauch des Angebots.
407/407 native Aktivierungs-Fähigkeitstests (2 neue No-I/O-Fälle),
89/89 V2-Recovery und 84/84 V2-Vorbereitung sowie 40/40 bisherige
Paar-, 43/43 Save- und 34/34 Restore-Beobachtungen. Beide Hosts:
332/332 Struktur, 53/53 Edit/Kopie, 2332/2332 Review,
16038/16038 Archiv. Scope Linux 106/106, Windows 89/89;
V1/V2 Codec Linux 2922/7059, Windows 2921/7056 (Wide-Host-Fälle
entfallen). [Experimenteller Open-Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50083542489)
grün, ohne Ausführung der neuen modernen Diagnose.
Die erste MSVC-/WX-Prüfung beanstandete eine möglicherweise
uninitialisierte Spielverzeichnis-ID, behoben durch explizite
Initialisierung vor erfolgreicher Wiederholung.
Keine privaten Originaldaten oder Spielausführung.

**Reproduktion:** [PR #210](https://github.com/ixylon88/DescentMaster-Revival/pull/210),
[Formatvertrag](../file-formats/D1_RECOVERY_CONFIRM_V2.md),
[Adapter](../../modern/platform/dms_recovery_binding_win32.c),
[Scope](../../modern/platform/dms_read_scope.c),
[Testtreiber](../../modern/tools/verify_d1_confirm_recovery_v2.py).

## PR #212 – Explizites Schema-2-Archivangebot für Endzustände

![Zwei Endzustände und erneute Überprüfung des ausgewählten Archivziels](figures/d1-recovery-archive-v2.svg)

Eine Rückführung aus der Lücke und das Ablegen des abgeschlossenen
Receipts sind unterschiedliche Entscheidungen. Nur O im Slot mit
S am Stage und fehlendem Backup oder S im Slot mit O am Backup und
fehlendem Stage ergeben ein Archivangebot. In beiden Fällen muss der
gespeicherte Save- beziehungsweise Restore-Vertrag erneut unabhängig
mit den gehaltenen Streams übereinstimmen. Der portable gemeinsame
Archivalgorithmus aus PR #202 erhält explizite Schema-2-Einstiegspunkte:
kein Schema-Fallback, kein implizites Archivieren. Das Archivziel liegt
im selben Save-Verzeichnis und hat eine ausdrücklich gewählte Nummer
0000–9999. Die Abwesenheit wird mittels Metadaten beobachtet und nach
Scope-Finish erneut überprüft; das ist keine Reservierung. Auch ein
Verzeichnis oder unbekannter Zugriffszustand sperrt das Ziel.

Die zeitliche Trennung entspricht PR #210: Nach dem gezeigten Angebot
werden alle Handles freigegeben. Nur die passende gewählte Disposition
führt zu frischer Prüfung: sämtliche Receipt-Bytes, Objektidentitäten,
Fingerprints und die Ressourcen-/Quellbindungen sowie das ausgewählte
Archivziel müssen übereinstimmen. Abbruch, falsche Auswahl und ein
fehlendes Angebot lösen keine erneute I/O aus. Ein inzwischen belegtes
Ziel wird niemals durch eine andere Nummer ersetzt. ACCEPT_ORIGINAL
und ACCEPT_STAGE sind native, voneinander getrennte Bestätigungen;
MATCHED ist weiter eine *lesende* Beobachtung (INCOMPLETE, pending 3/3),
kein Move. Die eigentliche handle-gebundene Umbenennung ohne
Überschreiben mit anschließender Überprüfung bleibt der nächste
eigenständige Arbeitsschritt. Keine neue Editor-Schreibfreigabe.

**Reproduktion:** [PR #212](https://github.com/ixylon88/DescentMaster-Revival/pull/212),
[Format-/Vertragsdokument](../file-formats/D1_RECOVERY_ARCHIVE_V2.md),
[C89-Modell](../../modern/platform/dms_recovery_archive.c),
[Win32-Beobachtung](../../modern/platform/dms_recovery_binding_win32.c),
[Modelltest](../../modern/tests/test_recovery_archive.c) und
[synthetischer nativer Testtreiber](../../modern/tools/verify_d1_confirm_recovery_v2.py)
mit `--archive`. Lokal GCC/Linux C89 mit UBSan **22122/22122 Archivprüfungen**,
2332/2332 Reviewprüfungen, Python-Syntax und SVG-XML geprüft.

**CI (Code-Commit `f3821434a359cdf831a04d39549af758f2ff11b5`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50092276191)
GCC/Linux und MSVC/x86 grün. **66/66 native Archivbestätigungen**:
16 Save, 6 Restore, 2 Restore mit maximalem Scope und 2 obere
Archivnummern MATCHED; 2 CANCELLED, 16 UNAVAILABLE, 22 STALE.
Alle Prüfungen auf unveränderte Daten/Datei-IDs/Verzeichnisexistenz
und verbrauchtes Angebot bestanden. MSVC 22122/22122 Archiv,
2332/2332 Review, 409/409 native Aktivierungs-Fähigkeitstests;
49/49 bisherige Gap-Bestätigungen, 89/89 V2-Recovery und
84/84 V2-Vorbereitung.
[Legacy Open-Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50092276455)
grün (ohne moderne native V2-Archivdiagnose).
Keine privaten Referenzdaten oder Originalspielausführung in diesem Schritt.

## PR #213 – Handle-gebundene Schema-2-Archivierung

![Receipt-only Rename mit gehaltenen und abschließend geprüften Bindungen](figures/d1-recovery-archive-move-v2.svg)

Die Bestätigung aus PR #212 bleibt rein lesend. Neu ist der
separate Ausführungspfad, der das gezeigte Angebot verbraucht und
in einem frischen strikten Scope erneut überprüft. Nur der aktive
Receipt wird von der ersten Datenöffnung an exklusiv mit DELETE-Recht
erworben; Original, Stage, Ressourcen und Restore-Quelle bleiben
lesend gehalten. Der Scope hat weiterhin höchstens 12/13 Bindungen.
Nach erneuter vollständiger *bisher implementierter* unabhängiger
Paar-/Intent- und Evidenzprüfung und passender ausdrücklicher Auswahl
erlaubt der Handoff keine neuen Pfadöffnungen mehr. Ein einzelner
No-Replace-Rename bewegt ausschließlich den Receipt an den fest
ausgewählten Archiv-Leaf. Die frühere relative Win32-Fähigkeitsprobe
(PR #198) wurde verweigert; daher von Anfang an absoluter Zielpfad,
gehaltene Verzeichnis-ID und Vor-/Nachkontrolle, kein Fallback.
Die Garantie erstreckt sich nicht auf die gesamte Auflösung der
Vorfahren. Original, Stage und Backup werden weder bewegt noch gelöscht.

Nach erfolgreichem Native-Call liest derselbe gehaltene Receipt-Stream
seine 384 Bytes erneut, ohne erneute Datenöffnung am Ziel. Auch
Original/Stage und gegebenenfalls die Restore-Quelle werden erneut
vollständig gehasht. Der Scope überprüft die Identität am tatsächlichen
Archivnamen, die Abwesenheit von DMSRCV.BIN und alle unveränderten
Pfadbindungen bis zum Schließen. Lediglich beim kontrolliert bewegten
Receipt ist wie zuvor die Windows-Tunneling-Ausnahme für die
Erstellungszeit zulässig; keine Lockerung für die anderen Dateien.
Nur bei vollständigem Endbefund lautet das separate Ergebnis COMPLETED.
Eine zwischenzeitliche Belegung des Ziels wird nicht überschrieben;
ein neu belegter aktiver Leaf nach erfolgreichem Move verhindert den
Abschluss. REFUSED/UNVERIFIED bedeuten keinen automatischen Retry
und keine Rückabwicklung. Die tatsächliche Spielzustandsvalidierung
bleibt INCOMPLETE (pending 3/3), keine produktive Schreibfreigabe,
keine Aussage zur Stromausfallpersistenz.

**Reproduktion:** [PR #213](https://github.com/ixylon88/DescentMaster-Revival/pull/213),
[Format-/Vertragsdokument](../file-formats/D1_RECOVERY_ARCHIVE_MOVE_V2.md),
[Win32-Bindung](../../modern/platform/dms_recovery_binding_win32.c),
[gemeinsamer Rename-Helper](../../modern/platform/dms_rename_win32.c),
[Scope](../../modern/platform/dms_read_scope.c),
[synthetische Scope-Probe](../../modern/tests/test_activation_win32.c),
[End-to-End-Treiber](../../modern/tools/verify_d1_confirm_recovery_v2.py)
mit `--execute-archive`. Lokal GCC 14.2 C89 mit UBSan:
332/332 Struktur, 111/111 Scope, 22122/22122 Archivmodell,
2332/2332 Review. Python-Syntax und SVG-XML geprüft.

**CI (Code-Commit `c442799101b3297677d2f4f196e43c3871971831`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50100463348)
GCC/Linux und MSVC/x86 grün. **70/70 native Archiv-Ausführungsfälle**:
16 Save, 6 Restore, 2 Restore mit maximalem Scope und 2 obere
Archivnummern COMPLETED, insgesamt **26 echte Receipt-Renames**.
2 CANCELLED, 16 UNAVAILABLE, 26 STALE: 44 ohne Move-Versuch.
Alle ID-/Byte- und Verzeichnisvergleichsprüfungen bestanden.
501/501 native Handle-Fähigkeitstests (92 zusätzlich zu PR #212),
einschließlich fünf gezielter Scope-Fälle: normale Archivierung,
späte Kollision (Fehler 183), neuer aktiver bzw. zuvor fehlender
Leaf und versuchte neue Pfadöffnung. MSVC 93/93 Scope, Linux 111/111;
22122/22122 Archivmodell, 2332/2332 Review, 84/84 V2-Vorbereitung,
89/89 Recovery, 49/49 Gap-Bestätigung, 66/66 lesende Archivbestätigung.
[Legacy Open-Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50100463442)
grün (ohne native V2-Archivdiagnose). Der erste
[CI-Versuch](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50100040702)
scheiterte an einer MSVC-/WX-Warnung zur möglicherweise
uninitialisierten Stream-Access-Referenz; explizite Initialisierung
behob die Warnung. Keine privaten Referenzdaten oder Originalspielausführung.

## PR #214 – Handle-gebundene Schema-2-Rückführung

![Rückführung aus der Rotationslücke: Original bewegt, Stage und Receipt unverändert](figures/d1-recovery-return-v2.svg)

Der einzige zulässige Ausgangszustand für die Rückführung lautet
(Slot fehlt, Backup = Original, Stage = Stage). Das explizit
bestätigte Angebot wird verbraucht und die persistierte Absicht,
Paarprüfung, Quellen- und Ressourcenevidenz werden frisch geprüft.
Der gemeinsame Scope aus PR #213 erwirbt diesmal ausschließlich das
Original im Backup mit DELETE und Sharing null; der Receipt,
Stage und die abhängigen Ressourcen bleiben lesend gehalten.
Die vorgezeigte Receipt-Identität und seine tatsächlichen 384 Bytes
werden vor Zugriff auf die gespeicherten Spielstandnamen verglichen.

Nach Handoff sind keine neuen Datenpfadöffnungen zulässig. Genau ein
No-Replace-Rename führt den gehaltenen Backup-Handle zum fehlenden
Slot. Kein Überschreiben, Kopieren, Retry oder Fallback. Der Endbefund
liest die gehaltenen Streams erneut, bindet die Original-ID an den
tatsächlichen Slot und prüft den vacierten Backup-Leaf auf Abwesenheit
sowie alle anderen Bindungen unverändert. Anders als beim Archiv-Move
ist das Ziel ein explizit im Cache als fehlend gebundener Leaf; dessen
Abwesenheitsprüfung wird beim Finish auf den alten Backup-Namen
übertragen. Die Windows-Tunneling-Ausnahme gilt ausschließlich für
die Erstellungszeit des kontrolliert bewegten Originals.

Das C89-Modell fordert exakt (Original, fehlt, Stage) und denselben
Receipt. Ein Erfolgscode der Windows-API allein genügt nicht für
COMPLETED; ein neuer Backup- oder anderer zuvor fehlender Leaf
verhindert den bestätigten Abschluss. Auch bei erfolgreicher Rückführung
bleiben Stage und aktiver Receipt erhalten. Ihre eventuelle Archivierung
ist eine gesonderte, später zu bestätigende Entscheidung. Die Grenzen
(drei ausstehende Spielzustandsprüfungen, keine vollständige
Vorfahrenverankerung, kein vollständiger Ressourcenhash, keine
Stromausfallgarantie) bleiben unverändert.

**Reproduktion:** [PR #214](https://github.com/ixylon88/DescentMaster-Revival/pull/214),
[Vertrag](../file-formats/D1_RECOVERY_RETURN_V2.md),
[C89-Modell](../../modern/platform/dms_recovery_review.c),
[Win32-Bindung](../../modern/platform/dms_recovery_binding_win32.c),
[Scope](../../modern/platform/dms_read_scope.c),
[Native Tests](../../modern/tests/test_activation_win32.c),
[Python-Treiber](../../modern/tools/verify_d1_confirm_recovery_v2.py)
mit `--execute-return`. Lokal GCC 14.2 C89/UBSan:
332/332 Struktur, 111/111 Scope, 22122/22122 Archivmodell,
2842/2842 Review/Rückführung. Python-Syntax und SVG-XML geprüft.
**CI (Code-Commit `b7bfdb18af5e94a606586760648e3b7faae42e95`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50103992848)
GCC/Linux und MSVC/x86 grün. **53/53 native Rückführungsfälle**:
8 Save, 3 Restore, 1 Restore mit maximalem Scope sowie je 1
kompatibler lesender Receipt-/Stage-Handle COMPLETED, insgesamt
**14 echte Backup-zu-Slot-Renames**. 2 CANCELLED, 10 UNAVAILABLE,
27 STALE (39 ohne Move-Versuch). Alle Verzeichnis-, Byte- und
Datei-ID-Vergleiche bestanden. 613/613 native Handle-Fähigkeitsprüfungen
(112 mehr als #213), 93/93 nativer MSVC-Scope, 2842/2842 Review,
22122/22122 Archivmodell. V2-Vorbereitung 84/84, Recovery 89/89,
lesende Gap-Bestätigung 49/49, lesende Archivbestätigung 66/66,
Archiv-Ausführung 70/70 erneut bestanden.
[Legacy Open-Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50103992757)
grün (ohne native V2-Ausführung). Keine privaten Referenzdaten oder
Originalspielausführung.

## PR #219 – Durchgehende Schema-2-Stage- und Receipt-Vorbereitung

![Durchgehende Stage- und Receipt-Vorbereitung mit einem gehaltenen Scope](figures/d1-continuous-prepare-v2.svg)

Bislang waren die versiegelte Stage-Erzeugung aus PR #197 und die
Receipt-Erzeugung aus PR #208 getrennte Abläufe. Jetzt gibt es einen
zusätzlichen experimentellen Win32-Pfad, der beide Operationen in genau
einem strikten Scope verbindet. Die bisherige Receipt-Prüfung einer
bereits vorhandenen Stage bleibt erhalten. Der neue Pfad erhält
einen unabhängig übergebenen Save-Intent mit höchstens 64 Byte-Tripeln
oder den ausgewählten Restore-Quellpfad. Er erzeugt keinen eigenen
Produktionsplan, sondern übernimmt eine eingefrorene Kopie des Plans.

Vor jeglicher Dateierzeugung: ausgewählte Verzeichnisse binden,
Original und bei Restore die unabhängige Quelldatei halten und
fingerprinten, Rotation-Backup, Stage-Ziel und aktiven Receipt auf
Abwesenheit prüfen. Die Save-Vorprüfung validiert Eingabe und Plan,
die Restore-Vorprüfung validiert Original und tatsächliche Quelle
in ihren jeweiligen Missionskontexten. Erst wenn die bisher
implementierten Prüfungen und alle Scope-Bindungen bestehen, wird der
designierte neue .tmp-Leaf exklusiv via CREATE_NEW erzeugt.

Der bereits vorhandene 4096-Byte-Kopiermechanismus wird gemeinsam
verwendet, für Restore ohne Patch. Seal führt Flush/Commit und
Rückpositionierung desselben Stage-Streams aus. Es folgt die
unabhängige Validierung des tatsächlich geschriebenen Spielstands
einschließlich vollständigem Bytevergleich, Objektfingerprints und
Ressourcenbindungen. Anschließend wird derselbe kanonische 384-Byte-
Receipt aus PR #208 ausschließlich neu erzeugt und zurückgelesen.
Der Stage-Schreibhandle bleibt auch während dieser Receipt-Prüfung
offen; kein zwischenzeitliches Schließen und Wiederöffnen. Der Scope
darf keine DELETE-Handles, Rename-Handoffs oder Recovery-Angebote
ausgeben. Die 12/13-Bindungsgrenze bleibt bestehen.

Zwei CREATE_NEW-Operationen sind keine atomare Transaktion: Eine
Unterbrechung kann eine nicht zu aktivierende Stage ohne Receipt oder
einen unvollständigen Receipt hinterlassen. Das wird nicht automatisch
bereinigt oder überschrieben. Eine bytekorrekte, aber semantisch
ungültige Stage wird ohne Receipt zurückgelassen. Slot und Backup
werden nicht bewegt. Auch ein kompletter Receipt verbleibt bei
INCOMPLETE (3/3); keine Produktions-Schreibfreigabe, keine Zusage
über historische Identität, vollständige Vorfahrenbindung oder
Stromausfallpersistenz.

**Reproduktion:** [PR #219](https://github.com/ixylon88/DescentMaster-Revival/pull/219),
[Vertragsdokument](../file-formats/D1_CONTINUOUS_PREPARE_V2.md),
[Win32-Bindung](../../modern/platform/dms_recovery_binding_win32.c),
[Scope](../../modern/platform/dms_read_scope.c),
[Native Scope-Tests](../../modern/tests/test_read_scope.c),
[Python-Treiber](../../modern/tools/verify_d1_prepare_receipt_v2.py)
mit `--create`. Lokal GCC 14.2 C89/UBSan: 332/332 Struktur,
112/112 Linux-Scope, 2842/2842 Review und 22122/22122 Archivmodell.
Bisherige Stage-Matrix, 33 Review-Differenzen und 27 Paarbeobachtungen
bestanden. Python-Syntax und SVG-XML geprüft.
**CI (Code-Commit `057435eb0de71200653a60e4f4ea0cb97ffe6c93`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50111737266)
GCC/Linux und MSVC/x86 grün. **74/74 native Beobachtungen**:
9 Save- und 4 Restore-Vorbereitungen, 13 Wiederholungs-Holds,
13 frische V2-Recovery-Beobachtungen, 1 konkurrierender Prozess
gehalten, 31 Holds vor Dateierzeugung, 1 quarantänisierte Stage
ohne Receipt, 2 CLI-Argument-Holds. Alle 13 tatsächlich erzeugten
Stage-/Receipt-Paare stimmen mit dem unabhängigen Byte-Orakel
überein; Vorbestands-, Pfad- und Datei-ID-Vergleiche bestanden.
111/111 MSVC-Scope-Prüfungen (18 zusätzlich zu #214), 615/615
native Handle-Fähigkeitsprüfungen, 2842/2842 Review und 22122/22122
Archivmodell. Frühere V2-Vorbereitung 84/84, Recovery 89/89,
Gap-Bestätigung 49/49, Archivbestätigung 66/66, Archiv-Ausführung
70/70 und Rückführung 53/53 erneut bestanden.
[Legacy Open-Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50111737255)
grün (ohne native V2-Ausführung). Keine privaten Referenzdaten
oder Originalspielausführung.

## Experimentelle Aktivierung: zwei gehaltene Vorwärts-Moves (PR #220)

Der bisherige kontinuierliche Vorbereitungspfad bleibt unverändert
verfügbar. Nur der explizit gewählte experimentelle Aktivierungspfad
beansprucht von Anfang an DELETE-Rechte für Original und neu
erzeugte Stage, jeweils mit exklusiver Freigabe. Die übrigen
Ressourcen und bei Restore die unabhängige Quelle bleiben lesend
gebunden. Erst nach vollständiger integrierter Paar-, Absichts- und
Evidenzprüfung, exklusiver Stage-/Receipt-Erzeugung und kanonischer
Receipt-Rücklesung erfolgt der Handoff der beiden gehaltenen Streams.
Weitere Pfadakquisitionen sind danach gesperrt.

Der Scope überprüft die drei tatsächlich zulässigen Layouts, ohne
Datenstreams erneut zu öffnen. Die alten Cache-Schlüssel behalten die
Objektbedeutung; der fehlende Backup-Leaf wird in der Lücke auf den
fehlenden Slot, danach auf den fehlenden Stage-Leaf abgebildet.
Vor jeder Bewegung werden sämtliche Bindungen, Verzeichnis-IDs,
Receipt-Bytes und die vollständigen Fingerprints von Original, Stage
und ggf. Restore-Quelle erneut geprüft. Der jeweilige native Rename
ist absolut, handle-gebunden und ohne Ersetzung. Auch nach dem
zweiten Move werden Ist-Layout, Daten und Receipt beobachtet.

![Drei zulässige Layouts der gehaltenen Aktivierung](figures/d1-activation-rotate-v2.svg)

Der neue Modellpfad hat höchstens zwei Vorwärtsversuche und bewusst
keine automatische Rückführung: Schlägt der zweite Move fehl, bleibt
das Original im Backup, sofern das tatsächliche Lückenlayout
bestätigt ist. Unklare Befunde bleiben HOLD. Der separate Recovery-
Pfad aus PR #214 darf eine Rückführung nur nach frischer Prüfung und
expliziter Bestätigung ausführen. Der Receipt bleibt unverändert;
keine automatische Archivierung. Status 11 bezeichnet ausschließlich
den beobachteten terminalen Zustand, nicht die Produktionsfreigabe
(Pending weiter 3/3). Die vier Dateioperationen sind keine atomare
Transaktion; Stromausfallpersistenz, vollständige Vorfahrenbindung,
Ressourcenidentität und Legacy-Grenzen bleiben offen.

**Reproduktion:** [PR #220](https://github.com/ixylon88/DescentMaster-Revival/pull/220),
[Vertrag](../file-formats/D1_ACTIVATION_ROTATE_V2.md),
[Win32-Bindung](../../modern/platform/dms_recovery_binding_win32.c),
[Scope](../../modern/platform/dms_read_scope.c),
[Vorwärtsmodell](../../modern/platform/dms_activation_sequence.c),
[Python-Matrix](../../modern/tools/verify_d1_prepare_receipt_v2.py)
mit `--activate`. Lokal GCC C89/UBSan: 1673/1673 Modell,
332/332 Struktur, 113/113 Linux-Scope, 2842/2842 Recovery-Review,
22122/22122 Archivmodell; bisherige Stage-Matrix, 33 Review-
Differenzen und 27 Paarbeobachtungen bestanden. SVG-XML und
Python-Syntax geprüft.
**CI (Code-Commit `7b952dc8819084f2d14a12b3f94350ea8c504d15`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50122997709)
GCC/Linux und MSVC/x86 grün. **78/78 native Beobachtungen**:
9 Save- und 5 Restore-Rotationen, 14 Wiederholungs-Holds, 14
lesende terminale V2-Recovery-Beobachtungen, 1 konkurrierender
Prozess gehalten, 32 Holds vor Dateierzeugung, 1 quarantänisierte
Stage, 2 CLI-Argument-Holds. Alle 14 Rotationen entsprechen dem
unabhängigen Byte-, Receipt- und Datei-ID-Orakel.
735/735 native Handle-Fähigkeitsprüfungen (+120), 111/111 Windows-
Scope; beide Plattformen 1673/1673 Modell, 332/332 Struktur,
2842/2842 Review und 22122/22122 Archivmodell. Vorherige native
Matrizen 84/84 Receipt-Vorbereitung, 74/74 kontinuierliche Vorbereitung,
89/89 Recovery, 49/49 Gap-Bestätigung, 66/66 Archivbestätigung,
70/70 Archiv-Ausführung und 53/53 Rückführung erneut bestanden.
[Legacy Open-Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50122997621)
grün (ohne native Aktivierungsausführung). Keine privaten
Referenzdaten oder neuen Originalspiel-Ladetests.

## Reale Prozessunterbrechung im vollständigen Schema-2-Pfad (PR #221)

PR #200 hatte den abrupten Prozessabbruch bereits mit Ein-Byte-
Objekten untersucht. Jetzt wird der tatsächliche DGSS-Aktivierungspfad
aus PR #220 ausgeführt: integrierte Vorprüfung, exklusiver neuer
Stage-Stream, unabhängige Paar-/Absichtsprüfung, kanonischer Receipt
und gehaltene no-replace-Rotation. Ausschließlich der native
Test-Build enthält per Compile-Definition aktivierbare Prüfpunkte;
im regulären Build sind sie No-Ops. Der explizite Testpräfix wählt
einen von sieben Punkten. Dort beendet sich der Testprozess per
TerminateProcess mit einem eindeutigen Exit-Code, ohne fclose,
Scope-Finish, Aufräumen oder automatische Rückführung.

![Sieben tatsächliche Abbruchpunkte und die erwarteten Dateilayouts](figures/d1-activation-interrupt-v2.svg)

Vier synthetische Fälle (Save mit Änderungen, identischer No-op-Save,
Restore aus einem anderen Level, Restore mit identischen Bytes)
durchlaufen je sieben separate Prozessabbrüche. Bis einschließlich
der exklusiven Erzeugung eines leeren Receipts bleibt das Original
im Slot; ein fehlender oder ungültiger Receipt liefert kein Angebot.
Nach dem vollständig verifizierten Receipt gibt es drei gebundene
Layouts: Original im Slot, Lücke, Stage im Slot. Die Rollen sind
durch Datei-IDs und vollständige Fingerprints bestimmt, selbst wenn
die Bytes identisch sind. Ein unabhängiges Python-Orakel vergleicht
die tatsächlichen Bytes und IDs aller Pfade und den vollständigen
384-Byte-Receipt. Ein neuer Prozess prüft die damalige Absicht und
beobachtet den aktuellen Zustand lesend. Erneute Aktivierungsversuche
mit liegengebliebenen Artefakten müssen gehalten werden.

Nur das frisch bestätigte Lückenangebot darf O in den Slot
zurückführen; die Stage und der Receipt bleiben erhalten. Nur die
frisch bestätigten terminalen Angebote dürfen den Receipt an das
explizit gewählte freie Archivziel verschieben. Alle übrigen
Angebote bleiben unverfügbar. Die Tests vergleichen die Dateibäume
vor und nach jedem einzelnen Aufruf; eine explizite Recovery-Aktion
darf genau einen Leaf umbenennen. Keine automatische Disposition.

Der Prozessabbruch ist kein Stromausfall: Das Betriebssystem und
dessen Caches laufen weiter. Die definierten Punkte liegen zwischen
den Dateioperationen, nicht innerhalb eines Kopier-, Write-, Flush-
oder Rename-Aufrufs. Keine Zusage für zerrissene Writes, Gerätefehler,
Stromausfallpersistenz oder Legacy-Dateisysteme; keine Freigabe im
Editor (Pending 3/3 bleibt).

**Reproduktion:** [PR #221](https://github.com/ixylon88/DescentMaster-Revival/pull/221),
[Vertrag](../file-formats/D1_ACTIVATION_INTERRUPT_V2.md),
[Prüfpunkte](../../modern/platform/dms_activation_test_checkpoint.h),
[Win32-Bindung](../../modern/platform/dms_recovery_binding_win32.c),
[Scope](../../modern/platform/dms_read_scope.c),
[Python-Treiber](../../modern/tools/verify_d1_activation_interrupt_v2.py).
28 echte Prozessabbrüche und 117 weitere Beobachtungen bzw.
CLI-Prüfungen. Lokal GCC 14.2 C89/UBSan: 332/332 Struktur,
113/113 Linux-Scope, 1673/1673 Rotationsmodell, 2842/2842 Review und
22122/22122 Archivmodell; bisherige Stage-Matrix, 33 Review-
Differenzen und 27 Paarbeobachtungen bestanden. Normale Linux-
Diagnose enthält kein Prüfpunktsymbol (`nm`); Python-Syntax und
SVG-XML geprüft; die vier Profilgeneratoren lokal importiert und
die Gleich-/Ungleichheit der Bytes geprüft.
**CI (Code-Commit `ad1202980add508c5a218e98cc3d1e89ec62fe6c`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50125542798)
GCC/Linux und MSVC/x86 grün. **145/145 neue Beobachtungen**:
28 echte abrupte Prozessabbrüche (je sieben pro Profil), 16 Holds
wegen fehlendem/ungültigem Receipt, 12 gebundene INCOMPLETE-
Beobachtungen, 24 erneute Aktivierungs-Holds, 24 unverfügbare
Rückführungen, 20 unverfügbare Archivierungen, 4 explizit
bestätigte Lücken-Rückführungen, 4 lesende Beobachtungen danach,
8 explizit bestätigte terminale Archivierungen und 5 CLI-Holds.
Alle Byte-/Datei-ID-/Receipt-Orakel bestanden. 735/735 native
Handle-Fähigkeitsprüfungen, 111/111 Windows-Scope; beide
Plattformen 1673/1673 Rotationsmodell, 2842/2842 Review und
22122/22122 Archivmodell. Bisherige native Matrizen erneut grün:
84/84 Receipt-Vorbereitung, 74/74 kontinuierliche Vorbereitung,
78/78 Aktivierung, 89/89 Recovery, 49/49 Gap-Bestätigung,
66/66 Archivbestätigung, 70/70 Archiv-Ausführung, 53/53
Rückführung.
[Legacy Open-Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50125542867)
grün (ohne Ausführung der nativen Abbruchdiagnostik).
Keine privaten Referenzdaten oder Originalspiel-Ladetests.

## Vollständige Ressourcenfingerprints über die Recovery-Entscheidung (PR #222)

Die nächste Voraussetzung betrifft nicht die historische Herkunft des
Spielstands, sondern die Identität der **gegenwärtig** beobachteten
Ressourcen zwischen zwei getrennten Lesekontexten. Seit PR #210 sind
die exakten Pfade, Identitäten, Größen, Erstellungs- und Schreibzeiten,
Linkzahlen und Attribute Teil des opaken Recovery-Angebots. Eine
gleich lange In-place-Änderung mit zurückgesetztem Schreibzeitpunkt
kann alle diese Merkmale erhalten. Auch die erneute unabhängige
Validierung muss keine Veränderung bemerken, wenn nur ein nicht
ausgewerteter PIG-/HOG-Datenbereich oder ein MSN-Kommentar geändert
wurde.

![Unveränderte Metadaten, anderer vollständiger Ressourcenhash](figures/d1-recovery-resource-evidence.svg)

Nach erfolgreicher aktueller Validierung und nur bei einem
grundsätzlich verfügbaren Gap- oder Archivangebot wird die bereits
vorliegende Scope-Evidenz durch vollständige SHA-256-Fingerprints
aller noch nicht separat belegten, tatsächlich geöffneten Ressourcen
ergänzt. Auch konsultierte alternative HOGs und MSN-Deskriptoren
zählen dazu. Exakt derselbe gecachte Stream wird lesend geborgt;
kein erneutes natives Dateiöffnen oder Verzeichnisscan, kein Hash
fehlender Pfade oder eine zweite Voll-Lesung des ohnehin überprüften
Receipts, von Original, Stage oder Restore-Quelle. Der native
CNG-Fingerprint prüft vollständige Länge und EOF, Identität und
stabile Metadaten. Anschließend werden Scope und Verzeichnisbindungen
erneut geprüft. Schon ein fehlgeschlagener Hash verhindert das
Angebot. Pro Beobachtung ein zusätzlicher vollständiger Durchlauf
pro vorhandener Ressourcenbindung, mit 4096-Byte-Puffer.

Bei expliziter Bestätigung bzw. Ausführung eines einzelnen Recovery-
Moves wird dieser Befund frisch erhoben und zusammen mit sämtlichen
bisherigen Evidenzen verglichen. Geänderte Ressourcenbytes führen
trotz identischer Metadaten und erfolgreich wiederholter
Paarvalidierung zu STALE (Status 4), ohne Move-Versuch. Unkonsultierte
Dateien oder zwischenzeitlich veränderte, wieder exakt hergestellte
Bytes zählen dagegen nicht als aktuell geänderte Evidenz. Kein
historischer Mutationsbeweis. Es gibt noch keine persistierte
Ressourcenbindung im Schema-2-Receipt; die gewöhnliche lesende
Recovery-Diagnose, Stage-Vorbereitung und Vorwärtsaktivierung ändern
sich nicht. Die historische Ressourcenidentität, vollständige
Verzeichnisverankerung und verbleibende Semantik sind nicht gelöst;
Pending weiter 3/3.

**Reproduktion:** [PR #222](https://github.com/ixylon88/DescentMaster-Revival/pull/222),
[Vertrag](../file-formats/D1_RECOVERY_RESOURCE_EVIDENCE.md),
[Win32-Bindung](../../modern/platform/dms_recovery_binding_win32.c),
[Fingerprint](../../modern/platform/dms_fingerprint_win32.c),
[Python-Matrix](../../modern/tools/verify_d1_confirm_recovery_v2.py)
in allen vier bisherigen Bestätigungs-/Ausführungsmodi. Die neuen
Fälle prüfen identische rohe Win32-Metadaten nach In-place-Mutation
und weiterhin erfolgreiches frisches lesendes Recovery. 48
zusätzliche Beobachtungen (36 Inhalts-Holds, 12 positive
Kontrollen). Lokal GCC 14.2 C89/UBSan: 332/332 Struktur,
113/113 Linux-Scope, 1673/1673 Rotationsmodell, 2842/2842 Review,
22122/22122 Archivmodell; bisherige Stage-Matrix, 33 Review-
Differenzen und 27 Paarbeobachtungen bestanden. Python-Syntax und
SVG-XML geprüft.
**CI (Code-Commit `9b3097d0a5982696e8d0daba0b7438496195460e`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50129247512)
GCC/Linux und MSVC/x86 grün. **48/48 neue native Beobachtungen**:
36 Inhalts-Holds (12 PIG/gewähltes Basis-HOG, 24 konsultierte
MSN/alternative HOGs), 6 Matches für unkonsultierte Datei, 6
Matches für wiederhergestellte Bytes. Alle rohen Metadaten-,
Byte- und unabhängigen aktuellen Review-Prüfungen bestanden;
kein Move-Versuch bei STALE. Erweiterte Matrizen 57/57
Gap-Bestätigung, 61/61 Rückführung, 82/82 Archivbestätigung,
86/86 Archiv-Ausführung. Vorherige 84/84 Receipt-Vorbereitung,
74/74 kontinuierliche Vorbereitung, 78/78 Aktivierung, 145/145
Prozessabbruch-Beobachtungen und 89/89 Recovery erneut grün.
735/735 native Handle-Fähigkeit, 111/111 Windows-Scope; beide
Plattformen 1673/1673 Rotationsmodell, 2842/2842 Review und
22122/22122 Archivmodell.
[Legacy Open-Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50129246899)
grün (ohne native Ressourcenhash-Prüfung).
Keine privaten Referenzdaten oder neuen Originalspiel-Ladetests.

## Kanonisches Schema 3 für dauerhaft gebundene Ressourcen (PR #223)

PR #222 vergleicht zwei gegenwärtige Ressourcenbeobachtungen. Ein
neuer Prozess kann mit Schema 2 aber nicht feststellen, ob seit der
damaligen Vorbereitung etwa eine zuvor fehlende lose Leveldatei
hinzugekommen ist. Das neue **948-Byte-Receipt** erweitert den
unveränderten 380-Byte-Inhaltskörper von Schema 2 (Versionsbyte 3)
um die Datei-ID des Spielverzeichnisses, die Anzahl und acht feste
68-Byte-Ressourcenplätze sowie einen abschließenden CRC-32. Kein
eingebetteter alter CRC, keine Änderung der 320-/384-Byte-Formate.

![Schema 3 speichert auch konsultierte, fehlende Ressourcen](figures/d1-activation-receipt-v3.svg)

Der begrenzte Satz folgt aus dem gehaltenen Scope: je zwei MSN,
lose RDL und Missions-HOG bei Restore, dazu gemeinsam Basis-HOG
und PIG. Save hat einen festen Kontext, damit höchstens fünf
Einträge. Jeder kanonische, aufsteigend sortierte, eindeutige
8.3-Leaf enthält den Anwesenheitsstatus. Bei Anwesenheit folgen
Datei-ID, Länge und SHA-256 der vollständigen Datei; bei
Abwesenheit bleiben diese 52 Bytes null. Nicht benutzte Slots
sind vollständig null. Damit ist auch ein beobachtetes Fehlen
darstellbar und nicht mit einer vorhandenen leeren Datei
verwechselbar. Es werden keine absoluten Pfade gespeichert.

Die Codec-Prüfung erzwingt begrenzte Klassen, sortierte Schlüssel,
zulässige IDs und keine physischen Aliase zu anderen Ressourcen,
Verzeichnissen oder beteiligten Spielständen. Gleichheit der
Ressourcenbytes allein genügt nicht bei ersetzter Datei-ID. Die
Vollständigkeit des Satzes und die tatsächliche Auswahl pro
Missionskontext kann der Codec nicht beweisen. Die spätere native
Integration muss den exakten gehaltenen Satz aus der unabhängigen
Ressourcenauflösung erfassen, vor dem ersten Rename persistieren
und nach einem Neustart mit einem neuen Scope vergleichen. Keine
stillschweigende Degradierung auf Schema 2 oder Ableitung aus der
Stage. Der CRC erkennt Beschädigung, nicht gezielte Fälschung.

**Reproduktion:** [PR #223](https://github.com/ixylon88/DescentMaster-Revival/pull/223),
[Format](../file-formats/D1_ACTIVATION_RECEIPT_V3.md),
[Codec](../../modern/platform/dms_activation_receipt.c),
[C89-Tests](../../modern/tests/test_activation_receipt_v3.c).
Lokal GCC 14.2 C89/UBSan **17757/17757** Codec-Prüfungen:
unabhängiges Wire-/CRC-Orakel, 1896 Kürzungen, 15168 einzelne
Bitänderungen über Save und Restore, korrekte CRCs bei ungültigen
Feldern, Identitäten, fehlenden und unbenutzten Einträgen,
Versionsgrenzen und kanonischer Sortierung. Lokal auch V1
2922/2922, V2 7059/7059, Review 2842/2842 und Archivmodell
22122/22122. Keine Originalspieldaten oder Ladetests. Rein
portabler Codec: noch keine native Schema-3-Ablage oder Recovery,
keine Aussage zur historischen Ressourcenidentität, keine neue
Produktions-Schreibfreigabe (Pending 3/3).

**CI (Code-Commit `580a54622f24f033b3a68f9f6648fbf583cc36a0`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50132170767)
beide Jobs grün. GCC/Linux 17757/17757 V3, 2922/2922 V1,
7059/7059 V2; MSVC/x86 17754/17754 V3, 2921/2921 V1,
7056/7056 V2 (jeweils ohne LP64-spezifische Prüfungen).
Beide Hosts 2842/2842 Review, 22122/22122 Archivmodell;
bisherige native Experimente grün.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50132170800)
grün; noch keine native Schema-3-Ausführung.

## Durchgehende native Schema-3-Vorbereitung (PR #224)

Das neue 948-Byte-Receipt aus PR #223 wird nun tatsächlich erzeugt:
unabhängiger Save-Plan bzw. Restore-Quelle, Vorprüfung, exklusive
Stage-Erzeugung, Flush und Seal, unabhängige erneute Paar- und
Absichtsprüfung sowie vollständige Fingerprints bleiben im selben
nativen Vorbereitungskontext. Der dafür gesondert freigegebene
Metadatenexport akzeptiert nur einen strikten, nicht rotationsfähigen
Scope mit genau einem versiegelten Stage-Stream. Der Recovery-Export
behält seine bisherigen Einschränkungen; kein neuer nativer Datenhandle
für den Hash.

![Durchgehende Stage-Prüfung und Ressourcenerfassung bis zum Schema-3-Receipt](figures/d1-activation-prepare-v3.svg)

Aus dem gehaltenen Satz werden ausschließlich die vier getrennt
gebundenen Rollen (Original, fehlender Rotationsbackup, Stage,
bei Restore die tatsächlich ausgewählte Quelle) ausgeschlossen.
Wenn das Spielverzeichnis zugleich das Save- oder Quellverzeichnis
ist, darf keines der betreffenden Save-/Quell-Leaves die Endung
MSN, RDL, HOG oder PIG tragen. Damit kann ein fehlender
Rotationsbackup nicht versehentlich mit der fehlenden höher
priorisierten RDL-Suche zusammenfallen. Diese konservative
Namespace-Regel gilt auch für derzeit nicht konsultierte
Ressourcennamen im selben Verzeichnis.

Die übrigen Schlüssel müssen exakt aus Spielverzeichnis und einem
direkten Leaf rekonstruierbar sein. ASCII-Großschreibung und
aufsteigende Sortierung bilden den kanonischen Satz. Zwei
verschiedene Cache-Schlüssel mit gleichem kanonischem Namen werden
gehalten, nie still zusammengelegt. Für jede vorhandene Ressource
wird auf dem gehaltenen Stream der vollständige Hash berechnet,
Datei-ID und Länge mit der Metadatenevidenz abgeglichen. Fehlende
Prioritätspfade bleiben mit Null-Objekt erhalten. Nach Scope-
und Verzeichnischeck wird der neue Receipt exklusiv angelegt,
exakt geschrieben, geflusht, zurückgelesen, dekodiert und wieder
kanonisch enkodiert; abschließend werden die gehaltenen Bindungen
erneut geprüft. Kein Rename, keine automatische Löschung oder
Schema-2-Ersatzinterpretation. Ein bereits erzeugtes Artefakt bleibt
bei einem späten Fehler zur expliziten Disposition erhalten.

**Reproduktion:** [PR #224](https://github.com/ixylon88/DescentMaster-Revival/pull/224),
[Formatvertrag](../file-formats/D1_ACTIVATION_PREPARE_V3.md),
[Native Bindung](../../modern/platform/dms_recovery_binding_win32.c),
[Scope](../../modern/platform/dms_read_scope.c),
[synthetischer Python-Treiber](../../modern/tools/verify_d1_prepare_receipt_v2.py)
mit `--schema3`. Unabhängiger 948-Byte-Oracle aus den erwarteten
Fixture-Ressourcen, echten Datei-IDs, SHA-256 und CRC, Dateibaum-/
ID-Vergleich und alte Reader/Aktivierung müssen halten. Positive
Prioritätsfälle, zwei Missionskontexte, gleiche Verzeichnisse,
Rollenüberschneidung und zweifach kanonisierte fehlende Pfade.
Lokal GCC 14.2 C89/UBSan: 332/332 Struktur, 113/113 Linux-Scope,
1673/1673 Rotationsmodell, V1 2922/2922, V2 7059/7059,
V3 17757/17757, Review 2842/2842, Archivmodell 22122/22122;
33 Review-Differenzen, 27 Paarbeobachtungen und Stage-Matrix
bestanden. Python-Syntax und SVG-XML geprüft. Native Prüfung
erfolgt erst in Windows-CI.

Noch keine Schema-3-Recovery, Aktivierung oder Archivierung.
Kein Nachweis der Ressourcenidentität zum historischen
Spielstand-Zeitpunkt, kein Schutzversprechen bei Stromausfall
oder Legacy-Dateisystemen. Keine privaten Originalspieldaten,
keine Ladetests, keine neue Produktions-Schreibfreigabe
(Pending 3/3).

**CI (Code-Commit `c3feb22c0fb54e69adf89fafa1ee94f480b29573`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50138869310)
GCC/Linux und MSVC/x86 grün. **130/130 neue native Beobachtungen**:
18 bytegenau verifizierte Receipts (13 Save, 5 Restore), 18
Wiederholungs-Holds, 36 Holds alter Reader, 18 Holds alter V2-
Aktivierung, 1 konkurrierender Prozess gehalten, 35 Holds vor
Erzeugung, 2 quarantänisierte Stages ohne Receipt, 2 CLI-Holds.
Alle erwarteten Ressourcen-/Open-/Missing-Zahlen und Dateibaum-
Orakel bestanden, kein Move. 747/747 native Handle-Fähigkeits-
prüfungen und 111/111 Windows-Scope. V3-Codec Linux 17757/17757,
MSVC 17754/17754. Vorherige native V2-Matrizen erneut grün:
84/84 Receipt-Vorbereitung, 74/74 kontinuierliche Vorbereitung,
78/78 Aktivierung, 145/145 Prozessabbrüche, 89/89 Recovery,
57/57 Bestätigung, 61/61 Rückführung, 82/82 Archivbestätigung,
86/86 Archiv-Ausführung. Beide Hosts 2842/2842 Review und
22122/22122 Archivmodell.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50138869325)
grün, ohne native Schema-3-Ausführung.

## Persistentes Ressourcenmanifest: lesende Schema-3-Recovery (PR #225)

Ein neuer Prozess darf nach einem Abbruch nicht aus einer noch
plausiblen Levelgeometrie auf dieselben Ressourcen schließen. Das
Schema-3-Receipt aus PR #224 speichert den damals tatsächlich
konsultierten Satz einschließlich höher priorisierter fehlender
Dateien. Bei Recovery wird der Satz **unabhängig neu ermittelt**.

![Vergleich des vorbereiteten und frisch beobachteten Ressourcenmanifests](figures/d1-recovery-receipt-v3.svg)

Für die drei geordneten Namenszustände (O, ∅, S), (∅, O, S)
und (S, O, ∅) prüfen wir zunächst die tatsächlichen Objekte,
die vollständigen DGSS-Paare und die persistierte Save-Absicht bzw.
die separat ausgewählte Restore-Quelle. Die Spielverzeichnis-ID muss
übereinstimmen. Danach bestimmen wir aus dem gehaltenen Cache den
frischen kanonischen Satz M' statt anhand der Namen im Receipt zu
öffnen. Für jedes tatsächlich konsultierte Blatt enthält M'
Präsenz, Datei-ID, Länge und SHA-256 (bei Abwesenheit Nullevidenz).
Wir kodieren mit M' und der aktuellen Spielverzeichnis-ID die bereits
unabhängig geprüfte Paar-/Intent-Evidenz erneut. Nur die bytegenaue
Gleichheit der 948 Bytes, einschließlich der CRC, mit dem erneut
gelesenen Receipt und eine stabile Scope-Endprüfung ergeben
INCOMPLETE. Andernfalls Hold, auch wenn beide DGSS weiterhin
plausibel sind. Pro konsultierter vorhandener Ressource bleibt es
bei einem geöffneten Datenhandle; fehlende Pfade werden mitgeführt.

**Reproduktion:** [PR #225](https://github.com/ixylon88/DescentMaster-Revival/pull/225),
[Formatvertrag](../file-formats/D1_RECOVERY_RECEIPT_V3.md),
[Recovery-Modell](../../modern/platform/dms_recovery_review.c),
[Win32-Bindung](../../modern/platform/dms_recovery_binding_win32.c),
[nativer Fixture-Treiber](../../modern/tools/verify_d1_bound_recovery_v3.py).
Lokal GCC 14.2 C89/UBSan: 3624/3624 Review (inklusive 125
Namensbeobachtungen je V3-Operation), 22122/22122 Archivmodell.
Python-Syntax und SVG-XML geprüft. Native Windows-Prüfungen
werden separat durch CI ausgeführt: echte V3-Vorbereitung mit
unabhängigem 948-Byte-Oracle, neuer Prozess, alle Layouts,
Save-/Restore-Kontexte, Änderungen bei gleicher ID/Länge/FILETIME,
fehlende oder neu vorhandene Ressourcen, bytegleicher Ersatz,
unbenutzte und wiederhergestellte Daten sowie CRC-korrekte
abweichende Ressourcenlisten. Kein privater Spielstand.

Das ist Bindung an die *Vorbereitung*, nicht an den historischen
Zeitpunkt des Spielstands. Keine V3-Bestätigung, Archivierung,
Aktivierung, Rückführung oder UI-Schreibfreigabe. Pending 3/3.
Stromausfall, vollständige Verzeichnisverankerung und Legacy-
Dateisysteme bleiben separat offen.

**CI (Code-Commit `09a183de013f8bdce9cd0a967b85129ea02cdd49`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50142084049)
GCC/Linux und MSVC/x86 grün. **185/185 neue native Beobachtungen**:
46 V3-INCOMPLETE-Befunde, 47 V3-Holds, 92 Holds alter V1/V2-Reader.
Darunter 18 Änderungen vollständiger Ressourcenbytes bei unveränderter
ID, Länge und rohen FILETIME-Werten; 3 bytegleiche Ersatzobjekte;
9 geänderte Präsenz-/Prioritätsprobes; 2 CRC-konsistente abweichende
Manifeste; 3 Fälle geänderter unbenutzter Dateien und 3 Fälle
wiederhergestellter Bytes, beide letzteren erwartungsgemäß passend.
Alle 93 V3-Fälle mit realer Vorbereitung und unabhängig bytegenau
geprüftem Receipt; Dateibaum und Objekt-/Verzeichnis-IDs bleiben
beim lesenden Recovery unverändert. Bei INCOMPLETE exakte
Ressourcenzahl, Daten-Open- und Missing-Zahlen bestätigt.
Beide Hosts 3624/3624 Review und 22122/22122 Archivmodell;
V3-Codec 17757/17757 Linux, 17754/17754 MSVC, Windows-Scope
111/111. Die bisherigen V2-Matrizen erneut grün:
84 Vorbereitung, 74 kontinuierliche Vorbereitung, 78 Aktivierung,
145 Prozessabbrüche, 89 Recovery, 57 Bestätigung,
82 Archivbestätigung, 86 Archiv-Ausführung, 61 Rückführung.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50142084006)
grün, ohne V3-Ausführung.

## Durchgehende Schema-3-Vorwärtsrotation (PR #226)

Die lesende Recovery aus PR #225 und die durchgehende Vorbereitung
aus PR #224 ergeben nun einen experimentellen Vorwärtspfad:
Original und neue temporäre Datei erhalten von Beginn an exklusiv
DELETE-Zugriff; alle Ressourcen- und Restore-Quellhandles bleiben
lesend gehalten. Erst nach unabhängiger Paar-/Intentprüfung, der
vollständigen Erfassung des Ressourcensatzes M und exklusivem
Schreiben, Flush und Readback des 948-Byte-Receipts wird der Scope
zur Rotation eingefroren. Keine Übernahme eines alten Receipts.

![Gehaltene Vorwärtsrotation mit drei vollständigen Manifestprüfungen](figures/d1-activation-rotate-v3.svg)

Die drei beobachteten Zustände sind (O, ∅, S), (∅, O, S) und (S, O, ∅)
für Slot, Backup und Stage. Die neue, ausdrücklich separate
Activation-Evidenzschnittstelle prüft das tatsächliche Layout,
behält aber die ursprünglichen Cache-Keys und deren Präsenzbits.
Dadurch bleiben die Ressourcenblätter unverändert zugeordnet,
auch wenn O und S andere Namen tragen. Nur die drei bekannten
Rotationsrollen und gegebenenfalls die gewählte Restore-Quelle
werden beim Manifestaufbau ausgeschlossen. Das Receipt ist separat
exklusiv gehalten. Vor dem Move O, vor dem Move S und am Ende
prüfen wir die vollständigen O/S/B-Fingerprints und bauen aus den
tatsächlich gehaltenen Ressourcenkeys M' neu auf: Präsenz,
ID, Länge, SHA-256. Die kodierten 948 Bytes müssen einschließlich
des neuen M' mit dem exklusiven Receipt übereinstimmen, und alle
Verzeichnis-/Namespace-Bindungen müssen stabil sein. Drei volle
Ressourcen-Rechecks zusätzlich zur initialen Erfassung; weiterhin
nur ein nativer Datenopen pro vorhandener Ressource.
Die No-Clobber-Rotation bleibt vorwärtsgerichtet und führt weder
eigenmächtiges Rollback noch Löschung, Wiederholung oder Archivierung
aus. Auch ein Hold nach zwei gelungenen Moves ist kein beobachteter
Erfolg. Pending 3/3 und keine Produktionsfreigabe.

**Reproduktion:** [PR #226](https://github.com/ixylon88/DescentMaster-Revival/pull/226),
[Formatvertrag](../file-formats/D1_ACTIVATION_ROTATE_V3.md),
[Scope](../../modern/platform/dms_read_scope.c),
[nativer Adapter](../../modern/platform/dms_recovery_binding_win32.c),
[Python-Fixtures und unabhängig erzeugtes Receipt](../../modern/tools/verify_d1_prepare_receipt_v2.py)
mit `--schema3 --activate`. Neben der bestehenden Matrix und
frischer V3-Recovery simuliert ein Synchronisationspunkt im
Diagnose-Build die Änderung durch einen anderen Prozess nach
Receipt-Readback, nach Move O und nach Move S. Neu vorhandenes
Level, belegte Rotationsblätter und unbenutzte Dateien werden bei
Save und Restore geprüft; Schreibzugriff auf gehaltene PIG wird
versucht und muss scheitern. Kein Prozessabbruch-/Stromausfalltest
in diesem Schritt. Lokal GCC 14.2 C89/UBSan: 1673/1673 Sequenz,
3624/3624 Review, 22122/22122 Archivmodell, 332/332 Struktur,
113/113 Linux-Scope; Python-Syntax und SVG-XML geprüft. Native Windows-Ergebnisse werden separat
in CI ermittelt. Nur synthetische Daten.

Offen: V3-Prozessabbrüche, explizite Bestätigung und Ausführung
von Rückführung/Archivierung, vollständige Validierung und UI,
Legacy-Dateisysteme, Verzeichnisvorfahren, Stromausfall und
nicht gewöhnliche konkurrierende Schreiber. Keine retrospektive
historische Herkunftsgarantie.

**CI (Code-Commit `991eb1b3f5805cd0949b174d9477009d50ecdb34`):**
[Modern](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50145215455)
GCC/Linux und MSVC/x86 grün. **155/155 native V3-Aktivierungs-
Beobachtungen**: 13 Save- und 6 Restore-Rotationen, 19 frische
V3-Terminal-Recovery-Befunde, 19 Wiederholungs-Holds, 38 Holds
alter Reader, 19 Holds alter V2-Aktivierung, 1 Konkurrent gehalten,
36 Holds vor Erzeugung, 2 quarantänisierte Stages ohne Receipt,
2 CLI-Holds. Alle 19 erfolgreichen Rotationen: unabhängiger
948-Byte-Oracle, vollständige Stage-/Backup-Bytes und IDs, Dateibaum,
exakte Daten-Open-/Missing-Zahlen und drei Manifest-Rechecks.
**18/18 synchronisierte native Checkpoint-Fälle**: bei Save und
Restore jeweils vor der Rotation, im Gap und nach beiden Moves.
6 neu vorhandene höhere Prioritätsprobes und 6 belegte
Rotationsblätter führen zu Hold, 6 unbenutzte Dateien zu
beobachteter Rotation. Kein fremdes Objekt überschrieben, alle
Receipts stimmen mit dem Vorbereitungs-Oracle überein; nach
Schließen korrespondierende frische V3-Recovery. Bei allen 18
Versuchen wurde der gewöhnliche PIG-Schreibzugriff abgelehnt.
Native Handle-Fähigkeit 789/789 (42 zusätzliche Prüfungen),
Windows-Scope 111/111. Beide Hosts 1673/1673 Sequenz,
3624/3624 Review, 22122/22122 Archivmodell; V3-Codec Linux
17757/17757, MSVC 17754/17754. Vorherige native V2-Matrizen
unverändert grün: 84 Vorbereitung, 74 kontinuierliche Vorbereitung,
78 Aktivierung, 145 Prozessabbrüche, 89 Recovery, 57 Bestätigung,
82 Archivbestätigung, 86 Archiv-Ausführung, 61 Rückführung;
V3-Vorbereitung 130 und V3-Recovery 185.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50145215322)
grün, ohne native V3-Ausführung.

## Schema-3-Aktivierung: echte Prozessabbrüche und persistente Recovery (PR #227)

Die sieben tatsächlichen Win32-Abbruchgrenzen aus PR #221 werden nun
auch auf den vollständigen Schema-3-Pfad angewandt.
Nur die mit `DMS_ACTIVATION_TEST_CHECKPOINTS` gebaute Testdiagnose
kann nach expliziter CLI-Auswahl mitten in der Aktivierung den Prozess
ohne normalen Abschluss beenden. Es gibt keine neue Produktionsfunktion.

![Sieben Abbruchgrenzen und frische Prüfung des Ressourcenmanifests](figures/d1-activation-interrupt-v3.svg)

Sechs synthetische Profile (veränderter und unveränderter Save,
Restore mit anderem Level bzw. identischen Bytes, Custom-Mission
mit fehlendem alternativem HOG sowie Restore über zwei Missionen
mit acht Manifest-Einträgen) ergeben 42 tatsächliche Prozessabbrüche.
O und S sind auch bei Bytegleichheit verschiedene physische Objekte.
Vor der vollständigen Receipt-Ablage (Punkte 1–4) fehlt eine
verifizierbare Bindung; danach (5–7) muss ein neuer Prozess das
948-Byte-Receipt, die jeweilige Rollenverteilung, unabhängige
Änderungsabsicht und das persistente Ressourcenmanifest prüfen.
Der unabhängige Python-Oracle verwendet die erwarteten Objektleaves
und explizit aus dem Fixture abgeleitete Ressourcen, nicht die
vom Receipt vorgegebenen Namen.

Für jeden der 18 Fälle mit vollständigem Receipt wird nach dem
Prozessende ein Ressourcenbyte unter unveränderten Identitäts-,
Längen- und Zeitmetadaten geändert und separat eine zuvor fehlende
höher priorisierte Leveldatei hinzugefügt. Beide Fälle müssen
Ressourcen-Hold (Status 10) ergeben, obwohl das Spielstandpaar und
seine Rollen weiterhin verifiziert sind. Nach Rücknahme der
Testmutation muss der Manifestvergleich wieder passen. Alle
Beobachtungen sind lesend. V1/V2-Recovery und V2-Rückführung bzw.
Archivierung dürfen niemals ein Schema-3-Receipt als Erlaubnis
interpretieren; V3- und V2-Aktivierungswiederholungen halten vor
jeder neuen Anlage ab Punkt 2. Verglichen wird nach jeder Aktion
der gesamte synthetische Dateibaum einschließlich Bytes und IDs.

[Formatvertrag](../file-formats/D1_ACTIVATION_INTERRUPT_V3.md),
[Testtreiber mit --schema3](../../modern/tools/verify_d1_activation_interrupt_v2.py),
[native Diagnose](../../modern/tests/test_activation_win32.c),
[CI](../../.github/workflows/modern-win32.yml). Matrix:
383 Beobachtungen; die native CI hat alle bestanden.
Kein OS-Absturz, Stromausfall oder Schreibabbruch innerhalb eines
synchronen Aufrufs simuliert. Noch keine V3-Bestätigung bzw.
Rückführung/Archivierung, keine Editor-Schreibfreigabe, keine
Legacy-Laufzeit- oder Originalspielkompatibilitätszusage.

**Gemessene Ergebnisse** (Code-Commit
`4051e327001b03f5c147e0c94b420e5fc52959c4`):
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50148497950)
GCC/Linux und MSVC/x86 grün. Im [nativen Job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50148497950/job/154639497220)
383/383 Schema-3-Beobachtungen: 42 echte Prozessabbrüche,
24 Holds ohne verifiziertes Receipt, 18 exakt zugeordnete
INCOMPLETE-Zustände, je 36 Wiederholungssperren für V3/V2,
84 Sperren älterer Leser, 84 nicht verfügbare ältere Dispositionen,
18 Holds bei gleichen Metadaten und geänderten Ressourcenbytes,
18 Holds bei neu vorhandener höher priorisierter Datei, 18 erfolgreiche erneute
Manifestprüfungen nach Rücknahme der Mutationen, 5 CLI-Ablehnungen.
Alle Byte-/ID-/Wire-Vergleiche bestanden. V2-Abbruchmatrix
unverändert 145/145; Windows-Scope 111/111 und native Handle-Fähigkeit
789/789. Beide Hosts: 1673/1673 Sequenz, 3624/3624 Review,
22122/22122 Archiv. Lokale Modelle ebenso mit GCC 14.2.0 und UBSan
bestanden; Python 3.12.16 Syntax und SVG (XML, Inkscape-Render)
geprüft. V3-Vorbereitung 130, Aktivierung 155, Recovery 185 weiterhin
grün. [Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50148497862)
grün, ohne native V3-Ausführung.

## Schema-3-Recovery: getrenntes Angebot und explizite Gap-Bestätigung (PR #228)

Aus PR #227 kennen wir die einmalige lesende Beobachtung nach
Prozessabbruch. Jetzt wird die Benutzerentscheidung selbst
abgesichert: `DmsBoundV3Offer` wird ausschließlich bei verifiziertem
Gap (Slot fehlt, Original O im Backup, S im Stage) mit vollständigem
V3-Manifest und unabhängiger Absichtsprüfung ausgegeben. Die
terminalen Zustände liefern kein Rückführungsangebot. Der opake
Snapshot enthält die 948 Receipt-Bytes und IDs, Rollen-Fingerprints,
Installations- und Spielstandverzeichnisbindung sowie die exakten
Scope-Pfade einschließlich fehlender Probes und Metadaten. Alle
Handles werden vor der Auswahl geschlossen.

![Zwei getrennte lesende Beobachtungen über eine Benutzerentscheidung](figures/d1-recovery-confirm-v3.svg)

Cancel oder ungültige Auswahl verbrauchen das Angebot ohne neues
Datei-I/O. Nur die ausdrückliche Wahl Return Original veranlasst
eine vollständige neue lesende Prüfung. Vor den Receipt-Leaves
werden das tatsächlich ausgewählte Spielverzeichnis und die
Receipt-Identität samt exakten Bytes geprüft. Das gezeigte Receipt
darf nicht durch ein inzwischen anderes, aber in sich konsistentes
Receipt ersetzt werden. Die frische unabhängige Paar-, Absichts-,
Quell- und Ressourcenprüfung muss erneut passen. V3 speichert die
vollständigen Ressourcen-Fingerprints bereits persistent, weshalb
im Gegensatz zum V2-Pfad kein zweiter zusätzlicher Hashlauf im
selben gehaltenen Scope erforderlich ist. V3 vergleicht zusätzlich
die volatile Scope-Evidenz mit dem gezeigten Snapshot: selbst eine
bloße Zeitstempeländerung kann ein Angebot ungültig machen, obwohl
eine neue V3-Recovery-Lesung für sich genommen noch passt.

MATCHED bedeutet weiterhin INCOMPLETE, pending 3/3; nicht
Schreibfreigabe. Das Angebot wird in jedem Fall verbraucht, es gibt
keine erneute Verwendung und keine automatische Rückführung.
Schema 2 behält seine eigene Typisierung und Ausführungsgrenzen.
Die spätere Rückführung benötigt eine neu gehaltene Scope-Prüfung
bis zum einzigen Move; eine geschlossene Beobachtung ist hierfür
keine Berechtigung. Keine V3-Archivierung, keine Editorintegration,
kein Stromausfall- oder Legacy-Laufzeitnachweis.

[Formatvertrag](../file-formats/D1_RECOVERY_CONFIRM_V3.md),
[Testtreiber --schema3](../../modern/tools/verify_d1_confirm_recovery_v2.py),
[nativer Adapter](../../modern/platform/dms_recovery_binding_win32.c),
[CI](../../.github/workflows/modern-win32.yml). Synthetische
Matrix: 75 Beobachtungen einschließlich zweier echter Gap-Prozessabbrüche,
CRC-korrekter, kohärenter
Receipt-/Manifeständerung, neuen Prioritätsprobes, gleicher
Dateimetadaten bei geänderten Ressourcenbytes, Staleness allein
durch Metadaten, Schemawechsel, Wiederverwendungssperren und
vollständigen Byte-/ID-Vergleichen. Lokal GCC 14.2.0 mit C89/UBSan:
1673/1673 Sequenz, 3624/3624 Review, 22122/22122 Archiv und
17757/17757 V3-Codec; Python 3.12.16 Syntax geprüft.
Native Messwerte sind unten dokumentiert.

**Gemessene Ergebnisse** (Code-Commit
`4b6b0e47d35b7331157eeafd2788079905019fef`):
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50154160727)
GCC/Linux und MSVC/x86 grün. Im [nativen Job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50154160727/job/154659460923)
75/75 V3-Beobachtungen: 20 MATCHED (einschließlich zweier realer
Gap-Prozessabbrüche), 35 STALE (darunter sechs Ressourcen- und
Abhängigkeitsänderungen bei unveränderten Metadaten, zwei neue
Prioritätsprobes, ein kohärent verändertes Manifest und ein
Schemawechsel), 14 UNAVAILABLE (darunter zwei Holds vor dem
Angebot und zwei explizite Schema-Isolationsfälle), 2 CANCELLED,
4 CLI-Ablehnungen. Alle vollständigen Byte-/ID-/Wire-Vergleiche
bestanden. Native Handle-Fähigkeit 791/791 (zwei neue No-I/O-Checks),
Windows-Scope 111/111. Beide Hosts 1673/1673 Sequenz, 3624/3624
Review und 22122/22122 Archiv, V3-Codec 17757/17757 Linux und
17754/17754 MSVC. V2-Bestätigung 57/57, Archivbestätigung 82/82,
Archiv-Ausführung 86/86, Rückführung 61/61; V2/V3-Prozessabbruchmatrix
145/383 und V3-Recovery 185 weiterhin grün.
SVG mit Inkscape 1.4 gerendert und visuell geprüft.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50154160819)
grün, ohne native V3-Ausführung.


## Schema-3-Recovery: Original gezielt aus der Rotationslücke zurückführen

[PR #229](https://github.com/ixylon88/DescentMaster-Revival/pull/229), Issue #54. Auf die rein lesende Bestätigung aus PR #228 folgt nun die
experimentelle tatsächliche Rückführung. Der eigene V3-Angebotstyp wird
verbraucht; kein geschlossenes Scope oder altes Angebot kann den Move
freigeben. Die frisch gehaltenen Original-/Stage-/Receipt-Objekte,
Save-Absicht bzw. Restore-Quelle, Verzeichnisidentitäten und das gesamte
persistente Ressourcenmanifest müssen zur ursprünglichen Beobachtung passen.
Nur das Backup-Original erhält DELETE-Berechtigung und exklusive Freigabe;
die anderen Streams bleiben lesend.

![Einziger erlaubter Move und abschließende Evidenz](figures/d1-recovery-return-v3.svg)

Der Zustandsübergang ist exakt `(∅, O, S) → (O, ∅, S)` in der
Reihenfolge Slot / Backup / Stage. Der C89-Klassifikator verlangt
identische Original- und Stage-Fingerprints, Receipt-Wire und -Identität
sowie Verzeichnisidentität. Nach Handoff keine neuen Datenhandles.
Ein einziger handle-gebundener Rename ohne Ersetzen; die Cache-Keys
bleiben unverändert, aber der neue Slot und das nun freie Backup werden
tatsächlich beobachtet. Alle ursprünglichen Ressourcenfingerprints werden
im weiterhin gehaltenen Scope erneut aus den Streams berechnet; die
umgebenden Bindungen und Abwesenheitsprobes werden davor und danach
geprüft. Ein nativer Erfolg allein reicht nicht: bei Widerspruch
UNVERIFIED, auch wenn das Original bereits im Slot liegt. Kein
automatischer erneuter Move und keine automatische Archivierung.
Receipt und Stage bleiben für die getrennte terminale Entscheidung.
Die vollständige Validierung bleibt 3/3 pending.

Direkt an drei Testgrenzen (8: vor letzter Prüfung, 9: unmittelbar vor
Rename, 10: nach nativem Erfolg) prüft die erweiterte synthetische Matrix
jeweils Save und Restore mit maximalem Scope: neue höher priorisierte
Ressourcen, fremde Slot-/Backup-Blätter und unbeteiligte Dateien.
Erwartet werden je nach Grenze STALE ohne Move bzw. verweigerter oder
ausgeführter nativer Move mit UNVERIFIED bei veränderter Evidenz;
unbeteiligte Ergänzungen sollen COMPLETED weiterhin erlauben.
Die Matrix enthält außerdem echte Prozessabbrüche aus PR #227 und
frische lesende Endkontrollen jedes erfolgreichen Returns.

[Detailvertrag und Reproduktion](../file-formats/D1_RECOVERY_RETURN_V3.md),
[gemeinsamer Treiber](../../modern/tools/verify_d1_confirm_recovery_v2.py),
[portables Zustandsmodell](../../modern/platform/dms_recovery_review.c),
[nativer Adapter](../../modern/platform/dms_recovery_binding_win32.c).
Lokal GCC 14.2 strikt C89/UBSan: Sequenz 1673/1673, Review 4140/4140,
Archiv 22122/22122, V3-Codec 17757/17757, Struktur 332/332 und
Linux-Scope 113/113; Python-3.12-Syntaxprüfung bestanden.
**Gemessene Ergebnisse** (Code-Commit
`eeebd4709991cd85ee969cd24854d31b0b925ef5`):
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50159763258)
GCC/Linux und MSVC/x86 grün. Im
[nativen Job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50159763258/job/154679192743)
123/123 Beobachtungen: 98 Ausführungs-/CLI-Fälle und 25 frische
terminale Kontrollen mit passendem Manifest. Davon 25 COMPLETED,
41 STALE, 14 UNAVAILABLE, 2 CANCELLED, 8 UNVERIFIED und 8 CLI-Ablehnungen.
33 Rename-Versuche, 31 native Erfolge (25 COMPLETED, 6 UNVERIFIED),
2 native Verweigerungen mit geändertem Ziel (UNVERIFIED).
Alle 18 synchronisierten Fälle bestanden: 4 Holds vor dem Rename,
6 unbeteiligte Ergänzungen mit COMPLETED, 6 native Erfolge mit
UNVERIFIED und 2 native Verweigerungen mit UNVERIFIED. In allen 18
Fällen wurde ein gewöhnlicher PIG-Schreibzugriff verweigert.
Beide tatsächlichen Gap-Prozessabbrüche erfolgreich zurückgeführt;
sämtliche vollständigen Byte-/ID-Vergleiche bestanden.
MSVC-Handle-Fähigkeit 797/797 (6 zusätzliche Checks), Windows-Scope
111/111, Sequenz 1673/1673, Review 4140/4140, Archiv 22122/22122,
V3-Codec 17754/17754. V2-Bestätigung/Archivbestätigung/Archiv-Ausführung/
Rückführung 57/82/86/61, V3-Bestätigung 75,
V2/V3-Prozessabbruchmatrix 145/383 und V3-Recovery 185 grün.
SVG mit Inkscape 1.4 gerendert und visuell verglichen.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50159763281)
grün, ohne native V3-Ausführung. Keine Produktions-Editor-Integration,
keine historische Echtheitszusage oder Stromausfallgarantie.


## Schema-3-Recovery: rein lesende Bestätigung der terminalen Archivangebote

[PR #230](https://github.com/ixylon88/DescentMaster-Revival/pull/230), Issue #54. Nach der expliziten Original-Rückführung (PR #229) kann der
Benutzer nun für zwei terminale Zustände ein getrenntes V3-Archivangebot
einholen. `(O, ∅, S)` erlaubt KEEP_ORIGINAL, `(S, O, ∅)` KEEP_STAGE
in der Reihenfolge Slot / Backup / Stage. Der Gap `(∅, O, S)`
erlaubt kein Archivangebot. O und S stehen jeweils für exakt gebundene
Objektidentität, Größe und vollständigen SHA-256-Fingerprint.

![Zwei terminale Zustände und eine erneut überprüfte Entscheidung](figures/d1-recovery-archive-v3.svg)

Wie im V2-Modell wählt der Benutzer genau eine Nummer 0 bis 9999
(`DMSR0000.RCV` bis `DMSR9999.RCV`), deren Leaf weder belegtes
Ziel noch Alias einer aufgezeichneten Rolle sein darf. Nur ein
tatsächlich fehlender Leaf im gehaltenen Save-Verzeichnis ist
zulässig; keine Reservierung, kein neuer Archiv-Datenhandle und kein
Ersatzname. Das Scope bleibt auf maximal 13 Keys begrenzt.
Die beiden lesenden Beobachtungen prüfen jeweils das DGSS-Paar,
die Save-Absicht bzw. ausgewählte Restore-Quelle und das gesamte
persistente V3-Ressourcenmanifest. Die exakten 948 Receipt-Bytes,
Identitäten, Scope-Metadaten, Rollen und gewählte Archivnummer müssen
übereinstimmen. V2 vergleicht weiter zusätzlich seine volatilen
Ressourcendigests. Auch ein kohärent neu geschriebenes Manifest oder
eine reine Metadatenänderung zwischen Anzeige und Entscheidung erzeugt
STALE. Während der Benutzer entscheidet, sind alle Handles geschlossen.
Cancel oder inkompatible Wahl verbrauchen das Angebot ohne neue I/O.

MATCHED ist eine erneute rein lesende Bestätigung, keine Erlaubnis,
aus altem Scope direkt einen Rename auszuführen. Original, Stage,
Backup und Receipt bleiben exakt unverändert. Die aktuelle
Validierung bleibt INCOMPLETE (3/3 pending). Erst der getrennte
V3-Archiv-Move darf künftig ein neues gehaltenes Scope für genau
einen no-replace Rename aufbauen.

[Detailvertrag](../file-formats/D1_RECOVERY_ARCHIVE_V3.md),
[gemeinsamer Treiber](../../modern/tools/verify_d1_confirm_recovery_v2.py),
[C89-Modell](../../modern/platform/dms_recovery_archive.c),
[nativer Adapter](../../modern/platform/dms_recovery_binding_win32.c).
Die synthetische Matrix erweitert die V2-Archivbestätigung um den
persistenten V3-Vergleich, echte terminale Prozessabbrüche (5/7) und
aus einem echten Gap (6) explizit zurückgeführte Originale. Beide
Zustände werden für Save und Restore getestet; maximale Ressourcenliste,
verspätete Prioritätsprobes, kohärente Manifeständerung, inkompatible
Schemata und freigegebene Leserschaft sind abgedeckt. Vollständige Byte-
und ID-Vergleiche vor/nach Angebot und Bestätigung.
Lokal GCC 14.2 strikt C89/UBSan: Archiv 28230/28230, Review 4140/4140,
Sequenz 1673/1673, V3-Codec 17757/17757; Python 3.12.16 Syntax geprüft.
**Gemessene Ergebnisse** (Code-Commit
`bca3269bcab464b6d49eef56af6848827b5fe9f4`):
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50163093000)
GCC/Linux und MSVC/x86 grün. Der erste MSVC-Build beanstandete eine
potenziell uninitialisierte V3-Dekoderausgabe (C4701); im geprüften
Commit wird der Ausgabepuffer explizit nullinitialisiert.
Im [nativen Job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50163093000/job/154691023574)
118/118 Beobachtungen: 44 MATCHED (darunter 4 tatsächliche terminale
Prozessabbrüche, 2 tatsächliche Gap-Rückführungen mit anschließender
Bestätigung, 6 kompatible Leser, 2 fehlende Alternativ-HOGs),
44 STALE (darunter 12 Same-Metadata-Ressourcen-/Abhängigkeitsänderungen,
4 neue Prioritätsprobes, 2 reine Metadatenänderungen, 2 kohärent
neu geschriebene Manifeste und 2 Schemawechsel), 24 UNAVAILABLE
(darunter 4 Manifest-Holds vor Anzeige und 4 Schema-Isolationsfälle),
2 CANCELLED, 4 CLI-Ablehnungen. Alle vollständigen Byte-/ID- und
Receipt-Orakel-Prüfungen bestanden. Native Handle-Fähigkeit 799/799
(2 zusätzliche No-I/O-Checks), Windows-Scope 111/111, Sequenz
1673/1673, Review 4140/4140, Archiv 28230/28230, V3-Codec 17754/17754.
V2/V3-Gap-Bestätigung 57/75, V2-Archivbestätigung/-ausführung 82/86,
V2/V3-Rückführung 61/123, V2/V3-Prozessabbruchmatrix 145/383 und
V3-Recovery 185 weiterhin grün. SVG mit Inkscape 1.4 gerendert
und visuell geprüft.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50163092931)
grün, ohne native V3-Ausführung. Keine Produktions-Editor-Integration,
vollständige historische Authentifizierung oder Stromausfallgarantie.


## Schema-3-Recovery: tatsächliche Archivierung des Receipts

[PR #231](https://github.com/ixylon88/DescentMaster-Revival/pull/231), Issue #54. Auf die lesende Bestätigung (PR #230) folgt nun der
experimentelle terminale Archiv-Move. Beide terminalen Zustände
`(O, ∅, S)` und `(S, O, ∅)` bleiben exakt erhalten. Die
ausdrückliche, zum Angebot passende Benutzerentscheidung wird
verbraucht und eine neue gehaltene Beobachtung aufgebaut.
Das gesamte persistente Ressourcenmanifest, die unabhängige
Save-Absicht bzw. Restore-Quelle, die vollständigen 948 Receipt-Bytes
und Identitäten und exakt die ausgewählte freie Archivnummer
müssen passen. Nur das aktive Receipt bekommt DELETE und exklusive
Freigabe; Spielstände, Quelle und Ressourcen werden lesend gehalten.

![Receipt-only Rename mit erneuter Manifestprüfung](figures/d1-recovery-archive-move-v3.svg)

Der einzige erlaubte Move ist
`DMSRCV.BIN → DMSRnnnn.RCV`, ohne Ersetzen. Anders als bei der
Gap-Rückführung ist das Ziel ein nicht im Daten-Cache enthaltener
Leaf. Der generalisierte Single-Move-Scope prüft beide Varianten
mit derselben Logik: Zielname an den verschobenen Handle gebunden,
alter Name fehlt, sämtliche anderen Bindungen unverändert.
Die ursprünglichen Cache-Keys einschließlich des alten Receipt-Namens
bleiben für die gehaltenen Streams erhalten. Die Manifestberechnung
liest die Ressourcen erneut vollständig aus genau diesen Streams
und überprüft die tatsächlichen Bindungen davor und danach.
Ein nativer Erfolg alleine etabliert keinen Abschluss.
Bei späterem Widerspruch UNVERIFIED, auch wenn das Receipt bereits
verschoben wurde. Bei nativer Verweigerung prüft V3 zusätzlich auch
das ursprüngliche Archivziel auf Abwesenheit. Keine Wiederholung,
kein automatischer Ersatzname, keine Rückabwicklung oder Löschung.

Die synthetische Matrix erweitert die V3-Archivbestätigung um
tatsächliche Receipt-Moves, exklusive Receipt-Handles sowie eine
frische unabhängige Feststellung des fehlenden aktiven Receipts.
Sie enthält erneut tatsächliche Prozessabbrüche in beiden terminalen
Zuständen und tatsächliche Gap-Rückführungen. An drei synchronisierten
Testgrenzen (11: vor letzter Prüfung, 12: unmittelbar vor Rename,
13: nach nativem Erfolg) werden für beide Zustände und Save/Restore
mit maximalem Scope neue Prioritätsprobes, fremde Ziel-/Aktivblätter
und unbeteiligte Dateien eingefügt. Gehaltene gewöhnliche
Schreibzugriffe auf Slot/PIG und konkurrierende Lesezugriffe auf das
exklusive Receipt müssen ausgeschlossen sein. Alle Byte-/ID-Befunde
einschließlich fremder Dateien werden verglichen. Keine Freigabe
für den Produktionseditor, keine abgeschlossene Validierung (3/3
pending), keine historische Echtheits- oder Stromausfallgarantie.

[Detailvertrag](../file-formats/D1_RECOVERY_ARCHIVE_MOVE_V3.md),
[gemeinsamer Treiber](../../modern/tools/verify_d1_confirm_recovery_v2.py),
[portables Modell](../../modern/platform/dms_recovery_archive.c),
[nativer Adapter](../../modern/platform/dms_recovery_binding_win32.c).
Lokal GCC 14.2 strikt C89/UBSan: Archiv 30286/30286, Review 4140/4140,
Sequenz 1673/1673, V3-Codec 17757/17757, Struktur 332/332,
Linux-Scope 113/113; Python 3.12.16 Syntax geprüft.
**Gemessene Ergebnisse** (Code-Commit
`075aecdf2a34acec9a0e850787d0f376bd8a323f`):
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50166583733)
GCC/Linux und MSVC/x86 grün.
Im [nativen Job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50166583733/job/154703285978)
214/214 Beobachtungen: 160 Ausführungs-/CLI-Fälle und 54 frische
Kontrollen (kein aktives Receipt). Von den 160: 54 COMPLETED,
56 STALE, 24 UNAVAILABLE, 2 CANCELLED, 16 UNVERIFIED, 8 CLI-Ablehnungen.
70 Rename-Versuche, 66 native Erfolge (54 COMPLETED, 12 UNVERIFIED)
und 4 native Verweigerungen mit geändertem Ziel (UNVERIFIED).
Alle 36 synchronisierten Fälle bestanden: 8 Holds vor dem Rename,
12 unbeteiligte Ergänzungen mit COMPLETED, 12 native Erfolge
mit UNVERIFIED und 4 native Verweigerungen mit UNVERIFIED.
In allen 36 Fällen PIG-/Slot-Schreibversuche und exklusiver
Receipt-Leseversuch verweigert (108 Zugriffsversuche).
Vier echte terminale Prozessabbrüche und zwei tatsächliche
Gap-Rückführungen erfolgreich archiviert; sämtliche vollständigen
Byte-/ID- und Receipt-Orakel-Vergleiche bestanden.
MSVC-Handle-Fähigkeit 805/805 (6 zusätzliche Checks), Scope
111/111, Archiv 30286/30286, Review 4140/4140, Sequenz 1673/1673,
V3-Codec 17754/17754. V2/V3-Gap-Bestätigung 57/75,
Archivbestätigung 82/118, V2-Archiv-Ausführung 86, V2/V3-Rückführung
61/123, V2/V3-Prozessabbruchmatrix 145/383 und V3-Recovery 185
weiterhin grün. SVG mit Inkscape 1.4 gerendert und visuell geprüft.
[Legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50166583507)
grün, ohne native V3-Ausführung.

## Verzeichnisverankerung: Präfixe als eigene Beobachtungen

[PR #232](https://github.com/ixylon88/DescentMaster-Revival/pull/232), Issue #54,
nach [PR #231](https://github.com/ixylon88/DescentMaster-Revival/pull/231).
Der bisher gehaltene Save-/Game-/Restore-Ordner ist nicht gleich
einer Prüfung seiner gesamten Namenskette. Ein gewöhnlicher Endordner
kann beispielsweise über einen Junction-Vorfahren erreicht werden,
ohne selbst das Reparse-Attribut zu tragen. Die neue isolierte
Win32-Fähigkeitsprobe zerlegt einen expliziten absoluten ASCII-Pfad
ohne Normalisierung in seine geordneten Präfixe und untersucht
sie von der Laufwerkswurzel aus.

![Endordner gegenüber Präfixkette](figures/d1-directory-ancestry.svg)

Für k Komponenten unterhalb der Wurzel werden k+1 Handles
erworben und bis zum Abschluss gehalten (maximal 129 in diesem
eng begrenzten Pfadmodell). Der native Zugriff verlangt lesenden
Verzeichniszugriff und Attribute ohne FILE_SHARE_DELETE und
untersucht jeden Leaf mit OPEN_REPARSE_POINT. Ein fehlender,
nicht gewöhnlicher, umgeleiteter oder identitätsmäßig mehrdeutiger
Vorfahre führt zum HOLD, ohne die anschließenden Präfixe zu öffnen.
Bei vollständiger Kette werden gehaltene Objekte und ihre Namen
vor und nach dem synthetischen Prüffenster erneut verglichen.
Keine Verzeichniseinträge werden aufgezählt; keine Spielstands-
oder Receipt-Datei wird durch die Probe geöffnet.

[Detailvertrag und Reproduktion](../file-formats/D1_DIRECTORY_ANCESTRY.md).
Lokal GCC 14.2 strikt C89/UBSan: **3803/3803** Präfixmodellprüfungen;
Python 3.12.16 Syntax geprüft. Die native Matrix ist vorbereitet:
19 Beobachtungen einschließlich tatsächlicher Junction, drei
gleichzeitig erlaubter Leser, drei verweigerter DELETE-Zugriffe
mit Positivkontrollen vor/nach Hold und drei bereits bestehender
DELETE-Handles. Nachtrag vom 18. Dezember 2026: Am abschließenden
Commit `c01745b8c87504d86124c7e052e0a6dd522771a0` waren
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50171602751)
(GCC/Linux und MSVC/x86) und der
[Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50171602733)
grün. Im [nativen Job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50171602751/job/154720820382)
bestanden das Präfixmodell 3803/3803, sämtliche 19 nativen Beobachtungen,
drei konkurrierende DELETE-Holds und drei kompatible Verzeichnisleser;
die synthetischen Bytes und IDs blieben unverändert. Der bisherige
Aktivierungsfähigkeitstest blieb 805/805. Die bisherige Editor-
und Aktivierungslogik bleibt unverändert. Laufwerkszuordnung,
transiente Namespace-Änderungen und die gemeinsame gehaltene
Save-/Game-/Restore-Kette sind noch nicht abgesichert; keine
historische Echtheit, vollständige Recovery-Validierung oder
Schreibfreigabe (pending 3/3).

## Verzeichnisverankerung im gehaltenen Schema-3-Transaktionspfad

Nach PR #232 und der Statusübersicht #233 (Issue #54).
Die isolierte Präfixprobe wird jetzt in den experimentellen Win32-
Save-/Restore-Pfad, die Aktivierung und Recovery integriert.
Schema 1/2 behalten die bisherige Endordnerprüfung; der produktive
Editor bleibt abgekoppelt. Die ausgewählten Pfade werden vor einer
Normalisierung geprüft. Die gehaltene Endordner-ID wird aus der
vollständig wiederbeobachteten Kette gewonnen, nicht aus einem
zusätzlichen isolierten Endordnerhandle.

![Gehaltene Verzeichnisketten in Schema 3](figures/d1-directory-ancestry-v3.svg)

Für Save werden zwei, für Restore drei Ketten gehalten. Gemeinsame
Vorfahren dürfen durch kompatible Handles mehrfach gebunden sein.
Bei Recovery wird der gewählte Restore-Quell-Elternordner nach
Receipt-Erkennung und vor Kandidatenvalidierung hinzugefügt.
Die Ketten bleiben auch über native No-Replace-Moves und den
Abschluss des Dateilesekontexts bestehen. Das Anzeigeangebot gibt
seine Handles frei; die Bestätigung erwirbt sie frisch. Der
948-Byte-Receipt erhält keine zusätzlichen Vorfahren-IDs.
Damit wird weder ein historischer Pfad rekonstruiert noch
handle-relative Auflösung oder Stromausfallsicherheit behauptet.

[Detailvertrag und Reproduktion](../file-formats/D1_DIRECTORY_ANCESTRY_V3.md).
Die neue synthetische native Testmatrix prüft alle drei Rollen,
Junctions mit identischer Ziel-ID, bestehende und konkurrierende
DELETE-Zugriffe, kompatible Leser und unveränderte Bytes/IDs
bei abgelehnten Vorgängen. Positive Aktivierungs-, Rückführungs-
und Archivierungsfälle prüfen die gehaltenen Ketten an
nativen Prüfpunkten. Lokal GCC 14.2 strikt C89/UBSan: 3803/3803
Präfixmodell, 2922/2922 Receipt-Codec, 4140/4140 Recovery-Review
und 30286/30286 Archivmodell (41151 Prüfungen, null Fehler);
Python-Syntax geprüft. Nachtrag 18. Dezember 2026:
[PR #234](https://github.com/ixylon88/DescentMaster-Revival/pull/234),
Code-Commit `1dc5f1d7aabf819ed8f851c1b9af3069f7418858`;
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50253215038)
und [Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50253215043)
grün. Im [nativen Job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50253215038/job/154993398394)
bestanden **51/51** neue Beobachtungen, darunter zwölf gesperrte
Vorbereitungs-/Aktivierungsversuche, drei gesperrte Junction-
Recovery-Prüfungen, sechs nicht verfügbare Moves, drei bestehende
DELETE-Holds und sechs veraltete Angebote; an drei Prüfpunkten
neun verweigerte DELETE-Zugriffe und neun kompatible Leser,
zwei erfolgreiche Recovery-Moves und eine erfolgreiche Aktivierung.
Alle bisherigen nativen Matrizen blieben grün (Fähigkeitsprüfung
805/805).
Die historische Identität und die verbleibende Semantik bleiben
ausdrücklich pending 3/3; keine produktive Schreibfreigabe.

## Aktuelle Installationszuordnung und enges Footer-Profil

[PR #235](https://github.com/ixylon88/DescentMaster-Revival/pull/235) nach PR #234, Issue #54; Abstimmung vom 19. Dezember 2026.
Spielstände und Piloten sind nicht selbständig interpretierbar:
Der Nutzer wählt die Installation explizit; der Editor überprüft den
unterstützten Datenstand und die tatsächlich aufgelösten Ressourcen.
Die Auswahl ersetzt keine Validierung. Eine gescheiterte Prüfung
bedeutet nicht zwangsläufig Korruption oder falsche Nutzerangabe;
auch eine nicht unterstützte Variante ist möglich. Eine lesbare
Vorschau darf bleiben, Bearbeitung bleibt gesperrt. Kein Raten,
keine automatische Ressourcensuche in anderen Installationen,
keine stillschweigende Konvertierung zwischen Versionen.

![Historische Herkunft und aktuelle Validierung](figures/d1-resource-context-profile.svg)

Die aus DGSS v7 fehlende historische Ressourcenidentität wird
nicht nachträglich behauptet. Aus bereits früher gezeigten
A(S,R₁)=A(S,R₂)=wahr mit R₁≠R₂ folgt keine eindeutige Herkunft.
Der heutige Receipt bindet die zum Vorbereitungszeitpunkt
beobachteten Assets, nicht diejenigen zum Entstehungszeitpunkt des
Spielstands. Die vereinbarte spätere Schreibfreigabe darf sich auf
eine vollständig qualifizierte **aktuelle, ausdrücklich gewählte
Installation** beziehen, ohne historische Identität zu behaupten.
Aktuell weiterhin pending 3/3; keine produktive Freigabe.

Der 24-Byte-Footer enthält sechs LE32-Felder. Der
[Detailvertrag](../file-formats/D1_RESOURCE_CONTEXT_PROFILE.md)
belegt die Originalquellen mit Git-Blob-IDs und definiert die
zwei neuen konservativen Profil-Holds: state_game_id != 0
(mehrdeutige Sitzungs-ID, keine sichere Mehrspielerklassifikation)
und Ugly_robot_cheat == 0x00BADA55 (aktive Robotereinfärbung
kann bei einer späteren Kollision einen neuen Modelltexturersatz
auslösen). Die derzeitige Modellprüfung unterscheidet Subobjekt-
und LOD-Kapazitäten; aus dem Textur-Rest allein folgt kein Nachweis
für den neu erzeugten Override. Der ursprüngliche Cheat ist
nicht pauschal defekt; seine aktive Variante wird bis zur
Qualifikation explizit zurückgestellt. Inaktive Textureinstellungen
und übrige Cheatwerte erhalten keine neue Regel. Kein Schreibpfad
oder Receipt-Format geändert. Nach vollständigem Footer und
exaktem EOF verwenden alle in-level Referenzprüfungen dieselben
zwei Holds; reine Formprüfung und Between-Level-Formdiagnose
bleiben unverändert.

Lokal GCC 14.2 strikt C89/UBSan: 379/379 Strukturprüfungen,
27 Installationsbeobachtungen (4 neue Profil-Holds, 3 inaktive
Paint-Fälle weiter INCOMPLETE), je 4 zusätzliche planbezogene Holds
in direkter und gehaltener Review, 31 Paarbeobachtungen
(4 neue Holds; 54 einzelne Kandidatenvergleichsprüfungen).
Streaming-/Guarded-Stage-Regressionsmatrizen bestanden.
Python-Syntax und SVG geprüft. Nachtrag: Code-Commit
`8b2f6c282a419311690d92dd665fa2a9e4b19773`;
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50496551312)
und [Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50496551316)
grün. [MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50496551312/job/155810438582):
379/379 Strukturprüfungen, je vier Footer-Holds in Review und
Recovery-Paarprüfung; 24 Preflight-Holds (je sechs bei V2/V3-
Vorbereitung und Aktivierung) vor jeglicher Stage-/Receipt-Erzeugung,
zwölf Holds trotz konsistenter V3-Receipt-Evidenz in sämtlichen
drei Rotationszuständen. Vollständige synthetische Byte-/ID-
Vergleiche bestanden. Vorige Fähigkeit 805/805 und
Verzeichniskettenmatrix 51/51 grün. Keine privaten Daten oder
neue Spieltests.

Nächster konkreter Semantikpunkt: Lunacy. Die
[Originalroutine](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L725-L765)
setzt beim Aktivieren die Schwierigkeit auf 4 und ersetzt die
Roboterwerte firing_wait und rapidfire_count für Zeile 4 durch
Zeile 1. STATE.C ruft dies beim Laden eines von null verschiedenen
Lunacy-Werts auf. Die aktuelle Ressourcenprüfung nutzt dagegen
die gespeicherte Schwierigkeit und die unveränderten PIG-Zeilen.
Effektive Zeilen separat qualifizieren oder diesen Modus
ausdrücklich zurückstellen; noch keine Codeänderung dafür.

## Lunacy: gespeicherte und effektive Schwierigkeit

[PR #236](https://github.com/ixylon88/DescentMaster-Revival/pull/236), Issue #54, nach PR #235. Der
[Detailvertrag](../file-formats/D1_LUNACY_PROFILE.md) enthält
die genaue Originalquellenzuordnung mit Git-Blob-IDs, die
Testaufrufe und den abgegrenzten neuen Profil-Hold.

![Lunacy-Footer und effektive Schwierigkeitszeilen](figures/d1-lunacy-profile.svg)

Der gespeicherte Schwierigkeitsgrad d und das 32-Bit-Lunacy-Wort s
sind getrennte Felder. In
[STATE.C 917](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L917)
wird zunächst d gelesen, in Zeilen 1055–1057 wird bei jedem
s ≠ 0 die Aktivierung aufgerufen. Ist die Laufzeit zuvor nicht
aktiv, setzt [AI.C 725–759](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L725-L759)
die effektive Schwierigkeit auf 4 und ersetzt pro physischem
Roboterplatz die Werte firing_wait[4] und rapidfire_count[4]
durch die Werte der Stufe 1; frühere Werte und d bleiben im RAM
für die Deaktivierung erhalten. Die restlichen Parameter werden
nicht durch diese Routine umgeschrieben. Der
[Schusszeitplaner](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1237-L1247)
nutzt beide Werte mit der effektiven Schwierigkeit. Ist Lunacy
bereits aktiv, unternimmt der Aktivierungsaufruf nichts.
Bei s = 0 ruft der Footer auch keine Deaktivierung auf.
Der lokale Ladezweig beweist daher weder bei d = 4 noch bei s = 0
einen bestimmten historischen Zustand der laufenden Engine.

**Konkreter Gegenbeweis für die gespeicherte Zeile als alleinige
Prüfgrundlage:** In einem ausschließlich synthetischen Kandidaten
besitzt ein endliches Objekt den überlagerten Parent-Index 350,
also außerhalb der physischen Kapazität. Für den gewählten
physischen Waffendatensatz beträgt die Stärkefolge (0,0,0,0,1).
Die aktuelle Life-Death-Prüfung kann bei positiver Stärke den
Parent-Index als erforderlich erkennen. Die Originalroutine
[FIREBALL.C 288–301](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L288-L301)
verwendet ebenfalls den aktuellen Schwierigkeitsindex für
Schaden und Kraft. Bei sonst gleichen Daten beobachtet der
C89-Kern: d=0/s=0 → INCOMPLETE (pending 3);
d=4/s=0 → RESOURCE (8), object life death payload;
d=0/s=1 → UNSUPPORTED (3), active Lunacy.
Dies ist ein nachgewiesener Unterschied unserer Prüfprädikate,
kein simulierter Spielablauf oder Originalspieltest.

Neue gemeinsame Profilgrenze nach vollständig gelesenem Footer
und exaktem EOF: jedes von null verschiedene LE32-Wort bei
F+20 wird als active Lunacy zurückgestellt. Frühere Fehler
und beide früheren Footer-Holds behalten ihren Vorrang.
Reine Formprüfung, Between-Level-Formdiagnose, alle anderen
Cheatwerte, Format und produktive UI bleiben unverändert.
Auch Stufe 4 plus aktiver Lunacy ist nicht qualifiziert.
Kein Umschreiben auf null, keine Behauptung, der Spielstand
sei deshalb beschädigt.

Lokal GCC 14.2.0 strikt C89/UBSan: 410/410 Strukturprüfungen,
55 Installationsbeobachtungen inklusive 20 Lunacy-Holds
(alle fünf Stufen, je vier Nichtnullwerte), fünf Null-Kontrollen
und drei Beobachtungen des Zeilen-Gegenbeweises.
Je sechs Footer-Holds in direkter und gehaltener Review und
Recovery-Paarprüfung; 33 Paarbeobachtungen mit 58 direkten
Kandidatenvergleichen. Guarded-Stage und Streaming-Matrizen
grün; Python-Syntax und SVG geprüft.
Code-Commit `8c9645594a4d731d325b1c4c00c10d8ae3a948c0`:
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50672069075)
und [Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50672069014)
grün. [MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50672069075/job/156358150003):
410/410 Strukturprüfungen, je sechs Footer-Holds in gehaltener
Review und Recovery-Paarprüfung. Zwölf neue Preflight-Holds
(je drei in V2/V3-Vorbereitung und -Aktivierung; je neun
Footer-Holds insgesamt) vor Stage-/Receipt-Ablage oder Move.
Sechs neue Holds trotz konsistenter V3-Receipt-Evidenz
(drei Rotationszustände × Save/Restore; 18 Footer-Holds
insgesamt); vollständige synthetische Byte-/ID-Prüfungen
bestanden. Fähigkeit 805/805 und Verzeichniskettenmatrix
51/51 weiterhin grün. Keine neuen Originalspieltests
oder Produktionsfreigabe.

## Ghosty, Schnellfeuer und Turbo: unterschiedliche Prüfgrenzen

[PR #238](https://github.com/ixylon88/DescentMaster-Revival/pull/238), Issue #54, nach PR #236. Aktiver Lunacy-Support ist in
[#237](https://github.com/ixylon88/DescentMaster-Revival/issues/237)
für später erfasst. Der
[Detailvertrag](../file-formats/D1_PHYSICS_TIMING_PROFILE.md)
belegt die Originalquellen mit exakten Git-Blob-IDs und
reproduzierbaren synthetischen Testaufrufen.

![Ghosty-Durchgang, Schnellfeuer-Fristen und Turbo-Zeit](figures/d1-physics-timing-profile.svg)

**Ghosty:** Das Physics_cheat_flag im Footer aktiviert den
Modus nur bei exakt 0x00BADA55. In
[FVI.C 1149–1187](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1149-L1187)
erhält die Abfrage des lokalen Spielerobjekts bei einer Seite mit
Kindindex ≥ 0 zusätzlich WID_FLY_FLAG. Es wird keine neue
Verbindung in der Leveltopologie erzeugt; auch die normale
Wandklassifikation bleibt im Aufruf. In
[PHYSICS.C 1053–1094](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L1053-L1094)
entfällt die Korrektur des Spielerobjekts beim Übergang durch
eine geschlossene Tür. Die bisherige statische Segment- und
Positionsprüfung qualifiziert nicht diesen veränderten
Kollisionsablauf; der aktive Modus bleibt vorläufig HOLD.

**Schnellfeuer:** Dieselbe ganze magische Zahl gilt unabhängig
für Laser_rapid_fire. In
[LASER.C 1037–1105](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1037-L1105)
und [1369–1385](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1369-L1385)
wird nicht die Waffen-ID umgeschrieben, sondern fire_wait durch
floor(65536/25)=2621 Roh-Zeiteinheiten ersetzt. Der primäre
Schussplaner kann mehrere fällige Fristen in einer Schleife
nachholen; der sekundäre setzt eine neue Frist. Die primäre
Schleife akkumuliert den Rückgabewert in rval und nutzt ihn in
der Energiekosten-Arithmetik. Unter der ausdrücklichen Modellannahme
einer um D=13107 Roh-Zeiteinheiten überfälligen Frist, positiver
Schrittweite w, ohne Reset/Abbruch bei gleichbleibender Verfügbarkeit,
folgt N=floor(D/w)+1. Bei synthetischem w=16384 gibt das eine,
bei Schnellfeuer sechs fällige Fristen (letzte bei 13105).
Kein globaler Sechs-Schuss-Grenzwert, keine gemessene Schussrate.
Der aktive Modus wird bis zur Qualifikation der zeitabhängigen
Mehrfachpfade zurückgestellt.

**Turbo:** Game_turbo_mode ist dagegen ein Wahrheitswert.
[GAME.C 1283–1298](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1283-L1298)
verdoppelt bei Turbo die Rohzeit e vor der Begrenzung:
RealFrameTime R=2e, FrameTime B=min(13107,max(436,R)).
Die normalen FrameTime-Prädikate bleiben in ihrer bisherigen
Grenze; auch die verstärkten Tastaturwerte werden am
[Ende der Eingabeaufbereitung](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/KCONFIG.C#L2088-L2105)
auf die FrameTime-Grenzen gebracht (Pitch halbe Grenze).
Bei e=9830 ergibt sich ohne Turbo R=B=9830, mit Turbo
R=19660, B=13107. Der
[Reaktor-Countdown](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L791-L851)
addiert jedoch R zur Stationszeit. 15000 Roh-Einheiten vor
der 30-Sekunden-Schwelle überschreitet der hypothetische
Turbo-Schritt diese, der normale Schritt nicht. An der
synthetischen Grenze INT32_MAX−9830 erreicht die normale
Addition das Maximum, die verdoppelte Addition überschreitet es.
Das zeigt unterschiedliche arithmetische Voraussetzungen,
nicht einen nachgewiesenen Absturz im Originalspiel.
Auch ohne Turbo kann R die normale FrameTime-Grenze überschreiten:
die gemeinsame Countdown-Arithmetik ist weiter zu untersuchen.

**Gemeinsame Profilgrenze:** Nach komplettem Footer und EOF
zuerst bisherige drei Holds, dann exaktes Ghosty-Magic bei
F+16, exaktes Rapid-Magic bei F+4, dann Turbo bei 0x143b ≠ 0
*nur* bei zerstört ≠ 0 und vorhandener Typ-3-Station.
Die letztere Bedingung lässt inaktive Countdown-Zustände und
Turbo ohne zugehörigen aktiven Verbraucher in der bisherigen
INCOMPLETE-Prüfung. Das qualifiziert keine späteren Übergänge
oder sämtliche Laufzeitzustände. Cheats_enabled und inaktive
Magic-Lookalikes bleiben unverändert, auch Formdiagnosen und
frühere Fehler. Keine neuen Receipt-Felder, keine Freigabe.

Lokal GCC 14.2.0 mit strikt C89/UBSan: 445/445
Strukturprüfungen, 95 Installationsbeobachtungen inklusive
3 Magic-Holds, 4 inaktiven Kontrollen, 8 Turbo-Countdown-Holds,
22 weiteren Turbo-/Countdown-Kontrollen und 3 Vorrangfehlern.
Je 10 Footer-Holds in direkter und gehaltener Review sowie
Recovery-Paarprüfung; 37 Paarbeobachtungen und 66 einzelne
Kandidatenvergleiche. Guarded-Stage und Streaming-Matrizen,
Python-Syntax und SVG geprüft. Code-Commit
`d34ee2f6d985c347f102a45fe4d8be210dbe37e3`:
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50686114222)
und [Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50686114328)
grün. [MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50686114222/job/156402490588):
445/445 Strukturprüfungen, je 10 Footer-Holds in gehaltener
Review und Recovery-Paarprüfung; 36 neue Preflight-Holds
(je neun in V2/V3-Vorbereitung und -Aktivierung: sechs Magic-
und drei Turbo-Countdown-Fälle), vor Stage-/Receipt-Ablage oder Move.
18 neue Holds trotz konsistenter V3-Receipt-Evidenz
(12 Magic- und 6 Turbo-Countdown-Fälle, drei Rotationszustände ×
Save/Restore) mit passenden Reaktorlevel-Ressourcen für die
Turbo-Fälle. Vollständige synthetische Byte-/ID-Prüfungen bestanden.
Fähigkeit 805/805 und Verzeichniskettenmatrix 51/51 weiterhin grün.
Keine neuen privaten Referenz- oder Originalspieltests.

## Gemeinsame Reaktor-Countdown-Arithmetik: unsichtbarer Reaktor im Boss-Level (PR #239)

Der Hinweis des Nutzers auf Level 27 führt zu einer wichtigen
Unterscheidung: das sichtbare Reaktorobjekt, die Typ-3-Station
und der gemeinsame Zerstörungszustand sind nicht identisch.
Im Einzelspielermodus blendet die
[Levelinitialisierung](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L348-L405)
bei vorhandenem Boss und Reaktor das Objekt durch OBJ_GHOST
und RT_NONE aus, setzt present = 0 und die tote Objektreferenz
auf −1. Der [Boss-Tod](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2433-L2437)
ruft die gemeinsame Zerstörung ohne Objektzeiger auf.
Das [gemeinsame Verfahren](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L207-L229)
schaltet die verknüpften Wände um und setzt das globale
Zerstörungswort vor der Präsenzprüfung. Die Typ-3-Stationen
laufen davon unabhängig: entscheidend ist das Zerstörungswort,
nicht der sichtbare Reaktor oder die Referenz auf sein totes Objekt.
Das erklärt die Erinnerung an unsichtbare Reaktoren; Level 27
selbst wurde in diesem Schritt nicht mit Originaldaten geprüft.

![Physisches oder unsichtbares Reaktorobjekt, gemeinsamer Countdown und Timergrenzen](figures/d1-reactor-countdown-arithmetic.svg)

Sei Q = 65536, d ∈ {0, 1, 2, 3, 4} der gespeicherte
Schwierigkeitsgrad, C = (50−5d)Q, T der rohe
16.16-Stations-Timer (+20 im 40-Byte-Record).
Im [Countdown-Verfahren](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L786-L872)
ist T′ = T + R mit R = RealFrameTime (vor der gewöhnlichen
FrameTime-Klemmung). Die globalen Restsekunden werden als
50−5d−⌊T′/Q⌋ neu bestimmt; bei mehreren Stationen nacheinander,
also keine zwangsläufige Gleichheit von gespeichertem Sekundenwort
und allen Stationstimerwerten. Der Timer startet mit rohem −1,
nicht mit −Q oder 0.

Vor der Schwelle enthält die Quelle das anschließend
überschriebene Zwischenprodukt 327680·⌊T′/Q⌋·(FrameTime & 15).
Für alle 16 möglichen Nibble-Werte konservativ:
436·327680·15 = 2143027200 passt in die negative signed-32-Grenze;
437·327680·15 = 2147942400 nicht. Die positive Seite ist vor
der Schwelle auf 49 Ganzsekunden begrenzt. Die nachfolgende
Division durch 42598 und Größe ×10 sind in ihrem Zweig
enthalten. Ab der Schwelle muss (T′−C)·16 darstellbar sein,
also T′−C ≤ 0x07ffffff. Die spätere Palette-/Todesprüfung
schützt die vorgelagerte Multiplikation nicht.

Daraus folgt der bedingte konservative Snapshot-Bereich
**L = −436Q ≤ T ≤ U(d) = C + 0x07ffffff**.
Für 0 ≤ R ≤ U(d)−T passen Addition und untersuchte
Stationszweige im mathematischen Modell. Bei T = U(d) bleibt
kein Spielraum für positives R. Unterhalb von L ist die
Zurückstellung konservativ: der überschreibende Ausdruck
kann wegoptimiert oder für einzelne Nibbles dennoch unkritisch
sein. Oberhalb U(d) passt keine nichtnegative Addition mehr
in die definierte Flash-Grenze. Das ist keine Aussage über
tatsächliche Maschineninstruktionen des Originalprogramms;
R lässt sich auch ohne Turbo nicht aus dem Snapshot begrenzen.

C89 prüft die bereits gestreamte Station mit einem zusätzlichen
Bool-Wert (keine neuen Reads, keine Heap-Allokation).
Bei zerstört ≠ 0 wird jede Typ-3-Station berücksichtigt.
Frühere Dead-Object- und Restsekunden-Fehler behalten Vorrang;
neuer REFERENCE (7): `reactor station timer arithmetic`.
Formansicht, inaktive Stationen und andere Typen bleiben
unverändert, die separate Turbo-Profilgrenze ebenfalls.
Keine Normalisierung, kein neuer Receipt-Inhalt und keine
produktive Schreibfreigabe. Vollständige Quellen-/Blob-Referenzen,
Formeln und Reproduktion im
[Detailvertrag](../file-formats/D1_REACTOR_COUNTDOWN_ARITHMETIC.md).

Lokal GCC 14.2.0 strikt C89/UBSan: 445/445 Strukturprüfungen,
130 Installationsbeobachtungen (15 neue Holds, 20 unvollständige
Kontrollen), 69 neue Streaming-Fälle inklusive fünf
Schwierigkeitsgraden, inaktiver Stationen, synthetischem
Ghost-Reaktor und zwei Stationen. Direkte/Guarded-Review,
37 Recovery-Paarbeobachtungen / 66 Kandidatenvergleiche und
Guarded-Stage bestanden. Byte-Erhaltung geprüft. Die native
V2/V3-Vorbereitung bzw. -Aktivierung erhält jeweils drei
neue Preflight-Hold-Fälle; kohärente V3-Receipts sechs Fälle
(3 Zustände × Save/Restore). Code-Commit `166f30a10cfbbe42b71adc130595dd9c49935986`:
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50691347320)
und [Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50691347253)
grün. [MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50691347320/job/156419112987):
445/445 Strukturprüfungen, 12 neue Preflight-Holds
vor Stage-/Receipt-Ablage oder Move. Gesamtbeobachtungen:
V2/V3-Vorbereitung 95/151, V2/V3-Aktivierung 99/176,
lesendes V3-Recovery 227 einschließlich sechs neuer Holds
trotz kohärenter Receipt-Evidenz. Synthetische Byte- und
Identitätsprüfungen bestanden.
Keine neuen privaten Referenz- oder Originalspieltests.

Nächster konkreter Verbraucher: die Rotationsgeschwindigkeits-
Addition beim Schütteln des Spielerschiffs durch den Countdown,
einschließlich mehrerer nacheinander ausgeführter Stationen.

## Reaktor-Countdown: Schütteln des Schiffs und asymmetrische Rotationsimpulse (PR #240)

Die
[Countdown-Routine](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L798-L872)
verändert rotvel.x (Pitch) und rotvel.z (Bank), nicht rotvel.y
(Heading). In der 264-Byte-Objektstruktur liegt der Movement-Union
bei +94, der Vektor der Rotationsgeschwindigkeiten darin bei +36
(X/Y/Z folglich +130/+134/+138). Die Routine prüft den Movement-Tag
nicht; deshalb betrachtet sie tatsächlich diese rohen Union-Werte.
Wir lesen sie beim ohnehin gestreamten referenzierten Spielerobjekt
(Player.objnum) und nehmen nicht pauschal Objektslot 0 an.

![Asymmetrische Zufallsimpulse und fortgesetzte Typ-3-Stationsfolge](figures/d1-reactor-rotation-arithmetic.svg)

Sei Q = 65536 und s das globale Restsekundenwort beim Eintritt
in eine Station. Die bereits vorhandene arithmetische Prüfung
stellt s < −32751 zurück. Mit nach oben auf 16 begrenztem s,
einem 15-Bit-Zufallswert r ∈ [0,32767], und dem
[Original-Festkommaprodukt](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L107-L110)
(IMUL, SHRD um 16 Bits) ergibt sich

    A(s) = 12288 + 2048(16 − min(s,16))
    k(s,r) = ⌊(r−16384) A(s)/Q⌋

Der Shift nach dem vorzeichenbehafteten breiten Produkt
rundet negative Bruchteile nach unten, nicht gegen null.
A ist positiv und durch 4 teilbar. Die monotonen Extrema sind
−A/4 und A/4−⌈A/Q⌉, also nicht exakt symmetrisch. Das
breite Produkt ist kein 32-Bit-Zwischenprodukt; sein geshiftetes
Ergebnis ist darstellbar. Erst die Addition zum bereits
gespeicherten rotvel-Wert braucht separaten Spielraum.

| s | A (roh) | k_min | k_max |
|---:|---:|---:|---:|
| ≥16 | 12288 | −3072 | +3071 |
| 0 | 45056 | −11264 | +11263 |
| −4 | 53248 | −13312 | +13311 |
| −32751 | 67119104 | −16779776 | +16778751 |

Ein noch interessanterer Effekt tritt bei mehreren Typ-3-Stationen
auf: der erste Aufruf verwendet das gespeicherte s; danach wird
es aus seinem eigenen aktualisierten Timer T′ bestimmt.
Die nachfolgende Flash-Prüfung löst Tod bei einem Flash-Wert
größer 64 aus. Ohne diese Beendigung des alten aktiven Countdowns
gilt im bereits bedingt begrenzten Timer-Modell
T′ < C + 65Q/16 und s_neu = (50−5d)−⌊T′/Q⌋ ≥ −4.
Unterhalb der Schwelle gilt diese Schranke ebenfalls.
Der normale Tod in der zerstörten Mine endet oder wechselt Level,
wobei [AdvanceLevel](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1216-L1222)
das Zerstörungswort zurücksetzt. Der Ablauf wird nicht simuliert.
Im selben fortgesetzten Countdown muss man deshalb nicht
das erste s n-mal verwenden: je weitere Station reichen
−13312/+13311 im konservativen Modell (beliebige Zufallsfolge).

Für n = 1…50 aktive Stationen reservieren wir auf jeder der
beiden Achsen

    D = A(s)/4 + (n−1)·13312
    P = A(s)/4 − ⌈A(s)/Q⌉ + (n−1)·13311
    INT32_MIN + D ≤ rotvel ≤ INT32_MAX − P

Damit passen auch die Teilsummen der betrachteten Impulse.
Die maximalen Reserven sind D=17432064 und P=17430990.
Die gemeinsame Prüfung hält mit REFERENCE (7),
`reactor rotation arithmetic`, nach den früheren drei
Reaktorprüfungen. Unsichtbarer Reaktor, Nichtpräsenz sowie
Sentinel für das tote Objekt spielen keine Rolle. Y, andere
Objekte, nicht zerstörter Zustand und fehlende Typ-3-Stationen
werden von diesem Prädikat nicht eingeschränkt. Zwei zusätzliche
vorzeichenversetzte 32-Bit-Werte, keine neuen Reads oder
Heap-Allokation, keine Erweiterung des Receipts.

**Modellgrenze:** Laut
[GAME.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4034-L4046)
läuft die gewöhnliche Objektbewegung vor den Stationsaufrufen.
Wir haben also nur ein bedingtes Prädikat für den gespeicherten
Eingangswert und unveränderte lokale Spieleridentität, keine
Garantie, dass exakt dieser Wert zur Laufzeit in die Addition
eingeht. Die Zuordnung des beim Levelstart gesetzten ConsoleObject
zum später restaurierten Player.objnum bleibt getrennt zu
qualifizieren. Andere Physik, Kollisionen, Steuerung,
Levelwechsel und künftige Zeitschritte sind nicht simuliert;
auch der frühere RealFrameTime-Vorbehalt bleibt. Keine produktive
Schreibfreigabe. Vollständige Quellen-/Blob-Referenzen,
Formeln und Reproduktion im
[Detailvertrag](../file-formats/D1_REACTOR_ROTATION_ARITHMETIC.md).

Lokal GCC 14.2.0 strikt C89/UBSan: 445/445 Strukturprüfungen,
149 Installationsbeobachtungen (9 neue Holds, 10 unvollständige
Kontrollen), 91 neue Streaming-Fälle (64 einzelne X/Z-Grenzfälle,
sieben Inaktivitäts-/Nichtspieler-/Ghost-/Vorrangfälle und
20 Fälle mit zwei beziehungsweise 50 Stationen).
Unabhängiges Modell prüft alle 32768 Zufallswerte je acht
Sekunden-Eingaben und die Flash-Grenze. Direkte/Guarded-Review,
37 Recovery-Paarbeobachtungen / 66 Kandidatenvergleiche und
Guarded-Stage bestanden, Byte-Erhaltung geprüft.
Native V2/V3-Vorbereitung bzw. -Aktivierung: je drei zusätzliche
Preflight-Holds; V3-Recovery: sechs zusätzliche kohärente
Receipt-Fälle. Code-Commit `0dca3e0f2f74acc39eeefe10df522f7a1a3f7704`:
[Modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50693528512)
und [Legacy-Build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50693528549)
grün. [MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50693528512/job/156426005369):
445/445 Strukturprüfungen, 12 neue Preflight-Holds
vor Stage-/Receipt-Ablage oder Move. Gesamtbeobachtungen:
V2/V3-Vorbereitung 98/154, V2/V3-Aktivierung 102/179,
lesendes V3-Recovery 233 einschließlich sechs neuer Holds
trotz kohärenter Receipt-Evidenz. Synthetische Byte- und
Identitätsprüfungen bestanden.
Keine neuen Originalspiel-/Privatdaten-Tests.

Nächster konkreter Verbraucher: die gewöhnliche
Rotationsintegration des Spielerschiffs mit reziproker Masse,
Rotationsbeschleunigung, Drag und Bankwinkel.

## D1: Normale Rotationsintegration des lokalen Spielers (PR #241)

[PR #241](https://github.com/ixylon88/DescentMaster-Revival/pull/241).
Der Countdown-Rotationsimpuls ist nicht der einzige Verbraucher der
Rotationsgeschwindigkeit. Schon die normale Physik integriert sie in
Schritten von 1/64 s. Die genaue Quelltextbindung (DOS-Revision
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`, PHYSICS.C 450–549,
FIX.H/FIX.INC, GAME.C und VECMAT.ASM mit exakten Blob-IDs) und die
Datensatzoffsets stehen im
[Rotationsintegrationsvertrag](../file-formats/D1_PLAYER_ROTATION_INTEGRATION.md).

Sei Q = 65536, M(a,b) = floor(ab/Q). Für die aktive Drehbewegung
des referenzierten lokalen Physik-Spielers bei nichtverschwindendem
Drag gilt D = trunc(5·drag/2); der vorangehende Faktor 5 darf
nicht überlaufen. Das gewöhnliche kontraktive Profil beschränkt
den positiven Rohwert des Drag auf 1 bis 26214 (0 < D < Q).
Andere darstellbare Werte werden als nicht unterstützt gehalten,
nicht als erwiesen korrumpiert. Ist das Schubflag gesetzt, gilt:

    B = floor(Q²/mass)
    a = M(rotthrust,B)

Die Reziprokdivision der Engine benötigt einen darstellbaren
vorzeichenbehafteten Quotienten: mass = −1, 0, 1, 2 scheitert;
−2 ist rechnerisch darstellbar, aber negative Masse liegt außerhalb
des normalen Profils. Für mass ≥ 3 lässt sich der Quotient mit dem
Rest der Division von UINT32_MAX exakt in C89 bilden. Die Prüfung
verwendet die bereits für die Geometrie geprüfte Multiplikation.

Für F = FrameTime, N = floor(F/1024), r = F mod 1024, k = 64·r
berechnet die Engine jede der drei Achsen getrennt:

    v_(i+1) = M(v_i + a, Q−D)
    v_out   = M(v_N + M(a,k), Q−M(k,D))

Alle Skalierungen kontrahieren in diesem Profil; zu prüfen sind
also insbesondere die Additionen. Bei F_max = 13107 entstehen zwölf
volle Schritte und ein Rest von 819. Jeder kürzere Frame ist
ein Präfix derselben vollen Schritte und eine Teiladdition zwischen
0 und a; beim zwölften Schritt liegt der Rest zwischen 0 und dem
bereits geprüften maximalen Rest. Damit genügt der längste Pfad für
alle gewöhnlichen F von 436 bis 13107, ohne zehntausend C89-Läufe.
Ohne Schubflag werden nur kontraktive Faktoren multipliziert;
Reziprokmasse und Schubaddition sind dann nicht Teil dieses Zweigs.

![Rotationsintegration mit geprüftem Präfix und verbleibendem Teilschritt](figures/d1-player-rotation-integration.svg)

Ein exakter Grenzfall: mass = Q, drag = 1, a = 100000 und
v = 2146990032 bestehen den gesamten Zeitbereich. Ein einziges
zusätzliches Rohwert-Inkrement überläuft erst bei F = 13107
in der letzten Teiladdition; die zwölf Vollschritte bestehen.
Der negative Gegenfall ist v = −2146990020 und v−1.
Die unabhängige Python-Referenz prüft jeweils den gesamten
zulässigen F-Bereich. Lokale GCC/C89/UBSan-Prüfung: 445/445
Struktur-, 47/47 Normalen-/Arithmetikeinzelprüfungen, 61 neue
Streaming-Fälle, 163 Installationsbeobachtungen (8 neue Holds,
6 neue Incomplete-Kontrollen). Geometriemodell: 20000 Normalen- und
40000 Distanzvergleiche; 15/15 Seiten- und 59/59 Punkttests.
Die nativen V2/V3-Präparations- und Aktivierungsmatrizen ergänzen
je drei Holds, die kohärente V3-Receipt-Recovery sechs.
CI des Implementierungs-Commits `76f9d89f14dacf16d635047005797b50c2245f95`:
[modern (GCC/Linux, MSVC/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50766608074)
und [Legacy (Open Watcom/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50766608276)
bestanden. Das
[MSVC-Protokoll](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50766608074/job/156658777925)
belegt 101/157 Präparations- und 105/182 Aktivierungsbeobachtungen
(V2/V3, jeweils drei zusätzliche Holds vor Erzeugung/Rotation)
sowie 239 kohärente V3-Recovery-Beobachtungen (sechs neue Holds).

Grenze der Aussage: Nur gespeicherte Eingänge, nicht die tatsächliche
Steuerung nach dem nächsten Control-Aufruf. Die 16-Bit-Winkelphase,
Banking, Orientierungs- und Normalisierungsmatrizen sowie die
Kopplung an den späteren Countdown-Impuls bleiben offen. Der
Banking-Sollwert ist −M(rotvel.y,0x2762), der maximale Rollschritt
M(0x2000,F) ≤ 1638. Winkelverengung darf nicht ohne Untersuchung
der Kreissemantik als Korruption gelten. Keine neuen Originalspiel-
oder privaten Referenztests und keine produktive Schreibfreigabe.

## D1: Zyklisches Banking und Multiplikation der Orientierungsmatrix (PR #242)

[PR #242](https://github.com/ixylon88/DescentMaster-Revival/pull/242).
Ein Winkel ist nicht einfach eine Zahl mit einem kritischen Vorzeichenwechsel.
Der 16-Bit-Typ fixang bildet den Vollkreis auf Q = 65536 Phasen
ab; ein Schritt entspricht 360°/65536 ≈ 0,00549°. Die Engine
verarbeitet dessen High- und Low-Byte als
nichtnegative Tabellenposition und Interpolationsanteil. Die
exakten acht Quelltext-Blobs und der lesende Nachweis stehen im
[Banking-Vertrag](../file-formats/D1_PLAYER_BANKING_ORIENTATION.md).
Für eine Phase n sei A(n) = ((n+32768) mod 65536)−32768.
Das ist die vorzeichenbehaftete Repräsentation des Kreises,
nicht die Forderung, dass ein ungekürztes Zwischenprodukt in 16 Bit
passen muss. Bei gewöhnlichem F = 436..13107 bleiben alle
M(v,F) für darstellbares vorzeichenbehaftetes 32-Bit-v in 32 Bit
(Extrema −429490176 und +429490175).

Für Banking berechnet die Engine den Sollwert
t = A(−M(v_y,0x2762)). Der ungekürzte Sollwert liegt in
[−330366975,330366976]. Der Rest des Updates ist:

    d = A(t−b)
    c = floor(F/8), also 54..1638
    s = clamp(d,−c,c)
    b_neu = A(b+s)

Die absolute Differenz wird erst nach der Phasenverengung gebildet.
Zwischen b=32767 und t=−32768 liegt genau ein positiver
Winkelschritt, in der Gegenrichtung genau ein negativer. Für
die exakte Halbkreis-Differenz d=−32768 wählt die Engine die
negative Richtung (labs auf 32-Bit-long). Keine dieser
Phasenverengungen ist für sich ein Korruptionsbefund.

![Kreisphase, Banking und gewichtete Grenzen der Orientierungsmultiplikation](figures/d1-player-banking-orientation.svg)

Die Engine entfernt zunächst den alten Bankwinkel, multipliziert
die Orientierung mit der aus Pitch, Bank und Heading gebildeten
Drehmatrix, und wendet gegebenenfalls den neuen Bankwinkel an.
PF_TURNROLL steuert das Update, nicht das Entfernen/Wiederanwenden
eines bereits gespeicherten Bankwinkels. Die Rotationsroutine ist
auch bei Drag=0 aktiv; ein Bankwinkel allein aktiviert sie dagegen
nicht. Die 3×3-Orientierung liegt im Objekt ab +30 als drei
Spalten rvec, uvec, fvec vor.

Aus den tabellenbasierten Sinus-/Kosinuswerten in [−Q,Q] folgen
komponentenweise ausreichende Schranken: Die allgemeine Drehmatrix
hat an vier Stellen einen Betrag von höchstens 2Q, an fünf
Stellen höchstens Q. Eine reine Bankmatrix lässt f unverändert
und beschränkt die ersten beiden Einträge des Ergebnisses auf
|r|+|u|. Beim allgemeinen Produkt lauten die Schranken
2|r|+|u|+2|f| für die ersten beiden Ergebnisse sowie
|r|+|u|+|f| für das dritte. Anders als bei drei getrennten
Festkommaprodukten summiert die Engine die breiten Ganzzahlprodukte
und schiebt erst anschließend um 16 Bit.

Durch Einsetzen der Schranken ergibt sich für jede mathematische
Zeile (r,u,f) ein ausreichendes Budget S=2147483647:

| Gespeicherter Zustand | Prüfbedingung |
|---|---|
| Bankwinkel=0, PF_TURNROLL aus | 2|r|+|u|+2|f| ≤ S |
| Bankwinkel=0, PF_TURNROLL an | 4|r|+2|u|+4|f| ≤ S |
| Bankwinkel≠0, Flag beliebig | 6|r|+6|u|+4|f| ≤ S |

Die Zwischensummen sind ebenfalls begrenzt; die C89-Prüfung
zieht die gewichteten Beträge vom Restbudget ab und schützt
jede Multiplikation vorab mittels Division. Kein Raten eines
Winkels, keine Trigonometrie in C89 und kein 64-Bit-Hosttyp.
Ein überschrittenes Budget ist kein Beweis eines tatsächlichen
Überlaufs, sondern ein bewusst konservativer UNSUPPORTED-Hold.
Insbesondere ist es keine Orthogonalitätsprüfung der Basis.

Lokales Modell (Python 3.12.16): acht exakte Originalquelltext-Blobs,
321 Tabellenworte im Bereich [−16384,16384], sämtliche 65536
interpolierten Phasenpaare und 65536 reinen Bankmatrizen;
12000 stichprobenartig ausgewählte kombinierte Zeilenprodukte.
Öffentlicher Streaming-Test: 131072 zyklische Bankübergänge
(alle relativen Phasen an beiden Schrittgrenzen), 141 neue
C89-Matrixbudgetfälle inklusive Zeilen-/Spaltenlayout, beider
Vorzeichen, Teilzweigen und inaktiven Kontrollen. GCC 14.2.0
(C89/UBSan): 445/445 Strukturprüfungen, 174 Installationsbeobachtungen
(5 neue Holds, 6 Incomplete-Kontrollen), übrige Streaming-, Review-,
Recovery-Paar- und Stage-Prüfungen bestanden. Native V2/V3
Präparation und Aktivierung ergänzen je drei Holds; die kohärente
V3-Receipt-Recovery ergänzt sechs. CI des Implementierungs-Commits
`59e326202d9a10353c5d220bbfc2c1698c917a3e`:
[modern (GCC/Linux, MSVC/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50777129193)
und [Legacy (Open Watcom/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50777129178)
bestanden. Das
[MSVC-Protokoll](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50777129193/job/156693964717)
belegt 445 Strukturprüfungen ohne Fehler, 104/160 Präparations- und
108/185 Aktivierungsbeobachtungen (V2/V3, jeweils drei zusätzliche
Holds vor Erzeugung/Rotation) sowie 245 kohärente V3-Recovery-
Beobachtungen (sechs neue Holds).

Die Normalisierung in check_and_fix_matrix bleibt offen:
Die Engine rekonstruiert aus Vorwärts- und Aufwärtsvektor die
Basis neu und hat Fallbacks bei degenerierten Vektoren. Die
hier nachgewiesenen Schranken allein qualifizieren weder diese
Rekonstruktion noch mögliche Nullvektoren, Orthogonalität oder
den tatsächlichen Folgezustand. Keine neuen Originalspiel-
oder privaten Referenztests und keine produktive Schreibfreigabe.

## D1: Normalisierung der Orientierungsmatrix und Fallback (PR #243)

[PR #243](https://github.com/ixylon88/DescentMaster-Revival/pull/243).
Die Engine verwendet die nach dem Banking erhaltenen Vorwärts-
und Aufwärtsvektoren, nicht den alten Rechtsvektor, um die
Basis neu aufzubauen. Der
[Normalisierungsvertrag](../file-formats/D1_PLAYER_ORIENTATION_NORMALIZATION.md)
bindet die Untersuchung an neun exakte Quelltext-Blobs der
DOS-Revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`:
PHYSICS.C 302–309 und 455–549, VECMAT.ASM 585–626,
699–774 und 1036–1133, FIX.ASM 928–945 und 1163–1323,
FIX.INC 74–85 sowie die Layout- und Phasenquellen des
vorherigen Schritts.

Für Q=65536 und S=2147483647 lautet der Rohwert der
Festkomma-Normalisierung:

    N = x²+y²+z²
    m = gerundete ganzzahlige Wurzel(N)
    v'_i = trunc(Q·v_i/m)  für m ≠ 0.

Anders als die Multiplikation rundet die vorzeichenbehaftete
Division gegen null. Die Quadrate werden breit addiert. Liegt
N ≤ S², passt die gerundete Wurzel in 32 Bit; sie ist mindestens
so groß wie der maximale Komponentenbetrag. Jede normalisierte
Komponente bleibt somit in [−Q,Q]; ein nichtverschwindender
Vektor bleibt nichtverschwindend. Die Quelle hat eine Newton-
Iteration mit byteweise bestimmtem Startwert. Die 256
Starttabellenwerte sind max(1,floor(sqrt(i))); die Prüfroutine
verifiziert sie und die maximalen ersten DIV-Quotienten
sämtlicher Longword-Buckets. Für den Quad-Pfad ist der Startwert
entweder 65536 (N in [2³¹,2³²)) oder mindestens die halbe
reelle Wurzel. Die Details und Grenzen des Newton-/IDIV-Nachweises
stehen im technischen Vertrag.

![Normalisierung, Basisrekonstruktion und Sonderpfad](figures/d1-player-orientation-normalization.svg)

Zunächst normalisiert die Engine f zu z und u zu y, berechnet
x = y × z, normalisiert x und berechnet y erneut als z × x.
Wird dagegen y oder das quantisierte Kreuzprodukt null, ist
das ausdrücklich kein zwingender Fehler. Die Engine baut die
Basis allein aus z auf: Sie normalisiert z nochmals; für einen
exakt vertikalen Vektor verwendet sie einen festen Rechtsvektor
und einen entsprechend vorzeichenbehafteten Aufwärtsvektor.
Sonst bildet sie den Rechtsvektor durch Normierung von
(z_z,0,−z_x) und den Aufwärtsvektor mit z × x.
Fehlt bereits die Vorwärtsrichtung, kann keine solche Basis
abgeleitet werden. Der ursprüngliche Nullvektor-Fehlerpfad
liefert keine definierte neue Matrix für die Zuweisung des
Aufrufers. Kreuzprodukte aus normierten Komponenten haben
Beträge ≤ 2Q; die nachfolgenden Wurzel- und Divisionsschritte
liegen damit weit innerhalb des sicheren Bereichs.

### Zwei verschiedene mathematische Voraussetzungen

Die Zeilenbudgets B_i aus dem vorigen Arbeitspaket beschränken
jede Komponente beider Eingabevektoren. Jetzt prüfen wir auch
B₁²+B₂²+B₃² ≤ S² mit den vorhandenen zwei 32-Bit-Limbs.
Die Grenze ist hinreichend, nicht die genaue Menge aller
darstellbaren gerundeten Wurzeln.

Ein separater Nachweis sichert die Nichtnullrichtung.
Wenn alle gespeicherten Drehgeschwindigkeiten in [0,5] liegen
und kein Drehschub angewandt wird, bleiben sie unter der gewöhnlichen
Kontraktion in diesem Bereich. 5·13107 < Q, daher werden
alle Winkelinkremente null. Reine Bankdrehungen lassen die
Vorwärtsspalte exakt unverändert. Damit genügt hier ein
nichtverschwindender gespeicherter Vorwärtsvektor, auch wenn
der Aufwärtsvektor fehlt oder parallel ist.

Für den allgemeinen Winkelpfad verwenden wir eine hinreichende
Konditionierung der gespeicherten Matrix A. Innerhalb |A_ij|≤2Q
müssen die Diagonalelemente der exakten Gram-Matrix AᵀA
mindestens Q²/2, ihre Nichtdiagonalelemente betragsmäßig
höchstens Q²/8 sein. Aus 2|v_i v_j|≤v_i²+v_j² folgt:

    ||A v / Q||² ≥ ||v||² / 4.

Die tatsächlichen Sinus-/Kosinus-Tabellen erfüllen für alle
65536 Phasen max(|sin|,|cos|) ≥ Q/2. Die Roh-Vorwärtsspalte
der allgemeinen Drehmatrix hat deshalb Länge ≥ Q/4. Eine
optionale vorangestellte Bankdrehung verkleinert die ideale
Länge höchstens um den Faktor 1/2, ebenso die konditionierte
gespeicherte Matrix. Die ideale Ausgangslänge beträgt also
mindestens Q/16 = 4096. Die beiden Festkommaprodukte verursachen
einen Fehler von weniger als vier Rohwerten je Komponente,
also weniger als 4√3 in der euklidischen Norm. Ein am Ende
erneut angewandter Bankwinkel verändert die Vorwärtsspalte
nicht. Die Richtung kann daher unter diesen Voraussetzungen
nicht durch Rundung verschwinden. Das ist ein hinreichender
Nachweis, kein Test auf perfekte Orthogonalität.

Außerhalb der nachgewiesenen Bereichs- oder Konditionierungs-
profile wird UNSUPPORTED gehalten; REFERENCE gilt für das
belegte Nullwerden der Vorwärtsrichtung (Nullmatrix oder
invariante Nullspalte). Die früheren Multiplikationsdiagnosen
bleiben vorrangig. Die öffentliche Testbasis verwendet jetzt
für den synthetischen Spieler explizit eine Identitätsmatrix;
vorherige Matrixbudgetfälle bleiben prüfbar, auch wenn ein
damals nur betragsmäßig akzeptierter degenerierter Fall nun
eine spezifische Normalisierungsdiagnose erhält. Keine
automatische Reparatur des Spielstandes.

Auch berechenbare sehr kleine Rohvektoren müssen nicht exakt
normiert sein: (1,1,1) liefert m=2 und (32768,32768,32768),
also die reelle Länge √3/2. Die Prüfung garantiert keine
perfekte Orthogonalität der Ergebnisbasis.

### Testevidenz

Python 3.12.16: 165906 Wurzelvergleiche einschließlich der
32-Bit-Grenzen, 12022 Rekonstruktionsmodelle, neun exakte
Quelltext-Blobs, 256 Wurzelstartwerte, 65536 interpolierte
Phasenpaare und reine Bankmatrizen, 12000 bereits bekannte
kombinierte Zeilenprodukte und 12000 neue stichprobenartig
getestete konditionierte Vorwärtsspalten. Lokal GCC 14.2.0
(C89/UBSan): 445/445 Struktur-, 62/62 Normalen-/Arithmetiktests,
20000 Normalen- und 40000 Distanzvergleiche; 68 neue Streaming-
Fälle, alle 141 vorherigen Zeilenbudgetfälle mit den neuen
Diagnoseerwartungen, 182 Installationsbeobachtungen (4 neue
Holds, 4 Incomplete-Kontrollen). Vorherige Streaming-, direkte
und gehaltene Review-, Recovery-Paar- und Stage-Prüfungen
bestanden. Das öffentliche Wurzel-/Basismodell ist zusätzlich
in der Linux-CI eingebunden. Die V2/V3-Präparation und
Aktivierung ergänzen je drei Holds, kohärente V3-Recovery
sechs weitere. CI des Implementierungs-Commits
`147df473556a2a867ed73258884f6af585201ee4`:
[modern (GCC/Linux, MSVC/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50780837098)
und [Legacy (Open Watcom/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50780837577)
bestanden. Das
[Linux-Protokoll](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50780837098/job/156706531705)
bestätigt 445/445 Struktur-, 62/62 Arithmetikprüfungen, 68 neue
Streaming-Fälle sowie 165906 Wurzel- und 12022 Basisvergleiche.
Das [MSVC-Protokoll](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50780837098/job/156706531191)
belegt 445/445 Strukturprüfungen, 107/163 Präparations- und 111/188
Aktivierungsbeobachtungen (V2/V3, jeweils drei zusätzliche Holds
vor Erzeugung/Rotation), 251 kohärente V3-Recovery-Beobachtungen
(sechs zusätzliche Holds). Keine Originalspiel- oder privaten
Referenztests.

Die Untersuchung ist auf den vorhandenen bedingten
Rotations-Snapshot des referenzierten lokalen Physik-Spielers
beschränkt. Ergebnisorthogonalität, die tatsächliche nächste
Steuerung, lineare Physik, weitere Orientierungsverbraucher
und der spätere Countdown-Impuls bleiben getrennt. Keine
produktive Schreibfreigabe.

### PR #244 – Lineare Bewegung: vom Schub zum ersten gewünschten Zielpunkt

[PR #244](https://github.com/ixylon88/DescentMaster-Revival/pull/244) ·
[Formatvertrag](../file-formats/D1_PLAYER_LINEAR_INTEGRATION.md) ·
[Reproduktion](../../modern/tools/README.md#d1-ordinary-player-linear-integration) ·
[Issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).

Nach der Rotation (und vor der ersten Kollisionsprüfung) folgt
die lineare Bewegung. Der referenzierte lokale Physik-Spieler
besitzt dafür die lineare Geschwindigkeit (+94), den linearen
Schub (+106), Masse (+118) und Widerstand (+122). Die drei
Komponenten werden voneinander unabhängig in 16.16 verarbeitet.
PHYSICS.C 590–680 im bereits gepinnten DOS-Quelltext
(`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`,
Blob `604b1fbc8448004ef84a8854af2d1d0951a66397`)
enthält den wichtigen Unterschied: Bei der Rotation wird der
Widerstand mit 5/2 multipliziert; linear geht der gespeicherte
Widerstand direkt ein. Eine lineare Bewegung allein kann daher
auch einen Widerstand bis Q = 65536 innerhalb des
Kontraktionsprofils verwenden. Der Widerstand 0 überspringt
den Schub-/Dämpfungszweig im Release-Pfad ganz. Die äußere
Prüfung der sechs Rohwerte bleibt davon unabhängig.

![Schub, Widerstand und Positionsintegration: der längste Frame muss nicht den größten Weg erzeugen](figures/d1-player-linear-integration.svg)

Die volle Rechenkette pro Achse lautet (Q = 65536,
M(x,y) = floor(xy/Q), D = linearer Widerstand):

    B = floor(Q²/m), a = M(Schub,B)
    v_(i+1) = M(v_i + a, Q-D)
    v_neu = M(v_N + M(a,k), Q-M(k,D))
    Δp = M(v_neu,F)
    p_Ziel = p + Δp

N = floor(F/1024), k = 64(F mod 1024). Mit aktivem
Schub verwendet die Validierung nun den gleichen
C89-Helfer für die Masse und das geprüfte Schrittpräfix
wie bei der Rotation: zwölf volle Schritte und ein
maximaler Rest (k = 52416). Ohne Schubflag wird der
gesamte Dämpfungsfaktor vor der einmaligen Skalierung
der Geschwindigkeit aufgebaut; die Masse wird dann
nicht interpretiert. Das ist bei Festkommarundung
nicht gleichbedeutend mit wiederholtem Dämpfen der
Geschwindigkeit.

Bei Masse Q, Widerstand 1 und Schub +100000 ist die
Anfangsgeschwindigkeit 2146596816 in jedem normalen
Zeitschritt noch berechenbar. Schon 2146596817
überläuft erst bei der Restaddition am längsten
Frame (F = 13107). Negativ liegt die Grenze bei
-2146596804 bzw. -2146596805. Die beiden Grenzfälle
wurden für sämtliche 12672 zulässigen FrameTime-Rohwerte
unabhängig nachvollzogen.

#### Längstes Präfix ist nicht längster Weg

Der ursprüngliche Code prüft keine feste Zielpunktgrenze,
sondern berechnet in PHYSICS.C 687–749 vor dem FVI-Aufruf
den Zielpunkt als Summe aus Position und integriertem
Weg. Ein kurioser Gegenbeweis für die Verwendung einer
einzigen maximalen FrameTime: v₀=Q, D=Q, kein Schub.
Bis F=1024 ist der Rohweg floor(F(1-F/1024)); bei
F=512 erreicht er 256 Rohwerte, ab F=1024 ist er null.
Auch bei F=13107 ist der Weg also null. Der graphische
Ausschnitt zeigt die idealisierte Kurve mit ganzzahliger
Abrundung. Dieses Beispiel ist ein mathematisches Modell,
kein Test im Originalspiel.

Deshalb führen wir neben der exakten Berechnung bei
F=13107 ein konservatives Intervall [L,H] mit L≤0≤H
aller möglichen Geschwindigkeitskomponenten. Beginnend
mit 0 und v₀ schließt es jedes geprüfte ungedämpfte
Additionsresultat sowie den maximalen Rest ein.
Jeder kürzere Teilrest liegt zwischen diesen
Endpunkten, die nachfolgende Dämpfung zieht ihn
in Richtung null. Damit gilt für jeden normalen Frame:

    M(L,13107) ≤ Δp(F) ≤ M(H,13107)

Die Addition beider Grenzen zur gespeicherten
Position muss in signed 32 Bit darstellbar sein.
Ein tatsächlich überlaufender Zielpunkt bei F=13107
wird als REFERENCE diagnostiziert. Ist nur das
Intervall zu groß, bleibt der Snapshot UNSUPPORTED:
Ein Zwischenframe könnte gefährlich sein, es könnte
aber auch jeder tatsächliche Frame berechenbar sein.
Der öffentliche Test unterscheidet diese Fälle
beidseitig an den signed-Grenzen. Der Editor verändert
keine Positionen oder Physikdaten und behauptet auch
keine tatsächliche Bewegung.

#### Testevidenz

Python 3.12.16: 1317888 unabhängige skalare
Framevergleiche und zwei überlaufende Präfixkontrollen.
Die Linux-CI führt das Python-Modell ebenfalls aus.
GCC 14.2.0 mit strict C89 und UBSan: 445/445
Strukturprüfungen, 62/62 gemeinsame Arithmetikprüfungen,
20000 Normalen- und 40000 Distanzvergleiche; 85 neue
Streaming-Beobachtungen sowie alle vorigen Streamingtests
bestanden. 197 Installationsbeobachtungen, darunter
8 neue Holds und 7 Incomplete-Kontrollen. Die bisherigen
direkten und gehaltenen Review-, Recovery-Paar- und
Stage-Prüfungen bestanden ebenfalls. Die nativen
V2/V3-Präparations-, Aktivierungs- und kohärenten
V3-Recovery-Matrizen erhalten zusätzliche Holds für
den linearen Kehrwert der Masse und das Widerstandsprofil.
Die eingebundene Abbildung wurde gerendert und sichtbar
geprüft. CI des Implementierungs-Commits
`8a99dbdf8d8e285cc3ee68869d4fb7b984ce9f15` bestanden:
[modern (GCC/Linux, MSVC/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50784177983)
und [Legacy (Open Watcom/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50784177811).
Das [Linux-Protokoll](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50784177983/job/156717917513)
bestätigt die 445/445 Struktur-, 62/62 Arithmetikprüfungen,
85 neuen Streaming-Fälle, 197 Installationsbeobachtungen und
1317888 Framevergleiche. Das [MSVC-Protokoll](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50784177983/job/156717917254)
belegt 445/445 Strukturprüfungen, 113/169 Präparations- und
117/194 Aktivierungsbeobachtungen (V2/V3), jeweils sechs
zusätzliche Holds vor Erzeugung/Rotation; 263 kohärente
V3-Recovery-Beobachtungen (zwölf zusätzliche Holds in
den drei Layouts für Save und Restore).

Der Nachweis gilt nur für den konditionalen gespeicherten
Zustand vor der ersten Intersection. Steuerung, FVI,
Kollisionsreaktion, Rückkopplung der Geschwindigkeit,
weitere Verbraucher und nachfolgende Frames bleiben
offen. Keine neue private Referenzprüfung, kein
Originalspiel-Laufzeittest, keine produktive Schreibfreigabe.

### PR #245 – Erste FVI-Wandmasken: Mittelpunkt, Radius und mögliche Flächen

[PR #245](https://github.com/ixylon88/DescentMaster-Revival/pull/245) ·
[Formatvertrag](../file-formats/D1_PLAYER_FIRST_FVI_MASKS.md) ·
[Reproduktion](../../modern/tools/README.md#d1-first-player-fvi-wall-masks) ·
[Issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).

Der zuvor berechnete Zielpunkt ist zunächst nur der Bewegungswunsch.
PHYSICS.C 687–749 übergibt den Start p₀, das gewünschte Ziel p₁,
den angegebenen Segmentindex und die Größe des Objekts (+66
im gespeicherten 264-Byte-Objekt) als Radius an FVI
(Find Vector Intersection). Nur ein Nichtnullweg führt zu
dieser Anfrage. FVI.C 895–943 prüft zuerst den Mittelpunkt
mit Radius null: Ist er außerhalb des angegebenen Segments,
endet die Abfrage mit HIT_BAD_P0, bevor die endlichen
Radiusmasken berechnet werden. Das vorhandene Positionsurteil
bleibt deshalb vorrangig. Für den lokalen Spieler ist die
Wandkollision in COLLIDE.C 1970–1987 aktiviert; im Unterschied
zur bereits untersuchten Feuerball-Sichtlinie bleibt der
gespeicherte Kollisionsradius erhalten. Der Objektkollisionsteil
läuft vor der Wandmaske; er ist hier noch nicht qualifiziert.

![Erste Wandmasken mit endlichem Schiffsvolumen und Sonderfall am negativen Sättigungswert](figures/d1-player-first-fvi-masks.svg)

Für eine nach innen gerichtete Normale n, den Ebenenanker a
und den Mittelpunkt p bildet die Engine den signierten Abstand
d = dot(n,p−a) (einmalige Festkommaverschiebung und Sättigung).
Der Schwellwert beträgt 250 Rohwerte. GAMESEG.C 483–621
unterscheidet drei Masken:

    Center-Praedikat: d < -250
    Face-Praedikat:   d - r < -250

Die Side-Maske kombiniert die Face-Bits der beiden Dreiecke
abhängig vom Fold. Bei einem Quad wird nur der gerade
Face-Bitplatz genutzt. Ein geteiltes Side mit AND-Verknüpfung
kann den Mittelpunkt akzeptieren, obwohl bereits ein
einzelnes Dreieck markiert ist. Aus einem markierten
Face-Bit folgt keine Wandkollision: FVI wählt diese Fläche
erst als Kandidaten für seine weiteren Schnitt- beziehungsweise
Kantenberechnungen aus. Auch ein Mittelpunkt außerhalb des
Startsegments am gewünschten Ziel ist kein Beweis für einen
korrumpierten Spielstand.

#### Acht Ecken genügen – mit einer bemerkenswerten Ausnahme

Der vorangegangene Schritt hat für alle normalen
FrameTimes einen sicheren Wertebereich des gewünschten
Endpunkts bestimmt. Seine drei Koordinatenintervalle
bilden einen Quader, der auch den Start p₀ enthält.
Die Differenz p−a und das ungerundete Skalarprodukt
erreichen ihre Extrema an Quader-Ecken. Im C89-Kern
verwenden wir darum die bestehende Radius-Maskenprüfung
für höchstens acht Eckpunkte des Quaders. Je Face-Bit
erhalten wir eine mögliche bzw. sichere Markierung
in diesem mathematischen Quader (ODER bzw. UND der
Eckmasken). Das ist keine Aussage über die Korrelation
der tatsächlich erreichbaren Zielpunkte und keine
Kollisionssimulation.

Eine Feinheit aus VECMAT.ASM 660–695: Bei
Überlauf in negative Richtung liefert der
ursprüngliche Dot-Code −2147483647, der noch
darstellbare Wert −2147483648 wird dagegen exakt
geliefert. Setze S=2147483647 und MIN=−2147483648.
Die Abbildung zeigt, dass bei Radius 1 die drei
aufeinanderfolgenden mathematischen Projektionswerte
MIN−1, MIN, MIN+1 nach der Sättigung −S, MIN, −S
ergeben. Subtrahiert man den Radius, sind die
Randfälle darstellbar, der mittlere aber nicht.
Bei Radius null ist diese Subtraktion unkritisch;
ab Radius zwei versagt auch der negative
Sättigungswert außerhalb des signed-Bereichs.
Bei einem nicht entarteten Boxintervall mit
Radius 1 prüfen wir daher zusätzlich die Arithmetik
mit Radius 2. Die Face-Bits bleiben mit Radius 1
berechnet, der gespeicherte Radius unverändert.
Ein echter einzelner Punkt benötigt diese zusätzliche
konservative Reserve nicht. Das unabhängige Modell
erzeugt in einem synthetischen schrägen Würfel zwei
berechenbare Endpunkte mit einem tatsächlich
überlaufenden Zwischenpunkt.

#### Was der Editor daraus ableitet

Ist der exakte längste Frame bewegungslos, wird
er nicht als Überlaufzeuge herangezogen. Falls
aber ein kürzerer Frame Bewegung erzeugen kann,
muss der Quader trotzdem berechenbar sein.
Ein tatsächlich fehlerhafter Radius-Maskenausdruck
bei der exakten maximalen FrameTime (unter den
beschriebenen Voraussetzungen) erhält REFERENCE.
Ein negatives Radius-Wort bei möglicherweise aktiver
Bewegung oder ein fehlender hinreichender Quadernachweis
erhält UNSUPPORTED. Auch Radius null und gewöhnliche
Wandkandidaten bleiben zulässig. Ein negativer
Radius in einem nicht verbrauchten Feld aktiviert
die neue Prüfung nicht. Für die geometriebasierte
Prüfung wird nur das deklarierte Segment aus dem
vorhandenen Vertex-Cache benötigt; keine zusätzliche
vollständige Levelsuche. Die strukturelle Vorschau
und die Geometrieprüfung ohne Koordinaten bleiben
unverändert.

#### Testevidenz

Python 3.12.16: 8000 analytische Quadervergleiche
(1687 Holds), 101008 unabhängige innere Punktvergleiche
und der Sättigungszeuge samt Einzelpunkt-Kontrollen.
Sieben exakte Quelltext-Blobs und Arbeitsdateien
der gepinnten Revision
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1` geprüft;
die einzelnen IDs stehen im Formatvertrag.
GCC 14.2.0 mit strict C89 und UBSan: 445/445
Strukturprüfungen, 70/70 Punktprüfungen (elf neue
Box-Prüfungen), 62/62 Arithmetikprüfungen, 20000
Normalen- und 40000 Distanzvergleiche; 72 neue
Streaming-Fälle (einschließlich unveränderter Bytes
und Vorschau-Kontrollen) und alle vorigen Fälle
bestanden. 205 Installationsbeobachtungen (vier
neue Holds, vier neue Incomplete-Kontrollen).
40000 vorherige Flächenpunkt-, 60612 Radiusmasken-
und fünf exakte Ebenenvergleiche ebenfalls bestanden.
Die bisherigen direkten/gehaltenen Review-, Recovery-
Paar- und Stage-Prüfungen bestanden. Das neue
öffentliche Quader-Modell läuft zusätzlich in
Linux-CI; die nativen V2/V3-Präparations-/Aktivierungs-
und kohärenten V3-Recovery-Matrizen erhalten
zusätzliche Radius-/Masken-Holds. Abbildung gerendert
und sichtbar geprüft. CI des Implementierungs-Commits
`5f7f02d925200153a1219948a441365e9f2ca050` bestanden:
[modern (GCC/Linux, MSVC/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50790666043)
und [Legacy (Open Watcom/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50790666091).
Das [Linux-Protokoll](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50790666043/job/156739810763)
bestätigt 445/445 Struktur-, 70/70 Punkt-, 62/62 Arithmetik-
prüfungen, 72 neue Streaming-Fälle, 205 Installationsbeobachtungen,
8000 Quader- und 101008 innere Punktvergleiche.
Das [MSVC-Protokoll](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50790666043/job/156739810161)
belegt 445/445 Struktur-, 70/70 Punktprüfungen, 119/175
Präparations- und 123/200 Aktivierungsbeobachtungen (V2/V3),
jeweils sechs zusätzliche Holds vor Erzeugung/Rotation,
und 275 kohärente V3-Recovery-Beobachtungen (zwölf
zusätzliche Holds in den drei Layouts für Save und Restore).

Noch offen: tatsächliche Flächen-/Kantenschnittprüfung
mit Radius, Objektkugeln, rekursive Traversierung
und Türen, Kollisionsreaktion/Rückkopplung, Steuerung,
weitere Verbraucher und spätere Frames. Keine neue
private Referenzprüfung, kein Originalspieltest,
keine produktive Schreibfreigabe.

### PR #247 – Normaler Kugel-Flächen-Schnitt: Warum eine Ecke nicht genügt

[PR #247](https://github.com/ixylon88/DescentMaster-Revival/pull/247) ·
[Formatvertrag, Quellen und Reproduktion](../file-formats/D1_PLAYER_ORDINARY_FACE_CONTACT.md) ·
Fortsetzung von [PR #245](https://github.com/ixylon88/DescentMaster-Revival/pull/245), Issue #54.

Bisher haben wir nur festgestellt, welche Wandflächen die Engine
überhaupt als Kandidaten betrachtet. Jetzt untersuchen wir den
normalen geometrischen Flächen-/Kantentest selbst. Dabei unterscheiden
wir den Mittelpunkt der Spielerschiffkugel P beim rechnerischen
Kontakt mit der versetzten Ebene von dem Prüfpunkt C auf der
Wandebene. Das ist keine neue Kollisionssimulation und kein Ersatz
für den ursprünglichen Festkomma-Rechenweg.

![Normale Kollisionsgeometrie: Kugel und versetzte Ebene, Flächen- und Kantentreffer, verworfener Ecktreffer](figures/d1-player-ordinary-contact.svg)

Für die Start- und Zielmittelpunkte A, B sowie Q=65536,
die nach innen gerichtete Normale n, den Ebenenanker q und Radius r gilt:

    D = B − A
    N = dot(n,A−q) − r
    K = −dot(n,D)
    k = trunc(Q*N/K)
    P_i = A_i + trunc(D_i*N/K)
    C_i = P_i + floor(−n_i*r/Q)

Die Engine verwirft K=0, zu große positive Parameter und bestimmte
gefährliche Quotienten/Produkte, aber nicht pauschal negative k.
Sie verwendet für P den ursprünglichen Bruch N/K, nicht den bereits
quantisierten Parameter k. Auch C muss exakt berechnet werden:
Bei einem nicht ganzzahligen Produkt kann die Abwärtsrundung von
−n_i*r/Q um einen Rohwert von der negierten Abwärtsrundung
von n_i*r/Q abweichen. FVI.C 239–314 und 468–515,
VECMAT.ASM 355–394 belegen das.

Dann bestimmt die dominante Normalkomponente die zweidimensionale
Projektion. Kein negatives Kantenprädikat bedeutet IT_FACE. Sonst
untersucht Descent ausschließlich die erste markierte Kante der
ursprünglichen Polygonreihenfolge (nicht die beste aller Kanten).
Insbesondere bei den Dreiecken TRI02 und TRI13 ist der zyklische
Startpunkt der Vertices wichtig. GAMESEG.C 427–472 definiert die
beiden TRI02-Listen 0,1,2 und 2,3,0 bzw. TRI13 3,0,1 und 1,2,3.

Seien L die gerundete Kantenlänge, T die normierte Kante von V0 nach
V1 und d=dot(T,C−V0). Die Originalroutine überprüft zuerst d+r<0,
danach d−r>L. Ist d innerhalb des abgeschlossenen Intervalls [0,L],
bildet sie X=V0+fixmul(T,d), andernfalls wählt sie einen Eckpunkt.
Der Abstand von C zu X wird wieder mit der ursprünglichen
Ganzzahlpräzision berechnet. Abstand ≤ r bedeutet bei einer Kante
IT_EDGE. Ein ausschließlich über das außerhalb des Intervalls
liegende Eckpunkt-Prädikat festgestellter Kontakt ergibt dagegen
IT_NONE, obwohl der Abstand klein genug sein könnte. Genau d=0
oder d=L zählt als Kantenprojektion. FVI.C 400–466 dokumentiert
diese bemerkenswerte asymmetrische Behandlung.

#### Noch einmal zur Wurzel

FIX.ASM 1163–1323 verwendet eine Newton-Iteration mit ganzzahligem
Quotienten und Rest. Der C89-Kern teilt sich weiterhin die bestehenden
32-Bit-Limbs: S ist die Summe der drei Komponentenquadrate,
s=floor(sqrt(S)), Ergebnis s für S≤s(s+1), sonst s+1. Für den neuen
Längenvertrag beschränken wir S konservativ auf MAX32²; damit bleibt
auch die als signed 32-Bit verwendete Wurzel darstellbar. Der
Quotient der ersten Iteration passt über alle 1721 Anfangsintervalle
(Originaltabelle/führendes Byte), die späteren Quotienten sind durch
s+2 beschränkt. Python hat 175229 Wurzelgrenzfälle gegen die
quelltextabgeleitete Newton-Iteration verglichen. Eine teure
Emulation der Assembly ist für diese unabhängige Prüfung nicht nötig.

#### Die Masken reichen nicht: ein konkreter Überlauf

Ein synthetischer 100-Einheiten-Würfel: A=(99,5; 50; 50),
v=(8; 16000; 0), Drag=0, r=1/8; F=13107. Der Ebenenschnitt
liegt bei x=99,875 und y=800; C liegt auf x=100, weiterhin y=800.
Die erste projizierte Kante verläuft in z-Richtung von 100 nach 0.
Ihr Kantenprodukt beträgt in Rohwerten −70000Q=−4587520000.
Die vorangegangenen Mittelpunkt- und Radiusmasken sind korrekt
berechenbar, **dieser** Ausdruck nicht. Anstelle eines Umbruchs
wird der experimentelle Validator mit UNSUPPORTED und dem Text
`player FVI ordinary contact profile` gehalten. Kleine
Querbewegungen sind Kontrollen. Ein bereits markiertes Startface
fällt nicht unter diesen normalen Pfad. Außerdem übergeht der
ursprüngliche erste FVI-Aufruf mit entry_seg=-2 die externe Seite
mit Kind -2; reale Kinder bleiben geometrische Kandidaten.

Wir prüfen die normalen Kandidaten des **exakten längsten Frames**
im deklarierten Startsegment, nach dem bisherigen Maskennachweis.
Kein Nachweis für kürzere FrameTimes oder schon überlappende
Startkugeln (special_check_line_to_face). Noch keine finale Wahl
der Treffer, Tür-/Portalentscheidung oder Objektkollision.
Ein nicht nachweisbarer arithmetischer Bereich bleibt ein Hold,
kein Beweis einer korrumpierten Datei. Keine produktive Schreibfreigabe.

#### Testevidenz

GCC 14.2.0 strict C89 und UBSan: 445/445 Struktur-, 72/72
Arithmetik- und 77/77 Punktprüfungen, 7 neue Streaming-Fälle mit
unveränderten Eingabebytes und unveränderter Vorschau; 210
Installationsbeobachtungen (2 neue Holds, 3 neue Incomplete-Kontrollen).
Python 3.12.16: 24294 normale Kontaktvergleiche (17385 NONE,
1825 FACE, 3035 EDGE, 2049 Holds), 6000 Startsegmentvergleiche
(alle drei Side-Typen, 9600 geprüfte normale Face-Bits der
erfolgreichen Berichte, 6988 FACE, 1006 EDGE, 1131 gehaltene Profile).
280 negative Kontaktparameter, 2123 Unterschiede zur negierten
Abrundung. 1721 Wurzelintervalle und 175229 Wurzelgrenzfälle;
neun Original-Quelltext-Blobs und Arbeitsdateien der gepinnten
Revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1` stimmen
überein. Konkrete Quaderreferenz und externe Seite unabhängig
geprüft, Abbildung gerendert und betrachtet. Alle bisherigen
Streaming-, Review-, Recovery-Paar-, Stage-, Normalen- und Maskentests
bestanden. Native Präparations-/Aktivierungs- und kohärente
V3-Recovery-Matrizen erhalten zusätzliche Holds; CI-Ergebnisse
sind separat im PR dokumentiert. Keine private Referenzprüfung
oder Ausführung des Originalspiels. Als Nächstes: der Sonderpfad
bei schon überlappender Kugel, insbesondere der Abstand zweier
Geraden und seine andersartigen Grenzfälle.

### PR #248 – Überlappende Kugel: Zwei Geraden, ein nicht definierter Parameter

[PR #248](https://github.com/ixylon88/DescentMaster-Revival/pull/248) ·
[Quellen, Detailvertrag und Testreproduktion](../file-formats/D1_PLAYER_SPECIAL_FACE_CONTACT.md) ·
Fortsetzung von PR #247, Issue #54.

Sobald die Kugel am Start **und** am Ziel dieselbe Wandfläche
überlappt, wählt Descent bei der Spielerphysik den Sonderpfad
(Quelle: PHYSICS.C 597 und FVI.C 517–656). Liegt der projizierte
Startmittelpunkt A innerhalb des Polygons, folgt trotzdem der
normale Test. Andernfalls interessiert nur die erste markierte
Kante; auch hier wird nicht nach einer besseren Alternative gesucht.

![Sonderpfad: räumlicher Geradenabstand, gescheiterte Parameter und rückwärts liegender Treffer](figures/d1-player-special-contact.svg)

#### Geradenabstand und der historische Stolperstein

Seien e und m die normierte Kante bzw. Bewegungsrichtung, w=A−V0,
Q=65536. Das Kreuzprodukt c wird komponentenweise erst nach der
Differenz der beiden unverschobenen Produkte abgerundet. Dann gilt:

    C = floor((c_x² + c_y² + c_z²)/Q)
    t_edge = trunc(Q * det(w,m,c) / C)
    t_move = trunc(Q * det(w,e,c) / C)

Die Determinante enthält in der Engine sechs Summanden mit jeweils
**zwei** verschachtelten Festkomma-Multiplikationen; die Reihenfolge
+ − − + + − bleibt erhalten. Der ursprüngliche Überlaufwächter
prüft |det| mal C gegen 2^47, nicht den Quotienten selbst.
Bei C=0 oder Abweisung durch einen der beiden Wächter meldet
check_line_to_line einen Fehlschlag, bevor wenigstens ein Parameter
gesetzt wird. Sein Aufrufer (FVI.C 611 und 615) ignoriert diesen
Rückgabewert! Selbst ein nichtnull Kreuzprodukt kann genügend
klein sein, dass C im 16.16-Format null ist. Ein allzu knappes
Beispiel ist e=(65536,0,0), m=(65536,1,0), c=(0,0,1), C=0.
Das ist ein Befund auf Quelltextebene, kein Nachweis eines Absturzes
einer bestimmten DOS-EXE. Der Editor hält diesen Fall ausdrücklich
als `player FVI special undefined parameters` an. Ein nicht
nachgewiesener arithmetischer Bereich erhält dagegen
`player FVI special contact profile`. Keines bedeutet zwangsläufig
einen beschädigten Spielstand.

#### Abstandspunkte und eigentlicher Treffer

Sind beide Parameter bestimmbar, wird t_move zunächst auf
[0,Bewegungslänge+r] geprüft. Für die Abstandspunkte X und Y
begrenzt die Engine anschließend beide Parameter auf die endlichen
Strecken. Die gerundete räumliche Distanz d muss **strikt kleiner**
als floor(15r/20) sein. Das Produkt 15r wird ursprünglich vor der
Ganzzahldivision gebildet und hat deshalb eine eigene signed-32-Grenze
r=143165576 Rohwerte. Bei negativer t_move endet der Test schon
vor der Addition von Radius und Länge. Diese Grenzen gelten nur,
wenn der jeweilige Ausdruck überhaupt erreicht wird.

Der zurückgegebene Mittelpunkt ist dagegen
P=A+fixmul(m,t_move−r), mit dem **ungesättigten** t_move.
Er kann vor dem Start in Gegenrichtung liegen. Für eine quadratische
Fläche in z=0, A=(Q/2,−Q/4,z), B=(Q/2,Q/4,z), r=Q/2:
z=24575 liefert einen Kantentreffer bei (Q/2,−Q/2,z), während
z=24576 (exakte Gleichheit) und z=24577 keinen Treffer liefern.
Die Sonderbehandlung unterscheidet sich damit auch von der normalen
inklusiven Kantenprüfung.

#### Abgrenzung und Testevidenz

Die bisherige Wandmasken-Arithmetik bleibt unverändert. Die neue
Prüfung ergänzt ausschließlich den exakten maximalen normalen
FrameTime-Wert 13107 im Startsegment; beide Maskenbits müssen gesetzt
sein. Externe initiale Seiten werden wie bisher übersprungen.
Sechs bisherige Maskengrenzfälle mit MAX32−1 passieren weiterhin die
Subtraktion, werden aber nun aufgrund nachfolgender Sonderarithmetik
gehalten. Der bisherige breite Quader mit Radius Q passiert die
normale Auswahl nicht mehr als vollständiger Kontakt-Kontrollfall:
die Sonderarithmetik erzeugt einen Hold. Die frühere Aussage in
PR #247 über den damaligen Prüfumfang war korrekt.

GCC 14.2.0 strict C89 und UBSan: 84/84 Arithmetik-, 81/81 Punkt- und
445/445 Strukturprüfungen. Unabhängige Python-3.12.16-Referenz:
24.013 Einzelvergleiche (12.822 NONE, 581 FACE, 1.538 EDGE,
8.430 arithmetische Holds, 642 unbestimmte Parameter); beide
Determinantenwächter gezielt geprüft; 6.004 Startsegmentvergleiche
(4.853 geprüft, 1.149 arithmetische Holds, 2 unbestimmte Parameter,
alle drei Side-Typen). Sieben neue Streaming-Fälle, sechs weitere
Installationsbeobachtungen (3 Holds, 3 Incomplete-Kontrollen);
Gesamtmatrix 216. Unveränderte Eingabebytes und lesende Vorschau.
Sieben gepinnte Original-Blobs und Arbeitsdateien stimmen überein;
die frühere Wurzel-/Festkomma-Evidenz bleibt gültig. Native
Save-/Restore-Präparation, Aktivierung und kohärente V3-Recovery
erhalten zusätzliche Tests in den bestehenden CI-Schritten. Die
separate neue Python-Referenz wurde lokal ausgeführt; der CI-Workflow
bleibt unverändert. CI separat im PR dokumentiert.
Keine neue private Referenzprüfung, kein Originalspieltest,
keine produktive Schreibfreigabe. Offen sind insbesondere kürzere
Frames, Objektkugeln, rekursive Traversierung und die Auswahl bzw.
Reaktion auf tatsächliche Treffer.

### PR #249 – Zwei Objektkugeln, ein Geraden-Kugel-Schnitt

[PR #249](https://github.com/ixylon88/DescentMaster-Revival/pull/249) ·
[Quellen, Implementierungsvertrag und Reproduktion](../file-formats/D1_PLAYER_OBJECT_SPHERE_CONTACT.md) ·
Fortsetzung von PR #248, Issue #54.

Die damalige Engine verbindet klassische räumliche Geometrie mit
der ganzzahligen Arithmetik des Prozessors. Für diese einzelne Abfrage
bleibt das Zielobjekt S fest, während sich der Mittelpunkt des
Spielerschiffs von A nach B bewegt. Die beiden Kugeln kann man auf
einen Geraden-Kugel-Schnitt reduzieren: Die Zielkugel erhält als
Radius R die Summe der beiden Radien. Beim tatsächlichen Kontakt
des bewegten Mittelpunkts mit der vergrößerten Zielkugel berühren
sich geometrisch die ursprünglichen beiden Kugeln. Das ist keine
Simulation zweier gleichzeitig bewegter Körper.

![Radienaddition, rechtwinkliges Dreieck, gröbere Festkommawurzel und numerische Rückgabe](figures/d1-player-object-sphere.svg)

#### Pythagoras – aber mit Rohwerten

Seien D=B−A, M die gerundete Länge von D, u die normierte
Bewegungsrichtung und w=S−A. Das Skalarprodukt s=dot(u,w)
liefert den Abstand zur Projektion X. Bei nichtnegativem s und
s≤M+R bildet die Engine:

    X_i = A_i + floor(u_i*s/Q)
    d = rounded_length(X−S)
    n = floor(R²/Q) − floor(d²/Q)

Nur d<R erreicht die beiden Quadrate; eine exakte Tangente ist
kein Treffer. Bei negativem s endet die Abfrage schon vor M+R.
Die Variable n ist selbst 16.16. Der DOS-Assembler FIX.ASM
1327–1330 verwendet fix_sqrt als ganzzahlige, gerundete long_sqrt
mit anschließender Linksverschiebung um acht Bits:

    k = floor(sqrt(n))
    l = 256 * (k + (n > k*(k+1)))
    t = s − l

Hieraus folgt ein verblüffender Präzisionsunterschied zur
vorherigen Vektorlänge: Für R=3Q+1 und d=3Q gilt n=6,
der Originalwert l=512 Rohwerte (statt etwa 627 bei einer
vollaufgelösten Wurzel). Die Wurzel ist immer ein Vielfaches
von 256 Rohwerten. Auch die separat quantisierten Quadrate
sind entscheidend. Nur auf dem erreichten Zweig ist der größte
zulässige rohe kombinierte Radius 11863283 (~181,0193
Spieleinheiten); 11863284 würde das vorzeichenbehaftete
verschobene Quadrat überlaufen. Keine pauschale Obergrenze für
Objektgrößen.

#### Null oder Eins bedeutet etwas Besonderes

Liegt t zwischen 0 und M, wird P=A+fixmul(u,t) geschrieben
und t als Zahlenwert zurückgegeben. Genau t=0 schreibt also
einen berechneten Punkt, den der Aufrufer in FVI.C 1083 über
seinen Nichtnull-Test trotzdem nicht als Treffer übernimmt.
Beginnt die Bewegung bereits innerhalb der vergrößerten Kugel
(t<0) **oder** liegt t hinter B, schreibt die Routine A und
gibt den Rohwert 1 zurück. Der Wert 1 kann aber ebenso eine
reguläre Distanz sein. Die ursprüngliche Bemerkung über das
Innere der Kugel beweist beim zweiten Sonderfall gerade keine
tatsächliche Überlappung. Ohne Bewegung gibt die Engine den
gerundeten Abstand der Mittelpunkte zurück, falls er strikt
kleiner R ist; identische Mittelpunkte liefern somit Null.
Der neue C89-Test hält den Rückgabewert und die Punktzuweisung
getrennt und unterscheidet beides von einem arithmetischen Hold.

#### Roboter verkleinern sich nur für diesen Test

Die Physik verwendet den gespeicherten Radius. Für einen
Roboter mit attack_type ungleich Null reduziert die Engine
diesen Radius vor der Addition auf (3r)/4. Dabei ist das
vorzeichenbehaftete Zwischenprodukt 3r materiell; eine
algebraisch umgestellte Division darf dessen Grenze nicht
verstecken. Beim Spieler-Spieler-Paar halbiert sie beide
Radien einzeln. Der rohe Selektor steht bei der registrierten
PIG-Struktur in Byte 297 des 486-Byte-Roboter-Datensatzes.
Der Editor übernimmt ihn beim ohnehin stattfindenden
Ressourcenlesen (kein weiteres PIG-Handle). Werte 1 und 255
lösen denselben Nichtnull-Zweig aus; nicht deklarierte
Datensätze bleiben unbenutzt.

Die neue bedingte Momentaufnahme erfasst zunächst Roboter,
Geiseln, Spieler, Powerups, Reaktor und Clutter im deklarierten
Startsegment. Selbstobjekt, zum Löschen markierte und andere
Segmente überspringt sie. Die Engine rekonstruiert beim Laden
die Objektketten; wir verwenden deshalb die geprüften Slot-
und Segmentzuordnungen statt alter gespeicherter Next-/Prev-
Werte. Die neue Prüfung erfolgt nach den bisherigen
Diagnosen, auch wenn die Engine bei FVI zunächst Objekte
prüft. Sie liefert keine Vorhersage der Treffersortierung
oder zwischenzeitlicher Positionsänderungen. Waffenkandidaten
mit Eltern-/Signatur- bzw. Zeitbeziehung kommen gesondert;
Trägermodus, spätere Frames und rekursive Portale sind nicht
abgedeckt. Die beiden neuen Holds unterscheiden Radienbildung
von Geraden-Kugel-Arithmetik. Die sechs früheren Maskengrenz-
Kontrollen bei exaktem Zielradius passen weiterhin in die
Wandmasken, werden jetzt aber bei der nachfolgenden Radien-
addition gehalten.

#### Testevidenz

Lokal GCC 14.2.0 strict C89 / UBSan: 103/103 Arithmetik-,
81/81 Punkt-, 445/445 Struktur- und 1486/1486 PIG-Prüfungen.
Python 3.12.16: 24.013 Kugel-Vergleiche, darunter 4.997
Unterschiede zur vollaufgelösten Wurzel, 34 Nullrückgaben
trotz berechnetem Bewegungspunkt, 4.593 Vorstart- und 32
Nachende-Sentinel sowie 4.815 arithmetische Holds.
12.000 Radienvergleiche (9.486 Holds). 24 neue Streaming-
Fälle, 8 Installationsbeobachtungen (3 Holds/5 Incomplete-
Kontrollen, Gesamtmatrix 224). Unveränderte Eingabebytes
und Vorschau; gezielte Prüfung beider Slot-Reihenfolgen.
PIG-Differenztest: 32 Beobachtungen, 768 Vergleiche früherer
Summaries, 28 integrierte Snapshot- und 3 Geometrievergleiche.
13 gepinnte Quelltext-Blobs und Arbeitsdateien geprüft.
CI-Workflow bleibt unverändert; die gesonderte Python-
Referenz lief lokal. Neue native Präparations-/Aktivierungs-
und kohärente V3-Recovery-Fälle in bestehenden CI-Schritten.
Ergebnis separat im PR dokumentiert. Keine private Referenz-
oder Originalspielprüfung, keine produktive Schreibfreigabe.

### PR #250 – Geschosse, Elternsignatur und Zeitgrenze

[PR #250](https://github.com/ixylon88/DescentMaster-Revival/pull/250),
[technischer Vertrag und Quellen](../file-formats/D1_PLAYER_WEAPON_RELATION.md),
[Reproduktion](../../modern/tools/README.md#d1-player-weapon-relation).
Fortsetzung von #249; die dort ausgeklammerten Waffenkandidaten
werden für den gleichen eng begrenzten Spieler-Sweep ergänzt.

![Elternsignatur, Zeitgrenze und Argumentreihenfolge](figures/d1-player-weapon-relation.svg)

#### Der Index ist kein Ausweis

Ein Objektplatz kann nach Freigabe erneut belegt werden. Deshalb
vergleicht die Engine hier neben parent_num (+160) die 32 Bit
der Elternsignatur (+162) mit der Signatur (+0) des aktuellen
Spielerobjekts. Das allein beweist keine historische Herkunft.
Für diesen FVI-Aufruf spielt parent_type (+158) keine Rolle;
der Typ OBJ_WEAPON aktiviert die rohen Union-Felder sogar
unabhängig vom Control-Selektor. Keine Dereferenzierung eines
möglicherweise alten Elternplatzes. Stimmen beide Werte überein,
wird ein Nicht-Proximity-Geschoss ohne Fristberechnung ausgeschlossen.
Bei Nichtübereinstimmung geht es zur vollständigen Radienaddition
und Kugelrechnung aus #249.

#### Zwei Sekunden und ein Rohwert

Proximity ist ID 16 (LASER.H 195). LASER.C 143–175 vergleicht
die absolute Erstellungszeit (+166) plus 131072 mit GameTime.
GAME.C 3984–4038 erhöht GameTime vor object_move_all; im
konditionalen Modell gilt deshalb für den gespeicherten
Zeitpunkt G und den bereits verwendeten exakten maximalen
Frame F=13107:

- D = Erstellungszeit + 2 · 65536.
- T = G + 13107.
- T ≤ D: Kandidat ausgeschlossen, **einschließlich Gleichheit**.
- T > D: Kugelrechnung erreichbar, nicht automatisch ein Treffer.

Bei Erstellungszeit 0 entspricht D=131072 der gespeicherten
Grenzzeit G=117965; bei G=117966 wird die Kugelprüfung erreicht.
Beide Additionen müssen auf dem erreichten zeitabhängigen
Zweig in signed32 darstellbar sein. Die Erstellungszeit darf
dort höchstens 2147352575 betragen; der Maximalframe erlaubt
G bis 2147470540. Auf einem nicht erreichten Zeitpfad wird
aus einem inaktiven Rohwert kein pauschaler Fehler abgeleitet.
Negative Uhrwerte werden vorzeichenrichtig verglichen. Die
C89-Prüfung arbeitet mit der bereits verwendeten unsigned
Bias-Darstellung, ohne eine signed Überlaufsemantik zu erfinden.

#### Richtung der Abfrage und mögliche Extension

FVI.C 1055–1092 übergibt zuerst den Kandidaten, danach das
bewegte Objekt. Deshalb wertet der Spieler-Sweep die Frist
der eigenen Mine aus; in der vertauschten Relation (Spieler
als Kandidat, Mine als bewegtes Objekt) schließt die Original-
Routine den Elternkontakt hingegen bei passenden Werten
ohne Altersprüfung aus. Bei zwei Geschossen ist die spätere
Geschwisterprüfung wiederum signaturbasiert, sofern keine
Proximity beteiligt ist. Letztere Richtungen sind noch nicht
Bestandteil des Editors. Das ist ein belegter Quelltextbefund,
kein Nachweis eines konkreten Spielablauffehlers. Eine optionale
Descent-Win64-Extension könnte die Richtungsasymmetrie und
Uhrenarithmetik nach separater Gameplay-Prüfung behandeln;
das historische Standardverhalten und die Editor-Diagnostik
bleiben unverändert.

Der neue Hold `player FVI weapon relation profile` trennt
unsichere Zeitrechnung vor der Kugelprüfung von den bisherigen
Radien- und Kugel-Holds. Die vorhandene Slot-/Segmentreihenfolge
und früheren Diagnosen bleiben erhalten. Ein bisher übersprungener
Waffenkontrollfall mit fremder Signatur erreicht jetzt die
Kugelarithmetik und wird dort gehalten. Es wird keine vollständige
Simulation während des folgenden Frames behauptet.

#### Testevidenz

Lokal GCC 14.2.0 strict C89 / UBSan: 177/177 Objekt- und 445/445
Strukturprüfungen. Python 3.12.16: 24.168 unabhängige Vergleiche,
2.381 verwandt, 6.668 nicht verwandt, 15.119 Holds einschließlich
API-ungültiger Fälle; 257 exakte Fristgleichheiten, 451 erreichte
Fristüberläufe, 371 erreichte Uhrüberläufe, 1.168 nicht erreichte
Überlaufkontrollen. Sieben gepinnte Quelltext-Blobs und Arbeitsdateien
stimmen. 29 neue Streaming-Fälle, gesamte Streaming-Regression
und zehn neue Installationsbeobachtungen (5 Holds / 5 Incomplete,
234 insgesamt) bestanden. Eingaben unverändert, auch bei beiden
Slotreihenfolgen. Native V2/V3 Präparations-/Aktivierungs- und
kohärente V3 Recovery-Fälle in bestehenden CI-Schritten ergänzt;
CI-Status gesondert im PR. Kein neuer CI-Workflow, der unabhängige
Python-Oracle lief lokal. Keine private Referenzprüfung und kein
Originalspieltest, keine produktive Schreibfreigabe. Andere
bewegte Objekte, kürzere Frames, rekursive Portale und Reaktionen
bleiben offen.

### PR #251 – Das bewegte Geschoss und seine Kollisionspartner

[PR #251](https://github.com/ixylon88/DescentMaster-Revival/pull/251),
[technischer Vertrag mit Quellstellen und Blob-IDs](../file-formats/D1_WEAPON_MOVER_SPHERE_CONTACT.md).
Bei der ersten Kollision betrachten wir jetzt statt des Spielers ein
Geschoss als bewegtes Objekt. Wir behalten bewusst die historische
Richtung bei: FVI übergibt den Kandidaten zuerst, das bewegte Objekt
als zweites Argument. Eine direkte Elternbeziehung des Kandidaten
beendet die Suche sofort, selbst wenn dessen Proximity-Zeitgrenze
bereits überschritten ist. In umgekehrter Richtung gilt keine
Altersgrenze. Sind es zwei Geschosse, genügt bei nicht bereits
entschiedener direkter Beziehung die gleiche Elternsignatur — weder
Elternnummer noch Waffen-ID müssen gleich sein. Ist eines Proximity,
entfällt genau dieser Geschwister-Ausschluss. Die optionale Korrektur
bleibt separat in [Descent-Win64 #138](https://github.com/ixylon88/Descent-Win64/issues/138).

![Bewegtes Geschoss: Reihenfolge, Prüfbereich und Kugelpartner](figures/d1-weapon-mover-sphere.svg)

Ein Geschoss darf auch mit Trümmern kollidieren, nicht aber mit
Powerups. Die Paarmatrix schaltet Roboter, Geisel, Spieler, Geschoss,
Trümmer, Kontrollzentrum und Clutter frei. Für einen Roboter mit
Angriffstyp ungleich null gilt als Kandidat der auf drei Viertel
reduzierte Radius. Beide anderen Radien bleiben unverändert.

Der erste enge Einstieg trennt Bewegungsphysik und Waffen-Controller:
gespeicherte lineare Reibung null, Lebenszeit mindestens 13107,
gültiger Mittelpunkt, nicht zur Löschung markiert und tatsächliche
Geschwindigkeit. CT_NONE lässt den Vektor unangetastet. CT_WEAPON
wird nur ohne Homing, ohne Fusion, ohne Ressourcen-Schub und mit
geprüfter schneller Betragsnäherung ab 2Q betrachtet. So scheiden
langsame phasenabhängige Löschung und Geschwindigkeitsänderung in
diesem Controller aus. Mit Q=65536 und F=13107 gilt für jede Achse
d = floor(v F / Q), anschließend b = a + d. Die größte zulässige
Zielkoordinate und die um eine Rohwerteinheit darüberliegende
Grenze sind getrennt geprüft. Das ist eine bedingte Momentaufnahme,
keine Behauptung über den tatsächlich nächsten Frame.

Der C89-Reader markiert geeignete Mover in 44 Byte und scannt
die zuvor qualifizierten Objekte auf demselben begrenzten Stream:
je ein 264-Byte-Objekt, maximal 350 mal 351 Datensätze zusätzlich.
Kein zweiter Datei-Handle und kein vollständiges Objektarray.
Die vier neuen Diagnosen unterscheiden Zieladdition, Beziehung,
Radiensumme und Kugelrechnung. Frühere Diagnosen haben Vorrang.

Lokal GCC/UBSan: 204 Objekt-, 1494 PIG-, 445 Struktur- und 113
Read-Scope-Prüfungen; 24.168 vorherige Spieler- und 24.480 neue
geordnete Paarvergleiche (269 asymmetrische Paarungen, 103 abgelaufene
terminale Zweige), 256 Paarmatrix-Vergleiche, 11 exakt gepinnte
Quellblobs. 47 neue Streaming-Fälle, vollständige Streaming-Suite,
245 Installationsbeobachtungen sowie PIG-Differenzprüfung, Guarded
Review, Recovery Pair, Stage Preparation und Installation Review
grün. Native V2/V3- und kohärente Recovery-Holds in bestehender CI
ergänzt; CI gesondert im PR. Keine privaten Referenzdaten und kein
Originalspieltest. Keine Schreibfreigabe. Andere Controller,
Reibung, Homing, Fusion, Reihenfolge der bewegten Objekte, Wände,
rekursive Portale und Reaktionen bleiben offen.

### PR #252 – Warum die Höchstgeschwindigkeit kein Endwert-Limit ist

[PR #252](https://github.com/ixylon88/DescentMaster-Revival/pull/252),
[technischer Vertrag mit gepinnten Quellen](../file-formats/D1_WEAPON_SPEED_LINEAR_PROFILE.md).

Der Waffen-Controller begrenzt die Geschwindigkeit **vor** der
linearen Physik. Die in der Waffendefinition gespeicherte Schubangabe
(+93 der PIG-Zeile) entscheidet, ob die Begrenzung überhaupt
angewendet wird. Ihre Geschwindigkeitsgrenze kommt aus fünf
Schwierigkeitswerten (+65 bis +84). Der Schubvektor des
gespeicherten Objekts (+106 bis +114), seine Masse, Reibung und
PF_USES_THRUST (0x40) entscheiden dagegen über die spätere Physik.

![Geschwindigkeitsgrenze vor der Physik: Modellbeispiel und genaue Reihenfolge](figures/d1-weapon-speed-linear.svg)

Ein synthetisches Festkomma-Beispiel: x-Geschwindigkeit 40, Grenze 20,
Masse 1, Schub 4, Reibung 1/8, Thrust-Flag gesetzt. Nach dem Cap
beträgt v_c = 20 (Rohwert 1310720). Nach zwölf vollen Schritten
und einem Rest mit F=13107 beträgt v_out = 1745210/Q ≈ 26,63.
Die Geschwindigkeit kann also in demselben Frame wieder über
der PIG-Grenze liegen. Der gewünschte Weg ist 349036/Q ≈ 5,326.
Das ist eine reproduzierbare Modellrechnung, keine konkrete
Beobachtung einer Originalrakete.

Die Begrenzung nutzt den schnellen, sortierten Betragswert s
aus #251. Bei s > C (nicht bei Gleichheit) ist der Skalierungsfaktor
trunc(C Q / s), danach je Komponente floor(v k / Q). Die Division
rundet Richtung null, die anschließende Multiplikation dagegen
nach unten. C=0 darf zum Stillstand führen; ein negativer
erreichter Grenzwert wird als außerhalb des nichtnegativen
Profils diagnostiziert. Ist der PIG-Schub null oder der
Controller CT_NONE, bleibt der PIG-Grenzwert unbenutzt.
Wenn der resultierende Geschwindigkeitsvektor und der gespeicherte
Schub null sind, überspringt die Physik Reibung und Masse.
Andernfalls: D=0 bedeutet unveränderte Geschwindigkeit, selbst
bei Schubflag. Bei D>0 trennt die Physik wieder exakt die beiden
Mathematiken aus #244: entweder zwölf Additions-/Dämpfungsschritte
mit Rest oder zunächst kumulierte Dämpfungsfaktoren und eine
einzige Skalierung. Der frühere Spielerpfad verwendet dieselben
Hilfsfunktionen; der Waffenpfad prüft nur den exakten Modellframe,
nicht die Positionshülle sämtlicher kürzerer Frames.

Das kombinierte PIG-Summary wächst um 600 Byte für die Rohwerte
aller 30 mal fünf Geschwindigkeiten, kein zusätzlicher Ressourcen-
Handle. Die 44-Byte-Movermarkierung und der begrenzte gleiche
Spielstandstream aus #251 bleiben erhalten. Neue Diagnosen
unterscheiden Cap, Dämpfung, Masse/Kehrwert, Beschleunigung und
Integration. Ein früher bewusst übersprungener Nichtnull-
Reibungsfall aus #251 erreicht jetzt den Kugel-Hold. Kein
versteckter Wechsel historischer Rechenregeln.

Lokal GCC/UBSan: 112 Arithmetik-, 1500 PIG-, 445 Struktur- und
113 Read-Scope-Prüfungen; 20.169 direkte C-Divisionsvergleiche,
1.317.888 frühere skalare Framevergleiche und der neue Cap-
Ordnungszeuge. 13 Quellblobs exakt verglichen. 74 neue Streaming-
Fälle, vollständige Regression (85 Spieler-Linear- und 47
bisherige Waffenfälle), 255 Installationsbeobachtungen (6 neue
Holds, 4 Incomplete), PIG-Differenzprüfung, Guarded Review,
Recovery Pair, Stage Preparation und Installation Review grün.
Die nativen V2/V3-Präparations-/Aktivierungs- und kohärenten
Recovery-Holds sind in bestehender CI ergänzt; CI-Status
gesondert im PR. Keine privaten Referenzen, kein Originalspieltest,
keine produktive Schreibfreigabe. Homing, Fusion, unsaved
FrameCount bei langsamer Löschung, Rotation, frühere Objektbesuche,
Wände, kürzere Frames, Trefferauswahl und Reaktionen offen.

## Gleiche Spielzeit, andere Raketenbewegung – Einfluss der Simulationsrate (PR #253)

[PR #253](https://github.com/ixylon88/DescentMaster-Revival/pull/253)
ergänzt #252 mit einer Beobachtung des Nutzers: Der vorhergehende
Graph zeigt einen möglichen Mechanismus hinter Berichten über
verändertes Raketenverhalten bei erhöhter FPS. Die Berichte selbst
wurden hier nicht überprüft; wir unterscheiden Quellbefund, synthetischen
Rechenzeugen und noch zu prüfendes tatsächliches Spielverhalten.

Im ursprünglichen D1 berechnet die gewöhnliche Spielschleife ihre
Zeitspanne aus der verstrichenen Zeit. Sie begrenzt FrameTime auf
436 bis 13107 rohe 16.16-Einheiten (nominal 150 bis 5 Hz,
Turbo-/Debug-Sonderpfade getrennt), erhöht GameTime und besucht die
Objekte. Das ist keine FPS-Begrenzung der Bildausgabe.
Quellen: [GAME.C 1263–1297](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1263-L1297)
und [3984–4038](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3984-L4038);
Git-Blob `a8b96b8c0dab275761f8e181b8dd225f85a4e19d`.

Wir nehmen die synthetischen Werte des vorigen Beispiels unverändert:
Startgeschwindigkeit 40, Controller-Grenze 20, Schub 4, Masse 1,
Reibung 1/8. Dieselben 13107 / 65536 Sekunden (knapp 0,2 s)
verteilen wir nun auf 1, 3, 12 oder 24 Objektbesuche. Bei jedem
Besuch wird der Controller vor der Physik ausgeführt, der gewünschte
Weg wird aufsummiert. Der Rest der ganzzahligen Zeitpartition wird
auf die ersten Besuche verteilt, damit die Spielzeit bitgenau gleich bleibt.

![Ein kürzerer Simulationsschritt verändert Endgeschwindigkeit und gewünschten Weg bei gleicher Spielzeit](figures/d1-weapon-fps-witness.svg)

| Nominale Simulationsrate | Besuche | Endgeschwindigkeit | Gewünschter Weg |
|---:|---:|---:|---:|
| 5 Hz | 1 | 26,629791 | 5,325867 |
| 15 Hz | 3 | 23,564407 | 4,712799 |
| 60 Hz | 12 | 21,089035 | 4,217743 |
| 120 Hz | 24 | 20,657593 | 4,131271 |

Häufigere Begrenzungen lassen in diesem Modell weniger Überschwingen
zu. Auch Festkommarundung und die Aufteilung in volle/interne
Restschritte gehen in das Ergebnis ein. Es handelt sich nicht um einen
isolierten Nachweis für jede Rakete oder einen bestimmten praktischen
Effekt. Keine Wände, Kollisionen, Steuerung oder anderen Objektbesuche
sind simuliert.

**Ein zweiter Mechanismus betrifft Homing direkt:** Nach dem anfänglichen
geraden Flug wird bei vorhandenem Ziel dessen normierte Richtung zur
normierten Geschwindigkeitsrichtung addiert (bei Nicht-Polygonmodellen
zweimal), danach erneut normalisiert und mit der Geschwindigkeit
skaliert. Diese Richtungsaddition ist nicht mit FrameTime gewichtet;
die Geschwindigkeitskorrektur und der drehungsabhängige
Lebenszeitabzug verwenden hingegen FrameTime.
[LASER.C 938–1000](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L938-L1000),
Blob `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647`. Häufigere
Simulationsbesuche können somit auch die Lenkcharakteristik verändern;
das bleibt eine getrennte, noch zu modellierende Forschungsfrage
mit Zielwahl und wechselnder Geometrie.

**Konsequenz für moderne Portierungen:** Die Bildrate (FPS) und die
Simulationsrate (Hz) sollten voneinander unabhängig sein. Ein fester
Simulationstakt von beispielsweise 60 Hz bedeutet auch bei 120
gerenderten FPS nicht doppelt so viele Controllerbesuche pro
Spielsekunde. Eine Änderung des Simulationstakts selbst ist eine
eigene Kompatibilitätsentscheidung; ein fester Takt allein garantiert
keine Übereinstimmung mit jeder historischen DOS-Bildrate. Für den
Editor folgt daraus keine neue Schreibfreigabe. Der konkrete
60-Hz-Ansatz ist eine dokumentierte Zielentscheidung des parallel
entwickelten modernen Ports; der vorliegende PR ändert diesen Port
nicht und enthält keinen erneuten Spielvergleich.

[Technischer Vertrag mit exakten Rohwerten](../file-formats/D1_WEAPON_SPEED_LINEAR_PROFILE.md#equal-time-cadence-witness-pr-253),
[unabhängiger Python-Rechenzeuge](../../modern/tools/verify_d1_linear_integration.py)
und [Reproduktion](../file-formats/D1_WEAPON_SPEED_LINEAR_PROFILE.md#equal-time-cadence-witness-pr-253).
Lokal: alle vier neuen Zeitpartitionen, 1.317.888 frühere skalare
Framevergleiche und 20.169 direkte C-Divisionsvergleiche (frisch
kompiliert, GCC 14.2/C89/UBSan und Python 3.12.16) bestanden.
13 gepinnte Originalquellblobs stimmen überein. Kein Originalspiel-
oder privater Spielstandtest und keine Änderung des C89-Kerns;
CI-Status gesondert im PR.

## Homing: eine explizit zeitabhängige Zielhaltung und ein zweiter Takt (PR #254)

[PR #254](https://github.com/ixylon88/DescentMaster-Revival/pull/254)
vertieft die FPS-Beobachtung aus #253. Überraschend: Es geht nicht
nur um die pro Simulationsbesuch addierte Zielrichtung. Der Originalcode
berechnet bei jedem gewöhnlichen Frame ausdrücklich einen anderen
Mindestwert für den Richtungstest des bisherigen Ziels. Wir trennen
Zielhaltung, Neusuche, Lenkung und Ausrichtung des sichtbaren Objekts.

Sei Q=65536, F die rohe FrameTime und B=3Q/4=49152.
[GAME.C 1324–1331](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1324-L1331)
setzt den Mindest-Dot für F<=4096 auf 61440; für die längeren
gewöhnlichen Frames vereinfacht sich der Festkommaausdruck exakt
zu Q−F. Im gewöhnlichen Bereich F=436..13107 gilt damit insgesamt

    Mindest-Dot = Q − max(F, 4096).

Der dritte Quellzweig ab F=16384 wird in diesem Bereich nicht
erreicht. Wichtig: Die tatsächlich ausgeführte Bedingung
[LASER.C 514–524](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L514-L524)
fordert **Dot >= Mindest-Dot**. Anders als der Kommentar in GAME.C
vermuten lässt, ist der höhere Wert somit eine strengere
Richtungsvoraussetzung. Ab nominal 16 Simulations-Hz (F<=4096)
ist die Schwelle konstant, auch bei 60 und 120 Hz.

Der Richtungstest für die Neusuche ist dagegen Dot > B, also
streng größer als der unveränderliche Basiswert 0,75
([LASER.C 565–598](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L565-L598),
[622–668](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L622-L668)).
Das gilt für die tatsächlich erreichten Winkeltests, nicht für den
direkten Nichtspieler-Zielpfad. Weitere Auswahlkriterien (z. B.
Tarnung, Sichtbarkeit und bei der vollständigen Suche Distanz)
bleiben notwendig.

![Dynamische Schwelle, synthetischer Zielvektor und getrennte Suchphasen](figures/d1-homing-retention-window.svg)

Beispiel mit Blickrichtung (1,0,0) und Zielversatz (4,1,0):
Der Quick-Betrag beträgt 4,375, die Festkommanormalisierung liefert
den Dot-Rohwert 59918 (etwa 0,9143). Das ist wegen der
[Quick-Normalisierung](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L631-L678)
nicht der genaue geometrische Kosinus.

| Nominale Simulationsrate | Mindest-Dot roh | Richtungstest der Zielhaltung |
|---:|---:|---|
| 5 Hz | 52429 | Bestanden |
| 10 Hz | 58983 | Bestanden |
| 15 Hz | 61167 | Nicht bestanden |
| 16 Hz | 61440 | Nicht bestanden |
| 60 Hz | 61440 | Nicht bestanden |
| 120 Hz | 61440 | Nicht bestanden |

Der gleiche modellierte Zielversatz passiert den statischen
Richtungstest der Neusuche bei all diesen Raten. Das ist keine
tatsächliche Zielerfassung. Die Zielhaltung prüft die Vorwärtsrichtung
der Orientierungsmatrix statt des Geschwindigkeitsvektors; die
Lenkung in #253 arbeitet dagegen mit dem Geschwindigkeitsvektor.
Bei Polygonwaffen wird die sichtbare Ausrichtung in einem
separaten Schritt mit Gewicht 8*FrameTime zur Geschwindigkeit
hin geblendet ([LASER.C 889–906](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L889-L906)).

**Auch die Viertelphase ist wichtig.** Wie bereits im Vertrag zum
Waffenzielindex untersucht, sucht der Controller nach erfolgloser
Zielhaltung nur, wenn (Slot XOR FrameCount) mod 4 = 0. Die
Originalquelle erhöht FrameCount in
[RENDER.C 1677–1689, 1756–1764](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L1756-L1764),
nicht am Ende der physikalischen Integration. Bei hypothetischer
naiver Verwendung eines Renderzählers, der bei jedem festen
Simulationsbesuch bereits um zwei weitergelaufen ist, würden
bei Startphase 0 die ungeraden Slot-Reste keine Neusuche erreichen.
Bei vier Zählerschritten würde nur Rest 0 erreicht. Es ist
eine Demonstration des Abtastproblems, kein gemessener Fehler in
Descent-Win64. Ein fester Simulationstakt allein reicht daher
nicht, wenn die spielmechanische Viertelphase weiterhin an der
Bildausgabe hängt. Für moderne Portierungen sollten Spieltakt
und spielmechanische Phase gemeinsam von der Präsentation entkoppelt
werden.

Zur Klarstellung: Der Kommentar in LASER.C 944 nennt noch eine
halbe Sekunde, doch [LASER.H 218–224](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.H#L218-L224)
definiert den geraden Flug mit Q/8=8192 (0,125 s). Der Vergleich
ist strikt; bei exakter Gleichheit bleibt die Rakete gerade.
Unser bestehender Phasendiagnostiker verwendete bereits den
richtigen Wert.

[Technischer Vertrag mit exakten Rohwerten, Quellblobs und
Reproduktion](../file-formats/D1_HOMING_RETENTION_WINDOW.md),
[unabhängiger Python-Rechenzeuge](../../modern/tools/verify_d1_homing_cadence.py).
Neu ist ein isolierter C89-Prüfhelfer für den Mindest-Dot im
gewöhnlichen FrameTime-Bereich; er bewertet weder die Sichtbarkeit
noch die gesamte Zielhaltung. Er ändert keine Validierungssperre.
Lokal GCC 14.2/C89/UBSan und Python 3.12.16: 12.883 native
Objektprüfungen, 0 Fehler; 12.672 direkte C-Differenzvergleiche
gegen den nicht vereinfachten Festkommaausdruck, sechs
ungültige Aufrufe, acht Raten und drei Phasenmodelle;
14 gepinnte Originalquellblobs und Arbeitsdateien stimmen überein.
Der frühere Relationsoracle (24.168/24.480/256 Vergleiche) bleibt
grün. CI separat, kein Spieltest und keine Schreibfreigabe.
Die tatsächliche Lenkcharakteristik bei kontrollierten Originalspiel-
und Simulationsraten bleibt offen.

## Homing-Lenkung: Warum mehr Simulationsbesuche anders lenken (PR #255)

[PR #255](https://github.com/ixylon88/DescentMaster-Revival/pull/255)
untersucht nach der Zielhaltung aus #254 die eigentliche
Richtungskorrektur bei bereits ausgewähltem Ziel. Das ist
keine Nachbildung der Zielsuche oder eine Originalspielmessung.
Der ursprüngliche Controller quick-normalisiert die aktuelle
Geschwindigkeit und Richtung zum Ziel und addiert letztere
einmal (Polygonwaffenressource) oder zweimal (Nicht-Polygon).
Danach wird die Summe quick-normalisiert und mit der
gegebenenfalls erhöhten Geschwindigkeit skaliert.
[LASER.C 967–987](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L967-L987),
Blob `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647`;
[Quick-Normalisierung](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L631-L678),
Blob `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4`.

Geometrisch anschaulich ist das zunächst bei idealen
euklidischen Einheitsvektoren u (Geschwindigkeitsrichtung) und
t (Zielrichtung). Ist theta der Winkel zu t, lautet der
Restwinkel nach der Vektoraddition

    theta_neu = atan2(sin(theta), k + cos(theta)),

wobei k die Anzahl der addierten Zielvektoren ist. Für k=1
halbiert sich der Winkel bei weniger als 180 Grad; für k=2
nähert sich der Restwinkel bei kleinen Winkeln ungefähr
einem Drittel des alten. Das ist die geometrische Intuition,
**nicht** die bitgenaue ursprüngliche Quick-Normalisierung.
Bei exakt entgegengesetzten Achsenrichtungen ergibt k=1
den Nullvektor ohne definierte Richtung, k=2 hingegen den
Zielvektor; ob diese Situation bei erreichter Zielauswahl
vorkommt, ist offen.

![Vektoraddition, Restwinkel und zusätzlicher Lebenszeitabzug bei gleicher Zeit](figures/d1-homing-direction-cadence.svg)

Unser isolierter Rechenzeuge beginnt mit Geschwindigkeit
(0,8Q,0), Zielversatz (Q,0,0) und Ressourcen-Höchstgeschwindigkeit
8Q bei Q=65536. Das Ziel bleibt in diesem Modell unverändert,
die Position wird nicht fortgeschrieben. Auf exakt 4369 rohe
Zeiteinheiten (knapp 0,067 s) teilen wir 1, 2, 4, 8 oder 10
Besuche auf. Die Geschwindigkeitsrichtung jedes Besuchs geht
in den nächsten ein. Wir modellieren die tatsächlich
erreichten Quick-Festkommaregeln einschließlich Division und
Skalierung; Winkel werden nur für die Darstellung abgeleitet.

| Nominale Simulationsrate | Besuche | Restwinkel, k=1 | Restwinkel, k=2 |
|---:|---:|---:|---:|
| 15 Hz | 1 | 45,000000° | 26,565051° |
| 30 Hz | 2 | 22,833467° | 8,426956° |
| 60 Hz | 4 | 5,375858° | 0,897726° |
| 120 Hz | 8 | 0,324950° | 0,010384° |
| 150 Hz | 10 | 0,080372° | 0,000000° |

Bei gleicher Zeit und demselben Ziel ist der Restwinkel
also sehr verschieden. Die Zweifachaddition erklärt in
diesem Modell die stärkere Annäherung; Anzahl der
Simulationsbesuche und Gewicht sind getrennte Größen.

**Ein weiterer Effekt: Lebenszeit.** Vor der Richtungsänderung
berechnet der Controller den Dot-Wert d von u und t, dann
A=abs(Q−d). Bei A<=Q/8 gibt es keinen zusätzlichen Abzug.
Andernfalls wird der Betrag auf Q/4 begrenzt und mit 16
und FrameTime skaliert. Das ergibt bei Erreichen der
Obergrenze genau 4*FrameTime, nicht 2*FrameTime, wie ein
Quellkommentar vermuten lässt.
[LASER.C 989–1000](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L989-L1000).
Obwohl hier FrameTime tatsächlich eingeht, ändert sich
der zusätzliche Lebenszeitabzug mit der Besuchsrate, weil
die Richtungsabweichung unterschiedlich schnell abnimmt.

| Nominale Rate | Zusatzabzug k=1 (roh) | Zusatzabzug k=2 (roh) |
|---:|---:|---:|
| 15 Hz | 17476 | 17476 |
| 30 Hz | 17476 | 14257 |
| 60 Hz | 11122 | 7130 |
| 120 Hz | 5563 | 3567 |
| 150 Hz | 4449 | 2852 |

Bei k=1 sind es in diesem Beispiel etwa 0,170 s zusätzlicher
Abzug bei 60 Hz, aber nur 0,085 s bei 120 Hz. Bei k=2 sind
es rund 0,109 s bzw. 0,054 s. Das ist nicht die tatsächliche
Nutzungsdauer einer Rakete, denn die gewöhnliche Alterung,
Zielbewegung, Sichtbarkeit, Wand- und Objektkollisionen und
spätere Physik bleiben ausgeschlossen. Eine höhere
Simulationsrate verschärft hier die Lenkcharakteristik und
reduziert den Zusatzabzug; diese Richtung des Effekts ist
nicht als allgemeine Aussage über reales Spielverhalten zu
übertragen. Mit festen Simulationsbesuchen bleibt dieser
Mechanismus von der Präsentationsrate getrennt; die
gewählte Simulationsrate ist selbst eine Kompatibilitätsfrage.

[Technischer Vertrag mit exakten Rohwerten, Quellen und
Reproduktion](../file-formats/D1_HOMING_DIRECTION_CADENCE.md),
[unabhängiger Python-Rechenzeuge](../../modern/tools/verify_d1_homing_direction.py).
Lokal: zehn exakte Zeitpartitionsergebnisse, 24
Lebenszeitgrenzen, acht Gleich-/Gegenrichtungsfälle und sechs
Geschwindigkeitsgrenzen, 5000 beschränkte vorzeichenbehaftete
Vektorbesuche. 118.395 Vergleiche der erreichten Rechenoperationen
gegen die vorhandenen, frisch kompilierten C89-Helfer
(GCC 14.2/UBSan, Python 3.12.16); 13 Originalquellblobs
und Arbeitsdateien stimmen überein. Reiner Python-Lauf
ebenfalls bestanden. Kein C89-Produktionspfad geändert,
keine neue Validierung oder Schreibfreigabe. Keine
Originalspiel-/Privatdatenprüfung; CI separat.

### Die Homing-Ausrichtung: Geschwindigkeit, Zeit und Matrix (PR #256)

[PR #256](https://github.com/ixylon88/DescentMaster-Revival/pull/256)
schließt unmittelbar an die Lenk- und Retention-Rechenzeugen von
PR #254 und #255 an. Flugrichtung und sichtbare Blickrichtung sind
verschiedene Zustände. Die vorherige Beschreibung der Ausrichtung
zur Geschwindigkeit wird hier präzisiert: Nicht nur deren Richtung,
sondern auch deren Betrag geht in den Matrixaufbau ein.

**Überraschung im Quelltext.** Der an die Ausrichtungsroutine
übergebene Vektor wird im Kommentar als normalisiert beschrieben,
aber der Controller skaliert ihn zuvor mit der Geschwindigkeit.
Zwischen dieser Skalierung und dem Aufruf findet keine weitere
Normierung statt. Das gilt im Zweig mit bereits ausgewähltem Ziel
und Polygon-Rendertyp aus der Waffenressource, vor späterer
Geschwindigkeitsbegrenzung und Physik.
[LASER.C 967–1008](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L967-L1008),
[889–906](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L889-L906),
Blob `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647`.

Sei Q=65536, F die rohe FrameTime, f der bisherige
Vorwärtsvektor und v die bereits skalierte Geschwindigkeit.
Komponentenweise wird zunächst berechnet:

    b_i = f_i + floor(v_i * 8F / Q).

Danach erfolgt die Quick-Normalisierung von b und der Neuaufbau
der Orientierungsmatrix nur anhand des neuen Vorwärtsvektors.
Für ideal euklidisch normierte Richtungen und den Winkel theta
zwischen f und v ist der Drehwinkel anschaulich

    phi = atan2(w * sin(theta), 1 + w * cos(theta)),
    w = 8 * Delta t * Geschwindigkeitsbetrag.

Die Formel illustriert den Einfluss von Zeit und Betrag, ersetzt
aber nicht die diskrete Festkommarechnung. Bei F=1092 (~60 Hz),
f=(0,0,Q) und v=(sQ,0,0) ergibt der Rechenzeuge:

| Betrag s | b.x, b.z (roh) | Drehwinkel |
|---:|---|---:|
| 1 | 8736, 65536 | 7,592506° |
| 8 | 69888, 65536 | 46,840714° |
| 20 | 174720, 65536 | 69,440169° |

Der Betrag 1 ist ein illustrativer Einheitsvektor, keine
Behauptung über eine im Spiel erreichbare Waffengeschwindigkeit.
Eine Portierung, die hier nur die normierte Richtung einsetzt,
ändert das Ergebnis der blendenden Vektoraddition.

![Einfluss von Betrag und Zeit, getrennte Winkel zur Zielrichtung und Sonderfälle der Matrix](figures/d1-homing-visual-orientation.svg)

**Gekoppelte Richtungs- und Ausrichtungsrechnung.** Wir verwenden
wie in PR #255 die Einfachaddition mit festem Zielversatz,
diesmal in der x/z-Ebene, und führen zusätzlich pro Besuch
den Matrixaufbau aus. Anfangs v=(0,0,8Q), f=(0,0,Q),
Zielversatz (Q,0,0), Höchstgeschwindigkeit 8Q. Gleiches
Zeitintervall: 4369 rohe Zeiteinheiten (~0,067 s).

| Nominale Rate | Besuche | Restwinkel Flugrichtung | Restwinkel Blickrichtung |
|---:|---:|---:|---:|
| 15 Hz | 1 | 45,000000° | 52,901039° |
| 30 Hz | 2 | 22,833467° | 34,613483° |
| 60 Hz | 4 | 5,375858° | 16,357668° |
| 120 Hz | 8 | 0,324950° | 6,233604° |
| 150 Hz | 10 | 0,080372° | 4,752751° |

Die sichtbare Ausrichtung hinkt in diesem Modell der
Flugrichtung hinterher; selbst bei konstant gehaltenem
Geschwindigkeitsvektor ergeben die verschiedenen Zeitpartitionen
unterschiedliche Blickrichtungen. Die Ausrichtung ist nicht
bloß optischer Natur: Die Retention-Prüfung verwendet den
Vorwärtsvektor der Orientierung, nicht den Geschwindigkeitsvektor
([LASER.C 514–524](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L514-L524)).
Eine veränderte Orientierung kann daher auch spätere
Zieleignung beeinflussen. Die Zielauswahl, Bewegung des Ziels,
Positionsfortschreibung, Kollision, Alterung und spätere Physik
sind in diesem konditionalen Modell nicht simuliert.

**Matrix und Sonderfälle.** Die bereits schnell normierte
Richtung wird nochmals gewöhnlich normiert (DOS-Integerwurzel).
Für den dadurch erhaltenen Vorwärtsvektor z verwendet der
Nur-Vorwärts-Matrixaufbau außerhalb der exakt senkrechten
Richtung den normalisierten Rechtsvektor (z.z,0,-z.x)
und berechnet oben=z×rechts ohne abschließende eigenständige
Normierung. Die alten Rechts- und Obenvektoren werden nicht
übergeben; die vorherige Rollorientierung wird nicht erhalten.
[VECMAT.ASM 585–657](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L585-L657),
[1079–1133](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L1079-L1133),
Blob `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4`;
[FIX.ASM 1163–1323](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L1163-L1323),
Blob `b7d5498fdd115669902d87ad84b7833f72abf0ac`.

Zwei konstruktive Grenzbeispiele:

- Bei f=(0,0,Q) und v=(0,0,-8Q) ist b.z=Q-64F.
  Für F=1023, 1024, 1025 ergibt sich +64, 0, -64.
  Die beiden Nichtnullfälle erzeugen entgegengesetzte
  Vorwärtsrichtungen; im Nullfall wird vor den Matrixschreibungen
  abgebrochen, also keine neue Basis rekonstruiert. Ob dieser
  Zustand im Controller tatsächlich erreichbar ist, bleibt offen.
- Bei direkter Übergabe von q=(1,Q,1) an den Nur-Vorwärts-Aufbau
  ist die gerundete horizontale Länge des Rechtsvektor-Saates
  (1,0,-1) genau 1. Er liefert daher rechts=(Q,0,-Q),
  oben=(-Q,2,-Q), z=(1,Q,1). Rechts hat Länge sqrt(2)
  statt 1. Exakt senkrecht wählt die Routine einen eigenen
  Achsenfall mit Einheitsvektoren. Die numerische Empfindlichkeit
  nahe der Senkrechten ist ein konditionaler Festkommabefund,
  keine nachgewiesene Spielstandkorruption.

Damit ist auch für diese Matrix kein bedingungsloses
Orthonormalitätskriterium gerechtfertigt, ohne erreichbare
Zustände und den jeweiligen Konstruktionspfad zu berücksichtigen.

[Technische Details, Rohwerte, Reproduktion](../file-formats/D1_HOMING_VISUAL_ORIENTATION.md),
[Rechenzeuge](../../modern/tools/verify_d1_homing_visual_orientation.py).
Lokal: 15 isolierte und fünf gekoppelte Zeitpartitionsergebnisse,
drei Betragsbeispiele, drei Gegenrichtungszeiten, beide
senkrechten Richtungen, Null und Nahpol sowie 5000 beschränkte
Vektorbesuche. 112.529 Vergleiche der Einzeloperationen gegen
frisch kompilierten C89-Kern (GCC 14.2/UBSan, Python 3.12.16),
15.214 unabhängige Integerwurzel-Modellvergleiche und 14
geprüfte Originalquellblobs samt Arbeitsdateien.
Der reine Python-Lauf und der vorhandene
Orientierungs-Normalisierungszeuge (165.906 Wurzel- und
12.022 Basis-Modellfälle) sind ebenfalls bestanden.
Weder Produktionscode noch Schreibfreigabe verändert;
kein Originalspiel- oder privater Spielstandtest. CI separat.

### Homing: Welche Grenzfälle erreicht die lokale Rechnung? (PR #257)

[PR #257](https://github.com/ixylon88/DescentMaster-Revival/pull/257)
verbindet die drei Untersuchungen zu Retention (#254),
Geschwindigkeitskorrektur (#255) und Matrixbildung (#256)
anhand der tatsächlich vorangestellten lokalen Bedingungen.
Die mathematische Möglichkeit eines Zwischenergebnisses,
seine Erreichbarkeit aus einem vorgegebenen Zustand im
Controller und seine Erreichbarkeit aus einem vollständigen
Spielverlauf sind drei verschiedene Beweisstufen. Wir
untersuchen hier die zweite, nicht die dritte.

Vorausgesetzt wird ein belegtes, nicht bereits zur Löschung
markiertes, endliches, nicht-Flare Polygon-Homing-Objekt
mit synthetischer Ressourcen-Höchstgeschwindigkeit 8Q
(Q=65536), gewöhnlicher FrameTime F und gültigem, nicht
getarntem, sichtbarem Ziel. Die nichtnumerischen Bedingungen
werden vorgegeben, keine Sichtbarkeitsabfrage simuliert.
Die beiden Phasenbedingungen aus PR #254 sind unabhängig:
Signatur für langsame Löschung, Objektslot für die Nachsuche.
Weder eine echte Waffenressource noch Spielhistorie,
Geometrie, Physik oder Explosion wird nachgebildet.

**Erste Einsicht: Ein Nullvektor ist nicht der andere.**
Bei f=(0,0,Q), v=(0,0,-8Q) und Zielversatz (0,0,32Q)
steht das Ziel vor der Rakete, während sie rückwärts fliegt.
Der Retention-Dot ist Q (bestanden), der Dot zwischen
Geschwindigkeits- und Zielrichtung dagegen -Q. Die
Einfachaddition der normierten Richtungen für Polygonobjekte
ergibt exakt null. Damit wird die skalierte Geschwindigkeit
null; doch bei der anschließenden Ausrichtung erhalten
wir b=f+0=f, also gerade **keinen** Nullvektor im Matrixaufbau.
Die axiale Basis bleibt in diesem Beispiel erhalten.
Die Doppeladdition für Nichtpolygon-Ressourcen führt dagegen
zu v=(0,0,8Q), ohne den Polygon-Matrixaufruf.
[`LASER.C` 491–528](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L491-L528),
[911–1008](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L911-L1008),
Blob `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647`.

Für f=t=(0,0,Q) gilt allgemeiner: Die normalisierte
alte Geschwindigkeit hat u.z>=-Q. Also ist (u+t).z>=0.
Quick-Division und nichtnegative Skalierung ändern diese
Vorzeichenbedingung nicht; dadurch ist b.z>=Q.
In dieser eingeschränkten Achsengeometrie ist der
direkte Orientierungsnullfall aus PR #256 ausgeschlossen.
Das ist kein globaler Ausschluss für beliebige Richtungen.
Ein hypothetischer späterer Besuch mit weiterhin v=0
kann auf der Signaturphase 0 vor dem Lenken löschen; bei
den drei anderen Phasen und sonst erfüllten Bedingungen
kann erneut Geschwindigkeit aufgebaut werden (4368 roh
bei F=1092 und Höchstgeschwindigkeit 8Q).
Die Wandantwort kann Flugrichtung getrennt von Orientierung
ändern ([PHYSICS.C 938–946](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L938-L946));
ein tatsächliches Rückwärtsfliegen einer bestimmten
Originalwaffe ist daraus nicht abgeleitet.

![Gegenläufige Flugrichtung, Nahpol-Intervallgrenzen und Lebenszeitprüfung](figures/d1-homing-branch-reachability.svg)

**Zweite Einsicht: Der Nahpol-Sonderfall lässt sich bereits
mit einer exakt orthonormalen Ausgangsmatrix erzeugen.**
Wir starten exakt aufwärts f=(0,Q,0),
rechts=(Q,0,0), oben=(0,0,-Q),
mit v=(24,8Q,24) und Zielversatz (96,32Q,96).
Alter 8193, Lebenszeit vor Alterung Q. Die Winkelprüfung
liefert immer 65534, oberhalb sämtlicher gewöhnlicher
Retention-Grenzen. Der Geschwindigkeits-Dot 65532 setzt
keinen zusätzlichen Lebenszeitabzug in Gang. Nach der
Lenkung lautet der Geschwindigkeitsvektor stets
(16,524292,16), noch vor der späteren Begrenzung.

| Rohe FrameTime F | b (roh) | Neuer Vorwärtsvektor | Länge rechts |
|---:|---|---|---:|
| 1023 | (1,131008,1) | (0,Q,0) | 1 |
| 1024 | (2,131072,2) | (1,Q,1) | sqrt(2) |
| 1025 | (2,131136,2) | (0,Q,0) | 1 |
| 1092 | (2,135424,2) | (0,Q,0) | 1 |
| 1093 | (2,135488,2) | (0,Q,0) | 1 |

Bei F=1024 führt schon die Quick-Normalisierung zu
(1,Q,1). Die gewöhnliche Normierung erhält diese Werte.
Der Rechtsvektor (Q,0,-Q) hat die Länge sqrt(2) statt 1,
oben=(-Q,2,-Q). Bei einem Rohwert mehr oder weniger ist
die Basis hingegen exakt orthonormal. Die vollständige
Prüfung aller 12.672 gewöhnlichen F-Werte für dieses
Eingabepaar zeigt vier zusammenhängende Intervalle:

| F einschließlich Grenzen | Anzahl | Rechtslänge |
|---|---:|---:|
| 436–1023 | 588 | 1 |
| 1024 | 1 | sqrt(2) |
| 1025–1535 | 511 | 1 |
| 1536–13107 | 11.572 | sqrt(2) |

Bei einem zweiten Ausgangspaar v=(32,8Q,32) und
Zielversatz (128,32Q,128) entsteht dieselbe verlängerte
Rechtsachse sogar bei beiden 60-Hz-nahen Werten
1092 und 1093. Der Retention-Dot 65533 besteht.
Die beabsichtigte Zeittaktung allein schließt den
Effekt also nicht aus. Die spätere Rotationsphysik
kehrt bei Rotationsgeschwindigkeit UND Rotationsthrust
gleich null bereits vor ihrer Matrixkorrektur zurück:
[PHYSICS.C 455–468](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L455-L468),
[548](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L548),
Blob `604b1fbc8448004ef84a8854af2d1d0951a66397`.
Eine automatische Reparatur bei jedem Objektbesuch
ist daher nicht gegeben. Die tatsächliche Erreichbarkeit
aus realem Spielverlauf, Ressourcenbelegung und anschließende
Speicherung bleiben zu prüfen.

**Dritte Einsicht: Der Zeitpunkt des Lebenszeitabzugs ist
entscheidend.** Die äußere Objektfunktion zieht zuerst F
ab, danach prüft der Waffencontroller auf negative Zeit.
Nach dem Lenken und ggf. zusätzlichem Abzug 4F wird noch
die Orientierung berechnet. Erst nach Rückkehr prüft
die äußere Objektfunktion erneut auf negative Zeit, noch
vor der normalen Bewegung. Bei F=1092 und dem obigen
Gegenrichtungsbeispiel gilt:

| Lebenszeit L vor Alterung | Rest | Erreichter Fall |
|---:|---:|---|
| 1091 | -1 | Keine Lenkung |
| 1092 | -4368 | Lenkung und Matrix, danach abgelaufen |
| 5459 | -1 | Lenkung und Matrix, danach abgelaufen |
| 5460 | 0 | Bewegungsprüfung erreicht |
| 5461 | 1 | Bewegungsprüfung erreicht |

Null ist nicht negativ. Andere Löschgründe bleiben
separat; aus der bloßen Existenz zweier Explosionsaufrufstellen
wird keine Aussage über tatsächlich ausgeführte Explosionen
abgeleitet. Quellen:
[OBJECT.C 1901–1952, 1988–2005](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1901-L2005),
Blob `abecf7abceb472073d56a69375a301185520a731`;
[LASER.C 911–1008](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L911-L1008).
Auch die Altersgrenze 8192 ist noch geradeaus; bei 8193
wird unter den übrigen Voraussetzungen gelenkt.

**Folgerung für unseren Editor:** Weder exakt parallele
Flug- und Blickrichtung noch pauschal normierte
Matrixspalten können ohne producer- und kontextbezogene
Qualifikation als notwendige Speicherstandbedingungen
vorausgesetzt werden. Die Nahpol-Aussage ist stärker
als in #256 (gesamte lokale Kette statt direkter
Matrixeingabe), jedoch noch keine echte Spielstandmessung.

[Technischer Vertrag, Rohwerte, Reproduktion](../file-formats/D1_HOMING_BRANCH_REACHABILITY.md),
[Rechenzeuge](../../modern/tools/verify_d1_homing_branch_reachability.py).
Lokal: 577.138 Vergleiche der Einzeloperationen gegen
frisch kompilierten C89-Kern (GCC 14.2/UBSan, Python 3.12.16),
24.278 unabhängige Integerwurzel-Modellprüfungen,
12.672 rohe F-Werte des festen Nahpol-Paars und exakte
Gegenrichtungs-, Phasen-, Alters- und Lebenszeitgrenzen.
14 Originalquellblobs samt Arbeitsdateien abgeglichen.
Reiner Python-Lauf, vorheriger Retention-Zeuge (12.672
C89-Grenzvergleiche und sechs Fehleraufrufe) und der
Matrixzeuge aus #256 (112.529 C89-Einzelvergleiche,
15.214 Wurzel-Modellprüfungen) ebenfalls bestanden.
Win64-Timing-Testplan [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
verknüpft #254–256. Keine Änderung am Produktionskern,
Port oder Schreib-Gate, kein Originalspiel-/Privatdatentest,
CI separat.

### Homing: Von der Erzeugung bis zur Geschwindigkeit nach der Kollision (PR #258)

[PR #258](https://github.com/ixylon88/DescentMaster-Revival/pull/258)
schließt die lokale Erzeugungsrechnung und eine nachfolgende
bedingte Wandantwort an #254–257 an. Es geht darum, warum
die auf einen gespeicherten Zustand angewandte intuitive
Erwartung „Rakete zeigt in Flugrichtung“ nicht ausreicht.
Wir verwenden synthetische Waffenressourcen und gelieferte
Schnittbefunde, keine Originalspielverläufe.

**Beim Abschuss.** Der gewöhnliche Homing-Abschuss des
Spielers verwendet den Vorwärtsvektor ohne Streuung. Die
Geschwindigkeit wird aus dem vom Aufrufer gelieferten
Vektor skaliert, nicht aus einer erneut normierten Richtung.
Für Polygon- oder Homing-Ressourcen wird die Matrix mit
diesem Vektor und dem Obenvektor des unmittelbaren
Elternobjekts aufgebaut, selbst wenn die Besitzerzuordnung
auf ein weiter oben liegendes Objekt verweist.
[`LASER.C` 309–325](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L309-L325),
[373–400](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L373-L400),
[801–853](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L801-L853),
Blob `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647`.
Der Up-Hint-Matrixaufbau ist ein eigener Pfad. Wenn der
Zusatzvektor problematisch ist, gelangt er zum Nur-Vorwärts-
Aufbau aus #256. Im Original-Assembler ist die geringere
Präzision nahe senkrechter Richtung sogar schon als
Quellkommentar erwähnt:
[VECMAT.ASM 984–1088](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L984-L1088),
Blob `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4`.
Das ist ein historischer Quellhinweis, keine Messung der
von uns konstruierten Nahpol-Zustände.

Nur für Proximity übernimmt der Start einen skalaren
Anteil der Elterngeschwindigkeit: den Quick-Betrag, mit
negativem Vorzeichen bei negativem Dot zur Eltern-
Blickrichtung. Es ist nicht die Projektion selbst;
auch rein seitliche Bewegung gibt den positiven Betrag.
Andere Waffen übernehmen diesen Betrag nicht. Smart-Kinder
starten mit einem Viertel der Ressourcen-Geschwindigkeit,
und nichtnull Ressourcen-Schub halbiert den Skalar nochmals.

| Synthetisches S=32, d=+z | Startgeschwindigkeit | Gespeicherter Schub bei T=3 bzw. 0 |
|---|---:|---:|
| Gewöhnlich, T=0 | 32 | 0 |
| Gewöhnlich, T=3 | 16 | 3 |
| Smart-Kind, T=0 | 8 | 0 |
| Smart-Kind, T=3 | 4 | 3 |

Die Werte sind Beispieldaten, keine Messung der PIG-Tabelle.
Bei nichtnull Ressourcen-Schub entsteht der gespeicherte
Schub aus dem bereits skalierten Geschwindigkeitsvektor
und dem Festkommaquotienten T/Startskalar. Bei der Erzeugung
werden die Physikflags zunächst null gesetzt; für die
qualifizierten booleschen Ressourcenfelder werden nur die
erreichten Persistenz-, Bounce- und Flare-Stick-Bits
eingetragen, nicht PF_USES_THRUST (0x40), auch wenn ein
Schubvektor gespeichert wurde.
[OBJECT.C 1417–1475](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1417-L1475),
Blob `abecf7abceb472073d56a69375a301185520a731`;
[LASER.C 278–295](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L278-L295),
[396–400](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L396-L400).
Ressourcen-Schub, gespeicherter Schub und angewendeter Schub
sind also drei verschiedene Dinge. Beim synthetischen
Geschwindigkeitsbetrag 16, Masse 1, Drag 1/8, gespeichertem
Schub 3 und F=1024 wird ohne das Flag daraus 14, mit
dem Flag 16,625. #253 setzte das Flag separat voraus;
diese Beispiele dürfen nicht als tatsächlich erreichte
Beschleunigung eines neu erzeugten Geschosses ausgelegt
werden. [PHYSICS.C 641–680](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L641-L680),
Blob `604b1fbc8448004ef84a8854af2d1d0951a66397`.

**Lokaler Erzeugungszeuge eines Smart-Kindes.** Das Kind
normiert den vorgegebenen Zielversatz schnell, addiert
ein Viertel des unabhängig schnell normierten Zufallsvektors
und normiert erneut. Wir geben die Zufallsrückgaben
(16384,16384,32704) vor. Der Vektor vor der ersten
Normierung ist (1,0,16320), danach (4,0,Q), Q=65536.
Mit axialem Zielversatz (0,0,32Q) entsteht die Summe
(1,0,81920), aus der Quick-Normalisierung exakt +z.
Der axiale Oben-Hinweis erzeugt eine Einheitsmatrix.
Mit synthetischer Höchstgeschwindigkeit 32Q, Schub und
Drag null entsteht somit v=(0,0,8Q), Bounce-Bit 0x04,
keine Rotation. Die Zufallsfolge, Ressourcenbelegung und
Geometrie sind vorgegeben, nicht als realer Verlauf
bewiesen.
[AI.C 1693–1700](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1693-L1700),
Blob `85a092e4844ff0f3ff17405438052a91883ce876`;
[LASER.C 1235–1265](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1235-L1265).
Im anfänglichen Geradeausintervall bleibt das Bounce-Bit
erhalten. Erst bei Alter>8192 und erfüllten vorherigen
Waffencontroller-Bedingungen wird es für die Smart-Kinder
noch **vor** der Zielprüfung entfernt, auch bei erfolgloser
Zielsuche.
[LASER.C 945–956](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L945-L956).

![Startskalierung und maßstäbliche Hin-, Rück- und Nettowege dreier axialer Wandkontakte](figures/d1-homing-launch-wall-motion.svg)

**Wandabpraller: Nicht die momentane, sondern die mittlere
Geschwindigkeit entscheidet über den Endwert.** Nehmen
wir den erzeugten axialen Zustand in der Geradeausphase
ohne zuvor veränderte Geschwindigkeit, F=1024 (1/64 s),
ausreichende Lebenszeit, keine Rotation, keine
Geschwindigkeitsbegrenzung und keine Drag-/Schubänderung.
Die beabsichtigte Rohstrecke beträgt A=8192.
Wir setzen einen gültigen Wandkontakt des Mittelpunkts
auf der axialen Strecke bei Rohabstand h voraus und
einen anschließend freien Rückweg. Der Wandnormalenvektor
lautet (0,0,-Q). Der Wandcallback kehrt bei PF_BOUNCE ohne
die gewöhnliche Trefferverarbeitung zurück; damit erreicht
der lebende Körper die Reflexionsrechnung.
[COLLIDE.C 862–881](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L862-L881),
Blob `a1f69c859ffda308c8f0b5a688f857d7c70c600c`.
Die Reflexion ergibt in diesen axialen Festkommaoperationen
exakt -8Q. Die Orientierung ist unverändert. Aber die
verbleibende Zeit R wird mit der tatsächlich erreichten
Strecke bestimmt:

    R = floor(F*(A-h)/A) = floor((8192-h)/8)
    Nettoweg = h - 8R
    End-v = floor(Nettoweg * trunc(Q*Q/F) / Q)
          = 64 * Nettoweg   (F=1024).

[PHYSICS.C 838–891](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L838-L891),
[903–957](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L903-L957),
[1027–1050](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L1027-L1050):
Die Engine setzt nach den Versuchen (wenn nicht als gestoppt
markiert) die Geschwindigkeit aus der gesamten realisierten
Verschiebung und ursprünglichen FrameTime neu. Nicht aus
dem letzten Reflexionsvektor oder der Restzeit.

| Kontakt h (roh) | Restzeit R | Momentan reflektiert (roh) | Nettoweg (roh) | End-v (roh) |
|---:|---:|---:|---:|---:|
| 2048 | 768 | -524288 | -4096 | -262144 |
| 4095 | 512 | -524288 | -1 | -64 |
| 4096 | 512 | -524288 | 0 | 0 |
| 4097 | 511 | -524288 | 9 | 576 |
| 6144 | 256 | -524288 | 4096 | 262144 |

Dasselbe reflektierte v=-8 ergibt bei einem frühen,
mittigen und späten Kontakt also End-v=-4, 0, +4.
Bei allen drei ist die Blickrichtung unverändert +z.
Wir haben alle 8191 möglichen inneren Rohkontaktabstände
des einen axialen Beispiels überprüft: 4095 negative,
einen Nullfall, 4095 positive Endwerte. Keine Aussage über
die Häufigkeit in echten Levels. Bei den Nachbarn von
h=4096 treten -64 bzw. +576 auf, da R abgeschnitten wird.
Schon ohne Kollision entsteht bei F=1092/1093 aus
v=524288 der Endwert 524287 durch die zwei Festkomma-
Operationen; bei F=1024 sind sie exakt.

Dies reicht als lokaler Erzeugungs- und Bewegungszeuge
dafür, dass ein Smart-Kind in einer bedingten axialen
Wandreaktion die Nullgeschwindigkeit oder Rückwärtsbewegung
erhalten kann, ohne dass die Orientierung geändert wurde.
Nicht abprallende, nicht-Flare Waffen werden im gewöhnlichen
Wandtrefferverarbeitungspfad dagegen zur Löschung markiert
([COLLIDE.C 928–971](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L928-L971)).
Ein tatsächlicher Treffer einer bestimmten Polygon-Homing-
Waffe oder ihre Erreichbarkeit der Nahpol-Paare von #257
ist damit nicht bewiesen. Die Smart-ID und der Polygon-
Ressourcentyp bleiben getrennte Bedingungen. Ein Folge-
besuch mit kleiner Geschwindigkeit muss wieder den
Signaturphasentest aus #257 passieren.

**Folgerung:** Gespeicherte Flugrichtung, reflektierte
Momentangeschwindigkeit, Blickrichtung und gegebenenfalls
Schub dürfen weder als gleich noch als feste Startinvariante
vorausgesetzt werden. Für die spätere Validierung wird
der tatsächlich erreichte Erzeugungs-/Kollisionspfad
wichtig; keine Schreibfreigabe aus dieser Betrachtung.

[Technischer Vertrag, Rohwerte, Reproduktion](../file-formats/D1_HOMING_LAUNCH_AND_WALL_MOTION.md),
[Rechenzeuge](../../modern/tools/verify_d1_homing_launch_wall_motion.py).
Lokal: 73.980 Einzeloperationsvergleiche mit frisch
kompiliertem C89-Kern (GCC 14.2/UBSan, Python 3.12.16),
drei unabhängige Integerwurzel-Modellprüfungen, 8191
axiale Kontaktabstände, Startreduktionen, 16 boolesche
Flagvarianten, Proximity-Vergleiche, Schub-Flag-Witness,
Smart-Erzeugungszeuge und drei kollisionsfreie Zeitwerte.
15 Originalquellblobs samt Arbeitsdateien abgeglichen.
Reiner Python-Lauf und #257 (577.138 C89-Vergleiche,
24.278 Wurzel-Modellprüfungen, 12.672 F-Werte) bestanden.
Keine Originalspiel-, Originaldaten- oder Privatsnapshot-
Prüfung; keine Änderung am Produktionskern oder am Port,
CI separat.

### PR #259 – Die Beobachtungsgrenze des Spielstands

Erstmals legen wir die untersuchten Raketen- und Physikzustände
an die tatsächliche Speicherphase des Originalspiels an. Wann
sieht der Editor das Ergebnis, und wann nur einen vorläufigen
Zustand? Der reguläre registrierte Singleplayer-Pfad mit Alt+F2
ist in [GAME.C 2908–2957](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2908-L2957),
[3568–3577](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3568-L3577)
und [3954–4050](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L4050)
erkennbar. Das Speichern erfolgt **mitten in ReadControls**,
nach Sekundärfeuer und vor dem Inkrement von GameTime,
der Löschrunde und dem Objektpass. Das Primärfeuer des
aktuellen Durchlaufs erfolgt erst später. Ein gerade erfolgreich
erzeugter Sekundärflugkörper kann somit bereits mit
creation_time=GameTime und initialer Lebenszeit gespeichert
sein, ohne die erste Bewegung ausgeführt zu haben.
Die Homing-Warnentfernung im Spielerrecord wird erst nach
dieser Speichergrenze auf -1 zurückgesetzt und durch die
nachfolgenden Controller aktualisiert.

![Beobachtungsgrenze beim Speichern: die Spielschleife links wird für den Save-Writer rechts unterbrochen; markierte und innere freie Slots werden mitgeschrieben.](figures/d1-save-observation-boundary.svg)

**Das überraschende Detail – sogar beim Speichern ändern
sich Renderzustände.** Der reguläre Save-Writer erzeugt bei
verfügbarem Canvas das Vorschaubild mit render_frame(0)
([STATE.C 593–710](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L593-L710)).
Dieser Aufruf erhöht FrameCount um eins
([RENDER.C 1677–1764](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L1677-L1764)),
ohne das GameTime-Inkrement des Spielschleifendurchlaufs
auszuführen. Falls kein Canvas angelegt werden kann, schreibt
der Writer statt dieses Renderns ein Nullbild. Auch die Liste
gerenderter Roboter und Spieler wird durch den Renderpfad
neu aufgebaut; sie dient der Zielsuche bei der Erzeugung
von Spielerraketen. Der Renderpfad kann zudem Automap-
Besuchsbits setzen, die erst später geschrieben werden.
Keine konkrete Veränderung eines realen Levels oder Ziels
gemessen. Der Writer löst Morph-Zwischenzustände sogar
direkt im lebenden Objektarray auf, bevor er dieses schreibt.

Sei N unmittelbar vor dem Thumbnail der Renderzähler und
d=1 bei regulärem abgeschlossenem Thumbnail-Rendern,
sonst d=0 beim Nullbild. Für die nächst erreichten
Controllerprüfungen (ohne weitere Renderaufrufe) gilt:

- Langsame Waffe: ((N+d) XOR Signatur) AND 3 = 0.
- Suche bei verlorenem Homing-Ziel:
  ((N+d) XOR Objektslot) AND 3 = 0.

Beide sind nur die jeweilige Phasenbedingung, nicht die
vollständige Aktion; insbesondere löscht der frühere
Langsamkeitsguard bei erfüllten übrigen Bedingungen sofort
und eine folgende Homing-Suche findet dann nicht statt.
Bei N mod 4=3, Signatur mod 4=3, Slot mod 4=0
wechselt das Paar der Phasenbedingungen von (ja, nein)
zu (nein, ja). GameTime ist in beiden Speicherfällen
identisch. Weder FrameCount noch FrameTime sind als solche
im untersuchten Writer enthalten. Der Editor darf also
nicht aus der gespeicherten Spielzeit eine eindeutige
Homing-Phase rekonstruieren.

**Ein totes Geschoss ist nicht automatisch ein freier
Objektplatz.** Die Löschrunde liegt am Anfang von
object_move_all, nicht an dessen Ende
([OBJECT.C 1831–1859](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1831-L1859),
[2034–2069](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2034-L2069)).
Eine Waffe kann durch Restlebenszeit oder Homing-Abzug
zur Löschung markiert werden
([OBJECT.C 1918–1953, 1988–2003](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1988-L2003)).
Die nächste Speichermöglichkeit liegt noch vor der
nächsten Löschrunde. Wenn sie bis dahin nicht anders
gelöscht/ersetzt wurde, hat sie weiterhin Typ 5, eine
Signatur und gesetztes OF_SHOULD_BE_DEAD (Maske 0x02).
Erst obj_delete ändert den Typ auf 255 und die Signatur
auf -1; ein innerer Loch-Slot kann dennoch alte Bytes
enthalten. Ein Slot oberhalb Highest_object_index
wird gar nicht geschrieben. Der Writer schreibt alle
Slots bis einschließlich dieses Index ungefiltert.
Der Leser verknüpft auch die noch belegten markierten Slots
neu; er rekonstruiert keine vollständige Laufzeithistorie.

Der Editor muss die belegte, aber zur Löschung vorgemerkte
Waffe, die noch unmarkierte Waffe mit Restlebenszeit null
und den freien Slot unterscheiden. Negative Restlebenszeit
bei einer markierten Waffe ist für sich genommen kein
Korruptionsnachweis. Aus einem möglicherweise nicht
mehr ausgeführten Controller folgt aber keine allgemeine
Freigabe der restlichen strukturellen Daten.

[Technischer Vertrag, Quellen und Reproduktion](../file-formats/D1_SAVE_OBSERVATION_BOUNDARY.md),
[synthetischer Zeuge](../../modern/tools/verify_d1_save_observation_boundary.py),
[PR #259](https://github.com/ixylon88/DescentMaster-Revival/pull/259).
Lokal: 14 gepinnte Quellblobs samt Arbeitsdateien abgeglichen;
sieben synthetische Slots (1852 Bytes mit Count), darunter
zwei vorgemerkte Lebenszeitwerte -1, ein Nullwert, ein
Loch und ein neu erzeugtes Sekundärgeschoss; 128
Phasenpaare geprüft, bei 48 von 64 Ausgangstripeln ändert
sich mindestens eine bedingte Phasenentscheidung. 128
Vergleiche mit frisch kompiliertem C89-Trackingprädikat
und zwei C89-Identitätsvergleiche (PENDING/FREE);
bestehende Objekt-Tests 12.883 Prüfungen, null Fehler.
GCC 14.2.0 mit UBSan, Python 3.12.16; auch der reine
Python-Lauf bestanden. Keine echte Speicherdatei,
Originalspiel- oder Port-Ausführung, keine Produktionsänderung.
Als Nächstes zeitliche Snapshot-Felder von abgeleiteten
Cache-Zuständen getrennt qualifizieren; keine Erfindung
fehlender Laufzeithistorie.

### PR #260 – Was vom Engine-Zustand beim Laden übrig bleibt

Ein Spielstand ist ein selektiver Dump, kein vollständiger
Prozess-Snapshot. Im regulären In-Level-Load des registrierten
DOS-Quellstands liest STATE.C zunächst GameTime, startet
den Level und überschreibt erst danach die initialisierten
Spielerdaten, Auswahl und Objektzustände. Beim StartLevel
werden die aktuelle Fusion-Ladung und die Auto-Fire-Zeit
genullt; anschließend setzt STATE.C vier weitere Feuer-
und Sound-Zeitfelder auf GameTime. Quellen:
[STATE.C 871–914](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L871-L914),
[1025–1043](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1025-L1043),
[GAMESEQ.C 1630–1674](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1630-L1674).
reset_time stellt nur die Timer-Basis neu ein, nicht
GameTime. Die Spielenergie im gespeicherten Player-Record
wird nach dem Levelstart übernommen.

![Beim Laden erhaltene, neu gesetzte und nicht rekonstruierbare Laufzeitzustände; Unterschiede zwischen Schiffsladung und Bolzen sowie die Sprungstelle des Fusion-Multiplikators.](figures/d1-restore-temporal-state.svg)

**Fusion: drei verschiedene Werte.** Energie des Schiffs,
noch nicht abgefeuerte Fusion-Ladung und der bereits im
flugfähigen Geschoss befindliche Schadensmultiplikator
sind nicht identisch. Beim Beginn der Ladung (C=0)
kostet ihre erreichte Aktualisierung 2Q Energie,
zusätzlich zu F=FrameTime für jeden Ladungsdurchlauf,
während C um F zunimmt (Q=65536).
[GAME.C 4048–4112](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4048-L4112).
Wird bei synthetischen 100 Energie eine Spielsekunde
(64 Schritte mit F=1024, keine anderen Änderungen)
geladen, bleiben 97 Energie und C=Q. Nach Restore
bleiben die 97 Energie, aber C=0 und kein geplanter
Fusion-Auto-Fire. Ein späterer erneuter, tatsächlich
erreichter Ladebeginn kostet deshalb erneut 2Q
(zusätzlich zum Zeitanteil). Es gibt keine Rückzahlung
für den verworfenen Ladezustand.

Ein älteres, bereits erfolgreich erzeugtes Fusion-Geschoss
besitzt dagegen einen eigenen Multiplikator (+174 im
aktiven Weapon-Record). Bei erfolgreicher Erzeugung
mit Spieler als direktem Parent gilt im gepinnten
Singleplayer-Pfad
([LASER.C 253–274](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L253-L274)):

| Rohladung C | Rohmultiplikator m |
|---|---|
| C ≤ 0 | Q |
| 0 < C ≤ 4Q | Q + floor(C/2) |
| C > 4Q | 4Q |

Überraschung: Die bei 4Q endende lineare Strecke
erreicht m=3Q, dann kommt ein Sprung auf 4Q, sobald
C um eine einzige Rohwerteinheit zunimmt.
Exakt: C=262143/262144/262145 liefert
m=196607/196608/262144. Die Skizze verbindet die
16.16-Stufen nur zur anschaulichen Darstellung.
Beispielsweise wird in einem erreichten, arithmetisch
qualifizierten Schadenspfad ein Ausgangswert 5Q
durch diesen Faktor zu 15Q bzw. 20Q. Keine Annahme,
dass reale Ladevorgänge jeden Rohwert erreichen
oder dass der Ausgangsschaden einer echten Waffe 5Q
beträgt. Der Multiplikator des bestehenden Bolzens
wird mit dem aktiven Objektrecord gespeichert und
nicht aus der neu initialisierten Ladung berechnet.
Eine Inferenz der Ladung aus der Schiffsenergie oder
alten Geschossen wäre weder eindeutig noch erforderlich.

**Zwei verschiedene Zeitbegriffe.** Primär- und
Sekundärfeuer besitzen absolute Feuerzeitpunkte A,
die der Loader auf die geladene Zeit T setzt.
Bei erreichter, gewöhnlicher Spielerprüfung ist die
Zeitsperre 0 < A-t < kQ (k=2 bzw. 5).
Mit A=T und t≥T kann diese Sperre nicht greifen,
bis andere Aktualisierungen erfolgen. Das ist keine
Garantie, dass gefeuert wird; Eingabe, Munition,
Energie, Ressourcen und tatsächlicher Resume-Zeitpunkt
bleiben separat. Der Reaktor verwendet dagegen eine
persistierte relative Restwartezeit R. Im erreichten
aktiven Zweig entscheidet R<0 über den Eintritt in
die Feuerlogik; R≥0 wird um FrameTime verringert.
Bei R=0 muss also zunächst ein weiterer positiver
Zeitschritt verstreichen, bei R=F zwei. Quellen:
[GAME.C 2269–2308](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2269-L2308),
[CNTRLCEN.C 286–340](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L286-L340).
Den Reaktor-Timer durch eine absolute GameTime
zu ersetzen würde seine Semantik verwechseln.

**Homing-Warnung: abgeleitet, gespeichert, wieder
verworfen.** Die Warndistanz im Player-Record
(+110) ist eine während des vorherigen Objektpasses
akkumulierte minimale Quick-Distanz, nicht eine
exakte Neuberechnung aller später gespeicherten
Positionen. Sie wird beim Laden übernommen und
vor der nächsten regulären Bewegung auf -1 gesetzt.
Die Perioden der Piep-Warnung hängen aber außerdem
von den nicht gespeicherten Zeitpunkten des letzten
Piepens je Renderseite ab. Mit D≥0 lautet die
Schwelle für das Zeitintervall
H(D)=floor(clamp(floor(D/128),Q/8,Q)/2);
die Prüfung ist strikt GameTime-last_beep>H(D).
An den Grenzwerten liegt die Schwelle bei 1/16 s
bzw. 1/2 s. Bei D=64Q und T gleich können die
nicht gespeicherten letzten Pieptöne T und T-Q/2
das Piep-Prädikat zu nein bzw. ja machen.
Keine Simulation der Tonausgabe.
[LASER.C 955–965](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L955-L965),
[GAUGES.C 806–828](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L806-L828).
Weitere nicht serialisierte Phasen betreffen den
Flare-Timer, alternierende Raketenrohre und Spreadfire.
Auch die Feuerzähler werden nicht automatisch durch
die select_weapon-Aufrufe beim Laden genullt: Die
Auswahl ist bereits vorher direkt gelesen worden;
der Reset im Selektor gehört dem Zweig bei
geänderter Auswahl. Keine Garantie über einen
konkreten alten Zählerstand oder einen daraus
folgenden Schuss.

**Folgerung für den Editor:** Beim Laden erhaltene
Zustände, aus vorhandenen Informationen neu
initialisierte Felder und nicht gespeicherte
Prozesshistorie sind unterschiedliche Kategorien.
Auch bei exakt passender Installation kann keine
komplette ursprüngliche Laufzeitfolge garantiert
werden. Nicht automatisch aus Energie, GameTime
oder Zielpositionen unbekannte Werte konstruieren;
die bestehende Schreibfreigabe bleibt unverändert.

[Technischer Vertrag, Quellen und Reproduktion](../file-formats/D1_RESTORE_TEMPORAL_STATE.md),
[synthetischer Zeuge](../../modern/tools/verify_d1_restore_temporal_state.py),
[PR #260](https://github.com/ixylon88/DescentMaster-Revival/pull/260).
Lokal: 18 gepinnte Quellblobs samt Arbeitsdateien
abgeglichen; 388 Byte synthetische Feldauszüge,
262.144 positive lineare Rohladungen, 10 Randfälle,
60 positive/nichtnegative Schadensprodukte mit
frisch kompiliertem C89-Kern verglichen, 72 absolute
Spieler-Zeitvergleiche, sechs Reaktor-Randwerte,
42 Warnzeitvergleiche und paarweise Beispiele
für nicht gespeicherte Historie. Bestehende
Normal-/Festkomma-Tests: 112 Prüfungen, null Fehler.
GCC 14.2.0 mit UBSan, Python 3.12.16; reiner
Python-Lauf ebenfalls bestanden. Keine echte
DGSS-Datei, kein Originalspiel-/Port-Lauf; keine
Produktionsänderung. Nächster Schritt: weitere
laufzeitabhängige Objektfelder und ihre
Restore-Interpretation (z. B. Kontakt- und
Erzeugerzustand) abgrenzen.

### PR #261 – Die Reihenfolge der Objekte ist Teil der Laufzeitgeschichte

Beim Laden werden nicht nur Timer und einzelne Zustände neu
initialisiert (#259/#260). Selbst bei unveränderten Objektpositionen,
Slotnummern und Segmentzuordnungen kann sich ändern, **welches
Objekt eine lokale Kollisionsabfrage zuerst auswählt**. Dazu müssen
drei verschiedene Reihenfolgen unterschieden werden:

- **Objekttabelle:** Der normale Bewegungsdurchlauf besucht die
  belegten, nicht zur Löschung markierten Slots nach dem
  Löschdurchlauf aufsteigend, vorbehaltlich weiterer Mutationen.
  Bestehende belegte Slotnummern werden beim Laden nicht umsortiert.
- **Segmentliste:** Die Laufzeit verkettet Objekte beim Erzeugen
  bzw. erneuten Betreten eines Segments am Kopf. Die gespeicherten
  next/prev-Felder werden vom Loader verworfen, die Segmentköpfe
  geleert und alle belegten Slots aufsteigend wieder am jeweiligen
  Kopf eingefügt. Die Liste ist unmittelbar danach also absteigend
  nach Slotnummer sortiert, einschließlich noch zur Löschung
  markierter Objekte. Letztere bleiben belegt, werden aber von der
  FVI-Kandidatenprüfung übersprungen.
- **Freiliste:** Wie #177 gezeigt hat, wird die historische
  Freigabereihenfolge (LIFO) nicht wiederhergestellt. Bei den
  belegten Slots 0, 2, 4, 5, 7 kann vor dem Laden Slot 3 als
  nächster freier Platz bereitstehen, unmittelbar nach dem Laden
  Slot 1. Das kann später auch die Reihenfolge der neu erzeugten
  Objekte im Bewegungsdurchlauf beeinflussen.

Quellen:
[STATE.C 926–970](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L926-L970),
[OBJECT.C 1185–1234](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1185-L1234),
[OBJECT.C 2034–2069](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2034-L2069)
und [Slotlebenszyklus #177](../file-formats/D1_EXPLOSION_TARGET_UNION.md#slot-identity-signature-reconstruction-and-index-only-explosion-targets-pr-177).
Keine dieser Ordnungen beschreibt die gesonderte Verkettung
angehängter Objekte.

![Historische und rekonstruierte Segmentliste; bei gleichem minimalen Rohabstand wechselt der erste Treffer. Die Festkomma-Wurzel bildet 442 Rohwerte auf denselben Trefferabstand ab.](figures/d1-restored-object-order.svg)

**Warum der Gleichstand relevant ist.** Der lokale FVI-Durchlauf
akzeptiert einen qualifizierten, von null verschiedenen Rohabstand
nur dann als neue Bestdistanz, wenn er *strikt kleiner* ist als die
bis dahin beste Distanz. Bei gleichem minimalen Abstand behält er
also den zuerst gefundenen Kandidaten. Der Rohabstand des Minimums
bleibt bei einer Permutation gleich; die Identität des getroffenen
Objekts kann sich bei einem Gleichstand ändern. Das ist zunächst
nur die lokale Objektprüfung, noch keine Aussage über den endgültigen
Treffer nach Wandprüfung und Portalrekursion. Bei einem tatsächlich
resultierenden HIT_OBJECT übergibt die Physik den gewählten
Objektindex an collide_two_objects und kann unter bestimmten
Bedingungen erneut mit einer Ignore-Liste suchen.
[FVI.C 1056–1093](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1056-L1093),
[PHYSICS.C 961–999](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L961-L999).

**Ein unerwarteter Gleichstand:** Die Abstände müssen geometrisch
nicht einmal gleich sein. Mit Q=65536 betrachten wir eine axiale
Bewegung vom Ursprung bis (10Q,0,0), Kugelmittelpunkt (5Q,y,0)
und kombiniertem Radius 2Q. Für den gewählten inneren Zweig
der Kugelrechnung (#249) gilt bei nichtnegativem y:

    n = 4Q - floor(y*y / Q)
    k = nearest_integer_sqrt(n)
    d = 5Q - 256*k

Wegen der groben historischen Festkomma-Wurzel gilt k=443 genau
für 442 ganzzahlige y-Werte von 65494 bis 65935 einschließlich.
Für alle folgt d=214272; unmittelbar benachbarte Rohwerte liefern
d=214016 bzw. 214528. In kontinuierlicher Geometrie dagegen wächst
die Eintrittsdistanz bei diesen y-Werten strikt mit |y|.
[FVI.C 666–723](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L666-L723),
[FIX.ASM 1163–1250](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L1163-L1250).

Zwei synthetische, kollisionsberechtigte Ziele (Spieler vs.
Nicht-Nahkampfroboter) genügen als Rechenzeuge:

| Slot | Mittelpunkt (Spieleinheiten) | Roh-Trefferabstand |
|---:|---|---:|
| 2 | (5,+1,0) | 214272 |
| 5 | (5,-65935/65536,0) | 214272 |

Slot 2 liegt geometrisch näher am Eintrittspunkt. Vor dem Laden
sei die Segmentliste 2→7→5→0, nach dem Laden 7→5→2→0.
Slot 7 ist zur Löschung markiert und Slot 0 das bewegte Objekt;
beide werden in diesem lokalen Durchlauf übersprungen. Vorher
gewinnt Slot 2, nachher Slot 5 – bei demselben Rohabstand.
Slot 4 liegt derweil in einem anderen Segment. Das ist ein
synthetischer, isolierter Kontaktzeuge, kein beobachteter
Spielverlauf oder Nachweis der Erreichbarkeit in einem echten Level.
Auch zwei unterschiedliche Überlappungen können beide den
historischen Rohwert 1 und den Startpunkt zurückliefern.

**Folgerung für den Editor:** Die gespeicherten Segmentlinks sind
historische Daten, die das Original neu aufbaut. Sie sollten weder
zur künstlichen Schreibfreigabebedingung für die wiederaufgebaute
Reihenfolge werden noch beim Editieren ungefragt normalisiert
werden. Die bestehenden Prüfungen der aktiven Segmentreferenzen
und die Erhaltung unberührter Bytes bleiben maßgeblich. Eine
vollständig identische Fortsetzung der Engine-Historie ist davon
zu unterscheiden. Kein neues Produktionsprädikat, keine Änderung
an Descent-Win64.

[Technische Details, Quellen und Reproduktion](../file-formats/D1_RESTORED_OBJECT_ORDER.md),
[synthetischer Zeuge](../../modern/tools/verify_d1_restored_object_order.py),
[PR #261](https://github.com/ixylon88/DescentMaster-Revival/pull/261).
Lokal: 15 gepinnte Quellblobs samt Arbeitsdateien abgeglichen;
acht synthetische Objektrecords und Anzahl (2116 Byte, kein
vollständiges DGSS); 448 Vergleiche mit dem bestehenden C89-
Kugelkern (darunter sämtliche 442 Plateauwerte und die beiden
unmittelbaren Grenzen); 6000 paarweise verglichene lokale
Reduktionen mit drei Slots, fünf Rohdistanzen und acht
Berechtigungsmasken. In 228 dieser konstruierten Vergleiche
wechselte der Gewinner, ausschließlich bei gleichem Minimum;
alle Minimaldistanzen blieben gleich. Das ist keine empirische
Häufigkeit im Spiel. Bestehende Normal-/Festkomma-Tests:
112 Prüfungen, null Fehler. GCC 14.2.0 mit UBSan, Python
3.12.16; reiner Python-Lauf ebenfalls bestanden. Keine echte
DGSS-Datei, kein Originalspiel-/Port-Lauf. Nächster Schritt:
gespeicherte Attachment-Ketten und sonstige Objektbuchhaltung
beim Laden von den wiederaufgebauten Segmentlisten abgrenzen.

### PR #262 – Angehängte Feuerbälle und der vergessene Trümmerzähler

Wir haben bei #261 gesehen, dass der Loader die Segmentlisten
neu aufbaut. Das gilt aber **nicht für jede Verkettung**.
Ein Roboter kann beispielsweise mehrere Feuerbälle tragen.
Der Kopf dieser Attachment-Liste (+16), die aktivierende Flagge
OF_ATTACHED (Bit 0x10 bei +13) und die drei Indizes parent,
prev und next im Explosionsunion (+168/+170/+172) bleiben
beim Laden erhalten. Der zeitgesteuerte Löschindex (+166)
ist davon wiederum unabhängig.

![Rekonstruierte Segmentlisten, unveränderte Attachment-Kette und Trümmerzähler mit der bleibenden Differenz zwischen Bestand und Zähler.](figures/d1-restored-attachments-and-debris.svg)

**Attachment bedeutet hier keine räumliche Parent-Transformation.**
Die kleinen Treffer-/Explosionsfeuerbälle werden mit einer
eigenen Weltposition und eigenem Segment erzeugt, normalerweise
als MT_NONE. Ihr ursprünglicher Einschlagsort bzw. die berechnete
Position am Objekt bleibt ihnen erhalten, auch wenn der Parent
sich danach bewegt. Beim Sammeln der unabhängig zu rendernden
Objekte überspringt der Renderer die angehängten Feuerbälle.
Erreicht der Parent do_render_object, ruft die Engine zuerst
render_object für den Parent und danach direkt für jedes
angehängte Objekt in der erhaltenen Kettenreihenfolge auf.
Es handelt sich um eine Render-Zuordnung, nicht um eine
moderne Szenengraph-Hierarchie. Die eigentliche Bitmap-/Rod-
Geometrie beruht auf der Weltposition des jeweils gezeichneten
Objekts. Die Feuerbälle haben auch eigene Restlebenszeiten;
eine Markierung zur Löschung löst die Kette noch nicht,
und ein abgelaufener Feuerball kann beim Draw-Aufruf
bereits nichts mehr zeichnen. Es ist keine Aussage über
tatsächlich sichtbare Pixel oder eine vollständige Renderliste.

Im synthetischen Beispiel ist der Roboter in Slot 2,
die Attachment-Liste lautet 5→3→7, Slot 5 befindet sich in
einem anderen Segment und Slot 7 ist zur Löschung markiert.
Die Segmentverkettung kann durch das Laden umgeordnet werden,
die Attachment-Reihenfolge bleibt 5→3→7. Beim normalen
Entfernen eines Kindes wird diese Kette repariert, seine
prev/next-Indizes werden auf -1 gesetzt und OF_ATTACHED wird
gelöscht. Der alte attach_parent bleibt dagegen stehen:
Ein gutes Beispiel für eine inaktive, nicht mehr interpretierte
Union-Referenz. Wird der Parent regulär gelöscht, werden seine
Kinder abgehängt, nicht pauschal mitgelöscht; ihre jeweils eigene
Lebenszeit/Pending-Markierung entscheidet weiter. Die bestehende
C89-Arbeitsweise für aktive und inaktive Referenzen bleibt
richtig; eine künstliche Gleichheit der Segmentnummern ist
hier nicht gerechtfertigt.

Quellen:
[STATE.C 926–970](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L926-L970),
[OBJECT.C 2247–2307](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2247-L2307),
[RENDER.C 864–873](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L864-L873),
[RENDER.C 1563–1571](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L1563-L1571),
[FIREBALL.C 147–169](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L147-L169).

**Ein Zähler, den die Engine beim Laden vergisst.**
Bei Trümmern (OBJ_DEBRIS, Typ 8) ist die Detail-Einstellung
nicht nur grafisch. Sie bestimmt, ob weitere Trümmerobjekte
überhaupt erzeugt werden dürfen. Die normale Erzeugungsprüfung
verwendet den vorzeichenbehafteten globalen Debris_object_count
(C), die Limits M lauten 2, 4, 7, 10, 15. Nur eine erfolgreiche
Erzeugung erhöht C; die tatsächliche Löschung eines belegten
Trümmer-Slots vermindert C, auch wenn er bereits markiert
oder nicht mehr CT_DEBRIS-gesteuert ist.
Beim Restore ruft die Engine reset_objects(1) auf, welches
C=0 setzt. Danach liest sie aber die vorhandenen Trümmer
aus der Datei zurück, ohne den Zähler zu erhöhen. Auch der
anschließende Neuaufbau der Freiliste zählt die Trümmer nicht nach.

Sei S die Zahl der beim Laden tatsächlich vorhandenen
Trümmer-Slots einschließlich der zur Löschung markierten,
N der gegenwärtige Bestand, a die später erfolgreich
erzeugten und d die tatsächlich entfernten Trümmer.
Bis zu einem weiteren Reset oder anderen Änderungen von
Typ bzw. Zähler gilt:

    N = S + a - d
    C = a - d
    N - C = S

Die nominale Erzeugungsbedingung C < M ist damit äquivalent
zu N < M+S. Bei M=4, S=3 und einem vorgemerkten Löschfall
bleiben nach dessen Löschung zwei Trümmer übrig, aber
C=-1! Fünf weitere sonst erfolgreiche Erzeugungen sind
zulässig, dann gibt es sieben statt vier Trümmer bei C=4.
Selbst nach Entfernung aller Trümmer ist C=-3; die
Differenz bleibt bestehen. Eine spätere Änderung des Detail-
Limits wirkt unabhängig darauf. Die Zahl der verfügbaren
Objektslots und sonstige Erzeugungsvoraussetzungen gelten
natürlich weiterhin. Dies ist ein nach Quelltext abgeleiteter
bedingter Defektzeuge, keine Messung oder zugesicherte
Anzahl von Teilen einer bestimmten Explosion im Spiel.
Auch für den Editor ist wichtig: Der aktuell ausgewählte
Detailgrad ist keine gültige obere Grenze für die Anzahl
gespeicherter Trümmer. Die ursprüngliche Engine kann solche
Bestände selbst hervorrufen. Keine automatische Normalisierung
und keine neue Produktionsprüfung. Eine Rekonstruktion des
Zählers aus sämtlichen belegten Typ-8-Slots wäre als
bewusste Korrektur im Port denkbar, hier wurde der Port weder
geändert noch getestet.

Quellen:
[OBJECT.C 1394–1409](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1394-L1409),
[OBJECT.C 1485–1488](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1485-L1488),
[OBJECT.C 1533–1556](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1533-L1556),
[OBJECT.C 2126–2143](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2126-L2143),
[OBJECT.C 1052–1067](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1052-L1067),
[MENU.C 417–445](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L417-L445).

[Technische Details und Reproduktion](../file-formats/D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md),
[synthetischer Zeuge](../../modern/tools/verify_d1_restored_attachments.py),
[PR #262](https://github.com/ixylon88/DescentMaster-Revival/pull/262).
Lokal: zehn gepinnte Quellblobs samt Arbeitsdateien abgeglichen,
zehn synthetische Objektrecords und Anzahl (2644 Byte, kein
vollständiges DGSS), 48 Restore-Fälle, 384 Abhängungs-
Teilmengen und 48 Parent-Löschungen, sechs absichtlich
fehlerhafte aktive Ketten; insgesamt 534 Prüfungen mit dem
bereits vorhandenen C89-Referenzprüfer. Quotenmodell:
325.101 begrenzte Zustände und 646.112 erfolgreiche
elementare Übergänge; keine empirische Spielhäufigkeit.
Bestehender C89-Objekttest: 12.883 Prüfungen, null Fehler.
Striktes C89, GCC 14.2.0 mit UBSan, Python 3.12.16;
Python-only-Zeuge ebenfalls bestanden (Negativfälle im
Bibliothekslauf geprüft). Kein echter Spielstand, kein
Originalspiel-/Port-Lauf; keine Produktionsänderung.
Nächster Schritt: renderabgeleitete Ziel-/Gefahrencaches
und ihre Gültigkeit an der Save/Restore-Grenze.

### PR #263 – Wenn das Rendering die Zielsuche und Roboterwarnung beeinflusst

Zwei verschiedene Informationen entstehen im Renderer:
eine flüchtige Liste der Zielkandidaten und ein dauerhaft
im Roboterrecord gespeicherter Hinweis auf das letzte
potenziell gefährliche Geschoss. Es sind weder dieselben
Daten noch dieselben Identitätsprüfungen.

**Die Homing-Liste ist kein Ringpuffer.** Bei jedem regulären
render_mine beginnt der Zähler bei null. Bei einem erreichten
do_render_object-Aufruf für einen Roboter oder Spieler wird
dessen Slot in eine Tabelle von 50 Shorts eingetragen – noch
vor dem eigentlichen Render-Aufruf und seinen weiteren
Abbrüchen. Die Liste beweist also nicht, dass die Pixel des
Objekts tatsächlich sichtbar waren. Bei vollem Puffer wird
der Zähler halbiert, aber kein Eintrag verschoben. Unter
der Voraussetzung, dass der dortige Int3-Diagnosepunkt
die weitere Ausführung zulässt, bleiben demnach die ersten
25 qualifizierten Aufrufe des Renderdurchlaufs erhalten.
Der 51. Aufruf überschreibt den 26., die Aufrufe 26 bis 50
sind nicht länger Teil der aktiven Liste. Beim 76. Aufruf
verfallen die Aufrufe 51 bis 75 entsprechend. Das passt nicht
zur Idee der jüngsten 50 (auch nicht zur Bemerkung im
ursprünglichen Quelltext). Für n>50 qualifizierte Aufrufe
bleibt der erste Block von 25 plus die letzten

    r = 1 + ((n - 51) mod 25)

Aufrufe aktiv. Ein neuer normaler Mine-Render beginnt von vorn.

![Schematische Homing-Kandidatenliste vor und nach Halbierung sowie dieselbe relative Roboterposition in zwei skalierten Kamerakoordinatensystemen.](figures/d1-render-caches.svg)

Bei einer initialen Homing-Zielsuche des lokalen Spielers
im Einzelspielermodus wird diese Liste rückwärts besucht.
Der Roh-Dot muss strikt über 3Q/4 und über dem bisherigen
Maximum liegen, und die erforderliche Sichtprüfung muss
positiv sein. Bei gleichem Maximum gewinnt daher der zuletzt
in der verbliebenen Liste eingetragene Kandidat. Im Beispiel
ist der beste Dot beim 26. Aufruf gespeichert, beim 51.
Aufruf fällt genau dieser Eintrag heraus: Ein schlechterer
Dot kann nun gewinnen, obwohl kein geometrisches Ziel verändert
wurde. Die Liste kennt keine Signaturen; der Verbraucher
überspringt den lokalen Spieler und derzeit getarnte Roboter,
prüft aber nicht explizit, ob ein ehemals gerenderter Slot
immer noch ein Roboter oder Spieler ist oder zur Löschung
markiert wurde. Keine Aussage über die erfolgreiche konkrete
Sichtprüfung eines veralteten Slots.

Die spätere vollständige Suche bei verlorenem Ziel (#254
bis #258) hat eine andere Ordnung: Sie besucht die tatsächliche
Objekttabelle aufsteigend, filtert Typen und hat eine strikte
250Q-Distanzgrenze, welche die beschriebene initiale Suche
nicht hat. Bei gleichem zulässigem Dot gewinnt bei dieser
vollständigen Suche der kleinere Slot. Zwei axiale Kandidaten
bei 100Q und 300Q haben rechnerisch denselben Dot Q. Bei
passender Listenreihenfolge und Sichtprüfung kann zunächst
der fernere gewinnen, während er in der vollständigen Suche
an der Distanzgrenze scheitert. Beides sind bedingte Zeugen,
keine Behauptung über konkrete Levelgeometrie.
Quellen: [RENDER.C 828–839](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L828-L839),
[RENDER.C 2010–2016](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L2010-L2016),
[LASER.C 534–605](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L534-L605),
[LASER.C 611–715](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L611-L715).

**Der Renderer warnt Roboter.** Der erfolgreiche lokale
Laser_player_fire_spread_delay-Pfad setzt einen globalen
Schussindex (weitere erfolgreiche Aufrufe überschreiben ihn).
ReadControls setzt ihn auf -1. Der erreichte Renderpfad
eines Polygon-Roboters prüft bei vorhandenem Schussindex
den rotierten Mittelpunkt in skalierten Kamerakoordinaten
vor der perspektivischen Projektion. Für Q=65536 gilt im
begrenzten arithmetischen Bereich:

    z > 0 und |x| < 4Q und |y| < 4Q

Das ist keine feste Pixelzone und kein konstanter Winkel:
Es findet keine Division durch z statt. Bei Erfolg schreibt
der Renderer Slot und aktuelle Signatur des bezeichneten
Geschosses in den Roboterrecord. Bei Fehlschlag bleibt die
alte Referenz stehen. Im aktiven AI-Union liegen die
Signatur bei +182 und der signed short Index bei +186.
Die flüchtige Renderliste und der globale Schussindex selbst
werden nicht aus der DGSS-Datei wiederhergestellt.
Quellen: [OBJECT.C 737–762](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L737-L762),
[OBJECT.C 839–875](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L839-L875),
[LASER.C 808–831](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L808-L831),
[AISTRUCT.H 207–223](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L207-L223).

**Ein Screenshot könnte tatsächlich die spätere KI beeinflussen.**
Der bei #259 bereits belegte zusätzliche Thumbnail-Render
erfolgt vor dem Schreiben des Objektdumps. Die View-Matrix
berücksichtigt die Größe des aktuellen Canvas und den
Bildschirm-Aspekt. Beispiel: 320×200 Screen mit Aspekt
78643 (roh 16.16), Identitätsorientierung und Standardzoom
0x9000=9/16. Für einen gewählten 320×200 Canvas erhalten
wir x-Skala 49151, im 100×50 Thumbnail dagegen 39321.
Die y-Skala bleibt Q, z-Skala 36864. Der gewählte relative
Mittelpunkt (6Q,0,20Q) wird wie folgt abgebildet:

| Canvas | Roh-x | Roh-z | Warnzone bei y=0 |
|---|---:|---:|---|
| 320×200 | 294906 | 737280 | außerhalb |
| 100×50 | 235926 | 737280 | innerhalb |

Die Warngrenze liegt unverändert bei 262144. Beide Punkte
liegen innerhalb der seitlichen Clip-Grenzen, aber ein
tatsächlich erreichter Roboterrender bleibt Voraussetzung.
Dies ist ein exakt berechneter Fall mit ausdrücklich
gewählten Canvas-Größen, keine allgemeine Aussage über die
Original-Viewportgröße in jedem Cockpitmodus.
Da der Sekundärschuss im normalen ReadControls-Ablauf
vor der Save-Taste möglich ist, kann bei vorhandenem
Schussindex der Thumbnail-Render unter den genannten
Voraussetzungen die gespeicherte Danger-Referenz selbst
beeinflussen. Ohne Canvas (fehlgeschlagene Zuweisung), ohne
Schussindex oder ohne erreichten Roboterrender passiert
diese Aktualisierung nicht. Die gespeicherten Bildpixel
sind nicht die Quelle der Warnreferenz beim Laden!
Quellen: [3D/SETUP.ASM 139–175](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/SETUP.ASM#L139-L175),
[3D/MATRIX.ASM 77–147](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/MATRIX.ASM#L77-L147),
[3D/POINTS.ASM 91–142](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/3D/POINTS.ASM#L91-L142),
[STATE.C 622–655](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L622-L655),
[STATE.C 688–710](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L688-L710),
[GAME.C 2901–2957](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2901-L2957).

**Der spätere AI-Verbraucher.** Beim erreichten
ai_move_relative_to_player genügt die alte Slotnummer nicht:
Der gegenwärtige Typ muss OBJ_WEAPON und die Signatur
identisch sein. Danach gibt es drei strikte Kriterien:
Dot zur Waffe größer als der FOV-Wert des Roboters,
Dot der Waffenrichtung zum Roboter größer als 7Q/8,
Quick-Distanz kleiner als 80Q. Beim Polygon-Geschoss
ist die Orientierung die Waffenrichtung, sonst die
quick-normalisierte Geschwindigkeit. Ein axiales Beispiel
mit entgegengesetzter Orientierung und Geschwindigkeit
ergibt Q bzw. -Q und somit unterschiedliche Entscheidungen
bei ansonsten erfüllten Voraussetzungen.

Interessant ist hier auch die Rückkehr aus dem Unterprogramm:
Selbst wenn bei passender Identität die drei Prüfungen
fehlschlagen, kehrt die Funktion zurück und behält die
Referenz. Der gewöhnliche Bewegungsblock *dieser Funktion*
wird nicht erreicht (keine Aussage, dass ein Roboter
überhaupt stillsteht). Bei fehlender/nicht passender
Identität kann der Nicht-Nahkampf-evade-only-Zweig ebenfalls
vor dem Löschen zurückkehren; ansonsten wird der Index
auf -1 gesetzt, nicht die Signatur. Keine neue Grenze am
gespeicherten Objektpräfix; auch nach dem Laden sind
veraltete Indizes im Rahmen der Array-Kapazität zulässig.
[AI.C 1610–1689](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1610-L1689).

[Technische Details und Reproduktion](../file-formats/D1_RENDERED_TARGET_AND_DANGER_CACHES.md),
[synthetischer Zeuge](../../modern/tools/verify_d1_render_caches.py),
[PR #263](https://github.com/ixylon88/DescentMaster-Revival/pull/263).
Lokal: 16 gepinnte Quellblobs samt Arbeitsdateien abgeglichen,
351 Cache-Präfixe, 24.576 geordnete Kandidatenreduktionen,
3.855 gepaarte Canvas-Punkte (126 unterschiedliche
Warnprädikate, keine empirische Spielhäufigkeit), acht
exakte Rohgrenzen, 144 lokale Danger-Entscheidungen und
vier gespeicherte Referenz-/Typ-/Signaturfälle. 23.188
Rechenoperationen mit bestehenden C89-Arithmetikprimitiven
verglichen; 28 C89-Record-Prüfungen und 12.883 bestehende
Objekttests ohne Fehler. Striktes C89, GCC 14.2.0 mit UBSan,
Python 3.12.16; Python-only-Zeuge ebenfalls bestanden.
Keine Originalspiel-/Port-Laufzeit, keine echte DGSS-Datei
oder Installationsdaten; keine Produktionsänderung.
Nächster Schritt: AI-lokale Awareness-Ereignisse und
verlorengehende Ereignishistorie am Restore-Übergang.

## Awareness: Wie Roboter Ereignisse bemerken (PR #264)

Die hörbaren Geräusche und die interne Aufmerksamkeitsverteilung
sind zwei unterschiedliche Systeme. Descent führt eine bis zu
64 Einträge umfassende symbolische Ereignistabelle. Ein Ereignis
enthält Segment, Kategorie und dreidimensionale Position. Für die
Verteilung verwendet die Engine aber nur Segment und Kategorie,
nicht die Position, Lautstärke oder Entfernung in Welteinheiten.

| Stufe | Beispiel |
|---:|---|
| 1 | Ein Roboter feuert |
| 2 | Eine nicht stumm markierte Spielerwaffe schlägt an einer Wand ein; auch heftiger Spielerschiff-Wandstoß |
| 3 | Spieler kollidiert mit Roboter |
| 4 | Spielerwaffe trifft Roboter; auch Aufladeton der Fusion |

Die letzte Zeile ist besonders interessant: Ein Fusion-Aufladeton
erzeugt unter den entsprechenden Bedingungen das gleiche
symbolische Ereignis wie eine Kollision mit einem Roboter.
Stufe 4 ist folglich kein Nachweis eines erlittenen Treffers.

![Vier Segmentübergänge mit einmaliger Abschwächung und zwei möglichen Fortschreibungen desselben gespeicherten Zustands.](figures/d1-awareness-history.svg)

Wir können das Verfahren als Rechnung im Segmentgraphen
ausdrücken. Sei d(s,v) die kürzeste gerichtete Weglänge entlang
nichtnegativer Child-Kanten, gemessen in Übergängen. Das einzelne
Ereignis (s,t) erzeugt folgende Funktion:

    F(s,t,v) = t         für d = 0
               min(t,3)  für 1 <= d <= 4
               0         sonst

Der Quelltext arbeitet rekursiv ab Ebene 1. Ebene 5 wird noch
beschrieben, verzweigt aber nicht mehr. Nur Stufe 4 wird beim
ersten Schritt um eins reduziert. Es handelt sich nicht um
eine Abnahme mit jeder weiteren Entfernung. Die Funktion fragt
keine Tür-/Wandflags ab; auch eine geschlossene Tür mit gültiger
Child-Kante unterbricht diese Verteilung nicht. Sichtprüfung,
Wegsuche und Audio sind davon getrennt. Bei mehreren bereits
zugelassenen Ereignissen erhält jedes Segment das Maximum aller
Einzelwerte. Es gibt keinen additiven Lautstärkeeffekt.
Da die Rekursion keine besuchten Segmente markiert, besucht sie
auf Zyklen Knoten wiederholt; bei bis zu sechs Nachbarn sind
höchstens 1+6+36+216+1296=1555 Aufrufe je Ereignis möglich,
also 99.520 bei 64 Ereignissen (abstrakte obere Schranke, kein
gemessener Level).

Neben der lokalen Awareness existiert die globale Unruhe
(Overall_agitation, A), im regulären Wertebereich 0 bis 100.
Ein 15-Bit-Zufallswert u erhöht sie, wenn
floor(u*(t+4)/32768)>4. Für t=1,2,3,4 ergeben sich exakt
0, 5461, 9362, 12288 erfolgreiche Werte von 32768 möglichen
Werten. Bei gleichverteilten Einzelziehungen wären das etwa
0, 16,67, 28,57 und 37,5 Prozent. Die Unruhe beeinflusst
unter anderem die Sichtkegelschwelle (Abzug A/128 vom Dot)
und die Wegsuche. Bei Vulcan-ID 11 können Stufen 2 und 4
bei freier Queue nur für r<=3276 (3277 von 32768 Werten)
aufgenommen werden. Die Aktualisierung aller acht Cloak-
Positions-/Zeit-Einträge erfolgt für Typen 2,3,4 aber schon
vor Kapazitäts- und Zufallsprüfung, unabhängig vom Cloak-Flag.
Bei voller Queue wird nichts mehr eingetragen; falls die
Ausführung den Assert übersteht, kann trotzdem auch die
globale Unruhe zunehmen. Eine aufgenommene Meldung, die lokale
Awareness und die Unruhe sind also drei verschiedene Dinge.

Jeder erreichte globale Verteilungsschritt übernimmt eine
Stufe nur bei strikter Erhöhung und setzt den lokalen Timer
auf drei Sekunden (3Q). Eine gleich starke Meldung verlängert
ihn nicht. Beim erreichten Abklingblock: Bei positivem FrameTime-Schritt
und Ablauf des Timers fällt die Stufe um eins, der Timer wird
auf 2Q gesetzt und der zeitliche Überhang verworfen. Auch
ein großer Schritt reduziert nur um eine Stufe. FrameTime
wird nur an erreichten Stellen verrechnet; übersprungene KI-
Schritte und weitere lokale Entscheidungen sind separat zu
betrachten. Erreicht Stufe 4 die Zustandsübergangstabelle,
wird sie nach der Auswahl sofort auf 3 mit Timer 3Q reduziert.

**Die nicht gespeicherte Vorgeschichte:** Overall_agitation
und die 350 lokalen AI-Records (Awareness +0, Timer +24)
sowie die Cloak-Records werden gespeichert. Die Ereignisqueue
und ihr Zähler, das neu berechnete Segmentfeld und die abgeleitete
Believed_player_pos dagegen nicht. Der Zähler ist beim Prozessstart
null und wird bei der globalen Verteilung geleert, jedoch weder
von der untersuchten Level-/AI-Initialisierung noch von
ai_restore_state zurückgesetzt. Es gibt sogar einen konkreten
Produzenten *nach* der globalen Verteilung: den Fusion-Aufladeton
im normalen GameLoop. Dann kann eine Meldung zu Beginn des nächsten
Frames noch ausstehen.

Bei einem frischen Prozess ohne neue Produzenten geht eine beim
Save noch ausstehende Meldung verloren. Wird dagegen im laufenden
Prozess mit noch gefüllter Queue geladen und bis zur nächsten
Verteilung keine Queue-Verarbeitung erreicht, kann ein altes
Prozessereignis mit seinem numerischen Segmentindex auf den
neu geladenen Level wirken. Ein Segmentindex ist keine
levelübergreifende Identität. Figürlich: derselbe geladene
lokale Zustand (1,1 s) wird im isolierten nächsten globalen
Verteilungsschritt ohne Queue zu (1,1 s), mit Typ 4 im selben
Segment zu (4,3 s). Kein realer Ladefehler wurde damit
nachgewiesen; erst ein gezielter Spieltest könnte die Bedingungen
und Wirkung im tatsächlichen Spiel bestätigen.

Der vorhandene C89-Prüfer validiert die aktive Awareness-Stufe
0..4, rekonstruiert aber zu Recht keine fehlende Ereignishistorie.
Keine zusätzliche Schreibfreigabe, Veränderung am Port oder neue
Timer-Grenze. [Technische Detailreferenz](../file-formats/D1_AWARENESS_EVENT_HISTORY.md),
[synthetische Zeugen](../../modern/tools/verify_d1_awareness_history.py),
[PR #264](https://github.com/ixylon88/DescentMaster-Revival/pull/264).
Lokal: 11 gepinnte Quellblobs samt Arbeitsdateien abgeglichen,
20.480 Einzelereignisfälle und 409.600 geordnete Ereignispaare
(beide Reihenfolgen) gegen unabhängige kürzeste Graphdistanzen;
exakte Zufallswerteverteilungen, 1.152 Gate-/Queue-/Unruhefälle,
800 lokale Zeit-/Erhöhungsfälle, 98 C89-Record-Prüfungen und
66 bestehende C89-KI-Unitchecks bestanden. Python 3.12.16,
striktes C89, GCC 14.2.0 mit UBSan. Keine Originalspiel- oder
Port-Laufzeit und keine privaten Spielstände getestet.
Als Nächstes: Cloak-Positionsspeicher, zeitliche Drift der
vermuteten Spielerposition und die daraus abgeleitete globale
Position für den Reaktor.

## Tarnung: Acht gemeinsame Gedächtnisse und zwei Zielpositionen (PR #265)

Die Engine führt zwei deutlich verschiedene Arten von Uhren:
die eigentliche Spieler-Tarnzeit (Ablauf strikt nach 30Q)
und acht KI-Schätzungszeitstempel. Beim normalen Aufnehmen
eines Tarn-Powerups wird die Spielerzeit gesetzt und
jede der acht KI-Schätzungen auf die aktuelle Position
und GameTime zurückgeführt. Die Awareness-Ereignisse der
Stufen 2,3,4 (PR #264), getroffene Reaktoren und weitere
erreichte Kollisionen aktualisieren die Schätzungen ebenfalls,
ohne den Beginn der Spieler-Tarnzeit zu ändern.

Die Daten sind nicht pro Roboter vorhanden. Für Objektindex i
gilt im erreichbaren Indexbereich

    k = i & 7 = i mod 8.

Objekt 5, 13 und 21 teilen sich also Speicher 5, auch wenn
sie weit voneinander entfernt sind. Von 350 möglichen Slots
ordnen sich je 44 den ersten sechs Speicherplätzen und je 43
den letzten zwei zu. Das ist eine Kapazitätsrechnung, keine
Anzahl gleichzeitig existierender Roboter.

![Objekte 5, 13 und 21 teilen denselben Slot; FVI-Strahlziel und Dot-Richtung schauen nach einer isolierten Drift in entgegengesetzte Richtungen.](figures/d1-cloak-belief.svg)

Bei einem erreichten Cloak-Sichtaufruf nach einer Zeitdifferenz
delta = GameTime - last_time > 2Q (strikt) wird der Zeitstempel
auf GameTime gesetzt und die Schätzungsposition fortgeschrieben.
Die Engine generiert drei 15-Bit-Zufallswerte, zieht jeweils
16384 ab und setzt das niederwertigste Bit der x-Komponente,
um den Nullvektor auszuschließen. Die Quick-Normalisierung
verwendet wieder die Approximation aus der Vektorarithmetik:

    h = floor(b/4) + floor(c/8)
    M = a + h + floor(h/2)       (a>=b>=c: sortierte Beträge)
    u_j = trunc(Q * v_j / M)
    P'_j = P_j + floor(u_j * 8*delta/Q).

Die Schrittweite ist nominell acht Welteinheiten pro
verstrichener Sekunde, in einzelnen Sprüngen – nicht eine
kontinuierliche Bewegung der Schätzung. Der erste Sprung
bei 2Q+1 beträgt auf der x-Achse 1048584 Roh-Einheiten,
also 16,000122 Welteinheiten. Weil die Norm schnell
approximiert und ganzzahlig gerundet wird, ist die
euklidische Schrittweite richtungs-/eingangsabhängig:
bei drei gleich großen positiven Zufallsrohkomponenten
(16383,16383,16383) beträgt sie 17,738007 Einheiten.
Der mathematisch mögliche kleine Rohvektor (1,1,1)
hat sogar Quick-Norm 1 und liefert den Schritt
(1048584,1048584,1048584), euklidisch 27,713024
Einheiten. Keine Aussage über Häufigkeit solcher
Zufallstripel. Die Schätzung wird auch nicht auf
gültige Positionen in der Mine begrenzt.

Besonders bemerkenswert ist die Reihenfolge: Am Anfang
eines erreichten do_ai_frame wird die alte Schätzung P
in die globale Believed_player_pos (B) kopiert. Die
erste Sichtberechnung eines getarnten Spielers kann
danach die gespeicherte Schätzung zu P' aktualisieren.
Für den Richtungsvektor vec_to_player wird nun P'
verwendet. Der Sichtstrahl der aufgerufenen FVI-Funktion
endet aber bei B, also bei der alten Position. Auch
das Basisziel beim Feueraufruf stammt aus B. Beispiel:
P=+16 auf der x-Achse, Alter 4 s und Zufallsrichtung -x
ergeben P'=-16. Bei Roboterursprung 0 und Vorwärtsachse
+x zeigt die Prüfung der Orientierung nach -x (Dot=-1),
der Strahl nach +x. Der Aufruf eines zweiten Roboters
mit demselben Speicherindex kann dann B bereits aus P'
kopieren. Die Reihenfolge und der Zeitpunkt erreichter
KI-Aufrufe sind relevant. Sichtberechnung wird innerhalb
des Aufrufs zwischengespeichert, und weitere Produzenten
von B bzw. die FVI-Geometrie bleiben separat zu beachten.
Im Cloak-Zweig wird previous_visibility nicht geschrieben,
time_player_seen bei nichtnull Sichtklasse jedoch schon:
dieser Zeitpunkt beweist keine tatsächliche visuelle
Beobachtung des Spielers.

![Altersprüfung mit Sprung bei 7,5 Sekunden und bedingt unterschiedliche Reaktorzielwahl bei gleichen Speicherbytes.](figures/d1-cloak-gate-restore.svg)

Die Feuerprüfung für einen getarnten Spieler verwendet
das Alter d des gemeinsamen Speicherplatzes, nicht die
Spieler-Tarnzeit. Bis einschließlich 7,5 Sekunden wird
dieses Gate ohne Zufallsziehung passiert. Danach bleibt
nur r <= floor(d/60) zulässig (d in Roh-Einheiten,
r ein 15-Bit-Wert). Direkt nach der Grenze passieren
8193 von 32768 Werten; bei 15 Sekunden 16385, bei
20 Sekunden 21846, bei 30 Sekunden alle. Bei gleichverteilten
Einzelwerten fallen die Anteile folglich sprunghaft von
100 auf etwa 25 Prozent, steigen dann wieder auf 100.
Ein unmittelbar vorher erreichter Drift kann die Altersuhr
auf null setzen und die Prüfung dadurch ganz umgehen.
Das ist lediglich der Anteil der dieses Gate passierenden
Werte; es ist keine Wahrscheinlichkeit, dass ein Roboter
tatsächlich schießt.

Auch der Reaktor verwendet im erreichten getarnten
Feuerzweig B, das vom zuletzt erreichten Schreiber stammt.
Roboter- und Reaktorsteuerung liegen im aufsteigenden
Objektslot-Durchlauf. Beim inaktiven Reaktor wird für
die Sichtprüfung sogar die tatsächliche Spielerposition
zur Distanz-/Richtungsberechnung genutzt, der FVI-Strahl
endet aber bei B (Einzelspielerpfad). B gehört weder
zur gespeicherten AI-Tabelle noch wird es beim untersuchten
Restore aus dieser rekonstruiert. Die 128 Tabellenbytes
mit acht Schätzungen beginnen relativ zum AI-Block bei
+104408. Der Spieler und die acht lokalen Schätzungen
haben gespeicherte Zeitstempel, B ist nicht gespeichert.
Unter der Bedingung, dass ein getarnter Reaktor vor einem
neuen B-Schreiber zur Zielwahl gelangt, kann ein frischer
Prozess mit B=0 anders reagieren als ein laufender
mit altem B. Im abstrakten Zwei-Kanonen-Modell mit
nach außen zeigenden Kanonen bei +1 und -1 wählen
B=0,+100,-100 entsprechend keine Kanone, Kanone 0,
Kanone 1. Keine Original-Reaktorgeometrie und kein
beobachteter Ladefehler.

**Konsequenz für unseren Editor:** Die bestehende
Tarnzeit-Verlängerung ist absichtlich eine Änderung
am Spielerbit und am Spielerzeitstempel, keine Simulation
eines Powerup-Pickups. Selbst wenn beide den Spielerbeginn
auf t=20 s setzen, unterscheiden sich die KI-Daten:
bei T=8 s und P=16 driftet die alte Schätzung im
nächsten erreichten Slot-Aufruf mit positiver axialer
Richtung um 96 auf 112, während ein echter Pickup
bei tatsächlicher Position 100 die Schätzung auf 100
gesetzt hätte. Das ist eine bewusst beibehaltene
semantische Grenze, keine neue Fehlermeldung. Der
erweiterte C89-Regressionstest prüft am synthetischen
128-Byte-Tail, dass die unabhängige Edit-Integritätskontrolle
eine Spieler-Verlängerung mit unveränderter KI-Historie
akzeptiert und eine zusätzliche pickupartige Änderung
als außerhalb des Intents ablehnt.

[Technische Details und Aufrufanleitung](../file-formats/D1_CLOAK_BELIEF_HISTORY.md),
[synthetische Zeugen](../../modern/tools/verify_d1_cloak_belief.py),
[PR #265](https://github.com/ixylon88/DescentMaster-Revival/pull/265).
Lokal: 14 gepinnte Quellblobs samt Arbeitsdateien abgeglichen,
350 Slots, 122.500 Alias-Paare, 7.401 begrenzte Drift-Vergleiche,
240 geordnete Besuchspaare, 393.216 mögliche Gate-Zufallswerte
für zwölf Alterswerte, exakte Vektor-/Sicht-/Reaktor- und
Renewal-Zeugen; 62.342 Rechenoperationen mit bestehenden
C89-Arithmetikprimitiven verglichen. 56 Edit-Integritätschecks
(einschließlich drei neuer) und 25 Timingchecks bestanden,
Python-only-Zeuge ebenfalls. Python 3.12.16, GCC 14.2.0 mit
UBSan, striktes C89. Keine Originalspiel-/Port-Laufzeit,
echten Spielstände oder Produktionsänderung.
Nächster Schritt: Waffen-Zielberechnung der Roboter,
Schwierigkeitsstreuung und beabsichtigtes versus tatsächlich
erreichtes Vorhalten bei Spielerbewegung.

## Roboterschüsse: Streuung, Geschützposition und unerreichbares Vorhalten (PR #266)

Nach der Untersuchung des gemeinsamen Robotergedächtnisses betrachten
wir den Moment, in dem ein Roboter eine Schussrichtung berechnet.
Eine wichtige Unterscheidung: Nicht unbedingt die tatsächliche
Spielerposition, sondern `Believed_player_pos` ist der Ausgangspunkt.
Und auch diese Zielberechnung allein garantiert noch keinen Schuss.

### Geschützposition und räumliche Streuung

Das Geschütz sitzt in der Regel nicht im Objektzentrum; es kann zu
einem animierten Submodell gehören. `calc_gun_point` beginnt beim
lokalen Geschützpunkt, durchläuft die Elternkette mit transponierten
Animationsmatrizen und addiert die jeweiligen Submodell-Offsets.
Am Ende kommen die Objektorientierung (transponiert) und die
Weltposition des Roboters hinzu. Der resultierende Punkt G ist
der Ausgangspunkt der eigentlichen Zielrichtung.

![Seitliches Geschütz und abstandsabhängige Winkelstreuung](figures/d1-robot-aim-geometry.svg)

Sei Q=65536, B die geschätzte Position, D=0…4 die Schwierigkeit
und k=4−D. Je Raumachse verwendet der Code einen Zufallswert
r_i aus 0…32767. Im 16.16-Rohwert ist der gestreute Zielpunkt

    T_i = B_i + 4 k (r_i − 16384)

Die Streuung liegt also in einem achsenparallelen Quader
und nicht in einem Winkelkegel. Dabei besteht eine kleine echte
Asymmetrie der diskreten Zahlenwerte: Die negative Grenze beträgt
−kQ, die positive k(Q−4). Für gleichverteilte Einzelwerte
wäre der Mittelwert −2k Rohwerteinheiten; eine tatsächliche
Gleichverteilung oder Unabhängigkeit des DOS-Zufallsgenerators
wird hier nicht behauptet.

| Schwierigkeit D | kleinster Offset (raw) | größter Offset (raw) | nominale räumliche Halbbreite |
|---:|---:|---:|---:|
| 0 | −262144 | 262128 | 4 |
| 1 | −196608 | 196596 | 3 |
| 2 | −131072 | 131064 | 2 |
| 3 | −65536 | 65532 | 1 |
| 4 | 0 | 0 | 0 |

Beispiel: B=(L,0,0), G=(0,0,0), ein seitlicher Offset −4.
Der ideale Winkel atan2(−4,L) beträgt bei L=10 rund −21,80°,
bei L=40 nur −5,71°, bei L=100 −2,29°. Es sind mathematische
Beispiele, keine gemessenen Trefferquoten. Bei G=(0,2,0),
B=(10,0,0) und ohne Streuung liefert der verwendete
Quick-Normalisierer die Richtung (60963,−12192,0) roh;
vom Zentrum aus wäre sie (65536,0,0). Der seitliche Strahl
parallel zur Blickrichtung würde dagegen am Ziel vorbeigehen.

### Was aus dem geplanten Vorhalten wurde

Der Kommentar in AI.C beschreibt zwei etwa gleich häufige
Zweige: direkt auf den Spieler schießen oder seine Bewegung
vorhersagen. Die vierte Zufallsziehung wählt tatsächlich
zwischen zwei Codepfaden. Aber im zweiten wird der gestreute
Zielpunkt **von sich selbst abgezogen**:

    delta = T − T = (0,0,0)

Zusätzlich steht das `abs` in den drei nachfolgenden
Bedingungen um einen booleschen Vergleich statt um die
Vektorkomponente. Weil alle drei Komponenten null sind,
ist jede Bedingung wahr (abs(0 < Q)=1). Daher wird auch auf
diesem Pfad die direkte Zielrichtung berechnet. Der Zweig
mit Waffengeschwindigkeit und FrameTime ist unerreichbar.

![Zwei Zufallspfade, dieselbe Zielrichtung und unerreichbare Vorhalteformel](figures/d1-robot-aim-branches.svg)

Alle 32.768 möglichen vierten Zufallswerte geprüft:
16.383 ergeben den direkten Zweig, 16.385 den Rückfallzweig,
kein einziger erreicht die Vorhalteformel. Beide geben
für dieselben ersten drei Zufallswerte exakt denselben
Quick-normalisierten Vektor T−G aus. Auch auf der höchsten
Schwierigkeit werden die vier Werte gezogen, obwohl
die Zielstreuung null ist. Ein Wegoptimieren der vierten
Ziehung würde den späteren Zufallsablauf verändern.

Das ist ein Befund über die veröffentlichte D1-Quelle,
kein Beweis für identisches Verhalten aller DOS-Binaries,
D2 oder Ports. Der Spieler kann sich natürlich zwischen
Aufrufen bewegen; zielsuchende Projektile können ihre
Richtung später ändern. Das gesamte Kampfverhalten ist
dadurch nicht als framerateunabhängig nachgewiesen.

### Berechnete Richtung ≠ erzeugtes Projektil

Beim gewöhnlichen Waffenpfad wird der ausgewählte Geschützpunkt
u. a. bei abgelaufenem Waffentimer und Abstand unter 200Q
berechnet. Die eigentliche Feuerentscheidung enthält weitere
Voraussetzungen. Danach untersucht `Laser_create_new_easy`
den Weg vom Objektzentrum zur eigenen Geschützposition mit
FVI (Radius null, Transparenz-/Objektprüfung).
Liegt ein anderes Hindernis vor oder fehlt ein gültiges
Ergebnis-Segment, bricht der Starthelfer mit −1 ab.
Andernfalls wird der ermittelte Punkt mit Segment an die
Waffenerzeugung übergeben.

Bemerkenswert: Der aufrufende KI-Code prüft das Ergebnis
der Waffenerzeugung nicht, bevor er ein Awareness-Ereignis
meldet, den nächsten Feuertimer setzt und bei Bossen den
Teleport-Zeitpunkt vorzieht. Ob tatsächlich ein neues
Waffenobjekt entstand, ist somit separat zu betrachten.

Für den Editor bleiben Pose, Ressourcen, ausgewähltes
Geschütz, KI-Schätzung und temporärer Ablauf verschiedene
Evidenzquellen; der Spielstand ist kein Schussprotokoll.
Keine implizite Korrektur des Vorhaltens, der Zufallsfolge
oder des gemeinsamen Robotergedächtnisses. Keine
Änderungen an Descent-Win64.

[Technische Details und gepinnte Quellen](../file-formats/D1_ROBOT_AIM.md),
[synthetische Zeugen](../../modern/tools/verify_d1_robot_aim.py),
[PR #266](https://github.com/ixylon88/DescentMaster-Revival/pull/266).
Lokal: acht Quellblobs samt Arbeitsdateien abgeglichen,
163.840 Komponentenwerte, sämtliche 32.768 vierten
Zufallswerte, 7.160 weitere begrenzte Vergleiche,
geometrische Rohwert-Zeugen; 279.549 Rechenoperationen
mit den bestehenden C89-Hilfsfunktionen verglichen.
Python-only ebenfalls bestanden; Python 3.12.16,
GCC 14.2.0 (striktes C89, UBSan). Beide SVGs als PNG
gerendert und visuell geprüft. Keine Originalspiel-Laufzeit,
keine tatsächlichen Schüsse, keine Produktionsänderung.

Nächster Schritt: Die Feuerentscheidung und der Übergang
von Feuerabsicht zu Schussversuch, Feuertimer/Rapidfire,
Geschützwechsel und möglichen Awareness-/Boss-Effekten
getrennt vom Ergebnis der Waffenerzeugung untersuchen.

## Roboterschüsse: Fehlerklassifikation, Salven und Schussversuche (PR #267)

### Nachtrag zur Zielberechnung aus PR #266

Die dort bereits belegte Unerreichbarkeit des Vorhaltealgorithmus
wird nun ausdrücklich als **Logikfehler im veröffentlichten
D1-Originalquelltext** klassifiziert. Es liegen zwei getrennte Fehler vor:

| Befund | Klassifikation |
|---|---|
| Subtraktion des Zielpunkts von sich selbst | Logikfehler: Der Bewegungsvektor ist zwangsläufig null. |
| Absolutbetrag des booleschen Vergleichs anstelle des Betrags der Komponente | Separater, durch den ersten verdeckter Logikfehler. |
| Unerreichbare Vorhalteformel | Konsequenz des ersten Fehlers. |
| Vierte Zufallsziehung | Kompatibilitätsrelevantes Originalverhalten; nicht entfernen. |

Schon ein hypothetischer negativer Komponentenwert x=−Q zeigt die
zweite Abweichung: abs(x < Q)=1, während abs(x) < Q falsch ist.
Bei x=0 liefern beide Tests wahr. Genau das maskiert den zweiten
Fehler. Sieben Komponenten-Zeugen, darunter −2Q, −Q und deren
positive Gegenstücke, bestätigen die Abweichung. Eine Korrektur
beider Fehler ist noch keine validierte Vorhalteformel. Die
Klassifikation stammt aus der gepinnten Quelle, nicht aus Tests
sämtlicher historischer Spiel-Binaries.

[Descent-Win64 #150](https://github.com/ixylon88/Descent-Win64/issues/150)
hält die Referenzprüfung und eine mögliche optionale Korrektur fest.
Der Originalmodus, die Zufallsfolge und das gemeinsam genutzte
Robotergedächtnis bleiben unverändert.

### Die innere Uhr des Roboters

Ein lokaler Countdown N steuert die Feuergelegenheit. Ein weiterer
gespeicherter Wert C zählt Salvengelegenheiten; im Roboterdatensatz
stehen pro Schwierigkeit das Warteintervall W und das Burstlimit R.
Nach jedem erreichten `set_next_fire_time` gilt zunächst C:=C+1.
Wenn C danach kleiner als R ist, folgt eine kurze Pause
S=min(Q/8, floor(W/2)); andernfalls wird C auf null und die
Wartezeit auf W gesetzt. Für R=0 oder R=1 ergibt die begrenzte
Rekurrenz bei C=0 nur die volle Wartezeit. R=3 bedeutet zwei
kurze Intervalle und eine volle Pause. Lunacy kann die effektiven
Ressourcenzeilen verändern (PR #236); der Spieler-Rapidfire-Cheat
ist ein anderer Mechanismus.

![Salve aus zwei kurzen Intervallen und einer längeren Pause mit quantisierter Besuchsdauer](figures/d1-robot-fire-cadence.svg)

Im aufgerufenen frühen KI-Abschnitt wird bei N>−8Q genau ein
FrameTime F abgezogen. −8Q ist dabei keine harte Begrenzung:
N=−8Q+1 kann bei F=1092 bis −8Q−1091 sinken und danach
bei unverändertem Zustand dort bleiben. Ein früher Skip-AI-
Rücksprung findet **vor** diesem Update statt – die Zeit vergeht
global, aber der betreffende relative Timer wird hier nicht
heruntergezählt. Nicht alle späteren Rücksprünge haben diese
Eigenschaft.

Auch die Schwelle null wird nicht überall gleich behandelt:
Die Prüfung zum Beenden des Zuckens am Anfang verwendet N<0
vor dem Tick und die spätere erzwungene FIRE-Zustandsänderung
ebenfalls N<0. Die übliche Geschützpunktauswahl nutzt dagegen N≤0.

### Warum selbst dieser Countdown eine Taktabhängigkeit hat

Als bewusst idealisiertes Beispiel nehmen wir R=3, W=0,5 s,
also 0,125 + 0,125 + 0,5 = 0,75 s pro Salvenzyklus.
Wenn jeder Besuch nach Ablauf des Countdown sofort eine
Feuergelegenheit erhält, braucht ein Intervall w genau
ceil(w/F) Besuche bei konstantem ganzzahligem F; der
abgelaufene negative Rest wird beim Neustart nicht mitgenommen.

| Nominale Besuchshäufigkeit | Raw-FrameTime | Besuche für die drei Intervalle | Zykluszeit (s) |
|---:|---:|---|---:|
| 30 Hz | 2184 | 4 / 4 / 16 | 0,799805 |
| 60 Hz | 1092 | 8 / 8 / 31 | 0,783142 |
| 120 Hz | 546 | 16 / 16 / 61 | 0,774811 |

Schon 15*2184=32760 liegt acht Rohwerteinheiten unter Q/2.
Damit ist in diesem konstanten 30-Hz-Modell ein weiterer
Besuch notwendig. Dies ist ein reproduzierbarer Quantisierungseffekt
des angenommenen Ablaufs, keine Messung realer FPS oder
tatsächlicher Roboterschüsse im Spiel. Die volle KI kann
Gelegenheiten aus zahlreichen anderen Gründen verzögern.

### Schussversuch statt Schusszählung

Bei voller Sicht ist entweder keine Animation aktiv oder N≤0;
zusätzlich gilt der Skalarprodukt-Schwellwert 7Q/8. Die
Sicht-2-Variante verlangt den erreichten einzelnen FIRE-
Animationszustand des Geschützes nicht: Diese frühere Bedingung
steht nur noch auskommentiert im Code. Bei fehlendem
Geschützpunkt (Nullsentinel) entsteht dort unmittelbar kein
Schussversuch, aber Rückstoß-Zielzustand und Geschützwechsel
können dennoch erfolgen.

Der alternative Homing-Pfad bei Sicht ungleich 2 verwendet
eine andere Kombination: Animation entweder inaktiv oder
Geschütz-FIRE-Zustand erreicht, N≤0, Quick-Abstand zur zuletzt
bereitgestellten Trefferposition strikt größer als 40Q.
Er wiederholt den Nullpunkt-Sentineltest der sichtbaren Variante
nicht. Die Sicht-2-Variante hat Vorrang – ihre fehlende
Feuervoraussetzung führt nicht automatisch zum Homing-Zweig.

![Vier Rückkehrfälle der Waffenroutine und zwei voneinander unabhängige Geschützschritte](figures/d1-robot-fire-transitions.svg)

Nach einem tatsächlich erreichten Aufruf unterscheiden sich
vier Fälle: Frühe Sperre (keine neue Uhr), Tarnungs-Veto
(Uhr neu gesetzt, aber kein Startversuch), fehlgeschlagene
und erfolgreiche Erzeugung (beide mit Awareness-Aufruf und
Uhr-Reset). Der Awareness-Aufruf beweist nicht, dass die
Queue das Ereignis tatsächlich aufgenommen hat. Der
übergeordnete Dispatcher kann in allen vier Rückkehrfällen
den Rückstoß-Zielzustand setzen und das Geschütz weiterschalten.
Kontaktangriff und Proximity-Ablage sind weitere Pfade mit
eigenen Voraussetzungen; beide können eine Uhr neu setzen,
ohne dass daraus zwingend erfolgreicher Schaden folgt.
Die Bombenablage verwendet 5Q statt der Salvenrekurrenz.

### Zwei unabhängige Geschützwechsel

Im Homing-Alternativzweig wird selbst bei fehlender
Feuerberechtigung der aktuelle Index weitergeschaltet
(ein gesondertes Multiplayer-Veto kann den Schritt
überspringen). Am Ende des KI-Aufrufs folgt bei Sicht=0
noch ein zweiter, unabhängiger Wechsel.

Werden genau beide Schritte immer wieder erreicht, gilt
g'=(g+2) mod n für n Geschütze. Bei n=2 bleibt der Index
unverändert, bei n=3 ergibt sich 0→2→1→0, bei n=4
0→2→0. Allgemein beträgt die Periode n/ggT(n,2).
Dass in diesem begrenzten Modell bei geradem n nicht alle
Geschütze erreicht werden, ist ein Befund über die zwei
Fortschaltungen, kein Nachweis dauerhaft ungenutzter
Geschütze eines konkreten Roboters.

### Boss: Schussversuche und Teleportation beeinflussen einander

Der Boss erhält nach dem erreichten Waffenerzeugungsversuch
eine zusätzliche Veränderung: Last_teleport_time sinkt um
I/2 (I ist das aktuelle Teleportintervall), wodurch sein
rechnerisches Alter um I/2 wächst. Ob ein Projektil entsteht,
ändert diese Rechnung nicht. Bei fehlgeschlagener
Teleport-Timingbedingung kann im getarnten Bosszweig ein
Treffer den letzten Zeitpunkt um I/4 zurücksetzen.
Die eigentliche Teleportation benötigt weitere Bedingungen
(z. B. das mittlere Tarnungsfenster) und vergleicht das
Alter strikt mit I. Bei tatsächlich erfolgter Teleportation
wird die letzte Teleportzeit auf GameTime und der lokale
Feuertimer auf null gesetzt, nicht aber der Salvenzähler
durch diese Routine. So ist eine Rückkopplung zwischen
beiden Uhren möglich, ohne einen erfolgreichen Schuss
oder Teleport zu garantieren.

Beispiel: GameTime=14Q, Last_teleport_time=10Q, I=8Q.
Ein fehlgeschlagener Boss-Schussversuch verschiebt den
letzten Zeitpunkt auf 6Q. Das Alter ist nun genau 8Q
und damit noch nicht strikt größer als I; ein weiterer
Rohwert Zeit überschreitet die Schwelle, falls die anderen
Voraussetzungen erfüllt sind.

### Bedeutung für den Spielstand

Das lokale KI-Array wird trotz seines alten Header-Kommentars
in voller Länge geschrieben und gelesen. Salvenzähler,
relativer Feuertimer, Geschützindex, Skip-Zähler und
Boss-Zeitpunkte repräsentieren unterschiedliche Historien.
Ein negativer Timer, ein ohne Schuss fortgeschaltetes
Geschütz oder ein nullgesetzter Timer nach einem Teleport
ist allein kein Korruptionsnachweis. Der Salvenzähler darf
nicht als Anzahl erfolgreich erzeugter Projektile interpretiert,
der Geschützindex nicht daraus zurückgerechnet werden.
Keine neue Schreibfreigabe oder Produktionsvalidierung.

[Technische Details und Quellen](../file-formats/D1_ROBOT_FIRE_CLOCK.md),
[synthetische Zeugen](../../modern/tools/verify_d1_robot_fire.py),
[PR #267](https://github.com/ixylon88/DescentMaster-Revival/pull/267).
Lokal: zehn gepinnte Quellblobs samt Arbeitsdateien,
sieben Vorzeichen-Zeugen, 146.304 begrenzte Timer-Reset-Fälle,
81 Salvenzyklen, 42 Tick-Fälle, drei konstante-F-Zeitvergleiche,
2.592 Dispatcher-Fälle, acht Rückkehr-Fälle,
432 kombinierte Geschützfortschaltungen samt acht
Wiederholungsfolgen. 184 Rohwertadditionen mit dem
bestehenden C89-Kern verglichen. Python-only ebenfalls
bestanden; Python 3.12.16 und GCC 14.2.0 mit UBSan.
Zwei SVGs als PNG gerendert und visuell geprüft.
Keine Originalspiel-/Port-Laufzeit, keine echten
Schüsse, KI-Animation, Kollisions- oder Teleportversuche.

Nächster Schritt: Die KI-Animation und den Unterschied
zwischen Ziel- und erreichtem Zustand einschließlich des
Tarnungsflags, der Animationsdistanz und den strikten
Timergrenzen genauer untersuchen.

## PR #268 – Gelenkregler, Animationsabschluss und Tarnungsflag

Die Steuerung trennt die aktuell im Objekt gespeicherten
Winkel, die Ziel- und Geschwindigkeitsarrays des lokalen
KI-Reglers sowie die logischen Zustandslabels. Keines davon
ist bloß eine redundante Kopie der anderen. Untersucht wird
die veröffentlichte Registered-Quelle am unveränderten Pin
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

### Ein Gelenkbaum, mehrere Gruppen, ein Abschluss-Latch

Bei der Erzeugung der Animationslisten (ROBOT.C:274–317)
gehört jedes Nichtwurzel-Gelenk zunächst zur Restgruppe n
(n ist die Geschützzahl). Die Geschütze beanspruchen ihr
jeweiliges Gelenk und die Vorfahren bis ausschließlich
Wurzel; ein später behandeltes Geschütz gewinnt bei
gemeinsamem Vorfahren. Das Beispiel zeigt die synthetischen
Elternindizes (0,0,1,1,0) und Geschützgelenke (2,3).

![Gelenkgruppen, globale Zielpose und gemeinsamer Abschluss-Latch](figures/d1-robot-animation-states.svg)

AI.C:317,1039–1166 übersetzt den globalen Zielzustand in
eine Ressourcenpose für sämtliche Gruppen: NONE/REST/ERR
in REST, SEARCH/LOCK in ALERT, FLINCH, FIRE und RECOIL
in die gleichnamigen Posen. Die lokalen Zielzustandslabels
wählen hier keine separaten Ressourcenposen.

Der gemeinsame Abschluss-Latch beginnt wahr. Nur eine
Abweichung in Geschützgruppe 0 setzt ihn auf falsch.
Ist er wahr, übernehmen auch alle anderen Gruppen ihr
Zielzustandslabel als erreicht, selbst wenn deren Winkel
noch nicht passen. Danach wird lokal RECOIL zu FIRE bzw.
FLINCH zu LOCK fortgeschaltet; der globale aktuelle
Zustand übernimmt den globalen Zielzustand. Ist Gruppe 0
noch nicht angekommen, werden auch bereits passende andere
Gruppen nicht fortgeschaltet. Selbst eine leere Gruppe 0
lässt den Latch wahr.

Dies ist eine **Inkonsistenz zwischen physischer Pose und
logischem Abschlusslabel**, wenn man das Label als vollständige
Pose interpretiert. Die Beschränkung auf Gruppe 0 steht
ausdrücklich im Quellcode: Ob sie ein beabsichtigter Shortcut
oder ein Fehler gegenüber der gewünschten Abschlusssemantik
ist, bleibt ohne weitere historische Evidenz offen. Bei
mindestens einem Geschütz liefert die Setup-Routine stets 1,
auch bei bereits passenden Winkeln; ohne Geschütze 0.

### Richtungsabhängige Quantisierung des 16-Bit-Winkels

Q=65536 rohe Winkeleinheiten ergeben eine volle Drehung.
Die Setup-Phase wählt den kürzeren Bogen; bei beiden
Halbdrehungsdifferenzen ±32768 wird die negative Rate
gewählt. Die Schrittroutine verwendet dagegen bei den
beiden Grenzfällen entgegengesetzte Residuenrepräsentationen,
deren Beträge übereinstimmen. Die Bewegungsrichtung folgt
der gespeicherten Rate, nicht dem Residuum.

Die normale Grundrate beträgt Q/16=4096 Winkeleinheiten/s
(22,5 Grad/s), für FLINCH und RECOIL bei Fernkämpfern
vierfach, beim Nahkampftyp für sämtliche Zustände 24-fach
(Initialwerte der Skalierungsvariablen). Der gespeicherte
vorzeichenbehaftete Reglerwert v ist bereits durch 16
geteilt, also im Normalfall ±256. AI.C:1173–1234 berechnet
für rohe FrameTime F:

**u = 16 · floor(v · F / Q).**

Die vorzeichenbehaftete 16.16-Multiplikation rundet vor
der Rückskalierung nach unten. Beispiel F=1092: positive
Rate ergibt +64, negative Rate −80 Winkeleinheiten pro
Aufruf. Diese Rundungsasymmetrie ist kein Überlauf. Bei
nichtverschwindendem Residuum wird u im 16-Bit-Winkelring
addiert; ist dessen Betrag strikt größer als der
Restwinkel, wird direkt auf das gespeicherte Ziel gesetzt.
Gleichheit führt bereits durch Addition zum Ziel.
Die Wurzel wird nicht fortgeschaltet.

![Zeitvergleich und veralteter Gelenkregler](figures/d1-robot-animation-quantization.svg)

Bei einer synthetischen Drehung um ±90 Grad, konstanter
roher F=floor(Q/nominale Frequenz), ununterbrochenen
Simulationsaufrufen und unverändertem Ziel:

| Nominale Hz | F | Schritt + / − | Aufrufe + / − | Sekunden + / − |
|---:|---:|---:|---:|---:|
| 30 | 2184 | 128 / −144 | 128 / 114 | 4,265625 / 3,799072 |
| 60 | 1092 | 64 / −80 | 256 / 205 | 4,265625 / 3,415833 |
| 120 | 546 | 32 / −48 | 512 / 342 | 4,265625 / 2,849304 |
| 150 | 436 | 16 / −32 | 1024 / 512 | 6,812500 / 3,406250 |

Ideal wären ohne Quantisierung vier Sekunden in beiden
Richtungen. Klassifikation: **vorzeichen- und zeitabhängiges
Quantisierungsartefakt**; keine Behauptung über konkrete
gemessene Render-FPS, Spielschwierigkeit oder die Bewegung
eines bestimmten Originalroboters.

### Veralteter Regler bei zufälliger Zielgleichheit

Die Setup-Phase aktualisiert Ziel und Rate ausschließlich
bei Abweichung des aktuellen Winkels von der neu
angeforderten Ressourcenpose. Treffen sich neue Pose und
aktueller Winkel zufällig, bleibt ein älteres, abweichendes
Reglerziel erhalten. Synthetischer Zeuge bei F=1092:
Winkel 0, altes Ziel 8192, Rate +256. Erster Schritt
auf 64, neue Pose fordert exakt 64; die Setup-Phase
behält den alten Regler, der nächste Schritt führt auf
128. Erst die folgende Setup-Phase setzt das Ziel 64,
Rate −256, mit Snap zurück auf 64. Das Abschlusslabel
kann bereits bei der zufälligen Gleichheit übernommen
werden. **Veralteter Reglerzustand relativ zur Sollpose**
ist als lokaler Quellbefund modelliert, nicht als
beobachteter Fehler eines bestimmten Roboters im DOS-Spiel.

### Phasenlage, Animation und Feuern

Unterhalb des geglaubten Quick-Abstands 100Q erreicht
der normale KI-Aufruf die Animation. Ab einschließlich
100Q setzt er den globalen aktuellen Zustand direkt auf den
Zielzustand, markiert object_animates falsch und verändert
dabei weder Gelenkwinkel noch lokale Abschlusslabels.
Die nahe Variante ohne Geschütze liefert ebenfalls falsch,
aber ohne jene globale Labelkopie.

Der anfängliche Geschützpunkt wird vor Setup und
Gelenkschritt berechnet (AI.C:2806–2814 gegenüber
2963–2973); die spätere Schussentscheidung kann daher
den zuvor ermittelten Punkt erhalten, obwohl die aktuelle
Pose vorgerückt ist. Der spätere FIRE-Zweig setzt die
lokalen Geschütz-Ziellabels; der strikt negative Timer
kann den globalen FIRE-Zustand unabhängig von den
Gelenken erzwingen. Die volle Sicht verlangt das
erreichte Geschütz-FIRE-Label nicht, der alternative
Homing-Zweig dagegen bei aktiver Animation schon.
Siehe die [Feueruhr](../file-formats/D1_ROBOT_FIRE_CLOCK.md).
Dies sind Phasen- und Zustandsbefunde, keine gemessenen
Feuerursprungsabweichungen.

### Tarnung Typ 2: Logik-/Kommentarwiderspruch

ROBOT.H:121 benennt Typ 2
RI_CLOAKED_EXCEPT_FIRING. Nur Typ 1 beginnt bei
Initialisierung mit gesetztem Tarnungsflag. In der
erreichten normalen KI-Phase direkt nach der
Timerfortschaltung bestimmt AI.C:2787–2791 jedoch:
Bei N<Q/2 setzt Typ 2 das Flag auf 1, sonst auf 0.
OBJECT.C:663–669 bestätigt, dass ein Nichtnull-Flag
tatsächlich den getarnten Renderpfad auswählt.

![Strikte Halbsekundenschwelle und tatsächliches Tarnungsflag](figures/d1-robot-animation-cloak.svg)

Der gewöhnliche Nicht-Boss-Roboter dieses Typs ist
also bei weniger als einer halben Sekunde bis zur
Feuergelegenheit (auch bei null/überfälligem Timer)
als getarnt markiert, ab exakt einer halben Sekunde
als sichtbar – entgegen der Bezeichnung und dem
Kommentar. Ein späterer Reset der Uhr ändert das
zuvor gesetzte Flag in dieser Phase nicht erneut;
bei übersprungenem KI-Aufruf bleibt das bisherige
Flag stehen. **Expliziter Logik-/Kommentarwiderspruch**;
eine umgekehrte beabsichtigte Bedingung ist plausibel,
aber Vorkommen dieses Typs in konkreten Originalressourcen
und beobachtete Darstellung sind noch nicht nachgewiesen.
Boss-Tarnung und Typ 1 sind davon getrennt.

### Bedeutung für den Spielstand und Prüfzeugnisse

Die 184-Byte-ai_local-Struktur enthält ab +44 zehn
Zielwinkeltripel, ab +104 zehn Ratentripel (je sechs Byte),
ab +164 und +174 je zehn Ziel- bzw. Abschlusslabels.
Die aktuellen Winkel stehen in polyobj_info; globaler
Ziel-/Istzustand und das Tarnungsflag im statischen
KI-Zustand. Objekt und vollständiges lokales KI-Array
werden persistiert. Eine gültige physische Pose darf nicht
aus Abschlusslabels abgeleitet werden. Die bestehende
ressourcenabhängige Gelenkindexgrenze (PR #110) bleibt
getrennt; keine neue Ablehnung, keine automatische
Korrektur oder Produktions-Schreibfreigabe.

[Technische Details und gepinnte Quellen](../file-formats/D1_ROBOT_ANIMATION_STATES.md),
[synthetische Zeugen](../../modern/tools/verify_d1_robot_animation.py),
[PR #268](https://github.com/ixylon88/DescentMaster-Revival/pull/268).
Lokal bestanden: elf gepinnte Quellblobs samt Arbeitsdateien,
131.071 rohe Winkeldifferenzen, 1.500 begrenzte Komponentenschritte,
16 Skalierungsfälle, vier paarweise konstante-F-Zeitvergleiche,
der veraltete Zielregler-Zeuge, 447 synthetische Gruppenbelegungen,
1.020 Abschlussmasken, zwölf Distanz-/Nullgeschützfälle,
60 Tarnungsfälle. 4.484 Rechenprüfungen (4.454 Multiplikationen
und 30 Additionen), im zweiten Lauf mit bestehendem C89-Kern
verglichen; beide Läufe bestanden (Python 3.12.16, GCC 14.2.0
streng C89 mit UBSan). Drei eigenständige SVGs gerendert
und visuell geprüft. Keine originalen Ressourcengelenklisten,
Spielstände oder Originalspiel-/Port-Laufzeit verwendet.

Nächster Schritt: Die Awareness-Zustandsübergangstabelle
und ihren Einfluss auf die beiden globalen Zustandslabels
untersuchen, insbesondere FLINCH/RECOIL, erzwungene Zustände
und die Reihenfolge der späteren lokalen Labelzuweisungen.

## PR #269 – Die Zustandsübergangstabelle der Roboter

Die in PR #268 getrennten globalen Zustandslabels und lokalen
Gelenk-/Geschützlabels haben noch eine weitere Steuerungsebene:
Die Awareness-Tabelle bestimmt einen **neuen Zielzustand**, nicht
unmittelbar die Bewegung, die tatsächlichen Gelenkwinkel oder
einen Schuss. Die drei Eingaben sind Awareness A, aktueller
Zustand C und bisheriger Zielzustand G.

![Vier Awareness-Ebenen, jeweils 7 × 7 Zustandsübergänge](figures/d1-robot-state-table.svg)

A=0 überspringt die Tabelle. Für A=1 bis 4 gibt es je sieben
aktuelle und sieben Zielzustände. Die 196 Felder wurden direkt
aus dem gepinnten Registered-D1-Quelltext extrahiert und mit
einer unabhängig formulierten reduzierten Regel verglichen.
Alle 28 Eingaben mit G=NONE liefern ERR; der Aufrufer ersetzt
ERR durch REST. Bei A=4 ergeben alle übrigen 42 Felder FLIN.
Bemerkenswert: Kein Feld liefert NONE oder SEARCH. SEARCH
entsteht beispielsweise erst im späteren NONE-Dispatcher,
bei der Initialisierung oder in einer separaten Chase-Regel.
Häufigkeiten innerhalb der Tabelle sind keine
Wahrscheinlichkeiten für den Spielverlauf.

### Awareness ist keine Ereignischronik

Die Namen der Stufen (1: Schuss in der Nähe, 2: Wandtreffer in
der Nähe, 3: Zusammenstoß mit Spieler, 4: Waffentreffer am
Roboter) beschreiben die ursprünglichen Ereignisarten, nicht
zwangsläufig die Ursache des aktuellen Speicherwertes.

* Bei erreichter später Sichtprüfung reicht volle Sicht
  (V=2), um A=0 auf A=3 anzuheben – ohne Zusammenstoß und
  **ohne den Timer zu setzen**.
* Im Fluchtmodus genügt schon Sichtbarkeit V=1 oder V=2,
  um aus A=0 ein A=4 zu machen, ohne Waffentreffer.
  Das Platzieren einer Mine ist davon getrennt.
* Die lokale Feueranforderung kann A=1 und T=3 s auch
  bei bereits vorhandenem A=1 neu setzen; der globale
  Ereignistransport erneuert dagegen nur bei einer höheren
  Awareness-Stufe.
* A=4 wird nach der Tabellenabfrage auf A=3 zurückgeführt,
  T wird auf drei Sekunden gesetzt – selbst dann, wenn
  die Abfrage ERR statt FLIN lieferte.

Der Timer ist daher keine selbständige Aussage, ob ein
Roboter aufmerksam ist. Beispiel: A=T=0, V=2, C=G=LOCK
an der späten Prüfstelle ergibt A=3 bei T=0. Bei der nächsten
erreichten Alterung kann daraus A=2 und T=2 s werden.
Der historische Kommentar in AISTRUCT.H:239, der Timer 0
mit fehlender Awareness gleichsetzt, ist somit zu eng;
Kandidat für eine ergänzende historische Kommentarkorrektur.

### Die Reihenfolge entscheidet

![Ausgewählte Phasen eines KI-Besuchs und vorzeitige Ausstiege](figures/d1-robot-state-order.svg)

Der erste SKIP_AI_COUNT-Ausstieg erfolgt vor der Alterung.
Dagegen erfolgt die distanzabhängige Zeitscheibe **nach**
Alterung, Animationsphase und Boss-Sonderbehandlung. Bei
A<3 gelten die strikten Distanzgrenzen >100, >150 und >250
mit Zeitgrenzen von <=0,5, <=1 und <=2 Sekunden; die
Stationsausnahme (Rückweg zum Verstecksegment) hebt nur
die ersten beiden auf. A>=3 umgeht diese Zeitscheibe.
Der später erst durch Sicht angehobene Awareness-Wert
macht einen bereits übersprungenen Besuch nicht rückwirkend
vollständig. Beim Durchlaufen der Zeitscheibe wird der
Verarbeitungszeitmesser objektabhängig versetzt.

Ein Festkomma-Zeuge mit F=1092 (ca. 1/60 s) zeigt den
Unterschied von genau einem rohen Timertick: A=4 und
C=G=LOCK. Bei T=F altert A vor der Tabellenphase auf 3;
das Ziel bleibt LOCK. Bei T=F+1 erreicht A=4 die Tabelle;
das Ziel wird FLIN, A=3 und T=3 s. Dies ist ein isoliertes
Modell bei erreichtem Pfad, keine vollständige Spielsimulation.

Auch der Boss-Sonderfall ist eine Frage der Reihenfolge:
Bossklasse 1 und 2 ersetzen vorhandene FLIN-Labels
vor der späteren Tabelle durch FIRE. Eine spätere
A=4-Tabellenabfrage kann trotzdem erneut FLIN als Ziel
schreiben. Das belegt keine tatsächlich abgespielte
Zusammenzuck-Animation. Die Geschützlabels werden erst
nach der Tabelle auf FIRE gesetzt (nur echte Geschütze,
nicht die Restgruppe). Ist N<0 und G=FIRE, kann C ohne
vollständige Animation ebenfalls auf FIRE gesetzt werden.
Andererseits kann der noch spätere REST-Dispatcher bei
N<=0, V!=0 und C=G=REST erstmals G=FIRE schreiben:
Die Geschützlabels müssen dann noch nicht FIRE sein.
Alle drei Ebenen können also legitim voneinander abweichen.

### Eine statische Grenzabweichung

Die historische Debug-Abfrage lässt mit AIS_MAX=8 den
Wert 7 als aktuellen oder Zielzustand zu, obwohl die
jeweilige Tabellenachse nur sieben Einträge (0–6) besitzt.
Die beiden vorzeichenbehafteten Indizes haben dort zudem
keine explizite untere Grenze. ERR=7 ist ein Rückgabesentinel
und wird im normalen Tabellenpfad vor Speicherung ersetzt.
Das ist eine statisch belegte unzureichende Indexabsicherung,
kein Nachweis eines regulär erzeugten fehlerhaften Spielstands.
Der bestehende C89-Kern weist aktive rohe Zustandswerte ab
7 und Awareness-Werte ab 5 bereits zurück. Keine zusätzliche
Schreibfreigabe, keine neue Verwerfung, keine Engine-Änderung.

### Quellen, Reproduktion und Umfang

[PR #269](https://github.com/ixylon88/DescentMaster-Revival/pull/269),
[technischer Vertrag mit exakten Quellen und reduzierten Regeln](../file-formats/D1_ROBOT_STATE_TRANSITIONS.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-robot-state-transition-table-and-phase-ordering).
Originalquelle gepinnt auf `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`:
[AI.C:480–534](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L480-L534),
[AI.C:2920–3045](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2920-L3045),
[AI.C:3182–3218](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3182-L3218),
[AI.C:3384–3533](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3384-L3533).

Lokal bestanden: acht geprüfte Quellblobs samt Arbeitsdateien,
196 Tabellenfelder, 52.920 Kombinationen des erreichten
Endabschnitts im Vergleich der beiden Tabellenformulierungen,
explizite Zeugen der Phasenreihenfolge, 810 Zeitscheiben-
und 1.260 Feueranforderungs-Grenzfälle. Zweiter Lauf zusätzlich
65.536 rohe C/G-Bytepaare und 512 aktive/inaktive Awareness-
Bytefälle mit dem vorhandenen C89-Prüfer; Eingaben unverändert.
Python 3.12.16; GCC 14.2.0 mit strengem C89 und UBSan.
Zwei SVGs gerendert und visuell geprüft. Keine Ausführung der
historischen Gesamt-KI, keine Originalressourcen, keine
Spielstände und kein Port-Laufzeittest.

Nächster Schritt: Die Verhaltensklassen AIB und die dynamischen
Bewegungsmodi AIM getrennt von den hier untersuchten
Zustandslabels AIS analysieren – insbesondere Flucht,
Verfolgung, Stationsrückkehr, Versteck und Pfadwechsel.

## PR #270 – Verhaltensklassen und dynamische Bewegungsmodi

Die Zustandsübergangstabelle aus PR #269 steuert nur die
aktuellen und gewünschten AIS-Labels. Für die Roboter gibt
es außerdem die Verhaltensklasse AIB (im Objekt gespeichert)
und den dynamischen Bewegungsmodus AIM (im lokalen
KI-Datensatz gespeichert). Sechs AIB-Werte stehen acht
definierten AIM-Werten gegenüber. Bei der Initialisierung
werden sie wie folgt zugeordnet:

![Drei unterschiedliche Klassifikationen und die fehlerhafte Trefferreaktion](figures/d1-robot-mode-layers.svg)

AIB=STILL und STATION beginnen beide im selben AIM=STILL.
AIB=NORMAL beginnt in CHASE, HIDE in HIDE, RUN_FROM in
RUN_FROM und FOLLOW_PATH in FOLLOW_PATH. WANDER (1) und
FOLLOW_PATH_2 (6) haben keine eigenen Fälle im Haupt-Switch;
bei erreichtem Default wird CHASE gewählt. OPEN_DOOR (7)
ist insbesondere für Gehirnroboter vorgesehen. Ein Modus
ist kein Animationstag, und STILL ist keine Bewegungssperre.

### Ein echter Implementierungsfehler

Der historische direkte Treffer-Handler (AI.C:1791–1806)
schaltet auf Basis der **Verhaltensklasse**, verwendet
aber als zwei Fallkonstanten die Bewegungsmodi AIM_HIDE=5
und AIM_STILL=0. Gültige Verhaltensklassen liegen bei
128 bis 133. Die beiden Zahlenbereiche sind disjunkt.
Somit sind die vorgesehenen direkten Reaktionen
(SUBMODE=GOHIDE bzw. AIM=CHASE) für alle legitimen AIB-Werte
unerreichbar. Kollision und Waffentreffer können den
Handler aufrufen; das separate globale Awareness-System
und weitere KI-Übergänge funktionieren davon unabhängig.
Das erklärt nicht, dass Roboter überhaupt nicht reagieren.
**Klassifikation: statischer und isoliert ausgeführter
Enum-Domänenfehler**, nicht lediglich ein falscher Kommentar.

Das originale Funktionsfragment wurde aus dem gepinnten
Quelltext in einen temporären minimalen C89-Testkontext
übernommen. Von 61.440 Kombinationen hatten 1.440 einen
gültigen AIB-Wert. In diesen blieben Modus und Submodus
sämtlich unverändert; Änderungen ergaben sich nur bei
unzulässigen AIB-Rohwerten 0 und 5. Ein etwaiger optionaler
Port-Fix müsste seine Absicht (AIB oder AIM) bewusst wählen.
Original und Port bleiben in diesem PR unverändert.

Ein weiterer historischer Kommentar ist zu präzisieren:
init_ai_object mit Argument −1 lässt das Verhalten
gegebenenfalls unverändert, setzt jedoch den Bewegungsmodus
auf STILL. Zusätzlich befindet sich der Multiplayer-Zweig
im FOLLOW_PATH-Retry-Fall innerhalb eines Blocks, der
Multiplayer bereits ausschließt. Beide sind als separate
Befunde im technischen Vertrag festgehalten.

### Wie sich die Roboter tatsächlich zwischen Modi bewegen

![Ausgewählte Bewegungsübergänge und ihre Voraussetzungen](figures/d1-robot-mode-transitions.svg)

Chase kann bei Verlust voller Sicht einen Pfad zum Spieler
anfragen, bei fehlender Sicht und größerer Distanz (>80
Einheiten) einen zufälligen Weg oder eine Stationsrückkehr.
Der Acht-Sekunden-Timeout gilt strikt >8 s; Pfaderzeugung
setzt aber selbst time_player_seen auf GameTime. Ein Roboter
mit STATION-Verhalten hat also keinen unveränderlichen
Bewegungsmodus. Unter bestimmten Bedingungen kann die
Wiederaufnahme eines verlorenen Pfads sogar das eigene
Heimsegment auf das aktuelle Segment umsetzen. Ein sichtbarer
Nahkämpfer im STILL-Modus kann seine Verhaltensklasse auf
NORMAL umstellen und relative Bewegung anfordern, ohne
dabei unmittelbar den Modus zu ändern.

Die frühen Awareness-Übergänge bei A>=3 sind auf NORMAL,
HIDE und STATION (außer Gehirnroboter) beschränkt. Der
spätere FOLLOW_PATH-Fall kann schon bei voller Sicht wieder
CHASE setzen, sofern er unter anderem kein Flucht- oder
Patrouillenverhalten hat und kein Nahkämpfer ist. Das
Erzeugen eines Pfades ist eine komplexere Operation:
Spieler-/Stationspfad setzt den Modus auf FOLLOW_PATH
und A=0, lässt den Awareness-Timer aber bestehen.
Der zufällige Pfaderzeuger tut dies mit A nicht, setzt
SUBMODE=−1 und ebenfalls den Modus FOLLOW_PATH. Daher
setzen die Flucht-Aufrufer den Modus anschließend bewusst
wieder auf RUN_FROM. Ein vermeintlich redundanter
Schreibzugriff ist hier notwendig.

### Präzisierung zu PR #269: Awareness der Flucht

Die dort untersuchte lokale Anhebung A=0→4 bei Sichtbarkeit
ist tatsächlich vorhanden. Die normale, danach erreichte
Pfadverfolgung überschreibt bei Sicht jedoch die Awareness
auf **A=1, T=1 s**, selbst wenn vorher eine stärkere
Awareness vorhanden war. Der frühere isolierte Zeuge für
A=4→FLIN bleibt korrekt, sofern A=4 tatsächlich die Tabelle
erreicht; er ist keine Aussage über den gewöhnlichen
vollständigen Fluchtbesuch. Beispielsweise können kurze
oder entfernte Pfade und frühere Rückgaben die
überschreibende Stelle auslassen. Ferne HIDE-Pfade setzen
den Modus sogar ohne tatsächlich erfolgten Sprung auf STILL.
Diese Präzisierung wird bewusst hier ergänzt statt PR #269
nachträglich still umzuschreiben.

### Ein Pfadindex außerhalb seines gültigen Bereichs

![Pfadumkehr und der verfrühte Zugriff beim nächsten Besuch](figures/d1-robot-path-end.svg)

In der normalen Nahpunkt-Schleife erhöht der Controller
zunächst den Cursor um die Laufrichtung (+1 oder −1).
Ist er am Ende einer Patrouillenstrecke angelangt, prüft
er die direkte Erreichbarkeit des entgegengesetzten Endes.
Bei Wandtreffer dreht er die Laufrichtung um, korrigiert
aber nicht den bereits weitergeschalteten Cursor.
Bei vier Punkten stehen somit (Index 4, Richtung −1) oder
(Index −1, Richtung +1) am Rückgabepunkt. Die separate
Fernsprung-Routine hat andere Endpunktregeln.

Besonders kritisch: AIPATH.C:878–879 greift beim nächsten
erreichten Pfadbesuch zunächst auf den Punkt mit diesem
Index zu, **bevor** 952–959 den Cursor nachträglich begrenzt.
Der Index ist nicht mehr dem Eigentümerpfad zugehörig und
kann bei einem am Poolanfang liegenden Rückweg sogar vor
dem Pool liegen. Der Originalwriter speichert Objektzustände
direkt; solche temporären Werte sind damit ein plausibler
Originalzustand, nicht notwendigerweise eine beschädigte
Datei. Ein tatsächlicher historischer Save-/Reload-Zeuge
wurde nicht erhoben. Der vorhandene C89-Prüfer verwirft
die beiden auswärtigen Cursor zu Recht als nicht sicher
validierbar. **Keine Lockerung des Prüfers und kein
stillschweigendes Reparieren des Spielstands.** Diese
Abweichung muss für die spätere produktive Freigabe
differenziert weiter qualifiziert werden.

### Ergebnisse und Quellen

[PR #270](https://github.com/ixylon88/DescentMaster-Revival/pull/270),
[technischer Vertrag](../file-formats/D1_ROBOT_MOVEMENT_MODES.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-robot-behavior-and-movement-modes).
Originalquelle gepinnt auf `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`:
[AI.C:584–676](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L584-L676),
[AI.C:1791–1806](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1791-L1806),
[AI.C:2830–3382](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2830-L3382),
[AIPATH.C:547–740](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L547-L740),
[AIPATH.C:847–1051](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L847-L1051).

Lokal bestanden: sieben Quellblobs samt Arbeitsdateien,
256 original extrahierte Mapper-Aufrufe, 16.384 Init-Fragmente,
61.440 Trefferfälle (1.440 gültige Verhaltensfälle sämtlich
unverändert), 232 Umkehrfragmente, 30 Flucht-Awareness-Fragmente.
Begrenzte Modelle: 480 Awareness-/Chase-, 576 FOLLOW_PATH-
Endabschnitts- und 1.944 Chase-Grenzfälle. Zweiter Lauf
zusätzlich vorhandene C89-Prüfung aller 256 AIB-Bytes,
3.072 AIM-Bytefälle aktiver/inaktiver Slots (alle 48
definierten AIB/AIM-Paare akzeptiert), 116 gültige und
auswärtige Cursorfälle. Python 3.12.16, GCC 14.2.0, strenges
C89 mit UBSan. Drei SVGs gerendert und visuell geprüft.
Keine vollständige historische KI, FVI, tatsächliche
Spielstände, Reloads, Originalressourcen oder Port-Läufe.

Nächster Schritt: Die Pfad-Cursor-Grenzabweichung vertiefen,
einschließlich der unterschiedlichen Nah-/Fern-Endpunktregeln,
des vorzeitigen Punktzugriffs und des sicheren Snapshot-Vertrags.
Danach die eigentliche Bewegungsmathematik der Roboter
(Annäherung, Ausweichen, Kreisen und Flucht).

## PR #271 – Wegpunkt-Cursor und die vergessene Belegungsgrenze

Über den in PR #270 gefundenen Cursorfehler hinaus zeigt die
Untersuchung eine eigenständige Lücke der historischen
Persistenz: Jeder Roboter besitzt einen relativen Wegpunktindex
i, einen Start s und eine Länge L im gemeinsamen Pool mit
2.500 Einträgen. Der globale Zeiger auf die nächste freie
Position F gehört aber **nicht** zum Spielstand. Die reguläre
Levelinitialisierung setzt F auf 0, bevor der Ladepfad die
Objekte, lokalen KI-Zustände und den gesamten Pool restauriert.
Weder F noch der Zeitpunkt der letzten Garbage Collection wird
mitgespeichert. Dies ist ein Fehler der historischen
Persistenz, keine notwendige Korruption der Datei.

![Wegpunktspeicher über Speichern und Laden](figures/d1-path-pool-restore.svg)

Die Endprüfung in ai_follow_path (L > 0 und s + L > F)
verwirft alle Pfade, falls sie vor einer neuen Allokation oder
Kompaktierung mit F = 0 erreicht wird. Sie setzt dabei lediglich
Start und Länge jedes CT_AI-Objekts zurück; relative Indizes,
Richtungen, Modi und Poolbytes bleiben unverändert. Der aufrufende
Roboter ohne hinreichend langen Pfad wechselt anschließend nach
STILL oder fordert im Fluchtmodus einen neuen Pfad an. Damit
kann ein Ladezyklus den Cursorfehler verdecken. Eine
zwischenzeitliche Allokation kann jedoch den restaurierten Pool
überschreiben, und der Endtest prüft den Cursor nicht. Bei einer
Kompaktierung werden gültige, disjunkte Pfade zusammengeschoben
und F neu berechnet, ohne Cursor zu korrigieren. Der größte
referenzierte Endindex ist nur eine Untergrenze der historischen
Belegung, auch scheinbar plausible unbenutzte Bytes beweisen
keinen Pfadeigentümer.

### Erst lesen, dann korrigieren

Für einen eigenen Pfad gilt 0 ≤ i < L; s+i kann dennoch
innerhalb des gesamten Pools liegen, obwohl i bereits falsch
ist. Die Engine liest zuerst Punkt, Segment und Distanz aus
s+i und begrenzt erst danach den Cursor. Im gewöhnlichen
Nahzweig liest sie den korrigierten Punkt erneut, **nicht
aber die Distanz oder Segmentnummer**. Die Distanz steuert
den ersten Schleifentest mit der Schwelle
2 · fixmul(Geschwindigkeit, FrameTime) + 2Q (Q = 65536).

![Fremder Punkt und verspätete Cursorprüfung](figures/d1-path-cursor-read.svg)

Beispiel: s = 10, L = 4, i = 4. Distanz zum fremden Punkt
14 = 1 Einheit, zum richtigen Punkt 13 = 10 Einheiten.
Bei Stillstand beträgt die Schwelle 2: Der korrigierte Index
wird fälschlich weitergeschaltet. Umgekehrt unterbleibt
die erste Weiterschaltung bei fremder Distanz 10 und richtiger
Distanz 1. Das gilt auch am unteren Rand i = −1. Ein
absoluter Index außerhalb des Pools führt zu einem ungültigen
Arrayzugriff; solchen Zugriff haben wir nicht ausgeführt.
Im Fluchtzweig kann vor der Korrektur zusätzlich der Pfadsuffix
gelesen bzw. ein neuer Pfad angefordert werden.

Der Fernzweig (Spielerabstand > 200 Einheiten, Einzelspieler)
verzweigt vor der Korrektur und kann zum fremden Punkt springen,
falls der Distanz-/Zeit-/Zufallstest die Bewegung auslöst.
Er kehrt auch ohne Sprung vor der Korrektur zurück.
Bei kollisionsbedingter Umkehr im Nahzweig bleibt der Cursor
j = i + Richtung am Rand ggf. −1 oder L. Der normale
Fernzweig klemmt dagegen j ≤ 0 auf 0 bzw. j ≥ L auf L−1
und kehrt die Richtung um. Insbesondere kehrt er bereits
bei j = 0 um, also beim Erreichen des ersten Punktes
von i = 1 aus. Station-Roboter fordern an beiden Fernrändern
einen neuen Rückweg an und verlassen die Routine vor der
Positionszuweisung. Die weiteren Modi sind separat zu
betrachten; insbesondere die Fernwahrscheinlichkeit ist
noch nicht untersucht.

Eine zweite eigenständige **historische Zugriffsschwachstelle**
liegt in der Stations-KI: In AIM_FOLLOW_PATH wird der letzte
Punkt s+L−1 bereits vor ai_follow_path abgefragt. Für den
normalen Reset-Sentinel s=−1, L=0 ergibt das −2. Der Reset
ändert den lokalen Modus nicht; falls eine solche Station
die Abfrage erreicht, kann der Zugriff außerhalb des Pools
stattfinden. Auch die Endpunktabfrage nach einer
Stations-Neuplanung im Nahzweig setzt stillschweigend einen
neuen Pfad voraus. Dies sind Quellcodebefunde, keine
nachgewiesenen Originalspielabstürze.

### Prüfungen und Folge für den Editor

| Untersuchung | Ergebnis |
|---|---:|
| Originalquellblobs samt Arbeitsdateien | 6 korrekt |
| AI-Stream-Rundlauf, Reset, Endprüfung, Kompaktierung | bestanden |
| Sicher isolierte Fremdpunkt-/Distanzfälle | 4/4 |
| Fern-Cursorfälle inklusive Stationsaufruf-Stubs | 1.856/1.856 |
| Private, bereits im Originalspiel reload-bestätigte Rückspeicherungen | 5 |
| Aktive KI-Slot-Beobachtungen / pfadlos / mit Pfad | 240 / 230 / 10 |
| Summierte unterschiedliche belegte Punkte je Datei | 76 |
| Cursor-/Richtungsverletzungen, Überschneidungen, pfadlose Stations-FOLLOW_PATH-Fälle | jeweils 0 |

Vier Dateien haben die rechnerische Mindestbelegungsgrenze
17, eine 8, ohne Lücken davor. Es handelt sich um wiederholte
Zustandsbeobachtungen, nicht 240 unterschiedliche Roboter.
Die Dateien sind unverändert; die Layout-Prüfung mit eindeutig
403 Segmenten ersetzt keine erneute Ressourcenvalidierung.
Die früheren tatsächlichen Reloads wurden bereits in PR #193
festgehalten. Kein neuer Originalspiel-/Port-Lauf; die
isolierten C89/UBSan-Fragmente benutzen kontrollierte
Datensatz- und Distanz-Stubs, keine vollständige Simulation.

Wir bewahren den konservativen Snapshot-Vertrag: Bei aktivem
Pfad wird ein außerhalb des eigenen Intervalls liegender
Cursor zurückgewiesen, auch wenn ihn die Originalengine selbst
erzeugen kann. Legitime pfadlose Zustände bleiben erlaubt.
Keine stillschweigende Reparatur, keine erfundene historische
Belegungsgrenze, keine Gleichsetzung einer gültigen Datei mit
garantiert sicherer zukünftiger Engine-Ausführung. Keine Änderung
an Produktionsvalidator, Schreibfreigabe oder Descent-Win64.

[PR #271](https://github.com/ixylon88/DescentMaster-Revival/pull/271),
[technischer Vertrag mit exakten Originalquellen](../file-formats/D1_PATH_CURSOR_LIFECYCLE.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-path-cursor-and-pool-lifecycle).
Python 3.12.16, GCC 14.2.0, C89/UBSan mit Release-Kompaktierung.
Zwei SVG-Abbildungen dokumentieren Belegungsgrenze und
Lese-/Korrekturreihenfolge.

### Fehlerklassifikation der beiden Untersuchungen (#270 und #271)

Die folgenden Befunde werden ausdrücklich als Fehler der
untersuchten historischen D1-Implementierung klassifiziert.
Die Unterscheidung ist wichtig: Ein nachgewiesener
Quellcodefehler ist nicht automatisch ein nachgewiesener
Absturz des DOS-Spiels, ein Fehler des Spielstands oder
ein Fehler des modernen Ports.

| Kennung | Fehlerklasse | Befund und Evidenz |
|---|---|---|
| KI-01 | Logikfehler (Enum-Domäne) | #270, AI.C:1791–1806: Der direkte Trefferhandler prüft AIB gegen AIM-Konstanten. Alle 1.440 getesteten Fälle mit gültigem Verhalten bleiben unverändert. Der separate Awareness-Mechanismus bleibt wirksam. |
| KI-02 | Index-/Zustandsfehler | #270, AIPATH.C:963–1051: Bei blockierter Patrouillen-Umkehr bleiben −1 bzw. L als Cursor stehen; auch HIDE kann nach dem Weiterschalten auswärts zurückkehren. Reproduzierbare Umkehrfragmente; kein tatsächlicher Save mit einem solchen Cursor nachgewiesen. |
| KI-03 | Zugriff vor Validierung | #270–271, AIPATH.C:878–966: Lesen von Punkt/Segment vor Cursorprüfung; Fremdpunkt innerhalb des Pools oder ungültiger Zugriff außerhalb. Der Fernzweig kann vor der Prüfung zurückkehren, der Fluchtzweig den Pfadsuffix lesen. Physisch gültige Fremdpunktfälle isoliert geprüft; kein Zugriff außerhalb des Pools ausgeführt. |
| KI-04 | Logikfehler (inkonsistente Zwischenergebnisse) | #271, AIPATH.C:952–966: Nur der korrigierte Punkt wird erneut gelesen; der erste Schleifentest verwendet die alte Distanz. Vier isolierte Gegenbeispiele an beiden Pfadenden. Die ebenfalls alte Segmentnummer steuert diesen Nah-Schleifentest nicht. |
| KI-05 | Ungeprüfter Endpunktzugriff | #271, AI.C:3233–3235, AIPATH.C:969–1051: Stations-KI liest den Endpunkt vor dem Follower bzw. nach einer Neuplanung ungesichert. Der normale pfadlose Sentinel erzeugt bei erreichter Abfrage den Index −2. Quellcodebefund, kein beobachteter Absturz. |
| KI-06 | Persistenzfehler / unvollständiger KI-Snapshot | #271, AI.C:3771–3815 und STATE.C:898–1065: Belegungsgrenze und letzte GC-Frame-Nummer fehlen. Rekonstruierter Pool mit initialer Grenze 0 kann zum globalen Pfadreset führen; vorherige Allokation/GC ändert die Situation. Isolierter Byte-Rundlauf, Reset und Kompaktierung geprüft. Keine Aussage über eine korrupte Datei. |

Davon getrennt dokumentieren wir die in #270 beobachteten
**Kommentar- und Kontrollflussfehler**: Der Kommentar zur
Initialisierung mit Argument −1 widerspricht dem tatsächlichen
Reset des Modus auf STILL; ein gewöhnlicher Aufrufer mit −1
wurde nicht ermittelt. Die Multiplayer-Abfrage im
FOLLOW_PATH-Retry-Zweig ist wegen der umgebenden
Einzelspielerbedingung unerreichbar. Der HIDE-Kommentar im
Fernzweig verspricht Warten bis zur Ankunft, obwohl STILL
auch ohne Sprung gesetzt werden kann. Dies ist zunächst
ein Kommentar-/Semantikwiderspruch, nicht der Nachweis,
welche der beiden Varianten beabsichtigt war.

Die Nah-/Fern-Endpunktasymmetrie (insbesondere Umkehr
bereits bei j=0 im Fernzweig), die Weiterverwendung des
bisherigen Zielpunkts nach erfolgreicher Nah-Umrundung und
die nicht direkt dispatchten, aber definierten Moduswerte
WANDER/FOLLOW_PATH_2 bleiben separat dokumentierte
Originalsemantiken bzw. offene Absichtsfragen. Sie werden
nicht ohne weitere Evidenz als zusätzliche Laufzeitfehler
gezählt.

**Relevanz für Descent-Win64:** Das eigene
[Issue #156](https://github.com/ixylon88/Descent-Win64/issues/156)
bündelt KI-01 bis KI-06 mit Prüfaufträgen, Grenzfällen und
einer getrennten Restore-/Formatprüfung (Port-Issue #4).
Der aktuelle Port wurde dafür nicht ausgeführt oder
verändert. Definiertes Originalverhalten soll erhalten
bleiben, ungültige Speicherzugriffe gehören nicht zur
Kompatibilitätsanforderung. Notwendige Speichersicherheit
ist von spielverändernden, optionalen und standardmäßig
deaktivierten Extensions zu trennen. Keine implizite
Spielstandreparatur und keine Änderung des C89-Validators.
Die fünf bereits früher reload-bestätigten Rückspeicherungen
liefern auch hier keinen Beleg für einen konkreten Absturz
oder einen auswärtigen gespeicherten Cursor.

Nächster Schritt: Die eigentliche Bewegungsmathematik der KI
(Annäherung, Ausweichen, Kreisen und Flucht), danach die
zeitliche Verteilung der Fernsprünge.

## PR #273 – Bewegungsmathematik: Annähern, Ausweichen und Flucht

Der Modus CHASE ist kein einfacher Verfolgungsalgorithmus.
Er enthält eine Entscheidung anhand des gelieferten Abstands
zur angenommenen Spielerposition, der Waffengefahr und bei
Nahkämpfern des Feuertimers. Der gewöhnliche Schussroboter
hält einen Bereich zwischen D und 2D an, statt stets direkt
auf den Spieler zuzufliegen. D setzt sich aus dem
schwierigkeitsabhängigen Ressourcenwert circle_distance,
der Spielergröße und (Objektindex mod 16)/2 zusammen.
Die Distanzverschiebung beträgt folglich 0 bis 7,5 Einheiten.
Bei Nahkämpfern fehlt sie (AI.C:3090–3098).

![Kampfabstandsbereiche der Schussroboter](figures/d1-robot-distance-bands.svg)

Innerhalb von D erfolgt Rückzug, ab D bis ausschließlich 2D
die sogenannte Kreisbewegung, ab 2D Annäherung. Der
Nahkämpfer (attack_type=1) zieht sich bei Abstand <30
und next_fire > firing_wait/4 oder bei tot markiertem
Spieler zurück bzw. kreist; im anderen Fall nähert er sich.
Bei gleichverteiltem 15-Bit-Zufallswert wären 8.192 von
32.768 Werten Kreisbewegung und 24.576 Rückzug mit
seitlichem Zusatz. Das sind 25/75 % der bedingten Ziehungen,
keine garantierten Zeitanteile. Im normalen Distanzzweig
ist dazu kein Zufallswert erforderlich.

Die bereits in PR #263 untersuchte Waffengefahr hat
Vorrang: Bei passender Slot-/Signaturidentität kehrt die
relative Bewegungsroutine sogar dann zurück, wenn sie
den Laser nicht als auf den Roboter zukommend einstuft.
Der eigentliche Test kombiniert Sichtkegel, Abstand <80
und Richtungsskalarprodukt >7/8 (schnell normalisierte
Vektoren); er prognostiziert keinen Kollisionszeitpunkt.
Bei erfülltem Test wird ai_evaded gesetzt und die
Kreisroutine aufgerufen; selbst evade_speed=0, also kein
Impuls, verhindert diese Flag-Zuweisung nicht.

### Annäherung: schnelle Richtungsanpassung und weiche Begrenzung

Es seien v die Geschwindigkeit, g die (schnell)
normalisierte Zielrichtung, f die Vorwärtsrichtung des
Roboters, Δt das Zeitintervall und d die Schwierigkeit 0..4.
Die Engine berechnet zunächst den Dot-Wert zwischen
schnell normalisierter **Geschwindigkeit und eigener
Vorwärtsrichtung**, nicht zwischen Geschwindigkeit und g.
Bei Dot <3/4 halbiert sie v und addiert 32 Δt · g;
ansonsten addiert sie 16(d+5) Δt · g. Die zweite Formel
entspricht 80 bis 144 Beschleunigungseinheiten (idealisiert;
im tatsächlichen C-Code wird nach fixmul nochmals ganzzahlig
multipliziert/dividiert). Gleichheit gehört zum zweiten Zweig.
Der Dot-Wert ist wegen der schnellen Norm keine exakte
Winkelmessung: Die isolierten Rohwerte 49153, 49152 und
49151 demonstrieren die strikte Schwelle.

Die im vorherigen Forschungsbericht besprochene
Geschwindigkeitsbegrenzung ist auch hier **kein echtes
Maximum**: Wird die schnelle Norm nach der Änderung größer
als max_speed, werden alle drei Komponenten einmal mit 3/4
multipliziert. Die Geschwindigkeit kann danach weiterhin
zu hoch sein. Bei Nahkämpfern verdoppelt die Annäherung
lediglich die Schwelle; im Rückzug bzw. Kreisen bleibt die
einfache Schwelle bestehen. Beispiel Rückzug, v=−40
in X-Richtung, max_speed=10, F=1092: Die resultierende
Geschwindigkeit ist nach der Reduktion immer noch ungefähr
−30,2 Einheiten/s. Physik, Reibung und Kollision folgen
separat; der Controller allein ist noch keine Flugbahn.

### Das vermeintliche Kreisen

Die eigentliche Eleganz (und Eigenart) besteht darin,
dass die Programmierer vier feste 90°-Rotationen in
Weltachsen benutzen, statt in jedem Aufruf einen
Tangentialvektor zu konstruieren.

| Phase | Rotation Rg bei g=(x,y,z) | Skalarprodukt g·Rg |
|---|---|---|
| 0 | (z,y,−x) | y² |
| 1 | (−z,y,x) | y² |
| 2 | (−y,x,z) | z² |
| 3 | (y,−x,z) | z² |

Die Beträge bleiben erhalten; die gekreuzten Terme im
Skalarprodukt heben sich auf. In idealer Rechnung ist
der neue Impuls 32 Δt · Rg. Er ist nur dann tangential,
wenn die unveränderte Achsenkomponente null ist. Sonst
hat er sogar eine Komponente **zum Spieler hin**. Beispiel
g=(0,6; 0,8; 0), Phase 0: 64 % des Einheitsimpulses
liegen in Zielrichtung. Liegt g genau auf der Y-Achse,
ist Rg in beiden Y-Rotationen sogar mit g identisch.
Die folgende Skizze erklärt diesen geometrischen Umstand;
sie behauptet keine tatsächliche Kreisbahn.

![Weltachsenrotation und radialer Beschleunigungsanteil](figures/d1-robot-circle-projection.svg)

Beim Ausweichen vor einem Laser kann der Impuls zusätzlich
skaliert werden: fast_flag=0 überspringt die Routine,
−1 ist die normale Bewegung, positive Werte ermöglichen
eine Verstärkung bei ausreichendem Dot zur Zielrichtung.
Der Faktor ist fast_flag + clamp(Schild/Stärke,0,1).
Ein geschwächter Roboter erhält also immer noch den
fast_flag-Anteil. Und bei fehlendem Boost wird die
normale Bewegung trotzdem ausgeführt – der Kommentar
verspricht mehr als der Kontrollfluss garantiert.

**KI-07 – historischer Logikfehler (Tarnungsbit):**
Die Boost-Bedingung in AI.C:1518 fragt das Tarnungsbit
0x0800 (2048) in ConsoleObject->flags ab. OBJECT.H:410
definiert dieses Feld aber als unsigned byte (0..255).
0x0800 kann in diesem Byte niemals gesetzt sein. Die
negierte Abfrage ist immer wahr; die wirkliche Tarnung
liegt im separaten Spieler-Powerup-Flagfeld (PLAYER.H:192,
218). Alle 256 möglichen Objektflagbytes, zwei unabhängige
Spieler-Tarnzustände und fünf Schildwerte wurden geprüft.
Die Originalroutine benutzt den übergebenen Spielerzustand
nicht. Dieser konkrete historisch nachgewiesene
Bit-/Feldfehler bedeutet nicht, dass Tarnung generell
wirkungslos ist: Wahrnehmung, geglaubte Spielerposition
und vorherige KI-Entscheidungen bleiben getrennt.

### Rückzug und zeitliche Phasen

Der Rückzug subtrahiert 16 Δt · g von v. Bei Nahkämpfern
addiert die Routine zusätzlich 32 Δt mal eine der vier
**lokalen** Orientierungsrichtungen +u, −u, +r, −r.
Im Gegensatz zur normalen Kreisroutine werden hier also
die Roboterachsen verwendet. Auch diese müssen nicht
senkrecht zur Richtung g stehen.

**KI-08 – historische Portabilitätsschwäche:** In zwei
Rückzugsfällen steht im Original die linke Verschiebung
eines negativen FrameTime-Werts (AI.C:1562,1564).
Diese hat für positives FrameTime im modernen C keine
definierte Semantik. Im isolierten Test werden beide
Ausdrücke ausdrücklich durch die Negation der
darstellbaren positiven Verschiebung ersetzt, um die
historische Zweierkomplement-Arithmetik zu modellieren.
Kein Nachweis einer falschen DOS-Ausgabe oder Portfehler.

Die Kreis-Phasenwahl berechnet aus dem rohen
FrameTime-Wert F zunächst k zwischen 0 und 3:
Bei F < Q/16 gilt k=3; ab Q/16 k=2, ab Q/8 k=1 und
ab Q/4 k=0 (Q=65536). Für nichtüberlaufende, nichtnegative
Zählerstände t und Objektindex n ist die Phase

    floor((t + 13(k+1)n) / (16 · 2^k)) mod 4.

Der Zähler t ist FrameCount, historisch ein Renderzähler.
Die Phase bleibt 16·2^k Zählerinkremente bestehen.
Beim Rückzug mit seitlichem Zusatz sind es 32 Inkremente
je Phase, mit einem XOR-abhängig vom Slot vertauschten
Phasenlabel. Bei einem Renderzähler-Inkrement pro
Controllerbesuch ergeben sich folgende Modellwerte:

| Frequenz | Dauer einer Kreisphase (k=3) | Dauer einer Rückzugsphase |
|---:|---:|---:|
| 30 Hz | 4,267 s | 1,067 s |
| 60 Hz | 2,133 s | 0,533 s |
| 120 Hz | 1,067 s | 0,267 s |

Die Anpassung der Phasenbreite sättigt bei k=3.
Hinzu kommt die Halbierung der Geschwindigkeit
pro Aufruf bei schlecht ausgerichteter Annäherung.
Bei konstant vorgegebener Orientierung Z, Zielrichtung X,
Startgeschwindigkeit 8Y ohne Physik und großer
Geschwindigkeitsschwelle, bleibt der Dot stets null.
Nach identischer roher Gesamtzeit Q sind bei
30/60/120 Aufrufen die X-Geschwindigkeiten
139.776 / 69.888 / 34.944 Rohwerte
(≈2,133 / 1,066 / 0,533 Einheiten/s);
Y und Z sind jeweils null. Dies sind kontrollierte
Fragment-Zeugen, keine Spielbeobachtung. Die Abhängigkeit
von Aufruffrequenz und Renderzähler ist damit
nachgewiesen; tatsächliche DOS-/Port-Besuche und
Spielphysik müssen separat untersucht werden.

### Prüfungen und Quellen

| Prüfung | Resultat |
|---|---:|
| Gepinnte Quellblobs / Arbeitsdateien | 8 korrekt |
| Bewegungs-Kernel / Phasenwahl | 6.480 / 24.576 bestanden |
| Entscheidungen ohne/mit Waffengefahr | 288 / 1.536 bestanden |
| Distanzradius / Tarnbit und Schildfaktor | 700 / 2.560 bestanden |
| Gleiche Rohzeit, unterschiedliche Besuchszahlen | 210 Aufrufe korrekt |
| Norm-/Projektionsidentitäten | 16/16 |

Die originalen Fragmente wurden aus dem gepinnten Checkout
extrahiert und unter C89 mit UBSan sowie einem unabhängigen
Python-Rohwertmodell geprüft; es sind kontrollierte
Datensatz-/Arithmetik-/Zufallswert-Stubs, nicht die
historische VECMAT-Assembly oder vollständige Simulation.
Kein neuer Spielstand, Originalspiel- oder Port-Lauf.
Keine Produktionscode- oder Validatoränderung.

[PR #273](https://github.com/ixylon88/DescentMaster-Revival/pull/273),
[technischer Vertrag](../file-formats/D1_ROBOT_RELATIVE_MOVEMENT.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-relative-robot-movement).
Gepinnte [AI.C:1404–1689](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1404-L1689),
[VECMAT.ASM:428–463](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L428-L463),
[GAME.H:207–210](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.H#L207-L210).
KI-07 und KI-08 sind getrennt von den vorherigen KI-01 bis
KI-06; die Zeitabhängigkeit und Weltachsenrotation sind
dokumentierte Originalsemantik, keine ohne weitere Evidenz
behauptete Fehlabsicht. Für Descent-Win64 sind die
historische KI-Prüfung [#156](https://github.com/ixylon88/Descent-Win64/issues/156)
und die Timing-Prüfung [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
die getrennten Anknüpfungspunkte. Python 3.12.16, GCC 14.2.0.
Zwei eigenständig erstellte SVGs.

Nächster Schritt: Die Fernsprung-Wahrscheinlichkeit der
Pfadbewegung mit exakten Festkommaschwellen, RNG-Bereich
und tatsächlicher Zeit-/Besuchsabhängigkeit untersuchen.

## PR #274 – Fernsprünge, Zufallswahrscheinlichkeit und zwei unterschiedliche Uhren

Die Pfadverfolgung benutzt für entfernte Roboter eine diskrete
Positionsänderung anstelle der nahen Bewegungsberechnung.
Der Fernzweig wird nur nach den früheren Pfadprüfungen, bei
Spieler-/Viewer-Abstand strikt über 200 Einheiten und ohne
GM_MULTI ausgewählt. Der Abstand zum Pfadziel wird mit
der Quick-Norm bestimmt. Sei Q=65.536, F=FrameTime,
M die ressourcenabhängige Maximalgeschwindigkeit,
D der Zielabstand (jeweils 16.16-Rohwerte). Für D<2Q
oder T=fixmul(F,M/2)>=D erfolgt der Helferaufruf ohne
Zufallswert. Andernfalls gilt q=fixdiv(T,D)=floor(QT/D)
und der Vergleich ist (r >> 1)<q.

### KI-09 – Fehler in der Wahrscheinlichkeitsdomäne

GAME.C dokumentiert die historische Annahme eines
15-Bit-Zufallswerts r=0…32.767. Durch die Rechtsverschiebung
sind nur 16.384 verschiedene Vergleichswerte erreichbar,
jeweils mit zwei Urbildern. Exakt 2 min(q,16.384)
der 32.768 möglichen Eingabewerte erfüllen den Vergleich.
Bei Gleichverteilung folgt die bedingte Wahrscheinlichkeit
p=min(1,4q/Q). Bis zur Sättigung ist sie viermal so groß
wie der bereits quantisierte Streckenanteil q/Q.
Bereits ab q=16.384 (25 Prozent) erfolgt jeder Helferaufruf,
aber der Zufallswert wird weiterhin verbraucht; auch q=0
verbraucht einen Wert. Das ist eine Fehlskalierung gegenüber
dem berechneten Verhältnis, kein Beleg für die Intention
der Programmierer oder eine spezifische Korrekturpolitik.

![Fernsprung-Wahrscheinlichkeit](figures/d1-far-jump-probability.svg)

Der Helferaufruf garantiert keine tatsächliche Verschiebung:
Zunächst wird der Pfadcursor fortgeschaltet; an einer
Stationsgrenze kann eine Pfadneuberechnung ohne Sprung
folgen. Sonst wird die Zielposition direkt zugewiesen,
das Segment gesucht und gegebenenfalls umgehängt.
Bei erfolgloser Suche erfolgt die Rücksetzung auf die
Mitte des bisherigen Segments. Im Release-Zweig findet
hier keine Wegkollisionsprüfung statt; Geschwindigkeit
wird durch den Helfer nicht geändert. AIM_HIDE wird
nach diesem Fernzweig auch ohne Helferaufruf zu AIM_STILL,
sofern der Modus noch AIM_HIDE ist. Die vorangehende
gültige Cursor-/Poolzuordnung aus PR #271 bleibt Voraussetzung.

### Zeitabhängigkeit – FrameTime versus KI-Besuchszeit

Die bekannte Zeitaufteilung aus der Zustandsübergangsforschung
wird nun mit der Sprungwahrscheinlichkeit verbunden:
SKIP_AI_COUNT kann bereits die Timeraddition verhindern.
Bei erreichter Timeraktualisierung addiert die Engine F
nur solange der alte Wert S=time_since_processed <256Q ist.
Für niedrige Awareness gelten, abhängig von Distanz und
Stationsrückkehr, strikte Schwellen von 0,5, 1 oder 2 Sekunden.
Die äußere KI-Distanz B (gegebenenfalls zur vermuteten
Spielerposition) ist nicht zwingend der Spieler-/Viewer-Abstand
P des Pfadfolgers. Bei erreichtem Rumpf wird S durch
-trunc((Objektslot & 3)*F/2) ersetzt. Negative Phasenwerte
sind somit legitime gespeicherte Werte. Der Fernzweig
benutzt trotzdem aktuelles F statt des angesammelten S.

Bei konstantem F>0, Slotrest k und aktiver Zeitschwelle W
sind nach diesem Reset m=floor((W+floor(kF/2))/F)+1
erreichte Tick-Additionen erforderlich; ohne Ausdünnung m=1.
Unter unabhängigen gleichverteilten Draws, festen Eingaben
und unverändertem Ziel bis zum ersten Helferaufruf
beträgt dessen erwartete Wartezeit mF/(Qp) Sekunden.

Beispiel: M=20Q, D=10Q, k=0, konstantes F=floor(Q/Hz),
niedrige Awareness, kein Stationsrückweg, B=P fest,
keine früheren Returns. Hier q=F exakt.

| Nominelle Hz | p pro erreichter Prüfung | ohne Ausdünnung | 200<B<=250 | B>250 |
|---:|---:|---:|---:|---:|
| 30 | 13,330078 % | 0,25 s | 7,75 s | 15,25 s |
| 60 | 6,665039 % | 0,25 s | 15,25 s | 30,25 s |
| 120 | 3,332520 % | 0,25 s | 30,25 s | 60,25 s |

![Erwartungswerte bei zwei unterschiedlichen Uhren](figures/d1-far-jump-cadence.svg)

Selbst ohne Zeitausdünnung ist die Wahrscheinlichkeit
mindestens eines Helferaufrufs im gleichen Zeitintervall
nicht exakt invariant: Sie beträgt 1-prod(1-p_i).
Für dieselben M,D und insgesamt 4.096 Rohzeit-Einheiten
(1/16 s) ergeben 1/2/4/8 gleichlange Besuche
0,25 / 0,234375 / 0,227523804 / 0,224300120.
Dies sind bedingte Modellrechnungen, keine gemessenen
DOS-/Port-Wartezeiten oder tatsächlichen Sprungweiten.
Die Besuchs- und Renderabhängigkeit ist getrennt von
KI-09 als Originalsemantik dokumentiert; nicht stillschweigend
im Originalmodus korrigieren. Für den Editor weder
historischen RNG-Zustand noch nächste Bewegungsbahn
aus dem Snapshot ableiten.

### Reproduktion und Anknüpfungspunkte

| Prüfung | Resultat |
|---|---:|
| Gepinnte Quellblobs / Arbeitsdateien | 8 korrekt |
| Distanz-/Modus-/Draw-Grenzen | 19.200 bestanden |
| Rohwertarithmetik / T=D | 10.000 / 6 bestanden |
| Schwellenkanten (alle 65.536 q-Werte) | 163.838 bestanden |
| Vollständiger Draw-Bereich an zehn Schwellen | 327.680 bestanden |
| Tatsächliches Move-Helferfragment | 48 bestanden |
| Erreichte Clock-/Gate-/Reset-Fälle | 18.000 bestanden |
| Aufeinanderfolgende Besuche in 96 Zeitplänen | 4.314 bestanden |

Python 3.12.16, GCC 14.2.0, C89/UBSan, unabhängiges
Python-Rohwertmodell. Originalfragmente werden privat
aus dem gepinnten Checkout extrahiert; feste Arithmetik,
Zufallswerte, Geometriesuche und Neuberechnung sind
kontrollierte Stubs. Keine Messung der historischen CRT
oder vollständige Engine-Simulation; keine Originaldaten,
Spielstandtests, Produktionscode- oder Validatoränderung.
Beide neu erstellten SVGs gerendert und visuell geprüft.

[PR #274](https://github.com/ixylon88/DescentMaster-Revival/pull/274),
[technischer Vertrag](../file-formats/D1_ROBOT_FAR_JUMPS.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-far-path-jump-probability).
[AIPATH.C:765–912](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L765-L912),
[AI.C:3021–3046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3021-L3046),
[GAME.C:2161–2166](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2161-L2166).
Descent-Win64: [#156](https://github.com/ixylon88/Descent-Win64/issues/156)
für KI-09, [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
für das Verhältnis von Render-, Simulations- und KI-Aufrufen.

Nächste vorgeschlagene größere KI-Forschungspakete (kein
fester PR-Plan): Pfaderzeugung, Türen und Wiederholungslogik;
Spezial-KI (Brain/Bosse); Robotererzeugung/Matcens;
abschließende Konsistenzprüfung der Befunde für den
Snapshot-Vertrag. Weitere Editor-Meilensteine und
produktive Schreibfreigabe bleiben davon getrennt
(siehe Haupt-README).

## PR #275 – Pfaderzeugung, Türen und Rückkopplung aus der Physik

### Breitensuche statt geometrischer kürzester Weg

Die Engine behandelt die Segmente als Graph: Jede der sechs
Seiten hat einen möglichen Nachbarn. Ein Übergang ist zulässig,
wenn WID_FLY_FLAG gesetzt ist oder das Objekt die Tür nach
der zusätzlichen Planungsprüfung öffnen kann. Ein FIFO speichert
Eltern-/Kind-Paare und die Anzahl der Segmentübergänge.
Der Start wird als besucht markiert, jede neue Entdeckung
bekommt einen Elternknoten. Anschließend wird die Kette rückwärts
verfolgt und die Punktliste umgedreht. Damit sind die Elternwege
nach Kantenanzahl kürzeste Wege, nicht nach geometrischer
Länge, Türwartezeit oder Kollisionsfreiheit. Der erste Punkt
ist die Segmentmitte, nicht die Position des Roboters.
Tiefe d bedeutet d+1 Mittelpunkte. Anders als der Kommentar
behauptet, bedeutet max_depth=-1 die feste Standardgrenze 30.
end_seg=-2 sucht ohne konkretes Ziel; bei nicht erreichbarem
Ziel und nichtleerer Queue wird der zuletzt entdeckte Knoten
als Ersatzziel gewählt, nicht der räumlich nächste.

Fliehende Roboter erzwingen Zufallsreihenfolge und überschreiben
avoid_seg mit dem tatsächlichen Spielersegment. Ein zu meidendes
Segment wird als besucht markiert, außer es ist Start oder
angefordertes Ziel. Zufallssuche verwendet einmalig sechs Draws
für eine Seitenpermutation, die in allen expandierten Segmenten
gleich bleibt. Sie vertauscht für i=0…5 die Position i mit
j=floor(6r/32768). Das ist kein Fisher-Yates-Algorithmus:
Alle 720 Permutationen sind möglich, aber unter unabhängigen
gleichverteilten 15-Bit-Werten liegt die Wahrscheinlichkeit
je Permutation zwischen 0,0685871 und 0,3407914 Prozent,
statt einheitlich 0,1388889 Prozent. Die Identität erhält
0,1628944 Prozent. Die exakten gewichteten 6^6 Möglichkeiten
und Rohwertgrenzen sind reproduziert. Das ist eine Eigenschaft
der Auswahl, kein Beweis, dass Gleichverteilung beabsichtigt
war oder die historische CRT unabhängige Draws erzeugt.

### Drei getrennte historische Fehlerbefunde

| ID | Klassifikation | Befund |
|---|---|---|
| KI-10 | Ungeschützter Queue-Zugriff | Gleicher Start/Ziel oder kein zulässiger Nachbar: Zugriff auf Queue[-1], noch vor einer negativen Indexprüfung. |
| KI-11 | Fehlende Wall-Sentinelprüfung | ConsoleObject-Zweig der Türplanung liest Walls[-1], wenn die Seite keinen Wall-Datensatz hat. Der Spieler-Pfaderzeuger ist EDITOR-Code; kein nachgewiesener Retail-KI-Absturz. |
| KI-12 | Zielüberschreibung | Erreichen der Tiefengrenze kann das bereits entdeckte, sogar nähere angeforderte Ziel ersetzen. |

KI-12 ist besonders anschaulich: Start 0 hat Nachbarn 1
und Ziel 2; 1 hat zusätzlich Nachbarn 3. Bei Tiefengrenze 2
steht Ziel 2 bereits in der Queue, wenn die Expansion von 1
den Knoten 3 entdeckt. Die Zielvariable wird 3; der Sprung
zur Schleifenmarke startet die Expansion desselben Knotens
erneut (kein unmittelbarer Abbruch). Weitere Entdeckungen
auf der Grenztiefe können das Ziel erneut ersetzen.
Die Rückgabe lautet 0→1→3 mit Erfolgscode 0. Bei Grenze 3
lautet sie erwartungsgemäß 0→2. Die bewusst vorgesehenen
Teilpfade bei unerreichbarem Ziel sind davon zu unterscheiden.

![Überschriebenes Ziel trotz Breitensuche](figures/d1-path-depth-fallback.svg)

KI-10 und KI-11 wurden in vier getrennten Prozessen
mit UBSan als Index -1 nachgewiesen (zwei Queue-Fälle,
direkter Console-Helfer und vollständiger Console-Pfadaufruf).
Keine Aussage über das zufällige Ergebnis eines ungeschützten
historischen Speicherzugriffs. KI-12 ist durch die tatsächlich
extrahierte Pfadroutine bestätigt. Keine Behauptung, dass
Descent-Win64 diese Fehler derzeit besitzt.

### Zusätzliche Pfadpunkte

Das Safety-Flag fügt zu d+1 Mittelpunkten d Übergangspunkte
hinzu. A ist die Mitte des Quellsegments, C die Seitenmitte.
Der Rohwert des zusätzlichen Punktes P ist komponentenweise
C−trunc((A−C)/16). P liegt in der idealisierten Geometrie
ein kleines Stück hinter C und erhält bereits das Zielsegment.
Damit entstehen 2d+1 Punkte; doppelte Segmentnummern sind
legitim. Dies knüpft an die echten Rückspeicherungsbefunde
in PR #195 an. Das Flag garantiert aber weder einen freien
Schiffsradius noch eine FVI-Kollisionsprüfung. Die Tests dieses
Schritts verwenden synthetische Mittelpunkte.

![Mittelpunkte und zusätzlicher Übergangspunkt](figures/d1-path-safety-points.svg)

Die Platzprüfung erfolgt erst nach dem Schreiben von n
Basispunkten und prüft offset+2n+2>2500. Bei Überschreitung
wird ein globaler Pfadreset ausgelöst und -1 zurückgegeben.
Die generischen, Spielerziel- und Stations-Wrapper ignorieren
den Rückgabestatus; der Zufallspfad-Wrapper wiederholt bei -1
mit reduzierter Tiefe und nominell freier Vermeidung (Flucht
überschreibt diese erneut). Die früheren Pool-/Cursorbefunde
KI-05/06 bleiben eigenständig. Keine vollständige Simulation
der Wrapper und des globalen Allocators in diesem Schritt.

### Türen: geplant, durchfliegbar, tatsächlich geöffnet

| Situation | Planbar für gewöhnlichen Roboter | Planbar für Brain/Fluchtroboter |
|---|---|---|
| Freier Übergang, Illusionswand, zerstörte sprengbare Wand | Ja | Ja |
| Tür mit OPENED-Bit | Ja | Ja |
| Noch nicht durchfliegbare Tür, unverschlossen, KEY_NONE=1 | Nein | Ja |
| Noch nicht durchfliegbare Tür, verschlossen oder Schlüssel erforderlich | Nein | Nein |

Die physikalische Durchfliegbarkeit gilt unabhängig von der
zusätzlichen Planungsberechtigung. Bei letzteren Türen
dürfen Brain (ID 7) und AIB_RUN_FROM auch eine noch nicht
durchfliegbare Tür als Pfadkante verwenden. Der eigentliche
Türöffner in der Roboter-Wand-Kollision prüft zusätzlich
exakt den Zustand CLOSED. Es genügt nicht, dass die Tür
in der Pfadsuche als zu öffnen gilt. Der lokale Türscan prüft
CLOSED ebenfalls und nimmt die erste zulässige Seite in
0…5; Brain nutzt sie als GOALSIDE. Erst Kollision und
Türanimation machen den Übergang tatsächlich durchfliegbar.
Die Spieler-Ausnahme in der historischen Planung prüft
Schlüssel und Schloss nicht und enthält KI-11.
Der Name create_n_segment_path_to_door ist irreführend:
Die Funktion ruft lediglich create_n_segment_path auf.
Sie sucht nicht zielgerichtet nach einer Tür. Spezialsteuerung
und Animation sind vom allgemeinen Pfadvertrag zu trennen.

### Wiederholungen und die dritte Uhr

Die Physik zählt Bewegungspässe mit nichtverschwindendem
Versatz, zählt eine Proximity-Waffen-Kollision wieder ab
und schreibt bei CT_AI und count>0 den Wert count−1 in
retry_count (keine Addition; bei count=0 bleibt der alte
Wert). Die KI des überlebenden Objekts läuft vor seiner
Physik; das Feedback kann somit erst bei einem späteren
erreichten KI-Aufruf konsumiert werden.

Für R=retry_count, C=consecutive_retries gilt im erreichten
Singleplayer-Zweig bei R≠0: C'=C+R, R'=0. Wenn C'>3,
wird die modusspezifische Wiederherstellung aufgerufen und
C'=0 gesetzt. Bei R=0 oder Multiplayer wird C halbiert
(ganzzahlige Division), ohne R zu verbrauchen. Geprüft sind
reguläre Rohwerte 0…3; beide Felder sind signed byte.
Die innere Multiplayer-Prüfung bei FOLLOW_PATH ist unerreichbar
(schon in #270 dokumentiert).

| Modus | Maßnahme ab C'>3 |
|---|---|
| CHASE | Spielerpfad, Tiefe 4+agitation/8+difficulty |
| STILL | Pfad fortsetzen, außer STILL/STATION-Verhalten |
| FOLLOW_PATH | Pfad fortsetzen |
| RUN_FROM | Zur Segmentmitte, Geschwindigkeit null, Zufallspfad Tiefe 5, Fluchtmodus wiederherstellen |
| HIDE | Zur Mitte, Geschwindigkeit null, bei agitation>50−4*difficulty Spielerpfad, sonst Zufallspfad Tiefe 5 |
| OPEN_DOOR | Türpfad-Wrapper (Zufallspfad Tiefe 5) |
| Andere Release-Modi | Keine Maßnahme, Zähler trotzdem null |

**FPS-Bezug:** Der Retry-Block steht vor der späteren
distanzabhängigen KI-Zeitscheibe aus #274; frühere Returns
können ihn dennoch umgehen. Ohne neue Retries gilt
3→1→0 in genau zwei erreichten Aufrufen, nicht in zwei
Sekunden. Wenn jedes Simulations-Tick den Block erreicht,
entsprechen 30/60/120 Hz etwa 66,7/33,3/16,7 ms.
Das sind bedingte Modellzeiten, keine DOS-Messungen und
keine Gleichsetzung von Render-FPS, Physikticks und
erreichten KI-Aufrufen. Die alte Zahl wird bei count=0
nicht überschrieben; auch das zählt für die zeitliche Analyse.

attempt_to_resume_path geht einen Index gegen PATH_DIR
zurück, falls dieser innerhalb des Pfades liegt; sonst Zentrum
ansteuern und Stationspfad Tiefe 15 anfordern, auch bei
Nicht-Stationsverhalten. Bei STATION setzt zuvor ein
Zufallstest r>8192 mit 24.575 von 32.768 möglichen Draws
(~74,997 % bei Gleichverteilung) die Heimat auf das aktuelle
Segment und den Modus auf STILL. Ein folgender Pfadaufbau
kann den Modus erneut ändern. Gespeicherte Heimatpositionen
dürfen sich also im Spiel ändern.

### Quellen, Prüfungen und Snapshot-Folgen

| Prüfung | Resultat |
|---|---:|
| Gepinnte Quellblobs / Arbeitsdateien | 15 korrekt |
| Wand-/Türprädikate | 207.360 bestanden |
| Integrierte BFS-Türfälle / erster Türindex | 96 / 1 bestanden |
| Shuffle-Spuren / obere Bucketkanten | 46.656 / 36 bestanden |
| Reziproke Graphen / explizite Grenzfälle | 5.932 / 7 bestanden |
| Erreichte Retry-Dispatches / Physikfeedback | 115.200 / 40 bestanden |
| Resume-Grenzen / Stationsdraws | 96 / 32.768 bestanden |
| Isolierte erwartete Sanitizer-Fehler | 4/4 bestätigt |

68 Fälle mit leerer Queue wurden aus den regulären
Graphvergleichen ausgeschlossen und gesondert durch die
expliziten UB-Zeugen abgedeckt. Python 3.12.16, GCC 14.2.0,
C89/UBSan/bounds; temporär extrahierte Fragmente,
unabhängiges Python-Modell und gewichtete Shuffle-Zählung.
Synthetische Daten, kontrollierte Stubs für Transparenz,
Geometrie, Türöffnung, Reset, Bewegung und Neuberechnung.
Keine neue Originalspiel-/Port-Ausführung, keine privaten
Spielstände, keine produktive Validatoränderung.
Beide SVGs gerendert und visuell geprüft.

Ein gespeicherter Pfad ist ein historischer Plan, keine
Garantie, dass Türen jetzt offen sind, das Ziel erreicht wird
oder die Station ihre anfängliche Heimatposition behält.
Ressourcenreferenzen und Pfadbesitz müssen gültig sein;
eine inzwischen geschlossene Tür ist für sich allein kein
Korruptionsbeleg. Keine Wiederherstellung der RNG-Historie.

[PR #275](https://github.com/ixylon88/DescentMaster-Revival/pull/275),
[technischer Vertrag](../file-formats/D1_PATH_CONSTRUCTION.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-path-construction-and-door-policy).
[AIPATH.C:247–446](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L247-L446),
[AI.C:1983–2034](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1983-L2034),
[WALL.C:203–260](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L203-L260),
[COLLIDE.C:479–492](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L479-L492),
[AI.C:2835–2887](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2835-L2887),
[PHYSICS.C:1018–1025](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L1018-L1025).
Win64 [#156](https://github.com/ixylon88/Descent-Win64/issues/156)
für KI-10–12 und [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
für Retry-Besuchszeit; keine Änderung am Port.

Nächster Schritt: Spezial-KI (Brain und Bosse); danach
Robotererzeugung/Matcens und abschließende Konsistenzprüfung
für den vereinbarten Snapshot-Vertrag.

## PR #276 – Spezial-KI: Brain, Boss-Teleport, Tarnung und Tod

Nach der allgemeinen Pfaderzeugung werden jetzt die besonderen
KI-Zweige der Registered-Version betrachtet. Die Spezialfälle
sind keine unabhängigen neuen Instanzen einer KI: Sie greifen in
denselben Objekt-, Timer- und Levelzustand ein.

### Brain und Boss-Dispatch

Der Brain ist durch Roboter-ID 7 identifiziert, die Bosse dagegen
durch das Ressourcenfeld `boss_flag` (0 gewöhnlich, 1 Boss,
2 Superboss). Beide Boss-Typen setzen FLIN auf FIRE. Der normale
Boss teilt die Distanz vor seinem Aufruf durch vier und
multipliziert sie anschließend wieder mit vier; dabei können bis
zu drei Rohwerteinheiten verloren gehen. Der Superboss erhält
separat Distanz/4 und Sichtbarkeit. Bei getarntem Spieler nimmt
dieser Zweig die tatsächliche Spielerdistanz, setzt aber die
Sichtbarkeit auf null. Die interne strikte Gate-Grenze von 150
Einheiten entspricht deshalb an dieser Aufrufstelle 600
Quick-Distance-Einheiten; Sichtbarkeit bzw. Mehrspielerbetrieb
können die Distanzbedingung überstimmen.

Wichtig für die Zeitachse: Die Sonderroutine der Bosse liegt
**vor** der späteren distanzabhängigen Besuchsdrosselung, die
Brain-Sonderroutine **danach**. Frühere Rücksprünge können
beide verhindern.

| Situation des Brain | Sonderaktion |
|---|---|
| Spieler im gleichen Segment | Autorität 97 anfordern, Sichtbarkeit bestimmen, vom Spieler wegbewegen. |
| Anderes Segment, nicht STILL, zulässige geschlossene Tür vorhanden | Erste zulässige Seite als GOALSIDE, Modus OPEN_DOOR. |
| Anderes Segment, nicht STILL, keine Tür, nicht FOLLOW_PATH | Autorität 50, Zufallspfad der Tiefe 8 + Schwierigkeit. |
| FOLLOW_PATH, keine Tür im anderen Segment | Pfad weiterverfolgen. |
| STILL, anderes Segment, Sichtbarkeit ungleich null | Autorität 50 und Zufallspfad; kein vorheriger lokaler Türscan. |

Auch partielle Sichtbarkeit (1) genügt. Nach erfolgreicher
Sonderbehandlung folgt weiterhin der allgemeine Modus-Dispatch;
verweigerte Autorität beendet dagegen die gesamte KI-Visite.
OPEN_DOOR (Autorität 62) steuert zum Seitenmittelpunkt, öffnet
aber nicht selbst die Tür: Diese Rückkopplung erfolgt über die
Kollisionslogik aus PR #275.

### Kandidatenlisten und tatsächliche Teleportposition

Bei Levelinitialisierung werden zwei Listen aus demselben
Segmentgraphen erzeugt: Teleport (mit Größenprüfung) und
Roboter-Gating (ohne Größenprüfung). Die Suche folgt ausschließlich
flyable-Verbindungen. Ein Segment, in das der Boss nicht passt,
bleibt dabei ein zulässiger Suchzwischenknoten. Der Start wird
unbedingt eingetragen. Für andere Teleportkandidaten wird
vorübergehend 75 % des eigentlichen Radius geprüft: einmal
der Mittelpunkt und bis zu acht Mittelpunkte zwischen
Segmentzentrum und Ecke; die ursprüngliche Position, Größe
und Segmentzuordnung werden danach wiederhergestellt.

Drei historische Befunde werden ausdrücklich getrennt klassifiziert:

| ID | Befund | Klassifikation |
|---|---|---|
| KI-13 | Der bereits in Liste und Queue eingetragene Start ist nicht als besucht markiert. Er kann über eine Rückkante erneut eingetragen werden. | Doppelte Entdeckung / verzerrte Verteilung. |
| KI-14 | Am Limit von 100 Einträgen wird tail=head gesetzt, aber die Seitenschleife läuft weiter. Ein zweites zulässiges Kind kann Eintrag 101 schreiben. | Logische Kapazitätsüberschreitung. |
| KI-15 | Die Liste akzeptiert reduzierte Größe und außermittige Position; der Teleport benutzt dagegen den vollen Radius und den Mittelpunkt ohne erneute Wand- oder Belegungsprüfung. | Inkonsistenter Vertrag zwischen Prüfung und Platzierung. |

Der synthetische Graph 0–1–2 zeigt dies besonders anschaulich:
Segment 1 passt nicht, Segment 2 passt im Modell am
Zwischenpunkt; die Teleportliste lautet **[0, 0, 2]**.
Bei gleichverteilten gelieferten 15-Bit-Zufallswerten erhält
das Startsegment damit ungefähr das doppelte Gewicht eines
einfach eingetragenen Segments. Die Indexabbildung
`floor(r*N/32768)` unterscheidet Bucketgrößen höchstens um eins.
Die tatsächliche CRT-Zufallsfolge ist nicht gemessen.

Für KI-14 zeigt ein begrenztes Modell mit 100 Graphknoten
einen 101. Eintrag. Der Test verwendet bewusst 106 reale
Speicherplätze und Schutzwerte; kein Zugriff außerhalb der
tatsächlichen Testallokation. Die separate Ringqueue-Kapazität
von 256 wurde nicht unter maximaler Frontierlast getestet.
Für KI-15 wurde ein synthetisches Platzprädikat verwendet,
kein realer Level und keine beobachtete Wandkollision.
Der ursprüngliche Fehler ist damit nicht automatisch ein
gegenwärtiger Fehler des Ports.

![Teleportliste und Platzierung](figures/d1-boss-destinations.svg)

Der eigentliche Teleport setzt die Position auf den gewählten
Segmentmittelpunkt, verknüpft das Objekt mit diesem Segment,
setzt Last_teleport_time auf GameTime, richtet den Boss zum
tatsächlichen Spieler aus und setzt next_fire auf null.
Die Geschwindigkeit wird dabei nicht zurückgesetzt.

### Tarnung, Treffer und Superboss-Gating

Standardwerte (16.16; Q=65536): Tarnung 7 s, Pause 10 s,
Teleportintervall 8 s. Zukunftswerte von Last_teleport_time
und Last_gate_time werden auf GameTime begrenzt; das ist
keine allgemeine Reparatur eines Überlaufs.

Beim exakt gesetzten Cloak-Byte 1 liegt das Teleportfenster
zwischen den beiden strikten Grenzen: Seit Beginn müssen
mehr als floor(7Q/3) Rohwerte vergangen sein und bis Ende
ebenso viele verbleiben. Bei Standarddauer entspricht das
den Rohwerten 152918 bis einschließlich 305834.
Gespeicherte abweichende Dauern skalieren diese Randabstände
nicht, weil 7Q/3 konstant im Code steht. Zusätzlich müssen
Teleportintervall und Autorität 98 erfüllt sein. Ist die
Zeitbedingung nicht erfüllt und liegt der Treffermerker vor,
wird dieser gelöscht und Last_teleport_time um ein Viertel
des Intervalls zurückgesetzt. Bei wahrer Zeitbedingung,
aber verweigerter Autorität erfolgt diese Korrektur nicht.
Eine Fernwaffenabgabe kann den Zeitstempel außerdem um
ein halbes Intervall zurücksetzen (Fire-Clock-Untersuchung).
Enttarnung erfolgt strikt nach dem Ende. Im ungetarnten
Zustand löst die abgelaufene Pause oder ein Treffermerker,
mit Autorität 95, die nächste Tarnung aus.

Der Treffermerker wird bereits vor bestimmten Rücksprüngen
der Kollisionsroutine gesetzt. Er beweist für sich keinen
konkreten Schadensereignisverlauf; er wird auch nicht in
jeder Visite gelöscht. Boss_been_hit wird im untersuchten
Quellstand initialisiert, geschrieben und gespeichert, aber
von keiner aktiven Steuerbedingung gelesen.

Der Superboss führt erst die gemeinsame Boss-Routine aus.
Danach entscheiden Master-/Distanz-/Sichtbarkeitsprüfung,
Gate-Uhr und Autorität 99 über den Erzeugungsauftrag.
Der Standard-Gate-Abstand ist 5−d/2 Sekunden (5 bis 3);
der Effekt wird bei mehr als dem halben Intervall angefordert,
die eigentliche Erzeugung bei mehr als dem ganzen.
Die 21 Zufallslistenplätze verteilen sich auf 13 verschiedene
Robotertypen, nicht gleichverteilt über eindeutige Typen.
Bemerkenswert: Nach dem gemeinsamen Aufruf gibt es keine
zusätzliche Boss_dying-Sperre. Der Scheduler kann damit
auch während des Sterbens bzw. noch im terminalen Aufruf
einen Gate-Auftrag prüfen. Das ist zunächst ein historischer
Reihenfolgebefund, kein als Fehler eingestuftes Verhalten.
Die tatsächliche Robotererzeugung, Fehlversuche und Morphing
werden separat untersucht.

### Sterbesequenz und zeitabhängige Zufallsrate

Der Beginn speichert GameTime und setzt Boss_dying; das
Sound-Flag wird hier nicht erneut initialisiert. Drei
berechnete Sinus-/Kosinuswerte für die Drehung werden
anschließend vollständig durch trunc(E/9), trunc(E/5)
und trunc(E/7) ersetzt (E = verstrichene Rohzeit).
Die vorausgehende Festkommaarithmetik läuft trotzdem;
nur darstellbare Zwischenwerte wurden getestet.

Nach strikt mehr als 6Q−0x2ae14 (ca. 3,32 s) wird erstmals
der Todessound angefordert; in genau dieser Visite gibt es
keinen Feuerball-Zufallstest. Früh gilt r < 8F, spät
r < 16F, F = FrameTime als Rohwert, r aus 0..32767.
Nur bei Erfolg wird ein weiterer Draw für die Größe geholt.
Früh wird (Q/2+r2)*8 mit Soundflag 1, spät (Q+r2)*8
mit Soundflag 0 weitergegeben. Erst bei E > 6Q folgen
Reaktorzerstörung (NULL), Explosionsauftrag mit Q/4 und
terminaler Soundauftrag. Das Objekt verliert dabei seine
aktive Steuerung; keine fortgesetzte gewöhnliche KI-Visite.

![Boss-Zeitfenster und Sterbezeit](figures/d1-boss-clock.svg)

Unter der Modellannahme eines erreichten Boss-Aufrufs pro
Tick und gleichverteilter gelieferter 15-Bit-Werte haben die
beiden Tests die Wahrscheinlichkeiten min(1,8F/32768)
und min(1,16F/32768). Abseits der Umschalt- und Endgrenzen
ergibt sich für konstantes F:

| Nominelle Hz | F roh | Frühe Wahrscheinlichkeit | Späte Wahrscheinlichkeit | Frühe Aufträge/s | Späte Aufträge/s |
|---:|---:|---:|---:|---:|---:|
| 30 | 2184 | 53,3203 % | 100 % | 16 | 30,007326 |
| 60 | 1092 | 26,6602 % | 53,3203 % | 16 | 32 |
| 120 | 546 | 13,3301 % | 26,6602 % | 16 | 32 |

Die frühe Rate sättigt unter 16, die späte unter 32
erreichten Aufrufen pro Sekunde. Das ist erneut ein
konkreter Framerate-/Simulationszeit-Zusammenhang:
FrameTime skaliert den Zufallstest, bis die
Wahrscheinlichkeit 1 erreicht. Die angegebenen Raten sind
Erwartungswerte für **Helper-Aufträge**, keine Anzahl
gerenderter Explosionen und keine Spielmessung. Die
Soundstartvisite und terminale Grenze sind ausgeschlossen.
Bei gleichbleibender Simulationsrate sollte ein Port
die Renderfrequenz hiervon trennen.

### Snapshot, Quellen und Prüfung

Der bekannte 52-Byte-Boss-Tail (neun fix, vier int)
enthält weder Kandidatenlisten noch deren Anzahl.
StartNewLevelSub erzeugt die Listen im anfänglichen
Levelzustand, bevor gespeicherte Wände, Objekte und AI
darübergelegt werden. Die spätere Bossposition muss
nicht Mitglied einer aus Snapshot-Wänden abgeleiteten Liste
sein. Auch die gespeicherten Timer müssen nicht den
Defaultwerten entsprechen. Kein neues Validierungsprädikat
und keine produktive Schreibfreigabe.

| Prüfung | Resultat |
|---|---:|
| Gepinnte Quellblobs / Arbeitsdateien | 16 korrekt |
| Brain-Sonderdispatch | 2.880 bestanden |
| Boss-Dispatch | 4.536 bestanden |
| Begrenzte Graphen / explizite Zeugen | 3.000 / 4 bestanden |
| Platzierungs-/Teleportfälle / Indexdraws | 10 / 196.608 bestanden |
| Timer-/Steuerfälle / Todesbeginn | 27.968 / 6 bestanden |
| Exhaustive Feuerball-Draws bei drei Tickgrößen | 196.608 bestanden |

Python 3.12.16, GCC 14.2.0, C89/UBSan/bounds; temporär
extrahierte historische Release-Fragmente mit NETWORK und
expliziten Autoritäts-/Master-Stubs gegen unabhängige
Python-Modelle. Synthetische Graphen und Platzprädikate,
keine tatsächliche Level-27-Geometrie, keine neue private
Spielstandprobe, keine Spiel-, Audio- oder Portausführung.
Beide SVGs gerendert und visuell geprüft.

[PR #276](https://github.com/ixylon88/DescentMaster-Revival/pull/276),
[technischer Vertrag](../file-formats/D1_SPECIAL_AI.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-brain-and-boss-special-ai).
[AI.C:2237–2592](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2237-L2592),
[AI.C:2982–3085](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2982-L3085),
[AI.C:3362–3375](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3362-L3375),
[AI.C:3771–3815](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3771-L3815).
Win64 [#156](https://github.com/ixylon88/Descent-Win64/issues/156)
für KI-13–15 und [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
für Boss-/Brain-Besuchstakt und Feuerballrate; keine Portänderung.

Nächster Schritt: tatsächliche Robotererzeugung (Boss-Gate,
Matcens, Morphing, Fehlversuche und Zeit-/Kapazitätsgrenzen);
anschließend die abschließende Konsistenzprüfung der
vereinbarten KI-Snapshot-Verträge.

## PR #277 – Robotererzeugung, Matcens und Morph-Lebenszyklus

Nach dem Boss-Scheduler aus #276 folgt nun die tatsächliche
Robotererzeugung. Besonders interessant ist, dass normale
Materialisierungszentren nicht bloß eine zeitversetzte Version
des Boss-Gatings sind: Sie haben eigene Aktivierungen, Energie,
eine zweiteilige Zustandsmaschine und zwei voneinander getrennte
laufende Zeitgrößen. Einige als Fehler identifizierte Details
sind in den Zähler- und Indexdomänen verborgen.

### Boss-Gating: Was passiert nach dem Aufruf?

Der übergebene negative Segmentindex wählt einen Eintrag der
beim Levelstart aufgebauten Gate-Liste. Erst dann zählt die
Engine alle noch als OBJ_ROBOT vorhandenen Objekte mit
`matcen_creator = -1`. Auch zum Löschen markierte Roboter
werden mitgezählt, solange ihr Typ besteht. Die Sperre gilt
bei Anzahl > 2d+3; bei Gleichheit ist eine weitere Erzeugung
zulässig. Auf den fünf Schwierigkeitsgraden sind damit nach
dieser einzelnen Kapazitätsregel 4 bis 12 Boss-Roboter möglich.

Der neue Punkt liegt auf einem von acht Wegen: Vom
Segmentzentrum in Richtung einer zufällig gewählten Ecke,
mit Skalierung r/65536 aus 0 bis knapp 1/2. Das ist keine
Gleichverteilung im Volumen. Ein einzelner Test prüft im
Segment verlinkte Spieler, Roboter und Reaktoren auf
Quick-Distance < Summe der Radien. Berührung bei Gleichheit
besteht den Test. Andere Objekttypen nicht berücksichtigt;
keine erneute Positionssuche trotz des historischen Kommentars.
Der allgemeine Objekterzeuger prüft die Lage des Mittelpunkts,
nicht die vollständige Wandfreiheit des Radius.

**Die tatsächliche fehlgeschlagene Erzeugung verändert die
Gate-Uhr.** #276 hatte dies bewusst noch nicht modelliert.
Bei zu vielen Boss-Robotern, erkannter Objektüberschneidung
oder fehlgeschlagener Allokation gilt jeweils

Last_gate_time = T − floor(3G/4).

Weil die nächste Visite strikt GameTime−Last_gate_time > G
verlangt, wird ein erneuter Versuch zeitlich erst nach
ceil(G/4) Rohwerten möglich (streng größer), also bei
Defaultintervallen nach 1,25 bis 0,75 Sekunden statt nach
5 bis 3 Sekunden. Distanz, Sichtbarkeit und Autorität bleiben
zusätzliche Bedingungen.

Bei Erfolg werden Größe, Masse, Widerstand, Schilde,
Levelling und KI aus den Ressourcen initialisiert.
Robotertyp 10 erhält RUN_FROM, alle anderen gültigen Typen
NORMAL. Gegatete Roboter bekommen den Erzeugertag −1;
der Effekt, der Sound und Morph werden angefordert.
Die beiden Spieler-Roboterstatistiken steigen **erst nach
erfolgreicher Allokation**. Der Boss-Zweig verlangt weder
den initialen Sechs-Segment-Pfad noch die explizite
Ausrichtung zum Spieler wie der normale Matcen-Zweig.

### Materialisierungszentrum: zwei Nummernsysteme

Ein RDL-Matcen-Deskriptor ist nicht dasselbe wie ein Eintrag
in der Station-Tabelle. Station enthält bis zu 50 unterschiedliche
Spezialsegmente, RobotCenters bis zu 20 reine
Materialisierungsdeskriptoren. Der Verweis vom Deskriptor zur
Station ist fuelcen_num. Die historisch abweichenden
RDL-segnum-Felder aus der Geometrieuntersuchung bleiben
unverändert.

Bei Initialisierung erhalten die tatsächlichen Roboterstationen
drei Aktivierungen (Lives). Ein Trigger ignoriert bereits
exakt mit 1 aktivierte Stationen und solche ohne Leben.
Andernfalls: Lives−1, Capacity=d+3, Timer=1000 s,
Disable_time=30−2d s und Enabled=1. Das Flag wird dabei nicht
zurückgesetzt! Ein Lichtobjekt wird auf halbem Weg vom
Mittelpunkt zur Ecke 0 angefordert (Lebenszeit wie die
Aktivierung, Intensität 8). Ein fehlgeschlagenes Lichtobjekt
macht die Aktivierung nicht rückgängig.

### Drei weitere historische Fehler

| ID | Klassifikation | Ergebnis |
|---|---|---|
| KI-16 | Vorzeichen-/Typdomänenfehler | Der Matcen-Erzeugertag verwendet das oberste Bit eines **vorzeichenbehafteten** byte. Bei der späteren XOR-Abfrage bleibt die Vorzeichenerweiterung erhalten; der Vergleich zur positiven Stationsnummer kann nicht greifen. |
| KI-17 | Indexdomänenfehler | disable_matcens iteriert bis Num_robot_centers, schreibt aber Station[i], statt die tatsächliche Station über Typ/Deskriptor zu bestimmen. |
| KI-18 | Statistik-/Transaktionsfehler | create_morph_robot erhöht die beiden Roboterzähler vor obj_create. Bei Fehlschlag fehlen Roboter und Rückbuchung, der globale Quotenvergleich zählt den nicht erzeugten Roboter trotzdem. |

KI-16 lässt sich für Station 5 konkret nachvollziehen:
Das Byte 0x85 bedeutet als signed char −123; bei der
32-Bit-Operation XOR 0x80 entsteht −251, nicht 5.
Alle 50 potenziellen Stationsindizes wurden separat geprüft.
Damit ist die beabsichtigte lokale Grenze >d+3 für
ordnungsgemäß gekennzeichnete Matcen-Roboter faktisch
ausgehebelt. Die globale Grenze, Energie und Leben gelten
weiterhin. Boss-Gating verwendet dagegen −1 gezielt als
eigene Kennzeichnung.

Ein synthetischer gültiger Stationsmix für KI-17: fünf
Stationen, RobotCenters verweist auf Station 1 und 4.
Die Initialisierung behandelt beide korrekt. disable_matcens
behandelt 0 und 1 und lässt 4 aktiviert. StartLevel ruft
diese Routine auf, also auch bei neuem Schiff. Keine
bestimmte reale Karte oder Portfehlfunktion behauptet.

KI-18 ist besonders folgenreich. Bei zehn Originalrobotern
lautet die globale Grenze 25 (Originalzahl + 15).
Ist der Spielerzähler 24 und misslingt die Allokation,
steigt der Zähler auf 25, obwohl kein Roboter entstanden
ist. Die nächste Visite bleibt damit selbst dann gesperrt,
wenn wieder ein Objektslot verfügbar ist. Der durchgängige
Test prüft genau diese Abfolge im künstlichen Zustand.
Die bereits zuvor abgezogene Energie bleibt ebenfalls
verbraucht; das ist zunächst eine beobachtete
Fehlversuchssemantik, nicht automatisch ein eigener Fehler.

### Zwei Phasen und zwei Uhren

Die normale Spielschleife führt zunächst die Objektbewegung
(einschließlich der KI der vorhandenen Objekte) aus, dann die
Stationsvisiten. Bei ausgesetzten Robotern wird robotmaker_proc
gar nicht aufgerufen. Ist die Station aktiviert, läuft ihr
Disable_time auch dann ab, wenn später Autorität, Capacity,
Ressourcenmaske oder globale Roboterquote die Erzeugung
verhindern. Der eigentliche Timer der Phase läuft dagegen
erst nach diesen Prüfungen weiter.

![Materialisierungsablauf](figures/d1-materializer-states.svg)

| Phase | Aufgabe |
|---|---|
| 0 | Strikte Wartezeitprüfung; ein Spieler/Roboter irgendwo im Segment blockiert und löst den entsprechenden Kollisionshandler aus. Bei freiem Segment Effekt anfordern, Flag=1, Timer=0. |
| 1 | Strikt mehr als die halbe Cliplänge warten; Energie abziehen, Flag=0, Timer=0, Robotertyp wählen, Objekterzeugung anfordern. |

Der Typ wird aus den gesetzten Bits der 32-Bit-Maske
in aufsteigender Reihenfolge gewählt. Bei nur einem Typ
wird hierfür kein Zufallswert gezogen; ansonsten ist
die Indexabbildung floor(r*N/32768). Kein Validieren eines
unbekannten Robotertyps nur anhand der Maskenbreite.

Vier weitere Besonderheiten wurden als Zustands- bzw.
Reihenfolgebefunde (nicht als zusätzliche bewiesene Fehler)
geprüft:

- Die Visite, in der Disable_time auf null fällt, setzt
  Enabled=0, kann jedoch noch einen Roboter erzeugen.
- Bei einer unterbrochenen Phase 1 bleibt das Flag erhalten:
  ein erneuter Trigger setzt Timer auf 1000 s und kann
  ohne neuen Effektauftrag die wartende Erzeugung fortsetzen.
- Auch ein fehlgeschlagenes Effektobjekt führt zu Phase 1.
- Zwischen Effekt und Erzeugung kann ein anderer Spieler oder
  Roboter ins Segment gelangen. Phase 1 wiederholt die
  Belegungsprüfung nicht. Es wurde ein künstlicher
  Erzeugungsauftrag trotz dieses neuen Objekts nachgewiesen,
  keine tatsächliche Kollision auf einer Originalkarte.

### Schon wieder ein Zusammenhang mit der Framerate!

Im Singleplayer wird die Wartezeitschwelle in Phase 0
**bei jeder erreichten Visite neu ausgewürfelt**:

top_time = Quick-Distance/64 + 2r + 2Q,

mit Q=65536 und r aus 0..32767. Übersteigt der Ausdruck 5Q,
wird stattdessen 5Q+r2 mit einem neuen Draw benutzt.
Die untere Fallback-Bedingung <2Q wird bei nichtnegativer
Distanz und darstellbarer Arithmetik nicht erreicht.
Im Multiplayer ist die Schwelle konstant 5Q.

Im Modell mit Distanz null, anfangs Timer=0, konstantem F
(FrameTime im Rohformat), einem freien Segment und
unabhängigen gleichverteilten gelieferten Ziehungen gilt
pro erreichter Visite k:

p_k = min(1, max(0, ceil((kF−2Q)/2) / 32768)).

Bei genau 2 s ist die Wahrscheinlichkeit null; bei 2Q+1
ist bereits ein Zufallswert erfolgreich. Die
Überlebenswahrscheinlichkeit S_k (noch kein Effekt)
ist das Produkt der Faktoren (1−p_j) für j=1..k.
Die erwartete Wartezeit in Sekunden lautet F/Q mal der
Summe aller S_k ab k=0.

| Nominelle Simulationsrate | F roh | Erwartete Zeit bis zum Effekt |
|---:|---:|---:|
| 30 Hz | 2184 | 2,218239734 s |
| 60 Hz | 1092 | 2,156408864 s |
| 120 Hz | 546 | 2,111672597 s |

![Erwartete Zusatzwartezeit](figures/d1-materializer-redraw-clock.svg)

Mehr Visiten pro gegebener Zeit bedeuten mehr
Erfolgsmöglichkeiten. Das ist diesmal **keine einfache
FrameTime-Skalierung** wie bei den Boss-Feuerbällen:
Bei jedem Tick wird eine neue Schwelle gezogen. Ein einmal
pro Phase gesetzter Zufallsdeadline hätte ein anderes
Verhalten und würde auch andere RNG-Folgen erzeugen.

Die Zahlen sind keine tatsächlich gemessenen DOS-FPS,
keine Portmessung und keine gesamte Robotererzeugungszeit.
Die Unabhängigkeit und Gleichverteilung der gelieferten
Draws sind Modellannahmen; die reale CRT-Folge wurde
nicht nachgewiesen. Das Modell untersucht den wiederholten
Wartezustand ab Timer=0, nicht den ersten durch den
Trigger auf Timer=1000 s gesetzten Zustand. Für den Port
bleibt insbesondere der feste Simulationstakt entscheidend.

### Morphing: Was ist tatsächlich transient?

Bei erfolgreicher normaler Erzeugung kommen gegenüber
dem Boss noch der Sechs-Segment-Pfad und die Ausrichtung
zum Spieler hinzu. Der Fluchttyp 10 erhält danach erneut
AIM_RUN_FROM_OBJECT. Beide Erzeuger verwenden morph_start.

Die historischen fünf Morph-Slots sind kein Roboterlimit:
Ist kein Slot frei, bleibt der gerade erzeugte Roboter
ein CT_AI/RT_POLYOBJ-Objekt. Morphing speichert Steuer-,
Bewegungs- und gesamten Physikzustand, schaltet in CT_MORPH /
RT_MORPH/MT_PHYSICS und setzt die Drehgeschwindigkeit
auf (0x4000, 0x2000, 0x1000). Die Wurzel wird zuerst
aktiviert, bei Fertigstellung ihre Kinder. Da die Schleife
aufsteigend über Submodelle läuft, kann ein Kind mit
höherer Nummer in derselben Visite schon fortschreiten;
ein Kind mit kleinerer Nummer wartet bis zur nächsten.
Die tatsächliche Punktinterpolation wurde bereits in #151
untersucht. Hier wurden Slots und Reihenfolge mit
ersetzten Punktoperationen getestet.

Beim Abschluss wird die gesamte zuvor gespeicherte Physik
wiederhergestellt (auch die Geschwindigkeit), der Slot
freigegeben. Die Objekt-Dispatchroutine fällt vom
Morph-Aufruf bewusst in den KI-Zweig durch; die
Schussroutine hat dagegen eine CT_MORPH-Sperre.
Morphing ist also nicht einfach eine komplett KI-freie
Zeitspanne.

Der Spielstandschreiber finalisiert RT_MORPH-Objekte
bereits im laufenden Objektbestand vor dem Schreiben;
ohne Morphdatensatz markiert er ein Objekt zum Löschen
und neutralisiert Bewegung und Steuerung. Die
transienten Punktarrays fehlen im Snapshot (siehe #111
und #151). Im Unterschied dazu sind alle normalen
Stationsphasendaten im 40-Byte-Station-Record enthalten;
der Deskriptor hat 16 Bytes. Eine abgeschaltete Station
mit Flag=1 oder verbrauchter Capacity und noch positiver
Disable_time ist daher nicht von sich aus korrupt.
Roboterzähler sind keine exakten Bestandszähler.
Keine neue Editorvalidierung oder Schreibfreigabe.

### Nachweise und Ausblick

| Prüfung | Resultat |
|---|---:|
| Gepinnte Quellblobs / Arbeitsdateien | 25 korrekt |
| Boss-Gate Erzeugung, Platzierung und Fehluhr | 7.200 bestanden |
| Stationsdispatch und Phasenzustände | 74.120 bestanden |
| Signed-Tag-Zeugen über alle Stationen | 50 bestanden |
| Aktivierung / Init- und Disable-Zeugen | 180 / 2 bestanden |
| Morph-Slots und Kindreihenfolge | 2.700 bestanden |
| Exhaustive Typdraws / Schwellendraws | 32.768 / 163.840 bestanden |
| Durchgängige Zustandssequenzen | 4 bestanden |

Python 3.12.16, GCC 14.2.0, C89/UBSan/bounds; temporär
extrahierte historische Release-Routinen mit NETWORK gegen
unabhängige Python-Modelle; zweierkomplementäre
Byte-Konvertierung auf dem Host nachgeprüft.
Synthetische Lage, Quick-Distance, Allokation, AI-/Pfad-,
Audio-/Effekt-/Netz- und Morph-Punktoperationen.
Kein echter Level-, DOS-, CRT-, Save- oder Portlauf.
Beide SVGs gerendert und visuell geprüft.

[PR #277](https://github.com/ixylon88/DescentMaster-Revival/pull/277),
[technischer Vertrag](../file-formats/D1_ROBOT_CREATION.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-robot-creation-and-materializer-clocks).
[AI.C:2090–2208](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2090-L2208),
[FUELCEN.C:444–484](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L444-L484),
[FUELCEN.C:528–784](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L528-L784),
[FUELCEN.C:1281–1327](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L1281-L1327),
[MORPH.C:325–453](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L325-L453),
[STATE.C:685–742](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L685-L742).
Win64 [#156](https://github.com/ixylon88/Descent-Win64/issues/156)
für KI-16–18, [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
für die getrennten Stationstimer, RNG-Visiten und Morph-Besuchszeit.
Keine Portänderung; keine neue Produktionsfreigabe.

Nächster Schritt: abschließende Konsistenzprüfung der
vereinbarten KI-Snapshot-Verträge über Pfade, Ressourcen,
Steuerung, gemeinsame Gedächtnisse, Zeit und Erzeuger;
keine weiteren semantischen Sperren bloß aus
historischen Zustandsauffälligkeiten ableiten.

## PR #278 – Konsistenzprüfung der KI-Snapshot-Verträge

Nachdem die gewöhnliche Roboter-KI, Sondergegner, Pfaderzeugung
und Materialisierer einzeln untersucht wurden, folgt hier bewusst
kein weiterer neuer Produktionsfilter. Die entscheidende Frage
lautet nun: **Welche der Erkenntnisse sind bereits durch den
unabhängigen Editor nachgewiesen, und welche folgen lediglich
aus dem Verhalten einer bestimmten Engine-Visite?**

![KI-Snapshot, externe Daten und Grenze des heutigen Validators](figures/d1-ai-snapshot-boundary.svg)

### Gespeicherte Größen und nicht gespeicherte Geschichte

Die 18 aufeinanderfolgenden Schreib- und Leseoperationen der
historischen KI-Routinen stimmen in ihrer Reihenfolge überein.
Der Datenblock umfasst genau

`8 + 350 · 184 + 2500 · 16 + 8 · 16 + 13 · 4 = 104588 Bytes`.

| Teil | Bytes | Bezug |
|---|---:|---|
| Zwei globale Werte | 8 | Initialisierungsflag und Agitation |
| Lokale Zustände | 64 400 | Je ein Datensatz pro physischem Objektslot |
| Pfadpunkte | 40 000 | Vollständiger Pool, auch nicht referenzierte Plätze |
| Tarn-Gedächtnis | 128 | Acht **gemeinsam** benutzte Einträge |
| Bosszustand | 52 | Zeitpunkte, Intervalle und Flags |

Die 30 Bytes des ai_static gehören hingegen zum jeweiligen
Objekt; Stationen und Matcen-Deskriptoren liegen in eigenen
Abschnitten. Die tatsächlich gewählte Installation stellt u. a.
Roboterdefinitionen, Modelle und die Leveltopologie bereit.
Aus dem Save folgen weder historische Installationsidentität noch
die frühere Pfad-Belegungsgrenze. Letztere fehlt samt letzter
GC-Frame-Nummer (KI-06); die Arrays selbst sind dagegen erhalten.
Render-Caches, Awareness-Ereignisse und RNG-Historie sind
gleichfalls kein vollständig gespeicherter Replay-Zustand.

### Was bedeutet ein bestandener Test heute?

| Teilgebiet | Bereits geprüft | Grenze der Aussage |
|---|---|---|
| Steuerung | Aktive Verhaltens-, Modus-, Awareness- und Zustandsindizes; physischer Waffenindex | Kein Zwang, dass Modus und Verhalten der ursprünglichen Initialisierung entsprechen |
| Pfade | Aktive Spanne, Cursor, Richtung, referenzierte Segmente; Topologie und Lage mit Geometrie | Kein Rückschluss auf Belegungsgrenze, einzigartige Besitzer oder offene Türen |
| Ressourcen | Roboteridentität, Modelle, Ressourcenabhängigkeiten, Matcen-Masken und Bindungen | Keine Vorhersage des nächsten erzeugten Roboters oder jeder Platzierung |
| Gedächtnis und Zeit | Awareness-Wertebereich, begrenzte Boss-Todesarithmetik | Geteilte Tarn-Erinnerungen sind keine Sollpositionen; viele lokale und globale Rechenoperationen bleiben offen |
| Erzeugung | Ressourcenabhängigkeiten; temporärer Morphzustand in belegtem Slot unzulässig | Historische Zähler, Creator-Tags, Wartephase und Quoten nicht pauschal gleichsetzen |

Die Tests machen den Unterschied zwischen Referenz- und
Geometrieprüfung anschaulich: Ein Pfad von Segment 0 nach Segment 2
einer dreigliedrigen Kette kann gültige Segmentnummern und richtige
Punktlagen haben, ist aber keine benachbarte Kante. Erst mit der
Geometrie wird die direkte Verbindung abgelehnt. Umgekehrt
bestehen pfadlose Sentinels, alte Bytes in einem freien Slot,
überlappende referenzierte Poolspannen und gemeinsame Zeitwerte
die vorhandenen Teilprüfungen. Das ist eine Beobachtung des
heutigen Validators, ausdrücklich **keine** Aussage, dass jede
folgende Garbage Collection oder KI-Visite damit sicher wäre.

Die integrierte Kandidatenprüfung liefert in den erfolgreichen
synthetischen Fällen exakt `candidate=1 pending=3 structure=0 spatial=1`.
Die beiden Bits für Identität und Semantik bleiben gesetzt.
Bei den acht gezielt abgelehnten Fällen bleibt ebenfalls
`pending=3`; der Referenzfehler führt zu `candidate=2`.
Kein einziger Kandidat erhält eine produktive Schreibfreigabe.

### Historische Fehler sind nicht automatisch korrupte Dateien

KI-01 bis KI-18 bleiben ausdrücklich als historische Befunde
dokumentiert. Die Prüfung aktiver Pfadspannen deckt einen
Teil von KI-02/03 ab, aber weder spätere fehlerhafte Umkehr
noch KI-05 (Stations-Endpunkt bei fehlendem Pfad). KI-06 ist
eine Persistenzauslassung. KI-04 und KI-07–18 bezeichnen
unterschiedliche Ausführungs-, Wahrscheinlichkeits-, Portabilitäts-,
Platzierungs- und Zählerfehler; KI-11 betrifft weiterhin
den EDITOR-Zweig. Aus ihnen folgen keine neuen pauschalen
Bytegleichheiten oder Sperren. Besonders wichtig bleibt
die Trennung zwischen **FrameTime**, KI-Besuchszeit und
Wahrscheinlichkeit je Besuch. Die früheren FPS-Befunde
werden nicht auf bloße Eigenschaften des Saveformats reduziert.

### Jetzt zuerst: tatsächlich benutzte Referenzen

Die nächste produktive Qualifikation sollte zunächst drei
Verbrauchergruppen auseinanderhalten:

- Die gespeicherte Gefahrenerinnerung eines Roboters verweist
  auf einen physischen Objektslot. Sie darf historisch stale
  sein; der gespeicherte Objekthochwasserstand und eine
  passende Signatur sind nicht ihre Indexgrenze.
- GOALSIDE ist erst im tatsächlich erreichten OPEN_DOOR-Zweig
  als Seitenindex relevant; vorherige Zustandswechsel und
  Rückgaben sind zu berücksichtigen. Keine pauschale Sperre
  aufgrund eines unbenutzten Bytes.
- Der bereits dokumentierte Stations-Endpunkt (KI-05) braucht
  eine Prüfung der wirklich erreichten Abfrage; der normale
  pfadlose Sentinel darf nicht global verboten werden.

Danach sind die tatsächlichen Rechenphasen zu qualifizieren:
Countdown gegen Zeitstempel, geteilte Tarn-Zeit und Drift,
Agitation, Boss- und Materialisiereruhren. Dabei bleiben
signed-32-Grenzen, FrameTime und tatsächliche Besuchsfrequenz
getrennte Größen. Erst anschließend die Integrations- und
echten Originalspieltests; keine Abkürzung zur Schreibfreigabe.

### Reproduzierbare Evidenz

Python 3.12.16, GCC 14.2.0, striktes C89 mit UBSan:
15 686 bestehende C89-Prüfungen (Struktur, nativer Lesescope,
KI, Objekte, PIG, Ressourcen, Lageentscheidung), **alle bestanden**.
21 neue dreistufige synthetische Fälle (13 unvollständige Kandidaten,
8 Ablehnungen), 3 reine Ressourcen-Maskenfälle und 37 wiederholte
synthetische Portal-, Boss-, Index- und Morphprüfungen.
Alle verglichenen Eingaben blieben byteidentisch. Anschließend
18 frühere Quellen-/Modelltests erneut vollständig ausgeführt
und bestanden; die historisch erwarteten isolierten Diagnosen
bleiben als solche klassifiziert. Die neue SVG wurde gerendert
und geprüft. Kein privater Save, kein Originalspiel-,
DOS-, Win32- oder Portlauf.

[PR #278](https://github.com/ixylon88/DescentMaster-Revival/pull/278),
[technische Vertragsmatrix](../file-formats/D1_AI_SNAPSHOT_AUDIT.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-ai-snapshot-contract-audit).
Historische Quelle:
[AI.C:3771–3815](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3771-L3815)
(Save/Restore),
[AI.C:1618–1666](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1618-L1666)
(Gefahrencache),
[AI.C:3362–3382](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3362-L3382)
(Türzweig).
Win64 [#156](https://github.com/ixylon88/Descent-Win64/issues/156)
und [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
bleiben die Referenzen für die bereits erfassten Befunde.
Keine Änderung an Port, Originalquellen oder produktivem Editor.

Nächster Schritt: die bedingten KI-Referenzverbraucher und
ihre sichere, sentinelbewusste Abgrenzung qualifizieren.

## PR #279 – Bedingte KI-Referenzen: physischer Index und tatsächlich erreichte Verwendung

Der abschließende Audit #278 hatte drei Referenzverbraucher als
Priorität vor der weiteren Arithmetik genannt. Heute geht es um
die Abgrenzung zwischen **gespeichertem Zustand**, **Indexdomäne**
und **tatsächlich erreichtem Zweig**.

![Drei unterschiedliche Verträge für KI-Referenzen](figures/d1-ai-consumer-references.svg)

### 1. Gefahrencache – eine Korrektur des letzten Audits

Die vorige Vertragsmatrix hatte die engere KI-Hilfsfunktion
untersucht. Dabei war eine wichtige bereits vorhandene Prüfung
übersehen worden: `dms_d1_object_record` überprüft den
Gefahrenindex an Objekt+186 schon im gemeinsamen Objektvalidator.
Die Aussage, dass diese Indexgrenze noch ungesichert sei, wird
hiermit ausdrücklich korrigiert. Die vorherige technische
Matrix erhält den Korrekturvermerk; die historische Chronik bleibt
erhalten.

Die tatsächliche Speichergrenze ist −1 (kein gespeicherter
Gefahrenzeiger) oder ein physischer Slot 0–349. Damit darf die
Erinnerung oberhalb des im Save gespeicherten Hochwasserstands
liegen, auf einen inzwischen anders belegten Slot zeigen oder
eine alte Signatur enthalten. Die Engine prüft erst nach der
Adressbildung die Waffenart und Signatur. Ein Signaturwechsel
ist also **kein** ungültiger Index. Die Prüfung wird nicht
doppelt implementiert.

Neue Tests vergleichen sämtliche 65 536 möglichen i16-Encodings
mit der bereits vorhandenen Funktion, bei einem gespeicherten
Objekt. Der frische dynamische Objekterzeuger nullt das Objekt;
der gepackte Level-Reader und die KI-Initialisierung setzen die
Cache-Nummer dagegen nicht ausdrücklich zurück. Die Null ist
mithin kein defekter Sentinel. Der Renderproduzent verwendet
den erfolgreichen Laser-Objektslot des Spielers. Es bleibt
bewusst offen, welche alten Cache-Werte bei jedem historischen
Levelwechsel erhalten sein können.

### 2. Türseite – warum der gespeicherte Modus nicht genügt

GOALSIDE liegt als signed byte an Objekt+164, der lokale Modus
an Zustand+3. Der tatsächlich erreichte OPEN_DOOR-Zweig benutzt
die Seite 0–5 zur Mittelpunktberechnung. Interessant ist der
Brain-Sonderzweig unmittelbar vorher:

- Befindet sich der Brain im selben Segment wie der Spieler,
  weicht er aus; dieser Teil schreibt weder den Modus noch
  GOALSIDE selbst neu. Der gespeicherte Seitenwert kann also
  weiterbenutzt werden.
- Im anderen Segment sucht ein nicht stiller Brain nach einer
  Tür, die er öffnen kann. Ein Treffer setzt Modus **und**
  einen gültigen Seitenindex neu. Findet er keine, kann die
  Türpfaderzeugung stattdessen FOLLOW_PATH einstellen.
- Frühe Rückgaben, Retry-Verarbeitung, Awareness und
  Zeitscheiben können den späteren Bewegungsschalter ändern
  oder überspringen. Der Debug-Assert für den Brain ist kein
  zusätzlicher Release-Indexnachweis.

Wir beobachten deshalb genau den gespeicherten Fall Modus 7
und Seitenwert außerhalb 0–5. Ein beiläufiger alter Seitenwert
bei einem anderen Modus ist kein solcher Befund. Selbst bei
einem beobachteten Paar behaupten wir noch nicht, dass die
Adresse benutzt wurde; ebenso wenig ist ein gültiger Seitenindex
ein Nachweis für eine aktuell öffnungsfähige Tür.

### 3. Stations-Endpunkt – physisch vorhanden heißt nicht im Besitz

Der schon dokumentierte KI-05 liest bei STATION/FOLLOW_PATH den
letzten Pfadpunkt, bevor der Follower seine eigene Pfadprüfung
erreichen kann. Auch nach einer Stations-Neuplanung gibt es
eine solche Abfrage. Der historische globale Pfadreset löscht
jedoch nur Start und Länge. Der lokale Modus bleibt stehen!
Das ist gerade ein Grund, den normalen pfadlosen Sentinel
nicht global zu verbieten.

Für einen tatsächlich erreichten Zugriff lautet die Rechnung
e = s + L − 1. Die **Besitzfrage** und die **physische
Indexfrage** sind unabhängig:

| Speicherzustand | Beobachtung |
|---|---|
| Nichtleere, gültige Spanne | Endpunkt liegt im gespeicherten Intervall; historische Belegungsgrenze und spätere Neuplanung bleiben offen. |
| Pfadlos, e im Pool | Es existiert trotzdem kein zugehöriger Pfad-Endpunkt. Ein physisch vorhandener Punkt wäre kein Besitznachweis. |
| Pfadlos, e außerhalb des Pools | Zusätzlich keine gültige physische Adresse. |

Der neue C89-Code berechnet die signed-i16-Summe in long,
ohne den Punkt zu lesen. Er zählt STATION mit FOLLOW_PATH und
fehlendem Pfad sowie als Teilmenge die physisch außerhalb
liegenden Endpunkt-Ausdrücke. Unbenutzte Slots werden wie
bisher ignoriert; ein pfadloser stiller Roboter oder ein
gewöhnlicher Nicht-Stations-Follower erzeugt keine solche
Stationsbeobachtung. Es ist eine Präzisierung von KI-05/06,
kein neuer historischer Fehler oder neuer allgemeiner Defekt.

### 4. Wie die Beobachtungen in den vorhandenen Validator kommen

Die optionale Lageprüfung merkt sich nur ein Faktenbyte pro
physischem Objektslot (350 Bytes zusätzlich im vorhandenen
dynamischen Lagekontext). Beim ohnehin folgenden Lesen der
lokalen Zustände verknüpft sie diese Fakten mit dem gespeicherten
Modus. Der Ergebnisbericht enthält für die Türbeobachtung,
die pfadlose Stationskombination und deren physisch außerhalb
liegende Teilmenge jeweils Anzahl und ersten Slot. Schlägt
eine spätere Struktur- oder Ressourcenprüfung fehl, werden
die Beobachtungen zusammen mit dem Lagebericht gelöscht.
Ein erfolgreich abgeschlossener Lagebericht mit unabhängigem
Spatial-Hold behält sie dagegen.

Weder bestehende Indexregeln noch Kandidatenentscheidung,
Quell-/Stage-Prüfung, Aktivierungslogik oder gespeicherte Bytes
werden verändert. Auch ein synthetischer gespeicherter
Tür-/Stationsbefund kann heute korrekt INCOMPLETE ergeben:
pending=3 bleibt gesetzt, weil erreichte Verbrauchsbedingungen
und restliche Semantik noch nicht vollständig qualifiziert sind.
Wir führen keinen pauschalen neuen Ablehnungsgrund ein.

### 5. Prüfungen und Fortsetzung

Python 3.12.16, GCC 14.2.0, striktes C89 und UBSan.
12 historische Quellen-Blobs und ihre Arbeitsfassungen geprüft,
65 536 Gefahrenslot-Encodings und 2 048 Seiten-/Moduskombinationen
abgedeckt. 15 698 C89-Prüfungen ohne Fehler. 51 neue synthetische
Kandidatenfälle: 44 weiterhin INCOMPLETE, sechs bestehende
Strukturfehler (darunter vier ungültige Gefahrenslots), ein
unabhängiger Spatial-Hold mit erhaltener Beobachtung. Die
früheren 21+3+37 Fälle, die 18 Quellen-/Modelltests und der
vollständige Streaming-Positions-Test bestanden lokal erneut.
Die beiden synthetischen Matrizen werden zusätzlich im vorhandenen
CI-Workflow ohne historischen Checkout ausgeführt. Die Prüfeingaben
sind byteidentisch erhalten geblieben. SVG gerendert und betrachtet.
Keine ungültigen Referenzen der drei neu betrachteten Verbraucher
im Originalcode ausgeführt; die früheren erwarteten isolierten
Diagnosen bleiben wie dokumentiert. Keine privaten Spielstände,
Originalspiel-, DOS-, Win32- oder Portläufe.

[PR #279](https://github.com/ixylon88/DescentMaster-Revival/pull/279),
[technischer Vertrag](../file-formats/D1_AI_CONSUMER_REFERENCES.md),
[Werkzeuganleitung](../../modern/tools/README.md#conditional-consumer-follow-up-pr-279).
Quellen:
[AI.C:1618–1666](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1618-L1666),
[AI.C:3050–3088](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3050-L3088),
[AI.C:3231–3257](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3231-L3257),
[AI.C:3362–3382](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3362-L3382),
[AIPATH.C:969–990](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L969-L990),
[AIPATH.C:1239–1251](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L1239-L1251).
Keine Portänderung; die bisherigen Win64-Issues bleiben gültig.

Nächster Schritt: die phasenabhängige Zeit- und
Festkommaarithmetik, insbesondere next_fire, time_since_processed,
die geteilte Cloak-Zeitdifferenz und Overall_agitation. FrameTime
und tatsächliche KI-Visiten bleiben getrennt. Es werden keine
pauschalen Nichtnegativitätsregeln für Timer abgeleitet.

## KI-Nachprüfung: relative Uhren, geteilte Tarnungszeit und Agitation (PR #280)

Wir haben nun den nächsten Schritt der Snapshot-Nachprüfung erreicht:
Das Vorzeichen eines gespeicherten Wertes ist nicht automatisch ein
Fehler. Entscheidend sind die **jeweils erreichte Rechenphase**, die
historische Einheit und der tatsächlich ausgeführte Zwischenschritt.

![Lokale Uhren, gemeinsam genutzte Tarnungszeit und die drei Verbraucher der Agitation](figures/d1-ai-phase-clocks.svg)

### 1. Zwei relative Uhren, zwei Richtungen

Sei Q = 65 536 (eine Sekunde in 16.16), N der Schuss-Timer,
S die Zeit seit der letzten Verarbeitung und F die aktuelle
FrameTime in Roheinheiten. GAME.C:1288–1289 begrenzt die gewöhnliche
FrameTime auf 436 bis 13 107; Turbo verdoppelt vorher, Debug-Override
und Arcade-Abwandlung folgen. Für den mathematischen Nachweis
erweitern wir den Bereich nach unten auf null.

| Bei erreichter KI-Visite | Vorbedingung | Rechnung |
|---|---|---|
| Schuss-Timer N | N > −8Q | N − F |
| Verarbeitungszeit S | S < 256Q | S + F |

Ohne erfüllte Vorbedingung bleibt der Wert erhalten.
Die überraschende Eigenschaft: **Beide Schritte sind für jeden
signed-i32-Eingabewert im gewählten F-Bereich darstellbar.**
Beim Schuss-Timer ist der kleinste veränderbare Wert −524 287;
nach dem größten F bleiben −537 394. Bei S ist der größte
veränderbare Wert 16 777 215; danach höchstens 16 790 322.
In der jeweils anderen Richtung verhindert F ≥ 0 den Überlauf.
Ein Durchschreiten des Schwellwerts um höchstens F−1 ist legal –
die Bedingungen sind ausdrücklich keine Sättigungsoperationen.
Auch sehr große oder kleine gespeicherte Werte sind dadurch nicht
als inhaltlich plausibel bewiesen.

SKIP_AI_COUNT kann die ganze Visite überspringen, andere Returns
liegen bereits nach der Aktualisierung. Erst nach der Distanz-/
Zeitscheibe folgt bei erreichter teurer Phase der Reset
S = −⌊(Slot mod 4) × F / 2⌋. Bei F = 13 107 ergibt sich:

| Slot mod 4 | S nach erreichtem Reset |
|---:|---:|
| 0 | 0 |
| 1 | −6 553 |
| 2 | −13 107 |
| 3 | −19 660 |

Das ist kein zufälliger negativer Rest, sondern gerade die
beabsichtigte Entzerrung der KI-Arbeit über mehrere Frames. Ein
Reset wird nicht aus einem bloßen Besuch abgeleitet. Die C89-Fassung
dividiert zuerst den nichtnegativen Betrag; dadurch ist die
historische Rundung gegen null unabhängig vom Host reproduzierbar.

### 2. Die gemeinsame Tarnungsuhr

Für die erste Sichtberechnung einer Visite mit getarntem Spieler
verwendet der Roboter einen von acht gemeinsamen Einträgen
(Objektindex modulo acht). Die gespeicherte Zeit ist die letzte
Aktualisierung **dieses Eintrags**, nicht der Anfang der
Spielertarnung. Ein anderer Roboter, eine gemeinsame
Auffrischung oder eine frühere Phase können ihn ändern.

d = GameTime − last_time ist zuerst als signed-i32-Differenz
zu prüfen, unabhängig vom nachfolgenden Guard.

- d ≤ 131 072 (2 Sekunden): keine Drift, auch für negatives d.
- 131 072 < d ≤ 268 435 455: der positive Driftfaktor 8d ist
  darstellbar; die nachfolgende Vektorberechnung bleibt separat.
- d ≥ 268 435 456 (4096 Sekunden): die Differenz kann gültig
  sein, der Faktor 8d jedoch nicht mehr.

Der letzte darstellbare Driftfaktor beträgt 2 147 483 640.
Hier liegen zwei verschiedene arithmetische Grenzen vor, die wir
nicht vermischen dürfen. Der Schuss-Verbraucher liest ebenfalls d
und benutzt oberhalb von 7,5 Sekunden den Quotienten mit 30 Sekunden
für eine Zufallsentscheidung. Er braucht aber gerade **nicht**
den Driftfaktor 8d. Keine universelle Ablehnung eines Zeitstempels.

### 3. Agitation: derselbe Wert, verschiedene Rechenbedingungen

A ist ein gewöhnlicher signed-i32-Integer. Die Initialisierung mit
null und die spätere ereignisabhängige Begrenzung auf 100 sagen
nicht, dass zwischen Wiederherstellung und Verbrauch ein solcher
Bewusstseins-Event tatsächlich auftritt.

| Erreichter Verbraucher | Arithmetische Bedingung |
|---|---|
| Sichtwinkel nach freier Sichtlinie | 0 ≤ A ≤ 4 194 303 für portable Verschiebung um neun Bits; anschließend FOV − 512A separat darstellbar |
| Zufallspfad (A > 70, Modus, Distanz, erster Draw) | r × (A−40) darstellbar; für alle 15-Bit-Draws genügt A ≤ 65 578 |
| Erfolgreiches Awareness-Ereignis | im Inkrementzweig A < INT32_MAX; erst danach obere Begrenzung auf 100 |

Bei A = 4 194 303 ist der Verschiebungsbetrag darstellbar,
die anschließende Subtraktion mit FOV = −513 jedoch nicht mehr.
Bei A = 65 578 und r = 32 767 beträgt das Produkt
2 147 483 646. Ein konkretes r = 0 wäre auch oberhalb dieses
universellen Bounds arithmetisch unproblematisch.
Eine negative Agitation liegt außerhalb des portablen
nichtnegativen Verschiebungsnachweises; der historische
Maschineneffekt wird hier nicht behauptet. Die obere Begrenzung
repariert weder ein zuvor nicht darstellbares Inkrement noch
erzwingt sie Nichtnegativität. Klassifikation: bedingte
arithmetische Voraussetzungen, **kein nachgewiesener normaler
Spielablauffehler** und keine neue globale Dateivalidierungsregel.

### 4. Wieder eine FPS-Abhängigkeit

In der Zufallspfad-Anforderung steht vor dem zweiten Draw
der erste Test r < floor(F/4). Mit F = 2184, 1092, 546
(ca. 30, 60, 120 FPS) sind das jeweils 546, 273, 136 von
32 768 möglichen Draws pro erreichter Visite.
Ein solcher Test pro Visite ist nicht einfach eine konstante
zeitliche Wahrscheinlichkeit: tatsächliche Visiten, Returns,
Distanz-Zeitscheiben, die Quantisierung in 16.16 und geteilte
Zeitstempeländerungen sind zusätzliche Einflussgrößen. Ebenso
ändert sich die vierphasige Entzerrung mit F. Wir halten
die FPS-Abhängigkeit als Quellenbefund fest, nicht als
beobachteten Gameplay- oder Win64-Fehler.

### 5. Nachweis und Fortsetzung

Der C89-Rechenkern hat unabhängige, explizit phasenbezogene
Funktionen; sie werden noch nicht in Strukturprüfung,
Kandidatenfreigabe oder Produktionsschreibpfad aufgerufen.
Für die tatsächliche nächste Phase fehlen Informationen.
Der mathematische Nachweis der beiden lokalen Guards deckt alle
32-Bit-Rohwerte ab; die Tests prüfen die ausgewählten Grenzen
und alle F-Rohwerte. Python 3.12.16/GCC 14.2.0, striktes C89,
UBSan, 14 geprüfte Quellen-Blobs (Read/Write-Reihenfolge
unverändert), 15 717 C89-Checks ohne Fehler, darunter 19 neue.
576 752 Uhr-/Resetphasen-Fälle, 144 geteilte Zeitstempelpaare
und 360 580 Agitationsfälle mit allen 15-Bit-Draws an elf
ausgewählten Agitationswerten. Vorherige 21+3+37+51
integrierte Fälle und alle 18 Replays bestanden erneut, ebenso
CI-Modus und vollständiger Streaming-Positions-Test im lokalen
C89/UBSan-Build. SVG gerendert und betrachtet.
Keine direkte Ausführung unqualifizierter historischer
Rechnungen in den neuen Fällen. Keine privaten Spielstände,
Originalspiel-, DOS-, Windows- oder Portläufe.

[PR #280](https://github.com/ixylon88/DescentMaster-Revival/pull/280),
[technischer Vertrag mit Quellenstellen](../file-formats/D1_AI_TIME_ARITHMETIC.md),
[Werkzeuganleitung](../../modern/tools/README.md#ai-phase-arithmetic-pr-280).
Quellen sind der bisherige fest gepinnte 1.5-Checkout
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[GAME.C:1256–1323](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1256-L1323),
[AI.C:2778–2827](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2778-L2827),
[AI.C:3030–3046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3030-L3046),
[AI.C:1830–1843](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1830-L1843),
[AI.C:1018–1033](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1018-L1033),
[AI.C:3592–3597](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3592-L3597).

**Nächster Schritt:** die übrigen relativen/absoluten Zeitfelder,
insbesondere Awareness-Ablauf, Wahrnehmungs- und Sound-Zeitstempel
sowie die Erzeuger der nächsten Schusszeit; Boss-Uhren separat.
GameTime-Lebensdauer, Vektoroperationen der geteilten Drift und
tatsächliche Dispatch-Qualifikation bleiben ebenfalls offen.
Keine Änderung an Descent-Win64 und keine vorschnelle Schreibfreigabe.

## KI-Nachprüfung: Awareness-Abbau, Wahrnehmungs- und Sound-Zeitstempel (PR #281)

Nach der Arithmetik der ersten lokalen Uhren aus #280 folgt nun
die übrige lokale Zeitlogik. Dabei sind mehrere Felder gerade
**keine** zuverlässigen historischen Zeitstempel im Sinne ihrer
Namen. Ein gespeicherter Zustand darf nicht anhand einer
vermeintlich alten Historie umgeschrieben werden.

![Phasenabhängigkeit von Awareness-Abbau und Sound-Zeitstempeln](figures/d1-ai-awareness-timestamps.svg)

### 1. Awareness: Typ und Uhr sind nicht identisch

Sei A der Awareness-Typ (aktiver Bereich 0 bis 4), T die relative
Awareness-Zeit, F die aktuelle FrameTime und Q = 65 536. Der
erreichte Block AI.C:2920–2934 (nach früheren Returns, vor der
späteren Distanz-Zeitscheibe) hat folgende Übergänge:

| Eintritt | Erreichtes Ergebnis | REST-Anforderung in diesem Block |
|---|---|---|
| A = 0, beliebiges T | A = 0, T bleibt | ja |
| A > 0, T > F | A bleibt, T ← T−F | nein |
| A > 0, 0 < T ≤ F | A ← A−1, T ← 2Q | nein |
| A > 0, T ≤ 0 | A ← A−1, T ← 2Q | nein, keine Subtraktion |

Die Arithmetik ist für alle signed-i32-T und F von 0 bis 13 107
darstellbar, denn nur positives T wird vermindert; das kleinste
Zwischenergebnis beträgt 1−13 107 = −13 106. Pro erreichter Phase
sinkt der Typ höchstens um eins. Ein eventueller negativer Rest
geht verloren, die zwei Sekunden werden neu gesetzt. Wenn A eben
auf null gesunken ist, fordert dieser Block **noch nicht** REST
an; erst ein weiterer erreichter Abbau mit A=0 tut das. T=2Q
bleibt dabei erhalten.

Dazu kommen mehrere von der Abnahme unabhängige Erzeuger:
Neuinitialisierung setzt A und T auf null; die globale
Awareness-Verteilung schreibt T=3Q nur bei einem **stärkeren**
Ereignistyp; im Nähe-/Feuer-Zweig wird bei A≤1 auf 1 mit 3Q
gesetzt; ein normal erreichter Fluchtpfad mit Sicht setzt A=1
und T=Q (vgl. #270). Interessant ist der spätere Vollsicht-Zweig:
Bei A=0 setzt er A **auf 3, ohne T zu überschreiben**. Nach dem
vorigen Abbau ist daher z. B. A=3,T=2Q möglich. Der besondere
Waffen-Roboter-Kollisionstransitionszweig benutzt Typ 4 für die
Tabelle und setzt anschließend A=3,T=3Q.
Weder T≥0 als globale Validierungsregel noch A=0 genau dann,
wenn T=0, lässt sich herleiten.

### 2. Die erneute FPS-Abhängigkeit

Im bewusst isolierten Modell starten wir mit A=4,T=3Q,
führen jede Abnahmephase aus und lassen alle anderen Produzenten
und den Typ-4-Transitionszweig weg. Die Anzahl der Visiten bis
A=0 ist dann ceil(3Q/F) + 3 × ceil(2Q/F). Bei F entsprechend
ungefähr 30, 60 und 120 Visiten pro Sekunde:

| F roh | Abnahmevisiten bis A=0 | Summe der FrameTimes |
|---:|---:|---:|
| 2184 | 274 | 9,131103516 s |
| 1092 | 544 | 9,064453125 s |
| 546 | 1084 | 9,031127930 s |

Der Sollwert von neun Sekunden wird in diskreten Visiten
erreicht; der verbleibende Zeitrest beim Ablauf geht verloren.
Die Restanforderung folgt im Modell erst in der nächsten
erreichten Null-Typ-Phase. Tatsächliche Visiten, Rücksprünge,
frühere Returns und neue Awareness-Events können das vollkommen
verändern. Dies ist ein reproduzierbarer Quellen-/Modellbefund,
keine Behauptung über eine tatsächliche Dauer im Originalspiel
oder einen Win64-Fehler.

### 3. Absolute Zeitwerte und die Reihenfolge der Sound-Aufrufe

G = GameTime, S = time_player_seen, B =
time_player_sound_attacked und M = next_misc_sound_time.
In compute_vis_and_vec werden die folgenden Phasen nur beim ersten
Aufruf der Sichtberechnung einer Visite ausgeführt. Wir geben die
bereits berechnete Sicht V vor, nicht das geometrische Ergebnis.

Im ungetarnten Zweig bei nicht explodiertem Spieler, V=2 und
verändertem vorherigem Sichtwert P:

- P=0: S+Q/2 < G. Beim erfüllten Test wird ein See-Sound
  aufgerufen, B=G und M=G+Q+4r gesetzt.
- Andernfalls: B+Q/4 < G. Beim erfüllten Test wird der Attack-Sound
  aufgerufen und B=G gesetzt, **M aber nicht verändert**.

Erst danach folgt der separate periodische Attack-Test
V=2 und M<G, mit M=G+floor((Q+r)(7−D)/2). Wiedererkennung
hat M bereits in die Zukunft gesetzt und verhindert damit bei
darstellbarer Arithmetik den periodischen Aufruf. Der
Übergangs-Attack hingegen lässt bei vorher überfälligem M einen
zweiten Attack-Sound-Aufruf in derselben Sichtphase zu; dafür
wird nur ein Zufallswert verwendet. Die periodische Prüfung
liegt außerdem nicht im Exploded-Guard des Übergangs. Wir sprechen
von **Aufrufversuchen**, nicht garantierter hörbarer Wiedergabe.

Bei getarntem Spieler prüfen die geschätzte Distanz und
next_fire zusätzlich M<G (Distanz <20Q, next_fire<Q); der
See-Sound setzt M=G+(Q+r)(7−D). P und B werden in diesem
Zweig nicht aktualisiert; bei V≠0 wird jedoch auch dort S=G
gesetzt – ein Schätzkontakt kann den Wert auffrischen.

Hier ist D die effektive Schwierigkeit 0..4, r eine 15-Bit-
Ziehung 0..32 767. Alle drei Offsets sind positiv:

| Erzeuger | Kleinster/größter Offset roh |
|---|---:|
| Wiedererkennung Q+4r | 65 536 bis 196 604 |
| Tarnung (Q+r)(7−D) | 196 608 bis 688 121 |
| Periodisch floor((Q+r)(7−D)/2) | 98 304 bis 344 060 |

Für den konkret erreichten Offset J muss G≤INT32_MAX−J gelten.
Beim Wiedererkennungsausdruck wird erst G+Q addiert; beide
Offsets sind positiv, sodass der Endbound auch diesen
Zwischenschritt abdeckt. Die Eingangsvergleiche S+Q/2 und
B+Q/4 sind dagegen separat zu prüfen, sofern der jeweilige
Zweig tatsächlich erreicht wird. Eine nachfolgende Überschreibung
oder ein falscher Vergleich macht einen bereits berechneten
Zwischenwert nicht rückwirkend darstellbar. Umgekehrt braucht
ein übersprungener Vergleich keinen solchen Bound.
Das ist eine bedingte Rechenvoraussetzung, kein nachgewiesener
normaler Gameplay-Fehler.

### 4. Die Verfolgungsuhr kann auch ohne erfolgreiche Pfaderzeugung
aktualisiert werden

Der CHASE-Zweig (AI.C:3136) testet nach der Sichtberechnung
streng GameTime−S > 8Q. Die Differenz muss dabei selbst
darstellbar sein. Bei aktueller, nicht nuller Sicht ist S
bereits aufgefrischt und die Differenz null. Neben der
Init-Routine aktualisieren auch create_path_to_player und
create_path_to_station den Zeitwert (AIPATH.C:598,659).
Bemerkenswerterweise steht diese Zuweisung **vor** der
Prüfung des Zielsegment-Sentinels und dem eigentlichen
Pfadkonstruktor. Sie kann mithin sogar bei einem Pfadversuch
ohne erzeugten Pfad erfolgen. Der historische Kommentar nennt
hier ausdrücklich die Vermeidung zu häufiger Pfadresets.
Das erklärt den Charakter von S als gemischtem Wahrnehmungs-/
Pfad-Drosselungswert und nicht als Beweis tatsächlicher Sicht.

Weitere drei mitgespeicherte Zeitwerte sind im gepinnten
MAIN-Quellbaum ruhend: last_see_time (+8) und last_attack_time
(+12) stehen im Struct, aber es findet sich kein aktiver
Verbraucher; wait_time (+16) kommt nur in auskommentierten
Zuweisungen/Abnahmen vor. Trotz des historischen Sound-Kommentars
sind dies nicht die aktiven Sound-Uhren dieses Stands. Sie
verbleiben im vollständigen Dump unverändert.

### 5. Erzeuger der nächsten Schusszeit

Der aus #267 bekannte Burst-Reset ist jetzt als unabhängige
C89-Rechnung nachgebildet. Erst wird C (lokaler signed byte)
inkrementiert, dann bei C+1<R der kürzere Timer
min(Q/8,floor(W/2)) gesetzt, andernfalls C=0,N=W.
W und R sind die effektiven, nichtnegativen Ressourcenzeilen.
Wichtig ist die Byte-Grenze: Die Rechnung 127+1 passt
in den promovierten Integer, die anschließende Speicherung
in signed char dagegen nicht portabel. C=127 ist daher
außerhalb unseres Nachweises, **kein** behaupteter signed32-
Überlauf und keine neue Dateiablehnung. Für C von −128
bis 126 passen die Inkremente; negative gespeicherte Werte
werden dadurch nicht als inhaltlich gültig deklariert.
Teleport setzt die Schussuhr auf null, der Proximity-Bombenversuch
auf 5Q, ohne dort die Burst-Rekurrenz auszuführen. Die
Schussuhr ist eine relative Überschreibung und kein Zähler
erfolgreicher Geschosse (vgl. #267).

### 6. Nachweis und nächster Schritt

Python 3.12.16/GCC 14.2.0, striktes C89, UBSan. 18
Quellen-Blobs und Arbeitsfassungen geprüft, zusätzlich
die Suche nach den ruhenden Feldern im gepinnten MAIN-Baum.
15 741 C89-Prüfungen ohne Fehler, 120 KI-Prüfungen
(darunter 24 neue). Unabhängiger Python-Integer-Oracle:
524 320 Awareness-Fälle über alle F-Rohwerte und fünf Typen,
drei isolierte Ablaufspuren; 25 920 frische
Sicht-/Reihenfolgefälle, 720 896 Deadline-Randfälle mit
allen 15-Bit-Ziehungen der drei Erzeuger, 100 Chase-Zeitpaare
und 229 376 Burst-Reset-Fälle (sämtliche signed-byte-C,
alle nichtnegativen signed-byte-R und sieben Wartezeiten).
Die #280-Matrix, früheren 21+3+37+51 integrierten Fälle
und alle 18 Replays bestanden erneut. Separater CI-Modus und
vollständiger Streaming-Positions-Test lokal bestanden; SVG
gerendert und betrachtet. Keine Ausführung unqualifizierter
historischer Rechnungen. Keine privaten
Spielstände, Originalspiel-, DOS-, Windows- oder Portläufe
lokal. Die Funktionen sind weiterhin **reine Rechenmodelle
explizit erreichter Phasen**, keine automatische Akzeptanz,
Ablehnungsregel oder Produktionsschreibfreigabe.

[PR #281](https://github.com/ixylon88/DescentMaster-Revival/pull/281),
[technischer Vertrag mit Quellenstellen](../file-formats/D1_AI_AWARENESS_TIMESTAMPS.md),
[Werkzeuganleitung](../../modern/tools/README.md#ai-awareness-and-perception-timestamps-pr-281).
Quellen im gepinnten 1.5-Stand
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[AI.C:2920–2934](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2920-L2934),
[AI.C:3385–3409](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3385-L3409),
[AI.C:1830–1901](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1830-L1901),
[AI.C:3096–3145](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3096-L3145),
[AIPATH.C:588–614](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L588-L614),
[AIPATH.C:650–676](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L650-L676),
[AI.C:1237–1247](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1237-L1247),
[AI.C:3640–3648](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3640-L3648).

**Nächster Schritt:** die Boss-Uhren für Tarnung, Teleport,
Gate und Tod einschließlich der gegenseitigen Erzeuger/
Verbraucher-Rückkopplungen als signed32-Rechenphasen
qualifizieren. GameTime-Lebensdauer, Vektoroperationen der
gemeinsamen Tarndrift und tatsächliche Dispatch-Qualifikation
bleiben separat. Descent-Win64 wurde nicht verändert.

## KI-Nachprüfung: Boss-Zeitgeber und geteilter visueller Tarnungspuls (PR #282)

Nach #281 folgt die signed32-Arithmetik der gekoppelten Boss-Uhren.
Der begonnene Draft wurde im neuen Chat fortgeführt. Die neun Zeitwörter
und vier Flags (52 Bytes) im AI-Endblock sind globale Snapshot-Daten;
die Tarnung des Objekts, die Renderstatics, Netzwerkberechtigung und
erfolgreiche Positions-/Effektoperationen sind davon zu unterscheiden.

![Boss-Tarnfenster, Zeitstempel-Rückkopplung und geteilte visuelle Pulsfrequenz](figures/d1-boss-clock-arithmetic.svg)

### 1. Was der Zeitstempel tatsächlich steuert

Mit Q = 65 536, G = GameTime, S/E = Tarnungsbeginn/-ende und T/A =
letzter Teleport-/Gate-Zeitstempel setzt der gemeinsame Boss-Aufruf
zunächst T ← min(T,G), A ← min(A,G), **auch im Todeszweig**.
Das macht G−T noch nicht immer darstellbar (G=0, T=−2³¹).
Die Originalquelle kommentiert einen früheren Fehler nach 32 767 s;
daraus folgt keine allgemeine Wrap-Sicherheit.

Die aktive Tarnungsbedingung lautet exakt CLOAKED=1. Für den Teleport
werden in dieser Reihenfolge die drei strikten Vergleiche ausgewertet:
G−S > M, E−G > M, G−T > I. M = floor(7Q/3) = 152 917 basiert
auf der **Konstante** sieben Sekunden, nicht auf der gespeicherten
Tarnungsdauer D. Bei D=7Q sind die zulässigen ganzzahligen Rohalter
152 918 bis 305 834, bei D≤2M+1 existiert kein ganzzahliges mittleres
Fenster. Erlaubnis 98 und die tatsächliche Ausführung sind zusätzliche
Voraussetzungen. Jede erreichte Differenz muss darstellbar sein;
übersprungene Differenzen brauchen dies in dieser Phase nicht.

Ist die Zeitbedingung falsch und das Treffer-Latch gesetzt, wird dieses
gelöscht und T ← T−trunc(I/4) geschrieben. Bei wahrer Zeitbedingung
und verweigerter Berechtigung geschieht diese Anpassung gerade nicht.
Der erreichte Waffenschuss-Tail des Bosses zieht unabhängig davon I/2
(trunc) von T ab. Das kann bei positivem Intervall die nächste
Teleportberechtigung vorziehen; die Arithmetik ist am jeweiligen
Erzeuger zu qualifizieren. Kein Latch wird aus einer vermeintlichen
Schadenshistorie rekonstruiert. Selbst G=E beendet die Tarnung noch nicht.
Für den anderen CLOAKED-Zweig muss G−E berechnet werden, selbst wenn
das Treffer-Latch danach den OR-Ausdruck wahr machen würde. Nach
Berechtigung 95 entsteht E=G+D (geprüft); ohne sie keine Addition.

### 2. Verstärkung: der nächste Versuch nach einem Fehlschlag

Der Super-Boss ruft erst den gemeinsamen Boss-Code auf; nach den
Master-/Entfernungs-/Sichtgates folgt kein eigener Todesfilter.
Mit J als Gate-Intervall gilt: Effekt-Startanforderung nach G−A >
trunc(J/2); Gate-Anforderung nach G−A > J und Erlaubnis 99.
Die drei fehlgeschlagenen Erzeuger setzen A=G−trunc(3J/4), Erfolg
setzt A=G. Die Multiplikation 3J muss **vor** Division darstellbar sein,
also −715 827 882 ≤ J ≤ 715 827 882; anschließend die Subtraktion.
Für J>0 und ohne weitere Schreiber ist nach einem Fehlschlag bei G₀
der nächste Zeit-Guard erst bei G−G₀ > ceil(J/4) erfüllt. Bei J=5 roh
ist das die erste rohe Zeiteinheit nach 2, nicht schon Gleichheit.
Das verfeinert die früheren abgesicherten Gate-Phasen aus #276/#277.

### 3. Todessequenz: eine alte Rechnung, die trotzdem ausgeführt wird

Sei e=G−Todesbeginn, K=Todesbeginn+6Q. Die vorhandene Prüfung dieser
beiden signed32-Ausdrücke qualifiziert auch K−175636. Der strikte
Sound-Zeitvergleich liegt relativ bei e>217580 (ca. 3,32 s), der
terminale bei e>393216 (6 s). Die eigentliche Soundflag-/Zufalls- und
Callbacklogik bleibt getrennt. Die effektiven drei Rotationskomponenten
sind trunc(e/9), trunc(e/5), trunc(e/7), aber davor werden drei historische
Trig-Aufrufe ausgeführt. Mit r=trunc(e/6) passt floor(r²/Q) mathematisch
nur für |r|≤11 863 283 in signed32. IMUL/SHRD bewahrt im historischen
x86-Stand die niedrigen 32 Bits; die Trig-Funktion nutzt nur die unteren
16 Bits, also die Phasenreste floor(r²/Q) mod Q, r mod Q und
(r−Q/8) mod Q. Zerlegen wir |r|=hQ+l, ist der erste Rest
(floor(l²/Q)+2hl) mod Q. So lässt sich das im unabhängigen C89-Modell
auch ohne 64-Bit-Typ prüfen. Der mathematische Bereichsrand ist **kein
behaupteter x86-Trap**. Die alte Rechnung wird nicht einfach aufgrund
der späteren Überschreibung ignoriert; es werden keine historischen
Trig-Tabellen kopiert. Kein neuer globaler Ablehnungsgrund.

### 4. Wieder eine FPS-Abhängigkeit, diesmal rein visuell

In OBJECT.C:565–583 gehören Timer, Delta und Richtung zu **einem**
statischen Zustand der Zeichenroutine. Der Originalkommentar weist
explizit auf die geänderte Pulsfrequenz bei mehreren sichtbaren
getarnten Objekten hin. Bei jedem erreichten mittleren Tarnungs-Draw
wird F abgezogen. Solange der Timer negativ ist, kommt p hinzu, Delta
wird um die Richtung geändert; an 0 und 4 dreht sie um. Spieler und
Roboter teilen den Rest, aber verwenden p=10922 bzw. 5461. Der
gespeicherte Zustand enthält diese Renderhistorie gerade nicht.
Mit Rest t gilt n=max(0,ceil((F−t)/p)); t′=t−F+np. Die acht Phasen
sind 0↑,1↑,2↑,3↑,4↓,3↓,2↓,1↓. Bei F≤13107 kann ein Roboteraufruf
bis zu drei Schritte bewirken.

In einem Modell mit 60 Simulationstakten und exakt einer Sekunde
Rohzeit (1092/1093), Startrest 0 und nur bereits erreichten mittleren
Roboter-Tarnungsaufrufen erhalten wir:

| Draws je Takt | 0 | 1 | 2 | 4 |
|---|---:|---:|---:|---:|
| Pulsschritte | 0 | 13 | 25 | 49 |

Die Simulation bleibt identisch. Die Anzahl der erreichten Draws,
sichtbare Objektanzahl und Reihenfolge können die Darstellung ändern.
Dieses Modell ist keine gemessene DOS-/Win64-Frequenz und kein
nachgewiesener Portfehler. Vorherige Fade-Rechnungen und die tatsächliche
Render-Dispatch-Qualifikation sind weiterhin offen.

### 5. Nachweis und Fortsetzung

Im fortgesetzten Workspace neu ausgeführt: Python 3.12.16/GCC 14.2.0,
striktes C89, UBSan; 15 768 Checks ohne Fehler (147 KI, 27 neu).
22 848 Common-Phasenfälle; 458 773 Fensterfälle (alle Rohzeiten des
Standardfensters); 104 Feuer-, 1 664 Gate-, 104 Fehler-Zeitfälle und
30 Retry-Zeugen; 786 690 Todes-/Phasenrestfälle, 419 456 Pulsfälle mit
allen F-Rohwerten sowie vier Einsekunden-Spuren. Die bisherigen
#280/#281-Matrizen und 21+3+37+51 integrierten Fälle, separater CI-Modus
und komplette Streaming-Positions-Suite bestanden lokal erneut.
Der neue `--synthetic-only`-Modus baut und prüft unabhängig vom alten
Quellcheckout. Die 23 erwarteten Original-Blob-IDs wurden am gepinnten
GitHub-Stand abgeglichen; neue Quellenstellen wurden gelesen. Der
vollständige lokale Original-Checkout fehlt nach dem Chatwechsel;
`--source SOURCE --replay` einschließlich der 18 früheren Replays und
MAIN-Baumsuche wurde **nicht** erneut ausgeführt. SVG gerendert und
betrachtet. Keine Privatdaten, Originalspiel-, DOS-, Windows- oder
Portläufe. Keine Aktivierung der Rechenmodelle in den Produktionspfaden.

[PR #282](https://github.com/ixylon88/DescentMaster-Revival/pull/282),
[technischer Vertrag mit exakten Quellenstellen](../file-formats/D1_BOSS_CLOCK_ARITHMETIC.md),
[Werkzeuganleitung](../../modern/tools/README.md#boss-clock-arithmetic-and-render-pulse-pr-282).
Die Originalquellen bleiben der gepinnte Stand
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`, insbesondere
[AI.C:2480–2592](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2480-L2592),
[AI.C:2115–2208](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2115-L2208),
[AI.C:2409–2438](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2409-L2438),
[FIX.H:107–118](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L107-L118),
[FIX.ASM:967–1000](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L967-L1000),
[OBJECT.C:521–593](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L521-L593).

**Nächster Schritt:** GameTime-Lebensdauer und die verbleibende
Vektorarithmetik der geteilten Tarndrift; danach die tatsächliche
Dispatch-Qualifikation anstelle globaler pauschaler Datei-Invarianten.

## KI-Nachprüfung: Lebensdauer von GameTime und Vektorgrenzen der Tarndrift

Anknüpfend an #282 trennen wir die Reichweite der Spieluhr von der
Reichweite ihrer Verbraucher und der davon ausgelösten Rechenoperationen.
Das ist ein lesender Forschungsnachweis, kein neuer Schreib-Gate.

![Getrennte Uhren, Zeitgrenze und Vektorbedingungen](figures/d1-game-time-vector-boundaries.svg)

### 1. Drei Uhren und ihre Lebensdauer

- `GameTime` ist ein globaler signed 16.16-Wert (MGLOBAL.C:188,
  FIX.H:72), beim Programmstart null. GAME.C:3995 addiert im
  erreichten Schleifenabschnitt die neu berechnete FrameTime.
- `reset_time()` (GAME.C:1248–1252) setzt nur den Referenzstempel
  des Hardware-Zeitgebers; kein Zurücksetzen von GameTime beim
  Levelstart (GAMESEQ.C:1630–1674). DGSS liest/schreibt den Rohwert
  separat (STATE.C:668/872, Offset 0x13b9); auch Demo-Wiedergabe
  kann ihn ersetzen (NEWDEMO.C:1974).
- Spielerstatistik (GAMESEQ.C:479–489, 533–574, 686–702) wird
  getrennt initialisiert, verwendet innerhalb dieser Schleife die
  **vorherige** FrameTime und transportiert bei über 3600Q in
  Stundenfelder. Sie ist nicht die Spieluhr.
- GAME.C:3954–4038: Statistik und erste Cloak-Prüfung, optionales
  Rendern, neue Frame-Berechnung, Todes-/Kontroll-/Inputphase,
  G+=F, dann Endlevel-/Demo-/Objekt-Dispatch. Auch eine erreichte
  Endlevel-Sequenz hat die Inkrementphase bereits durchlaufen.
  Die Reihenfolge und der Restore erschweren pauschale FPS-Aussagen.

Lexikalisch wurden sämtliche 320 C-/H-Dateien unter MAIN am
gepinnten Git-Stand abgefragt und ihre Blob-IDs gegen den Baum geprüft.
29 enthalten das Symbol; nach Ausschluss von logischem UND bleiben
sechs direkte Zuweisungs-/Adresskandidaten: MGLOBAL.C:188,
GAME.C:3995, TEMPGAME.C:3323, STATE.C:668/872, NEWDEMO.C:1974.
Das erste STATE-Vorkommen ist ein Schreiben *in die Datei*.
TEMPGAME.OBJ gehört nicht zur DESCENT_OBJS-Liste (MAKEFILE:23–35,
274–275). Dies ist keine Alias-/Ganzprogrammanalyse.

### 2. Mathematische Zeitgrenze

Setze Q=65536, L=−2147483648, H=2147483647. Für 0≤F≤13107
ist das erreichte G+F genau dann darstellbar, wenn G≤H−F.
Bei Start null liegt die erste Vorzeichengrenze nach 32768
akkumulierten Simulationssekunden (9 h 6 min 8 s).

| Exakte Takte pro Sekunde | Erster Grenztakt |
|---:|---:|
| 30 | 983 040 |
| 60 | 1 966 080 |
| 120 | 3 932 160 |

Die Partitionen summieren sich pro Sekunde exakt zu Q; die
kleinste positive Restreserve hängt von der Taktfolge ab.
Eine positive Deadline G+J kann schon vorher die Grenze
überschreiten, z.B. bei J=7Q für die Standard-Boss-Tarndauer.
Die 32-Bit-Modulo-Illustration H+1 → L, volle Wortperiode
65536 s, ist weder ein Nachweis des historischen signed
C-Überlaufverhaltens noch eine Portmessung.

Der separate PIT-Stempel (BIOS/TIMER.ASM:262–282, 291–309)
reduziert im begrenzten nichtnegativen Bereich das obere Wort
vor unsigned DIV durch 1193180. Die Low-Word-Illustration
für zwei Stempel H−100 und L+99 ist +200; die mathematische
signed Differenz −4294967096 ist dagegen nicht darstellbar.
GAME.C:1256–1323 subtrahiert *vor* der normalen Klammer
436..13107. Ein Low-Word-Wert 200 würde erst danach auf 436
geklammert. Auch eine jüngste Boss-Zeit H−1 bei G=L hat
eine Low-Word-Altersillustration 2, aber umgekehrte signed
Ordnung (Future-Clamp). Alter, absolute Zeitordnung und
Hardware-Frame-Erzeugung getrennt prüfen.

### 3. Die Vektorarithmetik nach qualifizierter Zeit

KI-Zugriff AI.C:1693–1700, 1829–1853 und
VECMAT.ASM:262–280, 370–379, 428–468, 568–581, 631–656.
Bei d=G−T>2Q muss s=8d darstellbar sein. Die drei
15-Bit-Draws ergeben einen Vektor mit ungeradem x (nie null);
die sortierten Beträge a≥b≥c liefern h=⌊b/4⌋+⌊c/8⌋
und m=a+h+⌊h/2⌋ ∈ [1,25598]. Die Normierung
u_i=trunc(Q v_i/m) liegt in [−Q,Q]. Damit gilt für
e_i=⌊u_i s/Q⌋ stets −s≤e_i≤s; die Multiplikation ist bei
qualifiziertem s darstellbar, die Addition P'_i=P_i+e_i
aber separat zu prüfen.

Für **alle** Draws gilt komponentenweise exakt der sichere
Abstand L+s≤P_i≤H−s: die beiden Extremrichtungen sind
für jede Komponente erreichbar. Bei maximalem s=2147483640
bleiben nur die Rohwerte [−8,7]. Ein bestimmter Draw kann
außerhalb sicher sein; das ist kein globaler Datei-Filter.
Die historische Reihenfolge schreibt T vor den Vektoroperationen.

Auch ohne Drift wird D=P'−O berechnet. Jede Subtraktion muss
passen, abs(D_i) darf nicht L negieren, und die Quick-Summe
muss ≤H sein. Bei D=0 entfällt die Division.

| P | O | Erster unqualifizierter Schritt |
|---|---|---|
| (H,0,0) | (−1,0,0) | Differenz |
| (L,0,0) | (0,0,0) | Betrag |
| (H,H,0) | (0,0,0) | Quick-Summe |
| P | P | keiner; Nullvektor |

Selbst gleiche Zeitwerte können durch konkrete Zufallswerte
und Ursprünge verschiedene Ergebnisse liefern. FVI, Sichtbarkeit,
Dot/FOV und der eigentliche Dispatch bleiben gesondert offen.

### 4. Nachweis und nächster Schritt

Python 3.12.16/GCC 14.2.0, striktes C89/UBSan:
15 779 C89-Checks ohne Fehler, davon 158 KI (11 neu).
78 863 Uhrprüfungen einschließlich aller F-Rohwerte und
6 030 Vektorfälle (1 417 Alters-, 899 Skalen-, 460 Positions-,
1 925 Differenz-, 792 Quick-Norm-Grenzfälle und 537
qualifizierte Fälle); 2 103 Additionen, 4 281 Divisionen,
2 658 Multiplikationen, 2 221 Quick-Normen gegen den
Integer-Oracle. Frühere synthetische Matrizen, separater
CI-Modus und vollständiger Streaming-Self-Test bestanden.
SVG gerendert und betrachtet. Zwölf ausgewählte Original-Blob-Dateien
lokal abgleichbar und tatsächlich gehasht, die 320-Dateien-Suche via
GitHub; kein vollständiger lokaler Original-Checkout oder erneute
Ausführung der 18 früheren Source-Replays. Keine Privatdaten,
DOS-/Windows-/Port- oder tatsächlichen Spieltests. Keine Änderung
der Schreibzulassung; kein pauschaler negativer GameTime-Filter
oder automatische Rebase-Strategie.

[Technischer Vertrag mit Quellenstellen](../file-formats/D1_GAME_TIME_VECTOR_BOUNDARIES.md),
[Werkzeuganleitung](../../modern/tools/README.md#game-time-lifetime-and-cloak-vector-boundaries).
Pinnung: Originalrevision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

**Nächster Schritt:** die tatsächliche, zustandsabhängige
Dispatch-Qualifikation (inkl. Erreichbarkeit der getrennten
Sicht-/Render- und Vektorverbraucher) vor weiteren
Snapshot-Schlussfolgerungen.

## Zustandsabhängige Erreichbarkeit von KI, Sicht und Rendern (PR #285)

[PR #285](https://github.com/ixylon88/DescentMaster-Revival/pull/285) knüpft
an die Zeit- und Vektorgrenzen aus PR #283 an. Nicht jedes mathematisch
auffällige gespeicherte Feld wird im nächsten Schritt tatsächlich verwendet.
Umgekehrt kann eine vermeintlich reine Anzeigephase Zustand für spätere
Verbraucher erzeugen. Das ist zunächst eine Frage der Erreichbarkeit,
nicht der vollständigen Simulation.

![Die getrennten Render-, Objekt-, lokalen KI- und Awareness-Pfade](figures/d1-dispatch-reachability.svg)

### 1. Die verschiedenen Phasen

In MAIN/GAME.C:3969–4046 liegt der optionale Renderaufruf vor der neuen
FrameTime und dem GameTime-Inkrement. Eine bereits laufende Fluchtsequenz
kehrt vor dem normalen Objektbesuch zurück; Demo-Wiedergabe hat ihren
eigenen Pfad. Entsteht im normalen Objektbesuch eine Fluchtsequenz,
werden Fuelcen und globale Awareness anschließend ebenfalls übersprungen.

Die normale Objektschleife (OBJECT.C:2034–2069) prüft den jeweiligen Slot
erst bei dessen Besuch; gelöschte oder zuvor als tot markierte Slots
werden nicht besucht. Der höchste Slotindex kann sich im Durchlauf
ändern. Ein neu erzeugter Roboter bekommt also nicht automatisch eine
lokale KI-Runde im selben Frame.

| Erreichter Zustand | Morph | Lokale KI | Bewegungsdispatch | Globale Awareness, falls Phase erreicht |
| --- | --- | --- | --- | --- |
| CT_AI, ungesperrt, intern Skip | nein | Eintritt mit frühem return | bei gültigem Zustand möglich | stärkere Nachricht möglich |
| CT_AI, Roboter suspendiert | nein | nein | nein | weiterhin möglich |
| CT_MORPH, suspendiert, Morph beendet | ja | nein | nein | bei neuem CT_AI möglich |
| CT_MORPH, Kontext fehlt, ungesperrt | markiert tot | trotzdem Eintritt (KI-21) | Tot-Guard, sofern normale Rückkehr | eigener späterer CT_AI-Test |
| Demo oder frühes Endlevel | kein normaler Besuch | nein | nein | kein normaler Pass |

Die lokale Lifetime-Regel steht vor dem Control-Switch, die Prüfung auf
Ablauf erst danach. CT_MORPH fällt absichtlich in CT_AI durch;
SUSP_ROBOTS kehrt erst nach Morph aus der Objektfunktion zurück.
Ein return *innerhalb* do_ai_frame ist dagegen keine Rückkehr aus
object_move_one. Der spätere globale Pass verarbeitet Nachrichten und
prüft CT_AI und streng stärkere Awareness im dann vorliegenden Zustand
(AI.C:3637–3649, 3732–3742). Er prüft nicht erneut Skip, Suspension
oder Tot-Flag. Das sind getrennte Verbraucher.

### 2. Die Sichtabfrage im lokalen KI-Besuch

Skip-COUNT kehrt vor den lokalen Uhren zurück (AI.C:2703–2725).
Die Auswahl einer Gun-Position (bei next_fire <= 0, Distanz < 200Q,
Gun-Anzahl > 0 und Fernangriff) ist noch keine Sichtabfrage.
Agitation und Pfaderzeugung, die Materializer-Abkürzung mit dem
vorgegebenen Sichtwert 1 sowie ein besonderer Multiplayer-Return beim
toten Spieler können die späteren Phasen umgehen (2775–2949).
Die Awareness-Abnahme liegt vor Boss und Zeitscheibe.

Mit Q=65536, D der *am Gate* verwendeten Distanz, S der seit Verarbeitung
vergangenen Zeit nach früheren Produzenten, L niedriger Awareness und E
der Kombination STATION + FOLLOW_PATH + nicht am Hide-Segment gilt
für die normale, nicht debug-umgangene Zeitscheibe (3023–3046):

```
skip = L und (
    (D > 250Q und S <= 2Q)
    oder (nicht E und (
        (D > 150Q und S <= Q)
        oder (D > 100Q und S <= Q/2)
    ))
)
```

Die Ausnahme für Station-Roboter hebt **nicht** das äußerste Limit auf.
An den exakten Distanzschwellen gilt >, an den Zeitschwellen <=.
Der Superboss berechnet die Sicht bereits vorher (3001); daher kann er
trotz späterem Skip bereits die geteilte Tarnschätzung, Sounds oder
time_player_seen beeinflusst haben. Beim gewöhnlichen Boss existiert
dieser obligatorische Aufruf nicht.

Die 17 direkten Aufrufstellen von compute_vis_and_vec sind im
[technischen Vertrag](../file-formats/D1_DISPATCH_REACHABILITY.md#visibility-memo-inventory)
vollständig inventarisiert: Superboss, Brain, CHASE, RUN_FROM, FOLLOW_PATH,
HIDE, STILL, gemeinsames Ende (3388) und spätere aktuelle Zustände.
Ein frischer Aufruf kann vor einem frühen Return liegen; sobald der
gemeinsame Endaufruf erreicht ist, sind spätere Aufrufe nur noch memoized.
Der Flag wird pro lokalem Besuch initialisiert. Somit gibt es bei regulärer
Rückkehr **höchstens eine frische Sichtberechnung pro KI-Besuch**,
nicht unbedingt eine pro Objekt oder Frame. Das sagt noch nichts über
FVI-Erfolg oder geometrisch tatsächlich erreichbare Sicht aus.

### 3. Rendern und FPS

Die Kandidatenliste (RENDER.C:809–872) wird vor der eigentlichen
render_object-Entscheidung ergänzt. Viewer, RT_NONE oder ein Self-Link
können daher einen Kandidaten ohne eigentlichen Draw ergeben.
Polygone und Morphs nutzen unterschiedliche Draw-Verbraucher;
die Gefahrenerkennung beim Roboterpolygon ist keine KI-FVI-Prüfung
(OBJECT.C:737–762, 839–900). Auch Texture-Override und Cloak-Phase sind
getrennte Bedingungen (640–675, 532–593).

Ein erfolgreicher In-Level-Thumbnail-Render beim Speichern (STATE.C:647)
erfolgt vor GameTime-Serialisierung und vor dem Abschließen der Morphs.
Render_frame erhöht FrameCount auch im Endlevel (RENDER.C:1686–1690,
1756–1764). Bei gleicher Simulationszeit können daher 0, 1, 2 Renderaufrufe
oder ein zusätzlicher Thumbnail-Aufruf unterschiedliche Phasen
(objnum XOR FrameCount) & 3 für die KI ergeben (AI.C:2777, 3505).
Dies ist eine belegte historische Kopplung, keine FPS-Messung oder
pauschale Behauptung über Win64. Sie ergänzt
[Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141#issuecomment-8072059969).

### 4. Neue eigenständige historische Befunde

| Befund | Quelle / Einordnung | DOS / Win64 |
| --- | --- | --- |
| KI-19: inkonsistenter Ursprung | AI.C:993–1035, 1854–1861. Bei außerhalb der Mine liegendem Gun-Ursprung ändert sich der Ray-Ursprung, die zuvor normalisierte Richtung für Dot/FOV bleibt. Axiales Modell: Gun=2Q, Zentrum=0, Ziel=Q; die Richtungen haben entgegengesetzte Vorzeichen. Kein Beleg einer konkreten Mine oder FVI-Reproduktion. | [#33](https://github.com/ixylon88/Descent/issues/33) / [#156](https://github.com/ixylon88/Descent-Win64/issues/156#issuecomment-8072062355) |
| KI-20: fehlender Morphkontext beim Zeichnen | MORPH.C:152–168, 455–469, 544–564; Release-Assert ist laut LIB/ERROR.H:93–101 und MISC/ERROR.C:119–125 keine Laufzeitbarriere. Bedingter ungültiger Zugriff; kein beobachteter Absturz. | [#31](https://github.com/ixylon88/Descent/issues/31) / [#176](https://github.com/ixylon88/Descent-Win64/issues/176) |
| KI-21: terminaler Morph besucht noch KI | MORPH.C:326–339, OBJECT.C:1939–1950. Kein Datensatz markiert tot, doch ohne Suspension gelangt der Dispatch noch zur lokalen KI. Folgen hängen vom Zustand ab; normales Morph-Fallthrough bleibt beabsichtigt. | [#32](https://github.com/ixylon88/Descent/issues/32) / [#176](https://github.com/ixylon88/Descent-Win64/issues/176) |
| KI-22: Sentinellesen im Debug-Renderer | RENDER.C:886–900, 1158, 1837–1844; SEGMENT.H:150–151. Nur bei abgeschaltetem window_check im alternativen Debug-Pfad kann der negative Kindindex vor der Türprüfung gelesen werden. NDEBUG setzt window_check fest auf 1. Kein belegter Retail-Spielbug und keine beobachtete Debug-Reproduktion. | [#30](https://github.com/ixylon88/Descent/issues/30) / [#176](https://github.com/ixylon88/Descent-Win64/issues/176#issuecomment-8072060866) |

Alle DOS-Issues tragen bug und nennen die gezielte Qualifikation für
patch15a. KI-22 ist Debug-Wartung, kein bestätigter 1.5a-Retail-Blocker.
Die Win64-Links sind Auditaufgaben, keine Diagnose des aktuellen Ports.
Keine Änderung an den historischen Branches oder am Spielstandformat.

### 5. Nachweis und nächster Schritt

Python 3.12.16: 470 endliche Diagnoseprüfungen (396 Grenzwertkombinationen,
12 Memo-Prüfungen, 32 äußere Phasenprüfungen, 8 Objekt- und 5 Renderzeugen,
16 Renderphasen und 1 Richtungszeuge), zehn ausgewählte historische
Blob-Dateien lokal anhand des gepinnten Git-Trees verifiziert, alle 17
Sichtaufrufstellen und ausgewählte geordnete Quellanker geprüft.
Separater Standalone-Modus bestanden; SVG gerendert und betrachtet.
Das Werkzeug ist keine Engine-Simulation und testet qualifizierte
Operanden bzw. ausgewählte abstrakte Fälle, nicht alle erreichbaren
Spielzustände. Kein vollständiger historischer Checkout, keine erneute
C89-Gesamtregression, keine DOS/Win64-Originalausführung oder privaten
Spielstände in diesem Schritt. Kein Produktionscode und keine neue
Schreibfreigabe. CI wird getrennt ausgewiesen.

[Technischer Vertrag](../file-formats/D1_DISPATCH_REACHABILITY.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-state-dependent-dispatch-reachability).
Pinnung: Originalrevision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

**Nächster Schritt:** die tatsächlich erreichten Geometrie-/FVI-Verbraucher,
effektiven Strahlursprünge, Segment-/Portalbedingungen und renderabhängigen
Objektidentitäten separat qualifizieren; erst dann Verknüpfung mit
dem gespeicherten Zustand.

## Geometrische Voraussetzungen der KI-Sichtabfragen (PR #286)

[PR #286](https://github.com/ixylon88/DescentMaster-Revival/pull/286)
setzt den zustandsabhängigen Dispatch aus #285 fort. Wir verwenden die
vorhandenen mathematischen Bausteine aus #174/#176 (Masken und Portale)
sowie #247–#251 (Flächen-, Kanten- und Kugelkontakte, Beziehungen) weiter.
Neu ist ihre Verknüpfung mit der **tatsächlich erreichten KI-Abfrage**
und der Herkunft der zurückgegebenen Trefferfelder. Es ist bewusst
keine vollständige FVI- oder Spielsimulation.

### 1. Was der Roboter tatsächlich abfragt

![Sichtabfrage mit getrenntem Ursprung, Ziel, Richtung und Treffer-Datensatz](figures/d1-fvi-query-provenance.svg)

Quelle: [AI.C:993–1035](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L993-L1035),
1831–1861. Mit Q=65536 übergibt die KI einen ausgewählten Ursprung
(Gun oder Zentrum), dessen Startsegment, die **geteilte**
Believed_player_pos als Endpunkt, Radius Q/4=16384,
den eigenen Slot, keine Ignore-Liste und CHECK_OBJS | TRANSWALL.
Bei Tarnung ist die Richtungsberechnung aus der lokalen Cloak-Schätzung
nicht zwangsläufig auf denselben Endpunkt gerichtet. Bei der bereits
erfassten Gun-Rückfalllogik (KI-19, [DOS #33](https://github.com/ixylon88/Descent/issues/33))
kann sich außerdem der Ursprung ändern, ohne dass der zuvor gebildete
Vektor neu berechnet wird.

| Abfrage | Radius (roh) | Objekte | Wand / Ergebnis |
| --- | ---: | --- | --- |
| Roboter-Sicht | 16384 | ja | TRANSWALL; kein Treffer oder Treffer des echten Spielers, danach FOV |
| Allgemeine Objekt-Sicht | 16 | bei Homing/Explosion nein | TRANSWALL; HIT_NONE genügt |
| Roboter-Mündung | 0 | ja | TRANSWALL; HIT_NONE und aufgelöstes Segment |
| Spielerphysik | gespeicherte Größe | ja | andere Flags, Segmentliste |

Quellen: LASER.C:419–483, PHYSICS.C:728–740, FVI.C:1055–1095.
Die Roboter-Wandpaarung ist aktiv, also entfällt der Radius nicht
wie beim früheren Feuerballbeispiel. Die Wand-Radiusnullsetzung
bei entsprechend deaktiviertem Paar erfolgt erst nach Objektprüfung.

### 2. Segmentzuordnung ist keine Sichtbarkeitsprüfung

GAMESEG.C:915–1020 sucht vom Startsegment über negative
Seitenabstände und mögliche Kinder; danach gegebenenfalls über alle
Segmente. Die Suche prüft nicht die Passierbarkeit einer Tür.
Bei geringem Stack kann sie sogar ein Segment ohne Punktprüfung
zurückgeben. FVI prüft daraufhin in FVI.C:895–908 erneut die
Center-Maske mit Radius null. Scheitert diese Prüfung, folgt
HIT_BAD_P0; die eigentliche Abfrage hat noch nicht begonnen.

Für inward-Normale und signierten Abstand d gelten wie bisher
die Center- und Face-Schwellen:

    Center: d < -250
    Face:   d - r < -250

Bei r=16384 wird ein Face-Bit folglich erst bei d<16134 gesetzt.
Bei d=16134 nicht. Ein zugelassenes Zentrum kann also bereits einen
Radiuskandidaten erzeugen. Das Endface bestimmt die Auswahl, ein
zusätzlich gesetztes Startface den Sonderpfad. Der Sonderpfad-Schalter
ist bemerkenswerterweise global (FVI.C:559–616, PHYSICS.C:597):
Ein zuvor erreichter Physikaufruf setzt ihn aus dem dortigen Objekttyp,
der KI-Aufruf selbst nicht. Das ist zunächst eine Reihenfolgeabhängigkeit
des Quelltexts, keine gemessene FPS-Auswirkung.

Bei einem erreichten geometrischen Kontakt genügt WID_FLY; oder
genau WID=6 mit TRANSWALL. Letzteres prüft **nicht** das individuelle
Texelpixel. Erst bei TRANSPOINT ohne TRANSWALL wird insbesondere
die UV-/Bitmap-Abfrage erreicht (FVI.C:1149–1187,1432–1462;
WALL.C:175–260). Die rekursive Suche behält die ursprünglichen
Endpunkte. Die frühere 100er-Besuchsgrenze ([DOS #7](https://github.com/ixylon88/Descent/issues/7))
bleibt eine bedingte Quellenfrage, keine bereits realisierte
Fehlerhäufigkeit. Auch die Root-Kind-Sentinel-Besonderheit aus #176
bleibt unverändert.

### 3. Welche Objekte können überhaupt blockieren?

FVI.C:1055–1092 prüft vor den Wänden die verketteten Live-Slots des
jeweils besuchten Segments. Selbstobjekt, zum Löschen markierte Slots,
Ignore-Liste und geordnete Waffenverwandtschaft können einen Kandidaten
ausschließen, ebenso die Kollisionsmatrix. Besonders interessant:
Bei Roboter gegen Roboter werden die Kugeln nur geprüft, wenn **beide**
Roboter-Ressourcen attack_type ungleich null haben. Ein Fernkampfroboter
ignoriert daher bei dieser Objektprüfung andere Roboter, auch wenn sie
zwischen ihm und dem Spieler liegen. Die initiale Matrix schaltet für
Roboter Wand, Roboter, Spieler, Waffe und Kontrollzentrum frei
(COLLIDE.C:1978–2033). Eine sichtbare Grafik ist keine Garantie für
einen erreichten Kollisionskandidaten.

Für einen Nahkampf-Quellroboter wird der Query-Radius auf drei Viertel
reduziert, für einen Nahkampf-Zielroboter dessen gespeicherte Größe
ebenfalls separat auf drei Viertel. Erst dann addiert FVI die beiden
Radien (FVI.C:1067–1082,835–849). Nicht die gespeicherten
Größen beider Objekte addieren! Die ursprünglichen
Festkomma-Zwischenprodukte bleiben gesonderte Voraussetzungen.

### 4. Zwei exakte geometrische Fehlerzeugen

![Eintritt am Start und erst hinter dem endlichen Strahlende](figures/d1-fvi-finite-sphere-witnesses.svg)

PR #249 hat die numerische Mehrdeutigkeit der Kugelprüfung bereits
untersucht. In #286 qualifizieren wir die Folgen in einem engeren
analytischen Spezialfall, ohne die damalige allgemeine Geometrie zu
duplizieren. Alle Längen sind hier ganzzahlig in Welteinheiten:
A=(0,0), B=(M,0), Kugelmittelpunkt S=(s,h), effektiver Radius R,
wobei h<R und k²=R²−h² eine exakte ganzzahlige Wurzel besitzt.

    t = s − k
    Vorprüfung: s <= M + R
    Q = 65536
    Wurzeloperand = k² Q → fix_sqrt liefert kQ

Der Abstand zum nächsten Punkt der **endlichen** Strecke ist unabhängig
davon h² + max(0,s−M)² im Quadrat (für s>=0). Damit können wir die
geometrische Existenz eines Kontakts ohne historische
Normalisierungs-/Rundungsunsicherheit prüfen.

- FVI-01: M=2, s=1, h=0, R=1. Eintritt t=0, der weitere Weg
  verläuft durch die Kugel. FVI schreibt den korrekten Startpunkt,
  gibt aber 0 zurück. Der Aufrufer verwirft 0 als „kein Treffer“.
- FVI-02: M=2, s=6, h=4, R=5. Vorprüfung 6<=7 gilt;
  k=3, t=3>M=2. Kleinster quadrierter Abstand 32>25.
  Die endliche Strecke liegt vollständig außerhalb. Historisch wird
  trotzdem der Startpunkt und der Rohwert 1 zurückgegeben.
  Dies ist kein Rundungsproblem.

Beide Zweige waren in #249 dokumentiert; nun existieren konkrete
exakte Zeugen und getrennte DOS-Issues. Keine Behauptung, dass gerade
diese Ressourcen-/Levelgeometrie im Originalspiel vorkommt.
Tangentengrenze, echte Startüberlappung und Wegbewegung müssen bei
einer Korrektur gesondert behandelt werden.

### 5. Herkunft des Trefferergebnisses

Die KI akzeptiert HIT_NONE oder HIT_OBJECT mit dem echten
Spielerslot. Sie prüft dabei nicht hit_seg. Erst dann folgt
dot > field_of_view − (Overall_agitation << 9); Gleichheit ergibt 1,
strikt größer 2, nicht akzeptierter Treffer 0 (AI.C:1016–1035).
Hit_pos kann später in den Homing-Feuerzweig eingehen (2679–2684).
Ein HIT_NONE mit ungelöstem Segment ist historisch möglich; das
Sichtlabel ist daher weder ein Pixelnachweis noch ein
vollständiger räumlicher Beweis.

Die FVI-Resultatstruktur enthält getrennt Typ, Punkt, Segment,
Wandseite, Wandseitensegment, Normale, Objekt und Segmentliste.
Das Segment der Wandseite ist nicht notwendigerweise das Segment
des Trefferpunkts. Bei der Tiefensuche bleibt das strikte
Distanzminimum maßgeblich; ein späterer weiter entfernter Treffer
darf den Datensatz des Siegers nicht teilweise austauschen.
Ein Radius-null-Retry hat ebenfalls getrennte Herkunft der Felder.

| Befund | Quelle / Einordnung | DOS |
| --- | --- | --- |
| FVI-01 | FVI.C:676–724,1082–1092: Startkontakt liefert Null; präzisiert #249. | [#34](https://github.com/ixylon88/Descent/issues/34) |
| FVI-02 | FVI.C:682–720: Nachende-Eintritt liefert Startpunkt-Sentinel; präzisiert #249. | [#35](https://github.com/ixylon88/Descent/issues/35) |
| FVI-03 | FVI.C:530–557,568–616: gescheiterte Geradenparameter werden trotzdem konsumiert (bereits #248). Exakt parallel bzw. antiparallel erzeugt Kreuzprodukt null. | [#38](https://github.com/ixylon88/Descent/issues/38) |
| FVI-04 | FVI.C:1166–1212,1228–1260,988–1001: verliert rekursiver Wandtreffer B, werden Normale und Objektindex gerettet, nicht aber Wandseite und Wandseitensegment. Der nähere Punkt A kann somit andere Seitenidentität tragen. Bedingter Quellenbefund, konkrete erreichbare Mine offen. | [#36](https://github.com/ixylon88/Descent/issues/36) |
| FVI-05 | FVI.C:918–944,988–1001: Radius-null-Retry kann Punkt/Segment ersetzen, der alte Typ bleibt; globale Metadaten und Besuchsliste werden nicht vollständig isoliert. Frühere Typ-Beobachtung aus #174, hier Datensatzvertrag. Konkrete abweichende erste/zweite Suche nicht als Originalspieltest belegt. | [#39](https://github.com/ixylon88/Descent/issues/39) |
| FVI-06 | FVI.C:895–908, PHYSICS.C:553–565,728–773: HIT_BAD_P0 lässt angeforderte Segmentliste und Anzahl ungesetzt, die Spielerphysik kann sie anschließend konsumieren. Vorausgehende Positionsreparatur kann den Fall verhindern; kein beobachteter Absturz. | [#37](https://github.com/ixylon88/Descent/issues/37) |

FVI-03 besitzt einen synthetischen geometrischen Zeugen:
rechteckige Fläche x=0, y/z in [0,4], Start (Q/8,−1 Rohwert,Q),
Ende (Q/8,−1 Rohwert,2Q), Radius Q/4. Center-Toleranz wird erfüllt,
x-Face-Bit an beiden Enden gesetzt, Projektion liegt außerhalb der
Kante y=0 parallel zur Bewegung. Der Linienlöser meldet Fehlschlag,
ohne Parameter zu setzen. Eine Ausführung unbestimmter Werte ist
kein Bestandteil der Prüfung.

Alle sechs DOS-Issues sind mit bug und erwartetem Fix-PR gegen
patch15a dokumentiert und mit dem
[Win64-Audit #178](https://github.com/ixylon88/Descent-Win64/issues/178#issuecomment-8072735335)
wechselseitig verbunden. Das sind sechs getrennte Vertragsfehler,
nicht sechs beobachtete Spielabstürze. Die früheren DOS-Issues #7 und
#33 bleiben eigenständig und erhielten die neuen Forschungslinks.
Keine aktuelle Win64-Fehlerdiagnose ohne Untersuchung des Ports.

### 6. Nachweis und nächster Schritt

Python 3.12.16: 4745 endliche Diagnoseprüfungen, davon 16 exakte
Wurzelprüfungen, 4099 Kontrollfälle, 136 Startkontakt- und 389
Nachende-Zeugen, 2 explizite Geometriebeispiele, 45 AI-Labels,
48 WID-Labels, 4 Roboterpaar-, 3 Parallelkanten- und 3 abstrakte
Datensatzprüfungen. Standalone und Detached-Source-Modus PASS.
Elf gepinnte Git-Blobs aus der historischen Revision
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1` lokal abgeglichen,
30 geordnete Quellenabschnitte, initiale Roboter-Kollisionszeile und
ausgewählte Feldschreibmengen geprüft. Beide SVG gerendert und betrachtet.
Keine vollständige historische Checkout-Prüfung, keine erneute lokale
C89-Gesamtregression, keine Originalspiel- oder Portausführung,
keine privaten Save-Daten. CI separat. Keine produktive Änderung
oder neue Schreibfreigabe. Die Zeugen für Resultat-Herkunft sind
bewusst bereits qualifizierte abstrakte Ergebnisse, keine vollständigen
geometrischen Traversierungen.

[Technischer Vertrag](../file-formats/D1_AI_FVI_VISIBILITY_CONTRACT.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-ai-fvi-visibility-contract).

**Nächster Schritt:** die räumlich und zeitlich qualifizierte Sichtabfrage
an die tatsächliche Identität und Historie von Objekt-Slots, Ressourcen,
Türzuständen und rekonstruierten Segmentketten koppeln. Dabei trennen wir
unbekannte Laufzeithistorie von einer tatsächlich ungültigen
Referenz im Spielstand.

## PR #287 – Wiederhergestellte Sichtabfragen: Objektidentität, Segmentketten, Türen und Ressourcen

[PR #287](https://github.com/ixylon88/DescentMaster-Revival/pull/287)
verbindet die zuvor isoliert untersuchten FVI-Kontakte (#286) mit dem
tatsächlichen Laufzeitkontext. Die drei Beobachtungen des Bildes sind
nicht austauschbar.

![Spielstand, rekonstruierter Zustand und tatsächlich erreichte Sichtabfrage im laufenden Frame; Beispiele einer wechselnden Türmaske und eines wiederverwendeten Objekt-Slots](figures/d1-restored-visibility-context.svg)

### 1. Was der Spielstand wirklich wiederherstellt

Der Save schreibt Objekt-, Wand-, aktive Tür- und Triggerlisten sowie
pro Segmentseite die drei Werte wall_num, tmap_num und tmap_num2.
Der Restore lädt zunächst das Basislevel, dann den Spieler, verwirft
die ursprünglichen Segmentköpfe sowie Objekt-next/prev, verknüpft
belegte Slots aufsteigend am jeweiligen Listenkopf neu und übernimmt
anschließend Wände, Türen, Trigger, das Seiten-Overlay und den
KI-Zustand. Geometrie und Levelressourcen bleiben daher vom
Spielstand abhängig **und** müssen unabhängig passend aufgelöst
werden. Die Reihenfolge direkt nach dem Laden ist absteigend je
Segment. Quellen:
[STATE.C 707–733](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L707-L733),
[899–1034](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L899-L1034),
[OBJECT.C 1185–1203](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1185-L1203).

Seien S der gespeicherte Zustand, R der rekonstruierte Zustand und
Q der bei einer tatsächlich erreichten Abfrage vorliegende Zustand.
S → R ist für die genannten Felder belegbar, R → Q im Allgemeinen
ohne Verlauf nicht. In einem normalen erreichten Spielframe liegt
das optionale Rendern vor den Effekten, Wand- und Triggerupdates;
danach folgen die Objektphase mit lokaler KI, Materialisierer und
globale KI ([GAME.C 3969–4046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3969-L4046)).
Die in #285 beschriebenen Phasenwächter gelten unverändert.
Eine frühere Objektaktualisierung desselben Frames kann eine spätere
Abfrage bereits beeinflussen. Gültige statische Referenzen sind
notwendig, aber kein Beweis einer bestimmten Laufzeitbeobachtung.

### 2. Die Tür als gerichtete und zeitabhängige Sichtgrenze

Zuerst muss die FVI-Geometrie überhaupt eine Kandidatenfläche
erreichen. Erst an dieser Fläche entscheidet der aktuelle gerichtete
WID-Wert darüber, ob die Abfrage hindurch darf. Für die Roboter-KI
mit FQ_TRANSWALL ist die Durchlassmenge P = {3,5,6,7}; die Menge
der blockierenden gültigen Werte B = {2,8}. Es gilt für einen
bereits qualifizierten, nichtleeren Satz möglicher Werte M:

- M vollständig in P: Durchlass des lokalen Gates belegt.
- M vollständig in B: lokales Gate blockiert.
- M schneidet beide Mengen: ohne weitere Evidenz unbekannt.

Ein echtes Ergebnis der gesamten Sichtabfrage folgt daraus noch nicht.
Beispielsweise wird das Öffnen mit WID 6 auch ohne Bitmap-Flag-Test
zur Durchsicht zugelassen. Bei einer aktiven Illusion (3 oder 7)
ist die unbekannte Texturtransparenz für diesen Durchlass ebenfalls
nicht entscheidend. Eine geschlossene Tür ohne Geöffnet-Flag
hat dagegen bei unbekanntem Bitmap-Flag M={2,6}. Sie darf weder
automatisch als opak gelten noch als transparent.
Beim Schließen kann das Geöffnet-Flag während der Wandphase erlöschen;
bei opaker aktueller Textur erfolgt dann ein Wechsel von 7 zu 2,
noch bevor die lokale KI ihre Sicht prüft.

Primärtextur bei (tmap_num2 & 0x3fff) = 0, sonst die maskierte
Sekundärtextur mit Supertransparenz-Flag; kein Texeltest im AI-Gate.
Die beiden Richtungen separat auflösen. Eine ungültige Referenz
bleibt eine eigene Diagnose, auch wenn ein vorgezogener Gate-Zweig
den fraglichen Wert nicht liest. Quellen:
[WALL.H 149–211](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L149-L211),
[WALL.C 175–259](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L175-L259),
[732–754](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L732-L754),
[FVI.C 1149–1165](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1149-L1165).

### 3. Derselbe Slot ist noch lange nicht dasselbe Objekt

Das Gleichstandsbeispiel aus der früheren Objektordnungsforschung
bekommt damit eine semantische Wirkung: Spieler P auf Slot 2 und
zulässiges Hindernis B auf Slot 5 melden an derselben Stelle
denselben positiven Kontaktdistanzwert. Bei Kette P→B bleibt P
der lokale Gewinner; bei der rekonstruierten Kette B→P bleibt B
der Gewinner. Die KI akzeptiert HIT_NONE oder den Treffer auf den
gegenwärtigen Spielerslot; die FOV-Prüfung danach ergibt 1 bzw. 2.
Der fremde Treffer ergibt 0. Das Beispiel setzt schon qualifizierte
Kontakte voraus und macht keine Aussage über andere Wand- oder
rekursive Kandidaten. Quellen
[FVI.C 1055–1092](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1055-L1092),
[AI.C 1010–1035](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1010-L1035).

Beim renderbasierten Homing im Singleplayer landet dagegen nur
der Slot eines gerenderten Roboters/Spielers in der Liste, nicht
die Signatur. Im späteren Verbrauch wird der aktuelle Slot gelesen.
Das Objekt kann inzwischen gelöscht worden sein; beim Löschen
wird sein Typ OBJ_NONE und die Signatur -1. Der aktuelle Typ bzw.
die alte Signatur wird im Auswahlzweig nicht allgemein qualifiziert.
Der dortige FVI-Aufruf benutzt Radius 0x10 und FQ_TRANSWALL ohne
Objektprüfung – anders als die Roboter-KI. Quellen:
[RENDER.C 828–839](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L828-L839),
[2010–2016](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L2010-L2016),
[OBJECT.C 1549–1556](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1549-L1556),
[LASER.C 565–598](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L565-L598),
[458–483](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L458-L483).

Beispiel mit beobachteter Signatur 17: Signatur 18 im gleichen
Slot bedeutet eine andere Identität; bekannter freier Slot bedeutet
abwesend; fehlende frühere Beobachtung bedeutet unbekannt, nicht
ungültig. Zeitlinie und Ressourcenkontext müssen zusammengehören.
Dass eine Homing-Auswahl tatsächlich ein bereits ausgetauschtes
Objekt wählt, hängt von der erreichten Abfrage, Liste, Dot-Wert und
FVI ab; kein Originallauf wurde behauptet.

### 4. Fünf eigenständige historische Logikfehler

Beim Abgleich der live konsumierten Türzustände ergeben sich die
folgenden getrennten Fehler. Band 1 (#121–126) hatte bereits die
Türzeit pro Teil, die vorübergehende Vorder-/Rückwandasymmetrie und
die Reserve hinter der aktiven Liste dokumentiert. Diese älteren
Erkenntnisse bleiben unverändert; hier werden die konkreten
Verbrauchs-/Eigentumsfehler eingeordnet und verfolgt.

| Befund | Zusammenhang | DOS |
| --- | --- | --- |
| DW-01 | Beim Öffnen → Warten wird nicht die Uhr des aktiven Eintrags gelöscht, sondern die Uhr hinter der aktiven Liste. Die Warteuhr beginnt mit der Öffnungszeit. WALL.C 601–635, 963–968. | [#44](https://github.com/ixylon88/Descent/issues/44) |
| DW-02 | Bei zwei gekoppelten Türteilen wird die Hindernisprüfung zweimal für das erste Segmentpaar vorgenommen. Das zweite allein blockierte Teil bleibt unberücksichtigt. WALL.C 668–694. | [#41](https://github.com/ixylon88/Descent/issues/41) |
| DW-03 | Abschluss innerhalb der Teile-Schleife kann die aktive Liste verdichten. Der noch gültige Arrayplatz gehört nun einem anderen Eintrag; Teile werden womöglich ausgelassen oder einem anderen Eintrag zugerechnet. WALL.C 530–565, 581–637, 696–759. | [#43](https://github.com/ixylon88/Descent/issues/43) |
| DW-04 | Abschluss von A schiebt B auf die alte Position von A, doch die äußere Schleife fährt mit dem nachfolgenden Index fort. B wird in diesem Frame nicht aktualisiert, auch wenn A nur ein Türteil hat. WALL.C 948–970. | [#42](https://github.com/ixylon88/Descent/issues/42) |
| VIS-01 | Renderliste und Homing-Verbrauch vergleichen keine Identität der aufgezeichneten und aktuellen Objektinstanz und prüfen nicht allgemein den aktuellen Kandidatentyp. Bedingter Lebensdauer-/Auswahlfehler. | [#40](https://github.com/ixylon88/Descent/issues/40) |

DW-03 ist die Eigentumsfrage innerhalb einer Teile-Schleife,
DW-04 die eigenständige Fortschrittsfrage der äußeren Schleife.
DW-01 ist kein Vorschlag, beim Schließen in jedem Frame die
aktive Zeit auf null zu setzen. Die pro Teil fortgeschriebene
Zeit und zeitweilig unterschiedlichen Vorder-/Rückwandzustände
werden nicht ohne weitere Kompatibilitätsentscheidung zu
zusätzlichen Bugs erklärt. Die gewöhnlichen Quelltextzeugen
sind keine beobachteten Abstürze. Alle fünf Bugs sind als
Einzel-Issues mit Label bug, erwartetem Fix-PR gegen patch15a
und wechselseitigen Verweisen angelegt:
[Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182#issuecomment-8073383730)
für DW-01–04,
[Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178#issuecomment-8073382831)
für VIS-01. Historische und reproduzierbare DOS-Referenz bleiben
unverändert; aktuelles Win64 erst untersuchen, bevor ein Fehler
im Port behauptet wird.

### 5. Nachweis und nächster Schritt

Python 3.12.16: neun exakte Original-Git-Blobs, 114 geordnete
Quellenanker und 78 abstrakte Nachweise: 63 nichtleere Mengen
gültiger WID-Werte, drei explizite Gate-Beispiele, sieben
Identitätsfälle, ein Gleichstandslabel und vier Türlisten-Zeugen.
Detached-Source-Modus PASS; ein kompletter historischer Checkout
wurde nicht getestet. Inkscape 1.4: SVG gerendert und betrachtet.
Quellenstände/Hashes und Aufruf in der
[Werkzeuganleitung](../../modern/tools/README.md#restored-visibility-context);
[technischer Vertrag](../file-formats/D1_RESTORED_VISIBILITY_CONTEXT.md).
Kein Originalspiel- oder Portlauf, kein neuer lokaler C89-Gesamttest,
keine privaten Spielstände, keine produktive Änderung und keine
neue Schreibfreigabe. Die Prüfungen sind bewusst abstrakte
Evidenzreduktionen, kein Nachbau des Spiels.

**Nächster Schritt:** begrenzte, vergleichbare Beobachtungsdatensätze
mit Abfrage-/Frame-Identität, aktuellem Objekt und Signatur,
tatsächlich besuchten Segmenten/Seiten, Masken sowie Resultatfeldern
qualifizieren. Ein fehlender Verlauf bleibt unbekannt; nur belegte
Verletzungen aktiver Referenzen sind Fehler. Dabei die bestehende
Geometrie- und FVI-Forschung nutzen, nicht eine zweite Engine aus
einem Spielstand rekonstruieren.


## PR #288 – Beobachtungsdatensätze für FVI und KI; Nachprüfung des historischen Fehlerbestands

[PR #288](https://github.com/ixylon88/DescentMaster-Revival/pull/288)
macht aus der Unterscheidung zwischen gespeichertem Zustand,
rekonstruiertem Zustand und tatsächlich erreichter Sichtabfrage
(#287) einen begrenzten, rein lesenden Vergleichsvertrag.

![Zwei vergleichbare Beobachtungen eines erreichten Sichtaufrufs mit abweichender Wandmaske, unbekannter Objektidentität und unabhängig unbekannter Rückgabefeld-Herkunft](figures/d1-visibility-observation-comparison.svg)

### 1. Vergleichsplan statt erratener Historie

Ein Beobachtungsdatensatz der Version 1 enthält einen ausdrücklich
benannten Fall, Beobachtungsplan, Regelprofil und den vom Beobachter
vorgegebenen SHA-256-Digest des unabhängig abgeglichenen Ressourcenmanifests.
Erst bei übereinstimmendem Kontext werden die Aufrufe verglichen.
Die Implementierungskennung darf dabei unterschiedlich sein. Dies ist
kein neues native-Save-Schema, kein DGSS-Parser und keine Engine-Simulation;
Win64 [#177](https://github.com/ixylon88/Descent-Win64/issues/177#issuecomment-8074461947)
kann den Vergleichsvertrag später für fortgesetzte und wiederhergestellte
Läufe verwenden. Auch #97 (Vergleichsflüge) und #141 (Zeitabhängigkeiten)
bleiben unabhängig.

Der Schlüssel (t,a) besteht aus einem extern abgestimmten logischen
Tick t und einem vorab festgelegten eindeutigen Beobachtungsanker a.
Er ist nicht GameTime, FrameCount oder eine automatisch gleichgesetzte
Aufrufnummer. Ein belegter Abbruch mit Wächter-Label ist etwas anderes
als ein nicht aufgezeichneter Aufruf. Daher unterscheiden wir:

- reached: der Aufruf wurde beobachtet;
- skipped: ein konkret beobachteter Wächter verhinderte den Aufruf;
- unknown oder fehlender Datensatz: keine hinreichende Historie.

GameTime, FrameTime und FrameCount bleiben eigene Rohwerte.
Ein fehlender Schlüssel bedeutet nicht etwa, dass der Roboter
den Spieler definitiv nicht gesehen hat.

### 2. Vom Aufruf zum Ergebnis mit unabhängiger Herkunft

Für jeden erreichten Aufruf halten wir die beobachteten
Quell-/Kandidaten-Slots, Signaturen, Typen, aktuellen Referenzstatus
und eine unabhängig zugeordnete logische Objekt-ID fest. Die ID
darf nicht aus Slotgleichheit geraten werden. Bekannt leer,
vorgemerkt oder ungültig sind eigenständige Referenzbeobachtungen;
fehlende frühere Identität ist kein ungültiger Spielstand.
Auch bei einem fehlenden Gegenstück wird eine tatsächlich
aufgezeichnete Referenzauffälligkeit berichtet.

Die Aufrufparameter p0, p1, Startsegment, Radius und Flags
bleiben exakte rohe Integer. Die Folge der erfassten Segment-/
Seitenbeobachtungen enthält Pass (erster, Retry oder unbekannt),
gerichtete Seite, WID und Gateentscheidung. Sie ist entweder
als vollständig bestätigt oder nur als beobachtetes Präfix markiert.
Eine vollständig beobachtete kürzere Folge ist ein Längenunterschied;
ein abgeschnittenes Präfix lässt den Rest offen. Die Folge ist weder
automatisch die endgültige zurückgegebene Segmentliste noch der
Nachweis einer geometrisch vollständigen FVI-Strecke.

Jedes rohe Ergebnisfeld bekommt eigenständig den Wert und die
bekannte Herkunft (first/retry/live/unknown), etwa HIT_OBJECT,
Trefferslot, Treffersegment, Wandseite, Seitensegment, Punkt, Normale.
Der tatsächlich beobachtete AI-Label 0/1/2 steht separat. Das ist
wichtig, weil #286 bereits gezeigt hat, dass die FVI-Felder nicht
immer alle denselben Herkunftsdatensatz besitzen. Auch inaktive
oder alte Rohfelder werden als Rohbeobachtung verglichen, nicht
als sicher konsumierte Semantik.

Quellen an der gepinnten Revision f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[AI.C 1010–1035](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1010-L1035),
[FVI.C 895–1001](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L895-L1001),
[FVI.C 1055–1208](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1055-L1208),
[LASER.C 458–483](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L458-L483).

Sind D die Menge bekannter Unterschiede und U die Menge unbekannter
oder nicht abgeglichener Beobachtungen, dann gilt bei passendem Kontext:

- D nicht leer: different, auch wenn U ebenfalls nicht leer ist.
- D leer, U nicht leer: incomplete.
- D und U leer, nichtleere bestätigte Beobachtung: observed-equal.

Bei unpassendem Kontext steht incomparable. Dies ist keine
Wahrscheinlichkeitsaussage und kein Nachweis vollständiger
Spieläquivalenz. Ein bekannter WID-Wechsel von 6 auf 2 bleibt
beispielsweise ein Unterschied, obwohl die Herkunft des
Rückgabepunkts nicht aufgezeichnet wurde. Der Reader erzwingt
ein begrenztes striktes JSON-Schema und trennt Schemafehler
von beobachteten ungültigen Referenzen.

### 3. Nachprüfung der bereits dokumentierten historischen Befunde

Beide Forschungsbände wurden auf dokumentierte Quellfehler,
Grenzbedingungen und Kompatibilitätsfragen abgeglichen.
Zum Start lagen 39 DOS-Issues mit Label bug vor (4, 5, 7,
9–44). Für alle 36 neueren Einzelbefunde #9–44 sind passende
wechselseitige Win64-Verweise in Issue-Texten bzw. Kommentaren
über #150, #156, #175, #176, #178 und #182 vorhanden.
Der Grate-Fehler DOS #5 hat bereits den 1.5a-Fix und Win64
#114/#96; DOS #7 bleibt ausdrücklich eine bedingte Untersuchung,
mit Win64 #178 verknüpft. DOS #4 (doppelte PIG-Soundtabelle)
war bereits als Vermutung erfasst, die passende Win64-Aufgabe
fehlte jedoch. Kein Anspruch auf lückenlose Neuprüfung des
gesamten ursprünglichen Codes; die Stichprobe besteht aus den
belegten und prüfenswerten dokumentierten Forschungsbefunden
sowie gezielten Quellnachprüfungen.

Vier bislang nicht einzeln erfasste Logikfehler sind nun in
Descent mit eigenständigen bug-Issues und gezieltem Fix-PR
gegen patch15a nachgeführt.

| Befund | Quelle und Wirkung | DOS |
| --- | --- | --- |
| EXP-01 (#173) | Die radiale Wandexplosion hat keinen Parent. Der Robotertypfilter setzt dennoch einen Parent voraus, bevor er Entfernung/Sicht prüft. FIREBALL.C 152–195, 1259–1274. Bereits früher auch mit DOS-Instruktionen statisch belegt, kein Laufzeitnachweis. | [#45](https://github.com/ixylon88/Descent/issues/45) |
| EXP-02 (#168) | Negativer Waffen-Lebenswert erreicht zuerst den radialen Effekt im Controller und nach normaler Rückkehr nochmals im äußeren Objektupdate – vor dessen Löschwächter. LASER.C 911–920, OBJECT.C 1917–1996, FIREBALL.C 274–303. | [#48](https://github.com/ixylon88/Descent/issues/48) |
| EXP-03 (#167) | Verschwinde-Effekt bei L ≤ 0, allgemeine Entfernung bei L < 0: genau null und anschließender positiver Zeitschritt können zwei Effektanforderungen erzeugen, falls das Objekt erhalten bleibt. POWERUP.C 194–216, OBJECT.C 1917–1996. | [#47](https://github.com/ixylon88/Descent/issues/47) |
| DW-05 (#126) | Die Zugangsroutine der aktiven Türliste setzt ihre Kapazitäts-/Reservebedingung nicht vor dem Anlegen durch. WALL.H 108, WALL.C 462–466, 561–565, 619–635. Kein Nachweis einer vollen Liste im üblichen Kampagnenablauf. | [#46](https://github.com/ixylon88/Descent/issues/46) |

EXP-02 betrifft zwei Effektanforderungen innerhalb desselben
Updates, EXP-03 dagegen den Gleichstandsgrenzfall zweier
aufeinanderfolgender Updates. Die Zahl der Anforderungen ist
nicht die Zahl erfolgreich erzeugter Fireballs oder abgespielter
Sounds. DW-05 betrifft den sicheren Zugang zur Liste und ist
unabhängig von falscher Timerzuordnung und beiden
Iterationsfehlern aus #287. Alle vier sind Quellenbefunde mit
jeweils bedingter Ausführung, keine beobachteten Abstürze.
Die neueren Türfehler und DOS-Referenz bleiben unverändert.

Win64: [#183](https://github.com/ixylon88/Descent-Win64/issues/183#issuecomment-8074463554)
für Explosions-/Lebensdauerfehler, [#182](https://github.com/ixylon88/Descent-Win64/issues/182#issuecomment-8074464490)
für Kapazitätszulassung von Türen. Alle DOS-Tickets sind
mit dem Forschungs-PR und den jeweiligen Audits verbunden.

Prüfenswerte, aber nicht als bewiesener Retail-Fehler
eingestufte Altbefunde wurden ebenfalls nachvollziehbar
nachgetragen: [#184](https://github.com/ixylon88/Descent-Win64/issues/184)
für PIG-Doppelstruktur (DOS #4 bleibt vorläufig), Initialisierung
der Morph-Punktquellen, initialisierte LOD-Ersatztexturanzahl
und abweichende Roboterei-Radiuswahl (letzteres bereits in
Win64 #103 ausdrücklich übernommen). #183 enthält außerdem
Typdomäne der generischen Ablaufsuche, Smart-Kind-Ancestry,
fehlende Identitätskontinuität verzögerter Zielreferenzen,
achsenabhängige Rotationsdämpfung und nicht gespeicherte
Wandexplosionshistorie. Die Referenzunterschiede persistenter
Treffer/Elternbeziehungen sind in
[#138](https://github.com/ixylon88/Descent-Win64/issues/138#issuecomment-8074469371),
die nur lokale Homing-Neuzuweisung aus #180 in
[#141](https://github.com/ixylon88/Descent-Win64/issues/141#issuecomment-8074466179)
ergänzt. D2-Bombenzähler bleibt im dafür vorgesehenen #67,
nicht im D1-Patch. Asymmetrien, FPS-Eigenheiten,
Kommentarabweichungen und bloße arithmetische Holds
werden nicht automatisch als neue DOS-Bugs gewertet.
Aktueller Win64-Port muss in den Audits erst untersucht werden.

### 4. Reproduktion und nächster Schritt

Python 3.12.16: 49 synthetische Vergleiche und Schemagrenztests
des Beobachtungs-Comparators bestanden. Generiertes synthetisches
JSON tatsächlich über den Datei-Reader verglichen: observed-equal.
Zusätzlich: sieben exakt gepinnte Git-Quellblobs, 64 geordnete
Quellenanker und 14 abstrakte Nachprüfungen der historischen
Befunde (Detached-Source-Modus). Frühere DOS-Binary-Belege
sind historische Berichte; sie wurden hier nicht erneut ausgeführt.
Inkscape 1.4: SVG gerendert und betrachtet.
[Technischer Vertrag und Audit-Ledger](../file-formats/D1_VISIBILITY_OBSERVATIONS.md),
[Werkzeuganleitung](../../modern/tools/README.md#d1-visibility-observation-records).
Keine realen Laufzeitdaten, keine private Referenzdatei, kein neuer
lokaler C89-Gesamttest, kein produktiver Editor-Eingriff und keine
neue Schreibfreigabe. CI wird unabhängig geprüft.

**Nächster Schritt:** kleine explizite Beobachtungspläne für
einzelne wiedererreichbare KI-/FVI-Aufrufe erarbeiten und die
Capture-Punkte für DOS-Referenz und Win64 getrennt spezifizieren.
Vor einer Instrumentierung die semantische Zuordnung von
Rückgabefeldern und tatsächlich konsumierten Werten sowie die
Auswirkungen der Beobachtung selbst (Render- und Timing-Seiteneffekte)
abgrenzen. Erst danach echte vergleichende Läufe vorsehen.


## PR #289 – Konkrete Beobachtungspunkte für Laufzeitvergleiche

[PR #289](https://github.com/ixylon88/DescentMaster-Revival/pull/289)
verortet die Beobachtungen aus #288 nun in beiden tatsächlichen
Quellcodebeständen. Als Referenz dienen DOS
[`f6fb1c30`](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN)
und Win64
[`4aeaec9d`](https://github.com/ixylon88/Descent-Win64/tree/4aeaec9d1e4cc07ff8a14881414dd2e1468e0a88/src).
Die englische [Detailreferenz](../file-formats/D1_VISIBILITY_CAPTURE_POINTS.md)
enthält den konkreten Messstellenplan samt Quellenbereichen und
vorgeschlagenen Akzeptanzkriterien. Noch kein eingebauter Tracer.

![Zwei getrennte Laufzeitpfade mit gemeinsamen Fallankern, belegten Wächtern, tatsächlichen FVI-Pässen und getrennten Verbrauchern](figures/d1-visibility-capture-points.svg)

### 1. Wann und wo wird beobachtet?

DOS rendert gegebenenfalls vor der neuen FrameTime, verarbeitet Eingaben,
erhöht GameTime und verarbeitet Wände/Trigger; danach erfolgt ein
gemischter Objektlauf. Win64 arbeitet dagegen mit dem festen 60-Hz-
Simulationstick (1092 bzw. 1093 Einheiten) und eigenen Roboter-,
Reaktor-, Projektil- und Generatorphasen. Der logische Vergleichsanker
ist daher ausdrücklich kein Gleichsetzen beider FrameCount-Werte.
GameTime, Delta und Render-/Homing-Zähler bleiben getrennt. Win64-
Zeitwerte außerhalb des signed-32-Bit-Bereichs werden nicht gekürzt;
in v1 bleiben sie unbekannt, die native Beobachtung bleibt separat.

| Grenze | DOS | Win64 |
|---|---|---|
| T0/T1 | GAME.C:3969–4047; OBJECT.C:1901–1952, 2034–2062 | flight_simulation.cpp:184–360; d1_robot_contact.cpp:220–275 |
| R0/D0 | RENDER.C:827–839, 1763, 2016; FVI.C:1151–1169 | d1_homing.cpp:102–127; d1_doors.cpp:253–298; d1_doorway.cpp:21–38 |
| A0/A1 | AI.C:2703–2778, 1829–1905, 993–1016 | d1_robot_ai.cpp:243–409; d1_collision.cpp:550–557 |
| A2/H0/H1 | AI.C:1016–1036; LASER.C:458–729, 827, 956 | d1_collision.cpp:517–535; d1_homing.cpp:96–172 |
| F0–F6 | FVI.C:881–1001 und 1022–1310 | d1_collision.cpp:386–466 und 573–632 |

Ein tatsächlich ausgeführter Wächter belegt einen ausgelassenen
Aufruf; ein fehlendes Protokoll nicht. Wiederverwendete
DOS-Sichtinformation (Memo-Flag) ist kein zweiter FVI-Aufruf.
Bei der DOS-Waffenmündungs-Korrektur ist die Richtung schon vor
dem Ausweichen des Strahlbeginns berechnet; Win64 wählt einen
separaten Mündungs-Sweep und berechnet die Richtung später.
Zielschätzung und effektives Strahlenende sind getrennt zu beobachten.

Die Win64-Kontaktliste enthält den Piloten an Index 0, bei Nahkämpfern
weitere Nahkampfroboter, den Reaktor und nichtfeindliche Schüsse für
Sicht; danach wird sie für die Bewegung verkürzt. DOS durchläuft
stattdessen die Objektverkettungen der Segmente. Kontaktindex und
Objektslot sind nicht automatisch dieselbe Identität. Die Renderliste
für die Zielsuche bleibt von KI-Sicht und physischem Kontakt getrennt;
der genaue Win64-Produzentenhook bleibt noch zu qualifizieren.

### 2. Rohwert, Herkunft und Verbrauch

Für einen erreichten FVI-Aufruf beobachten wir den tatsächlich
übergebenen Strahl, die geordneten Kandidaten und nur die wirklich
ausgewerteten Tür-/Transparenzentscheidungen. Die DOS-WID-Maske
ist kein aus dem Win64-Boolean rekonstruierbarer Wert.
Erster Pass und Radius-0-Wiederholung teilen den Aufrufanker,
haben aber getrennte Ergebnisherkunft. Der endgültige Rückgabepfad
ist nicht die Liste aller besuchten Segmente.

Die Roboter-KI benutzt eine Viertel-Einheiten-Abfrage mit
Objektprüfung und entscheidet anhand des Treffertyps (gegebenenfalls
Spielerobjekt), danach anhand des Sichtwinkels. Die Homing-Abfrage
nutzt dagegen Radius 0x10 ohne Objektprüfung. Die Wahl des
Startziels und die spätere lokale Zielverfolgung bzw. Ersatzsuche
werden einzeln erfasst. Unbeschriebene oder nicht eindeutig
zuordenbare Felder bleiben unbekannt; sie dürfen nicht extra
gelesen, initialisiert oder mit Null erfunden werden.
Zusätzliche Diagnosemetadaten wie verbrauchte Felder, Rückgabepfad
und Rekursionstiefe sind noch kein Schema-v1-Formatwechsel.

### 3. Vier kleine geplante Laufzeitfälle

- A: geschlossene und geöffnete Tür, je tatsächlich erreichte
  Sichtabfrage eines identifizierten Roboters; Strahl, Gate und Label.
- B: beobachteter KI-Wächter und später tatsächlich ausgeführter
  Aufruf; unterscheide übersprungen, wiederverwendet und unbekannt.
- C: Homing-Startziel, Halten und erneute Zielsuche nach natürlichem
  Verlust; Reihenfolge, Identität, Dot, echte Sichtabfrage und Lenkziel.
- D: getrennte physische Spielerbewegung mit angeforderter
  Segmentliste; vergleiche Besuchsfolge und bekannten Rückgabepfad
  unabhängig von den Sichtabfragedatensätzen.

Diese Fälle zunächst innerhalb jeder Implementierung unverändert
und nach Wiederherstellung vergleichen. Erst danach DOS und Win64
mit gemeinsamem Fall, Ressourcen und explizitem Regelprofil.
Nicht nachträglich Positionen angleichen, keine Abfrage wiederholen,
um scheinbar vergleichbare Daten zu erhalten.

### 4. FVI-07: der falsche Kopierindex

Ein weiterer belegter historischer Logikfehler steckt in
[FVI.C:1177–1207](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1177-L1207):
Beim Kopieren des Pfades eines ausgewählten rekursiven Treffers
prüft die Schleife den unveränderten Index der Besuchssuche statt
des fortschreitenden Kopierindex. Ist der Wächter von Anfang an
falsch, wird auch ein gültiger Kindpfad ausgelassen; ist er wahr,
begrenzt nur die Zielkapazität die Kopie statt der logischen Länge
der Quelle. Das kann den initialisierten logischen Präfix verlassen.
Ein physischer Array-Überlauf oder tatsächlich beobachteter Absturz
ist daraus nicht bewiesen. Die benachbarte NONE-Verzweigung prüft
den richtigen fortschreitenden Index.

Win64
[d1_collision.cpp:433–445](https://github.com/ixylon88/Descent-Win64/blob/4aeaec9d1e4cc07ff8a14881414dd2e1468e0a88/src/core/d1_collision.cpp#L433-L445)
behält absichtlich den historischen Wächter bei, begrenzt die Kopie
aber durch die tatsächliche Vektorlänge. Das Auslassen kann
also eine Kompatibilitätsregel bleiben, ohne den uninitialisierten
Teil zu kopieren. Eine vollständige Korrektur ist eine eigene
Regelprofil-/Patchentscheidung. Verfolgt als
[DOS #49](https://github.com/ixylon88/Descent/issues/49) für
`patch15a` sowie im
[Win64-Audit #178](https://github.com/ixylon88/Descent-Win64/issues/178).
Die bisherigen DOS-Issues geprüft; kein Duplikat.

Weitere tatsächliche Win64-Quellqualifikationen im gleichen Audit:
FVI-03 prüft den fehlgeschlagenen Geradenlöser, FVI-04 übernimmt
den vollständigen Treffer, FVI-06 leert den angeforderten Pfad.
FVI-05 behält beim Retry den ersten Typ mit teilweise ersetzten
Feldern; FVI-01/02 behalten historische Kontaktarithmetik.
Bei Türen bleiben DW-01 (übernommene Wartezeit) und DW-04
(übersprungener Nachfolger) bewusst erhalten, die Kapazitätsgrenze
wird geprüft. Siehe [Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182).
Keine dieser Port-Quellbeobachtungen ist bereits ein ausgeführter
Port-Regressionsnachweis.

### 5. Die Beobachtung darf das Spiel nicht verändern

Der vorgeschlagene Beobachter kopiert nur bereits berechnete
und initialisierte Werte in vorab begrenzten Speicher. Keine
zusätzlichen FVI-, Geometrie-, Textur-, Render-, Zufalls- oder AI-Aufrufe;
keine I/O-Operationen im heißen Pfad. Verlorene Einträge werden als
unbekannt bzw. nachweislicher Präfix markiert. Nicht die Simulation
anhalten, wenn der Diagnosespeicher voll ist.

Bei DOS kann selbst die zusätzliche Rechenzeit das nächste FrameTime
verändern. Zukünftig müssen gleiche Eingaben ohne Beobachter,
mit deaktiviertem und aktiviertem Beobachter sowie bei absichtlich
begrenztem Speicher verglichen werden. Native Zeitverläufe und
ein separater expliziter Replay-Versuch sind zu unterscheiden.
Der heutige Test ist noch kein Beweis zeitneutraler Instrumentierung.

Lokal mit Python 3.12.16 geprüft: 14 exakt gepinnte Git-Blobs,
84 Quellanker (39 DOS, 45 Win64), 10 synthetische Kontrollen
der Erfassungsregeln, 49 bestehende Vergleicher-/Schemakontrollen.
[Werkzeug und Reproduktion](../../modern/tools/README.md#d1-visibility-capture-points).
SVG mit Inkscape 1.4 gerendert und visuell geprüft.
Keine tatsächliche Engineausführung, kein neuer Save-Test,
keine Schreibfreigabe. CI wird gesondert beurteilt.

**Nächster Schritt:** kleinsten tatsächlichen Aufrufbeobachter
für einen gewöhnlichen Einzelspieler-Fall spezifizieren/integrieren,
zunächst an Wächter, Aufrufgrenze und Verbraucher. Danach die
Renderlisten-Publikation, Zeitzuordnung und rekursive innere
FVI-Instrumentierung qualifizieren. Die Vergleichsflüge
[Win64 #97](https://github.com/ixylon88/Descent-Win64/issues/97)
und Wiederherstellungsvergleiche
[#177](https://github.com/ixylon88/Descent-Win64/issues/177)
bleiben getrennte Experimente.

## PR #290 – Minimaler Laufzeitbeobachter: erste tatsächlich ausgeführte KI-Erfassung

[PR #290](https://github.com/ixylon88/DescentMaster-Revival/pull/290)
setzt den Messstellenplan aus #289 erstmals an einem realen
Simulationspfad um. Die bewusst kleine Implementierung liegt im
eigenständigen
[Win64-PR #185](https://github.com/ixylon88/Descent-Win64/pull/185)
(Teststand `dce6440e3acd5841f3133166b3e6ed836d382244`,
Basis `4aeaec9d1e4cc07ff8a14881414dd2e1468e0a88`).
[Technische Detailreferenz](../file-formats/D1_VISIBILITY_CALLER_OBSERVER.md).

![Minimaler seitlicher Beobachtungspfad mit getrennten Wächtern, tatsächlichem Aufruf und Verbraucher; Überlauf stoppt nur die Diagnose](figures/d1-visibility-minimal-caller-observer.svg)

### 1. Was der Beobachter wirklich tut

Ein standardmäßig inaktiver, fest begrenzter Puffer beobachtet einen
explizit gewählten gewöhnlichen Level-Roboter (maximal 64 Einträge).
Der diagnostische native Slot ist noch keine implementierungsübergreifende
Identität. Kein Benutzerschalter, kein Exportformat und keine neue
Spielstandseigenschaft. Nach dem expliziten Start werden nur tatsächlich
belegte Werte kopiert. Frühe Wächter (z. B. Intervall, deaktivierte KI,
Animationsvorschau) liefern ohne Routine-Sichtaufruf einen Guard-Datensatz.
Bei erreicht und abgeschlossen geloggtem Aufruf werden realer Ursprung,
Endpunkt, Startsegment, Kontaktanzahl und Nahkampfargument beobachtet.
Danach werden die wirklich in der KI verwendeten Werte festgehalten:
geschätztes Ziel, Richtung, Dot, Schwelle, vorherige und neue Sichtklasse,
unmittelbare Zielpose.

Wenn der Routine-Aufruf durch den Pilot-/Distanzwächter kurzgeschlossen
wird, kann die KI dennoch einen Sichtwert konsumieren. In diesem Fall
bleibt der Aufrufdatensatz leer, der Verbraucher ist aber beobachtet.
Eine Vorschau kann eine andere Sichtabfrage enthalten; die Erfassung
macht keine Aussage darüber. Boss-, Reaktor-, Homing-, Mündungs- und
innere FVI-Aufrufe bleiben ausdrücklich außerhalb dieses ersten Fensters.

### 2. Speichergrenze und Nichtbeeinflussung

| Status | Bedeutung |
|---|---|
| Idle | Standard: kein gestartetes Fenster. |
| Recording | Einträge bis zur gewählten Grenze. |
| Stopped | Bewusst abgeschlossen. |
| Overflow | Ein weiterer Eintrag passt nicht mehr; Präfix bleibt, nur Aufnahme stoppt. |
| Interrupted | Reset oder Neubindung beendet die aktive Aufnahme. |

Ein exakt gefüllter Speicher bedeutet noch keinen Verlust. Erst der
nächste nicht mehr aufnehmbare Eintrag markiert Overflow. Der Präfix
bleibt lesbar; fehlende Aufrufe sind unbekannt, nicht übersprungen.
Die Erfassung liest keine Uhr, ruft weder Geometrie, Textur-/Wandprüfung,
RNG noch Simulation zusätzlich auf und schreibt keine Spieldateien.

### 3. Tatsächlich ausgeführter Test (synthetische Szene)

Mit einer erfundenen viersegmentigen Testgeometrie wurden im
portablen Win64-Kern je 32 gewöhnliche Roboter-/Projektilschritte unter
vier Bedingungen ausgeführt: standardmäßig aus, explizit beendet,
aktiv und absichtlich kapazitätsbegrenzt. An jedem Schritt stimmten
die öffentlich beobachtbaren Bewegungszustände von Roboter und Pilot,
KI/Pfad, Gelenke, Schild-/Kontakt-/Waffenergebnisse und die Zahl der
tatsächlichen Wand-Callbacks überein. 30 Intervallwächter wurden
beobachtet; beim nativen Waffenzählerstand 30 erfolgte der erste
erreichte Sichtaufruf (und war blockiert).

Eine zweite kleine Szene lieferte tatsächlich für offene Sicht
die Sichtklasse 2, für blockierte Sicht 0. Frühe Wächter ohne
Verbraucher wurden getrennt vom Pilot-Kurzschluss mit Verbraucher
Label 0 erfasst. Auch Slotfilter, ungültige/wiederholte Starts,
Kapazitätsgrenze und Reset/Neubindung wurden geprüft.

Das ist weder ein ausgeführter DOS-Lauf noch ein Reallevel-Test,
kein vollständiger RNG-Vergleich, kein Vergleich mit einem aus
dem Quelltext herauskompilierten Beobachter und insbesondere kein
Beweis zeitneutraler Messung. Die DOS-FPS-Rückwirkung bleibt offen.
Bewusst keine alte Diagnosesicherung als heutiges Testergebnis
verwendet.

### 4. Grenze zu Beobachtungsversion 1

Aus `clear = true` darf kein FVI-HIT_NONE erfunden werden: die
Routine akzeptiert auch einen Treffer auf den Pilotenkontakt.
`clear = false` ist wiederum nicht automatisch ein Wandtreffer.
Die inneren FVI-Pässe, Hit-Felder samt Herkunft, Türmasken und
Kontaktidentitäten sind noch nicht erfasst. Der native Waffenzähler
ist nicht DOS FrameCount und nicht der vereinbarte externe
Tick. Ein früher Wächter ist ein belegtes skipped, eine fehlende
Aufzeichnung unknown. Die Kurzschluss-Verbraucherinformation
gehört als separate Diagnosemetadaten erhalten, denn v1 akzeptiert
bei skipped keinen Verbraucherpayload.

Keine v1-Formatänderung, keine native Speicherformatänderung und
keine neue historische Fehlerbehauptung. Die bestehenden Audits
[Win64 #97](https://github.com/ixylon88/Descent-Win64/issues/97),
[#177](https://github.com/ixylon88/Descent-Win64/issues/177) und
[#178](https://github.com/ixylon88/Descent-Win64/issues/178)
werden fortgeführt.

### 5. Reproduktion und Ausblick

Lokaler GCC 14.2.0 mit C++17 und strengem Warnungsprofil:
portablen Kern und neues Ressourcen-unabhängiges Testprogramm
gebaut und ausgeführt; PASS. 80 abgelegte Basisdateien auf Git-Blob-
Identität geprüft, alle zehn geänderten Port-Dateien gegen den
endgültigen PR-Kopf verifiziert. Quellheader-Prüfung bestand
in der abgetrennten Teilmenge (84 indexierte Dateien, drei
Testmethoden); 49 bisherige v1-Schemakontrollen bestanden separat.
Die
[Win64-Anleitung](https://github.com/ixylon88/Descent-Win64/blob/dce6440e3acd5841f3133166b3e6ed836d382244/docs/robot-sight-capture.md)
enthält den genauen Compiler-Aufruf und den neuen CTest
`robot-sight-capture`. Win64-[CI-Lauf 51845043973](https://github.com/ixylon88/Descent-Win64/actions/runs/51845043973)
meldet beide Jobs als fehlgeschlagen, ohne protokollierte Schritte
oder verfügbare Logs. Ursache nicht belegt; Implementierungs-PR bleibt Entwurf.
SVG mit Inkscape 1.4 gerendert
und überprüft. Kein lokaler CMake-/Windows-Build, keine realen
Spieldaten oder Tests der DOS-Referenz.

**Nächster Schritt:** den äußeren Fall-/Profil-/Ressourcenkontext,
logische Identitäten und native Zeitwerte verbindlich zuordnen
und eine unabhängige Projektion auf die vorhandenen v1-Felder
aufbauen. Danach tatsächliche innere FVI-Aufrufgrenzen und die
DOS-Seite qualifizieren, ohne die noch unbekannten Werte zu
erraten.

## Nächste Forschungsarbeit zu Issue #54

1. Die verbleibenden semantischen Voraussetzungen im vereinbarten
   expliziten Installationskontext qualifizieren oder nicht unterstützte
   Varianten ausdrücklich zurückstellen. Die historische Herkunft bleibt
   von gegenwärtiger stabiler Verzeichnis-/Dateiidentität getrennt; keine
   automatische Akzeptanz durch bloß plausible Geometrie.
2. Den jetzt vorhandenen nativen Lesekontext für die spätere
   Aktivierung abgrenzen: auf Linux nur beobachtete Stabilität,
   auf Win32 gewöhnliche konkurrierende Schreib-/Löschzugriffe
   bis zum Schließen ausgeschlossen. Plan und temporäre Kopie teilen einen Lesekontext; seit PR #197
   bleibt sogar der ursprüngliche Stage-Datenhandle bis Finish
   geöffnet. PR #198 untersucht dazu eine handle-gebundene
   No-Clobber-Rotation mit modellierter Rückabwicklung und separatem
   modernem Win32-Fähigkeitstest. PR #199 verbindet die gehaltenen
   Streams in einem separaten experimentellen Kontext und führt
   einen ausschließlich lesenden Recovery-Klassifikator ein. PR #200
   führt einen experimentellen, persistenten Intent und native
   Prozessabbruchtests ein. PR #201 spezifiziert einen reservierten
   Intent-Leaf, rein lesende Entdeckung und ein explizit bestätigtes,
   frisch überprüftes Rückführungsangebot. PR #202 erweitert dies
   um die explizit bestätigte, no-replace Archivierung des gehaltenen
   Intents mit unveränderten Spielstandobjekten. PR #203 prüft
   zwei echte DGSS-Kandidaten und unabhängig aufgelöste Ressourcen
   gemeinsam, jedoch noch ohne Receipt-Bindung oder Move. PR #204
   bindet die Rollen, vollständigen Spielstand-Hashes und die DGSS-Prüfung
   an dieselben gehaltenen Streams und beobachtete lokale Verzeichnisleaves.
   PR #205 prüft zusätzlich eine unabhängig übergebene Save-Änderungsabsicht
   auf denselben Streams; PR #206 ergänzt den unabhängigen Restore-Quellpfad,
   vollständigen Kopiervergleich und erneute Quellbeobachtung. PR #207
   ergänzt den kanonischen Schema-2-Codec mit unabhängiger Absicht;
   PR #208 ergänzt die exklusive native Receipt-Ablage nach gemeinsamer
   Paar-, Absichts- und Evidenzprüfung eines bereits vorhandenen Stages.
   PR #209 prüft die persistierte Schema-2-Absicht lesend erneut.
   PR #210 trennt das Gap-Angebot von einer ausdrücklich gewählten,
   frisch überprüften Bestätigung; noch ohne Move.
   PR #212 ergänzt die lesende Bestätigung der beiden terminalen
   Archivangebote anhand desselben explizit ausgewählten Archivziels.
   PR #213 bindet die explizite Auswahl an einen frischen gehaltenen
   Scope und einen einzigen no-replace Receipt-Rename mit Endbefund.
   PR #214 ergänzt den explizit bestätigten, handle-gebundenen
   Gap-Rückführungs-Move mit beobachtetem Endbefund.
   PR #219 verbindet die Stage-Erzeugung und Schema-2-Receipt-Ablage
   in einem strikt gehaltenen Scope (Save und Restore).
   PR #220 ergänzt die experimentelle gehaltene Vorwärtsrotation
   ohne automatische Rückführung. PR #221 ergänzt definierte reale
   Prozessabbrüche auf diesem vollständigen experimentellen Pfad.
   PR #222 ergänzt vollständige volatile Ressourcenfingerprints für
   die Bestätigung bzw. explizite Ausführung von Recovery-Angeboten.
   PR #223 definiert und prüft den Schema-3-Codec für persistente
   Ressourcenidentität. PR #224 ergänzt die native durchgehende
   Erfassung/Ablage vor jeder Rotation. PR #225 ergänzt die lesende
   Schema-3-Recovery mit frischem persistentem Ressourcenvergleich.
   PR #226 ergänzt die durchgehende Vorwärtsrotation mit wiederholter
   Manifestprüfung. PR #227 ergänzt die reale Schema-3-Prozessabbruchmatrix
   und frische lesende Manifestprüfung. PR #228 ergänzt die rein lesende
   Schema-3-Gap-Bestätigung. PR #229 ergänzt die experimentelle
   V3-Rückführung mit erneuter Manifestprüfung. PR #230 ergänzt die rein
   lesende V3-Archivbestätigung. PR #231 ergänzt die experimentelle
   tatsächliche V3-Receipt-Archivierung mit erneuter Manifestprüfung.
   PR #232 prüft die an der Wurzel beginnende Präfixkette isoliert;
   PR #234 integriert sie in die experimentellen Schema-3-Scopes. Die kompakte öffentliche Übersicht
   der weiteren Arbeitspakete steht in der
   [Haupt-README](../../README.md#where-the-project-stands). Produktions-UI,
   verbleibende Namespace-Grenzen, vollständige Recovery-Validierung, persistente
   Archivgrenzen, Stromausfall und Legacy-/Dateisystemgrenzen bleiben offen;
   keine voreilige Editor-Schreibfreigabe.
3. Fünf Rückspeicherungen aus Runde 1 ausgewertet; den einen
   HOLD_ALTERNATIVE-Fall anhand des ursprünglichen KI-Pfadvertrags
   erklärt: beide Übergangspunkte bitgenau rekonstruiert (PR #195).
   Das enge C89-Prädikat ist umgesetzt (PR #196); alle fünf
   Rückspeicherungen passieren nun die räumliche Voraussetzung, die
   Rohbefunde bleiben erhalten. Identität und Edit-Integrität bleiben
   separat offen. Reload aller fünf vom Nutzer bestätigt; zeitliche
   Simulation, FVI-Fallbacks und Cache-Historien getrennt abgrenzen.

Die Untersuchung ist eine ressourcenabhängige Snapshot-Validierung,
keine vollständige Engine-Simulation. Verwendete Originalspieldaten
verbleiben privat; veröffentlichte Werkzeuge müssen Eingabepfade
parametrisieren. Neue Befunde, Diagramme und belegte Testergebnisse
werden im selben technischen PR hier ergänzt und mit ihren
Detailreferenzen verknüpft.


### PR #302 – Historische Kollisionsreaktion und verbleibende Laufzeitvergleiche

[Research-Issue #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) bündelt die ausstehenden historischen Laufzeitvergleiche. Der lokale DOS-Messzeuge [DOS #50](https://github.com/ixylon88/Descent/issues/50) bleibt der erste begrenzte Messschritt; die bestehenden Einzelbugs und Win64-Audits bleiben eigenständig.

Die seit PR #291 verlinkten Fortsetzungen werden vollständig bewahrt. Der jüngste Stand der unabhängigen Geometrie ist [PR #300](D1_FVI_GEOMETRISCHE_REFERENZ.md). Die neue [bebilderte Fortsetzung zur historischen Kollisionsreaktion](D1_HISTORISCHE_KOLLISIONSREAKTION.md) und [technische Detailreferenz](../file-formats/D1_WALL_RESPONSE_BOUNDARIES.md) unterscheiden Dreiecks- und radiale Kantennormale, Trefferzeit und historisch geschätzte Restzeit, Handler-Zustand, unmittelbare Reaktionsgeschwindigkeit sowie Ganzframe-Rekonstruktion und späte Positionskorrekturen. 102401 vorgegebene axiale Kontaktpositionen mit je drei Reaktionsvarianten geprüft; sieben historische und ein aktueller Win64-Quellblob verifiziert. Modell- und Quellbefunde, keine DOS-/Win64-Laufzeitmessung. [PR #302](https://github.com/ixylon88/DescentMaster-Revival/pull/302) · [Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178) · [DOS #52](https://github.com/ixylon88/Descent/issues/52).


### PR #303 – Objekt- und materialabhängige Wandreaktionen

Die [bebilderte Fortsetzung](D1_OBJEKT_MATERIAL_KOLLISION.md) und [technische Detailreferenz](../file-formats/D1_WALL_MATERIAL_CALLBACKS.md) trennen Aufprall und Scrape, Spieler-Schadensrate und Projektil-Volatilität, Tür-/Overlay-Reihenfolge, Überleben und Wandbindung. Zwei neue DOS-Quellbugs: [COL-01 / DOS #53](https://github.com/ixylon88/Descent/issues/53), gültige Wand 0 wird vom Cleanup verworfen (bedingte Initialisierungs-/Zählerspur separat); [COL-02 / DOS #54](https://github.com/ixylon88/Descent/issues/54), Wandfreigabe prüft die gespeicherte Objektsignatur nicht und kann die Restzeit eines anderen Projektils verändern. Beide für patch15a, nicht im Originalspiel beobachtet. Aktueller Win64-Pfad speichert die Bindung im lebenden Projektil; [Audit #182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183), [#141](https://github.com/ixylon88/Descent-Win64/issues/141). 12 DOS- und 7 Win64-Quellblobs verifiziert, datenfreie Material-, Callback- und Identitätsmodelle sowie vorheriges Wandreaktionsmodell bestanden. Keine Spieleausführung oder Schreibfreigabe; Laufzeitvergleich [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) bleibt offen. [PR #303](https://github.com/ixylon88/DescentMaster-Revival/pull/303).


### PR #304 – Objekt-Objekt-Kollisionen und Impulsübertragung

Die [bebilderte Fortsetzung](D1_OBJEKT_OBJEKT_IMPULS.md) und [technische Detailreferenz](../file-formats/D1_OBJECT_CONTACT_IMPULSES.md) unterscheiden FVI-Radius, Handlerpunkt, vollständige Relativgeschwindigkeit, Empfängerregeln, Kraftschaden, Rotationswirkung, Persistenz und Ganzframe-Rekonstruktion. Die Viertelung des Spielerimpulses erzeugt bewusst keine allgemeine Impulserhaltung. Drei eigenständige DOS-Quellbefunde für patch15a: [COL-03 / DOS #55](https://github.com/ixylon88/Descent/issues/55) fehlende Zielgeneration bei persistentem Projektil, [COL-04 / DOS #56](https://github.com/ixylon88/Descent/issues/56) typfremde Kontrollunion bei Ramm-Abschusspunkten, [COL-05 / DOS #57](https://github.com/ixylon88/Descent/issues/57) fehlende Ignore-List-Kapazitätskontrolle bei freien Proximity-Retries. Bedingte Zustands-/Grenznachweise, keine beobachteten Retail-Fehlersequenzen oder Abstürze. Aktueller Port: append-basierte Robotererzeugung, dynamische Ignore-Vektoren und bewusst rekonstruierte historische Punktezuordnung; [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156), [#183](https://github.com/ixylon88/Descent-Win64/issues/183), [#178](https://github.com/ixylon88/Descent-Win64/issues/178), [#141](https://github.com/ixylon88/Descent-Win64/issues/141). 9 DOS- und 6 Win64-Quelltexte anhand gepinnter Blob-IDs identisch abgerufen; datenfreier V8-Prüfer mit 240 Impulsfällen und weiteren Kontrollfällen bestanden. Lokale Shell/SVG-Rasterprüfung nicht verfügbar, keine Originalausführung; [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) Laufzeitstatus bleibt offen. [PR #304](https://github.com/ixylon88/DescentMaster-Revival/pull/304).


### PR #305 – Radiale Explosion, Abschirmung und Eigentümeridentität

Die [bebilderte Fortsetzung](D1_RADIALE_EXPLOSION_UND_SICHT.md) und [technische Detailreferenz](../file-formats/D1_RADIAL_EXPLOSION_EXPOSURE.md) trennen Allokation, schnellen Abstand, linearen Schadens-/Kraftabfall, Wandklassifikation, tatsächlichen FVI-Radius, Empfänger- und Urheberregeln. Die Explosionssicht nutzt ganze transparente Wände (nicht die Texel des Projektiltests); bei Feuerbällen reduziert FVI den angeforderten Rohwert 16 auf 0, während der inspizierte Win64-Pfad 16 beibehält. Keine beobachtete Trefferabweichung behauptet. Drei separat erfasste DOS-Befunde für patch15a: [EXP-04 / DOS #58](https://github.com/ixylon88/Descent/issues/58), bereits früher festgehaltene, nun separat erfasste Rotationsasymmetrie bei eigener Explosion; [EXP-05 / DOS #59](https://github.com/ixylon88/Descent/issues/59), ungeprüfte aktuelle Elternslot-Identität; [EXP-06 / DOS #60](https://github.com/ixylon88/Descent/issues/60), unzulässige Nullzeiger-Indexbildung bei tödlichem Schaden ohne Urheber. Win64 reproduziert die Rotationsasymmetrie ausdrücklich, der untersuchte append-basierte Roboterpfad vermeidet die konkrete Slot-Wiederverwendung, und die Einzelspieler-Schadensroutine enthält die Nullzeigersubtraktion nicht. [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183), [#178](https://github.com/ixylon88/Descent-Win64/issues/178), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#156](https://github.com/ixylon88/Descent-Win64/issues/156). 13 DOS- und 7 Win64-Quellblobs bytegenau bestätigt; datenfreie Abstands-, Sicht-, Rotations-, Identitäts- und Allokationsmodelle sowie die drei vorherigen Kollisionsprüfer lokal bestanden. Beide SVGs aus #304 und #305 lokal gerastert und kontrolliert. Keine Originalspielausführung; [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) bleibt offen. Nächster Schritt: Smartbomben-Kinder, Zufallsreihenfolge und Eigentümerweitergabe. [PR #305](https://github.com/ixylon88/DescentMaster-Revival/pull/305).


### PR #306 – Smartbomben-Kinder, Zufallsreihenfolge und Erzeugungsframe

Die [bebilderte Fortsetzung](D1_SMART_KINDER_LAUFZEIT.md) und [technische Detailreferenz](../file-formats/D1_SMART_RUNTIME_CONTRACTS.md) verbinden #169/#170/#180 mit der Radialwirkung aus #305: erst wirkende Explosion, dann geordnete Zielmenge (erste 30 geeignete Slots, nicht die 30 nächsten), sechs Ziehungen mit Zurücklegen, 18 bzw. 24 direkte Zufallsaufrufe, Sound-Flag nur beim ersten Versuch, auch bei späterer Allokationsablehnung. Mehrspieler setzt den gemeinsamen RNG bereits vor der Smart-ID-Prüfung zurück (historische Eigenheit, Synchronisationsabsicht offen). In DOS entscheidet der zugeteilte Slot relativ zum laufenden Cursor über die erste Bewegung im Geburtsframe; Win64 hängt Projektile an die laufende Liste an. Drei eigenständige DOS-Quellbefunde für patch15a: [SMT-01 / DOS #61](https://github.com/ixylon88/Descent/issues/61) frühere Elternketten-Falle nun als bedingter Identitäts-/Terminierungsfehler erfasst, [HOM-01 / DOS #62](https://github.com/ixylon88/Descent/issues/62) fehlende Zielidentität bei Retention und lokaler Suche, [SMT-02 / DOS #63](https://github.com/ixylon88/Descent/issues/63) gerade durch die Radialwirkung getötete, noch vorhandene Roboter bleiben als Smart-Ziel wählbar. Im untersuchten Win64-Spielerpfad kein entsprechender Elternwalk, stabile angehängte Roboterslots und Targetable schließt negative Schilde aus. [#183](https://github.com/ixylon88/Descent-Win64/issues/183), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#178](https://github.com/ixylon88/Descent-Win64/issues/178), [#177](https://github.com/ixylon88/Descent-Win64/issues/177). 13 DOS- und 11 Win64-Blobs verifiziert, neue datenfreie Modelle einschließlich 983040 Zielindex-Abbildungen sowie vier vorherige Kollisions-/Radialprüfer lokal bestanden; SVG gerastert und kontrolliert. Keine Originalspielausführung oder neue Schreibfreigabe, Win64-Trace-Tests nur inspiziert. [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) Laufzeitvergleich offen. Nächster Schritt: verzögerte Explosionen, Zielobjektlöschung, angehängte Effekte, Trümmer und Gegenstandsfreigabe. [PR #306](https://github.com/ixylon88/DescentMaster-Revival/pull/306).


### PR #307 – Verzögerte Explosionen, Objektlöschung, Anhänge, Trümmer und Inhalte

Die [bebilderte Fortsetzung](D1_VERZOEGERTE_EXPLOSIONEN_UND_OBJEKTLEBENSZYKLUS.md) und [technische Detailreferenz](../file-formats/D1_DELAYED_EFFECT_LIFECYCLE.md) trennen tödlichen Treffer, unsichtbaren Viertelsekunden-Timer, sichtbare Sekundärexplosion, Inhalte, Trümmer, Rumpfentfernung bei halber Cliplänge und tatsächliche Slotfreigabe. Unterschiedliche Allokationsfehler haben unterschiedliche Folgen; Anhänge bestimmen die Renderreihenfolge und sind keine Kindtransformation. Sieben DOS-Befunde für patch15a: [EXP-07 / DOS #64](https://github.com/ixylon88/Descent/issues/64) typfremder Sound-Lookup; [OBJ-01 / DOS #70](https://github.com/ixylon88/Descent/issues/70) schrumpfende Freigabeliste; [OBJ-02 / DOS #65](https://github.com/ixylon88/Descent/issues/65) bereits früher erkannter verlorener Trümmerzähler bei Restore; [DROP-01 / DOS #68](https://github.com/ixylon88/Descent/issues/68) modellfremder Kindradius; [DROP-02 / DOS #66](https://github.com/ixylon88/Descent/issues/66) unbestimmter Rückgabeindex bei unterdrücktem Stapel; [DROP-03 / DOS #69](https://github.com/ixylon88/Descent/issues/69) Ausgangssentinel in Segmentnachbarschaft; [ATT-01 / DOS #67](https://github.com/ixylon88/Descent/issues/67) zuweisende Debug-Assertions, kein Retail-Release-Bug. Win64: negative Nachbarn ausgeschlossen, definierte Batchresultate, separate Belegungsrechnung, historischer Kindradius ausdrücklich beibehalten; Audits [#183](https://github.com/ixylon88/Descent-Win64/issues/183), [#177](https://github.com/ixylon88/Descent-Win64/issues/177), [#184](https://github.com/ixylon88/Descent-Win64/issues/184). 10 DOS- und 12 Win64-Blobs verifiziert; neuer datenfreier Prüfer (40 Zeitschwellen, 16 Allokationskombinationen, 3125 Freigabefälle, RNG-, Zähler-, Nachbarschafts- und Listenzeugen) und fünf vorige Physik-/Smartprüfer lokal bestanden; SVG gerastert und kontrolliert. Keine Originalspielausführung oder Schreibfreigabe, Win64-Tests nur inspiziert; [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) Laufzeitvergleich offen. Nächster Schritt: mehrspielerabhängige Gegenstandsfreigabe, Segment-/Tür-Auswahl und getrennte Zufallsabläufe. [PR #307](https://github.com/ixylon88/DescentMaster-Revival/pull/307).


### PR #308 – Mehrspieler-Freisetzung, Segmentwahl und Zufallszustand

Die [bebilderte Fortsetzung](D1_MEHRSPIELER_GEGENSTANDSFREIGABE.md) und [technische Detailreferenz](../file-formats/D1_MULTIPLAYER_DROP_CONTRACTS.md) trennen Mehrspieler-Robotertod (Eigentümer bzw. lokale Koop-Schlüssel), Ersatzpowerups nach Ablauf, graphbasierte Segmentwahl und die Allokations-/Identitätsverträge. Ein gemeinsamer Zufallsseed garantiert weder gleiche Ausgangsbewegung noch gleich viele erfolgreiche Geburten. Zehn eigenständige DOS-Quellbefunde für patch15a: [NET-01 / #71](https://github.com/ixylon88/Descent/issues/71), [NET-02 / #72](https://github.com/ixylon88/Descent/issues/72), [NET-03 / #74](https://github.com/ixylon88/Descent/issues/74), [NET-04 / #80](https://github.com/ixylon88/Descent/issues/80), [NET-05 / #75](https://github.com/ixylon88/Descent/issues/75), [NET-06 / #79](https://github.com/ixylon88/Descent/issues/79), [NET-07 / #77](https://github.com/ixylon88/Descent/issues/77), [NET-08 / #78](https://github.com/ixylon88/Descent/issues/78), [NET-09 / #76](https://github.com/ixylon88/Descent/issues/76), [NET-10 / #73](https://github.com/ixylon88/Descent/issues/73). Fehlende Wand/Verbindung, Besuchsmarkierung, leere/volle Warteschlange, ungesicherter Nichterfolg, Ersatzwahl, Teilallokation, unterschiedlicher Bewegungseingang und Koop-Eigentümerfreigabe getrennt. Win64 hat im inspizierten Einzelspieler explizite Ergebnisse und eigene Zufallsströme; Mehrspieler ist ausdrücklich nicht im ersten Release enthalten. Neues Zukunfts-Audit [Win64 #213](https://github.com/ixylon88/Descent-Win64/issues/213), verbunden mit #183/#182/#177. 10 DOS- und 6 Win64-Blobs verifiziert, 5120 Graphwurzelfälle, 28 Seitentypen, 131072 Auswahlwerte, 125 Budgetfälle und 32 symbolische Ereignisfolgen sowie Container-, Bewegungs-, Eigentümer- und Interpolationsprüfungen bestanden; sechs frühere Prüfer ebenfalls bestanden. SVG gerastert und kontrolliert. Keine Originalspielausführung, Netzwerktests oder neue Schreibfreigabe; [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) Laufzeitvergleich offen. Nächster Schritt: Objektidentität und Kontrollzustand beim Levelwechsel, Respawn und Wiederherstellen im Einzelspieler. [PR #308](https://github.com/ixylon88/DescentMaster-Revival/pull/308).


### PR #309 – Einzelspieler-Zustandsübergänge und Objektidentitäten

Die [bebilderte Fortsetzung](D1_EINZELSPIELER_ZUSTANDSUEBERGAENGE.md) und [technische Detailreferenz](../file-formats/D1_SINGLE_PLAYER_TRANSITION_CONTRACTS.md) unterscheiden neue Mine, normales neues Schiff in derselben Mine und Restore (Basiskonstruktion mit Snapshot-Overlay). Der Respawn erhält Keys, normale Proximity-Minen, bereits freigesetzte Gegenstände und überlebende Roboter, entfernt aber übrige Transienten und explodierende Objekte, setzt KI-Pfade zurück und deaktiviert Fabriken; Reaktortod und letztes Leben sind separate Übergänge. DOS-Speichern normalisiert aktive Morphe im laufenden Spiel (historische Eigenheit, kein neu behaupteter Bug), der Restore reaktiviert nicht jeden Waffentimer exakt und speichert nicht den vollständigen RNG. Win64s logischer DIFF muss Identitätsdomäne, dauerhafte und transiente Zustände, Reihenfolge und ausstehende Aktionen getrennt erhalten; Capture soll die laufende Simulation nicht verändern.

Fünf eigenständige DOS-Quellbefunde für patch15a: [RSP-01 / DOS #81](https://github.com/ixylon88/Descent/issues/81) geliehener Viewer bei Kamerafehler als eigener behandelt; [LVL-01 / DOS #83](https://github.com/ixylon88/Descent/issues/83) übertragene Levelstunden trotz Sekundenreset; [RST-01 / DOS #82](https://github.com/ixylon88/Descent/issues/82) Schwierigkeitsinitialisierung im weiterhin akzeptierten, regulär nicht mehr erzeugten Zwischenlevel-Modus; [RST-02 / DOS #85](https://github.com/ixylon88/Descent/issues/85) Pilotfortschrittsprüfung vor Einlesen der gespeicherten Cheat-Policy; [RST-03 / DOS #84](https://github.com/ixylon88/Descent/issues/84) asymmetrischer Lunacy-Restore. Keine beobachteten Retail-Abstürze oder Laufzeitfehler behauptet. Win64 besitzt einen separaten Todeskamerazustand; die Survivor-/Cleanup-Differenz beim Respawn und die Speichergrenzen sind in [#183](https://github.com/ixylon88/Descent-Win64/issues/183), [#177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141) und [#176](https://github.com/ixylon88/Descent-Win64/issues/176) nachverfolgt.

11 DOS- und 6 Win64-Quellblobs bytegenau bestätigt; neuer [datenfreier Python-Prüfer](../../modern/tools/verify_d1_single_player_transitions.py) mit 28 Cleanup-Fällen, 6 Todeszweigen, 2312 Uhrenfällen, 62 Kamera-Eigentumsfolgen, 25 Schwierigkeitspaaren, 24 Policy-Fällen, 4 Lunacy-Paaren und 18 Morph-Fällen sowie Identitäts-/Allokator-/Reihenfolgenkontrollen lokal bestanden. Sieben vorherige Prüfer bestanden; SVG gerastert und kontrolliert. Keine Originalspielausführung, Win64-Runtime-Messung oder neue Schreibfreigabe. [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) Laufzeitvergleich offen. Nächster Schritt: Wand-, Tür-, Trigger-, Reaktor- und Fabrikzustände beim Rücksetzen und Restore, insbesondere abgeleitete Seiteneigenschaften und aktive Listen. [PR #309](https://github.com/ixylon88/DescentMaster-Revival/pull/309).


### PR #310 – Wand-, Tür-, Trigger-, Reaktor- und Fabrikzustände beim Restore

Die [bebilderte Fortsetzung](D1_WELTZUSTAND_UND_WIEDERHERSTELLUNG.md) und [technische Detailreferenz](../file-formats/D1_WORLD_STATE_RESTORE_CONTRACTS.md) unterscheiden gespeicherte Wand-/Tür-/Trigger-/Stationswerte, Levelbasis, daraus abzuleitende Seiteneigenschaften und noch ausstehende Aktionen. Eine Wand ist unmittelbar nach dem Blast passierbar, doch die Endtextur wird erst strikt nach ¾ s gesetzt; 32 kumulierte Erzeugungsversuche folgen der quadratischen Zeitverteilung. Die aktive Wandexplosionsliste fehlt im v7-Save ebenso wie die Wandbindung von Projektilen und der One-Shot-Eclip-Eigentümer. Gespeicherte Seitentexturen sind keine eindeutigen Zeitgeber. Einmal-Trigger wiederholen sich im historischen Einzelspieler trotz gelöschtem ON-Bit (bereits dokumentierter synthetischer DOS-Referenzlauf im Win64-Repo; hier nicht erneut ausgeführt). Das Ende eines Fabrikzeitgebers, der aktuelle Produktionsschritt und die erneute Triggeraktion sind getrennte Ereignisse. Der Reaktor-Zerstörungszustand, die optionale physische Zielinstanz und der Stationscountdown sind unterschiedliche Domänen. Der logische Win64-DIFF soll die nächste Entscheidung erhalten statt frühere Aktionen zu wiederholen.

Zehn eigenständig nachverfolgte DOS-Bugs für patch15a: [TRG-01 / #90](https://github.com/ixylon88/Descent/issues/90), [TRG-02 / #92](https://github.com/ixylon88/Descent/issues/92), [TRG-03 / #87](https://github.com/ixylon88/Descent/issues/87), [WST-01 / #88](https://github.com/ixylon88/Descent/issues/88), [WST-02 / #86](https://github.com/ixylon88/Descent/issues/86), [WST-03 / #89](https://github.com/ixylon88/Descent/issues/89), [WST-04 / #93](https://github.com/ixylon88/Descent/issues/93), [RST-04 / #91](https://github.com/ixylon88/Descent/issues/91), [EFX-01 / #95](https://github.com/ixylon88/Descent/issues/95), [RCT-01 / #94](https://github.com/ixylon88/Descent/issues/94). Nicht alle sind erstmalige Entdeckungen; bekannte Persistenzlücken nun separat erfasst. Der Reaktorlink-Fehler betrifft die bedingte Größenabweichung beim Lesen, nicht den normalen passenden Registered-Datensatz. Bestehende Fabrikbefunde #25/#26/#28 nicht dupliziert. Win64-Audits [#177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183), [#184](https://github.com/ixylon88/Descent-Win64/issues/184), [#156](https://github.com/ixylon88/Descent-Win64/issues/156) ergänzt; strukturelle Vermeidung, bewusst erhaltenes Verhalten und noch offene Speicher-/Effektarbeit unterschieden.

20 DOS- und 23 Win64-Quell-/Doku-/Testblobs bytegenau bestätigt. Neuer [datenfreier Python-Prüfer](../../modern/tools/verify_d1_world_state_restore.py): 2688 abstrakte Seiteneigenschaften, 65537 rohe Blast-Zeitwerte, 6144 Triggerkombinationen, 38870 Eclip-Phasen, 80 Fabrik- und 400 Countdownfälle sowie zusätzliche Identitäts-, Reihenfolgen- und Zulassungskontrollen. Acht vorherige Referenzprüfer lokal bestanden; zwei SVGs gerastert und kontrolliert. Keine Originalspielausführung, neue Win64-Runtime-Messung, Formatänderung oder Schreibfreigabe. [Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) Laufzeitvergleich offen. Nächster Schritt: Spieler- und globale Steuerzustände, Waffenzeitgeber, Tarnung, HUD-/Soundereignisse und Zufallszustand an den Restore-Grenzen. [PR #310](https://github.com/ixylon88/DescentMaster-Revival/pull/310).


### PR #311 – Spielerzustand, Waffenzeitgeber, Anzeige und Zufall beim Restore

Die [bebilderte Fortsetzung](D1_SPIELERZUSTAND_UND_RESTORE.md) und [technische Detailreferenz](../file-formats/D1_PLAYER_RESTORE_CONTRACTS.md) unterscheiden gespeicherten Spielerdatensatz, Eingabe- und Dispatchphasen, Waffenzeitgeber, Fusion-Ladung und ausstehende Aktionen, Tarnung/Unverwundbarkeit, Punkteanzeige, Soundereignisse und RNG-Zustand. Historischer Restore ist keine exakte Fortsetzung: Primär-/Sekundärzeitgeber werden bewusst neu bewaffnet, andere Uhren und alternierende Abschussphasen stammen aus der ausgehenden Sitzung. Ein identischer Spielstand kann somit bei identischen nachfolgenden Eingaben unterschiedlich weiterlaufen. Auch eine rein darstellungsbezogene Palettenabnahme kann historische RNG-Ziehungen verbrauchen. Die feste Win64-Simulation begrenzt einige der untersuchten FPS-Abhängigkeiten; der logische DIFF soll Zustände und noch nicht verbrauchte Aktionen erhalten, ohne erledigte Aktionen erneut auszuführen.

![Kumulativer Energieabzug bei nachgeholten Salven](figures/d1-catch-up-energy.svg)

![Gespeicherte Zeit und ausgehende Warnuhr](figures/d1-player-restore-boundaries.svg)

Neun eigenständig nachverfolgte DOS-Bugs für patch15a: [WPN-01 / #96](https://github.com/ixylon88/Descent/issues/96), [WPN-02 / #97](https://github.com/ixylon88/Descent/issues/97), [RST-05 / #98](https://github.com/ixylon88/Descent/issues/98), [RST-06 / #99](https://github.com/ixylon88/Descent/issues/99), [RST-07 / #100](https://github.com/ixylon88/Descent/issues/100), [HUD-01 / #101](https://github.com/ixylon88/Descent/issues/101), [HUD-02 / #102](https://github.com/ixylon88/Descent/issues/102), [HUD-03 / #103](https://github.com/ixylon88/Descent/issues/103), [AUD-01 / #104](https://github.com/ixylon88/Descent/issues/104). Energieabzug, Fusion-Abbruch und volles HUD werden in Win64 bisher bewusst nachgebildet; relative Warn-/Leuchtkugeluhren sowie getrennte Feedbackzustände vermeiden konkrete globale DOS-Abhängigkeiten strukturell, ohne bereits vollständigen Restore zu beweisen. Bei Schlüsselaufnahme sind zwei historische Soundanforderungen, nicht zwei hörbare Samples belegt; beim Punktehinweis keine Änderung des tatsächlichen Punktestands. Bestehende Audits [Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141) und [#177](https://github.com/ixylon88/Descent-Win64/issues/177) mit Einzelbefunden ergänzt.

13 DOS- und 21 Win64-Quell-/Doku-/Testblobs bytegenau bestätigt. Neuer [datenfreier Python-Prüfer](../../modern/tools/verify_d1_player_restore_contracts.py): 2720 Energieabzugsfälle, 52432 begrenzte Zeitplanfälle, 100 Fusion-Abbruch-/Ladungsfälle, 196609 Leuchtkugel-Offsets, 16 Phasenkombinationen, 27 Punktehinweise, 72 Warnzeitgrenzen, 5461 HUD-Folgen, 196608 Palettenzufallswerte sowie weitere Zeit-, Kontroll- und Soundzeugen. Neun vorige Referenzprüfer lokal bestanden; zwei SVGs gerastert und kontrolliert. Vorliegende synthetische Referenz-CSV ausgewertet (4500 Zeitgeberzeilen, 101 Mehrfachsalven-Zeilen, Fusion-Fall 7); keine neue Originalspielausführung oder Win64-Runtime-Messung, kein neues Format und keine Schreibfreigabe. [Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) Laufzeitvergleich offen. Nächster Schritt: Zusammenführung der bisher erforschten Lebenszyklus-/Persistenzverträge in eine Eigentümer-, Feldgültigkeits- und Phasenmatrix für historische v7-Snapshots und mögliche logische Win64-DIFF-Zustände, einschließlich ableitbarer Werte und offener Laufzeitzeugen. [PR #311](https://github.com/ixylon88/DescentMaster-Revival/pull/311).


### PR #312 – Gemeinsame Persistenzmatrix: Eigentümer, Gültigkeit und Fortsetzung

Die [bebilderte Fortsetzung](D1_PERSISTENZ_MATRIX.md), [technische Auswertung](../file-formats/D1_PERSISTENCE_CONSOLIDATION.md) und [maschinengeprüfte Persistenzmatrix](../file-formats/D1_PERSISTENCE_MATRIX.md) führen die Studien bis #311 mit dem aktuellen Win64-Speicherplan [#177](https://github.com/ixylon88/Descent-Win64/issues/177) zusammen. Win64-Quellstand 10e32b25afccf04f0cf88a85c9c6053f11809013; DOS-Quelle f6fb1c30a06725b403dfa7db4b251ecea1c3efc1; vorheriger Forschungsstand b4700911a2d154984ca1e8971a8c1790c9037f63. 86 semantische Gruppen in 13 Eigentümerdomänen, 15 noch ausstehende Versuchsgruppen: 65 zu erhaltende Zustandsgruppen (unveränderte Basiswerte benötigen keinen Delta-Eintrag), sechs Ableitungskandidaten ohne vollständigen Äquivalenznachweis, acht externe/Metadaten-Gruppen, drei Zulassungsgrenzen, drei explizit offene Feedback-Entscheidungen, eine Basisgruppe. Vier getrennte Fragen: Eigentümer/Feldgültigkeit, historische Kodierung, historischer Restore und mögliche moderne Fortsetzung. Dies ist keine byte- oder membervollständige Liste, kein Dateiformat und keine Implementierungsfreigabe. Die bisherigen Detaildokumente behalten ihre Autorität.

![Logischer DIFF gegen geprüfte Basis und Fortsetzungsvergleich](figures/d1-logical-diff-continuation.svg)

![Vorgeschlagene Wiederaufbauphasen und unabhängige Kandidatenprüfung](figures/d1-logical-restore-stages.svg)

64 direkte historische Schreibstellen (46 STATE.C einschließlich beider Thumbnail-Alternativen und 18 AI.C) genau einmal primär zugeordnet; Gruppen eines gemeinsam geschriebenen Rohrecords zusätzlich semantisch differenziert. Keine Laufzeitpfad- oder Byteabdeckungsbehauptung. Zuordnung, Abhängigkeitsgraph, deterministische Markdown-Ansicht und elf absichtlich fehlerhafte Katalogmutationen geprüft; 54 gepinnte Git-Blobs anhand [Evidenzmanifest](../file-formats/D1_PERSISTENCE_EVIDENCE.json) bytegenau bestätigt. Neuer datenfreier [Python-Prüfer](../../modern/tools/verify_d1_persistence_matrix.py) mit und ohne Quellexporte bestanden: 28 abstrakte Basis-/Entfernungsfälle, 120 Ordnungspermutationen (96 abweichende Gleichstandsentscheidungen bei Ersatz der Auswertungsreihenfolge durch Sortierung), drei zulässige ausstehend/verbraucht-Fälle, 6000 Tick-/Zeitidentitäten, 97 abstrakte RNG-Fälle. Beide SVGs gerastert und kontrolliert. Kein neuer unabhängiger DOS-Bug behauptet; bestehende Issues und Win64-Audits bleiben offen/eigenständig. Kein privater Workflow, neue DOS-/Win64-Laufzeitmessung, Speicherschema oder Schreibfreigabe. [Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) Laufzeitvergleich offen. Nächster Schritt: konkrete Zulassungs- und Vergleichsmethodik für den ersten wiederhergestellten Tick, mit Vergleichsprojektionen, Abhängigkeitsabschluss, Legacy-Kalt-/Warm-Resultaten und datenfreien isolierten Kandidaten. [PR #312](https://github.com/ixylon88/DescentMaster-Revival/pull/312).


### PR #313 – Zulässige Fortsetzungsgrenze und erster beobachteter Unterschied

[Deutsche Auswertung](D1_ERSTER_FORTSETZUNGSTICK.md), [technisches Vergleichsprotokoll](../file-formats/D1_CONTINUATION_PROTOCOL.md), [Projektionen und Versuchsgruppen](../file-formats/D1_CONTINUATION_PROJECTIONS.md). Historische DOS-Quelle f6fb1c30a06725b403dfa7db4b251ecea1c3efc1; Win64 dev 10e32b25afccf04f0cf88a85c9c6053f11809013; DMR-Forschungsstand 5d59e1747ac29515a568343b65ef875e923bd296. Historischer v7-Eingabephasen-Snapshot bleibt von einem vorgeschlagenen vollständig abgeschlossenen gewöhnlichen Win64-Tick unterschieden; äußere Advance-Aufrufe allein beweisen keinen Tick. Vier kontrollierte Läufe trennen mögliche Veränderungen durch die Erfassung, Rekonstruktion und vorherige Laufzeithistorie. 86 Projektionen und 15 konkrete Versuchsgruppen mit bekannten transitiven Voraussetzungen (28–43 je Familie), getrennten Stimuli und tatsächlich erreichten Entscheidungen.

![Vier kontrollierte Fortsetzungsläufe](figures/d1-continuation-lanes.svg)

![Erste beobachtete Abweichung und unbekanntes Präfix](figures/d1-continuation-anchors.svg)

Status, Herkunft, Gültigkeit, stabile Identitäten, ausstehende/verbraucht-Zustände und Reihenfolge sind beobachtungsabhängig; eine bekannte Abweichung bleibt auch bei Beobachtungslücken gültig, ohne als früheste geplante Abweichung gesichert zu sein. Lokaler datenfreier [Prüfer](../../modern/tools/verify_d1_continuation_protocol.py): 7 ungültige Katalogmutationen, 35 Vergleichs-/Negativfälle, 13 ungültige Records, 1872 isolierte abstrakte Kalt-/Warm-Fortsetzungen, fünf Kandidatenmutationen, eine Capture-Mutation, ein unvollständiger erster Anker; 32 gepinnte [Quellblobs](../file-formats/D1_CONTINUATION_EVIDENCE.json) bytegenau bestätigt. Beide SVGs gerastert und kontrolliert. Kein neues unabhängiges DOS-Bug-Issue; kein reales Spiel ausgeführt, keine Laufzeitfamilie geschlossen, keine neue native Speicherspezifikation oder private CI. [Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) und [DOS #50](https://github.com/ixylon88/Descent/issues/50) bleiben offen. Nächster Schritt: schmale lesende Beobachtung am normalen nativen Tick-Commit und Kontrolle der Nichtbeeinflussung, unabhängig vom historischen lokalen AI-Boundary-Beleg. [PR #313](https://github.com/ixylon88/DescentMaster-Revival/pull/313).


### PR #314 – Erster nativer, lesender Tick-Beobachter mit unabhängigen Präfixen

[Deutsche Auswertung](D1_NATIVER_TICK_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_TICK_OBSERVER.md) mit reproduzierbarer Anleitung. DMR-Basis 6036a80d27e17a6e56bf4bf67349f4fb00bb4438, aktueller Win64-Quellstand 168901a8c828b7778c2eca6bf529c2859a42b497 (0.0.116/Paket 31). Anders als bei #313 wurde der tatsächliche portable Win64-Kern lokal aus 77 vorab bytegenau geprüften [Quellblobs](../file-formats/D1_NATIVE_TICK_EVIDENCE.json) (42 Implementierungsdateien) mit GCC 14.2.0/C++17 auf Linux x86-64 gebaut und ohne Originalspieldaten ausgeführt. Kein Spielkernpatch, kein eingebauter Beobachter im Win64-dev, kein Instrumentierungspaket, keine privaten Workflows. Speziell konstruierte Flugsituation ohne Geometrie und Übergangseigentümer; öffentliche Tick-Anzahl, absolute rohe 16.16-Zeit und alle FlightState-Member werden nach einem qualifizierten gewöhnlichen Einzeltick kopiert; Rückgabepunkt und tatsächliche Tick-Anzahl allein würden für beliebige reale Übergänge nicht genügen. Ganzzahlig vorgegebene kumulative Hostzeit E(n)=ceil(n·10^9/60), daraus rechnerische Restfolge 20/40/0, nicht privat ausgelesen. Null-, Untertick-, Einzeltick-, Mehrtick- und Stallkontrollen sowie FlushControls gegenüber Suspend und Reset unabhängig geprüft; Sechs-Tick-Endpunkt gleich dem Endpunkt von sechs Einzelaufrufen bei gehaltenen Eingaben, keine Aussage über interne Zwischenanker.

![Unabhängige Präfixkontrollen gegen einen beobachteten Lauf](figures/d1-native-tick-prefixes.svg)

[Externer C++-Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokaler Compiler-Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): pro Eingabefolge 120 unabhängige frische Kontroll-Präfixe ohne Zwischenkopien, am Endpunkt mit der beobachteten Folge verglichen. Neutral, Translation/Richtungswechsel und gemischte Dreh-/Cruise-Eingabe; 360 gleiche Präfixendpunkte, wiederholte Reads, 24 erkannte lokale Vergleichsrecord-Mutationen **je** optimiertem regulärem und optimiertem UBSan-Build; beide bestanden. Nichtbeeinflussung der beobachteten Projektion für diese Fälle, nicht aller inneren Zustände, realer Echtzeit oder aller künftigen Läufe. W02/W03 nur in dieser engen Beobachtungs-/Zeitgrenze belegt; W01, private Zeit- und Eingabepuffer, RNG, Sichtbarkeit, KI, Kollision, eigentliche Wiederherstellung und alle 15 vollständigen Versuchsgruppen bleiben offen. Kein neuer unabhängiger DOS-Bug; kein beobachteter Win64-Fehler. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141) und historischer lokaler [DOS #50](https://github.com/ixylon88/Descent/issues/50) bleiben offen. Nächster Schritt: unabhängige Präfixkontrollen mit vorhandener künstlicher Korridor-Geometrie und erreichtem Wandkontakt, ohne neuen Diagnosezustand im regulären Spielkern. [PR #314](https://github.com/ixylon88/DescentMaster-Revival/pull/314).


### PR #315 – Nativer Tick-Beobachter im Korridor: Portal, Stirn- und Seitenwand

[Deutsche Auswertung](D1_NATIVER_KORRIDOR_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_CORRIDOR_OBSERVER.md) mit reproduzierbarer Anleitung. DMR-Basis bc0cb16dbcc0eba8263a842b3c0e7dcd1cabe625; Win64-Quelle 168901a8c828b7778c2eca6bf529c2859a42b497 (0.0.116/Paket 31). Der [Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokale Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) von #314 werden erweitert, ohne Spielkernänderung oder private CI. 79 exakte [Quellblobs](../file-formats/D1_NATIVE_TICK_EVIDENCE.json), weiterhin 42 Implementierungsdateien, nun zusätzlich die beiden vorhandenen Korridor-/Report-Header. Zwei künstliche Würfel à 40 Einheiten, offene Portalebene z=20, Spielerradius 5. Drei Varianten: freier Portalübergang bei Tick 7 (0 Kontakte), Stirnwand bei Tick 49 (22 Kontakte in 120 Ticks), Seitenwand bei Tick 4 (117 Kontakte in 120 Ticks, tangentiale Weiterbewegung); keine abgewiesenen Bewegungen. Die anfängliche Annahme, kontinuierlicher Vorwärtsschub sei ein freier Negativfall, wurde durch tatsächlich erreichte Stirnwand falsifiziert; dieser Fall bleibt als positiver Kontaktversuch erhalten, freier Flug erhält begrenzten Schub für 12 Ticks.

![Drei künstliche Korridorversuche und beobachtete Kontaktgrenzen](figures/d1-native-corridor-contact.svg)

Report-Auslesen und Reportbindung getrennt: beobachteter Lauf mit wiederholtem Lesen, frische gebundene Kontrollpräfixe mit Endpunktablesung, frische ungebundene Kontrollpräfixe ohne Reportwerte. 720 neue Zustands- und 360 Report-Endpunktvergleiche je Build, sechs lokale Report-Mutationen und drei Reset-Epochen; zusammen mit 360 bisherigen Präfixen und 24 Mutationen aus #314 jeweils 1080 gleiche Zustandsendpunkte, 30 erkannte Mutationen. Optimierter und optimierter UBSan-Lauf auf Linux x86-64/GCC 14.2.0 bestanden, dieselben Rohwerte. Bei erstem Wandkontakt ist der rohe dt-Wert 1093, ganzzahliger Q16.16-Reziprokwert 3929521. Stirnwand z 3564788→3604480 ergibt Endgeschwindigkeit 2379921; Seitenwand x 965440→983040 ergibt 1055291, beide unabhängig bestätigt durch floor((p_neu−p_alt)·3929521/65536). Die temporäre projizierte Gleitgeschwindigkeit ist vom ganzen Tick-Endvektor (historische Untersuchung #258) zu unterscheiden; kein tatsächlicher DOS-Runtime-Beleg oder neues Fehlerticket. Reportzählung zeigt erreichte Kontakte, keine inneren FVI-Punkte/Normalen oder Teilversuche. Keine Speicherung, Wiederherstellung, Originalressourcen, echter Windows-Spiellauf oder vollständig geschlossene W-Familie; W02/W03 nur in diesem Teilumfang, Geometriegrundlage für W06/W09. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141) und historischer [DOS #50](https://github.com/ixylon88/Descent/issues/50) bleiben offen. Nächster Schritt: eine bewegliche Tür als zustandsabhängiger Geometrieeigentümer, tatsächliche Durchgangsberechtigung und beobachtete Phasen; keine Änderung am regulären Spielkern. [PR #315](https://github.com/ixylon88/DescentMaster-Revival/pull/315).


### PR #316 – Nativer Tick-Beobachter: bewegliche automatische Tür

[Deutsche Auswertung](D1_NATIVER_TUER_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_DOOR_OBSERVER.md). DMR-Basis b597f7712d3d0788a60c8be58c949f80b2e2b5b3, Win64-Quelle 212bc8345cfb77edfb2eb236fd8de74a76585491 (0.0.116/Paket 32, #225 gemergt; untersuchter Core unverändert). 80 exakte [Quellblobs](../file-formats/D1_NATIVE_TICK_EVIDENCE.json), weiterhin 42 Implementierungsdateien; zusätzlich bestehender Türaktionsreport, aktualisierte CMake-Deklaration. Drei künstliche Korridorsegmente, gewöhnliche automatische bzw. automatisch-verriegelte Tür, beide Fälle 420 Ticks. Tatsächlicher Wandkontakt bei Tick 4 in beiden Varianten; automatischer Fall: gleichzeitig Aktivierung, Tick 44 Durchgang frei, Tick 54 beide Waiting bei übernommener Rohzeit 54613, Tick 56 tatsächlicher Segmentwechsel, Tick 305 Closing/Waiting und Zeit 0 bei weiterhin freiem Durchgang, Tick 306 Closing/Closing mit Schließtonanforderung, Tick 335 Durchgang gesperrt, Tick 355 inaktiver Eintrag mit Restzeitwert 54613. 12 bzw. 22 Kontakte, keine abgewiesenen Bewegungen, 1 bzw. 0 Aktivierungen. Der verriegelte Fall bleibt vollständig geschlossen und im ersten Segment.

![Phasen, Durchgangsberechtigung, Schiffspassage und Tonereignisse](figures/d1-native-door-phases.svg)

[Externer Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokaler Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) erweitern den getrennten gebundenen/ungebundenen Präfixvergleich um beide Seitenzustände, Rohzeit, Frame, Flag, HP, Front, vollständige Durchgangstabelle, aktive Anzahl und geordnete unerledigte Tonereignisse; Bewegung und Aktivierung als separate Reportwerte. 1680 neue Zustands-, 840 Reportvergleiche, 25 erkannte lokale Record-Mutationen, zwei Resetkontrollen; insgesamt je Build 2760 Zustands-, 1200 Reportvergleiche und 55 Mutationen. Auf Linux x86-64/GCC 14.2.0 optimiert und mit UBSan identisch bestanden; SVG gerastert und kontrolliert. Historischer mitgetragener Zeitwert ausdrücklich kompatibel, kein neuer unabhängiger DOS-Bug oder beobachteter Win64-Fehler. W02/W03 und W09 nur in begrenztem Umfang erweitert. Kein privater Workflow, keine Originalressourcen, keine Änderung am Spielkern oder Speicherformat, keine tatsächliche Wiederherstellung, keine Aussage über Schließblockade, Umkehr, aktive Mehrtürreihenfolge oder Sichtkonsum. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#182](https://github.com/ixylon88/Descent-Win64/issues/182) und [DOS #50](https://github.com/ixylon88/Descent/issues/50) bleiben offen. Nächster Schritt: tatsächliche Schließblockade gegenüber kollisionsbedingter Umkehr abgrenzen. [PR #316](https://github.com/ixylon88/DescentMaster-Revival/pull/316).


### PR #317 – Nativer Tick-Beobachter: Schließblockade gegenüber Umkehr

[Deutsche Auswertung](D1_NATIVER_TUER_BLOCKADE_UMKEHR.md), [technisches Protokoll](../file-formats/D1_NATIVE_DOOR_OBSTRUCTION_OBSERVER.md). DMR-Basis 1274043d57ba90cb6df3aa8118d3317baa61a080 (#316 gemergt, beide öffentlichen CI-Läufe grün); Win64-Quelle unverändert 212bc8345cfb77edfb2eb236fd8de74a76585491 (0.0.116/Paket 32, 80 exakt geprüfte Quellblobs/42 Implementierungen). Erneuter statischer Abgleich der drei historischen DOS-Blobs WALL.C, COLLIDE.C, GAMESEG.C am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1; kein neuer eigenständiger DOS-Bug. Vier künstliche Korridorfälle à 420 Ticks, ein ausdrücklicher öffnender Initialtrigger vor Tick 1, feste Schubimpulse, keine künstliche nachträgliche Kontakt-/Öffnungsinjektion. Portalebene z=20, Radius 5, Rohdistanz-Toleranz 250, Blockadeprüfung anhand der Vor-Tick-Schiffsposition. Frühe Blockade: Eintritt bei 105, Closing/Waiting bei 301, 41 eingefrorene Schließversuche 302–342 (Rohzeit 0, kein Schließton; Phasen an 42 Endpunkten verschieden), Freigabe der Blockade im Bewegungsschritt 342, Fortsetzung und Ton 343, Durchgang gesperrt 372, inaktiv 392. Späte Blockade: Schließton 302, Eintritt 309, 32 eingefrorene Ticks 310–341 bei Rohzeit 8738, Fortsetzung 342 ohne erneuten Ton, gesperrt 363, inaktiv 383. Keine Wandkontakte oder neuen Aktivierungen in den Blockadefällen.

![Vor-Tick-Blockade, eingefrorene Phasen und tatsächliche Umkehr](figures/d1-native-door-obstruction.svg)

Umkehr von der Rückseite: Sperre 331, Tick 345 schließt zunächst mit Zeit 46967+1093=48060 weiter; erst der positive Wandkontakt komplementiert auf Öffnungszeit 65536−48060=17476, Front (0,4)→(1,5), beide Opening, aktiver Eintrag bleibt, Frame 1 und Durchgang weiterhin gesperrt. Erneute Freigabe 369, Waiting 379. Zwei tatsächliche Kontakte, insgesamt zwei Aktivierungen einschließlich Initialtrigger, kein Segmentwechsel. Undrainierter Headless-Tonpuffer (Kapazität 2) nimmt keine dritte Anforderung auf; explizite Queue-Leerung vor Tick 60 als separate Versuchsstimulation lässt Rückseiten-Öffnungstonanforderung zu. 420 zusätzliche Vergleiche der übrigen Zustands-/Reportwerte zwischen diesen beiden Varianten gleich. [Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokaler Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): unabhängige gebundene/ungebundene Präfixe, geometrische und Zeit-Oracle an jedem beobachteten Tick, wiederholte Reads, 3360 neue Zustands- und 1680 Reportvergleiche; insgesamt je Build 6120 Zustands- und 2880 Report-Präfixvergleiche, 55 bereits vorhandene Mutationskontrollen, vier neue Resetkontrollen. Linux x86-64/GCC 14.2.0 optimiert und mit UBSan identische Rohwerte, beide bestanden, SVG gerastert/kontrolliert. W02/W03 und W09 begrenzt erweitert, keine tatsächliche Wiederherstellung, Originalressourcen, Tonwiedergabe, private CI oder Spielkern-/Speicherformatänderung. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#182](https://github.com/ixylon88/Descent-Win64/issues/182) und [DOS #50](https://github.com/ixylon88/Descent/issues/50) bleiben offen. Nächster Schritt: mehrere aktive gewöhnliche Türen, Entfernen eines Eintrags und nachfolgende Aktualisierungsreihenfolge; gekoppelte Türen getrennt und nicht als derzeit unterstütztes Win64-Verhalten behandeln. [PR #317](https://github.com/ixylon88/DescentMaster-Revival/pull/317).


### PR #318 – Nativer Tick-Beobachter: aktive Mehrtürreihenfolge und DW-04

[Deutsche Auswertung](D1_NATIVER_MEHRTUER_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_MULTI_DOOR_OBSERVER.md). DMR-Basis 1bb525dde9120a0d0cdb2460bd87068782814440 (#317 gemergt, beide öffentlichen CI erfolgreich); Win64-Pin unverändert 212bc8345cfb77edfb2eb236fd8de74a76585491 (0.0.116/Paket 32, 80 exakt geprüfte Quellblobs/42 Implementierungen). Historische WALL.C erneut blobgenau am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 geprüft; der bereits bekannte [DW-04 / DOS #42](https://github.com/ixylon88/Descent/issues/42) wird im Win64-Kern ausdrücklich kompatibel beibehalten, kein neuer unabhängiger DOS-Bug oder Original-DOS-Lauf. Vier künstliche Korridorsegmente mit drei unabhängigen gewöhnlichen automatischen Türen A/B/C, feste Definitionsreihenfolge, drei explizite Initialtrigger in variierter Reihenfolge, stationäres Schiff, gemeinsame explizite Queue-Leerung vor Tick 330. Sechs Permutationen gleich langer Clips: sämtliche gemessenen stabil zugeordneten Türzustände, Schiffsdaten, globaler Clock, Berechtigungen, aktive Anzahl, Queue und Reportwerte bei 330–350 identisch. Tick 351 entfernt ersten und dritten Eintrag, überspringt mittleren, welcher bei Zeit 53521/Frame 1 verbleibt; die zwei anderen sind mit Zeit 54613 inaktiv. Welche Tür verbleibt, hängt von der aktiven Reihenfolge ab. Tick 352 sind alle Projektionen wieder gleich. Die geordnete aktive Liste ist kein direkt ausgelesenes privates Feld; Gleichheit der bisherigen Projektion garantiert nachweislich nicht dieselbe nächste Projektion.

![Gleiche gemessene Zustände, unterschiedliche aktive Reihenfolge und Durchgangsmasken](figures/d1-native-multi-door-order.svg)

Gemischte Clips (A/C doppelte Dauer, B kurz): B inaktiv bei Tick 351 am Anfang (BAC), in der Mitte (ABC) bzw. am Ende (ACB); A, C oder kein Nachfolger übersprungen. Bei Tick 361 tatsächliche berechnete und ausgelesene beidseitige Durchgangsmasken A/B/C = 100, 001 bzw. 000; fehlender Schritt 1092 hält Rohzeit 64444/Frame 3 gegenüber 65536/Frame 2 zurück. Tick 362 alle gesperrt. Letzte Tür inaktiv 402, 403, 402; bei ABC verpasst C einen zweiten Schritt bei Entfernung von A in Tick 401. Kein Sicht-/Bewegungsverbrauch der divergierenden Maske ausgeführt. [Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokaler Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): neun Fälle à 420 Ticks, 7560 neue Zustands- und 3780 Reportpräfixvergleiche (insgesamt 13680/6660 pro Build), 147 explizite gleiche Vor-Endpunkte der Verlaufspaarungen, zwei tatsächlich verschiedene gemischte Masken gegenüber BAC bei Tick 361, fünf neue Mutationskontrollen (insgesamt 60), neun neue Resetkontrollen. Unabhängige Zeit-/Frame-Oracle mit erwarteten Auslassungsindizes ohne Nachbildung der Kompaktierungsschleife, wiederholte Reads, Linux x86-64/GCC 14.2.0 optimiert und mit UBSan identische Rohwerte; beide bestanden, SVG gerastert/kontrolliert. Für zukünftige logische Wiederherstellung ist die ergebnisrelevante Reihenfolge zu erhalten oder äquivalent zu rekonstruieren, kein konkretes Speicherformat beschlossen. Kein echter DOS-/Windows-Spieldurchlauf, keine tatsächliche Wiederherstellung, keine Änderung an Spielkern, privaten Workflows oder Speicherformat. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [DOS #42](https://github.com/ixylon88/Descent/issues/42) und [#50](https://github.com/ixylon88/Descent/issues/50) bleiben offen. Nächster Schritt: tatsächlicher nativer Verbraucher einer divergierenden Durchgangsmaske; gekoppelte Türen, Öffnungsretirement und andere Blocker bleiben getrennt offen. [PR #318](https://github.com/ixylon88/DescentMaster-Revival/pull/318).


### PR #319 – Nativer Türverbrauch: Sichtgeometrie und Rückkopplung mit dem Schiff

[Deutsche Auswertung](D1_NATIVER_TUER_VERBRAUCHER.md), [technisches Protokoll](../file-formats/D1_NATIVE_DOOR_CONSUMER_OBSERVER.md). DMR-Basis 12d6a78b3c54a1b9ae3b477477ce2d4b162509db (#318 gemergt, beide öffentlichen CI erfolgreich). Win64-Quellstand 9f4135f76572b06c3481f4b6dd842a01cac829f1 (0.0.116/Paket 33, #226 gemergt). Aktualisiertes [Evidenzmanifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json): 82 exakt geprüfte Quellblobs/43 Implementierungen, sechs geänderte/neue Blobs, unveränderte Tür-, Kollisions- und Physikimplementierung. Die neue statische Checkpoint-Zulassung schließt gebundene Türen ausdrücklich aus; kein Checkpoint-Capture/-Restore ausgeführt. Sieben DOS-Quellblobs erneut am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 geprüft; historische FVI-, Bewegungs-, Objekt-/KI-/Reaktorsicht-Verbraucher statisch zugeordnet, kein neuer unabhängiger DOS-Bug.

![Tatsächliche geometrische Verbraucher der divergierenden Türmaske und dynamische Rückkopplung](figures/d1-native-door-consumers.svg)

Drei stationäre gemischte Verläufe à 420 Ticks: tatsächliche native TraceSight-, ObjectVisible-, RobotSight-, ReactorSight- und Sweep-Aufrufe zwischen benachbarten Segmentmittelpunkten, für A/B/C jeweils in beiden Richtungen, mit der lebenden Durchgangstabelle. Bei 360 überall 101, bei 361 BAC=100/ABC=001/ACB=000, bei 362 überall 000, entsprechend tatsächlicher Sicht und Kugelabfrage; bei Sperre Treffer z=Portalebene bzw. ±5 Einheiten, korrekte Seite/Normale/Pfad, bei Freigabe Zielsegment erreicht. Keine vollständige KI-/Renderphase. Separate tatsächliche Flugläufe mit identischem Schub ausschließlich in Tick 361, Start z=982784 (Rohwert); BAC bewegt sich kontaktlos bis 987150 und blockiert im nächsten Tick den Schließvorgang (Rohzeit bleibt 64444, Durchgang frei). ABC/ACB stoßen bei 983040 an, eröffnen A erneut (Phase Opening, Zeit 65536, Tonanforderung 15); bei 362 Zeit 66628, weiterhin gesperrt. Kein tatsächlicher Segmentwechsel. Die zuvor unterschiedliche Reihenfolge verursacht somit nachweislich eine andere Schiffsbewegung, die auf die Türsteuerung zurückwirkt.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokaler Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): 2520 zusätzliche unabhängige Abfragesätze mit je sechs Richtungen und fünf tatsächlichen Routinen, wiederholte Reads, sieben neue lokale Vergleichsmutationen; 2172 neue Zustands- und 1086 Reportpräfixvergleiche, drei Resetkontrollen. Insgesamt 15852 Zustands-, 7746 Reportpräfixvergleiche und 67 Mutationen pro Build, Abfragesätze getrennt gezählt. Linux x86-64/GCC 14.2.0 optimiert und mit UBSan identische Ausgabe, beide bestanden; SVG gerastert/kontrolliert. Kein neuer unabhängiger DOS-Bug, kein tatsächlicher DOS-/Windows-Spieldurchlauf oder Restore, kein privater Workflow, keine Änderung an Spielkern oder Speicherformat. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#182](https://github.com/ixylon88/Descent-Win64/issues/182) und [DOS #42](https://github.com/ixylon88/Descent/issues/42) bleiben offen. Nächster Schritt: tatsächlich erreichte KI-Entscheidungsphase mit kontrollierter Sichtgeometrie und persistierenden Entscheidungsvoraussetzungen (direkte Sichtabfrage allein ist kein vollständiger KI-Tick). [PR #319](https://github.com/ixylon88/DescentMaster-Revival/pull/319).


### PR #320 – Tatsächliche native KI-Sicht: Erinnerung und ausgelassene Entscheidungsphasen

[Deutsche Auswertung](D1_NATIVER_KI_SICHT_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_AI_SIGHT_OBSERVER.md). DMR-Basis bdea31d7db37be0d1b9c7d2815e75a30ba323215 (#319 gemergt); unveränderter Win64-Pin 9f4135f76572b06c3481f4b6dd842a01cac829f1 (0.0.116/Paket 33; 82 exakte Quellblobs/43 Implementierungen). Historische AI.C erneut blobgenau am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 geprüft: FVI, Sichtklassifikation, vorige Sicht, letzte Sichtzeit und entfernungs-/alarmabhängige Zeitverteilung statisch zugeordnet; keine DOS-Laufzeitmessung. Anders als bei #319 läuft nun D1Laser::MoveRobots/UpdateRobot als Teil des gewöhnlichen nativen FlightSimulation-Ticks. Künstlicher Still-Wächter Slot 0, ungetarnter Spieler im Nachbarsegment, keine realen Ressourcen, keine Schüsse, kein Pfad oder physische Bewegung. Drei gemischte Aktivierungsreihenfolgen mit je drei Konfigurationen (40 Einheiten/Feldgrenze 1/2, 40 bzw. 120 Einheiten/Feldgrenze 1) plus ein deaktivierter KI-Kontrolllauf, je 420 Ticks.

![Tatsächliche KI-Sicht, gespeicherte Erinnerung und zeitversetzte Sichtprüfung](figures/d1-native-ai-sight-memory.svg)

Nah und im Sichtkegel: bei 80 logisches Fire/Fire, Watch, Sicht 2/2, Contact-Stimulus und Erinnerung 524288. Ein zu strenges anfängliches Oracle, das Fire/Fire an allen Folgeticks erwartete, scheiterte; die Wake-/Schließanker werden exakt geprüft und alle öffentlichen Posewerte weiterhin bei jedem unabhängigen Präfix verglichen. Bei 361 erneuert BAC die Erinnerung noch einmal, ABC/ACB verlieren die Sicht bereits. Bei 362 gleiche gesperrte Masken, Sicht 0/0, Idle, aber Erinnerung 523196 vs. 522104; bei 420 459844 vs. 458752. Getrennter Alarmzeitgeber an den Schließankern gleich. Gleiche Feldgrenze 1 und kein Alarm: nahe Sichtklasse 1/0 folgt jeder aktuellen Geometrie, entfernte wird bei Slot 0 erst in Ticks 31,62,93,…,403 aktualisiert. Bei 80 geometrisch frei, aber entfernte Sicht 0 bis 93; bei 361/362 bereits gesperrt, aber entfernte Sicht 1/1 und Watch bis 371 (since_check=32768, Gleichheitsgrenze), erst 372 Sicht 0/0/Idle und Uhr 0. Feuerzeitgeber schreitet während der ausgesetzten Sichtentscheidungen fort. Dies ist beabsichtigte Zeitverteilung, kein neuer unabhängiger DOS-Bug. Die geometrische Abfrage am Endpunkt ist nicht die geplante KI-Entscheidung; kein innerer Call-Zähler behauptet.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokaler Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): 8400 neue Zustands- und 4200 Reportpräfixvergleiche, 39 entfernte Sichtbesuchsanker, neun neue lokale Vergleichsmutationen, zehn Resetkontrollen; insgesamt 24252 Zustands-, 11946 Reportpräfixvergleiche/76 Mutationen pro Build, die bisherigen 2520 Einzelabfragesätze getrennt. Linux x86-64/GCC 14.2.0 optimiert und mit UBSan identische Ausgabe; SVG gerastert/kontrolliert. W11 tatsächliche gewöhnliche KI-Entscheidung und übersprungene Sichtphase begrenzt belegt, W09/W02/W03 erweitert, keine ganze Versuchsgruppe geschlossen. Die aktuelle Win64-Checkpoint-Zulassung schließt sowohl Türen als auch aktive Roboter aus; kein Capture/Restore getestet, keine Originalressourcen, keine privaten Workflows, kein Spielkern- oder Speicherformatpatch. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#182](https://github.com/ixylon88/Descent-Win64/issues/182) und [DOS #42](https://github.com/ixylon88/Descent/issues/42) bleiben offen. Nächster Schritt: tatsächliche Alarmumgehung der Zeitverteilung und Objekt-Slot-Verschiebung der Besuchsuhr; danach tatsächliche Pfad-/Feuerentscheidung bei Sichtverlust oder Wiedererfassung. [PR #320](https://github.com/ixylon88/DescentMaster-Revival/pull/320).


### PR #321 – Tatsächliche Alarmumgehung der KI-Zeitverteilung und Objekt-Slot-Verschiebung

[Deutsche Auswertung](D1_NATIVER_KI_ALARM_SLOT_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_AI_ALERT_SLOT_OBSERVER.md). DMR-Basis d6ad632d55e7f3be24186e8ccf229450e5aa9ef5 (#320 gemergt); neuer Win64-dev-Pin 2ae0d927d90aabe1115544387496e0088be4687f (0.0.116/Paket 34, #227 gemergt, #228 zu Beginn offen). [Evidenzmanifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json) 83 exakt geprüfte Quellblobs/44 Implementierungen, acht geänderte oder neue Blobs, KI-/Bewegungsimplementierung unverändert. #227 erlaubt nun begrenzte In-Memory-Checkpoints mit beweglichen Türen, aber noch keine aktiven KI-Roboter oder ausstehenden Alarme; kein Capture/Restore oder Ausführen der #227-eigenen Tests in dieser Forschung. Historische AI.C und AI.H erneut blobgenau am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 geprüft; AISTRUCT.H am selben Pin gelesen. Stufen 1–4, strenge Erhöhung, 3-/2-s-Timer, Hit-Verbrauch sowie Zeitverteilung/Slot-Verschiebung statisch zugeordnet. Keine tatsächliche DOS-Laufzeitmessung, kein neuer unabhängiger DOS-Bug.

![Geometrische Sicht, Objekt-Slotabhängige Prüfzeit und Alarmumgehung](figures/d1-native-ai-alert-slot.svg)

Acht nicht alarmierte künstliche Still-Wächter in getrennten 420-Tick-Läufen bei Distanz 120, jeweils nur ein tatsächlich belegter Slot 0–7 und vorangestellte freie Platzhalter; Modulo-4-Paare ergeben identische Besuchsanker/Rohresets; alle erster Besuch 31, bei gesperrter A ab 361 aktualisieren Slots 0/4 und 1/5 erst bei 372, 2/6 bei 381, 3/7 bei 383. Rohreset bei 31 0/−546/−1092/−1638, weitere von dt abhängig; 0/1 haben trotz unterschiedlicher Rohzeit in diesem Versuch dieselben Besuchsticks. Acht weitere 560-Tick-Läufe, expliziter Alarm-Eingang vor Tick 361 (kein tatsächlicher physischer Treffer): Schuss-/Wandalarm (Stufe 1/2) setzt Alarmzeitgeber, erzwingt jedoch keinen Besuch. Kontakt (3) umgeht die Zeitverteilung bis 539, bei 540 nach Ablauf vor Besuchsprüfung sofort Stufe 2/131072 und Pause. Lokaler Hit (4) wird in der erreichten KI auf Stufe 3 mit erneutem Timer 196608 reduziert, daher 1 Tick länger bis 540, bei 541 erstmals Pause. Nachbar-Hit durch die bereits gesperrte Tür wird als Stufe 3 empfangen und endet bei 540; gleicher Kontakt bei 400 und schwächere Wand bei 401 verlängern nicht (152918,151826). Kontakt bei Slot 3 setzt weiter negative Besuchsuhr; bei 540 erstmals Pause bei Rohwert −545. Alarm + BAC erlaubt bei 361 trotz Sichtklasse 1 die Erfassung des Spielers, Erinnerung 524288 gegenüber ABC 0; bei 362 beide gesperrt/Sicht 0, Erinnerung 523196 gegenüber 0, bei 540 noch 328772 gegenüber 0. Keine tatsächliche Schuss-/Pfadentscheidung; eigener Feuerzeitgeber erreicht −524288 und bleibt gesättigt.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokaler Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): absoluter Besuchs- und Alarmfrist-Oracle, tatsächlich beobachtete öffentliche Reset-/Sicht-/Zeitwerte (keine inneren Call-Zähler), 1281 bestätigte Besuchsanker, 15680 neue Zustands- und 7840 Reportpräfixvergleiche, fünf lokale Vergleichsmutationen, 16 Resetkontrollen; insgesamt 39932 Zustands-, 19786 Reportvergleiche/81 Mutationen pro Build, frühere einzelne Abfragesätze getrennt. Linux x86-64/GCC 14.2.0 optimiert und mit UBSan identische Ausgabe; SVG gerastert/kontrolliert. W11 tatsächliche KI-Entscheidung/Skip begrenzt erweitert, keine gesamte Versuchsgruppe geschlossen, kein privater Workflow, keine Änderung an Spielkern/Speicherformat, keine tatsächliche DOS-/Windows-Ausführung. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#182](https://github.com/ixylon88/Descent-Win64/issues/182) und [DOS #42](https://github.com/ixylon88/Descent/issues/42) bleiben offen. Nächster Schritt: tatsächliche Pfaderzeugung/-fortsetzung bei Sichtverlust und Wiedererfassung; danach tatsächliche Feuerentscheidung. [PR #321](https://github.com/ixylon88/DescentMaster-Revival/pull/321).


### PR #322 – Tatsächlicher KI-Pfad: Erzeugung, Verwerfen, Beibehalten und Wiedererfassung

[Deutsche Auswertung](D1_NATIVER_KI_PFAD_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_AI_PATH_OBSERVER.md). DMR-Basis 9cbd7ead7915c0894aa98928800af405185c77f1 (#321 gemergt, beide öffentlichen CI-Läufe erfolgreich); Win64-dev unverändert 2ae0d927d90aabe1115544387496e0088be4687f (0.0.116/Paket 34, 83 genau geprüfte Quellblobs/44 Implementierungen). Historische AI.C und AIPATH.C erneut blobgenau am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 geprüft; Chase-Sichtverlust, Pfadfolge, Normal-only-Verwerfen, Einfügung der Portalpunkte sowie bereits bekannte Leere-Queue-Problematik KI-10 statisch zugeordnet. Kein neuer unabhängiger DOS-Bug oder Original-DOS-Lauf.

![Erzeugter Pfad, Pfadcursor und unabhängiger KI-Modus bei Wiedererfassung](figures/d1-native-ai-path.svg)

Vier native künstliche Läufe (Normal/Station × Route/isoliert, je 500 Ticks); jeweils ein lebender Roboter in Slot 0, roboterseitige Translation absichtlich null, Drehung möglich, keine Waffe/Animation/Originaldaten. Identische ABC-Initialtrigger und öffentlicher Kontaktalarm vor Tick 100 (kein physischer Treffer); später gezielter öffentlicher Türtrigger nach Ende der Schließphase. Im Routenfall Roboter Raum 1 (z=40), Spieler Raum 2 (z=80), B sperrt bei 331, A noch frei: beide erzeugen exakt einen tatsächlichen PursuitPath-Callback, drei Wegpunkte (Segment 1/z=40, 0/z=18,75, 0/z=0; raw z=2621440/1228800/0). Portal aus 20−(40−20)/16, Ausweichpfad zum erreichbaren Segment, nicht zum Spieler. Bei Erzeugung Follow, Index 0, Richtung +1, Submode 0, Alarm None, Erinnerung erneut 524288 trotz blockierter Sicht; letzte Spielerposition unverändert. Bei 332 Normal nach erstem Schrittversuch Still, length/index 0, pursuing=false, underlying Arraywerte bleiben; Station Follow, Länge 3/Index 1; auch nach A-Sperre 361 wird der Pfad nicht neu erzeugt. Vor 352 B erneut getriggert, ab 391 Sicht 2: Station sofort Direct bei weiterhin Länge 3/Index 1 (bis 500) und Erinnerung 524288/Shot; Normal erst Still/Contact, bei 392 Direct. Kein körperlicher Wegpunktdurchlauf. Isoliert (Roboter 0, Spieler 1) sperrt A bei 361, beide erhalten nur den eigenen Mittelpunkt, genau einen Plan-Callback, bei 362 Still und Länge 0. Vor 404 A erneut getriggert, Sicht 2 ab 483, Direct ab 484. Das ist eine native Win64-Abdeckung der bereits erfassten Nichtnachbar-Variante des [KI-10 / DOS #19](https://github.com/ixylon88/Descent/issues/19); Start=Ziel, verzweigte Graphen, falsche Cursor und reale Bewegung nicht nachgewiesen.

Der Modus ist somit nicht allein aus Pfadlänge oder Arraywerten ableitbar; ein zuvor gültiger Weg kann nach aktueller Türsperre legitim noch gespeichert sein. Logische Wiederherstellung muss die relevante Zustandskombination erhalten oder deren äquivalente Rekonstruktion nachweisen; für ausgelassene inaktive Werte noch kein Beweis oder Formatbeschluss. [Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokaler Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): unabhängige gebundene/ungebundene Präfixe, vier echte Plan-Callbacks in den Hauptläufen und passende Präfix-Zählungen, 4000 neue Zustands- und 2000 Reportvergleiche, sechs lokale Vergleichsmutationen, vier Resetkontrollen; insgesamt 43932 Zustands-, 21786 Reportvergleiche/87 Mutationen pro Build, frühere 2520 Einzelabfragesätze getrennt. Optimiert und fail-fast UBSan (Linux x86-64, GCC 14.2.0) bestanden, stdout bytegleich, alle früheren Fälle erneut ausgeführt und unverändertes Manifest geprüft, SVG mit Inkscape gerastert/kontrolliert. W11 begrenzt erweitert, keine gesamte Versuchsgruppe geschlossen, kein privater Workflow/Original-DOS-/Windows-Lauf, keine tatsächliche Wiederherstellung, Spielkern- oder Speicherformatänderung. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156), [#177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [DOS #19](https://github.com/ixylon88/Descent/issues/19) bleiben offen. Nächster Schritt: tatsächliche Schussentscheidung/Projektilerzeugung, Sicht- und Mündungsbedingungen, anschließend Flug und Wirkungen; physische Pfadfolge, Pfadersatz, Zufalls- und Fernpfade bleiben eigene Zeugen. [PR #322](https://github.com/ixylon88/DescentMaster-Revival/pull/322).


### PR #323 – Tatsächliche native Schussentscheidung, Mündung und KI-23

[Deutsche Auswertung](D1_NATIVER_KI_SCHUSS_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_AI_FIRE_OBSERVER.md). DMR-Basis 4c7a253e89617bac3f54d2640be5b2c4a0642a87 (#322 gemergt, beide öffentlichen CI-Läufe erfolgreich); Win64-dev unverändert 2ae0d927d90aabe1115544387496e0088be4687f (0.0.116/Paket 34, 83 genau geprüfte Quellblobs/44 Implementierungen). Historische AI.C/LASER.C erneut blobgenau am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 geprüft, ROBOT.C am selben Pin gelesen. Lokaler Modellpunkt → Weltpunkt, Auswahl/Gun-Point-Sentinel, tatsächliche Schussqualifikation, Burst-Zeitgeber, Mündungsstrahl und getrennte Recoil-/Mündungswahl statisch zugeordnet. Neuer eigenständiger logischer Quellfehler **KI-23**, [DOS #105](https://github.com/ixylon88/Descent/issues/105) (bug, patch15a) und [Win64 Audit #229](https://github.com/ixylon88/Descent-Win64/issues/229). Kein DOS-Originallauf oder behauptetes Vorkommen in ausgelieferten Leveln.

![Gültige Nullkoordinate, blockierte Mündung, tatsächliche Schüsse und Zustand am Ende des Geburtsticks](figures/d1-native-ai-fire.svg)

Sechs getrennte echte native Läufe à 120 Ticks; ein Still-Roboter Slot 0, künstliche zwei Mündungen, Schwierigkeit 4 (Streuungsamplitude null, interne Zufallsziehungen nicht gleichgesetzt), Geschwindigkeit des Roboters null, Waffe Geschwindigkeit 2Q, life Q/16, Länge Q, Radius Q/4, Burst 3, kurze Wartezeit Q/8, lange Q/2, keine Sounds/Originaldaten/Kollision. Gültige Mündung bei (0,0,0) erreicht durch Roboter z=-2 und lokalen Offset +2, Spieler z=12: unabhängige Mündungsprüfung Raum 0, Sicht 2, logisches Fire, 120 Ticks 0 echte OnRobotShot-Callbacks, gun 0 unverändert, next_fire=-131072, rapid=0, keine Bolzen/Flashes/Lichter. Die zweite Mündung wäre legal, wird jedoch nicht gewählt. Gemeinsame Verschiebung von Roboter und Spieler um +1 in z lässt relative Geometrie unverändert und erzeugt 9 reale Schüsse (1,9,17,47,55,63,93,101,109). Historischer Code unterdrückt im entsprechenden ranged Sicht-2-Zweig denselben legitim ausgewählten Nullpunkt, setzt danach aber Recoil und nächste Mündung; Win64 blockiert auch deren Fortschaltung im getesteten Zustand. Tatsächlich blockierte Mündung (x=21, Wand x=20; erste Mündungsprobe -1, Körpersicht 2) rotiert schon bei Tick 1 ohne Schuss/Clockreset, feuert Tick 2 mit gun 1, weitere Schüsse 11,20,51,60,69,100,109,118. Kurze Portalvariante hat Mündung stets in Raum 0 aber gesperrte Ziel-Sicht; überlange künstliche Variante Mündungsprüfung -1 bevor A öffnet, danach Raum 1. Beide erste Schüsse bei 80,88,96, Geburt und Effekte im jeweiligen Mündungsraum, Roboter bleibt Raum 0. Deaktivierte Feuer-Kontrolle: logisches Fire ohne Schuss. Vor Tick 80 gesperrte Varianten rotieren beide Mündungen, kein neuer Cooldown/Burstfortschritt.

Geburt und Tickendzustand getrennt: tatsächliche erste clear-Mündung z=65536, Projektilzentrum vor Bewegung z=98304, am Ende Tick 1 z=100488, life=3004, owner=0/slot=0/Raum 0, Flash-Alter 1092 am Mündungspunkt, Licht-Rest 20753. Ohne realen Treffer bei Tick 4 altersbedingt gelöscht, Slot 0 bei Tick 9 wiederverwendet, neunter Schuss überschreibt Lichtslot 0 bei 109; erster Flash bei 120 gelöscht. Anfängliche Annahme konstanter Geschwindigkeit scheiterte am Tick 2: auch freier Bewegungsschritt rekonstruiert Geschwindigkeit aus gerundeter Verschiebung. Unabhängige exakte positive Ganzzahlrekurrenz d=floor(v*dt/Q), z'=z+d, v'=floor(d*floor(Q²/dt)/Q) ergibt z=100488/102671/104853, v=131071/131011/130951, life=3004/1912/820. Kein zusätzlicher Geschwindigkeitsbug behauptet. Für Fortsetzung sind tatsächliche Entscheidung, Mündungsindex, Burst-/Feueruhr, Bolzen-Lebensdauer/Position/Geschwindigkeit/Slot/Eigentümer sowie Effekte nicht allein aus logischem Fire oder nominaler Waffe abzuleiten.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [lokaler Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): unabhängige absolute Clock-/Geometrie-/ganzzahlige Lebenszeit-/Kinematik-Oracle, 24 tatsächliche Shot-Callbacks in Hauptläufen plus entsprechende gebundene Präfixzählungen, 1440 neue Zustands- und 720 Reportvergleiche, sechs lokale Vergleichsmutationen, sechs Resetkontrollen; insgesamt 45372 Zustands-, 22506 Reportvergleiche/93 Mutationen pro Build, frühere 2520 Abfragesätze getrennt. Optimiert und fail-fast UBSan (Linux x86-64, GCC 14.2.0) bestanden, stdout bytegleich, alle früheren Fälle erneut ausgeführt und unverändertes Manifest geprüft, SVG mit Inkscape gerastert/kontrolliert. W11 tatsächliche Schussentscheidung und W08 kurze Projektilgeburt/freie Altersretirement begrenzt belegt, W02/W03 erweitert, keine gesamte Versuchsgruppe geschlossen. Kein privater Workflow, tatsächlicher Treffer/Schaden, DOS-/Windows-Spieldurchlauf oder Restore, kein Spielkern- oder Speicherformatpatch. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141), [#150](https://github.com/ixylon88/Descent-Win64/issues/150), [#177](https://github.com/ixylon88/Descent-Win64/issues/177), neue [DOS #105](https://github.com/ixylon88/Descent/issues/105) und [Win64 #229](https://github.com/ixylon88/Descent-Win64/issues/229) bleiben offen. Nächster Schritt: tatsächliche Projektilbewegung bis Wand-/Spielerkontakt, Schaden, Löschung und Eigentümerfolgen, getrennt von reinem Altersablauf. [PR #323](https://github.com/ixylon88/DescentMaster-Revival/pull/323).


### PR #324 – Nativer Projektilkontakt: Spielerschaden, Weiterflug und EXP-02

[Deutsche Auswertung](D1_NATIVER_PROJEKTIL_KONTAKT_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_PROJECTILE_CONTACT_OBSERVER.md). DMR-Basis e7f862db6636a5499102d699d61ae33776dfbc32 (#323 gemergt, beide öffentlichen CI erfolgreich); Win64-Pin 3cc180609c4f3c17d262fc6ff8d24cb970ef2af5 (#228 gemergt, Generatorfortsetzung). [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json) 84 exakte Blobs/45 Implementierungen, sechs aktualisierte/ein neuer Blob; Bewegung und Projektil-/Trefferimplementierung unverändert. Fünf historische DOS-Blobs erneut exakt am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 geprüft. Fünf künstliche Läufe à 60 Ticks, keine Originalressourcen, kein direkter Kontakt-/Objekteingriff in der Bewegung. Gewöhnlicher und persistenter Roboterschuss (40Q Geschwindigkeit, Q Stärke): tatsächlicher Spielertreffer in Tick 10, Schild roh 6553600→6488064, Clip 1 an z=524289, Alter 0. Schiffszentrum z=851968 unverändert, Geschwindigkeit 327614 bzw. 327675; persistenter Bolzen lebt mit last_hit=-2 weiter bis Wandkontakt in Tick 28, kein zweiter Schildverlust. Unabhängige Impuls-Oracle mit Gewicht 3Q/2, Viertel der Kraft und floor(Q/3) als Reziprokwert. Pilotensalve mit zwei künstlich ko-lokalisierten Mündungen entsteht am Ende von Tick 1, erreicht Wand in Tick 15: zwei allgemeine Wall-Aufrufe, jeweils positiver Restlebenswert, ein Effekt pro Bolzen bei z=1294336. Der Wall-Callback erfasst den vorherigen Bolzenort, nicht den tatsächlichen Kontaktpunkt; direkte Spielerschädigung ohne Radialwirkung hat einen anderen Callback.

![Reale native Kontaktfolge und strikte Ablaufgrenze](figures/d1-native-projectile-contact.svg)

EXP-02 / [DOS #48](https://github.com/ixylon88/Descent/issues/48) / [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183): tatsächliche native Doppel-Dispatch-Beobachtung. Radialer synthetischer Roboterschuss mit Lebensdauer 1092: Tick 1 exakt 0 und Flug bis z=100488; Tick 2 −1092, zwei None-Callbacks desselben Bolzens und zwei separat allokierte Effekte an dieser Position. Anfangsleben 1091: bereits Geburtstick −1, zwei Aufrufe und Effekte an z=98304 ohne Bewegung. Kein Schadensempfänger im kleinen Radius, kein doppelter Schildverlust behauptet. DOS-Quellfehler bereits erfasst, Win64 bewahrt Verhalten ausdrücklich; kein neuer Bug und keine Korrektur. [Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): zusätzliche 600 Zustands-/300 Report-Präfixvergleiche, 14 Mutationen, fünf Resetkontrollen; kumulativ 45972/22806/107 je Build, 2520 frühere Einzelabfragesätze getrennt. Linux x86-64/GCC 14.2.0 optimiert und mit fail-fast UBSan bestanden, identische Ausgabe; SVG gerastert/kontrolliert. Explorative radiale Primärlaser-Konfiguration wurde zu Recht abgewiesen; final zugelassene radiale Roboterschüsse und gewöhnliche Piloten-Wandkontrolle. W08/W11 und W02/W03 begrenzt erweitert, keine ganze Versuchsgruppe geschlossen, kein echter DOS-/Windows-Spieldurchlauf, kein Restore, keine privaten Workflows oder Spielkern-/Speicherformatänderung. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) und [DOS #48](https://github.com/ixylon88/Descent/issues/48) bleiben offen. Nächster Schritt: tatsächliche radiale Schadens-/Kraftwirkung je Empfänger, Parent-/Typfilter und tödliche Treffer gegenüber Effektallokation. [PR #324](https://github.com/ixylon88/DescentMaster-Revival/pull/324).


### PR #325 – Tatsächliche radiale Empfänger: EXP-02 verursacht doppelte Schadens- und Impulswirkung

[Deutsche Auswertung](D1_NATIVER_RADIALER_EMPFANG_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_RADIAL_RECIPIENT_OBSERVER.md). DMR-Basis 4484f2c1aaa0dad86aba86e1a204628923870dbd (#324 gemergt, beide öffentlichen CI erfolgreich), aktueller Win64-Pin 8309129d015ae51b42f73cb651f504e14bbfeeee (#230 Fusion-Fortsetzung gemergt); [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json) 84 exakte Blobs/45 Implementierungen, fünf geänderte Blobs, räumliche Projektil-/Treffer-/Explosionsroutinen unverändert. Fünf historische DOS-Quellblobs am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 erneut bytegenau bestätigt. Vier künstliche Instanzen à 38 Ticks mit acht konsistent zugeordneten Roboterslots: deckungsgleiche Konfiguration mit geschlossenem oder offenem Portal, nicht-radialem Ablauf oder unterdrücktem radialen Effektclip. Ein tatsächlicher Schuss in Tick 1, Lebensdauer 1091→−1 vor Bewegung, Eigentümer 0, Position z=98304, Radius 24Q und Spitzenwert 12Q für Schaden und Kraft. Beide tatsächlichen OnImpact-Callbacks lesen unmittelbar nach der Empfängerschleife, nicht erst am Ende des Ticks. Spieler d=11,5Q, D=6,25Q=409600, Schild 6553600→6144000→5734400 (100→93,75→87,5), Geschwindigkeit 136531→273062, unabhängig ganzzahlig als floor(D·floor(Q/3)/Q) je Aufruf geprüft. Kein separater direkter Spielertreffer. Damit tatsächlicher nativer Doppel-Schadens- und Doppel-Impuls-Zeuge für [EXP-02 / DOS #48](https://github.com/ixylon88/Descent/issues/48) / [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183).

![Tatsächliche Empfängerwerte beider Aufrufe und verzögerte Körperlöschung](figures/d1-native-radial-recipients.svg)

Eigentümer und gleichartige Robotertype unberührt, robuster andersartiger Empfänger 100→90→80 und vx −5Q→−10Q. Exakte schnelle Distanz 18+3·16/8=24Q ausgeschlossen. Ziel im anderen Zimmer mit geschlossenem Portal unverändert, offen 100→98,5→97. Slot 3 Schild 8→0→−8, Slot 4 4→−4→−4 trotz zweitem Impuls vx −4Q→−8Q; zweiter Aufruf zählt nicht nochmals Slot 4. Slot 7 12→6→0 bleibt lebend. Callback-Reihenfolge geschlossen 2,3,4,7 / 2,3,7, offen zusätzlich Slot 6 jeweils; zwei Abschüsse, kein Pilotenscore. Hüllen tödlich getroffener Roboter sichtbar bis Tick 29, Explosionen ab 15 mit zwei separaten Todeseffekten, ab 30 Hüllen unsichtbar bei weiterhin gespeicherten Effekten. Nicht-radiale Kontrolle ohne Empfängerschaden/Impact; NoClip-Kontrolle ohne zwei radiale Effektspeicherungen, aber identische übrige Projektion über 38 Endpunkte und gleiche Aufruf-/Schadens-/Todesfolge. DOS allokiert Feuerball vor der Empfängerschleife (Fehlschlag unterdrückt Wirkung), Win64 wendet logische Wirkung vor AddImpact an; bereits historisch dokumentierter Unterschied, NoClip ist kein Allokationsfehlschlag und keine getestete Kapazitätserschöpfung. Kein neuer unabhängiger DOS-Bug; Besitzer-Null-/Recycling-Risiken DOS #45/#59 bleiben separat.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): unabhängige ganzzahlige Impuls-/Distanz-/Schadens- und Ereignisanker, tatsächliche synchrone Callback-Snapshots, 304 zusätzliche Zustands-/152 Report-Präfixvergleiche, 24 Mutationen und vier Resets, 38 NoClip-Querprojektionen separat. Kumulativ 46276/22958/131 je Build, 2520 frühere Einzelabfragesätze getrennt. Linux x86-64/GCC 14.2.0 optimiert und fail-fast UBSan bestanden, identisches stdout, alle vorherigen Fälle erneut ausgeführt; SVG gerastert/kontrolliert. W08/W11 und W02/W03 begrenzt erweitert, keine ganze Versuchsgruppe geschlossen, kein realer DOS-/Windows-Spieldurchlauf, Restore, tatsächlicher Allokationsfehlschlag, private Workflows oder Änderung an Spielkern/Speicherformat. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) und [DOS #48](https://github.com/ixylon88/Descent/issues/48) bleiben offen. Nächster Schritt: tatsächliche radiale Wirkung auf den Piloten bei Unverwundbarkeit, exakt null und Tod, Urheber-/Zurechnungsvarianten oder begrenzte Effektkapazität getrennt untersuchen. [PR #325](https://github.com/ixylon88/DescentMaster-Revival/pull/325).


### PR #326 – Radiale Spielerwirkung: Unverwundbarkeit, Schildgrenze, Todesphase und DMG-01

[Deutsche Auswertung](D1_NATIVER_SPIELER_RADIAL_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_PILOT_RADIAL_OBSERVER.md). DMR-Basis 2b0cb8d7ae44c9ed9b7dec4a311edf97894a3bd0 (#325 gemergt, beide öffentlichen CI erfolgreich), unveränderter Win64-Pin 8309129d015ae51b42f73cb651f504e14bbfeeee; [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json) 84 exakte Blobs/45 Implementierungen. Vier relevante historische Quellblobs am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 erneut exakt bestätigt. Sieben künstliche Läufe à 16 Ticks, zwei tatsächliche EXP-02-Aufrufe in Tick 1 mit D=409600 (6,25Q), z-Impuls 136531 je Aufruf. Anfangsschilde 819200→409600→0 lebend; 819199→409599→−1 tödlich; 409600→0→−409600 tödlich; 409599→−1→−1 tödlich bereits im ersten Aufruf. Zweiter Impuls wirkt sogar nach tödlichem Treffer, kein weiterer Schildabzug/Paletteffekt. Akzeptierter roter Treffer (24,−3,−3), zwei Treffer (30,−6,−6) saturiert. Unverwundbar bei null Schild: beide Impulse, kein Schaden/Blitz. Schutzflag wirkt bei Restzeit 0 und sogar −1 während der beiden Aufrufe, strikte Ablaufprüfung löscht das Flag erst am Tickende, bei Gleichheit in Tick 2; synthetische negative Startzeitwerte bleiben erhalten. DOS prüft das Flag vor GameTime-Fortschaltung und Objektbewegung, kein echter DOS-Lauf oder vollständiger Äquivalenzbeweis. Todesflag bereits im jeweiligen Callback, dort noch Flying/elapsed=0, erst Tickende Tumbling/elapsed=0 mit freier Todeskamera und neu gesetzter Rotation; Tick 2 elapsed=1092, Tick 16=16384, Leben unverändert. Kein Ghost/Spielerexplosion/Respawn, keine weiteren Treffer nach Ablauf in diesem Versuch.

![Grenzwerte der radialen Spielerwirkung und Todesphase](figures/d1-native-pilot-radial.svg)

DMG-01: COLLIDE.C 1548–1594 kehrt bei Unverwundbarkeit vor einem zweiten Test desselben Flags zurück. Die für blauen Trefferblitz vorgesehene Verzweigung ist logisch unerreichbar. [DOS #106](https://github.com/ixylon88/Descent/issues/106) Bug für getrennte patch15a-Entscheidung (toten Code entfernen oder explizit gewählte sichtbare Änderung); [Win64 #231](https://github.com/ixylon88/Descent-Win64/issues/231) Audit: keine tote Blau-Verzweigung im Port, tatsächlich erreichbares Verhalten kompatibel im getesteten Schutzfall. Kein Nachweis einer beabsichtigten blauen Färbung oder eines Retail-Laufzeitfehlers. Separat von [DOS #48](https://github.com/ixylon88/Descent/issues/48)/[Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183).

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): zusätzliche 224 Zustands-/112 Report-Präfixvergleiche, 63 lokale Mutationen, sieben Resets; kumulativ 46500/23070/194 je Build, 38 NoClip-Querprojektionen und 2520 frühere Einzelabfragesätze separat. Linux x86-64/GCC 14.2.0 optimiert und fail-fast UBSan bestanden, identisches stdout, alle vorherigen Fälle erneut ausgeführt. SVG gerastert/kontrolliert. W08/W11 und W02/W03 begrenzt erweitert, keine gesamte Versuchsgruppe geschlossen, kein realer DOS-/Windows-Spieldurchlauf, Restore, keine privaten Workflows oder Spielkern-/Speicherformatänderung. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141) und oben genannte Issues bleiben offen. Nächster Schritt: tatsächliche Spielerexplosion/Ghost/Ausrüstungsabgabe und Zurechnungsvarianten in getrennten kontrollierten Fällen. [PR #326](https://github.com/ixylon88/DescentMaster-Revival/pull/326).


### PR #327 – Spielerexplosion, Ghost, Ausrüstungsabgabe und fehlende radiale Port-Wirkung

[Deutsche Auswertung](D1_NATIVER_SPIELERTOD_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_PILOT_DEATH_OBSERVER.md). DMR-Basis d3eb3e48abbae360201f21ae5ecc630164eaa6c1 (#326 gemergt, beide öffentlichen CI erfolgreich), unveränderter Win64-Pin 8309129d015ae51b42f73cb651f504e14bbfeeee, [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json) 84 exakte Blobs/45 Implementierungen. Fünf historische Quellblobs am Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 erneut verifiziert (OBJECT, FIREBALL, COLLIDE, GAME, GAMESEQ). Drei künstliche Instanzen à 138 Ticks, eigentlicher tödlicher Roboterschuss in Tick 1, zwei EXP-02-Aufrufe, Startschild 819199→−1, zwei Robotertode und Score 1234. Schütze auf 30Q Feuerabstand konfiguriert; nur ein Schuss. Todeszeit in Tick 121 exakt 131072=2Q, noch Tumbling; in Tick 122 132164>2Q Ghost/Exploded und Explosionsalter 0. Zentrum z=915163 bleibt fixiert und beide Geschwindigkeiten null, gültige Todeskamera, anschließend Explosionsalter 1092 in Tick 123 und 17476 in Tick 138. Je zwei Trümmerteile (künstliche Radien Q/4,Q/2) bewegen sich bereits im Entstehungstick, Restlebenszeit 2Q−dt. Ausrüstungsabgabe exakt 20 Objekte bei Vulcan mit 200 Schuss, 22 bei ausschließlich 200 Vulcan-Schuss (drei Munitionsboxen), null bei explizit abgeschalteter Abgabe (kein vollständiger Arcade-Modus). Identität, Reihenfolge, Cargo, Animationsphase/Position/Geschwindigkeit/Lebenszeit einzeln verglichen. Einmalige Meldung über zwei verlorene Geiseln in Tick 122, Inventar/Geiselzahl/Leben im Ghostzustand bis Bestätigung unverändert. Separater konsumierender Audiolauf je Fall: ein ShipFireball (31) vor dem Blast und ein ShipExplosion (11) in Tick 122 an Blastposition, Endzustand stimmt mit nicht konsumierendem Lauf überein; keine Audioausgabe gemessen.

![Strikte Todeszeitgrenze und fehlende Spieler-Radialwirkung im Port](figures/d1-native-pilot-death.svg)

Vorzeitiger Fortsetzungsversuch exakt bei 2Q wird abgelehnt; nach Tick 138 genau einmal angenommen. Zwei Leben→eins, 100Q Schild/Energie, neue Rookie-Ausrüstung, Startpose und normaler Flug; Schlüssel, Welt-Drops, Score, Abschusszahl und Tickwert bleiben erhalten, Geiseln/alte Todeseffekte verschwinden. Letztes Leben→GameOver, keine neue Flugphase (Kontrolle ohne Ausrüstungsabgabe). Historisch: getrennte Objekt- und Spieler-Schilde, Objekt beim Eintritt 1000Q, Palette zurückgesetzt (nicht als gemessene DOS-Grafik behauptet). DOS-Spielerexplosion nach erfolgreicher Allokation radial mit Schadenpeak 50Q/Radius 40Q/Kraftpeak 150Q und Spieler als Parent, zusätzliche gewöhnliche Explosion nicht radial. Tatsächlicher nativer Zeuge: stationärer Roboterslot 7 sichtbar bei (12Q,0,1,5Q) und 0 Schild; zu Blastzentrum (0,0,915163) unabhängige schnelle Distanz 1111771<40Q, Sicht frei. Bedingter historischer Rohschaden 1887087 (~28,79), statische Formel, kein DOS-Ausführungsmesswert. Native Wirkung: Schilde exakt 0 vor/nach, unveränderte Geschwindigkeit, kein neuer Hit/Kill/Score. PilotExplosion reiht nur Sound ein, Ghost/Trümmer/Abgabe folgen separat. [Win64 #233](https://github.com/ixylon88/Descent-Win64/issues/233) neuer konkreter Port-Auditfall unter [#183](https://github.com/ixylon88/Descent-Win64/issues/183), kein neuer historischer DOS-Bug und nicht EXP-02. DMG-01 Präferenz ergänzend in [Win64 #231](https://github.com/ixylon88/Descent-Win64/issues/231)/[DOS #106](https://github.com/ixylon88/Descent/issues/106): optionale grafische Korrektur für Win64 wahrscheinlich gewünscht, Standard unverändert; Umsetzung/Patch15a-Entscheidung getrennt.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp) und [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): zusätzliche 828 Zustands-/414 Report-Präfixvergleiche, 21 lokale Mutationen, drei Resets nach Fortsetzung, getrennte frühzeitige und einmalige terminale Fortsetzungs- und Audiokontrollen. Kumulativ 47328/23484/215 je Build, 38 NoClip-Querprojektionen und 2520 geometrische Einzelabfragen separat. Linux x86-64/GCC 14.2.0 optimiert und fail-fast UBSan bestanden, identisches stdout, alle vorherigen Fälle erneut ausgeführt, SVG gerastert/kontrolliert. W08/W11 und W02/W03 begrenzt erweitert; [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141) und genannte Audits bleiben offen. Kein realer DOS-/Windows-Spieldurchlauf, kein echter Allokationsfehlschlag, Restore, keine privaten Workflows oder Spielkern-/Speicherformatänderung. Nächster Schritt: tatsächliche Besitzer-/Zurechnungsvarianten und die Auswirkung begrenzter Effektkapazität getrennt untersuchen. [PR #327](https://github.com/ixylon88/DescentMaster-Revival/pull/327).


### PR #328 – Spielerexplosion korrigiert, tatsächliche Abschusszurechnung und getrennte Kapazitätsgrenzen

[Deutsche Auswertung](D1_NATIVER_EXPLOSIONS_ZURECHNUNG_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_BLAST_CREDIT_OBSERVER.md). DMR-Basis 85a019a967606df1ef0f86b035ba7d95eda4fa35 (#327 gemergt, beide öffentlichen CI erfolgreich); neuer Win64-Pin 728f3254045dde1857e31f681301857dbff9d9aa, fünf Commits nach dem bisherigen Pin, [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json) nun 87 exakte Blobs/48 Implementierungen. [Win64 #234](https://github.com/ixylon88/Descent-Win64/pull/234) stellt die radiale Spielerexplosion wieder her; der Befund von #327 bleibt für dessen alten Pin gültig. Tatsächlich erneut gemessen am alten Zeugen: Slot 7, Sicht frei, schnelle Distanz 1111771, historische bedingte Formel 50Q−floor(1111771·50Q/(40Q))=1887087; tatsächliche Schilde jetzt 0→−1887087, stationäre Geschwindigkeit unverändert. Spieler als Besitzer erlaubt Wirkung auch auf die beweglichen gleichartigen Roboter 0/1, Slot 6 hinter geschlossenem Portal unverändert. Hit-Folge 2,3,4,7,2,3,7,0,1,2,5,7. Geprüfte Einzelkillereignisse (separate verbrauchende Läufe): Tick 1 Slot 4 und 3, Schütze 0 (Roboter), keine Punkte, Abschüsse zählen. Tick 122 Slot 7, Quelle −1 (Spieler), +100, exakt ein Ereignis. Score 1234→1334; im vierten Fall 49900→50000, Extra-Leben bereits während Ghost, 1→2. Erst explizite Fortsetzung nach Tick 138 belastet das Leben 2→1 und ermöglicht neuen Flug statt GameOver (Kontrollfall 1234→1334, 1→0). Je ein ShipFireball und ShipExplosion, kein späterer weiterer Spielerblast. Sieben DOS-Blobs an f6fb1c30a06725b403dfa7db4b251ecea1c3efc1 geprüft: OBJECT.C/H, FIREBALL.C, COLLIDE.C, GAUGES.C, GAMESEQ.C, PLAYER.H; historische Zurechnung, 50000-Punkte-Regel (Einzelspieler ohne Cheats) und spätere Lebensbelastung im Quelltext bedingt übereinstimmend, keine Originalausführung.

![Abschuss und Extraleben, geschätzte Kapazität gegen tatsächlich gefüllten visuellen FIFO](figures/d1-native-blast-credit.svg)

Getrennte Kapazitäten: Sechs vorbereitete künstliche Todesausgänge (kein Roboterschuss in diesem Teil) mit 347/348/349 reservierten Levelindizes, einzig relevantem beweglichem Empfänger bei 8Q, Start 100Q Schild, Quad-Drop an/aus. Genau 2Q in Tick 120, Blast in Tick 121. Geschätzte Belegung (Reservierungen+Spieler+Drop) 348/349/349/350/350/351. Unter 350 Radiuswirkung 40Q Schaden und Impuls, sonst 0; Ghost und einmaliger Sound immer, kein Wiederholungsversuch; Drop separat angenommen. 351 ist nur ein Schätzwert unabhängiger Stores, nicht ein nachgewiesener überfüllter historischer Objektpool. DOS-Fireball-Allokation dagegen vor radialem Schaden, verknüpfter Klang nur bei erfolgreicher Allokation. Zusätzlich zwei normale Kunstflüge mit echtem 128-Impact-FIFO gegen clip-losen Nullkontrollfall. Primärfeuer Ticks 1–75, Pause 76, kurze radiale Sekundärwaffe Tick 77. EXP-02 löst zweimal aus, beide Fälle −256902 Roboterschild, ein Kill mit Besitzer −1 und +100 Score, gleiches Schiff (Schild 100Q) und Flugprojektion; voller Puffer recycelt älteste Slots 26/27, restliche 126 bis auf Alter identisch. Native visuelle Begrenzung ist keine historische Allokationssperre. [Win64 #233](https://github.com/ixylon88/Descent-Win64/issues/233), [#183](https://github.com/ixylon88/Descent-Win64/issues/183), [DOS EXP-02 #48](https://github.com/ixylon88/Descent/issues/48), [#177](https://github.com/ixylon88/Descent-Win64/issues/177), [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301): bisheriger konkrete Port-Auditfall unabhängig am neuen Pin verifiziert; Kapazitäts-/Cue-Modell und historische Ausführung bleiben eigenständige Vergleichspunkte. Kein neuer unabhängiger DOS-Bug.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): vier Todesfälle à 138 Ticks, nun 1104/552/26 statt 828/414/21 Zustands-/Report-Präfixvergleichen/lokalen Mutationen; kumulativ 47604/23622/220 je Build. Sechs Kapazitätskontrollen, FIFO-Paar, je vier getrennte Sound-/Kill-Abfragen, Resets und terminale Fortsetzungen, 38 NoClip-Querprojektionen und 2520 geometrische Sets separat. Linux x86-64/GCC 14.2.0, check-only PASS, optimiert und fail-fast UBSan PASS, identische Ausgabe; alle früheren Fälle erneut ausgeführt und SVG gerastert/kontrolliert. Kein DOS-Lauf, kein echter Erschöpfungsversuch eines gemeinsamen DOS-Allokators, keine Wiederherstellung, keine Originalassets, privaten Workflows oder Spielkern-/Speicherformatänderungen. W08/W11 und W02/W03 begrenzt erweitert. Als Nächstes kontrollierte In-Memory-Fortsetzung der derzeit zugelassenen Live-Flug-Teilzustände, Todes-/Wiedergeburtsfälle bis zur getrennten Freigabe offenhalten. [PR #328](https://github.com/ixylon88/DescentMaster-Revival/pull/328).


### PR #329 – Echte In-Memory-Fortsetzung: aktive Türreihenfolge und gepufferte Eingaben

[Deutsche Auswertung](D1_NATIVER_FORTSETZUNGS_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_LIVE_CONTINUATION_OBSERVER.md). DMR-Basis 3eec7e708c7858047a8c3c9ec2b13c017e073d37 (#328 gemergt, beide öffentlichen CI erfolgreich); neuer Win64-Pin bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00 nach [Win64 #238](https://github.com/ixylon88/Descent-Win64/pull/238). [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json) 87 exakte Blobs/48 Implementierungen, neun neue Blob-IDs. Alter Beobachter erneut vollständig ausgeführt, nun zusätzlich tatsächliche öffentliche CaptureCheckpoint/RestoreCheckpoint-Funktionen statt früherer Präfix-Replays. Durchlaufende Referenz ohne Capture/Restore; separate Quelle zerstört, frische Instanzen aus identischer Kunstlevel-Rezeptur, keine früheren Eingaben wiederholt. Report-Owner der neuen Instanz eigenständig; kein Replay alter Callbacks.

![Aktive Türreihenfolge und Tickrest als eigenständige Fortsetzungszustände](figures/d1-native-live-continuation.svg)

A: Gleich lange automatische Türen A,B,C und ein lebender gewöhnlicher Still-Roboter ohne Waffe in vier Räumen. Einmaliger und wiederholter Restore ab Tick 350, öffentliche Projektion von Schiff/Türen/Masken/Cues/Roboterbewegung/Awareness/Pfad/Gelenken/Sicht/Schild bis Tick 356 gleich der Referenz. Zusätzlich absichtlich gültige Vertauschung der ersten beiden aktiven IDs im Checkpoint (vorher dieselben öffentlichen Einzelwerte): A-B-C lässt in Tick 351 B aktiv, B-A-C dagegen A; C-A-B lässt A aktiv, A-C-B dagegen C; korrekt geladene Türen werden in Tick 352 vollständig inaktiv. Sichtbarkeit des beobachteten Roboters in Tick 351 in allen vier Fällen null, kein zusätzlicher KI-Sichtunterschied behauptet. Vier falsche Varianten pro Türfall (ungültiger Tickrest 1e9, doppelte aktive ID, doppelter freier Projektilslot, unpassender Roboterslot) werden auf demselben frischen Kandidaten abgewiesen, öffentliche Anfangsprojektion/Report unverändert, gültige Wiederherstellung danach erfolgreich. Nicht frischer Kandidat zusätzlich abgelehnt. WALL.C (1112ebf08c652a60a7de5b42269fd1e0400de4f9) am historischen Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: Kompaktierung und aufsteigender Updateindex; STATE.C (49acde87f394f336ab9167b3970d701ad7494204) Zeilen 714–720/998–1001 schreibt/liest ausdrücklich aktive Anzahl und Reihenfolge. Beide Blobs lokal verifiziert; statisch, kein DOS-Reload. DIFF braucht sowohl stabile Einzelidentität als auch geordnete aktive Liste; nicht sortieren.

B: Offener Zweiraum-Kunstflug mit zwei tatsächlich lebenden Primärbolzen nach 20 ms, Rampen Pitch/Heading gesetzt; 2 ms mit drei Feuer-Taps, noch Tick 1, Rest 320000000 (ns×60). 11333333 ns später Rest 999999980, kein zusätzlicher Tick, erneuter vollständiger Restore exakt dort. +1 ns führt zu Tick 2/Rest 40. Richtige Restores und kontinuierliche Referenz: vier Bolzen, fünf Concussion-Runden, Energie 6406144 roh (97,75Q); absichtliche gültige Gegenprobe ohne Taps: zwei Bolzen, sechs Runden, 6455296 (98,5Q). Primär noch im Cooldown; Missile und Flare tatsächlich ausgelöst. Vergleiche bis Tick 30 inklusive neuer Primäranforderung, aller öffentlichen Spielerressourcen/Inventar/Projektilwerte/Lichter und sichtbarer Palettenfarben. Am Ende vier gleiche geordnete konsumierbare Kampfsoundereignisse, zweite Abfrage leer; keine Wiedergabe oder vollständige HUD-Projektion. Vor erstem abgeschlossenen Tick, im tatsächlich erreichten Tumbling (Tick 1) und Ghost (Tick 122) Capture abgelehnt, öffentliche Projektion unverändert; keine Todeszustände freigegeben.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): GCC 14.2.0/Linux x86-64, check-only PASS, optimiert und fail-fast UBSan PASS, identische Ausgabe; SVG gerastert/kontrolliert. Bisherige Präfixsummen 47604/23622/220 unverändert (38 NoClip, 2520 geometrische Sets separat); neu 132 Fortsetzungsvergleiche (40 Tür/92 Tastendruck), 50 erfolgreiche Loads (darunter drei valide kausale Gegenproben), zehn abgelehnte Restores, drei abgelehnte Captures. Nicht als Präfixvergleiche gezählt. W02/W03 und W08/W11 begrenzt erweitert. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#141](https://github.com/ixylon88/Descent-Win64/issues/141) weiterhin offen. Kein neuer unabhängiger DOS-Bug, kein realer DOS-/Windows-Spiel- oder Datei-Reload, keine Engine-/Formatänderung, keine privaten Workflows; Baseline-Identifikation und Veröffentlichung sind separat. Nächster Schritt unabhängige Wiederherstellung beschädigter/explodierender Wände samt geordneten Effekten und Druckwellen. [PR #329](https://github.com/ixylon88/DescentMaster-Revival/pull/329).


### PR #330 – Native Fortsetzung beschädigter und explodierender Wände

[Deutsche Auswertung](D1_NATIVER_WANDEXPLOSIONS_FORTSETZUNGS_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_BLAST_WALL_CONTINUATION_OBSERVER.md). DMR-Basis 1fa7ef82dccbfc232c26482e0ec73e6ee857c821 (#329 gemergt, beide öffentlichen CI erfolgreich); Win64-dev unverändert bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00 (0.0.118-03/#238), 87 blobgenau geprüfte Quellen/48 Implementierungen, unverändertes Manifest. Kein Vorgriff auf #239. Unabhängige native Fortsetzung, tatsächliche öffentliche Capture/Restore-Funktionen; Quelle vernichtet, frische Instanzen, keine Wiedergabe alter Eingaben. Künstlicher Dreiraum-Korridor, gezielte öffentliche Schadenskontakte an Rückseiten (nicht Projektilflug), anschließende echte Flugticks.

![Wandbild, Passage, geordnete Feuerbälle und Druckwellen](figures/d1-native-blast-wall-continuation.svg)

A: Nach Tick 1 Schaden 80Q → 20Q HP/Bild 3, Passage geschlossen, Freigabe anhaftender Objekte nein. Restore dieses Zustands; ein Rohquant zusätzlicher Schaden bricht die Wand. Direkter Treffer 80Q+1 erzeugt gleiche endgültige HP 1310719, beide Seiten sofort passierbar und Freigabe ja, aber Bild -1 statt 3. Tick 12 erster Feuerball (Alter 12015), Schild 6487543; Tick 46 genau 3Q/4, 18 Feuerbälle, Bilder 3/-1; Tick 47 Alter 50244, beide Bild 4; Tick 61 Alter Q, 32 Feuerbälle, Schild 6048719; Tick 180 keine Effekte, Schild unverändert. Tatsächlicher Restore des beschädigten und gerade gebrochenen Zustands sowie bei 46/47/61/120/180; alle gemessenen Spielwirkungen stimmen trotz unterschiedlichem gehaltenen Bild mit jeweiliger Referenz überein, kein Renderer/keine echte haftende Fackel. Unabhängige ganzzahlige N(A)=floor(32 floor(A²/Q)/Q), Größe 0x48000+floor(0x90000*i/32), Geburts-/Altersregel inkl. Geburtstick, Segment/Clip/Reihenfolge und Verfall bei 2Q. 188 Fortsetzungsvergleiche/7 Loads/ein Cue.

B: Wand 1 fern vor Wand 0 nah zum selben Zeitpunkt zerstört, geordnete Liste [1,0]. Valide Gegenprobe [0,1] vertauscht nur die Reihenfolge, Anfangsprojektion identisch. Tick 12: erster Effekt-, Bewegungs- und Schildunterschied; Zuordnung der Zufallsziehungen zu physischer Wandfläche ändert Position des jeweils zugehörigen Feuerballs. Schild 6373066/6487543, Schiff z 1841591/1836010 roh. Tick 46 je 36 Effekte, Schild 6325836/6217837; Tick 61 je 64, Schild 6200972/6141464, z 1954784/1917459; Tick 180 je null, z 2016322/1951472. Richtig einmalig und nach jedem Tick bis 181 erneut geladene Instanzen stimmen bis 182 mit kontinuierlicher Referenz überein. Zwei Sound-Datensätze erhalten und einmalig konsumiert, erneuter Restore nach Entnahme spielt nicht erneut ab. Fehlende/doppelte aktive ID, verfrühtes gehaltenes Endbild, verfrühter Sound und unmögliches Alter +1 roh abgewiesen, Kandidat beobachtbar unverändert, gültiger Retry. 547 Vergleiche/186 Loads (eine valide alternative Geschichte)/5 abgelehnte Restores.

Statischer DOS-Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: WALL.C 1112ebf08c652a60a7de5b42269fd1e0400de4f9 (330–357), FIREBALL.C 8dcc41ebacbeb04e8ae41509917326d725779b84 (1141–1278), STATE.C 49acde87f394f336ab9167b3970d701ad7494204 (713–755/972–1036), alle blobgenau geprüft. Beide Flags sofort, separate Zehn-Slot-Liste, zwei Zufallsziehungen je Feuerball, jeder vierte radial, Endbild strikt >3/4; v7 speichert Wand/Texture/aktive Türen, nicht Explosionsscheduler. Bekannter WST-01 [DOS #88](https://github.com/ixylon88/Descent/issues/88) kausal relevant, kein weiterer unabhängiger DOS-Bug; WST-03 #89 Kapazität separat, kein DOS-Reload und kein Gleichsetzen der RNG-/Slotordnung. DIFF: bedingtes gehaltenes Bild und geordnete Zufallsverbraucher nicht weglassen/sortieren.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): GCC 14.2.0/Linux x86-64, check-only PASS, optimiert und fail-fast UBSan PASS, stdout bytegleich; SVG gerastert/kontrolliert. 735 neue Fortsetzungsvergleiche/193 Loads/5 abgelehnte Restores; kumulativ 867/243/15 plus 3 abgelehnte Captures. Bisherige Präfixsummen 47604/23622/220, 38 NoClip, 2520 geometrische Sets separat; alle alten Fälle erneut ausgeführt. W02/W03 und W08/W11 begrenzt erweitert, keine gesamte Versuchsgruppe abgeschlossen. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) bleiben offen. Keine Spielkern-/Formatänderung, realer DOS-/Windows-Spiel-/Datei-Reload, Originalassets oder private Workflows. Nächster Schritt: tatsächliche Fortsetzung haftender Leuchtfackeln nach Integration/Pin von Win64 #239. [PR #330](https://github.com/ixylon88/DescentMaster-Revival/pull/330).


### PR #331 – Native Fortsetzung haftender Leuchtfackeln: Kontaktfläche und Identität

[Deutsche Auswertung](D1_NATIVER_FACKEL_FORTSETZUNGS_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_FLARE_CONTINUATION_OBSERVER.md). DMR-Basis e0806bcf3bc56c0ed15c4a1876c6e06cf868bc2c (#330 gemergt, beide öffentlichen CI erfolgreich); neuer Win64-Pin fc413a82a5bb7033458589d714df9eaafa4f3b25 (0.0.118-04, [Win64 #239](https://github.com/ixylon88/Descent-Win64/pull/239) gemergt), fünf [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json)-Blob-IDs geändert, 87 blobgenau geprüfte Quellen/48 Implementierungen. [Original-Game-Fixes](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/docs/original-game-fixes.md#restoring-pending-effects) führt WST-01 und RST-04 ausdrücklich als strukturell vermieden im nativen In-Memory-Checkpoint; Dateiladen weiterhin offen. Kein erneuter Win64-PR nötig. Upstream-Test gelesen, nicht als dieser unabhängige Lauf ausgeführt.

![Dünner Raum, exakte Kontaktfläche, Licht, unabhängige Effekte und Slot-Generation](figures/d1-native-flare-continuation.svg)

A: Künstlicher Vierraum-Korridor, Tiefe Raum 1 = Q/8, Fackelradius Q/4, Ausgangspunkt (3,0,2), Schüsse per tatsächlicher Eingabe Ticks 1/22 (Geschwindigkeit 96Q, künstliche Basislebenszeit 4Q). Beide echten Kontakte bei 12/33 liefern Positionsraum 0, z=1302528=19,875Q, tatsächliche Wand (1,4). Slots 0/2, Schussidentitäten 1/2, zwei verschiedene Restlebenszeiten 227916/206533 bei Tick 33. Separate Quelle nach erstem Kontakt zerstört; einmaliger Restore und wiederholter Restore jeder Grenze bis 154 stimmen mit kontinuierlichem Kontrollflug bis 155 überein. Öffnungsanforderung an andere Tür nach Tick 44 → beide weiterhin gebunden. Richtige Tür von hinten nach Tick 58 → Freigabe ja, Passage noch geschlossen, beide Fackeln noch gebunden; Restore exakt dort. Tick 59 beide gelöst (Segment -1, Seite 4, stationär), Restleben 16384, Licht 54046/49062. Tick 74 beide Leben, exakt 0, Licht 21278/16294; Tick 75 beide weg, noch zwei Kontaktblitze; Tick 132 ein Blitz, 153 null. Unabhängige Lichtrechnung 2(min(2Q,Leben)+((Zeit XOR Phase[Slot mod 16]) mod 16384)), Phasen 0x1234/0x2468 (slotgebunden), kein Pixel-/Renderervergleich. Kontaktblitze separat ab tatsächlichem Geburtstick Alter 0, Größen-/Clip-/Segment-/z-/Altersprüfer, Verfall bei 2Q. Vier geordnete Schuss-/Kontakt-Cues (23/27/23/27) bei 44, zwei Tür-Cues (33/31) bei 60 konsumiert; nach erneutem Restore kein Replay. Fünf ungültige Varianten nur an zweiter Fackel: falscher Positionsraum als Kontakt, fehlender Eigentümer trotz langer Lebenszeit, fehlende Seite, nichtstationär, doppelter Slot. Gültiger Retry, beobachtbare frische Zustände/Reports unverändert. 436 Fortsetzungsvergleiche/146 Loads/5 abgewiesene Restores/6 Cues.

B: Einzelne Fackel nach tatsächlich erreichtem Tick 235 Restzeit 7278, Slot 0/Schuss 1, späte Türfreigabe verlängert nicht; frische Restores nach Quelle und unmittelbar nach Anforderung stimmen mit getrennten kontinuierlichen Kontrollen überein. Tick 242 natürliche Entfernung mit/ohne Freigabe. Im geschlossenen Fall tatsächlicher Primärsalvo im selben Tick, Slot 0 wiederbelegt mit Schuss 2/Laser/keine Kontaktseite, Leben 131072. Zweimaliger Restore vor bzw. nach Öffnen der alten Tür. Zwei neue Laserbolzen vor ihrem ersten neuen Wandkontakt zwölf Ticks identisch zum geschlossenen Kontrollfall, Leben Slot 0=117965; Türzustände absichtlich verschieden. 31 Vergleiche/5 Loads.

Historischer Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: PHYSICS.C 604b1fbc8448004ef84a8854af2d1d0951a66397 (919–935), WALL.C 1112ebf08c652a60a7de5b42269fd1e0400de4f9 (973–1002/1028–1048/581–590), STATE.C 49acde87f394f336ab9167b3970d701ad7494204 (707–755/929–1036), LIGHTING.C dc7628e5833f6f0a1dcc5793ffb68687eff8cf63 (231–236/311–315), blobgenau geprüft. Tatsächliche Kontaktseite registriert, Wand-/Objekt-/Signaturtabelle nicht gespeichert: bekannter RST-04 [DOS #91](https://github.com/ixylon88/Descent/issues/91), getrennt COL-01 #53/COL-02 #54. DOS weist 1/4 Sekunde bei Freigabe zu, Win64 bewahrt die kürzere Restlebenszeit (min-Regel); kein Gleichsetzen der Slotnummern/Lichtphasen von DOS und Win64 und keine neue Fehlerklassifizierung. DIFF: zustandsabhängiger tatsächlicher Kontakt, lebende Identität/Slotphase, Restleben, stillstehende Seite, separate Effekte und unentnommene Cues.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): GCC 14.2.0/Linux x86-64, check-only PASS, optimiert und fail-fast UBSan PASS, stdout bytegleich; SVG gerastert/kontrolliert. 467 neue Fortsetzungsvergleiche/151 Loads/5 abgelehnte Restores, kumulativ 1334/394/20 plus 3 abgewiesene Captures; frühere Präfixe 47604/23622/220, 38 NoClip, 2520 geometrische Sets separat, alte stdout-Präfixe gegenüber #330 unverändert. W02/W03 und W08/W11 begrenzt erweitert, keine gesamte Versuchsgruppe abgeschlossen. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) offen. Keine Spielkern-/Formatänderung, realer DOS-/Windows-Spiel-/Datei-Reload, Renderer, Audioausgabe, Originalassets oder private Workflows. Nächster Schritt: lebender Monitorübergang EFX-01 nach Integration/Pin des entsprechenden Win64-Checkpoints. [PR #331](https://github.com/ixylon88/DescentMaster-Revival/pull/331).


### PR #332 – Native Monitorfortsetzung: Eigentümer, gemeinsames Zwischenbild und eindeutiges Ziel

[Deutsche Auswertung](D1_NATIVER_MONITOR_FORTSETZUNGS_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_MONITOR_CONTINUATION_OBSERVER.md). DMR-Basis 20ef59b2d063d2919ea8634b2a342057a85b9915 (#331 gemergt, beide öffentlichen CI erfolgreich); Win64-Pin cb79b180e65251968997988c437ab9aaa9ce9da1 (0.0.118-05, [Win64 #240](https://github.com/ixylon88/Descent-Win64/pull/240) gemergt). Sieben bisherige [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json)-Blob-IDs geändert, effect_checkpoint.cpp neu; 88 blobgenau geprüfte Quellen/49 Implementierungen. [Fehlerkatalog](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/docs/original-game-fixes.md#restoring-pending-effects) führt EFX-01 wie WST-01 und RST-04 als strukturell vermieden **im nativen In-Memory-Checkpoint**; Dateiladen und Legacy-Policy bleiben offen. Upstream-Test gelesen, nicht im unabhängigen Lauf ausgeführt.

![Gleiche Zwischenbild-ID, verschiedene Ziele und wiederverwendeter Clip](figures/d1-native-monitor-continuation.svg)

A: Zwei separate echte Primärsalven bei Tick 1, Kontakte beider Richtungen bei Tick 19, künstlicher Dreiraumkorridor, native Kollision, eigens definierter ständig undurchsichtiger Wandadapter (kein Pixel/UV-Test). A (0,4): 0x8008 → 0x8007 → 0x8002; B (1,5): 0x8009 → 0x8007 → 0x8003. Zwei native Bolzen pro Versuch, genau ein Monitorblitz (Clip/Größe 3/3Q bzw. 12/4Q), zwei Waffenblitze (1/Q) und ein Cue (81 bzw. 82). Separate gespeicherte Quelle zerstört, frische einmal bzw. nach jeder Grenze wiederhergestellte Instanzen jeweils bis 141 identisch zu ununterbrochener Referenz. Tick 23 andere Fläche kontrolliert über öffentlichen Adapter zerstört (kein weiterer Projektilkontakt/Blitz/Cue): sofort eigenes Endbild, belegter Clip bleibt bei erster Fläche. Tick 49 Frame 3 bei exakt null Restzeit, noch aktiv. Tick 50 strikter Übergang unter null, eigene Endtextur erreicht; kontrollierte neue Zerstörung C (1,4) übernimmt gerade freigewordenen Clip mit Rotation 0xc000 und Zwischenbild 0xc007. Tick 80 wieder Frame 3/Rest 0; Tick 81 C-Endbild 0xc004, Clip frei. Tick 139 drei ursprüngliche Blitze unabhängig abgelaufen. Vier weitere Schleifen behalten ihre unabhängigen Materialuhren. Formel k=0 für a=0, sonst floor((a−1)/p), Frame=(i+k) mod m, Rest=p−a+kp. Je sieben falsche Restores isoliert abgewiesen, beobachtbar unveränderter Kandidat und gültiger Retry. Cue-Entnahme bei 27, erneuter Restore spielt ihn nicht erneut ab. Exploratorisch synthetischer Clip 5/4Q zugleich zulässiger Lava-Waffenblitz; eindeutiger finaler Clip 12 isoliert Negativprüfung. Keine umfassende Authentisierung von plausiblen Falschangaben. 738 Vergleiche/250 Loads/14 abgewiesene Restores/2 Cues.

B: Ohne Treffer nach 7 Ticks keine Effekt-Deltas. Stopp regulärer Schleife: Frame 0, Rest 1492; Restart nach Tick 12 bewahrt Rest, Tick 13 Rest 400, Tick 40 Frame 1/Rest 7457. 67 Vergleiche/34 Loads. Drei direkte algebraische Rekonstruktionen bei 3932159/3932160/3932161 Ticks (raw 4294966203/4294967296/4294968388), alle fünf Schleifen gegen unabhängige Formel; kein tatsächlicher 65536-Sekunden-Flug.

Historischer Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: COLLIDE.C a1f69c859ffda308c8f0b5a688f857d7c70c600c (809–842), EFFECTS.C 2b05b12a8506c5c200b5621f901fef8e4170dad3 (130–179), STATE.C 49acde87f394f336ab9167b3970d701ad7494204 (726–755/1007–1036), blobgenau geprüft. One-Shot-Eigentümer, Phase und Ziel fehlen im v7-Datensatz, Zwischenbild bleibt gespeichert. Bekannter EFX-01 [DOS #95](https://github.com/ixylon88/Descent/issues/95), kein neuer eigenständiger DOS-Bug. DIFF: breite absolute Uhr für unveränderte Schleifen; abweichende/angehaltene Uhr, aktiver Clip mit konkretem Eigentümer, Rest/Phase und orientiertem Ziel; getrennte abgeschlossene Flächen, aktuelle Effekte und unentnommene Cues.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): GCC 14.2.0/Linux x86-64, check-only PASS, optimiert und fail-fast UBSan PASS, stdout bytegleich; SVG gerastert/kontrolliert. 805 neue Vergleiche/284 Loads/14 abgewiesene Restores; kumulativ 2139/678/34 plus 3 abgewiesene Captures; frühere Präfixe 47604/23622/220, 38 NoClip, 2520 Geometriesets separat, bisherige stdout-Ausgaben gegenüber #331 unverändert außer Manifest-Zähler. Drei direkte Langzeit-Uhrrekonstruktionen ergänzen die Fortsetzung, keine ganze Versuchsgruppe schließbar. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#184](https://github.com/ixylon88/Descent-Win64/issues/184) offen. Keine Spielkern-/Formatänderung, realer DOS-/Windows-Spiel-/Datei-Reload, Renderer, Audioausgabe, Originalassets oder private Workflows. Nächster Schritt: weitere noch nicht unabhängig beobachtete native Checkpoint-Eigentümer und ihre Erreichbarkeit abgleichen; nur gemergte, gepinnte Implementierung wählen, keine Dateischemafreigabe. [PR #332](https://github.com/ixylon88/DescentMaster-Revival/pull/332).


### PR #333 – Native Reaktorfortsetzung und getrennter Countdown-Liefercursor

[Deutsche Auswertung](D1_NATIVER_REAKTOR_FORTSETZUNGS_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_REACTOR_CONTINUATION_OBSERVER.md). DMR-Basis 405b01a8d39197ce53e735daa9e46d4e8615aa18 (#332 gemergt, beide öffentlichen CI erfolgreich); unveränderter Win64-Pin cb79b180e65251968997988c437ab9aaa9ce9da1 (0.0.118-05, [Win64 #240](https://github.com/ixylon88/Descent-Win64/pull/240)), 88 [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json)-Blobs/49 Implementierungen geprüft; Upstream-Test gelesen, nicht im unabhängigen Lauf ausgeführt.

![Reaktorzerstörung, alternative valide Liefercursor und Countdown-Grenzen](figures/d1-native-reactor-continuation.svg)

Künstlicher Vierraum-Korridor, Schiff (3,0,8) in Raum 0, Kontrollzentrum (3,0,36) in Raum 1, Radius 2Q, zwei entgegengesetzte Geschütze, 300Q Reaktorschild. Offenes Portal 0↔1, zwei verriegelte nichtautomatische Türpaare dahinter, Linkreihenfolge [(3,5),(1,4)], Türzeiten Q/2 und 5Q/4, Framezahlen 4 und 7, Cues 62/61. Zwei Konfigurationen (Schwierigkeit 4 mit Wrack und Schwierigkeit 2 ohne Wrack; keine isolierte Variation des Wrack-Flags), echte Primärsalven bei 11/52 bzw. 13/57, Schaden 150Q je Bolzen. Quelle nach realer Sichtung und negativem Feuerzeitgeber in Tick 2 gespeichert/zerstört; erste echte Kontrollzentrumskugel in Tick 3, Geschütz 1, Slot 0. Bei Tick 27 bzw. 29 genau null Schild noch aktiv; erst Tick 68/73 zerstört, −9830400 Rohschild, 5000 Punkte einmalig, keine Roboter-Killgutschrift. Beide Türaktionen in der Reihenfolge [1,0] mit Cues 62/61/30/31, spätestens 90 Ticks danach beide Endframes und beidseitig passierbar, keine erneute Freigabe/Score bei Restore. Reales angehängtes Wrackfeuer zuerst Tick 78/RNG 2111915288, insgesamt 238 Wrackblitz-Meldungen in Schwierigkeit 4; keine in der Konfiguration ohne Wrack. Tatsächlicher Shake, alle verglichenen Bewegungs-/Effektzustände stimmen mit einmalig und nach jeder zulässigen Grenze wieder frisch geladener Instanz überein.

Unabhängige Uhr t=T(n)−T(h−1)−1, T(n)=floor(nQ/60), h Zerstörungstick, L=(50−5d)Q, Sirenenabstand floor(0,65Q)=42598, ab Index 8, Größe 10k roh, eigener Blitz am Segmentzentrum/Alter 0. Zwei LCG-Ziehungen je Countdown-Tick unabhängig über affine Komposition modulo 2^32 geprüft, gesamte physische Schiffsrotation zwischen Spuren verglichen. Countdown-Audioabruf nur alle fünf Ticks, andere Audioereignisse je Tick. Erste Ansage bereit 128/133, geliefert 130/135; erste Sirene 380/385; Warncue 113 bei 1105/1710; Null/Detonationsereignis 1868/2473, Lieferung Null dann Detonation 1870/2475; Weißwert 64 noch live 2108/2713; erst >64 bei 2111/2716 Flucht fehlgeschlagen und ein Leben abgezogen. Zwölf Voice-Cues je Konfiguration (114,113,109…100), 39/54 Sirenen, je eine Detonation. Kein beliebig langer Viewer-Stillstand geprüft. Gültige Gegenprobe bei erstem bereitem Voice-Cue: ausschließlich Cursor auf bereits gelieferte 114 gesetzt, beobachtbare Welt identisch, nächster Abruf stumm statt ausstehender Voice. Nach echter Entnahme nochmals frisch geladen, kein Replay. 102/132 Ticks mit ausstehendem Countdown-Cue. Je acht abgelehnte Restores bei Zerstörung (Position, Mountzahl, Schilde/Timer-Widerspruch, vertauschte Baseline-Links, Zeitrohquant +1, unerreichbarer Voice-Cursor, zukünftige Sirene, verfrühte Detonation), Kandidat beobachtbar frisch, gültiger Retry. Terminaler Capture je einmal separat abgewiesen, kein zweiter Lebensabzug durch weitere Eingabe.

Historischer Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: COLLIDE.C a1f69c859ffda308c8f0b5a688f857d7c70c600c (1089–1138), CNTRLCEN.C 80259ab3d1787269773990d02fe7a8bcfcc8f119 (196–229/249–340), FUELCEN.C 8af10e2644805f1dd41a73df71b24198d386c0bd (786–851), STATE.C 49acde87f394f336ab9167b3970d701ad7494204 (735–749/1016–1030), blobgenau geprüft. DOS-v7 speichert Station[] einschließlich Reaktoruhr, verbleibende Sekunden, Zerstörungsflag, Links und Feuerzustand/Totenobjektindex; anders als beim Monitor ist die Uhr nicht weggelassen. DOS Countdown mit RealFrameTime und gemeinsamen RNG-Ziehungen, Sound direkt an Schwelle; nativer Liefercursor port-spezifisch. RCT-01 [DOS #94](https://github.com/ixylon88/Descent/issues/94) betrifft separat bedingten Größenabweichungs-Level-Leser, kein neuer historischer Fehler. DIFF: breite Tick-Uhr plus exakter Timer und Baseline für Rekonstruktion des Countdown-Zustands einschließlich eigenem RNG, separat Liefercursor, tatsächliche Reaktorfeuer-/Wrack-RNG, Objekt-/Effektzustand, vergangene Impulse/Score/Türaktionen nicht erneut ausführen.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): GCC 14.2.0/Linux x86-64, check-only PASS, optimiert/fail-fast UBSan PASS, stdout bytegleich; bisheriger stdout-Präfix gegenüber #332 vollständig identisch. SVG gerastert/kontrolliert. 6380/8209 Vergleiche, 2162/2781 Loads, je 8 abgewiesene Restores; gesamt 14589/4943/16, einschließlich zwei gültiger alternativer Liefercursor, 24 Voice/93 Sirenen/2 Detonationen. Kumulativ 16728/5621/50 plus 5 separat ausgeschlossene Captures, frühere Präfixe 47604/23622/220, 38 NoClip, 2520 Geometriesets und drei direkte Langzeituhr-Rekonstruktionen unverändert. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#182](https://github.com/ixylon88/Descent-Win64/issues/182) bleiben offen; keine gesamte Versuchsgruppe schließbar. Keine Spielkern-/Formatänderung, realer DOS-/Windows-Spiel-/Datei-Reload, Renderer, Audioausgabe, echte Assets, Bossübergabe oder Fluchtausgang-vor-Weißwert-Rennen, keine privaten Workflows. Nächster Schritt: tatsächliche Wand-Trigger-Kreuzung mit Einmalzuständen und Resttimer unabhängig wiederherstellen (bereits gemergte native Implementierung). [PR #333](https://github.com/ixylon88/DescentMaster-Revival/pull/333).

### PR #334 – Native Wandtrigger-Fortsetzung: Wiederholung, Wandpaar und exakte Restuhr

[Deutsche Auswertung](D1_NATIVER_WANDTRIGGER_FORTSETZUNGS_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_WALL_TRIGGER_CONTINUATION_OBSERVER.md). DMR-Basis 6394984147d3353e546470c3245d2c54865047c3 (#333 gemergt, beide öffentlichen CI erfolgreich); unveränderter Win64-Pin cb79b180e65251968997988c437ab9aaa9ce9da1 (0.0.118-05, [Win64 #240](https://github.com/ixylon88/Descent-Win64/pull/240)), 88 [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json)-Blobs/49 Implementierungen geprüft; Upstream-Test gelesen, nicht im unabhängigen Lauf ausgeführt.

![Tatsächliche Hin- und Rückflüge mit gelöschtem ON und minimalen Wandpaar-Deltas](figures/d1-native-wall-trigger-continuation.svg)

Künstlicher Fünfraum-Korridor, Schiff (3,0,15), feste Eingabe vorwärts 1–125, rückwärts 126–280, null 281–450, vorwärts 451–600, null bis 640. Ferngesteuerte verriegelte Automatiktür 2/4↔3/5 (Flags 24, Key 2, Dauer Q/2, vier Frames, Cues 54/55). A hin (0→1) Trigger 0 mit ControlWalls, Illusion ON+OFF und OneShot; Linkreihenfolge [(3,4),(2,4),(1,4)]; erstes Ziel ohne Gegenwand bei beiden Illusionsoperationen übersprungen, gültige Ziele dennoch bearbeitet, OFF folgt ON. A zurück Trigger 1 gewöhnliches Illusion ON, B hin (1→2) Trigger 2 OneShot/Illusion ON mit vorhandener Gegenwand ohne Trigger; B zurück ohne Trigger. Tick 21 A hin, ON-IDs 0/1 gelöscht, Tür und B versteckt, Tür zunächst nicht passierbar, Cue 54; Tick 104 B hin, ON-ID 2 zusätzlich gelöscht, beide sichtbar, Tür passierbar; 174 B zurück ohne Aktion; 255 A zurück trotz gelöschtem ON; 323 Schließ-Cue 55 noch passierbar; 504 A hin öffnet dieselbe inzwischen geschlossene Tür trotz ON=0 erneut, Cue 54, versteckt und nicht passierbar; 584 B hin trotz ON=0 wieder sichtbar und Tür passierbar. Fünf echte Aktivierungen, vier Deferrals, zwei Öffnungen/eine Schließung; auch versteckt und passierbar in Zwischenticks. Eigenständige Triggerflags, Illusionsbit 32 und physisches Durchlassbit 2, keine Pixelbehauptung. Unabhängig initialisierte Quelle nach Tick 21 gespeichert/zerstört; einmaliger Restore und fortlaufend an jeder abgeschlossenen Grenze bis 640 neu aufgebaut; Cue vor und nach Entnahme restauriert, keine alten Trigger-/Türberichte erneut abgegeben. Minimaler Illusions-DIFF nach A nur kanonische Wall-ID 4/(3,5)/versteckt (B bleibt Baseline), nach B nur ID 2/(2,5)/sichtbar (Tür wieder Baseline), Link zielte jeweils auf höhere ID. Orthogonale Türphase, Timer, Animation und Durchlass gehören zum Türeigentümer. 13 gezielte abgewiesene Restores, frischer Kandidat unverändert, gültiger Retry; zwei separat ausgeschlossene Captures (zusätzlich direkt veränderte Timeruhr, widersprüchliche Türmaterialkopie), Reset Baseline wieder.

Zweiter tatsächlicher Flug ab (3,0,134) im Raum 3, 10Q Vorwärtsgeschwindigkeit, bei Tick 19 Übergang 3→4 über Wand 6 ohne Gegenwand; nur Trigger 3 ON gelöscht, unbekanntes High-Bit 0x8000 erhalten, kein Material-DIFF, keine Deferrals. Wiederholte Restores bis 80. Separater direkter Dispatch-Kontrollpfad [3,4,3] bei gleichem Endraum ohne Aktion; keine physische Mehrportalkreuzung behauptet. T(n)=floor(nQ/60), k erster Tick mit T(k)>a bei Anfangstimer a>=0. Rest a−T(min(n,k)), negative Basis unverändert. Unabhängig binär gesuchtes k, alle sieben Zeitwerte in jedem beobachteten Tick; a=3300: Rest 24 bei 3, −1069 bei 4, a=Q/2 genau null bei 30, −1092 bei 31. Fünf separate direkte Langzeituhr-Rekonstruktionen: INT_MAX-Rest 1092 bei 1966079, −1 ab 1966080 bis 1966080000 Ticks. Keine Langzeit-Flugbehauptung.

Historischer Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: SWITCH.C c752a53f2208c51776da8f4852ba421546bbb9f4 (323–341/348–405), WALL.C 1112ebf08c652a60a7de5b42269fd1e0400de4f9 (765–802), OBJECT.C abecf7abceb472073d56a69375a301185520a731 (2007–2023), STATE.C 49acde87f394f336ab9167b3970d701ad7494204 (713–755/972–1036), blobgenau geprüft. DOS-v7 speichert Wand-, Tür- und Triggerdatensätze einschließlich Timer und nutzt FrameTime; kein DOS-Runtime-Reload. TRG-01 [DOS #90](https://github.com/ixylon88/Descent/issues/90) absichtlich kompatibel, TRG-02 [DOS #92](https://github.com/ixylon88/Descent/issues/92) fehlenden Gegentrigger geschützt, TRG-03 [DOS #87](https://github.com/ixylon88/Descent/issues/87) fehlende Gegenwand sicher übersprungen; keine neuen eigenständigen historischen Fehler oder Laufzeitabsturz behauptet. DIFF: breite abgeschlossene Tick-Uhr plus immutable Basis für Timer, tatsächlich gelöschte ON-IDs und kanonische abweichende Materialpaare, unabhängige Türmechanik und anstehende Ausgabe; keine Wiederholung vergangener Aktionen.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): GCC 14.2.0/Linux x86-64, check-only PASS, optimiert/fail-fast UBSan PASS, stdout bytegleich, Präfix zu #333 identisch. SVG gerastert/kontrolliert. 1864/124 Vergleiche, 627/63 Loads, 13 abgewiesene Restores, gesamt 1988/690/13, zwei ausgeschlossene Captures, fünf direkte Langzeituhr-Rekonstruktionen, eine direkte Gleichraum-Dispatch-Kontrolle. Kumulativ 18716/6311/63 plus 7 separat ausgeschlossene Captures; frühere Präfixe 47604/23622/220, 38 NoClip, 2520 Geometriesets und drei frühere direkte Langzeituhr-Rekonstruktionen unverändert. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182) bleiben offen; keine gesamte Versuchsgruppe schließbar. Keine Spielkern-/Formatänderung, realer DOS-/Windows-Spiel-/Datei-Reload, Renderer, Audioausgabe, echte Assets, Generator-/Exit-/Schadentrigger oder gleichzeitige physische Mehrportalkreuzung, keine privaten Workflows. Nächster Schritt: tatsächliche Generatoraktivierung über Trigger, laufende Morph-/Robotererzeugung und persistente Eigentümergrenzen unabhängig untersuchen. [PR #334](https://github.com/ixylon88/DescentMaster-Revival/pull/334).

### PR #335 – Native Roboterfabriken: Geburtsfolge, Morphhierarchie und getrennte Slotdomänen

[Deutsche Auswertung](D1_NATIVER_FABRIK_FORTSETZUNGS_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_FACTORY_CONTINUATION_OBSERVER.md). DMR-Basis bbccc04a255f5cc5e952680c319d10d0a29c165d (#334 gemergt, beide öffentliche CI erfolgreich), unveränderter Win64-Pin cb79b180e65251968997988c437ab9aaa9ce9da1 (0.0.118-05, [Win64 #240](https://github.com/ixylon88/Descent-Win64/pull/240)), 88 [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json)-Blobs/49 Implementierungen geprüft; Upstream-Test gelesen, nicht im unabhängigen Lauf ausgeführt.

![Tatsächliche Aktivierungs-, Geburts-, Morph- und Slotfolge](figures/d1-native-factory-continuation.svg)

Künstlicher Siebenraumkorridor, Schiff (0,0,15), feste Eingabe vorwärts 1–125, rückwärts bis 195, Primärsalve bei 143. Schwierigkeit 2, Kapazität 5, Aktivierungsrest 26Q, Gittercliplänge Q. Ein unbeweglicher Levelroboter in Slot 2 bei Präfixlänge 6 inklusive Lücken 0,1,3,4,5. Fabriktabelle [Raum 4,Raum 3,Raum 5], Typmasken {2,5}/{4}/{10}. A (0→1) verlinkt [Raum 3,Raum 4]; tatsächlicher Tick 21 Aktivierung 1,0, danach Stationsverarbeitung 0,1 und Gitter in Effektslots 0,1. Exakt halbe Cliplänge bei 51 noch keine neue Robotereinheit. Tick 52 tatsächliche Geburten Slot 6/Typ 2/Station 0 und Slot 7/Typ 4/Station 1, jeweils Kapazität 4, Morph Wurzel initial und Kinder verborgen. Beide Morphs bei 100 fertig, Roboteridentität bleibt. Tick 104 B-Kreuzung (1→2) und Station 2/Gitter 2, bei 134 genau Halbzeit, bei 135 Slot 8/Typ 10/Station 2, Verhalten RunFrom; Morph fertig bei 173. Erste Gitter bei 141 Speicherlebensdauer 2Q erreicht, echte Primärsalve bei 143 nutzt gemeinsame freie Effektslots in Reihenfolge [1,0], drittes Gitter weiterhin Slot 2; keine Veränderung der Roboterslots. Rückkehr 2→1 ohne neue Aktivierung. Künstliche Draw-Adapterwerte [7,6,2] ab 65, [8,7,6,2] ab 145; kein Renderer.

Unabhängige Uhren T(n)=floor(nQ/60), Gitteralter T(n)−T(g), Erzeugung strikt >Q/2; Abschaltrest nach Aktivierung a 26Q−[T(n)−T(a−1)], Wartezeit nach Erzeugung b T(n)−T(b). Unabhängige 32-Bit-RNG-Rechnung und axiale Distanzschwellen in allen Stationsvisiten; erste Gitter RNG 1103527590/2524885223, Mehrtypwahl bei 52 RNG 662824084 → Typ 2, Einzeltyp zieht nichts. Gitter 2 bei 104 RNG 2780109717, Einzeltyp-Birth bei 135 Zustand 1047820095 nach den vorherigen Stationsvisiten. Jede gespeicherte RNG-Zahl gegen Oracle geprüft, unveränderte Station nicht im DIFF. Keine DOS-/Port-RNG-Gleichsetzung. Morph: synthetische achsenparallele Wurzel (gegenüberliegende X-Punkte plus Null), zwei Kinder und ein Enkel; Wurzel halb ausgezogen, Kind am Ursprung. D=floor(|x1−x0|/3), E=T(n)−T(s−1) ab Starttick s, Rest max(0,D−E), Punkt solange Rest positiv x0+3 sign(x1−x0)E, sonst Ziel. Wurzel ab b+1, höher nummeriertes Kind arbeitet bereits im Abschluss-Tick des Elternteils. Wurzel/Kind1/Kind2/Enkel Slots 6/7: 53–72/72–91/72–81/91–100, Slot 8: 136–145/145–164/145–154/164–173. Jeder Rohpunkt, Resttimer und Phase gegen unabhängige geschlossene Formel, KI/Pfad/Motion zwischen Spuren verglichen. Rumpf vollständig bei Geburt mit Startausrichtung, Abreisepfad und Morph-Drehung, tatsächlich bereits Bewegung während Morph. Nur wachsende Teile tragen Punkt-DIFF; verborgene und fertige Punkte aus Basis, gesamte Liste leer nach Abschluss.

Quelle nach echter A-Kreuzung bei 21 gespeichert/zerstört; Referenzflug ohne Capture/Restore, einmalig frisch geladen, je abgeschlossene Grenze bis 195 erneut frisch geladen; gleiche beobachtete Schiff-/Piloten-/Waffen-/Effektzustände, Fabriken, Roboterslots, Bewegung, KI/Pfad/Gelenke, Morphdaten und Trigger/Draw-Identität. Schwache Referenz auf altes Modell verfällt bei Zerstörung, keine Replay-Berichte. Capture nicht-mutierend; alte Gitter-Cues absichtlich nicht gespeichert (anders als Reaktor-Countdown-Entnahmemarke): Quelle und Kontrolle entnehmen bei 21 tatsächlich ausstehende IDs 0/1 mit Stereo 36895/36895 bzw. 45087/45087, frische Restores aus noch ausstehendem Zustand still; echter neuer Cue bei 104 (Station 2, 36893/36893) in allen Laufzeitspuren einmalig, weitere frische Instanz aus vor Entnahme gespeichertem Zustand gemäß Policy still. Kein Ton abgespielt. 17 abgewiesene isolierte Restores an Gitter- und Geburtsgrenze, Kandidat beobachtbar frisch und gültige Retrys. Strukturzulässige Gegenprobe bei 52 mit vertauschten vollständigen zwei Geburtsdatensätzen: Typ 4 in Slot 6, Typ 2 in Slot 7, ohne Replay. Das ist eine andere Identitätszuordnung, keine Behauptung identischer erreichbarer Vorgeschichte. Reset rekonstruiert Präfix und Stationsbasis. DIFF erfordert getrennte Stationen, geordnete tatsächliche Geburten nach festem Präfix, deren aktuelles Objekt-/KI-/Morph-Eigentum, Gitteralter und gemeinsame Effekt-/Bolzen-Freiliste, eigene RNG und Timer; keine Ableitung beliebiger Lebendzahl aus Erzeugungszahl.

Historischer Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: SWITCH.C c752a53f2208c51776da8f4852ba421546bbb9f4 (238–251), FUELCEN.C 8af10e2644805f1dd41a73df71b24198d386c0bd (444–484/528–784/860–878/1281–1289), MORPH.C 6c4d7b123bd0a4749e3c0486300e01de2240564c (152–168/326–453/544–564), OBJECT.C abecf7abceb472073d56a69375a301185520a731 (1939–1950), STATE.C 49acde87f394f336ab9167b3970d701ad7494204 (687–716/735–742/1016–1023), blobgenau geprüft. DOS-v7 speichert Deskriptoren/Stationen, finalisiert aber laufende Morphe im laufenden Objektbestand vor Schreiben (inkl. gespeicherter Physik, temporäre Punktarrays fehlen); bereits in #309 dokumentierte historische Eigenheit, kein neuer Bug. KI-16 [DOS #28](https://github.com/ixylon88/Descent/issues/28) absichtlich kompatibel, KI-17 [DOS #26](https://github.com/ixylon88/Descent/issues/26), KI-18 [DOS #25](https://github.com/ixylon88/Descent/issues/25), KI-20 [DOS #31](https://github.com/ixylon88/Descent/issues/31) und KI-21 [DOS #32](https://github.com/ixylon88/Descent/issues/32) strukturell vermieden gemäß Fehlerkatalog; kein neuer unabhängiger DOS-Bug, nicht alle Grenzfälle der historischen Tickets hier ausgeführt.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): GCC 14.2.0/Linux x86-64, check-only PASS, optimiert/fail-fast UBSan PASS, stdout bytegleich, Präfix zu #334 identisch. SVG gerastert/kontrolliert. 529 Vergleiche, 181 Loads, 17 abgewiesene Restores, kumulativ 19245/6492/80 plus 7 separat ausgeschlossene Captures unverändert; frühere Präfixe 47604/23622/220, 38 NoClip, 2520 Geometriesets, 3+5 direkte Langzeituhr-Rekonstruktionen und eine direkte Gleichraumkontrolle unverändert. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#156](https://github.com/ixylon88/Descent-Win64/issues/156), [#176](https://github.com/ixylon88/Descent-Win64/issues/176), [#141](https://github.com/ixylon88/Descent-Win64/issues/141) bleiben offen. Keine Spielkern-/Formatänderung, realer DOS-/Windows-Spiel-/Datei-Reload, Renderer, Audioausgabe, echte Assets, belegte Fabrik, fehlgeschlagene Erzeugung, globale Quote, fünf-Morph-Grenze, Wiederaktivierung/Ablauf, Schaden/Tod, Boss-Gating oder Nachkommen, keine privaten Workflows. Nächster Schritt: Produktionsgrenzen, ausstehende Gitter unter ausgeschöpfter Quote und Morph-Slot-Belegung unabhängig qualifizieren; keine umfassende Lebenszyklusfreigabe. [PR #335](https://github.com/ixylon88/DescentMaster-Revival/pull/335).

## Native Fortsetzung: Produktionsquote, Objektbudget und fünf Morph-Kontexte

[Deutsche Auswertung](D1_NATIVER_FABRIKGRENZEN_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_FACTORY_LIMITS_OBSERVER.md). DMR-Basis 16e1876e1ecdbd257fef50bf7ca3a0608919f0b3 (#335 gemergt, beide öffentliche CI erfolgreich), unveränderter Win64-Pin cb79b180e65251968997988c437ab9aaa9ce9da1 (0.0.118-05), 88 [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json)-Blobs/49 Implementierungen geprüft. Upstream-Test matcen_continuation_tests.cpp 260f1a25c2c85f33274f4562ca10791373dd9c05 gelesen, nicht ausgeführt; unabhängige Erweiterung um gestaffelte Gruppen, exakte Wiederbelegung, Deadline, unmittelbare Objektbudget-Gegenprobe.

![Geburten, Morph-Kontexte und Gitteralter als unabhängige Ressourcen](figures/d1-native-factory-limits.svg)

Künstlicher Korridor mit sechs leeren Levelslots und 16 Fabriken in Räumen 1–16, stationärer Pilot (0,0,15), Schwierigkeit 2, Typ 2 mit künstlichem vierteiligem Morphmodell aus #335 absichtlich unbeweglich. Öffentliche TriggerMatcen-Eingaben rückwärts für die ersten sechs vor Tick 1, die nächsten zehn vor Tick 49; keine erneute Wandkreuzung. Echte Fixed-Tick-Simulation und aufsteigende Stationsvisiten. Tick 31 exakt Q/2, bei 32 sechs tatsächliche Geburten [6..11], davon fünf Morphs [6..10], Slot 11 regulär ohne Morph. Tick 79 zweiter Satz exakt Q/2, bei 80 erster Morph-Satz abgeschlossen; noch im selben Tick neue neun Geburten [12..20], fünf Morphs [12..16], vier reguläre Roboter [17..20]. Die 16. Fabrik (Index 15) bleibt mit forming=true, capacity=5, timer=32768, RNG 2881533255 global eingefroren; Restlaufzeit sinkt unabhängig. Bei 121 verfallen erste sechs Gitter, bei 128 endet zweiter Morph-Satz, bei 169 verfallen übrige zehn Gitter; alle 15 Roboter bleiben intakt, wartende Station noch forming ohne Gitter. Ablauf der ersten sechs bei 1560, des zweiten Satzes exakt bei 1608 mit remaining=0 und weiterhin forming=true. Keine Quotenfreigabe durch bloßen Morph- oder Gitterablauf.

Unabhängige Rohzeit T(n)=floor(nQ/60), algebraische Gitteralter und verbleibende Aktivierungszeit, Warte-/Formationsgrenze strikt >Q/2. Unabhängige 32-Bit-RNG-Rechnung inklusive axialen Distanzschwellen vor voller Quote, ab Tick 80 keine weiteren RNG-Züge; jeder Stationszustand, Geburtsereignisse/Slots, Morph-Kontext-Mitgliedschaft (Abschlussformel aus #335), Gridalter und gespeicherter RNG gegen Oracle. Vollständige beobachtete Morphpunkte, KI, Motion, Trigger, Palette/Effektzustände zwischen Spuren verglichen. Eine Grenze unterscheidet den Versuch bei Levelpräfix 348+Pilot 1+Gitter 1=350 von 347+1+1=349: bei 32 jeweils capacity 5→4, forming=false; im ersten Fall tatsächlich kein Roboter, kein Geburtsereignis, Zähler 0; im zweiten Slot 347, Morph bis 80, Zähler 1. Beide Gitter bei 121 weg. Kein späterer Produktionsversuch in diesen Kontrollen. DOS [FUELCEN.C 528–650,720–775](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L528-L775) 8af10e2644805f1dd41a73df71b24198d386c0bd: Statistikinkrement vor Allokation, keine Rücknahme bei Fehlschlag; KI-18 [DOS #25](https://github.com/ixylon88/Descent/issues/25) in Win64 strukturell vermieden jetzt auch im nativen Grenzlauf belegt. Kapazitätsverbrauch unabhängig kompatibel, kein neuer Bug. KI-16 [DOS #28](https://github.com/ixylon88/Descent/issues/28) getrennt, hier nicht erneut getestet. [MORPH.C 326–453](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L326-L453) 6c4d7b123bd0a4749e3c0486300e01de2240564c und [MORPH.H:82](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.H#L82) 0ba61af1dc06e659b2b4bf78ee91f338641a475d belegen DOS-Limit fünf und reguläre Geburt ohne freien Kontext, nicht die hier gemessenen Tickzahlen. Kein neuer unabhängiger DOS-Bug.

Je Fixture Referenz ohne Capture/Restore, einmalig frisch geladen ab Tick 1, je Grenze bis 170 bzw. 121 und bei 1559/1560/1607/1608 wiederholt frisch geladen, alle Ticks auch zwischen späten Grenzen verglichen. Neue Cues identisch, alte Cues/Beobachterberichte nicht abgespielt, zukünftige Ereignisse exakt. Abweisungen bei sechstem aktiven Morph (32) und sechzehntem Geburtsrecord (80), jeweils frischer Kandidat unverändert, gültiger Retry. [Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): GCC 14.2.0/Linux x86-64, check-only PASS, optimiert/fail-fast UBSan PASS, stdout bytegleich, Präfix #335 unverändert, SVG gerastert/kontrolliert. 3393/177/2 (16 Fabriken), 364/122/0 (348), 364/122/0 (347): insgesamt 4121 Vergleiche, 421 Loads, 2 abgewiesene Restores, kumulativ 23366/6913/82 plus 7 separat ausgeschlossene Captures unverändert. Frühere Präfixe 47604/23622/220, 38 NoClip, 2520 Geometriesets, 3+5 direkte Langzeituhr-Rekonstruktionen und eine Gleichraumkontrolle unverändert. DIFF muss Station/Restzeit/Formationsflag, tatsächliche geordnete Geburten, Morph-Eigentum, Gitteralter/Pool getrennt bewahren, nicht die jeweils andere Zahl daraus subtrahieren. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#156](https://github.com/ixylon88/Descent-Win64/issues/156), [#176](https://github.com/ixylon88/Descent-Win64/issues/176), [#141](https://github.com/ixylon88/Descent-Win64/issues/141) offen. Keine Spielkern-/Formatänderung, realer DOS-/Windows-Spiel-/Dateilauf, Renderer, Audioausgabe, echte Assets, belegte Fabrik, Wiederaktivierung, Abschuss, Boss-Gating oder Nachkommen; aktuelle Restore-Owner schließen beschädigte/getötete erzeugte Roboter aus. Nächster Schritt: Wiederaktivierung abgelaufener Fabriken (auch mit stehengebliebener Formation), belegte Fabriken und Quotenfreigabe durch tatsächlichen Abschuss, mit expliziter Trennung von Laufzeit und derzeit zugelassener Capture-Domäne. [PR #336](https://github.com/ixylon88/DescentMaster-Revival/pull/336).

## Native Fortsetzung: belegte und reaktivierte Fabriken, tatsächlicher Abschuss und Quotenfreigabe

[Deutsche Auswertung](D1_NATIVER_FABRIKLEBENSZYKLUS_BEOBACHTER.md), [technisches Protokoll](../file-formats/D1_NATIVE_FACTORY_LIFECYCLE_OBSERVER.md). DMR-Basis 497cff724c8881f72cd90fb42e94d4732d714152 (#336 gemergt, beide öffentliche CI erfolgreich), unveränderter Win64-Pin cb79b180e65251968997988c437ab9aaa9ce9da1 (0.0.118-05), 88 [Manifest](../file-formats/D1_NATIVE_TICK_EVIDENCE.json)-Blobs/49 Implementierungen geprüft.

![Blockierung, Gitterablauf, reaktivierte Formation und Quotenfreigabe](figures/d1-native-factory-lifecycle.svg)

Künstliche Siebenraumkette, Schwierigkeit 2, öffentliche Aktivierung vor Tick 1, doppelt vor 2 ohne Wirkung. Pilot im Zentrum der Fabrik in Raum 0, einmal mit fliegbarem Ausgang, einmal zwei gerichtete Raumverbindungen zwischen 0/1 entfernt (geometrische Abtrennung, keine dynamisch geschlossene Tür); in beiden ein unbeteiligter Levelroboter in 6. Roboterfälle zwei Levelroboter Slot 1/4 bei x=−6Q/+6Q, Schilde 10Q/2Q, Masse 4096Q, unbewegliche Typdefinition, kein Drag/Feuer. Offene Fabrik Raum 1/Pilot z=15Q, abgetrennte Raum 0/Pilot z=40Q. T(n)=floor(nQ/60), bei belegter Fabrik überschrittene Schwelle D=dist/64+2Q+2r, timer=floor(D/2), keine Gitter/Kapazitätsabbuchung. Erstes r=16838, Pilot erster Timer 82374; mit einem Ausgang drei weitere Zufallszüge (RNG 3295386429), ohne Ausgang kein zusätzlicher (1103527590). Beide Pilotfälle 100→96Q bei Tick 1, Impuls ungleich null offen, null abgetrennt, Treffer-Cue/Effekt. Roboterfälle Slot 4 als letzter aktiver Slot, Treffer 1/75/153 offen bzw. 1/75/173 abgetrennt; Schilde Q/0/−Q, Slot 1 bis dahin unverändert 10Q. Genau null nicht tödlich, dritter Treffer tatsächlicher Matcen-Kill, beide Killzähler +1, Punkte 0, Ursache Matcen, Source -1. RNG, Timer, Aktivierungsrest, Events und Schaden gegen unabhängigen Oracle bis Tod (Pilot erster Block) sowie vollständige native Spuren verglichen. Jeder zugelassene Tick vor Tod frisch geladen, danach Laufzeitvergleich und ausdrücklicher Owner-Ausschluss. Die historische erste Segmentlistenidentität ist nicht mit der letzten Port-Slotidentität gleichgesetzt.

**COL-06**: [DOS COLLIDE.C:1669–1728](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1669-L1728) Blob a1f69c859ffda308c8f0b5a688f857d7c70c600c, beide Materialisierungskollisionen lesen den uninitialisierten lokalen Stoßvektor im Null-Ausgang-Fall durch bedingungslosen Aufruf des Force-Helfers (639–648). [FUELCEN.C:667–702](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L667-L702) 8af10e2644805f1dd41a73df71b24198d386c0bd verlangt keine fliegbare Seite; [WALL.H:149–162,211](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L149-L211) a2520988bda01a011d64565356276f25c4c0969e und [WALL.C:248–260](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L248-L260) 1112ebf08c652a60a7de5b42269fd1e0400de4f9 klassifizieren u. a. geschlossene Wände/Türen ohne Fly-Bit. Bedingter historischer Quellfehler, kein gemessener DOS-Lauf/Crash; in Win64 strukturell vermieden (beide nativen Nullimpulsfälle mit Schaden/Cue). [DOS #107](https://github.com/ixylon88/Descent/issues/107) für patch15a, [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156)/[#183](https://github.com/ixylon88/Descent-Win64/issues/183). EXP-06 [DOS #60](https://github.com/ixylon88/Descent/issues/60) Null-Killer bei tödlichem Pilotenschaden getrennt, nicht erneut getestet. **Win64 #243**: identischer Pilotentreffer ohne unbeteiligten Levelroboter in Raum 6 (keine Schüsse/Reaktor/Gitter/Levelroboter) führt in echter Capture-Funktion bei Tick 1 zu Invalid wall effect., Quelle unverändert. Die Effekt- und Wandzeitleistenvalidierung setzt fälschlich reine Wandflashes voraus. [Bug #243](https://github.com/ixylon88/Descent-Win64/issues/243), kein Gameplayfehler, kein früherer DOS-Bug.

Quotenlauf: 18 Räume, sechs leere Levelslots, 16 Stationen rückwärts vor 1 aktiviert, alle Gitter bei 121 weg, 15 tatsächliche Geburten bei 32 (Slots 6–20). Künstlicher Typ 2 mit 2Q Schild, Score 123, stationär, Pilot (0,0,15); echte Primäreingabe (Geschwindigkeit 240Q, Stärke 4Q, Leben Q/6) bei 130 bzw. 1563. Projektilpass trifft Slot 6 tödlich bei 136 bzw. 1569; noch im selben Tick Stationspass erzeugt Slot 21 in Raum 16 mit Morph, capacity 4, forming=false, timer=0, kein erneutes Gitter. Tatsächlicher Abschuss +1, gutgeschriebene 123 Punkte, alte negative Schilde und aktiver Verzögerungshull zunächst vorhanden, später unsichtbar, Slotliste bleibt; 16−1=15 global wieder voll. Im frühen Lauf vorherige Station enabled/formation Q/2, im späten Lauf Deadline 1560, Reaktivierung 1561 behält Formation, Timer=1000Q, Kapazität 5, lives 1, verbleibende Zeit 1702844, beim doppelten Trigger 1562 nicht erneut aktiviert, Zeit 1701752. Dritte Aktivierung 3121 verbraucht letztes Leben, Abschaltung 4680, vierte Anfrage 4681 ignoriert. Historischer FUELCEN.C:444–484 setzt Timer hoch, löscht Flag nicht, separate historische Aktivierungslicht-Anforderung hier nicht modelliert. **Win64 #242**: zwei echte unveränderte Captures bei 1561/1562 mit forming=true und 1000Q werden bei frischem Restore mit Invalid factory state. abgewiesen; Kandidat unverändert, gültige Wiederholung mit 1560 gelingt. Kein manipuliertes Checkpoint-Objekt, keine Behauptung, dass historische Flag-Eigenheit ein Bug ist. [Bug #242](https://github.com/ixylon88/Descent-Win64/issues/242). Gameplay-Lauf nach realem Kill separat vom gegenwärtig ausgeschlossenen Capture.

[Beobachter](../../modern/tools/d1_native_tick_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py): GCC 14.2.0/Linux x86-64, check-only/optimiert/fail-fast UBSan PASS, stdout bytegleich, Präfix #336 unverändert. SVG gerastert/kontrolliert. 62/31, 62/31, 352/152, 372/172, 256/36, 4720/39: 5824 Vergleiche und 461 erfolgreiche Loads; 8 explizite bekannte Capture-Ausschlüsse (Tod), zusätzlich ein erreichbarer Capture-Fehler ohne Levelrobot und zwei echte erreichbare Restore-Abweisungen (nicht die absichtlich beschädigten Fälle). Kumulativ 29190/7374/82 (vorherige mutierte Restore-Fälle), 15 getrennte Owner-Capture-Ausschlüsse, zwei Restore- und ein Capture-Fehler separat. Frühere Präfixe 47604/23622/220, 38 NoClip, 2520 Geometriesets, 3+5 direkte Langzeituhr-Rekonstruktionen und eine Gleichraumkontrolle unverändert. DIFF braucht unabhängige tatsächliche Herstellungs-/Abschusszahlen, Slotidentität und verzögerten Tod, Aktivierungsleben/Formationssentinel/Uhren sowie Effektursprung. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141) offen. Keine Spielkern-/Formatänderung, realer DOS-/Windows-Spiel-/Dateilauf, dynamische Tür, Audioausgabe, echte Assets oder Nachkommen/Boss-Gating. Nächster Schritt: erzeugte Roboter-Owner bei Schaden, verzögertem Tod, Nachkommen und Boss-Erzeugung, getrennt vom gegenwärtig ausgeschlossenen Checkpoint. [PR #337](https://github.com/ixylon88/DescentMaster-Revival/pull/337).

## Native Fortsetzung: erzeugte Roboter, Schaden, verzögerter Tod, Nachkommen und Boss-Gating

[PR #338](https://github.com/ixylon88/DescentMaster-Revival/pull/338) · [Deutsche Auswertung](D1_NATIVER_ERZEUGTER_ROBOTER_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_GENERATED_ROBOT_OBSERVER.md). DMR-Basis f12cce488268dc6681bca665963e80108f127e99 (#337 gemergt, beide öffentlichen CI erfolgreich). Separater neuer Win64-Pin 833ff43cda971465614fc8aa1025e20183c50ec7 (0.0.118-09); [Manifest](../file-formats/D1_NATIVE_GENERATED_EVIDENCE.json), vorheriges Manifest/Beobachter unverändert. Win64 [#244](https://github.com/ixylon88/Descent-Win64/pull/244) schloss #242/#243; [#245](https://github.com/ixylon88/Descent-Win64/pull/245), [#246](https://github.com/ixylon88/Descent-Win64/pull/246), [#247](https://github.com/ixylon88/Descent-Win64/pull/247) ergänzten Tod, Gegenstände und geordnete Nachkommen. Die beiden alten Spezialfixtures und die Gegenstandsdomäne wurden hier nicht erneut ausgeführt.

![Erzeuger, verzögerter Tod und unabhängige Produktionsquoten](figures/d1-native-generated-robot.svg)

Synthetische Siebenraumkette, sechs leere Levelslots. Fabrik 0 in Raum 1 erzeugt bei Tick 32 Slot 6, Typ 2. Zwei echte Salven lassen bei 40 2Q und bei 49 null Schildpunkte, noch lebend und morphend. Dritte Salve bei Tick 58 erstmals negativ (−Q), genau ein gutgeschriebener Kill und 123 Punkte; Rumpf und Morph noch sichtbar. Ab 59 Morph weg. T(n)=floor(nQ/60); erster Tick mit T(n)−T(57)≥Q/4 ist 72: Verzögerung endet, volle zweite Cliplänge Q/2 neu gesetzt, zwei feste Nachkommen (Slots 7,8, Typ 3), ein Trümmerteil, beweglicher Blast mit eigener Position und Zeit. Sechs unabhängige Scatter-Zufallsziehungen, keine Wahrscheinlichkeitsziehung. Bei 81 Fabrik 1 in Raum 4 erzeugt Slot 9, ebenfalls Typ 3; im Fixture Kindradius Q/2 gegenüber Fabrikmodellradius Q. Bei 87 erreicht T(n)−T(72) erstmals Q/4: Rumpf weg, Blast und Identität bleiben. Todesdatensatz ohne elapsed bei entferntem Rumpf. Fabrik- und Kind-Quellenvariante mit Station bzw. Elternslot und Geburtsposition unterscheidbar, keine Zuordnung allein über Typ oder Anzahl. Bis 165 unabhängiger nie gespeicherter Kontrollflug gegen jeweils neu aufgebauten Restore; 330 Zustandsvergleiche, 165 Loads, 3 manipulierte Varianten abgewiesen (Selbst-Elternreferenz, falscher Kindtyp, fehlender Elterntod), 3 gültige Retries. Cues vor Capture, Kill/Birth-Reports danach entnommen, kein Replay.

Separater 18-Raum-Korridor, Superboss im Levelslot 2, 14 Fabriken bilden bei 211 Slots 6–19, letzte aktiviert vor 210. Tick 241 (Gate-Intervall 4Q strikt überschritten): Boss-Helfer Slot 20, Typ 19, Raum 3, keine Morph-Phase bei fünf belegten Kontexten. Vor der Stationsphase M=15, letzte Station verharrt bei forming, Timer Q/2, Kapazität 5. Tick 482 weiterer Helfer Slot 21, Typ 20, Raum 3 mit Morph; Fabrik weiterhin eingefroren. Vier RNG-Ziehungen pro erfolgreichem Gate, Zustand 3295386429 bzw. 2633739833. 500 unabhängige Laufvergleiche, 2 Versuche/Erfolge, drei bewusst ausgeschlossene Captures bei 1/241/500. M umfasst Fabrik und Boss, nicht direkte Nachkommen. Fabrik schreitet nur bei M<K+15 fort; Boss prüft eigenen lokalen Lebendzähler (vor der Geburt strikt >2d+3 gesperrt), Platz und Objektbudget. Kein Boss-Restore, keine Messung der Helfer-Todes-/Cap-Grenze.

Historischer Quellenpin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: COLLIDE.C, FIREBALL.C, FUELCEN.C, AI.C blobgenau geprüft (Links und IDs im [Protokoll](../file-formats/D1_NATIVE_GENERATED_ROBOT_OBSERVER.md)). Historische Statistiktrennung auch dort vorhanden. Bekannte [DROP-01 / DOS #68](https://github.com/ixylon88/Descent/issues/68) / [Win64 #184](https://github.com/ixylon88/Descent-Win64/issues/184) absichtlich historischer Ei-Radius; [KI-13 / DOS #24](https://github.com/ixylon88/Descent/issues/24) / [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156) Zielliste; [KI-18 / DOS #25](https://github.com/ixylon88/Descent/issues/25) im Port strukturell vermiedener Allokationsstatistikfehler. Keine neuen unabhängig belegten DOS-Fehler oder neue aktuelle Win64-Defekte. [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141) offen.

[Neuer Beobachter](../../modern/tools/d1_native_generated_observer.cpp), [gemeinsamer Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit explizitem `--series generated`: GCC 14.2.0/Linux x86-64, 89 Blobs/50 Core-Quellen, check-only/optimiert/fail-fast UBSan PASS und stdout bytegleich. Alter Pin separat check-only (88/49) PASS; keine kumulierte Neuberechnung. SVG gerastert und kontrolliert. Kein Spielkern-/Formatwechsel, keine DOS-/Windows-Spielausführung, keine Originalassets oder Audioausgabe. Nächster Schritt: zufällige Inhalte, Teil-/Nullallokation, weitere Generationen, danach Helfer-Tod, Gate-Cap und Retry getrennt vom ausgeschlossenen Boss-Checkpoint.

## Native Fortsetzung: zufällige Roboterinhalte, fehlgeschlagene Erzeugung und Generationen

[PR #339](https://github.com/ixylon88/DescentMaster-Revival/pull/339) · [Deutsche Auswertung](D1_NATIVER_NACHKOMMEN_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_OFFSPRING_OBSERVER.md). DMR-Basis 477c727baaf3d9d462a7606a177feb00c334ba41 (#338 gemergt, beide öffentlichen CI erfolgreich). Separater neuer Win64-Pin d9f78fa4aee1642aeaf720999173e88111c8364b (0.0.118-10), [Manifest](../file-formats/D1_NATIVE_OFFSPRING_EVIDENCE.json), beide älteren Manifeste/Beobachter unverändert.

![Zufallsziehungen, fehlgeschlagene Allokation, Generationen und KI-Eigentümer](figures/d1-native-offspring.svg)

Unabhängiger Zähl-/RNG-Zeuge: s'=(1103515245s+12345) mod 2^32, 15-Bit-Sample floor(s'/65536) mod 32768. Bei probabilistischen Inhalten mit m>0 entscheidet r<2048p; bei Erfolg folgt q=1+floor(um/32768). Bei festem Count keine initiale Ziehung, bei leeren Inhalten kein Aufruf. Mit a verfügbaren Slots gilt c=min(q,a), Versuchszahl b=c+[c<q], für positive probabilistische Anforderung insgesamt 2+3b Ziehungen; erster gescheiterter Versuch zieht die Streurichtung, danach Abbruch ohne Retry. Alle 32768 ersten Samplewerte je 17 Wahrscheinlichkeiten und vier Maxima (1/3/12/127), je ein Repräsentant der unteren Bits, vier Fest-/Leerfälle: 2.228.228 Prüfungen. 12.800 echte Helper-Batches über 64 Seeds, zwei Modi, vier Wahrscheinlichkeiten, fünf Maxima und fünf Kapazitäten (5.040 ohne Anforderung, 1.552 Nullallokationen, 2.842 Teil-, 3.366 Vollallokationen); RNG und Count unabhängig, Streuung erfolgreich erzeugter Präfixe gegenüber unbegrenzter nativer Allokation.

Sechs native Siebenraumläufe, Elternslot 0 Schild 0, Schuss bei 1, Kill 7, Zerfall 21, kein Trefferflash/Trümmer/Gegenstände. Leere Inhalte keine Anfrage oder Ziehung; p=8,m=12 verfehlt (Sample 16838, Bucket 8) und liefert 0/0 bei Zustand 1103527590. p=9,m=12 liefert drei Anfragen (zweites Sample 5758). Überwiegend leerer Levelpräfix 345,346,347,348 plus Pilot und neue Explosion ergibt 3,2,1,0 Plätze. Geburten 3,2,1,0 bei Ziehungen 11,11,8,5 und RNG-Endzuständen 180171308,180171308,2633739833,4182499122. Bei Nullgeburt kein Kindslot, keine spätere Wiederholung selbst nach Freigabe der Explosion. Bericht mit created=0 hat nur den Append-Cursor, keine neue dereferenzierbare Identität. Je 160 Ticks frischer Restore gegen nie gespeicherten Kontrollflug.

Separater Generationenlauf (sechs Levelslots, synthetisch große Kinder mit Radius 7Q, Drag Q/3, keine aktive KI-Steuerung/Schuss, Pilot ortsfest, vier tatsächliche Primärsalven bei 1/45/89/133). Vier Kills 7/50/94/138, Breakups 21/64/108/152; Slot 0 → 6 (Typ 3) → 7 (Typ 4) → 8 (Typ 5), letztes p=8 und Bucket 8 scheitert. RNG nach je Zerfall 4182499122,267834847,2111915288,3297241969, eigener Item-Stream unverändert 1. Die Kinder erben die aktuelle Zerfallsposition als unveränderlichen Herkunftsdatensatz, nicht den ursprünglichen Geburtsort des Elternroboters; jeder Typ hat eigene Folgeinhalte. Direct, leerer Pfad/frischer Schusszeitgeber, keine vorherige Sichtbarkeit, Hit und LOCK, keine Morph-Phase. Alle vier Rümpfe entfernt und Impacts verfallen bis 300. Frischer Restore an jeder Grenze mit Kontrollflug; drei manipulierte Varianten (Selbst-Elternreferenz, falscher älterer Vorfahr, fehlender Elterntod) ohne Publikation abgewiesen, gültige Retries im selben Kandidaten verglichen. DIFF: geordnete append-Quelle und Todesdatensätze, eigener fortgeschrittener RNG unabhängig von tatsächlicher Geburtenzahl; kein Speichern gescheiterter Kinder oder erneutes Abspielen der Berichte.

**Neuer historischer Befund DROP-04:** Quellenpin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1, [FIREBALL.C:834–874](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L834-L874), [OBJECT.C:1246–1284/1405–1434/1524–1557](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1246-L1284), [AI.C:585–676/2779–2791/3088ff](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L585-L676), [AISTRUCT.H:135–154/226–248](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L135-L154), FUELCEN.C blobgenau geprüft (IDs im Protokoll). Objektfreigabe/-erzeugung löscht nicht getrenntes Ai_local_info; Egg weist nur Awareness-Typ/-Zeit zu, lokale mode/next_fire/previous_visibility können vom vorherigen Slotinhaber stammen. Auch unbenutzter Nullmodus STILL ist nicht die normale Initialisierungszuordnung CHASE=3. Quellenbeispiel: Freigabe ehemaliger Roboterslot A, danach B; Explosion nimmt B, Kind kann A erhalten. Keine Aussage zu beobachtetem Absturz oder exakter Retail-Bewegung. [DOS #108](https://github.com/ixylon88/Descent/issues/108), Label bug, Ziel patch15a; [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156) ergänzt: durch neue append-Slots, frischen RobotState und explizite Kind-Awareness strukturell vermieden. Kein neuer belegter Win64-Fehler. Historische DROP-01/DROP-02/OBJ-01/NET-08 bleiben getrennt.

[Beobachter](../../modern/tools/d1_native_offspring_observer.cpp), [gemeinsamer Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series offspring`: 89 Blobs/50 Core-Quellen, GCC 14.2.0/Linux x86-64 check-only, optimiert und fail-fast UBSan PASS, stdout bytegleich. 2.228.228 Count-Prüfungen, 12.800 Helper-Batches, 1.260 frische Restores, 2.520 Hauptzustandsvergleiche, 3 abgewiesene Mutationen/3 gültige Retries. Beide alten Serien nur check-only separat bestanden. SVG gerastert und kontrolliert. Historischer DOS-Quellvergleich (geteiltes rand(), freier Slotpool, FrameTime) nicht identisch zum nativen Zeit-/RNG-Modell; kein DOS-/Windows-Spiel-/Dateilauf, keine Assets, keine Schreibfreigabe. [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) offen. Nächster Schritt: Boss-Helfer-Tod, Sättigung der Helfergrenze und Retry einschließlich Inhaltsregel bei Boss-Ursprung, getrennt vom weiter ausgeschlossenen Boss-Checkpoint.

## Native Fortsetzung: Boss-Helfer, maximale Helferzahl, Gate-Retry und Tod

[PR #340](https://github.com/ixylon88/DescentMaster-Revival/pull/340) · [Deutsche Auswertung](D1_NATIVER_BOSS_GATE_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_BOSS_GATE_OBSERVER.md). DMR-Basis 7492e40ea05944c9d22abb6f3f5b3c7567753eaf (#339 gemergt, beide öffentliche Workflows erfolgreich). Unveränderter Win64-Pin d9f78fa4aee1642aeaf720999173e88111c8364b (0.0.118-10), Wiederverwendung des [Manifestes](../file-formats/D1_NATIVE_OFFSPRING_EVIDENCE.json), keine erneute Kopie.

![Helfergrenze, zwei Todesphasen, Freigabe und unabhängiges Objektbudget](figures/d1-native-boss-gate.svg)

I=(5−d/2)Q, Q=65536. Distanz/4 <150Q oder Sichtbarkeit; bei Nichteignung keine Uhränderung. Effektanforderung Restart bei E>I/2, Stop sonst; Gate nur bei E>I. Erfolg setzt last=now, Fehler last=now−3I/4, also nächster Versuch strikt nach I bzw. I/4. Pre-Birth-Zähler >2d+3 gesperrt, daher effektiv maximal 4/6/8/10/12 aktive Boss-Helfer. 420 direkte Grenzfälle (7 Zeit-, 3 Distanzgrenzen, Sichtbarkeit, 2 Basen inkl. 2^33, 5 Schwierigkeiten), 40 strikte Retry-Paare. 800 Typ/Raum/Cap- und Positionsprüfungen (16 Seeds, Counts 0…2d+5, alle d); 160 Cap-Refusals. Typ/Raum immer zwei Draws, bei Cap-Zulassung zwei weitere für Ecke/Interpolation, auch bei später gescheiterter Allokation/Überlappung. Geometriepass verwendet native öffentliche Prädikate, keine zweite FVI-Implementierung. Historisch KI-13 (doppelter Start) getrennt.

Zehn synthetische Zwölfraumläufe, Boss Slot 2 stationär ohne Feuer, Pilot (0,0,15Q) außer Pilot-Blocker; in normaler Variante sechs Levelslots und tatsächliche Primärsalve. D=0: vier Geburten, erste Cap-Abweisung 1505 und zweite 1581. Im Verzögerungslauf Fire/Kill/Breakup/Remove 1571/1576/1590/1605, im Explosionslauf 1556/1561/1575/1590. Beide zählen den negativen Schildrumpf bei 1581; Gate läuft vor nachgelagertem Projektil-/Todespass. Nach Entfernung Quote frei; Ersatz Slot 10 bei 1657, alter Slot 6 bleibt unsichtbar, einmal 123 Punkte, keine Energie. Beide Endzustände Gate-RNG 675780521. D=1/2/3/4 erreichen 6/8/10/12 und je zwei Cap-Abweisungen (erste 1897/2169/2321/2353). D=2 mit 349 Slots plus Pilot verweigert bei 241/302/363, mit gewöhnlichem Roboterslot 3 am ersten Kandidaten oder Pilot dort jeweils erstes Gate bei 241 verweigert und neuer Kandidat bei 302 erzeugt. Kein neuer Gitter-/Gate-Cue oder Slot bei Fehler.

**Win64 #250**: In der wiederholten Verzögerungsvariante mit 345 überwiegend leeren Präfixslots: vier Geburten Slots 345–348, gleicher Kill und Entfernung bei 1605; drei aktive Helfer, trotzdem weitere Abweisung bei 1657/1733/1809. Bei 1733/1809 kein Bolt, Impact oder Trümmer, kein Teleport, Raum-/Pilot-Prädikat frei; 349 retained slots plus Pilot blockieren physisches Budget. [Audit #250](https://github.com/ixylon88/Descent-Win64/issues/250) unterscheidet geordnete logische Identitäten von physischer Kapazität; keine Kampagnenbehauptung, keine Rückkehr zu recycelten Besitzer-IDs. Historischer Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: [AI.C:2092–2208](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2092-L2208), [GAMESEG.C:1957–1968](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C#L1957-L1968), [FIREBALL.C:625–685/938–951/1068–1132](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L625-L685), [OBJECT.C:1524–1557/1831–1858](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1524-L1557) und AI.H blobgenau geprüft (IDs im Protokoll). Normaler Rumpf zählt bis tatsächlicher Slotlöschung, nicht nur Abschuss, Dead-Model-Zweig separat; DOS gibt den Slot frei, geteiltes CRT-rand und FrameTime statt unabhängiger Gate-RNG/60Hz. Keine realen DOS-Zeitpunkte/Verteilungen gemessen. Keine neuen historischen Bug-Issues; [KI-13 / DOS #24](https://github.com/ixylon88/Descent/issues/24), [KI-18 / DOS #25](https://github.com/ixylon88/Descent/issues/25), [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156) offen.

Inhaltsmatrix acht feste Einzelinhaltsfälle: Energie direkt unterdrückt (RNG unverändert 1), im Besitz befindliches Quad wird bei erster Ziehung 16838 auf Energie umgewandelt und dann unterdrückt (RNG 1103527590), Schild bleibt, Vulcan wird in Munition 22 gewandelt (auch beim Helfer, RNG 3295386429). Tatsächlicher Kill der Gate-Helfer meldet keine Item-/Kindgeburt. DIFF: Rückdatierung und RNG auch bei gescheitertem Gate, unabhängige Herkunft/Identität, Todestimer und aktive Hülle, physisches Budget getrennt von Quoten und logischer Geschichte. Boss-Capture weiterhin ausgeschlossen.

[Beobachter](../../modern/tools/d1_native_boss_gate_observer.cpp), [gemeinsamer Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series boss`: GCC 14.2.0/Linux x86-64, 89/50 exakte Blobs/Quellen, check-only/optimiert/fail-fast UBSan PASS und stdout bytegleich. Drei alte Serien check-only separat bestanden, keine kumulative Neuberechnung. 15.058 Tickvergleiche, 74 Versuche (52 Geburten, 14 Cap-/8 sonstige Abweisungen), 22 absichtlich ausgeschlossene Captures mit zusätzlichen unveränderten Vergleichen, keine Boss-Restores; SVG gerastert/kontrolliert. Kein Spielkern-/Formatwechsel, keine DOS-/Windows-Spielausführung, Originalassets oder Audioausgabe. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#250](https://github.com/ixylon88/Descent-Win64/issues/250) offen. Nächster Schritt: Tarnung, Teleport und eigene Schadens-/Todesphasen des Bosses in Wechselwirkung mit Gate-Eignung und künftigen Captures.

## Native Fortsetzung: Tarnung, Teleport, Treffer und eigene Todesphasen des Bosses

[PR #341](https://github.com/ixylon88/DescentMaster-Revival/pull/341) · [Deutsche Auswertung](D1_NATIVER_BOSS_LEBENSZYKLUS_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_BOSS_LIFECYCLE_OBSERVER.md). DMR-Basis 39be6ea638afe07ce4bac2da49c290cb869134c4 (#340 gemergt, beide öffentliche Workflows erfolgreich). Neuer unabhängiger Win64-Pin 0bcbd12ceb7bc23fd387a6c99a84215bab71c529 (0.0.118-12), [Manifest](../file-formats/D1_NATIVE_BOSS_LIFECYCLE_EVIDENCE.json), sieben geänderte Blobs gegenüber 0.0.118-10, alle 89 geprüft. Frühere Beobachter und Manifeste unverändert. Lebende Normalbosse ohne Gate sind nun wiederherstellbar; eigener Boss-Tod und aktives Gate weiterhin ausgeschlossen.

![Tarnung, Teleport und Trefferlatch im selben Tick, Sichtbarkeit und terminale Gatesperre](figures/d1-native-boss-lifecycle.svg)

Q=65536, T(n)=floor(nQ/60). Tarnung durch vorgemerkten Treffer oder nach strikt mehr als 10Q seit Tarnungsende; Dauer 7Q, Teleport nur im mittleren Drittel und bei seit letztem Teleport strikt mehr als 8Q. 576 direkte Grenzfälle (16 Sprünge); separates 30/60/120-Hz-Todesmodell 1.266 direkte Schritte. Sprung hat Vorrang vor Hit-Verbrauch; echter Boss-Schuss subtrahiert 4Q, späterer Hit subtrahiert 2Q von der Teleport-Uhr. Gate besitzt unabhängige Uhr/RNG. In zehn synthetischen Laufpaaren mit realen Projektiltreffern, ohne erzwungene Live-Timer oder -Positionen: Normal-/Superboss erste Tarnung bei 5, Sprung 146. Grenzfall mit Eingaben 37/67/177: Tarnung 41, Sprung 181 in Raum 5, Gate-Versuch, Geburt Slot 6, Boss-Schuss in dieser Reihenfolge. Hit-Latch bleibt wahr; Teleport-Uhr T(181)−4Q, bei 182 nach Hit-Verbrauch T(181)−6Q. Gate-Uhr T(181) unverändert. Zweiter Sprung 302 in Raum 0. Normalboss ohne Gate mit denselben Sprüngen und Trefferlatch tatsächlich an 181 und 182 frisch wiederhergestellt.

Sichtbarkeits-/Distanzentscheidung vor dem Sprung: bei getarntem Pilot und 800Q Ausgangsdistanz erst 742 Sprung nach Raum 11, 440Q Abstand, erstes Gate 743; ungetarnter Pilot bereits 181 Gate. Tod ohne/unter Tarnung (Kill 4/34) mit Gate-Geburten 181/362. Eigener Tod hält Tarnung/Teleport-RNG fest, verhindert neue Sprünge, aber nicht Gate vor terminaler Phase. Gezielter Grenzfall Kill 182, Gate 362, Todesstimme 382, 542 genau 3Q seit Gate, bei 543 zugleich strikt fälliges Gate und terminaler Boss-Tod. Kein Versuch, unveränderter Gate-RNG, Countdown zerstört-Flag gesetzt, Boss-Uhr hält; Zerfall 557, Entfernung 572. Historischer Quellenpin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1: [AI.C:2410–2438](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2410-L2438) und [AI.C:2480–2590](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2480-L2590) zeigen Weiterlauf des Gate-Wrappers sogar nach Umstellung des Boss-Control-Types auf CT_NONE. Kompatibilitätsaudit [Win64 #252](https://github.com/ixylon88/Descent-Win64/issues/252); kein bestätigter historischer Lauf oder zusätzlicher DOS-Bug hierzu.

**AUD-02:** [OBJECT.C:765–794](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L765-L794): vol wird für Roboter verdoppelt, der else-if(sound_flag)-Zweig ist aber nur für Nichtroboter erreichbar. Auch frühe kleine Boss-Todesexplosionen mit sound_flag=1 bleiben daher an dieser Stelle ohne Sound. [DOS #109](https://github.com/ixylon88/Descent/issues/109), bug, Ziel patch15a; [Win64 #254](https://github.com/ixylon88/Descent-Win64/issues/254) prüft fehlende Weitergabe des bereits ausgewählten Sound-Members beim Boss-Tod. Kein auditiver Retail-Nachweis. Lokale historische AI-Initialisierer löschen Boss_been_hit, nicht Boss_hit_this_frame; vollständiger Level-/Spielübergang muss separat qualifiziert werden ([Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156)), noch kein zusätzlicher bestätigter DOS-Bug. Win64-Reset vollständig in zehn Paaren geprüft.

[Beobachter](../../modern/tools/d1_native_boss_lifecycle_observer.cpp), [gemeinsamer Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series boss-lifecycle`: GCC 14.2.0/Linux x86-64, 89 Blobs/50 Core-Quellen, check-only/optimiert/fail-fast UBSan PASS und stdout bytegleich. 8.600 Tickvergleiche, zusätzlich 2.003 frische normale Boss-Restores; vier manipulierte Boss-Records ohne Teilpublikation, gültiger Retry. 23 Geburten (fünf bei sterbendem Boss), acht Teleports; 37 gepaarte Capture-Grenzen (74 Abweisungen Launcher/Flight, unverändert). Vier vorherige Serien check-only separat bestanden, keine kumulative Neuberechnung. SVG gerastert/kontrolliert. Kein Spielkern-/Formatwechsel, keine echte DOS-/Windows-Spiel-, Renderer-/Audioausgabe oder Dateischreibfreigabe. DIFF: getrennte Uhren, RNG, Hit-Latch, Besitzerphase und Einmal-Übergabe; [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) bleiben offen. Nächster Schritt: tatsächliche Countdown-/Exit-Übergabe, verbliebene Helfer und Level-Teardown.

## Native Fortsetzung: Boss-Countdown, Flucht und Level-Zuständigkeit

[PR #342](https://github.com/ixylon88/DescentMaster-Revival/pull/342) · [Deutsche Auswertung](D1_NATIVER_BOSS_FLUCHT_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_BOSS_EXIT_OBSERVER.md). DMR-Basis 60d8153f67497c43eb13969c5efa6b2c9ab6db63 (#341 gemergt, beide öffentliche Workflows erfolgreich). Neuer Win64-Pin 7775e595a38558481e8e6347fb2cc49b171618a6 (0.0.118-13), [Manifest](../file-formats/D1_NATIVE_BOSS_EXIT_EVIDENCE.json), sieben geänderte Blobs; 89/50 genaue Blobs/Core-Quellen; ältere Manifeste/Beobachter unverändert.

![Übergabe, exakter Weißbild-Grenzfall und Kamerafehler](figures/d1-native-boss-exit.svg)

Neue Gate-Freigabe (nur lebender Boss): 450 frische Restores, zwei Geburten 181/362, 76 Morph-Records über alle Grenzen summiert, eine abgewiesene Mutation (Geburtsrecord fehlt) mit erfolgreichem Retry. Zwei zusätzliche Restores vor Gate-Audio: Zustand, Grid, RNG und Herkunft erhalten, transienter Stereo-Cue bewusst nicht rekonstruiert, laut Port-Dokumentation. Keine wiederholten Diagnoseberichte. Boss-Tod/Ghost-Reaktor-/Exit-Grenzfälle bleiben außerhalb aktueller Capture-Zulassung. Keine neue Dateiformatfreigabe.

Zwei gepaarte synthetische Bossflüge: Skill 4, tatsächlicher Projektiltreffer, terminal 365, Countdown ab demselben Tick, Rumpf weg 394, Voice 425, Helfer 181/362 bleiben erhalten. Normaler Flug mit Vorwärts ab 600 verlässt bei 678, raw timer 341878, drei Leben, 123 Punkte. Ohne Flucht terminal bei 2408, raw 2232592, weiß 65, zwei Leben, Energie/Schild 0. In Fluchtinstanz bei 678 folgen 701 separate Ticks (LookBack 195, Outside 399, Stopped 520), 13 Cue-Rückgaben inkl. einer Außenexplosion, höchstens 12 gleichzeitige Flashes; alter Flug bei wiederholten Eingaben unverändert. Nanosekunden- und direkte Fixed-Tick-Variante verglichen. Getrennte neue synthetische Instanz mit übergebenem PlayerForNextLevel (score 123, drei Leben, Ressourcenminima, keine Helfer oder Destruction-Latch), keine tatsächliche Kampagnenübergabe. Beide Ausgangsinstanzen ebenfalls zurückgesetzt.

Isolierter vorab ausgelöster Countdown ohne physischen Reaktor oder Gegner, Startposition durch native unimpeded Bewegung kalibriert, keine spätere Injektion. Bei 60 Hz ist erstmals 2044 weiß>64 fällig: Normal 2043/2044 gewinnt mit weiß 64, vorgesehene Überquerung 2045 wird durch Failed bei 2044 verhindert (weiß 65, Leben 3→2); Secret bei 2044 gewinnt und löscht Destroyed-Latch, letztes Leben verspätet ergibt GameOver. Schon erklungene Detonation ist nicht die terminale Grenze. Wiederholte Advance-Aufrufe keine doppelte Abbuchung. Historisch [GAME.C:3984–4046](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3984-L4046), [FUELCEN.C:791–885](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L791-L885); normaler Ausgang vor Stationspass gewinnt auch im historischen Kontrollfluss, nicht reale DOS-Zeitübersetzung.

Historisch [ENDLEVEL.C:494–499/627–649](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ENDLEVEL.C#L627-L649), [OBJECT.C:1901–2059](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1901-L2059) und [COLLIDE.C:1548–1557](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1548-L1557) zeigen partiellen Objektlauf während der Flucht: GameTime läuft weiter, CT_MORPH läuft vor der SUSP_ROBOTS-Prüfung, normale KI/Physik gesperrt, andere Objektcontroller und Spezialeffekte weiterhin erreichbar, Spielerschaden geschützt. Win64 friert die alte Fluginstanz vollständig ein; [#141](https://github.com/ixylon88/Descent-Win64/issues/141)/[#8](https://github.com/ixylon88/Descent-Win64/issues/8) Kompatibilitätsvergleich, mögliche Wechselwirkungen mit Restprojektilen/Score nicht gemessen. Quellbedingte Routenrisiken im historischen Tunnelpfad getrennt, kein zweiter bestätigter Fehler behauptet.

**EL-01** [ENDLEVEL.C:785–810](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ENDLEVEL.C#L785-L810), blob 4177f0b6581a7e7f318cbb4b9fed3dc043e5b19e: Timer startet 2Q und Kamera 125 %, positiver Guard, Subtraktion, dann strikt negativ. Bei exakt 0 bleibt der Guard künftig falsch; 64 Frames à 2048 Rohwert (32 Hz) als Modell, drei tatsächlich geprüfte Grenzfälle (−1/0/+1 bei letztem Schritt). Win64 <=0, gemessen im langen Tunnel ca. 61,94→49,55 Einheiten/s bei nachfolgender Lenkung. [DOS #110](https://github.com/ixylon88/Descent/issues/110) bug, patch15a; [Win64 #255](https://github.com/ixylon88/Descent-Win64/issues/255) strukturell vermieden. Keine DOS-Retail-Cadence belegt.

[Beobachter](../../modern/tools/d1_native_boss_exit_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series boss-exit`: GCC 14.2.0/Linux x86-64, check-only/optimiert/fail-fast UBSan PASS und stdout bytegleich. 3.536 gepaarte Flugtickvergleiche, 701 weitere Freeze-/Fluchttickvergleiche, 452 frische Gate-Restores, ein abgewiesener Restore, vier Capture-Abweisungen, 10.219 isolierte Race-Ticks, drei Zeitgeberrandfälle. Fünf ältere Serien separat check-only bestanden, keine Neuberechnung. Kein Engine-/Formatwechsel, keine realen DOS-/Windows-Spiel-, Renderer-/Audioläufe und keine echten Level- oder Dateischreiboperationen. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) offen. Nächster Schritt: Bonus, Geiseln, Score, Pilotenressourcen und tatsächliche Normal-/Geheim-/Fehl-/Endspiel-Routen einschließlich ausgehender Objekt- und Effekteigentümer.

## Native Fortsetzung: Levelabrechnung, Geiselgutschrift und Pilotenübergabe

[PR #343](https://github.com/ixylon88/DescentMaster-Revival/pull/343) · [Deutsche Auswertung](D1_NATIVER_LEVELABSCHLUSS_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_LEVEL_SETTLEMENT_OBSERVER.md). DMR-Basis c4602e10eed82fc166a97cefc7b06cbc468338d8 (#342 gemergt, beide öffentliche Workflows erfolgreich). Win64 weiterhin 0.0.118-13 / 7775e595a38558481e8e6347fb2cc49b171618a6, identisches [Manifest](../file-formats/D1_NATIVE_BOSS_EXIT_EVIDENCE.json), 89 Blobs/50 Core-Quellen; ältere Manifeste und Beobachter unverändert.

![Geiselaufnahme, Abrechnung und getrennte Zustände der nächsten Mine](figures/d1-native-level-settlement.svg)

Historisch [COLLIDE.C:1367–1380](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1367-L1380), [HOSTAGE.C:340–377](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/HOSTAGE.C#L340-L377), [GAMESEQ.C:533–575](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L533-L575) und [1147–1159](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1147-L1159): Geiselaufnahme bringt sofort 1.000 Punkte und ggf. ein Extraleben; erst erfolgreicher Ausgang schreibt Passagiere der kampagnenweiten Rettungsquote gut. Ursprünglicher Nenner, entfernte Objektidentität, aktuelle Passagiere und bereits gutgeschriebene Rettungen sind getrennte Größen.

Zwei tatsächliche synthetische Flüge: Skill 4, 49.000 Punkte, 3 Leben, Schild 125Q/Energie 80Q, 12 Concussions, zwei Platzierungen. Kontakt Tick 7: Slot 0 entfernt, 1 vorhanden, Score 50.000, 4 Leben, 1 Passagier. Je 61 gepaarte Ticks, 54 frische Restores nach Kontakt (insgesamt 108), zwei zusätzliche Restores vor Abholung des Geisel-Cues: ausstehender Cue wird einmal übernommen, abgeholter nicht wiederholt. Zwei Abweisungen bei fehlender entfernter Platzierung ohne Teilpublikation, gültiger Retry. Normal/Secret bei Tick 61, keine erneute Interaktion/Checkpoint-Zulassung im terminalen Flug. Tatsächlicher Bonus 6.250 Schild, 2.000 Energie, 2.500 Geisel, 1.500 Skill, kein Vollrettungsbonus, Summe 12.250; Score danach 62.250. Neue synthetische Instanz 100Q Energie, 125Q Schild, 12 Concussions, vier Leben, eigene Platzierungen und neue Eintrittsbasis. Keine echte Archiv-Ladeoperation oder native GUI-Gutschrift.

[GAMESEQ.C:1059–1107](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1107), [GAUGES.C:1177–1246](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L1177-L1246): d=0..4, m=d+1; Schild 10m mal ganze Schildpunkte, Energie 5m mal ganze Energiepunkte, Geiseln 500m pro Passagier, Vollrettung 1.000m pro Passagier bei exakter Gleichheit zum Eintrittsbestand; Skill für d>1 aus Score-Differenz mal (d−1)/2, auf Hunderter Richtung null abgeschnitten. Finaler Schiffsbonus 10.000 pro verbleibendem Leben, vor dessen Gutschrift berechnet. Cheat sperrt Bonus. Extraleben aus Differenz der 50.000er-Quotienten, auch nach Bonus: 15.120 native Formel-/Gutschriftfälle (inkl. markierter bedingter Randfälle), 7.014 mit zusätzlichen Leben, insgesamt 9.491. Separat finaler Fall 49.000 Punkte und 5 Leben vor Bonus, 146.000 Bonus (davon 50.000 Schiffsbonus), 195.000 und 8 Leben danach. Keine rekursive Neubewertung des Schiffsbonus.

Vorab ausgelöster Countdown ohne physischen Reaktor, separater langsamer Flug: Kontakt 21, Weißbild 2044. Bei Eintritt 49.000 und 1/3 Leben rettet das zusätzliche durch Geisel verdiente Leben vor Game Over; Failed lässt 1/3 Leben, Score 50.000, keine Passagiere, Schild/Energie null. Teilbonus 1.500 → 51.500; wenn dieselbe Abrechnung im letzten Level stattfindet, 11.500/31.500 Gesamtbonus einschließlich verbleibender Schiffe. Historisch [GAMESEQ.C:1336–1387](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1387) ruft AdvanceLevel(0) mit Spielende vor Bonus auch beim verfehlten Finale auf; explizite historische Semantik, nicht allein Fehler. Dritter Lauf Eintritt 48.000 / 1 Leben, Geisel 49.000 ohne Extraleben, GameOver in 2044, kein Bonus/keine Route. Keine erneute Abbuchung oder terminale Capture-Zulassung.

185 Routenfälle (7/27 normale Slots, drei Secrets, fünf Ausgangsarten), registriert 10→−1→11, 21→−2→22, 24→−3→25; Failed nimmt normale Route. 320 Pilotübergaben: 100Q Minimum für Schild/Energie, Concussion mindestens 7−d, Überschuss/Inventar/Score/Leben/Kills erhalten, Schlüssel/Tarnung/Unverwundbarkeit/Uhren/Geiseln/lokale Objektidentität und terminale Flags zurückgesetzt. Win64-Anwendungsfluss separat statisch geprüft: [level_results.cpp:130–215](https://github.com/ixylon88/Descent-Win64/blob/7775e595a38558481e8e6347fb2cc49b171618a6/src/scene/level_results.cpp#L130-L215) Vorschau, Bestätigung und Einmalgutschrift, [main.cpp:2197–2222](https://github.com/ixylon88/Descent-Win64/blob/7775e595a38558481e8e6347fb2cc49b171618a6/src/app/main.cpp#L2197-L2222) Kampagnenaggregat beim bestätigten Abschluss. DOS akkumuliert den Nenner bei Eintritt, Win64 bei Abschluss; DIFF muss aktuellen Eintrittsbestand vom bereits gebuchten Aggregat unterscheiden. Vergleich historischer Zeit-/Score- und ausgehender Objektlauf mit Win64 weiter offen (#8/#141).

**SCO-01**: [PLAYER.H:221](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L221), GAUGES.C:1212–1218/1241–1246 und [POWERUP.C:387–388](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C#L387-L388): ungeschützter unsigned-byte-Lebenszähler, +1 bei 255 ergibt 0; auch beim unmittelbaren Extra-Life-Pickup und mehreren 50.000er-Schwellen. DOS-Tod dekrementiert vor Nullprüfung, könnte dann zurück auf 255 überlaufen. Win64 erhält die Addition bewusst, schützt aber die Abbuchung bei schon 0. Belegter Quellfehler unter repräsentierbarer Vorbedingung, nicht stockkampagnen- oder DOS-Laufzeiterreichbarkeit; kein behaupteter Absturz. [DOS #111](https://github.com/ixylon88/Descent/issues/111) bug, patch15a; [Win64 #256](https://github.com/ixylon88/Descent-Win64/issues/256) Audit, nicht strukturell vermieden. Separater bedingter Score-INT32-Grenzfall im Port definiert/messbar (keine DOS-Signed-Overflow-Laufzeitaussage). Kappung bei 255 vorgeschlagen, keine Änderung beschlossen.

[Beobachter](../../modern/tools/d1_native_level_settlement_observer.cpp), [gemeinsamer Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series settlement`: GCC 14.2.0/Linux x86-64, check-only/optimiert/fail-fast UBSan PASS und stdout bytegleich; sechs ältere Serien check-only auf ihren Pins erfolgreich, nicht erneut ausgeführt. SVG gerastert/kontrolliert. Kein Engine-/Formatwechsel, keine echte DOS-/Windows-Spiel-, GUI-/Audioausgabe, keine neue Dateischreib- oder terminale Capture-Freigabe. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) bleiben offen. Nächster Schritt: normale Tod-/Respawn-Grenze ohne zerstörten Reaktor, veränderte Mine, Zeit-/Score-/Pilotenzustände über mehrere Übergänge.

## Native Fortsetzung: gewöhnlicher Spielertod, Respawn und erhaltene Mine

[PR #344](https://github.com/ixylon88/DescentMaster-Revival/pull/344) · [Deutsche Auswertung](D1_NATIVER_RESPAWN_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_RESPAWN_OBSERVER.md). DMR-Basis a4c46bb1b24ee5dc0c0f5e632144a150ffee3855 (#343 gemergt, beide öffentliche Workflows erfolgreich). Win64 bleibt 0.0.118-13 / 7775e595a38558481e8e6347fb2cc49b171618a6, [identisches Manifest](../file-formats/D1_NATIVE_BOSS_EXIT_EVIDENCE.json), alle 89 Blobs/50 Core-Quellen geprüft.

![Schiffsgeneration, Minengeneration, selektive Bereinigung und erneuter Tod](figures/d1-native-respawn.svg)

Historisch [GAMESEQ.C:1336–1392](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1392), [582–614](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L582-L614), [1630–1672](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1630-L1672): Leben einmal abbuchen; bei intaktem Reaktor kein neues Level, sondern neue Ausrüstung und Startposition. Schlüssel, Score, Kill-Zähler, entfernte Platzierungen, veränderte Mine und GameTime bleiben. Passagiere und alte Schiffsausrüstung werden zurückgesetzt. [OBJECT.C:1657–1754](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1657-L1754) Explosion strikt nach 2Q, einmalige Drops, Bestätigung im normalen Spiel; [2222–2240](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2222-L2240) entfernt normale Waffenobjekte, Feuerbälle, Trümmer und als explodierend markierte Nichtleerobjekte, lässt Proximity-Bomben aus Waffenregel ausgenommen. Fabriken abschalten, nicht auffüllen. [AIPATH.C:1239–1251](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L1239-L1251) und AI.C:603–606 löschen aktive KI-Pfade bzw. Boss_been_hit; tatsächlicher Port-Vergleich mit aktiven Pfaden/Boss offen (#156).

Drei native synthetische Acht-Raum-Läufe, Skill 4, Tür/Fabrik über öffentliche API bei 1 aktiviert, tatsächlicher Primärschuss bei 2, Geisel 7, Kill 8, Schlüssel 18, Fabrikgeburt 32, tödliches Reaktorgeschoss 119, Explosion 240, Continue 245 (raw elapsed 137626). Eintritt 49.000 / 2 Leben erreicht durch Geisel 50.000 / 3, durch Kill 50.123. Respawn zwei Leben, 100Q Schild/Energie, Basislaser, drei Concussions, Schlüssel, Player-Signatur, bereits gebuchte Kills, Tick/Uhr und Eintrittsbasis erhalten. Geiselpassagier und Last-Rescue-Time gelöscht, entfernte Geisel/Schlüssel bleiben entfernt, zweite Geisel bleibt. Drei Drops, vier Roboterslots, Tür/Reaktor unverändert, Fabrik disabled und remaining=0, zwei Leben/Kapazität sechs/Timer/Formationsfeld unverändert. Kein zweiter Life-Debit auf dieselbe Continue-Eingabe.

**Win64 #258:** [D1Laser::NewShip](https://github.com/ixylon88/Descent-Win64/blob/7775e595a38558481e8e6347fb2cc49b171618a6/src/core/d1_laser.cpp#L241-L259) erhält im Unterschied zu DOS sieben gewöhnliche Reaktorbolts und 14 Impakteinträge über Respawn. Erneuter Tod bei 256, elf Ticks nach vollem Schild. Frisch wiederhergestellte Kontrollinstanz mit abgeschaltetem neuem Roboter- und Reaktorfeuer erreicht exakt die gleiche Schild-/Todesfolge; bereits fliegendes Projektil reicht aus. [Bug #258](https://github.com/ixylon88/Descent-Win64/issues/258), kein neuer DOS-Bug. Zweiter Tod: Explosion 377, Continue 382, 1 Leben, Score 50.123, keine Wiedererschaffung verbrauchter Platzierungen. Separat Eintritt 47.000 / 1 Leben: 48.123, kein zusätzliches Leben, GameOver bei Continue, keine weiteren Ticks. Dritter Lauf reale Proximity-Ablage bei 45, eine Bombe und vier Drops bei Respawn erhalten; Proximity-Owner-Bindung nach wie vor von Capture ausgeschlossen.

[Beobachter](../../modern/tools/d1_native_respawn_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series respawn`: GCC 14.2.0/Linux x86-64, check-only/optimiert/fail-fast UBSan PASS und stdout bytegleich. Elf frische Restores bei 245–255, weiterer bei 382, ein abgewiesener inkonsistenter Last-Rescue-Timer vor Publikation, gültiger Retry, pending Appearance-Cue genau einmal; 127 abgewiesene Captures je erstem Todeslauf, keine neue Capture-Freigabe. Sieben vorherige Serien separat check-only bestanden, nicht erneut ausgeführt. Historische [RSP-01/DOS #81](https://github.com/ixylon88/Descent/issues/81) (Kamerafallback) und [KI-17/DOS #26](https://github.com/ixylon88/Descent/issues/26) (Fabrikindexierung) bereits erfasst, hier keine neuen DOS-Fehler belegt. Keine Originalspiel-/Windows-/Audioläufe oder Dateioperationen. Kein Engine-/Formatwechsel. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) und #258 offen. DIFF: Schiffsgeneration und Minengeneration trennen, explizite selektive Bereinigung, getrennte Cue- und Objektidentitäten, Eintritts-/aktueller Score und kumulative Zeit. Nächster Schritt: aktive KI-Pfade, Boss-Hit-Latch und Kampagnenzeit/-Score/-Statistik über wiederholte Übergänge.

## Native Fortsetzung: KI-Fluchtpfade, Boss-Treffer-Latch und Uhr beim gewöhnlichen Respawn

[PR #345](https://github.com/ixylon88/DescentMaster-Revival/pull/345) · [Deutsche Auswertung](D1_NATIVER_RESPAWN_KI_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_RESPAWN_AI_OBSERVER.md). DMR-Basis 429e39daeb6413464da98aee62626d83df788cf5 (#344 gemergt, beide öffentliche Workflows erfolgreich). Neuer Win64-Pin 0.0.118-14/cf34a118567678d3c78c9bd954da8fd0b68d8a0f, [Manifest](../file-formats/D1_NATIVE_RESPAWN_AI_EVIDENCE.json), neun geänderte Blobs gegenüber Vorgänger, sämtliche 89/50 geprüft.

![Pfad als unabhängige logische Route, getrennte Trefferfelder und Zeitbasen](figures/d1-native-respawn-ai.svg)

Historisch [GAMESEQ.C:1663–1665](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1663-L1665), [AIPATH.C:1239–1251](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L1239-L1251) löschen CT_AI-Pfadreferenz und Länge, nicht pauschal Cursor/Modus, dann Pool-GC. Follower regeneriert fehlenden Pfad (847–870); STATION FOLLOW_PATH kann zuvor auf keinen gültigen Endpunkt zugreifen, bereits [KI-05 / DOS #16](https://github.com/ixylon88/Descent/issues/16) (AI.C:3230–3245). Respawn als zusätzliche statische Quelle des Sentinelzustands, abhängig vom erreichten Modus; keine neue unabhängige DOS-Fehler-ID und keine historische Ausführung.

Acht synthetische Räume, 60Hz, drei Leben, Pilot stationär, RUN_FROM Slot 1, gewöhnlicher Boss Slot 2 ohne Gate/physischem Reaktor, Still-Schütze Slot 3. Tatsächlicher Fluchtpfad bei 31 über 3,4,5,6,7, Cursor 1. Tödlicher Schuss bei 40, Explosion 161, Continue 166. [Win64 #260](https://github.com/ixylon88/Descent-Win64/issues/260): NewShip lässt vollständigen Pfad/Cursor/verglichene Awareness und Bewegung intakt, z=8755571 roh. Frische Gegenprobe nur mit geleertem Pfad (Win64-Planer, kein DOS-Modell): bei 167 Cursor 0, z=8753933 gegen Bestandspfad Cursor 1, z=8762123; Differenz 8190/Q≈0,125, RNG 836760821 statt 2516284547. Neuer konkreter Port-Bug, getrennt von Projektilbereinigung #258.

[COLLIDE.C:1237–1245](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1237-L1245) setzt Boss_been_hit im Schaden, [1276–1287](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1276-L1287) Boss_hit_this_frame beim Waffenkontakt vor Persistent-Guard. [AI.C:603–606](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L603-L606) löscht nur ersteres, beide getrennt serialisiert (3789–3790/3812–3813). Zweites Feld steuert Tarnung/Teleport-Credit (2480–2525). Win64 cycle.hit entspricht letzterem. Bei tödlichem Treffer des Piloten 40 Bosszeit 43690, pausiert bei fehlendem lebendem Pilotenradius (d1_robot_ai.cpp:336–343; Matcen-Zweig zuvor, RUN_FROM ausgenommen). Pilotensalve aus Tick 1 trifft Boss bei 155, 100Q→98Q, hit=true, vor Continue unverbraucht, auch danach vorhanden. Continue 166 kumulative Uhr 181316 gegen Bosszeit 43690 (126 Schritte, Differenz 137626). Bei 167 Latch verbraucht, Tarnung beginnt bei lokaler Zeit 44782, kumulativ 182408. Historischer Boss-Konsument benutzt GameTime, Player_is_dead-Branch ist kein pauschaler Boss-AI-Abbruch. Offener DOS-Laufvergleich zur tatsächlichen Dispatch-/Zeitwirkung [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156)/[ #141](https://github.com/ixylon88/Descent-Win64/issues/141), kein pauschales Löschen des Win64-Latch.

[Beobachter](../../modern/tools/d1_native_respawn_ai_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series respawn-ai`: GCC 14.2.0 Linux x86-64, check-only/optimiert/fail-fast UBSan PASS und stdout bytegleich. 127 Todes-Captures abgewiesen, 33 frische Restores 166–198, 33 gepaarte Folgeticks, ungültiger Cursor=index=count abgewiesen und gültiger Retry, separate Pfad-Gegenprobe. Bei 199 erneuter Tod (neues Feuer aktiv, keine zusätzliche Ursachenbehauptung). Acht ältere Serien separat check-only bestanden, nicht erneut ausgeführt. Kein Spielkern-/Formatwechsel, keine neuen Capture-Freigaben, keine echten DOS-/Windows-/Audiodaten oder Dateischreibtests. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) offen. Nächster Schritt: kampagnenweite Zeit-, Punkte- und Statistikfortschreibung über gewöhnliche Tode, Levelabrechnung und Minenwechsel.

## Native Fortsetzung: kampagnenweite Zeit, Punkte und Statistik

[PR #346](https://github.com/ixylon88/DescentMaster-Revival/pull/346) · [Deutsche Auswertung](D1_NATIVER_KAMPAGNEN_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_CAMPAIGN_OBSERVER.md). DMR-Basis f39c17619e73eb9e58f9b8e3ddfbd3b7ab913802 (#345 gemergt, beide öffentliche Workflows erfolgreich). Win64 bleibt 0.0.118-14/cf34a118567678d3c78c9bd954da8fd0b68d8a0f; [eigenes Manifest](../file-formats/D1_NATIVE_CAMPAIGN_EVIDENCE.json) 108 geprüfte Blobs, 50 Core-Quellen plus tatsächliche ScoreProgress-Implementierung, keine Grafik-/Menüausführung.

![Zwei gewöhnliche Tode, Geheimlevel, Rückkehr und Kampagnenbuchung](figures/d1-native-campaign.svg)

Historisch [GAMESEQ.C:479–575](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L479-L575) setzt Neueintrittsbasis, lokale Tode und Zeitrest zurück, zählt ursprünglich platzierte Roboter/Geiseln beim Eintritt; bestehendes LVL-01/[DOS #83](https://github.com/ixylon88/Descent/issues/83) betrifft fortgeschriebene Levelstunden. [687–703](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L687-L703) addiert FrameTime auch im Todesbild. Strikter Stundenübertrag >3600Q. [COLLIDE.C:1247–1269](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1247-L1269): Singleplayer zählt alle qualifizierten Robotertode unabhängig von Score-Gutschrift; erzeugte Roboter sind nicht im Ursprungsnenner. Erfolgreicher Ausgang schreibt Passagiere gut, GameOver ohne Abschlussbonus. [SCORES.C:409–427](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L409-L427) erzeugt ganzzahlige Quoten, Score, Start-/Endslot, Schwierigkeit und Sekunden.

Native Kette 10→−1→11, Skill 4, Eintritt 24.000 Punkte/3 Leben. Tatsächlicher Kill und Geiselkontakt, Tod 119/Explosion 240/Continue 245, erneuter Tod 256/Explosion 377/Continue 707 (zweiten Todeslauf nach Lethal ohne neues Gegnerfeuer, 330 Ticks nach Explosion gewartet, dann Vorwärtsschub; synthetische Versuchskontrolle). Score und Kill-Zähler bleiben 25.123 und 1, Leben 2/1, entfernte Geisel bleibt entfernt, Passagier verloren, kein Zwischen-Finish. Secret bei 768, Score 34.223, 0/2 Rettungen; neuer Mine-Owner −1, Normal bei 61, Score 46.723, 1/4 Rettungen, Summe 829 Flugticks. Rückkehr 11, Countdown Whiteout 2044, letztes Leben verbraucht, 47.723 Punkte ohne Abschlussbonus, 1/6 Rettungen = 16%, 1/1 Robotertode = 100%, 2873 Flugticks = 47 s. Vollständiger Ergebnis-Owner in nativem Beobachter, synthetischer Koordinator statt echter Anwendung; Metadaten aus bekannten Platzierungen.

**Win64 #262:** [GAME.C:3954–4003](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L4003) aktualisiert Statistik mit vorherigem FrameTime vor Endlevel-Branch. Im Port [main.cpp:1946–1984 und 2197–2222](https://github.com/ixylon88/Descent-Win64/blob/cf34a118567678d3c78c9bd954da8fd0b68d8a0f/src/app/main.cpp#L2197-L2222) läuft separater Fluchtcontroller, Finish erhält nur Flugticks. Im beobachteten normalen Ausgang −1 tatsächlich 748 Fluchtticks, Flug bleibt bei 61; 829 addierte Flugticks / 13 s gegenüber 1577 einschließlich separater Flucht / 26 s. [Bug #262](https://github.com/ixylon88/Descent-Win64/issues/262); kein gepaarter Originalspiel-Lauf oder Behauptung identischer DOS-Fluchtdauer.

**SCO-02** signed-byte hours_level/total [PLAYER.H:253–254](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L253-L254), [INCLUDES/TYPES.H:35](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/INCLUDES/TYPES.H#L35): bei 127 Stunden und Rest >3600Q ist 128 nicht darstellbar. [DOS #112](https://github.com/ixylon88/Descent/issues/112), Win64 strukturell vermieden via uint64-Ticks und Sekundenkappung [#141](https://github.com/ixylon88/Descent-Win64/issues/141). **SCO-03** signed-short Killzähler [PLAYER.H:243–248](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L243-L248), COLLIDE.C:1263–1264, 32767+1 nicht repräsentierbar. Native Abschüsse bei Tick 8 mit initial 32767/65535 tatsächlicher Win64-Killzähler 32768/0, je lokaler Kill=1, Score=1123. [DOS #113](https://github.com/ixylon88/Descent/issues/113), [Win64 #261](https://github.com/ixylon88/Descent-Win64/issues/261) verschobene Grenze. **SCO-04** signed-short Highscore-Quote [SCORES.C:273–282](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L273-L282)/415: 328/1→32800 nicht darstellbar, auch bei gültigen Eingabezählern. [DOS #114](https://github.com/ixylon88/Descent/issues/114), Win64 strukturell vermieden mittels 64-bit Multiplikation/Kappung auf 32767 (#261). 150% sind gültig; kein behaupteter DOS-Absturz oder Stock-Erreichbarkeit, historische Narrowing-Implementierung ungeprüft. Drei separate patch15a-Issues.

[Beobachter](../../modern/tools/d1_native_campaign_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series campaign`: GCC 14.2.0/Linux x86-64, check-only/optimiert/fail-fast UBSan PASS und identische Ausgabe. 59+1 Ticks→1 s, 0 Nenner→0, 3/2→150%, 328/1→32767, signed Secret S1, 128:00:00, INT_MAX Sekundenkappung; Finish zweimal addiert zweimal. Neun ältere Serien check-only auf ihren Pins erfolgreich, nicht erneut ausgeführt; SVG gerastert und kontrolliert. DIFF: bereits verbuchtes Aggregat C von aktiver Mine L trennen, signed Slots/Eintrittsbasis, vollständige Tickreste/Fluchtzeit, ursprüngliche Nenner, gutgeschriebene Rettungen, verlorene/aktive Passagiere und kumulative Kills/Score/Leben; keinen gerundeten Highscore als Zustand benutzen. Keine neue Death/Exit-Capture- oder Datei-Schreibfreigabe. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) und #8 ergänzt. Noch offen: historischer Vergleich bei tatsächlicher DOS-/Windows-Ausführung, Kampagnencheckpoint-Integration und Zeitverteilung bei Pause, Neuversuch und Abbruch. Nächster Schritt: tatsächliche Kampagnen-Neustart-/Abbruchgrenzen und Rücksetzung aller Eigentümer einschließlich Highscore-Transaktion.

## Native Fortsetzung: Kampagnenneustart, Spielabbruch und Highscore-Transaktion

[PR #347](https://github.com/ixylon88/DescentMaster-Revival/pull/347) · [Deutsche Auswertung](D1_NATIVER_KAMPAGNEN_NEUSTART_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_CAMPAIGN_RESET_OBSERVER.md). DMR-Basis c4194d042e1691bbea1d2cf2c3da136684d2f713 (#346 gemergt, beide öffentliche Workflows erfolgreich). Neuer Win64-Pin 0.0.118-15/8acd52752e614436f62d3a4d76a9c81d4ad20245, [Manifest](../file-formats/D1_NATIVE_CAMPAIGN_RESET_EVIDENCE.json), fünf geänderte bisherige Blobs, 18 zusätzliche, 126 Gesamtblobs/50 Core-/4 Scene-/3 Format-Implementierungen. Tatsächliche portable AbortDialog-, LevelResults-, ScoreProgress-, HighScoreScreen- und HighScoreFile-Owner, synthetische Fonts/Palette/Geometrie, kein SDL-/D3D-/Archivlauf.

![Spielabbruch, Minenreset, Kampagnenneustart und getrennte Highscore-Transaktion](figures/d1-native-campaign-reset.svg)

Historisch [GAMESEQ.C:479–510,996–1017](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L996-L1017) New Game setzt Score/Leben/Zeit/Stunden/Zähler/Flags und Schiff neu; [1410–1504](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1410-L1504) neu geladene Mine, HUD/Automap/AI/Morph/Fabriken/Palette/Effekte. Pilot-Unlocks separat. [MGLOBAL.C:187–191](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MGLOBAL.C#L187-L191) Prozesszeit/-FrameCount, nicht im geprüften Neuspielpfad zurückgesetzt; Spielerstatistik davon getrennt, bestehendes GameTime-Overflow-Issue [DOS #29](https://github.com/ixylon88/Descent/issues/29) um wiederholte Kampagnen ergänzt. [GAME.C:2790–2829](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2790-L2829) Abort bestätigt nur Auswahl 0, Audio/Demo/cheat cleanup, allgemeiner Highscore-Aufruf auskommentiert. Abbruch keine Gutschrift, Game Over/Finale eigene Aufrufer [GAMESEQ.C:670–680,1174–1205,1336–1387](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1174-L1205). [SCORES.C:432–480](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L432-L480) strikte Rangfolge, Gleichstand hinter bestehenden Zeilen. Nichtplatzierter Lauf nur Last_game-Anzeige; dormant abort_flag allein würde platzierte Ergebnisse nicht sperren, tatsächlicher Aufrufpfad entscheidet.

Native Kette erste Mine Normal bei Tick 61, 12.500 Punkte, tatsächlicher LevelResults-Owner ein Bonus/eine konsumierte Folge-Mine, Aggregat 61. Nächste Mine bei 90 Score 13.623, ein Kill, eine Geisel an Bord, entfernte Geisel/Schlüssel, Fabrikgeburt/4 Slots, Türphase 1 und 5 Bolts. AbortDialog Nein/Esc→Resume, Ja→Leave. Pause im synthetischen Koordinator ohne Advance erhält Tick 90/Position/Pilot und Teilrest 499999980/10^9, komplementäre Fortsetzung Tick 91; keine neue Buchung oder Highscore-Datei. Kontrollvariante echtes FlightSimulation::Reset: Eintrittsscore 12.500 statt 0, Aggregat 61 unverändert; entfernte Platzierungen/Generator/Roboter/Tür/Reaktor/Allokationsfolge/RNG/Feedback gegen neue Eintrittsinstanz geprüft, 90 gepaarte Replayticks. Tick-0-Capture bleibt abgewiesen, alter Teilrest verworfen (9 ms erzeugen keinen Tick). Neuer Kampagnenowner und ScoreProgress=0, frischer Pilot 0 Punkte/3 Leben/0 Kills, nochmals 90 gepaarte Ticks. Anwendung [main.cpp:1678–1758,2785–2798](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L2785-L2798) statisch geprüft: Cancel gleiche Mine, Leave Rückkehr ohne Finish; RunCampaign setzt Aggregat zurück, Profil/Einstellungen/Highscore bestehen unabhängig. Kein behaupteter vollständiger App-Zustandsvergleich.

Separater nativer erfolgreicher Startslot 27: Ending einmal, genau ein Bonus, 42.500 Punkte, keine Folge-Mine. Gewinnerseite vor Bestätigung verworfen, Tabelle unverändert/keine Datei; erneuter Screen, virtueller Text-/Backspace-Input, einmal TakeSave, tatsächliche isolierte 294-Byte-Datei, zweites Save ohne Load abgewiesen, Bestätigung/Fade keine doppelte Speicherung. Danach eigener Last-Life-Countdown in Mine 11: 1.000 Punkte, Game Over ohne Bonus, nicht platzierte Zeile nur Anzeige, unterster Gleichstand separat nicht platziert. Normale read-only-Ansicht und neuer Lauf erhalten die Rangliste byteidentisch. [main.cpp:420–496](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/app/main.cpp#L420-L496) und [level_results.cpp:126–215](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/scene/level_results.cpp#L126-L215) separates Bestätigungs-/Datei-Commit; FinalScoreConfirmed/GameOverConfirmed sind stabile Prädikate, TakeNext und TakeSave konsumierbar, Coordinator verlässt Owner nach Einmalbuchung. Finish selbst additiv.

**SCO-05** [SCORES.C:317–361,432–480](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L317-L361): invalides vorhandenes DESCENT.HI wird als leere Tabelle weiterverarbeitet, positiver Score kann es unautorisiert hinsichtlich Reparatur ersetzen; [DOS #115](https://github.com/ixylon88/Descent/issues/115). **SCO-06** [363–379](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L363-L379): direkt truncating wb, ungeprüftes fwrite/fclose; I/O-Störung kann vorherige Tabelle zerstören, [DOS #116](https://github.com/ixylon88/Descent/issues/116). **SCO-07** [630–641](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L630-L641): bestätigtes Ctrl+R beim Betrachten ignoriert remove-Fehler, [DOS #117](https://github.com/ixylon88/Descent/issues/117). Win64 [Audit #264](https://github.com/ixylon88/Descent-Win64/issues/264): SCO-05 geprüfte Fehlerpfade/fehlender Baseline-Grant strukturell vermieden, SCO-06 direkte Truncation ersetzt durch verifizierte Staging-Datei/rename; SCO-07 ungeprüfter Pfad nicht vorhanden, explizite Reset-Funktion noch nicht implementiert. Native Linux-Dateiprüfung neun ungültige Originaldateien byteidentisch, stale Baseline, belegtes Staging und ungültige geplante Zeile abgewiesen, gültiger Retry und getrennte Diagnose-Datei. Kein DOS-Retail-Datenverlust oder geprüfter Windows-Dateifehler/Stromausfall behauptet; kein absoluter Crash-Durability-Nachweis.

**RST-08** Sekundärdeadline beim Neuspiel: [LASER.C:1375–1389](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1375-L1389), [GAME.C:2298–2307](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2298-L2307), GAMESEQ.C:537–575/996–1017/1630–1675 resetten diese Prozessdeadline nicht; v7 Restore explizit ja (STATE.C:1038–1043). Bei 0<Deadline−GameTime<5Q kann neue Kampagne ersten Schuss verzögern. [DOS #118](https://github.com/ixylon88/Descent/issues/118), [Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141); vorhandene RST-05/[DOS #98](https://github.com/ixylon88/Descent/issues/98), RST-06/[#99](https://github.com/ixylon88/Descent/issues/99), RST-07/[#100](https://github.com/ixylon88/Descent/issues/100) um Neuspielgrenze ergänzt. Echter nativer Raketen-/Fackelschuss im isolierten Versuch: Deadline 32768/16384 roh, Seite 1, 2 Bolts, Ammo 2; Wiederholung vor Deadline gesperrt; vollständiger Reset 0/0/0, Ammo 3 und keine Bolts, gleiche erste Folgeschüsse. [d1_laser.cpp:184–208,241–262](https://github.com/ixylon88/Descent-Win64/blob/8acd52752e614436f62d3a4d76a9c81d4ad20245/src/core/d1_laser.cpp#L241-L262) beide Deadlines strukturell vermieden, Side-Port bei vollständigem Reset, Spreadphase quellseitig zurückgesetzt (kein separater nativer Spreadfire-Lauf). Keine beobachtete DOS-Restart-Verzögerung und keine neue historische Rundlaufbehauptung; vier eigenständige patch15a-Issues.

[Beobachter](../../modern/tools/d1_native_campaign_reset_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series campaign-reset`: GCC 14.2.0/Linux x86-64, check-only/optimiert/fail-fast UBSan PASS und Ausgabe bytegleich. Zehn ältere Serien check-only auf ihren Pins erfolgreich, nicht erneut ausgeführt; SVG gerastert/kontrolliert. DIFF: C (verbuchtes Aggregat), L (aktive Mine + Eintrittsbasis), P (Profil), H (Bestenliste), R (kurzlebiger Result-/Bestätigungs-Owner) trennen. Cancel bewahrt C/L; Abort verwirft Lauf; lokale Wiederholung setzt L auf Eintritt; New Game setzt C/L/R neu, P/H bleiben. Niemals konsumierte Folgemine/Highscore-Transaktion bei Restore nochmals publizieren. Keine neue Capture-Grenze, Format-/Engineänderung oder Originaldatenzugriff. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), #8 und #141 ergänzt. Nächster Schritt: tatsächliche Kampagnen-/Minenbesitzer an Save/Load-Grenzen, Profilfortschritt, getrennte Dateitransaktionen und Priorisierung der noch ausstehenden historischen Laufvergleiche.

## Native Fortsetzung: Spielstandgrenzen, Profilfortschritt und Dateitransaktionen

[PR #348](https://github.com/ixylon88/DescentMaster-Revival/pull/348) · [Deutsche Auswertung](D1_NATIVER_PROFIL_SPEICHERGRENZEN_BEOBACHTER.md) · [technische Evidenz](../file-formats/D1_NATIVE_PROFILE_BOUNDARY_OBSERVER.md). DMR-Basis ffc3dcaa0c8595e33a6900133e95df6c7e4e794c (#347 gemergt, beide öffentliche Workflows erfolgreich). Aktueller Win64-Pin 0.0.118-16/afe7f2a7fe556fcb136ded457caa33139c37bbb5 (#263); [Manifest](../file-formats/D1_NATIVE_PROFILE_BOUNDARY_EVIDENCE.json). 88 portable Win64-Blobs/18 Implementierungen, fünf weitere statische Win64- und sechs DOS-Blobs geprüft; keine Originaldaten. Die vollständige Flugwiederherstellung wird hier nicht erneut ausgeführt.

![Spielstandkandidat und getrennte Dateibesitzer](figures/d1-native-profile-boundary.svg)

Historische Registered-Grenze: [GAME.C:3568–3577](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3568-L3577), [MENU.C:281–286](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L281-L286), [STATE.C:331–457,567–923](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L567-L923). Slotname aus aktivem Callsign; Header/Thumbnail nur Vorschau, normale Save-Flag 0; Restore im Menü ohne ausgehende Flight-Bestätigung, im Flug mit Bestätigung. Demoaufzeichnung endet bereits vor Auswahl/Bestätigung (belegte Reihenfolge, separate Kompatibilitätsfrage; kein zusätzlicher bestätigter Bug). Save pausiert die Uhr, rendert Thumbnail und beendet noch aktive Morphs, bekannte Capture-Nebenwirkungen aus früherer Forschung. Restore baut Mission/Mine auf, überschreibt Spieler, erhält aktiven Callsign; Schwierigkeit/Cheats erst nach Aufbau, vorhandene RST-01 [#82](https://github.com/ixylon88/Descent/issues/82) und RST-02 [#85](https://github.com/ixylon88/Descent/issues/85). [GAMESEQ.C:1490–1493](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1490-L1493) frühe Unlock-Grenze; [PLAYSAVE.C:498–555](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYSAVE.C#L498-L555) Maximum je Mission, Saturn-Sonderfall, letztes Feld bei voller Liste.

Win64: [main.cpp:548–564,1150–1163,2785–2798](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/app/main.cpp#L548-L564) Viewer-ScoreProgress über Minen hinweg, Kampagnenmenü leiht echte Profil-/Options-Dateibesitzer; erst nach Briefing bei Kampagnenflug Unlock; New Game setzt Aggregat zurück. [FlightCheckpoint](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/core/flight_checkpoint.h), [Capture/Restore:545–634](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/core/flight_checkpoint.cpp#L545-L634) nur vertrauenswürdige In-Process-Werte einer identifizierten Mine, frischer Besitzergraph; enthält aktuellen Pilot/Spieluhr/Rest/Delta, nicht das Viewer-Aggregat oder die volle Eintrittsbasis. [D1Pickups:175–177](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/core/d1_pickups.h#L175-L177) EntryScore/EntryKills von initial_; Kill-Konsistenzprüfung flight_checkpoint.cpp:205–206, keine Eintrittsscore-Prüfung. [LevelResults:143](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/scene/level_results.cpp#L143) verbraucht EntryScore. Tatsächlicher Bonusalgorithmus: aktueller Score 13.623, Skill 3, Eintritt 12.500/0 -> Skillbonus 1.100/13.600, genau 12.500 Differenz. Echter ScoreProgress 91+90/90 Ticks -> 3/1 Sekunden, erster Slot 4/7. Numerische native Kontrollvarianten, kein tatsächlicher falscher Datei-Restore; korrekte Eintrittsbasis und bereits verbuchtes Aggregat sind separate Verpflichtungen des zukünftigen Callers.

[MainMenu:169–216,246–251,350–366](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/scene/main_menu.cpp#L169-L216) echte Vorschau (keine Save/Load-Aktion), separat monotoner registrierter Eintritt, unabhängige Commit-Impulse. Native künstliche belegte Zeile 3: Save/Load meldet nicht verfügbar, drei Dateien unverändert. ALPHA 5→7, BETA 1 unverändert, -1/früherer/nichtregistrierter Slot nicht zugelassen. Eigener Staging-Blocker für Pilot: Sitzung 8/Datei 7, allgemeine Effekte 7→6 committen trotzdem, Warnung; erneuter gleicher Eintritt und SavePending wiederholen nicht automatisch, expliziter Datei-Owner-Retry speichert 8. Umgekehrt bei blockierten Optionen: Profil 9 gespeichert, Effekte Sitzung 5/Datei 6, Warnung/Retry. Stale Roster nach Fortschritt 10 abgewiesen, älterer Level 7 senkt Profil nicht. Fünf ungültige Piloten-Dateien unverändert, 294-Byte-Highscore und Kampagnenledger unberührt. Keine Transaktion über alle Dateien, kein automatisches Wiederholen oder Stromausfallschutz behauptet.

Sieben eigenständige historische Bugs: **SAV-01** [STATE.C:593–768](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L593-L768) truncating/ungeprüfte Ausgabe und Erfolg [DOS #119](https://github.com/ixylon88/Descent/issues/119); **RST-09** [STATE.C:811–1065](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L811-L1065) aktive Veröffentlichung vor vollständigem Read, späte Fehler nicht propagiert [#120](https://github.com/ixylon88/Descent/issues/120); beides Win64 [#177](https://github.com/ixylon88/Descent-Win64/issues/177) noch nicht implementierte Spielstand-Dateigrenze. **PLR-01** [PLAYSAVE.C:560–645](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYSAVE.C#L560-L645) vorheriges Profil bei Fehler abgeschnitten/gelöscht [#121](https://github.com/ixylon88/Descent/issues/121); **PLR-02** [476–495](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYSAVE.C#L476-L495) v4-Migration ignoriert Konvertierungsfehler und schreibt v7 ohne eingebettete Slots, STATE.C:459–563 [#122](https://github.com/ixylon88/Descent/issues/122), Win64 DOS-Import [#4](https://github.com/ixylon88/Descent-Win64/issues/4) offen. **PLR-03** PLAYSAVE.C:389–474 unvollständiges fread via errno kann bei EOF fälschlich Erfolg melden [#123](https://github.com/ixylon88/Descent/issues/123); **CFG-01** [CONFIG.C:333–390](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CONFIG.C#L333-L390) unchecked CFG-Schreiben/Close [#124](https://github.com/ixylon88/Descent/issues/124); **CFG-02** PLAYSAVE.C:567/595 überschreibt Config-Fehlerstatus [#125](https://github.com/ixylon88/Descent/issues/125). PLR-01/03, CFG-01/02 in [Win64 Audit #265](https://github.com/ixylon88/Descent-Win64/issues/265) an tatsächlichen geprüften Ownern strukturell vermieden; Dateifehler nach Prüfung, konkurrierende Fremdschreibvorgänge, Windows und DOS-Retail nicht ausgeführt. Alle sieben separate patch15a-Issues.

[Beobachter](../../modern/tools/d1_native_profile_boundary_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_profile_boundary.py) (nutzt vorhandenen blob_id-Helfer), GCC 14.2.0/Linux x86-64, check-only/optimiert/fail-fast UBSan PASS und Ausgabe identisch; unabhängiges SVG gerastert/kontrolliert. Frühere vollständige Flugserien nicht erneut ausgeführt. DIFF: B (Ressourcen/Regeln/Eintrittsbasis), C (bereits verbuchte Kampagne), L (aktiver Delta-Zustand); P (Profil), O (Optionen), H (Bestenliste) davon außerhalb; R (kurzlebige Abrechnungs- und UI-Impulse) nicht in aktive Live-Capture-Grenze einschleusen. Erst Kandidat validieren, dann genau einmal publizieren; separate monotone Profilentscheidung unter gespeicherter Policy, keine Wiederholung von Score/Bonus/Unlock-Transaktion; fehlgeschlagener Load lässt aktuelle Instanz und Dateien unverändert. Kein neuer Dateivertrag. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), #4 und #265. Nächster Schritt: tatsächliche spätere-Mine-Fortsetzung samt Eintrittsbasis und Kampagnenaggregat gegen vollständige Abrechnung vergleichen; danach historische Laufvergleiche priorisieren.

## Native Fortsetzung: spätere Mine, Eintrittsscore und abschließende Bonusabrechnung

[PR #349](https://github.com/ixylon88/DescentMaster-Revival/pull/349) · [Deutsche Auswertung](D1_NATIVER_KAMPAGNEN_FORTSETZUNGS_BEOBACHTER.md) · [technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_CAMPAIGN_RESUME_OBSERVER.md). DMR-Basis dec06da209d10195b2251204f4aa2891dbc72773 (#348 gemergt, beide öffentliche Workflows erfolgreich). Zwei getrennte Win64-Pins: gemergtes dev 0.0.118-16/afe7f2a7fe556fcb136ded457caa33139c37bbb5 ([Manifest](../file-formats/D1_NATIVE_CAMPAIGN_RESUME_DEV_EVIDENCE.json)) und zu Untersuchungsbeginn offener [PR #266](https://github.com/ixylon88/Descent-Win64/pull/266) 0.0.118-17/593a94c3b8d83f4e97bcf5bc4d42c6d731a357e5 ([Manifest](../file-formats/D1_NATIVE_CAMPAIGN_RESUME_CANDIDATE_EVIDENCE.json)). Je 126 Blobs, 50 Core-/4 Scene-/3 Format-Implementierungen; acht abweichende Blobs, zwei zusätzliche statisch geprüfte App-Quellen. Der Kandidat ist kein stillschweigend übernommener dev-Ersatz.

![Eintrittsbasis, Kampagnenaggregat und aktive Mine bei der Fortsetzung](figures/d1-native-campaign-resume.svg)

Historisch [PLAYER.H:233–255](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L233-L255) separate Spielerwerte für last_score, score, Stunden/Zeit, Roboter-/Geiselzähler; [GAMESEQ.C:537–555](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L537-L555) Eintrittsbasis und initiale Nenner; [STATE.C:671,899–903](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L899-L903) Player gespeichert und nach Aufbau gewöhnlicher Live-Mine eingelesen. [GAMESEQ.C:1059–1094,1153–1204](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1094) Bonus aus Score−last_score, Schwierigkeit, Energie/Schild, Passagieren und Finalminenschiffen; [SCORES.C:409–428](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L409-L428) Ausgabe aus absoluten Zählern und Zeit. Keine neue historische Fehler-ID; bekannte RST-01/02/09 separat. DescentMaster darf uneditierten Eintrittsscore und Kampagnenstatistik nicht stillschweigend aus aktuellem Score, verbleibenden Objekten oder Prozenten rekonstruieren; beabsichtigte Score-Änderung kann die spätere Skillprämie verändern.

Nativer Korridor mit einem Kill und einer von zwei Geiseln: tatsächlicher Secret Exit in Mine 10 bei Tick 61, Bonus 11.575, Score 12.698, 1/1 Roboter, 1/2 Rettungen, einmaliger Handoff nach −1. Checkpoint bei Tick 25 der Folgemine: 13.821 Score, zwei kumulative Kills, eine Geisel; frische Restore-Besitzer und ununterbrochener Lauf in gemessener Pilot-/Pose-/Objekt-/Feedbackprojektion ab Tick 25 bis Ausgang 61 identisch. Falsche EntryKills und manipulierter Checkpoint-Killzähler abgewiesen, gültiger Retry erfolgreich. Falscher EntryScore 0 akzeptiert, noch bis Ausgang gleiche Projektion: erst echter LevelResults-Owner berechnet Skillbonus 20.700 statt 1.600, Gesamtbonus 30.675 statt 11.575, Score 44.496 statt 25.396 (+19.100). Separater gültiger Retry ohne früheres ScoreProgress-Aggregat: Score 25.396 korrekt, 2/1 statt 2/2 Roboter → 200 statt 100 Prozent, Slot −1 statt 10 als erster; Zeit kürzer; Geiselquote trotz falscher Zähler zufällig 50 %. Keine globale Regel «Quote >100 % ungültig», da erzeugte Roboter legitim den Zähler erhöhen können. Die bisherige statische/arithmetische Erkenntnis aus #348 erreicht jetzt tatsächlich Restore, Flug, Flucht und Result.

Echter D1Endlevel 748 Schritte bei eingefrorenem Flight-Tick 61. Gemergter App-Koordinator [main.cpp:2190–2215](https://github.com/ixylon88/Descent-Win64/blob/afe7f2a7fe556fcb136ded457caa33139c37bbb5/src/app/main.cpp#L2190-L2215) bucht nur Flugticks; neuer Kandidat [high_scores.cpp:27–39](https://github.com/ixylon88/Descent-Win64/blob/593a94c3b8d83f4e97bcf5bc4d42c6d731a357e5/src/scene/high_scores.cpp#L27-L39) LevelResults::CommitScore verhindert vorzeitige und doppelte Buchung, nimmt Fluchtticks hinzu (122/870 Ticks, 2/14 Sekunden nach korrekter Mine −1), unveränderte Scores/Ratios. Beide konsumieren Folge-Mine level11.rdl einmal. Separater synthetischer Finalminen-Kontrolllauf Slot 27 (keine behauptete Route 11→27), gleicher Kontroll-/Restore-Endscore 68.094, 30.000 Schiffsbonus, einmal Ending und Bonus, kein Handoff, 183/1.679 Ticks (3/27 Sekunden). Terminaler Flight-Capture abgewiesen. Nicht vollständige Windows-App- oder DOS-Retail-Ausführung.

[Beobachter](../../modern/tools/d1_native_campaign_resume_observer.cpp), [Prüfer](../../modern/tools/verify_d1_native_tick_observer.py) mit `--series campaign-resume-dev` bzw. `campaign-resume-candidate`: GCC 14.2.0/Linux x86-64, sechs Läufe check-only/optimiert/fail-fast UBSan PASS und Ausgabe je Pin bytegleich; ältere Serien nicht erneut ausgeführt, SVG gerastert/kontrolliert. DIFF: B (Eintrittsbasis und Identität), C (bereits verbuchte Kampagnenwerte), L (aktiver Delta-Zustand) gemeinsam validieren und einmal publizieren; R (Result-/Ausgangsowner) außerhalb Live-Capture; P/O/H separat. Keine neue Datei-, Reparatur- oder Schreibzulassung; negatives Ergebnis belegt künftige Callerpflicht, keinen bestehenden Win64-Dateiladerbug. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) und [#266](https://github.com/ixylon88/Descent-Win64/pull/266). Nächster Schritt: historische Laufvergleiche priorisieren, mit nichttrivialer späterer Mine inklusive Original-Reload und Bonusabrechnung, jeweils Retail-/instrumentierte-/Host-Evidenz getrennt.

## Historische Laufzeitvergleiche: Reihenfolge, Prüfgrenzen und erste praktische Versuche

[PR #350](https://github.com/ixylon88/DescentMaster-Revival/pull/350) · [Konkrete Versuchsmatrix und Protokoll](../file-formats/D1_HISTORICAL_RUNTIME_PRIORITIES.md) · [Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301). DMR-Basis 554071de56c6c02b6ea492ff0db3df7314ad4f79 (#349 gemergt, beide öffentliche Workflows erfolgreich). Historischer Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1; DOS-Referenzbau dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac, Win64-dev a487a59ffb987c3fb9008ec49c7a1a6fe1b1ce1d zu Beginn der Planung (Merge von #266, selbst nicht erneut ausgeführt). Die fünf tatsächlichen Original-Reload-Bestätigungen [#193](https://github.com/ixylon88/DescentMaster-Revival/pull/193)/[#194](https://github.com/ixylon88/DescentMaster-Revival/pull/194) bleiben gültig für ihren Umfang; keine erste-Tick-/Bonus-Äquivalenz daraus ableiten. Alle zehn Vergleichsgruppen aus #301 plus die folgenden Kampagnen-/Dateibesitzerfälle #343–349 sind in Q0/R1–R4/I0–I6 eingeordnet. Keine neue zweite Forschungs-To-do-Liste oder pauschale Issue-Schließung.

![Zwei unabhängige Pfade von der Versuchsvorbereitung zur historischen Evidenz](figures/d1-historical-runtime-priorities.svg)

**Praktischer Pfad R, unabhängig vom Build:** R1 zuerst spätere normale Mine mit nichtnull Eintrittsscore und früheren Zählern. Schwierigkeit mindestens 2, stabiler Flug, einmal speichern, den tatsächlich abgeschlossenen Slot unverändert sichern/hashprüfen. A (Save-Continue) ohne Restore bis Bonus und Levelübergang, B (Fresh-Reload) mit unveränderten Slotbytes in separater Originalinstallation/Pilotkopie vergleichen; optional B wiederholen und C (No-Save) als eigener Capture-Kontrollfall. Identische Eingaben manuell nicht behaupten; bei abweichenden Schäden/Punkten/Passagieren jede Bonuszeile gegen ihre eigenen bekannten Eingaben prüfen, betroffene Paarvergleiche begrenzen. Eintrittsscore, absolute Statistik und Rohzeiten nur aus tatsächlich verfügbaren validierten Daten/Beobachtungen, fehlende Werte nicht mit null ersetzen. Screenshot ist keine KI-/FVI- oder erste-Tick-Messung. [PLAYER.H:233–255](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L233-L255), [GAMESEQ.C:1059–1094](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1094), [STATE.C:671,899–903](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L899-L903) und [#349](https://github.com/ixylon88/DescentMaster-Revival/pull/349) begründen die Auswahl. R2: gewöhnlicher Tod/Respawn, Geheim-/Normalübergang, eigenständige Finalmine; R3: Abbruch/Reload/Neustart/Profil/Highscore in Wegwerfkopie; R4: sichtbare Tür-/Fabrik-/Geisel-/Objektzustände. Kein GitHub-Zugang oder Watcom für diese Retail-Läufe nötig.

**Instrumentierter Pfad I:** I0 gem. [DOS #50](https://github.com/ixylon88/Descent/issues/50) tatsächlicher gepackter Watcom-ABI-Check, isolierter Link, Baseline-/Witness-Start, Grafik, fünf synthetische Target-Adapterfälle; I1 wiederholbarer tatsächlicher Level-1-KI-Grenzaufruf, Trace-Qualität und Nichtbeeinflussung qualifizieren. Erste Messung bleibt Boundary-only (Eingaben, erreichte Pass-/Caller-Skalare; keine Hitpoint-/Objekt-/Listen-/rekursive Feldprovenienz). IDLE, unvollständig, fehlend/ungültig getrennt. I2 Restore- und Kampagnenbesitzer, I3 KI-/Render-/Zeittakt/Bewegung, I4 Zustands- und Lebenszyklen/Countdown, I5 gezielte FVI-Provenienz/Kontakt-/Reaktion, I6 lange/spezielle numerische Ressourcen-/Zeit-/Kapazitätsgrenzen, jeweils erst passende Beobachter. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#178](https://github.com/ixylon88/Descent-Win64/issues/178). Quellenfehler, synthetische Nachweise, Runtime-Reichweite und zielgerichtete Patch-Regression unabhängig werten; Priorität ist keine Fehler-Rangfolge. Statisch bewiesene Fixes müssen nicht auf die vollständige Kampagne warten, wenn ein sicherer gezielter Regressionstest genügt.

**Ausgeführte Vorprüfung für I0:** Debian 13 x86-64, Python 3.12.16/GCC 14.2.0/Git 2.56.1; 14 exakte historische/Referenzblobs und sechs aktuelle DMR-Helferblobs. Zunächst relativer Referenzpfad im Host-Prüfer abgewiesen, weil git apply in temporärem cwd läuft; absolute Pfade funktionierten. `reference_sources` löst beide Roots jetzt vor dem Temp-Verzeichniswechsel auf; [Prüfer](../../modern/tools/verify_d1_dos_ai_witness.py) vergleicht normalisierte Bytes auch bei relativen Roots desselben Laufwerks. Zwei Aufrufe (relative/absolute Roots) PASS, je drei tatsächlich gestagte Quellmodule, zehn native optimiert/UBSan Adapter-/Decoderfälle, zehn abgeschnittene Traces und zehn No-overwrite-Gelegenheiten, identische normalisierte Eingaben. Kein DOS-Engine-Bug, keine Änderung der Adapterlogik/privaten gepinnten Runner-Fassung oder neue patch15a-Aufgabe. SVG gerastert/kontrolliert. Watcom wcc386/wlink und DOSBox fehlen hier; kein tatsächlicher ABI-/Target-/DOS-Spiel-Lauf, keine private Actions. Der private [Runner](https://github.com/ixylon88/Descent/blob/research/d1-ai-boundary-witness/docs/ai-witness-research.md) verwendet weiterhin den gepinnten öffentlichen Forschungscommit 6c8e276c5858486366aece2051455518288ad5e9 und absolute Pfade.

Nächster ausführbarer Schritt R1 mit dem unveränderten Originalspiel in einer Kopie der bestehenden VM/Installation; parallel bei Gelegenheit I0 in x64 Ubuntu/WSL2. Je Lauf Quellen-/Binär-/Ressourcen-/Versuchsidentität, tatsächliche Phase, Werte einschließlich Gültigkeit/Herkunft, früheste beobachtete Abweichung und Resultat protokollieren; keine privaten Spieldaten ins Repo, keine neue Format-/Schreibfreigabe. Die Entscheidungen zur Reihenfolge dienen DIFF und DescentMaster, ersetzen die Detailprotokolle nicht.

## Tatsächlicher DOS-Bonusvergleich: Eintrittsbasis und Kampagnenstatistik in Mine 27

[PR #351](https://github.com/ixylon88/DescentMaster-Revival/pull/351) · [Technisches Protokoll und Reproduktion](../file-formats/D1_RETAIL_BONUS_PAIR.md) · [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177). DMR-Basis be8c0c1b985646d5c6e04a25f9aebbe2544c057f (#350 gemergt, beide öffentliche Workflows erfolgreich). Die im separaten Win64-Projektchat ausgeführten Originalläufe wurden als privates Archiv plus gemeinsamer Save und zwei Bonusbilder bereitgestellt. Ausführung dort laut Versuchsdokumentation mit originaler Registered v1.5 Jan 5, 1996 (Executable-/Ressourcen-Hashes im Detailprotokoll), DOSBox über emulators 8.5.3, normaler CPU-Kern/32.000 feste Zyklen/32 MB/Ton aus, getrennte virtuelle Laufwerke und echte Tastatur-/Menüeingaben; hier unabhängig Bilder und drei Save-Präfixe geprüft, aber DOS nicht erneut gestartet. Statischer DOS-Pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1; Retail-EXE nicht mit Watcom-Referenz gleichsetzen. Keine Game-/Save-/Bildbytes ins Repo.

![Zwei Originalspiel-Bonusabrechnungen mit gemeinsamem Eintrittsscore](figures/d1-retail-bonus-pair.svg)

Statt Mine 2 (vorhandene Proben dort Schwierigkeit 0) wurde geeigneter vorhandener Finalminenspielstand 27/Insane Index 4 gewählt, ungewöhnlich hohe Ressourcen und 145 Leben schon in Vorlage unbekannter Vorgeschichte, gespeichertes Cheat-Flag 0. A gemeinsamer Save bei lebendem Boss/intaktem Reaktor, ohne Laden weiter; B nach komplettem DOSBox-Neustart denselben Slot bytegleich geladen, erneuter Kampf/Flucht. Beide Kontroll-Saves vor Ausgang, laut Bericht nie geladen; getrennte Capture-Kontrolle ohne Save nicht ausgeführt. Tatsächliche Bilder Level 27 Complete, Highscore-Dialog in B berichtet, keine Highscore-Zeile oder weitere Mine. Nicht identische manuelle Eingaben, tatsächlicher Eintritt von Mine 26 nicht beobachtet.

[PLAYER.H:206–255](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L206-L255), [STATE.C:657–682,899–903](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L899-L903), [GAMESEQ.C:1059–1107](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1107). Gemeinsamer Save: last_score 60.765, score 106.865. Kontroll-Saves A/B gleicher last_score 60.765, vor Bonus 135.565/126.565 → 74.800/65.800 Minenpunkte → Skillbonus 112.200/98.700. Gegenproben mit 0: 203.300/189.800; mit Score beim Speichern: 43.000/29.500. Beide falschen Basen widerlegt durch absolute Bildwerte, nicht bloßen Bonusabstand. Schildbonus 1.267.750/1.368.050, Energie 790.125/792.575, Geiseln 0/0, Schiffe 1.450.000/1.450.000. Summen 3.620.075/3.709.325, Endscore 3.755.640/3.835.890. B weniger Kampfpunkte −9.000, weniger Skill −13.500, jedoch +100.300 Schild, +2.450 Energie → +89.250 Bonus, **+80.250 Punkte gesamt**, keine belegte Score-Aufblähung beim Restore. Alle acht Bildwerte je Lauf exakt aus seinem Kontroll-Save/Quellformel nachvollzogen.

**Zusätzliche unabhängige Kampagnenprojektion:** gemeinsamer/A/B Killzahlen Level 55/89/65, Total 2626/2660/2636; Roboterzahlen Level 70/106/85, Total 2565/2601/2580. Differenz Total−Level jeweils 2571 Kills und 2495 Roboter, unabhängig vom unterschiedlichen Kampf-/Objektverlauf; keine Aussage über tatsächliche Herkunft der früheren Zahlen. Geiselgesamt 107/107 unverändert, in dieser Mine keine Passagiere/Geiseln. Rohe GameTime-/Level-/Gesamtzeit-Zuwächse je Zweig identisch (A 7.270.380/65.536 = 110,937 s, B 3.062.060/65.536 = 46,723 s); bei allen drei Kontrollständen time_total−time_level = 80.180.735 roh bei hours_total 4 / hours_level 0. Vollständige letzte Flucht-/Final-/Highscore-Zeit nicht erfasst; keine erste-Tick-Äquivalenz, keine sichere Zuschreibung der veränderten Roboterzahlen an konkrete Erzeugungen ohne Trace. Unterstützt B/C/L aus #349 mit tatsächlich beobachteter historischer Eintrittsbasis und absoluten Zählerprojektionen; keine neue Datei-/Editor-Schreibfreigabe. R1 Finalminenfall in geprüftem Umfang belegt, normale Folge-Mine, gewöhnliche Ressourcenausstattung, Nichtbeeinflussung und I0/I1 weiterhin offen. Kein neuer DOS- oder Win64-Fehler belegt.

[Unabhängiger Prüfer](../../modern/tools/verify_d1_retail_bonus_pair.py): Python 3.12.16, zehn Archiv-Prüfsummen, drei bytegleiche Einzeldateien, drei begrenzte v7-Präfixe, beide acht Bonuswerte inklusive Gegenproben und Zeit-/Zählerprojektionen PASS; ein synthetischer Positivtest und sieben Negativ-Präfixkontrollen PASS, falsche Einzeldatei abgewiesen. Das im Archiv mitgelieferte Skript nicht ausgeführt; Bildwerte unabhängig abgelesen; SVG gerastert/kontrolliert. Kein vollständiger Struktur-/Ressourcencheck, keine neue Kompatibilitäts- oder Reparaturfreigabe. Historische Spielbeobachtung und lokale Offline-Nachprüfung getrennt.

## Normaler Minenwechsel nach Restore: Abrechnung, neue Eintrittsbasis und Kampagnenbilanz

[PR #352](https://github.com/ixylon88/DescentMaster-Revival/pull/352) · [Detailprotokoll, Gleichungen und Messanleitung](../file-formats/D1_RETAIL_NORMAL_HANDOFF.md) · [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177). DMR-Basis 756eb5bd65c3b2474caec689cb8b9fe605ca415d, #351 gemergt (beide öffentliche Workflows PASS), statischer Originalpin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1. Der tatsächliche Finalminenvergleich #351 bleibt gültig; jetzt zum ausstehenden normalen Übergang 2–26 → n+1 mit lebendem Spieler, gewöhnlichem Ausgang, ohne Cheats, skill 2–4. Dieser Schritt ist statisches Protokoll und synthetischer Prüfer, kein neuer Originallauf (DOSBox/Watcom hier nicht verfügbar).

![Zwei Fortsetzungen desselben Saves, Abrechnung der alten Mine vor Initialisierung der neuen](figures/d1-retail-normal-handoff.svg)

[GAMESEQ.C:1146–1196,1216–1278](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1146-L1196): Passagiere werden der Kampagne gutgeschrieben, Nicht-Finalmine vergibt den Bonus **vor** `AdvanceLevel`. [1059–1107](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1107): alter Score minus alte Eintrittsbasis, alte Schild-/Energiewerte, tatsächliche Passagiere und Vollrettung; kein Schiffsbonus. [GAUGES.C:1221–1247](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L1221-L1247): Bonus einmal zum Score, Extraleben als Differenz der ganzzahligen 50.000er-Schwellen. [GAMESEQ.C:931–969,1396–1513](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1396-L1513): Player über physischen Level-Load erhalten, neues Objekt-/KI-/Reaktorsystem erzeugt. [514–577](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L514-L577): neuer last_score = abgerechneter Score; lokale Kills, Passagiere, Schlüssel, Tarnung/Unverwundbarkeit und Zeitrest zurück; Roboter/Geiseln der neuen Mine einmal zu Gesamtzahlen addieren; Energie/Schild mindestens 100 (kein Clamp nach oben), Concussion mindestens 7−d, restliche Ausrüstung und Leben erhalten. [STATE.C:874–903](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L874-L903): beim Restore in-flight überschreibt gespeicherter Player die vorübergehende Levelinitialisierung, also hier keine zweite Verbuchung der aktiven Mine. Erst der tatsächliche Übergang schreibt neue Eintrittsbasis und Nenner fort.

**Messpunkte C/X/S/N je Zweig:** gemeinsamer in-flight Save C, letzte Kontroll-Speicherung X unmittelbar vor Ausgang, tatsächlicher Bonusbildschirm S, frühester erreichbarer Save N in nächster Mine ohne weitere Aktionen. A ohne Laden; B nach echtem Prozessneustart C bytegleich geladen; X nie laden. Keine zusätzlichen Score-/Schadens-/Pickup-/Todes-/Geburtseffekte zwischen Kontrollspeicherung und Abrechnung bzw. vor N (sonst betroffene Zeilen nicht vergleichbar). N.score = N.last_score = S.total_score; N.total_kills = X.total_kills, N.level_kills = 0; N.total_robots − N.level_robots = X.total_robots; analog Geiselnenner, N.rescued = X.rescued + X.passengers; N.passengers = 0. Neue Initialzahlen A/B gleich im qualifizierten Fall, unabhängig aus Levelressource geprüfte Zählwerte separat optional; ohne diese nur Bilanz, keine unabhängige Bestätigung des Nenners. Unterschiedlicher Kampf pro Zweig erlaubt, jede Abrechnung für sich gegen ihre sieben tatsächlichen Ergebniszeilen prüfen. Der neue Eintrittsscore enthält die Abrechnung der vorhergehenden Mine vollständig, sodass der spätere Skillbonus sie nicht nochmals vergütet.

**Zeitprojektion statt erzwungener Gleichheit:** Gesamtzeit = hours_total × 3600 Q + time_total (Q=65.536). [LVL-01 / DOS #83](https://github.com/ixylon88/Descent/issues/83) ist bereits erfasst: `hours_level` bleibt bei neuem Level erhalten, obwohl time_level zurückgesetzt wird. Bei kurzem N und keinem Stundenübertrag im Rest von X bis Übergang nur frischen Zeitrest von N abziehen: T_Übergang = T_total,N − time_level,N; T_Übergang − T_total,X ≥ 0 (nicht erfasste restliche Spielzeit, keine Null erzwingen). Übertragene lokale Stunden separat melden, Stundenübertritt macht engen Fall inkomparabel; bekannte Bereichsfehler nicht vermischen. Zusätzliche Phasenpräzisierung [GAME.C:3954,3984–4004](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L4004): Statistik vor neuer FrameTime-Berechnung, GameTime danach; [1248–1263](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1248-L1263) reset_time ändert Timerreferenz, nicht FrameTime. Bei durchlaufenen ununterbrochenen Schleifen mit Eingangsdauer d0 und neu berechneten d1…dn unterscheiden sich die Summen um d0−dn; bei beliebigen Saves und Zustandsübergängen keine universelle GameTime-Gleichheit. Tatsächlicher Gleichlauf #351 bleibt Beobachtung dieses Versuchs, nicht allgemeine Identität oder ein neuer belegter Bug. I2 bleibt offen.

[Prüfer](../../modern/tools/verify_d1_retail_normal_handoff.py) nutzt parameterisierten festen v7-Präfixleser aus #351 (dort unveränderte Standardparameter Mine 27/d=4). Liest begrenzte Präfixe, erhält keine Schreibfreigabe. Python 3.12.16: synthetische A/B mit 71.200/57.600 Score, 2/1 geretteten Passagieren, verschiedenen Zeiten, je einem Extra-Leben, Energie-/Schildgrenzen, LVL-01 und fehlendem externem Nenner PASS; 29 Negativkontrollen PASS inkl. Doppelbonus, falscher Eintritt, Zähler, Leben, Ausrüstung, Uhr, Identität. Vorherigen #351-Selbsttest sowie tatsächliches privates Archiv nach gemeinsamer Parser-Parametrisierung erneut PASS; keine Daten veröffentlicht. SVG gerastert und kontrolliert. Kein neuer DOS-/Win64-Fehler, LVL-01 weiter über DOS #83, Win64 #141/#177 erfasst. Echter R1-Normalminenversuch noch ausstehend: fünf Save-Dateien, zwei Ergebnisbilder und private Versuchsnotiz; kein WSL2 nötig. Keine Spielstands- oder Schemaänderung.

## Tatsächlich beobachteter normaler Minenwechsel 2→3 nach DOS-Restore

[PR #353](https://github.com/ixylon88/DescentMaster-Revival/pull/353) · [Detailprotokoll mit tatsächlicher Beobachtung](../file-formats/D1_RETAIL_NORMAL_HANDOFF.md#observed-registered-dos-15-normal-exit-pr-353-30-december-2026) · [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177). DMR-Basis 566fa00ec64c1d6e4558d8f0e744838d6766f891 (#352 gemergt, beide öffentliche Workflows PASS). Zwei privat bereitgestellte Original-DOS-Versuchsarchive aus dem separaten Win64-Projektchat: Vorversuch Mine 1→2 und echte C/X_A/X_B/N_A/N_B-Serie Mine 2→3, 10+11 Manifest-Prüfsummen vollständig PASS; private Verknüpfungs-Hashes im Bericht konsistent. Bildwerte unabhängig abgelesen, beide Bonus-PNGs sogar byteidentisch, beide Ankunftsbilder kontrolliert. Original Registered 1.5 laut Bericht, Stock-Mission Hotshot d=2, DOSBox normal/32.000 feste Zyklen/32 MiB/svga_s3/Ton aus, emulators 8.5.3, Node 24.24.0, Win64-Diagnosebasis ab417c1b50e31ea80525f4313fd03e83a01820d6; hier Originalprogramm/Ressourcen nicht erneut ausgeführt oder ausgelesen. Keine Originalbytes, Dateifingerabdrücke oder Screenshots im Repo.

![Beide echten Originalspiel-Läufe ergeben denselben Bonus und neuen Eintrittsscore](figures/d1-retail-normal-handoff-observed.svg)

Vorversuchsbild Mine 1: 6.900 vor Bonus, 0 Schild/Geiseln, 1.230 Energie, 3.400 Skill, 4.630 Gesamtbonus, 11.530 Endscore. Tatsächlicher Start-Save Mine 2 Eintritt=Score 11.530, Kills 0/8, Roboter 64/103, Geiseln 2/4, Schilde/Energie 100, 1 Leben. Mehrere vorherige Anläufe und Reloads, A ist nur die Strecke ab gemeinsamem C ohne erneut zu laden. C laut Versuchsnotiz bei zerstörtem Reaktor im steuerbaren Flug vor normalem Ausgang, B nach echtem Neustart bytegleiche Kopie geladen, beide X-Kontrollen nie geladen. Segment/Routendetails und Neustart berichtet, nicht durch eigene Instrumentierung dieser Sitzung belegt. Beide bis Ausgang ohne beobachtete weitere Punkte/Treffer/Pickups/Tode/Geburten; gleiche kurze Bedienzeiten, aber A/X und B/X nicht in identischem Segment oder Tick. N unmittelbar nach Ankunft ohne weitere Bedienung erzeugt.

**Abrechnung und Abgrenzung:** C und beide X Eintritt 11.530, Score 20.530; 9.000 Minenpunkte × (2−1)/2 = 4.500. Falsche Basis 0 → 10.200, Score beim Speichern → 0, beide durch absolute echte Bonuswerte widerlegt. Schild 61.234 Q⁻¹ = 0,934356689 (HUD laut Bericht 1), Energie 0; ganzzahliger Schildbonus 0, Energie-/Geisel-/Vollrettungsbonus 0, Schiffsbonus nicht anwendbar, Gesamtbonus 4.500, Score 25.030. N beider Zweige score=last_score=25.030, Schilde/Energie 100, Concussion 0→5, Laserindex 1 bleibt, Flags 6 (blau/rot)→0, Tarnzeitstempel 0, 1 Leben bleibt. Beide Originalresultate passen exakt zur historischen Formel [GAMESEQ.C:1059–1107](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1107), [514–577](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L514-L577). Keine positive Lebensschwelle oder Geiselrettung in diesem echten Fall beobachtet.

**Bilanz und Zeiten:** Vorbereitung/C frühere Kills 8, Roboter 39, Geiseln 2, Zeitrestprojektion 5.347.661/65.536=81,598831 s. C/X: Kills lokal/gesamt 16/24, Roboter 64/103, Geiseln 2/4. Beide N: 0/24, 79/182, 3/7, d. h. neue Nenner genau einmal, vorige Gesamtbilanz bleibt. Die 79/3 wurden laut Bericht separat aus Originalressourcen mit DescentMineIndex ausgezählt, hier als externe Sollwerte übergeben, nicht nochmals aus der HOG/PIG-Ressource berechnet. Geiseln an Bord/gerettet 0/0. C `time_total`/`time_level` 16.055.769/10.708.108; A/X 16.110.405/10.762.744; B/X 16.091.467/10.743.806; A/N 16.287.121/40.510; B/N 16.261.642/38.098. Zeit am Übergang projiziert A 16.246.611 (=247,903610 s), B 16.223.544 (=247,551636 s), zwischen X und Übergang weitere 2,078339/2,015335 s, in neuer Mine zum Capture 0,618134/0,581329 s. Beide Stundenbytes 0; LVL-01 nicht tatsächlich ausgelöst. GameTime entspricht hier den Gesamtzeitrohdaten, jedoch kein allgemein erzwungener Gleichlauf wegen Quellphasen aus #352. Unterschiedliche Zeiten, dennoch exakte getrennte Abrechnung und Bilanz in beiden Zweigen; keine erste-Tick-/No-Save-Gleichheit.

[Prüfer](../../modern/tools/verify_d1_retail_normal_handoff.py) um begrenzten Archivmodus erweitert, 29 bisherige Negativkontrollen und vier neue Archiv-Negativkontrollen, synthetische Manifest-Gegenprobe PASS; tatsächlich 11+10 Prüfsummen, vorbereitender Save verknüpft, fünf Hauptpräfixe und beide sieben unabhängig gelesenen Bildzeilen PASS. Absichtlich falscher beobachteter Endscore 25.031 zurückgewiesen. Einmalige lokale Sichtprüfung separat von automatischer Bytes-/Matheprüfung, SVG gerastert/kontrolliert. Kein neuer DOS-/Win64-Fehler, kein Format-/Schreibfreigabewechsel. R1 Finalminenfall #351 und gewöhnlicher Übergang 2→3 in diesem Rahmen belegt. Nächste Retail-Priorität R2 (Tod/Respawn bei intaktem Reaktor, danach Übergang; wenn natürlich erreichbar Nichtnull-Geiselrettung und Extra-Leben); I0/I1/I2 und Highscore/No-Save bleiben offen.

### R2a – Gewöhnlicher Tod, neues Schiff und erhaltene Mine (PR #354, 31.12.2026)

[Versuchsvorschrift und Prüfer](../file-formats/D1_RETAIL_RESPAWN.md) · [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177). Nach #353 (DMR-Basis 34cd2a21feff0fddebcdecbd28353c20c4a9dd91). Vorbereitet, **noch kein tatsächlicher R2a-Originalspielversuch**. Die beiden neuen Mine-3-Stände aus #353 haben lediglich ein Leben und sind damit ungeeignet; der gewöhnliche Respawn muss aus C mit mindestens zwei Leben erfolgen.

![R2a: Zwei Wege zum neuen Schiff, ohne die Mine erneut zu laden](figures/d1-retail-respawn.svg)

[GAMESEQ.C:1336–1392](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1392), [580–617](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L580-L617), [1630–1675](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1630-L1675): ein Lebensabzug; bei null Spielende; zerstörter Reaktor anderer Zweig. Beim gewöhnlichen Tod neues Schiff und StartLevel, kein LoadLevel. Q=65.536, Schild/Energie 100Q, Basiswaffenbesitz (1,1), ausgewählte Waffennummern 0, Concussion 7−d, übrige Munition null. Geiseln an Bord, Tarn-/Unverwundbarkeitszeit null; Flagmaske 1|1024|2048|4096 wird gelöscht, Schlüsselflags 2|4|8 bleiben. Mine wird nicht neu erzeugt; gleichzeitig kein eingefrorener Weltzustand: Todesexplosion/Abwurf, normale Updates, selektive Objektbereinigung, Fabrikabschaltung, Pfadreset und Rücksetzung der Frame-Zeitbasis. Die bestehende Punkt-/Kill-/Geiselbilanz wird nicht neu initialisiert, kann sich aber durch Weltaktionen verändern.

**Messung:** Gemeinsames C, A ab C direkt, B über echten Neustart und identische C-Kopie. Je genau ein Tod bei intaktem Reaktor, Explosion abwarten und dann einmal bestätigen; unmittelbar nach Wiedererlangung der Steuerung R_A/R_B speichern. Möglichst nichttriviale Schlüssel, Ausrüstung, bisherige Punkte und ggf. Geisel; keine weitere Wertung, Geburt oder Aufnahme, keine erneute Beschädigung nach Respawn. Abweichende echte Läufe erhalten und qualifizieren, nicht künstlich passend machen. Je Zweig ΔGesamtzeit = ΔMinenzeit > 0 in nichtüberlaufender Stundenprojektion, keine erzwungene A/B- oder GameTime-Gleichheit. Reaktorflag direkt aus [STATE.C:707–742](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L707-L742): ab 0x143F vier gezählte Tabellen, danach 36 Bytes je Segment und int zerstört. Exakter begrenzter Layouttest mit unabhängigem Segment-Sollwert. Ein lebender Reaktor mit übereinstimmendem Slot/Signatur/Typ/ID/Segment und optional gewählten unberührten robot/hostage/powerup-Slots sind Snapshot-Zeugen, keine vollständigen Lebenszeit-/Minengleichheitsbeweise.

[Reproduzierbarer Python-Prüfer](../../modern/tools/verify_d1_retail_respawn.py), Python 3.12.16: positiver synthetischer Fall, Stundenübertrag, 25 Negativkontrollen, positives Archiv und vier Archiv-Negativkontrollen PASS. An den fünf bereits vorliegenden privaten #353-Ankern kalibriert: C/X_A/X_B zerstört=1, N_A/N_B zerstört=0; Layoutkandidaten 403/498 Segmente (498 aus vorigem Bericht unabhängig bestätigt). Dies ist keine neue Originalausführung; keine privaten Bytes/Fingerabdrücke veröffentlicht. Keine neue Fehlerfeststellung; RSP-01 DOS #81, KI-17 DOS #26 sowie Win64 #258 bereits verfolgt, hier kein neuer Fix-Status. Kein Schreibfreigabe- oder Formatwechsel. R2a und anschließender Übergang R2b, weitere Runtime-/Highscore-Versuche und WSL2-Witness bleiben offen.

### R2a und erstmals I0/I1 am tatsächlichen DOS-Ziel (PR #355, 31.12.2026)

[R2a-Originalbeobachtungen](../file-formats/D1_RETAIL_RESPAWN.md#actual-registered-dos-15-r2a-observations-pr-355) · [I0/I1-Originalquell-Bau und Messspur](../file-formats/D1_DOS_AI_BOUNDARY_WITNESS.md#6-first-actual-isolated-dos4g-build-and-gameplay-exports-pr-355) · [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [DOS #50](https://github.com/ixylon88/Descent/issues/50) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#178](https://github.com/ixylon88/Descent-Win64/issues/178), [#233](https://github.com/ixylon88/Descent-Win64/issues/233). DMR-Basis 93ed51fd4052a2e8a1723928ed3e3d8f332941e5 (#354 gemergt). Drei private Archive aus dem Win64-Chat: 16+28+63=107 Manifest-Einträge unabhängig vollständig geprüft, zwei Retail-A/B-Paare und drei einzelne Zusatzläufe, tatsächlicher instrumentierter DOS-Bau und vier getrennte Flüge. Keine Originalbytes, Rohspuren, Screenshots oder private Fingerabdrücke veröffentlicht. Hier nur unabhängige Leseprüfung, keine erneute Originalspiel-/Compiler-Ausführung. Sämtliche Belegbilder der gewählten Anker privat kontrolliert.

![R2a: unterschiedliche Punktbilanz beim gleichen Respawn; I0/I1: echte Messung mit klarer Nachweisgrenze](figures/d1-runtime-evidence.svg)

**Retail R2a.** Registered 1.5 vom 5. Januar 1996, Mine 1, Hotshot d=2, 285 Segmente unabhängig laut Bericht aus Originalressourcen gezählt. Linux x64, emulators 8.5.3 (DOSBox), Node 24.24.0, pngjs 7.0.0, 32.000 feste Zyklen, normaler Core, 32 MiB, SVGA S3, Tastatureingabe; Win64-Diagnosepin 3281748c808c59d747f54e8cc720b6e6dcbb4954. A ohne erneut Laden ab C, B nach neuem DOS-Prozess bytegleiches C geladen (Berichtsangaben); beide nach Hauptexplosion einmal bestätigt, unmittelbar live R gespeichert. Im ruhigen Paar C 3 Leben, Score 200, Eintritt 0, Kills 1/1, Energie 5.865.472 raw =89,5, Schild 486.683 raw≈7,4262, letzter Concussion bereits unterwegs. A/B beide 2 Leben, Score 200, Kills 1/1, 100Q Schild/Energie, 5 Concussion, zurück Segment 0 statt 12. C/A/B Uhr je 912.843/1.122.163/1.107.958; ΔGesamt=ΔMine 209.320/195.115 (3,193970/2,977219 s). 38/38 Typ-Roboter-Identitäten erhalten; kein Schlüssel oder Passagier in diesem Fall. Der ungeänderte #354-Prüfer besteht beide Zweige inklusive vier ausgewählter Objektzeuge (20 Gegenstand, 25 Roboter, 34/35 Geiseln).

**Kollateralbefund:** C 2 Leben, Score 1.200, Kills 5/5, roter Schlüssel, Segment 133. Beide sterben, die Bilder zeigen zunächst 1.200, bereits am Explosions-/Bestätigungsbild 1.400 und +200; nach Respawn weiterhin 1.400. Beide R 1 Leben, 6/6 Abschüsse, roter Schlüssel unverändert, 100Q Schild/Energie, 5 statt 6 Concussion, Startsegment 0. Gleiches Reaktorobjekt, zerstört=0, vier Objektzeugen; Roboter-Snapshotmenge 34→33, gleicher Slot/Signatur 18/18 Typ 2 ID 3 fehlt. C/A/B beide Uhren je 3.536.509/3.751.754/3.765.274; Δ 215.245/228.765 (3,284378/3,490677 s). Der strikte ruhige Prüfer weist den Fall korrekt zurück; gesondert erwartete Bild-Punktedifferenz und Objektverlust mit genau einem zusätzlichen lokalen/gesamten Abschuss prüfen, erst danach alle ursprünglichen Respawn-Regeln. Drei unpaarige Zusatzfälle Q/F/N +200/+200/+300, jeweils genau ein fehlender Robotersnapshot (Slot 18/16/43), ΔZeit 495.260/221.666/199.327; N enthält bereits abgefeuerte Rakete. Keine sichere unmittelbare Schadensquellzuordnung.

[OBJECT.C:1697–1728](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1697-L1728), [FIREBALL.C:307–317](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L307-L317), [147–215](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L147-L215), [COLLIDE.C:1233–1272](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1233-L1272): Spielerexplosion max. 50Q Schaden/40Q Radius/150Q Kraft, nach erfolgreicher Allokation Sicht-/Abstandsprüfung und abstandsabhängige Kraft/Schädigung, bei tödlichem Treffer beide Kill-Zähler und bei lokaler Eigentümerschaft Roboterpunkte. Das erklärt den beobachteten Ablauf als plausiblen Produzenten, nicht als gemessene innere Ursache. Win64-Audit #233 ist schon mit #234 und Windows-Regression versorgt; neue Originalbeobachtung ergänzt es, kein neuer DOS-Fehler. Für DIFF: Welt- und Kampagnenbilanz während Todesphase fortführen, erst Schiff initialisieren; neue Abschüsse nie auf Stand C zurückrollen, Blast nicht wiederholen. Keine positive Geiselverlust- oder frühere Minenbilanz in Mine 1 belegt.

**I0.** Tatsächlicher DOS/4G-Zielbau auf Debian 13 x64, Open Watcom 2026-12-05, JWasm 12e86e1a2bee, Python 3.12.16, DOSBox 0.74-3. Experiment [c0657e644498](https://github.com/ixylon88/Descent/tree/c0657e644498c5885f1079c2cbc84ac1bd9c4e89), Referenz dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac, historische Quellen f6fb1c30a06725b403dfa7db4b251ecea1c3efc1, Decoderpin 6c8e276c5858486366aece2051455518288ad5e9. I0a ABI erfolgreich, ai.c E1139 wegen negativer Präprozessorauswahl; I0b pro Prozess WCC386=-d+, Argument -dD1W_SLOT=-1 unverändert, sechs Overlay-Befehle erfolgreich und DOS/4G-Link. Tatsächlich berichtete ABI-Checks, beide erwarteten Startup-Fehler ohne Spieldaten, 1.990 Grafikfälle, 5 künstliche Target-Spuren (19/23/15 vollständig, 0 IDLE, 10 unvollständig mit zwei offenen Scopes). Beide Decoder verifizieren alle fünf; Referenz und GFXCHECK laut Bericht bytegleich zwischen I0a/b, kein erfolgreicher I0a-Witness-Bau. Workaround dokumentiert, kein historischer Enginefehler, kein WSL2 nötig für diesen bereits ausgeführten Test.

**I1.** Vier echte getrennte Flüge mit demselben privaten Startsave, Originalressourcen laut Hashmanifest gleich, dieselbe emulators-Umgebung wie Retail; ref1/wit1/ref2/wit2 normal beendet. Kein Trace bei Referenz; zweimal 19 vollständige Records. Beide erstmals erreichter ausgewählter Caller Frame 11, Roboter 8/8 Typ 2, Spieler 0/0 Typ 4, Zweig located=1, Startsegment 16, Radius 16.384 = Q/4, Flags 3; genau ein Pass, native/public Art 1 HIT_WALL, Segment 8 unqualifiziert, kein Radius-0-Retry. Caller 0, Maske 1: dot/FOV fehlen, nicht null! Erste Differenz Record 2: GameTime 199.666/199.664, FrameTime 2855/2854 raw; Record 9 Ziel-y um +2 raw. Übrige 17 Records gleich. Kein konkreter Wand-/Seiten-/Normalen-/Punkt-/innerer Visit-Nachweis. Beide Referenzflüge unterscheiden sich selbst: Endzeit 601.326/599.584 raw, Schilde 5.744.254/5.744.218 sowie x/y; Witness-Endzeiten 600.277/594.531, Schilde 5.744.221/5.743.201. Alle vier Segment 12, 3 Leben, Score/Kills 0, Energie 6.389.760. Unabhängig aus fünf Save-Ankern gelesen und Tabelle verglichen. Manuell gleiche Host-Bedienfolge, kein identischer Tickplan. Daher erstmals wiederholte echte ausgewählte Sichtentscheidung, aber keine Referenz-Innenmessung, keine Rückwirkungsfreiheit oder Überheadmessung. I1-Alignment weiter offen, I2–I6 benötigen weitere fallspezifische Beobachter.

[Prüfer](../../modern/tools/verify_d1_runtime_evidence.py) lokal Python 3.12.16: #354 ruhig PASS / Kollateral erwartete Ablehnung, gesonderte +2/+3 Fallprüfung PASS, künstlicher Kollateral-Positivfall und sechs Negativkontrollen PASS, 107 Manifest-Einträge, sieben Dual-Decoder-Prüfungen (genauer alter und neuer Decoder), fünf I1-Save-Projektionen, drei zusätzliche Negativkontrollen zu Identität/Referenzausgabe/trunkierter Spur PASS. HOG/PIG-Fingerabdruckgleichheit anhand aller drei privaten Manifestberichte, keine Ressourcenbytes hier. R2b normaler/Secret-Übergang, R3/R4 und I1-Ausrichtung/I2–I6 bleiben offen. Keine Format-/Engineänderung, kein neuer Fehler.

### R2b – Erfolgreicher Minenwechsel nach beobachtetem Respawn (PR #356, 31.12.2026)

[PR #356](https://github.com/ixylon88/DescentMaster-Revival/pull/356) · [Detailbefund und Reproduktion](../file-formats/D1_RETAIL_POST_RESPAWN_HANDOFF.md) · [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177). Basis 79b24d799f4e0ea72d7779d86a21b774c697e6d9 (#355). Zwei private Archive vollständig anhand ihrer 16+12 Manifest-Einträge geprüft. Der tatsächliche R2b-Ausgangsstand R ist byteidentisch mit A/R des ruhigen R2a-Paares. Beide alten Respawn-Zweige bestehen erneut. A lädt laut Bericht R, erzeugt unmittelbar C, fliegt ohne weiteres Laden; B lädt das unveränderte C in einem neuen Prozess. C und R stimmen im gelesenen Schiffs-/Bilanzzustand, Position, Reaktor und vier ausgewählten Objektzeugen überein; lokale und Gesamtzeit jeweils 1.122.163 roh. Keine Behauptung vollständiger Weltgleichheit. Beide erfolgreichen Flüge aus getrennten Anläufen ausgewählt, keine identische Eingabe oder allgemeine Erfolgsquote; Original Registered 1.5 in DOSBox, nicht Win64-Gameplay. Die Originaldaten, Einzel-Fingerabdrücke und Bilder bleiben privat. Vier Bilder (beide Bonusseiten und beide neuen Cockpits) unabhängig angesehen.

![Zwei Fortsetzungen desselben Respawn-Ankers mit unterschiedlicher Energiebilanz](figures/d1-retail-post-respawn-handoff.svg)

**Ergebnis:** R/C zwei Leben, 200 Punkte, Eintrittsbasis 0, ein Abschuss. In beiden X sechs weitere Abschüsse, Score 6.800, roter Schlüssel, Reaktor zerstört. N in Mine 2: zwei Leben, sieben Gesamtabschüsse, lokale Abschüsse null, Reaktor intakt; Schilde/Energie 100, fünf Concussion. Die Bonusseiten zeigen je 780 Schild und 3.400 Skill, aber Energiebonus A=1.095, B=1.020. Bei d=2: 100 floor((6800−0)/200)=3400; eine Neubasierung auf 200 beim Speichern oder Wiederherstellen würde 3300 ergeben. Die Differenz von 75 Punkten erklärt sich vollständig durch 15·(floor(73,5)−floor(68,5))=75. Gesamtbonus A=5275, B=5200; neuer Eintritt und aktueller Score A=12075, B=12000. Eine generell auf 0 gesetzte Eintrittsbasis ist in Mine 1 nicht unterscheidbar; der frühere Nichtnull-Fall #353 bleibt eigene Evidenz. Neue Bezugszahlen laut unabhängigem Ressourcenbericht 64 Roboter und 2 Geiseln, vorher 39/2: 103−64=39 und 4−2=2, genau einmal addiert. Beide Übergänge ohne weiteres abgezogenes Leben oder zusätzliche Lebensgutschrift. Keine gerettete Geisel an Bord; positiver Geiselfall und natürliches Überschreiten der 50.000-Grenze nicht beobachtet.

**Zeit:** X_A / X_B je 4.209.009 / 4.175.690 raw in beiden Uhren, N Gesamt 4.268.539 / 4.315.016, lokale Zeit 49.742 / 50.311. Übergang aus Gesamt−lokal ergibt 4.218.797 / 4.264.705, nicht erfasster Rest vor der neuen Mine 9.788 / 89.015 raw. Keine Stundengrenze oder identischen Takte. [GAMESEQ.C:1336–1392](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1392), [1059–1107](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1107), [1147–1195](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1147-L1195), [514–577](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L514-L577). Exaktes begrenztes Layout für 285/403 Segmente, Flags 0→1→0. Die Segment-/Bezugszahlen stammen aus der separaten Originalressourcen-Auswertung, hier nicht erneut gezählt. Die Bonuswerte sind mit dem letzten X konsistent; unbemerkter Schaden unterhalb der Bonusauflösung bleibt möglich.

[Prüfer](../../modern/tools/verify_d1_retail_post_respawn_handoff.py), Python 3.12.16: tatsächliche zwei A/B-Paare und 28 Dateidigests PASS; künstliches Paar mit positiver Geiselgutschrift und 12 Negativkontrollen PASS. Ungeänderte Bonus-, Handoff-, Respawn- und Layout-Selbsttests ebenfalls PASS. Vorbereitungsdateien des vorherigen Offline-Abbruchs nicht wiederhergestellt; anhand des aktuellen #355-Bestands und der tatsächlichen Archive neuer, enger Normalrouten-Prüfer. Kein erneuter Originalspiellauf, keine native Portprüfung. Kein neuer DOS-Fehler, kein neues Bug-Issue; für DIFF und Editor bleiben Mineneintrittsbasis, Kampagnenbilanz und Schiffsgeneration getrennte logische Eigentümer. R2b normal im beobachteten Bereich abgeschlossen, Secret-Route und positive Geisel-/Lebensfälle bleiben ausdrücklich offen. Nächster unabhängiger Retail-Schritt R3 (Menütransaktionen, Pilot, Kampagnenneustart/Highscore); R4 sowie I1-Ausrichtung/I2–I6 separat offen.

### R3 – Menü-, Profil- und Highscore-Transaktionen im DOS-Original (PR #357, 31.12.2026)

[PR #357](https://github.com/ixylon88/DescentMaster-Revival/pull/357) · [Detaildokument](../file-formats/D1_RETAIL_PROFILE_TRANSACTIONS.md) · [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#264](https://github.com/ixylon88/Descent-Win64/issues/264), [#265](https://github.com/ixylon88/Descent-Win64/issues/265). Basis 93f5dd4ec894b0abf2cee3c0648b5f4080c88eca (#356). Zwei tatsächliche Retail-DOS-Wiederholungen (Hauptarchiv und R3-Unterbestand im ergänzenden Archiv), je zwei getrennte Prozesse. Frühere durch Verbindungsabbruch verlorene Rohdaten nicht als zusätzliche Versuche gewertet. 12+82+307=401 Manifest-Dateieinträge unabhängig geprüft, im Ergänzungsarchiv ausschließlich R3 fachlich ausgewertet. Beide R2b-Startspielstände byteidentisch verknüpft; Eingabeprotokolle der beiden R3-Durchgänge bytegleich, aber keine identischen Simulationstakte. Registered 1.5, Hotshot, DOSBox wie #356, neutrale neue Pilotenerstellung im Menü. Kein neuer Lauf in dieser Auswertung, keine Originaldaten oder privaten Fingerabdrücke veröffentlicht.

![R3: unabhängige Dateieigentümer, Kampagnenneustart und Prozessgrenze](figures/d1-retail-profile-transactions.svg)

**Dateiübergänge:** je 44+10 Beobachtungszeitpunkte mit 13 Dateiidentitäten, insgesamt 108 und 1.404 Datei-Beobachtungen. Vorhandene Rohdateien und Abwesenheit separat verifiziert; CFG nur Länge/Hash laut Bericht, keine Rohbytes. Abbruch der Slotwahl, verworfene Namenseingabe, abgelehnter Spielabbruch und abgelehntes Laden lassen die persistenten PLR/HI/Slots unverändert. Bestätigtes Speichern erzeugt den neuen Slot; bestätigter Spielabbruch kehrt ohne Highscore zurück. Die zwei alten R2b-Slots bleiben bis zum letzten Messpunkt byteidentisch. Nach regulärem Ende und neuem Prozess alle acht vorhandenen Dateiidentitäten gleich (sieben geprüfte Rohdateien, CFG nur Bericht); erneutes Laden erzeugt keinen erneuten Highscore-Eintrag, bis auf den ausdrücklich neu angelegten Kontrollslot bleiben die Daten gleich.

**Pilot:** 522 Byte PLR, Version 7/16, eine Stock-Mission mit 10-Byte-Eintrag ab Offset 20. Zwischen neuem Profil und neuer Hotshot-Kampagne ausschließlich Offset 12: 1→2. Beim Laden der alten Mine 2 ausschließlich Offset 29: 1→2. Kein Ausgang durchflogen. Der Startdialog bietet Mine 2 an, auch nach erneutem Prozessstart; das spätere Laden von Mine 1 setzt die Freischaltung nicht zurück. [PLAYSAVE.C:261–282](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYSAVE.C#L261-L282), [523–555](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYSAVE.C#L523-L555), [STATE.C:876–921](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L876-L921). Echter Normalfall des bestehenden RST-02/DOS [#85](https://github.com/ixylon88/Descent/issues/85), keine Prüfung divergierender Cheat-Flags und kein neuer Fehler.

**Kampagne:** Laden Mine 2 schützt Eintritt und aktuellen Score 12.075, zwei Leben, sieben Gesamtabschüsse, 64/103 Roboter und 2/4 Geiseln. Neu gestartete Mine 2 dagegen Score und Eintritt 0, drei Leben, Abschüsse 0/0, Roboter 64/64, Geiseln 2/2, keine alten geretteten Geiseln oder Ausrüstung. Beide restaurierten Spielstände haben denselben Spielerraum und Reaktor wie die Quelle, aber nach 107.263/107.459 raw (1,6367/1,6397 s) bzw. 49.761/52.305 raw (0,7593/0,7981 s) sind die Spielerkoordinaten nicht exakt gleich. Erhaltene Bilanz, kein erster-Takt-Beweis. Besonders wichtig: im neuen Mine-2-Spiel ist die lokale und Gesamtzeit je 82.516/80.375 raw, `GameTime` jedoch 7.163.062/7.159.267 raw; Differenz 7.080.546/7.078.892 raw ≈108,040558/108,015320 s. Tatsächlicher Beleg der Trennung Prozess-Simulationsuhr und Kampagnenstatistik aus [#347](../file-formats/D1_NATIVE_CAMPAIGN_RESET_OBSERVER.md). [GAMESEQ.C:479–510](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L479-L510), [996–1017](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L996-L1017), [MGLOBAL.C:187–191](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MGLOBAL.C#L187-L191). Ergänzt bestehenden DOS #29, kein tatsächlicher Überlauf.

**Highscore:** Datei beim Game Over und der anschließenden Eingabeaufforderung noch nicht vorhanden; nach Abschluss der Eingabe erstmals 294 Byte (4+50+10·24), genau ein neuer erster Rang. Zwei unabhängig abgelesene Werte 12.275 bzw. 12.675 Punkte, Hotshot, Mine 1–2, je 1:48; gespeicherte Kill-Quoten 7/9 %, Geiselquote 0. Kein terminaler Spielstand, daher keine unabhängige Rekonstruktion des exakten Abschusszählers oder Quotenproduzenten aus dem Endwert. Neun Standardscores (10.000 bis 2.000) darunter. [SCORES.C:268–289](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L268-L289), [409–480](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L409-L480). Die Original-Escape-Beschriftung beendet die Texteingabe; keine Behauptung, sie verwerfe die Wertung. Bestehende SCO/PLR/CFG/SAV-Fehler bleiben eigene Fehlerpfade; keine nachgewiesenen I/O-Fehler, kein neues Bug-Issue. Byteidentität bedeutet nicht zwingend unterbliebene Schreibaufrufe.

[Prüfer](../../modern/tools/verify_d1_retail_profile_transactions.py), Python 3.12.16: alle echten Beobachtungen PASS; künstlicher Profil/Highscore/Zeitlinien-Fall plus 12 Negativkontrollen PASS, je sieben private Mutationen im Speicher abgelehnt; bestehende Normalübergang-, R2b- und Respawn-Selbsttests PASS. Gemeinsamer Archivhelfer behält Default 64, explizit größerer Deckel für Ergänzungsarchiv (400, übrige Grenzen unverändert). Für DIFF: B/C/L als aktive Spielzustände, P/O/H als unabhängig persistierte Eigentümer und transiente R-Intentionen klar trennen; beim Laden nur zulässige fortschreitende Freischaltung nach validierter Veröffentlichung, kein Zurückrollen des Profils oder erneutes Score-Commit. R3 im gemessenen Bereich abgeschlossen; R4 als nächster Schritt, ergänzende H/T-Paare (insbesondere Geiselgutschrift nach Respawn), Secret-Route und instrumentierte Ausrichtung separat offen.

### R4 – Schlüssel, Türen, zerstörte Wände und Geiseln im DOS-Original (PR #358, 31.12.2026)

[PR #358](https://github.com/ixylon88/DescentMaster-Revival/pull/358) · [Detaildokument](../file-formats/D1_RETAIL_ENVIRONMENT.md) · [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183). Basis ff9f6d6e86164f468a60f99303f66fe97295f87e (#357). Registered 1.5, Mine 1, Hotshot: acht getrennte Prozesse, 30 DGSS-v7-Spielstände; 103+12+307=422 Manifest-Nutzdateien geprüft. Zwei exakte R2b-Anker und vier interne bytegleiche Startkopien, unabhängige Dekodierung aller 30 Beobachtungen und manuelle Bildprüfung. Kein neuer Spiellauf, keine private Originaldatei oder Prüfsumme veröffentlicht.

![R4: Zustand, Persistenz und erlaubte Folgeinteraktionen](figures/d1-retail-environment.svg)

**Schlüssel und Tür:** ohne Schlüssel bleibt der Spieler vor der roten Tür, RED ACCESS DENIED. Aufnahme: Spielerflag 0→4, Schlüsselobjekt 1→0, Punkte unverändert 1.300; beide Werte nach Laden erhalten. Separater Anflug mit Schlüssel und einem Leben (berichteter Respawn, aber kein dazu byteverknüpfter Todesübergang): Tür 30/201 öffnet sich auf Schuss, schließt selbsttätig, beide Wandflächen vor/nach gleich, Flags 16/Zustand 0, kein aktiver Türeintrag. Exakter Neustart mit geschlossenem Zustand; erneutes Öffnen, während des Schließens Schuss, sichtbare Verengung und Wiederöffnung, Passage bis Segment 39. Danach Flags 18/Zustand 2 auf beiden Flächen, ein aktiver Eintrag mit einem Teil und Zeit 186.579 raw ≈2,85 s (Wartezeit im Endspielstand, nicht Umkehrzeitpunkt). [WALL.C:420–476](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L420-L476); [STATE.C:708–733](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L708-L733). Kein Laden einer sich bewegenden Tür in diesem Versuch.

**Gitter:** an beiden Seiten (208/209) Trefferpunkte 100→60→10 und Zerstörungsbit 0→0→1. Die positiven Resttrefferpunkte sind kein Fehler: [WALL.C:375–415](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L375-L415) zerstört unterhalb der Animationsschwelle, [WALL.C:340–355](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L340-L355) setzt beide Flags. Tatsächlicher Rückflug nach Laden ohne erneuten Schuss, Segmente 213→208→111→112, Flag 1 und 10 HP erhalten. Damit ist Zerstörung ein eigener logischer Zustand, nicht aus HP=0 ableitbar.

**Geiseln:** 400→1.400→2.400 Punkte, 0→1→2 Passagiere, gleichzeitig 2→1→0 lebende Geiselobjekte. Zweite Geisel mit gleicher beobachteter Objektidentität nach Laden noch vorhanden; fortgesetzte und neu geladene Zweige beide Segment 215, 2.400 Punkte, zwei Passagiere und zwei Leben, kein Geiselobjekt mehr. Identische berichtete Steuerbefehle sind keine identischen Frames/Koordinaten. Separater Rückweg mit einer Geisel behält 1.400 Punkte. Kampagnenzähler geretteter Geiseln noch 0, da kein Ausgang; [COLLIDE.C:1364–1377](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1364-L1377) und [HOSTAGE.C:340–357](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/HOSTAGE.C#L340-L357). Für DIFF: aufgenommene Objekte logisch entfernen, Spielerbesitz und Bilanz gemeinsam wiederherstellen, nicht die ursprünglichen Pickup-Ereignisse erneut auslösen; Wandzustand, Rest-HP, aktive Phase/Zeit und sichtbares Bild separat berücksichtigen.

[Prüfer](../../modern/tools/verify_d1_retail_environment.py), Python 3.12.16: 30 Spielstände mit beidseitigen Wand-/Seitenreferenzen und lebenden Objektidentitäten, sechs Startverknüpfungen, Eingabefolge und acht Negativkontrollen PASS. Keine neuen historischen Bug-Issues (symmetrischer Positivfall; bestehende Fehlerfälle nicht widerlegt), kein Win64-Implementierungsnachweis. R4 im vorgesehenen stabilen Kernbereich abgeschlossen; Fabrik optional und nicht geprüft, aktive Wandphase und Todesübergang mit Schlüssel getrennt. Nächster Schritt: ergänzende H/T-Fälle zur Geiselgutschrift nach Wiederherstellung und Respawn, danach noch instrumentierte Ausrichtung und offene Vergleichsbereiche.

### H/T – Geiselgutschrift nach gewöhnlichem Tod und Wiederherstellung (PR #359, 31.12.2026)

[PR #359](https://github.com/ixylon88/DescentMaster-Revival/pull/359) · [Detaildokument](../file-formats/D1_RETAIL_HOSTAGE_SETTLEMENT.md) · [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#233](https://github.com/ixylon88/Descent-Win64/issues/233). DMR-Basis c4dd079469c161a986387f7aed0def9abde68bff (#358). Registered 1.5, Mine 1→2, H Hotshot und T Trainee; fünf berichtete Prozesse, 52 H/T-Spielstände plus früherer Kollateral-C, 307+28=335 Manifest-Nutzdateien, vier byteexakte Startverknüpfungen, vier tatsächliche Bonusbilder manuell abgelesen. H startet den Anflug aus R2a-Kollateral A/R; Anflug/shoot ist H/A-Start, H/A C bzw. T/A C sind die exakten Startbytes in B. Keine neuen Flüge, keine Behauptung identischer Takte, keine privaten Dateien veröffentlicht.

![H/T: Geiselobjekte, Passagiere, erfolgreicher Ausgang und Kampagnenbilanz](figures/d1-retail-hostage-settlement.svg)

**T – Tod und spätere Rettung:** Schlüssel bei 500 Punkten erworben (Flag 4, Weltobjekt entfernt). Beobachteter Tod bei intaktem Reaktor, danach Leben 3→2, Punkte 500 und zwei Abschüsse unverändert, Schlüssel weiterhin gesetzt; Schilde/Energie 100, sieben Concussion, beide Geiseln weiterhin in der Mine. Zeitdifferenz je Spielstatistikuhr 955.673 raw ≈14,58 s. Der vorhandene gewöhnliche Respawn-Prüfer bestätigt die Feldprojektion. Keine Geisel war beim Tod an Bord. Danach 900→1.900→2.900 Punkte, 0→1→2 Passagiere, 2→1→0 Geiselobjekte; Kampagnenzähler geretteter Geiseln bleibt 0. Erst nach Reaktorzerstörung (C: 8.200 Punkte, zwei Leben, fünf Abschüsse) wird für B geladen. Beide A/B-Ausgänge: Geiselbonus 1.000, Alle-gerettet-Bonus 2.000, Schild 540, Energie 490, Skill 0; Summe 4.030, Eintritt Mine 2 12.230. In beiden N: gerettet 2, an Bord 0, Schlüssel zurückgesetzt, lokale Abschüsse 0, Gesamtabschüsse 5, Leben 2; 64/103 Roboter und 2/4 Geiseln lokal/gesamt. [GAMESEQ.C:580–607](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L580-L607), [1147–1153](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1147-L1153), [537–566](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L537-L566). Positiver Laufzeitnachweis der getrennten Gutschriften von Aufnahme, erfolgreichem Ausgang und lokalem Reset.

**H – Hotshot-Kontrolle:** Kollateral-C 1.200 Punkte/5 Abschüsse/zwei Leben, früherer A/R 1.400/6/ein Leben, exakte Verknüpfung. Separater Anflug liefert 1.700/7, C nach Reaktor 7.200/8. A/B je Schild 240, Energie 1.245, Geiseln 0, Skill 3.600, Alle-gerettet-Zeile fehlt; Summe 5.085, Eintritt Mine 2 12.285, ein Leben, acht Abschüsse, 0 gerettet. Kein neuer Nachweis der genauen Ursache des früheren Kollateralschadens, kein kontrollierter Schwierigkeitsvergleich.

**Wichtig: letzte Speicheraufnahme ist nicht zwingend Bonuszeitpunkt.** [GAMESEQ.C:1059–1094](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1094): für Schwierigkeit d ist Skillbonus bei d≤1 exakt 0, ansonsten im geprüften positiven Bereich auf Hunderter abgerundeter Wert (Score−Eintritt)(d−1)/2. Schildbonus b=10(d+1)·floor(S/q), q=65.536. H: letzte X-Schilde ≈9,2972 und 8,8773, Bonus impliziert floor=8. T: ≈57,4796 und 55,4767, Bonus impliziert floor=54. Der endgültige Rohwert liegt im Intervall [q·floor, q·(floor+1)−1]. Die Schilddifferenz ist nur als Intervall belegbar; keine exakte Schadensquelle oder Zeit behauptet. Alle Werte bleiben unter 100, daher ist die neue Schilde-Untergrenze unabhängig vom unbekannten Rest. Andere Bonuszeilen aus X/Quelle nachgerechnet und Bilanz aus N verifiziert. Die vier Zeitlücken vor Übergang sind kein isolierter Endlevelzeitmesser. Der bisherige Prüfer für d≥2 wurde um den historischen Skill-Gate erweitert, nicht das Spiel geändert.

[Prüfer](../../modern/tools/verify_d1_retail_hostage_settlement.py), Python 3.12.16: 52 H/T-Snapshots plus früherer C, vier exakte Links, vier Intervall-Abrechnungen, Trainee-Respawn, zehn Negativkontrollen und drei Skill-Gate-Kontrollen PASS; Normalübergang-, R2b- und Respawn-Selbsttests PASS. Für DIFF: Weltobjektentfernung, Passagiere, bereits gutgeschriebene Aufnahmepunkte, Kampagnenzähler und erst beim Ausgang fällige Bonusabrechnung getrennt halten. Laden eines Zustands mit zerstörtem Reaktor und zwei Passagieren darf keinen Credit vorwegnehmen und keine erneute Aufnahme auslösen. Keine neuen historischen Bug-Issues; positiver Geiselverlust-beim-Tod-Fall, ruhiger Hotshot-Respawn mit späterer positiver Geiselgutschrift, Secret-Route und instrumentierte Ausrichtung bleiben getrennt. Nächster Schritt: den inzwischen bereitgestellten I1-Replay auf Referenzausrichtung und Nichtbeeinflussung prüfen.

### I1-Replay – reproduzierbarer Entscheidungsrand, aber noch keine native Ausrichtung (PR #360, 31.12.2026)

[PR #360](https://github.com/ixylon88/DescentMaster-Revival/pull/360) · [Detailbefund und Reproduktion](../file-formats/D1_I1_REPLAY_ALIGNMENT.md) · [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) · [DOS #50](https://github.com/ixylon88/Descent/issues/50) · [Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178). Basis 76955605090f6586ec4b30dbdf9b0364d740d816 (#359). Vier weitere getrennte echte DOS/4G-Flüge, insgesamt vier Referenz- und vier Witness-Prozesse. Byteidentischer gemeinsamer Startsave, sieben externe Eingabeidentitäten je Prozess laut Manifest, gleiches Konfigurationsfile, 12 deklarierte Host-Bediengruppen (altes interaktives Transcript, neue Eingabe-JSONs und gepinnter Win64-Runner 38ea24edbaeae6877a8ee305f0470ee55dffa915 stimmen normalisiert überein). Host-Wartezeit ist nicht native Frame-Zuordnung; Referenz hat keine innere KI-Beobachtung. Alle neuen Flüge normal beendet; private Kontaktübersicht unabhängig betrachtet.

![Zwei gleiche Witness-Spuren, aber verschiedene spätere Zustände](figures/d1-i1-replay-alignment.svg)

Vier vollständige 19-Record-Spuren: gleiche Auswahl Frame 11, Roboter 8/8, Spieler 0/0, located=1, Startsegment 16, Radius Q/4, Flags 3, genau ein FVI-Pass HIT_WALL, Segment 8 unqualifiziert, Caller 0/Maske 1 ohne dot/FOV. Ursprüngliches wit1 und Replay wit2 sind sogar byteidentisch. Nur Record 2 (GameTime-Spanne 3 raw, FrameTime-Spanne 1 raw), Record 9 (Ziel-y-Spanne 2 raw) variieren zwischen den vier Spuren; sonst alle 17 Records identisch. 3/65536 s ≈45,8 µs *Simulationszeit*, kein Overhead. Trotzdem später −4723 raw Zeit (≈−72,07 ms), −843 raw Schild (≈−0,01286 HP) zwischen genau diesen beiden Läufen. Referenz-Endzeitspanne 2999 raw (≈45,76 ms), Witness 6872 raw (≈104,86 ms). Paarweise Witness−Referenz −1049, −5053, +3076, −5110 raw, also wechselndes Vorzeichen: weder Störung noch Rückwirkungsfreiheit nachgewiesen. Acht Endstände Segment 12, 3 Leben, Score/Kills 0, Energie 6.389.760, intakter Reaktor; 66 erhaltene Identitäten (39 Roboter, 24 Powerups, 2 Geiseln, 1 Reaktor). Nicht-Fireball-Projektionen (Slot/Signatur/Typ/ID/Segment/Flags) übereinstimmend; sieben Endstände je ein Fireball, Replay wit2 zwei, einer mit Löschflag. Keine vollständige Zustandsidentität und kein neuer Fehler.

**Bauprovenienz:** [Experimentvergleich](https://github.com/ixylon88/Descent/compare/c0657e644498c5885f1079c2cbc84ac1bd9c4e89...01ef2ff74fb410b65e70b702272f0219043c19e6) genau ein Commit, nur Dokumentation, Auswertung und Tests. Beide finalen EXE-Prüfsummen laut Bericht unverändert; nach Normierung auf relative Linknamen 83 gleiche Namen, aber 82 unterschiedliche Zwischenartefakt-Prüfsummen, eine gleich. Kein Zugriff auf eigentliche Binär-/Zwischenartefaktbytes, keine Erklärung für diese Differenz behauptet; bestehendes Issue #50 statt neuem Bug.

[Prüfer](../../modern/tools/verify_d1_i1_replay.py), Python 3.12.16, 63+48 Manifest-Einträge, neun Dual-Decoder-Prüfungen (fünf künstliche I0- und vier reale I1-Spuren), acht Endzustände plus Start, sechs Negativkontrollen PASS. Keine privaten Rohdaten/Images/Namen im Repo. Für den Port und DIFF: reproduzierbarer lokaler Entscheider allein reicht nicht zur vollständigen Zustandsidentität. Nächster Schritt I2 falls geliefert, als eigener explorativer Beobachter; native Eingabeverarbeitung und Zeit-/Frame-Alignment mit A/A- und gemeinsamem Diagnose-Off/On-Vergleich bleiben eigenständige Voraussetzung für eine Aussage über Rückwirkungsfreiheit.

### Kontrollierte I1-Zeitabweichung und I2 – tatsächliche Wiederherstellungsverbraucher (PR #361, 31.12.2026)

[PR #361](https://github.com/ixylon88/DescentMaster-Revival/pull/361) · [Detailbefund, Quellen und Reproduktion](../file-formats/D1_CONTROLLED_CLOCKS_AND_RESTORE.md) · [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [DOS #50](https://github.com/ixylon88/Descent/issues/50), [Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178), [#177](https://github.com/ixylon88/Descent-Win64/issues/177). Basis 23ea1bdc9a87b171601710df89de95e478ff1988 (#360). Zwei private Pakete, I1/I2 8×3 und Timing 12×3 Prozessaufnahmen (Rollen überlappen, keine 60 unabhängigen Messungen eines Effekts). I0-Berichte exakt identisch mit I1-Replay; gleiches Seed, Startidentitäten laut Manifest. Win64-Werkzeuge 44d638ab6d457beef34e65719570ccefd025d6dc, Node 24.24.0, emulators 8.5.3, feste 32000 Zyklen, virtuelle Uhr 8 Backend-Uhrlesungen/ms. Zwei beobachtete Wiederholungen und ein Blindlauf ohne externen Speicherleser je Rolle: alle gemeinsamen exportierten Bytes gleich, auch Bilder, Saves und Spuren. Blind lässt den inneren DOS-Witness aktiv. Frühere Projektion nach Entfernung der zusätzlichen Felder und Zusammenfassung unveränderter Zeilen exakt wiedergewonnen. Keine Messung realer Laufzeit und keine allgemeine Rückwirkungsfreiheit.

![Kontrollierte Zeitabweichung und tatsächlicher Schussverbraucher](figures/d1-controlled-clocks.svg)

**I1:** [GAME.C:1254–1297](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1254-L1297) mit Q=65536, turbo aus: dt = max(436,min(raw,13107)). Name allein: identische Messungen. Link allein: erste raw-Abweichung Frame 1 (13676 vs 13675, gleicher gekappter Schritt 13107), erste angewandte Abweichung Frame 2; FVI-Modulersatz erstmals Frame 2 in allen vier Paarungen, AI-Modulersatz Frame 12. Game-/Exportmodul ändert in vier Paaren keine beobachteten Zustände. 12 Varianten inkl. acht Modulteilmengen; Eingaben in den ersten 12 beobachteten Fortschritten neutral. Baseline/Witness Frame 2 +5 raw; Frame 11 +22 raw (≈335,7 µs Simulationszeit), später +167 raw (≈2,548 ms), Schild −36 raw. Selektorpaar gleicher Größe/Map, laut Bericht zwei Byteunterschiede 7→8: Pickup 7 vs Roboter 8. Sämtliche externen Samples durch Frame 11 identisch, vier IDLE-Spuren ohne Records, armed/wit 19 gleiche Datenrecords inkl. Footer, nur Selektorheader verschieden. Frame 12 dt 2797 vs 2806, +9 raw (≈137 µs). Auto-/explizite Selektion erstmals Frame 21 verschieden. Kein Nachweis einzelner Instruktionskosten, echte Binär-/Zwischenartefakte hier nicht vorhanden. Referenz native Ausrichtung weiterhin fehlgeschlagen, isoliertes Selektorpaar vor Rand qualifiziert.

**Neuer Fehler – DOS #127 / Win64 #284:** Alle vier Game-Modulpaarungen gleiche externe Samples; bei drei ansonsten exakt gleichen Saves ausschließlich je ein Byte am Dateioffset 24, 24, 25 nach dem gemeinsamen NUL im Titel [8,28), vierte Paarung byteidentisch. [STATE.C:384, 569, 620](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L567-L620) strcpy in nicht initialisiertes lokales Array, anschließendes Schreiben von 20 Bytes. Kein Spielzustandsfehler und keine nachgewiesene Offenlegung konkreter Daten; nichtkanonische Serialisierung. [DOS #127](https://github.com/ixylon88/Descent/issues/127) gezielt patch15a, [Win64 #284](https://github.com/ixylon88/Descent-Win64/issues/284) präventives Audit zum logischen DIFF #177. Keine stille Normalisierung unbekannter DGSS-Felder im Editor.

**I2:** Bytegenauer Link zum R2b-Ankunftssave A/N.SG4 und separatem Mine02-AB C.SG4. Alle I2-Läufe ausschließlich Referenzbinär. Eingang 12075/12075 Score, 2 Leben, Abschüsse 0/7, anfängliche Roboter 64/103. Erstes Schusspaar mit Identität/Elternbezug/Geburtszeit belegt. Save bei T=4.342.677, nächste Frist A=T+Q/4=4.359.061. A Abbruch, B Save mit Weiterlauf, beide gleiche Historie bis auf eine zusätzliche Renderpublication in B (23→24) bei stehendem GameTime. C kalter B-Restore, D warmer B-Restore über späteren Spielzustand. [STATE.C:1037–1043](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1037-L1043) setzt Next/Last auf T zurück. Alle vier aufgelösten Presses noch vor alter Frist (Rest 10309/10305/3277/84 raw). A/B keine neuen Bolts oder Energieänderung, C/D je zwei neue Bolts mit Geburtszeit des Presses, −32768 raw Energie. Alle vier später gleiche nächste Frist! Bestätigung des bereits dokumentierten Reset-Vertrags (kein neuer eigenständiger Fehler); für DIFF sind unabhängige ausstehende Fristen und geordneter Verbraucher entscheidend. D/F zeigen zwischendurch restaurierte Uhr, aber noch Null-Scores; keine Behauptung, ein Spielverbraucher arbeite mit diesen transienten Daten (bestehendes RST-09/DOS #120 getrennt). Warm erste Weiterrechnung in ausgehendem Frame mit ausgehendem dt.

**E/F:** später Mine-2-Save mit Entry 11530, Score 20530, Abschüssen 16/24; erste Schritte kalt/warm 12791/2870. Erster lokaler und Gesamtuhrfortschritt entsprechend dt. Nach letztem Leben DHS-Datei 20530, Minen 1→2, Skill 2, Killrate floor(100·24/103)=23%, Geiselrate 0%, Sekunden 248/249 (SCORES.C:409–428). Kein Gleichsetzen von Entry und Score oder von Kill-Nennern mit verbleibenden Gegnern; terminale Zeit verschieden.

[Prüfer](../../modern/tools/verify_d1_controlled_clocks.py), Python 3.12.16: 471+300 neue Manifest-Payloads plus 48+12+11 frühere; 2352 aus tatsächlichen Samples abgeleitete Advance-Zeilen, sechs Dualdecoder (vier IDLE, zwei vollständig), vier I1-Endstände, zwei bytegenaue Retail-Anker, vier Schussverbraucher, zwei Highscore-Einträge, fünf Negativkontrollen und künstlicher Titel-Positivfall PASS. Beide gepinnten Win64-Offlineprüfer ebenfalls PASS. Keine Binärdatei neu gebaut/ausgeführt, keine privaten Rohdaten veröffentlicht. Nächster Schritt I3: gezielte Phasen-/Identitätsprojektion, Renderpublikation und KI-Verbrauch mit getrennten Raw-/Frame-Zeiten und blindem Kontrolllauf; native Divergenz transparent behalten.

### 31.12.2026 – I3: Sicht, Laserwarnung, Kontakt, Pfad, Tarnung und Bewegungs-Restore

[PR #362](https://github.com/ixylon88/DescentMaster-Revival/pull/362) – [technische Details und Quellen](../file-formats/D1_I3_EXTERNAL_OBSERVATIONS.md), [Prüfer](../../modern/tools/verify_d1_i3_observations.py). Zwei private Pakete (Win64 #285/#286 an exakten Producer-Pins), 13 Routen mit je zwei identischen extern beobachteten und einem Blindlauf, 488 Manifest-Payloads plus frühere I1-Timing-Referenz. Keine Gaständerung durch den Beobachter, keine privaten Spieldaten im Repo. Gleiche virtuelle Wartegrenzen bedeuten nicht gleiche native Schritte.

![I3: Sichtzustand, Laserwarnung, Pfad und Restore der Bewegung](figures/d1-i3-external-observations.svg)

**Sicht und Schuss:** Roboter Slot/Signatur 8/8 – Sichtzustand 2 Frame 69, Chase 70, erste Bewegung 71. Drei Schussvarianten bis vor den jeweiligen Press exakt zur Turn-Kontrolle gleich. Kamera-Koordinaten als Skalarprodukte der relativen Position mit Sichtachsen in raw Q16: Objektwarnung bei positiver Tiefe und absolutem x,y kleiner 4Q, ohne Division durch z ([OBJECT.C:742–760](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L742-L760)). Liste enthält den Roboter in allen Fällen; wide keine Warnung/kein Schaden, early Warnung plus spätere Geschwindigkeitsänderung ohne Schaden, shot Warnung und 10 Schilde Verlust. Identität des letzten Bolts inklusive Geburtszeit; nach seinem Verschwinden Warnslot -1. Keine Gleichsetzung von Renderliste, tatsächlicher Pixelsichtbarkeit, Warnung, ausgeführtem Ausweichzweig oder Kollision ([AI.C:1618–1666](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1618-L1666)).

**Kontakt und Pfad:** Bump/coast zunächst 5 Advances gleich, bend/straight 48. Drei Kontakte: gekoppelte nichttödliche Schildverluste, Awareness-Ereignis Typ 3 am Piloten und Aktualisierung aller acht Tarnschätzungen. Bei Massen 4Q und 1,5Q folgt aus F/4 beim Schiff und halbem Roboterschaden ein Verhältnis von etwa 16/3 (alle drei Paare innerhalb acht raw Schildwerten; [COLLIDE.C:521–641](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L521-L641)). Bend beobachtet aktive Allokation 8, sieben Punkte, Cursor 0..6, in Frame 143 neue Allokation 15 mit 13 Punkten; Chase 153. DIFF braucht aktive Pfadprojektion, Richtung, Cursor, gültige Punkte und Identität, nicht nur den Segmentindex.

**Tarnung:** Cheat-Sham-Kontrolle ohne Tarnung, getrennte aktivierte Versuche. Acht gemeinsame Schätzplätze, kein individueller Eintrag pro Roboter; nach Initialisierung gleicher Werte getrennte Aktualisierungen bei strikt größer 2Q (2 bzw. 14 Änderungen für Slot null). Ablauf bei 30Q: letzte frühere Uhr 1.966.072, aus 1.969.212, Grenze 1.966.080 raw. Keine genaue Aufrufzuordnung oder Retail-Pickup-Reproduktion.

**Neu RST-10 – Verlust der gespeicherten Schiffsgeschwindigkeit beim kalten Restore:** Identischer bewegter Save, beide zunächst restauriert. Vor dem jeweils ersten positiven Schritt bei derselben gespeicherten Uhr: Schiff kalt [0,0,0], warm [-221899,112622,923] raw; Roboter in beiden [234032,-47985,115193]. dt 13107/2690 erst danach, also keine Verwechslung mit divergierenden Flugbahnen. [GAME.C:2001–2010](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2001-L2010) fly_init beim Eintritt ins Spiel (2713) löscht neben v auch Schub, Rotationsgeschwindigkeit und Rotationsschub (letztere nur statisch belegt). [DOS #128](https://github.com/ixylon88/Descent/issues/128) gezielt patch15a, frische Spielstarts/Schiffe getrennt. [Win64 #288](https://github.com/ixylon88/Descent-Win64/issues/288) strukturell vermieden am nativen Checkpoint (vollständige Übernahme saved.ship, aktuelle Quelle 26ab3874ad54); DIFF und künftige Ladewege absichern, kein behaupteter Port-Fehler. Temporäre ungültige Objekttypen beim warmen Laden bestätigen nur Zwischenzustände, nicht ihre Nutzung (bestehendes RST-09).

**Tests:** Beide gepinnten Producer-Prüfer plus unabhängige DGSS-Projektion, 1113 + 1569 positive Advances (warm inklusive ausgehendem Flug), fünf Negativkontrollen PASS. Keine Retail-/Win64-Äquivalenz, keine ungemessene interne Verzweigung behauptet. Nächster Schritt I4 Türzustand/Sichtabfragen.

### 31.12.2026 – I4: Türen, Fabriken, Explosionen, Boss und Reaktor

[PR #363](https://github.com/ixylon88/DescentMaster-Revival/pull/363) –
[technische Details und Quellen](../file-formats/D1_I4_EXTERNAL_LIFECYCLES.md),
[unabhängiger Prüfer](../../modern/tools/verify_d1_i4_lifecycles.py).
Fünf private Pakete (Win64 #287/#289/#290/#292/#294), 42 Routen mit
je zwei beobachteten Wiederholungen und einem Blindlauf. Dasselbe
I0-Referenzprogramm (kein Retail-Executable), gepinnte Reader,
exakte frühere Spielstandsanker; Fabrik-Startpose auf Kopie verändert.

![I4: fünf beobachtete Lebenszyklen und Speichergrenzen](figures/d1-i4-external-lifecycles.svg)

**DW-01 jetzt zur Laufzeit bestätigt:** Türpaar 2/3 tritt bei 60472
raw in den Wartezustand ein, beginnt bei 329500 zu schließen.
(329500−60472)/65536 = 4,105 s statt fünf Sekunden; die drei
weiteren Übergänge beginnen ebenfalls mit Restzeit. Ursache:
[WALL.C:601–635](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L601-L635)
setzt den falschen ActiveDoors-Timer zurück. Bestehende
[DOS #44](https://github.com/ixylon88/Descent/issues/44) und
[Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182)
ergänzen, kein doppeltes Bug-Issue. Erste Schließphase kurzzeitig
nur eine Seite; Sichtbarkeit/Passage nicht mit Phasenum allein gleichsetzen.

**Speichern verändert die Welt:** Zwei Fabriken erzeugen unabhängig je
einen Roboter, Kapazität 5Q→4Q, beide Roboternenner +2, eindeutige
Creator und Signaturen trotz variierender Slots. Vor und nach
Speichern bei genau T=16426101 wechseln beide von Morph (11,1,6)
zu fertig (1,1,1); die ungespeicherte Kontrolle morphiert noch.
[STATE.C:687–708](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L687-L708)
vollendet Morphs absichtlich im laufenden Spiel. Auch ein Boss-Helfer
wird so fertiggestellt. Logischer DIFF muss Identität, Morph-Kontext und
Fortschritt erhalten, ohne Speicherung als Spielaktion.

**Verzögerte Explosion:** +200 Punkte und Kill-Zähler +1 genau einmal,
anschließend ausstehende Zufallsentscheidung. Kalt/warm vor Zerfall
gespeichert: zusätzliche Energie (Signatur 135), durchgehende und
später gespeicherte Routen ohne diese Energie. Keine zweite Tötung.
[FIREBALL.C:1046–1132](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1046-L1132).
Historischer RNG-Zustand fehlt im Save; kein isolierter Seed-/Draw-Nachweis.
DIFF braucht ausstehende Entscheidungen und deren Zufallsstrom.

**Boss:** Insane, Teleport 8Q, Tarnintervall 10Q, Dauer 7Q, Gate 3Q.
Strikte mittlere Tarnphase, eigener Gate-Retry: Rücksetzung auf
T−3/4 Intervall, Rest 1/4 Intervall. Auch 44→44 kann ein Teleport sein.
Zwei Todeskanten um 6Q (389293→395201 und 390816→396152),
Countdown 30→29, kein zweiter Boss-Score. Native Validierung fand
separat [Win64 #291](https://github.com/ixylon88/Descent-Win64/issues/291)
(veraltete Tarnfrist während Todesrolle), behoben durch
[#293](https://github.com/ixylon88/Descent-Win64/pull/293); kein DOS-Fehler.

**Reaktor:** +5000 Punkte einmal, selbst ohne zusätzliche Schüsse bei
bereits fliegenden Bolts. Raw RealFrameTime für Stationsuhr, begrenztes
FrameTime für Tür, Schussfrist, GameTime. Beispiel erster Schritt:
15537 vs 13107, Station 30783→46320, Tür 25679→38786. Sechs
abweichende Countdown-Schritte. Nichtautomatische Exit-Tür: finale
Passageflaggen gesetzt, phase Opening bleibt bei entferntem Aktiv-Eintrag,
keine schädliche Nutzung belegt. Countdown 50−5·Skill−floor(timer/Q).

**Prüfungen:** 1635 Manifest-Payloads, 126 Captures, 60 DGSS-Anker
(42 Start, 8 Rewind, 10 neue Saves), 3572 positive Schritte, sechs
Negativkontrollen und alle fünf gepinnten Producer-Offlineprüfer PASS.
Keine neue Ausführung des Gastes oder nativen C++-Programms in diesem
Review; native Producerresultate getrennt dokumentiert. Keine private
Rohdatei im Repo, keine vollständige I4-/Retail-/Win64-Gleichheit
behauptet. Bestehende Audits #176/#177/#182/#183 sind relevant;
weitere FVI-Verbraucher und I5/I6 bleiben getrennte Aufgaben.

### 31.12.2026 – I5: verschachtelte Sichtabfragen, Bewegungsversuche und Trigger

[PR #364](https://github.com/ixylon88/DescentMaster-Revival/pull/364) –
[technische Details und Quellen](../file-formats/D1_I5_NESTED_OBSERVATIONS.md),
[unabhängiger Prüfer](../../modern/tools/verify_d1_i5_observations.py).
Zwei private Pakete (Win64 #295/#296), jeweils sechs Routen mit zwei
beobachteten Wiederholungen und Blindkontrolle. Prozesslokale
Normal-Core-Beobachtung an Instruktionsgrenzen, unveränderte I0-Gastdatei,
keine Retail-/Windows-Gleichsetzung. 405 gemeinsame frühere Dateien
bytegleich, 125 Win64-Git-Blobs geprüft. Beobachtungs- und Entscheidungsebene
getrennt; keine Zeitäquivalenz für andere Geschwindigkeiten.

![I5: endlicher Kugelschnitt, Feldherkunft und tatsächlicher Bewegungspfad](figures/d1-i5-nested-observations.svg)

**FVI-04, falsche Wandzuordnung:** 1414 KI-Sichtabfragen, 3132 Visits,
maximale Tiefe 5, 992 zusätzliche Stackbytes je Kind in dieser
Binärdatei, sechs Geschwisterfälle. 30 verworfene Kindtreffer, 18
inkonsistente Wandfelder (2 cloak/16 sham). Beispiel cloak-32:
45,268 Einheiten zur wirklichen Wand 19/1, verworfene Wand 16/3
85,036 Einheiten entfernt. Der nähere Punkt bleibt, aber die zuletzt
geschriebene Seite wird publiziert. [FVI.C:1166–1212](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1166-L1212),
[DOS #36](https://github.com/ixylon88/Descent/issues/36), Win64
strukturell vermieden (ganzes Trefferobjekt übernommen).
Keine abweichende Sichtentscheidung in diesen Fällen. 304 Tarnabfragen
mit vom echten Piloten abweichendem Ziel, 889 Sicht 0, 525 Sicht 2,
Zwischenwert 1 nur synthetisch; sechs Sonderkantenfälle ohne
qualifizierte Punktfelder.

**FVI-02, geometrisch zu früher Kontakt:** bump Frame 29, Versuch 0,
Roboterslot/Signatur 8/8. Länge 1,890154; erster Wurzelschnitt auf
unendlicher Gerade 2,055499, also 0,165345 Einheiten jenseits des
Endpunkts. Bei u=b−a, w=c−a, L=u·u, t=u·w, D=t²−L(w·w−r²)
gilt exakt ganzzahlig 0 < D < (t−L)² und t>L>0; Eintrittsparameter
(t−sqrt(D))/L > 1. Trotzdem liefert DOS Distanz 1 raw und den
Startpunkt als Objekttreffer [FVI.C:682–720](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L682-L720).
[DOS #35](https://github.com/ixylon88/Descent/issues/35) jetzt tatsächlich
in Spielerbewegung nachgewiesen. Win64 übernimmt diese historische
Regel ausdrücklich, nicht strukturell vermieden; lokale native
Reproduktion inklusive künstlichem Fall. Keine isolierte Messung der
nachfolgenden Schadensreaktion.

**FVI-07, Pfadkopie:** Vier erreichte falsche Kopierbedingungen
i=1, Kindlänge=1, ii=0. Bend Frame 38 Versuch 1: betrachtet [15,24],
rohe Liste [15], Wrapper ergänzt das tatsächliche Endsegment 24.
[FVI.C:1177–1207](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1177-L1207),
[DOS #49](https://github.com/ixylon88/Descent/issues/49): Auslassung
belegt, kein Überlesen beobachtet. Win64 begrenzt Kopie strukturell
auf gültige Kindliste, behält die falsche Eintrittsbedingung aus
Kompatibilitätsgründen. [Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178)
verknüpft alle drei Fälle getrennt.

**Verbraucher:** Betrachtete und publizierte Liste unterscheiden
sich in 182/826 Sweeps. 725 Bewegungen, 101 Wiederholungen, 33 Rollbacks,
18 tatsächliche Raumwechsel. Fabrikroute Frame 37, T=16381192:
320→319 Seite 5, Trigger 0, beide Fabriken 213/214 in Reihenfolge,
jeweils Aktivierung und Restquote 3→2. Idle besucht bei Suche den
Nachbarn ohne Trigger. [OBJECT.C:2007–2023](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2007-L2023).
DIFF #177 muss nach abgeschlossenem Tick Zustand und Effekte erhalten,
nicht Suchpfade als echte Traversierung oder Trigger erneut verwenden.

**Tests:** 479 Manifest-Payloads, 36 Captures, 18 DGSS-Projektionen,
1193 positive Schritte; drei neue Negativkontrollen, beide gepinnten
Offlineprüfer, 32 Archiv-Negativkontrollen und zehn Unit-Tests PASS.
GCC 14.2.0, C++17 lokal kompiliert: strikter Sichtvergleich meldet
absichtlich Exit 1 (1404 Strahlen, 3371 Kugeltests; 18 Wand- und zwei
gemeinsame Raumzuordnungen, null Sicht-/Punkt-/Kugelabweichungen).
Separater Herkunftstest Exit 0. Spieler Exit 0: 826 Sweeps, 338
Kugelabstände, 721 vollständige Bewegungen ohne Objekttreffer,
18 Raumwechsel, zwei Fabrikcallbacks, keine Abweichung in
verglichenen Feldern. 19 native synthetische Negativkontrollen PASS.
Keine neue Gast-/Windows-Ausführung, keine Vollabdeckung weiterer
FVI-Clients, Radius-null-Wiederholung, Überlauf oder Folgephasen.

### 01.01.2027 – I6: Zeitgrenzen, Objektkapazität, Ressourcen, Sound und Zufall

[PR #365](https://github.com/ixylon88/DescentMaster-Revival/pull/365) ·
[technische Details, Quellen und Reproduktion](../file-formats/D1_I6_BOUNDARY_COMPARISONS.md) ·
[unabhängiger Prüfer](../../modern/tools/verify_d1_i6_boundaries.py) ·
[Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
Zehn private Pakete aus [Win64 #297–306](https://github.com/ixylon88/Descent-Win64/blob/4b028a1043459f6028e64f5a22d1a9e62a171fb8/docs/dos-comparisons.md),
festes historisches Quellobjekt f6fb1c30a06725b403dfa7db4b251ecea1c3efc1;
I0-Build aus 01ef2ff74fb410b65e70b702272f0219043c19e6, nicht Retail.
118 Routen, davon 90 paarweise (je zwei Retail, zwei I0 beobachtet
und ein I0 blind); Sound/RNG je zweimal beobachtetes und einmal blindes
Retail. 264 Retail- und 270 I0-Prozesse = 534 archivierte Ausführungen;
keine neue Gastausführung. Innerhalb derselben Route/Engine sind
gemeinsame Blind-/Messausgaben bytegleich, nicht zwischen den Engines.

![I6: absolute und relative Zeit, negative Trümmerquote und fortlaufender Zufallszustand](figures/d1-i6-boundaries.svg)

**Clock und Boss:** Q=65536, B=2³¹. B/Q = 32768 s = 9 h 6 min 8 s
ab Null; bereits T+d kann vor T überlaufen. Beobachtete Maschinenwerte
signed32(x)=((x+B) mod 2³²)−B, keine definierte C-Überlaufarithmetik.
Ein kurzer Primärimpuls ergibt in beiden DOS-Binärdateien 2 / 40 / 2
Bolts und 99,5 / 0 / 99,5 Energie (gewöhnlich / Grenze / kalter
negativer Idle-Save); Fackeln 1 / 2 / 1. Kein Absturz beobachtet.
Mine 27: vor der Grenze vorzeitige Enttarnung; an der Grenze Rücksetzen
der Sprung-/Gate-Uhren auf −B. Bei unveränderter relativer Todeszeit:
Countdown bereits bei Alter 389293 statt erst nach 393216 raw
(5,940 s vs 6 s), oder nach negativer Wiederherstellung noch nicht
bei 465608 raw = 7,105 s in Retail; keine Aussage über ewigen Stillstand.
Nur I0 offenbart die einzelnen Sprünge, Gates und Ablaufaufrufe.
[DOS #29](https://github.com/ixylon88/Descent/issues/29) und
[Win64 #175](https://github.com/ixylon88/Descent-Win64/issues/175)
erhalten die qualifizierte Laufzeitevidenz. Win64 ab 0.0.112 breite
Zeitstempel; native Producer-Proben qualifizieren diese Verbraucher,
historische Importpolitik und echter Langzeitlauf bleiben ausstehend.

**Relativzeiten:** Türöffnung, Warten, Schließen und sechs kalte
Aktivzustände pro DOS-Engine beenden den Zyklus auch bei negativem
GameTime. 1782 I0-Zustände, sechs Grenzübergänge; Warten zählt nach wie
vor die Öffnungszeit mit (DW-01,
[DOS #44](https://github.com/ixylon88/Descent/issues/44),
[Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182)).
Reaktor +5000 genau einmal bei −B; nach Restore 39 s, beide Exit-Flächen
passierbar. Station benutzt echte Dauer, Türen die begrenzte Simulation.
Detonation: bei Weißwert 64 lebendig, 65 Tod, beobachtet in I0, beide
DOS-Binärdateien in fünf beschleunigten Routen Verlust genau eines
Lebens, 3400 Skillbonus, Mine 2 mit 10200 Punkten, 100/100. Altes
Sekundenfeld −4 ist ohne Zerstörungsflag kein aktiver neuer Countdown.

**Objekte:** 348/349/350 belegte Records → 2/1/0 I0-Zuteilungen,
auch beim Fehlschlag 0,5 Energie in beiden DOS-Binärdateien. Gleicher
erster Save, danach I0-Freiliste 30,20 fortgesetzt vs 20,30 kalt,
Signaturen ebenfalls verschieden. Leerer Typ 255 bleibt leer trotz
alter Waffenbytes. Retained identity ≠ belegter Platz ≠ Freigabereihenfolge.
OBJ-01: 331 Belegungen, DBFL entfernt D, LFBD entfernt L,
PDFL entfernt nichts (P=geschützter Feuerball); bei vier Überschuss
DB/F/L vs LFBD. Die verkleinerte Defizitgrenze beschneidet den Scan.
[DOS #70](https://github.com/ixylon88/Descent/issues/70),
[Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183).
OBJ-02: bei 15 gespeicherten Trümmern wird I0-Quote 0, nach Entfernen
−8,−12,−14,−15. Retail bestätigt Objektgruppen, nicht den internen
Zähler. Neuerzeugung bei negativer Quote noch nicht gemessen.
[DOS #65](https://github.com/ixylon88/Descent/issues/65),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177);
Win64 strukturell vermieden in Memory, Disk-Roundtrip offen.
Synthetische stationäre Records sind keine Häufigkeitsaussage zur Kampagne.

**Ressourcen und Ton:** I0 904 logische Bitmap-IDs in beiden Modi,
904 vs 587 Bilder, 1341630 vs 876750 Cachebytes (464880 bzw. 34,65 %
Ersparnis). Aktueller Startmodus bestimmt die Rekonstruktion. 317
Aliase, 54 veränderte 64×64-Masken, 18 in Texturtabelle. Producer:
202/526 Flächen-/Framekombinationen unterscheiden die Lochmaske,
324 Löcher an Segment 91 Seite 5 Clip 3 Frame 1 vom Substitut
geschlossen. Noch kein Schusstest, daher [#184](https://github.com/ixylon88/Descent-Win64/issues/184)
und [#178](https://github.com/ixylon88/Descent-Win64/issues/178)
als Audit, kein neuer Kollisionsbug. Retail Host-Mixer (keine Musik):
Default/full Effekte 13/23, low beide 16, kaltes Laden fliegender
Waffen führt zur Türöffnung und neuem Cue 142, muted still, kein
erneuter Schuss. Producer-Ähnlichkeit mindestens 0,996233,
hier nur Manifest-, Signalumfangs- und Wiederholungsnachweis,
kein erneuter Vergleich gegen Roh-PIG. [DOS #4](https://github.com/ixylon88/Descent/issues/4)
bleibt vorläufige redundante Soundtabellen-Frage.

**Zufall:** Retail-Instruktionsbeobachtung (kein zusätzlicher I0-Lauf):
15945 aufeinanderfolgende Draws je beobachteter Serie, keine
Neuaussaat seit Prozessstart. s'=(1103515245·s+12345) mod 2³²,
r=(s>>16)&32767; Fackel-Lebensdauer 5Q+4(r−16384). Bei gleicher
Ausgangsdatei fünf gespeicherte Fackeln, vier Anfangslebensdauern
341504 / 322472 / 389324 / 374276 raw. Draw 1805 kann Palette
oder Laser versorgen; selbst zusätzliches Nichtstun ändert das
Ergebnis. Uhr/Energie werden zurückgesetzt, PRNG-Wort läuft weiter.
Keine deterministische DGSS-Zusage ableiten, kein zusätzlicher
DOS-Quellbug daraus behauptet. DIFF #177 muss sämtliche logischen
Streamzustände vor dem ersten Verbraucher, nicht nur den Seed sichern.
Der native Port trennt Streams und hält sie in Memory; Disk-Vertrag
bleibt zu definieren. Sound-Cue, Cache-Offset und PRNG gehören
verschiedenen Besitzern und erfordern unterschiedliche Speicherregeln.

**Prüfung:** Python 3.12.16; 72 gepinnte Python-Blobs geprüft, 6194
Manifest-Payloads, 544 DGSS-Ausgabeprojektionen, 534 Captures.
Alle zehn Producer-Offlineprüfer, zehn Herkunftsprüfungen (189
gemeinsame Dateien) und 234 Archiv-Negativkontrollen PASS.
Keine neue Ausführung des Gastes, des nativen Probeprogramms,
keine erneute Roh-PIG-Prüfung, keine echte Windows-Langzeitmessung.
Historische Quellenfehler #29/#44/#65/#70 werden nicht als neue
Dubletten angelegt; getrennte 1.5a-Fix-PRs bleiben erforderlich.
Für DIFF, Editor und 1.5a explizite Grenzen und Regressionen aus dem
[Detailbericht](../file-formats/D1_I6_BOUNDARY_COMPARISONS.md) übernehmen,
keine Regeländerung oder pauschale Issue-Schließung.

### 01.01.2027 – Abschlussmatrix der R- und I-Versuchsreihe (PR #366)

Die [Abschlussmatrix](../file-formats/D1_RUNTIME_COMPLETION_MATRIX.md)
führt die seit #351 überprüften Ergebnisse zusammen. Alle zwölf
ursprünglich geplanten Pakete Q0, R1–R4 und I0–I6 sind bearbeitet;
H/T ergänzt die positive Geiselrettung. Die 34 Evidenzzeilen sind
keine 34 unabhängigen Flüge und ersetzen weder die 86 semantischen
Speichergruppen noch die 15 W-Familien. Qualifikation, tatsächliche
Retail-Beobachtung, tatsächliche I0-Beobachtung, vergleichbare
Endpunktprojektion und separat ausgeführter nativer Test werden
unterschieden. Modelle, statische Befunde, Producer-Berichte und
nicht erreichte Verbraucher werden ausdrücklich begrenzt.

![Getrennte Laufzeitbeobachtungen, Abschlussmatrix und projektspezifische Abnahme](figures/d1-runtime-completion.svg)

Die tatsächlichen Kontrollketten reichen vom späteren Level und
der Bonusrechnung (#351/#353) über Respawn und Übergang (#355/#356),
Pilot-/Highscore-Transaktionen (#357), Mine (#358), H/T (#359),
I0/I1 einschließlich Build- und Alignmentgrenzen (#355/#360),
I1/I2 mit gesteuerten Uhren und erster Waffenentscheidung (#361),
bis I3 Sicht/Bewegung (#362), I4 Lebenszyklen (#363), I5 FVI (#364)
und I6 außergewöhnlichen Grenzen (#365). Allein I3–I6 umfassen
185 berichtete Routendefinitionen und 735 archivierte Capture-Vorkommen;
Kontrollen und frühere Artefakte dürfen nicht als unabhängige Stichproben
mehrfach gezählt werden. I6 umfasst 264 Retail- und 270 I0-Captures,
6194 Manifest-Payloads, 544 DGSS-Projektionen, 189 Herkunftsvergleiche
und 234 Negativkontrollen. Diese Zahlen sind übernommene frühere
Prüfresultate, keine erneute Gastausführung.

Neun eigenständige historische Bug-Tickets mit Laufzeitbezug aus
dieser Reihe sind den Win64-Audits und konkreten 1.5a-Abnahmen
zugeordnet: [DOS #29](https://github.com/ixylon88/Descent/issues/29)
(Uhr), [#44](https://github.com/ixylon88/Descent/issues/44) (Türwartezeit),
[#65](https://github.com/ixylon88/Descent/issues/65) (Trümmerquote),
[#70](https://github.com/ixylon88/Descent/issues/70) (Reclamation),
[#35](https://github.com/ixylon88/Descent/issues/35) (FVI-02),
[#36](https://github.com/ixylon88/Descent/issues/36) (FVI-04),
[#49](https://github.com/ixylon88/Descent/issues/49) (FVI-07;
Auslassung erreicht, Überlesen nicht erreicht),
[#127](https://github.com/ixylon88/Descent/issues/127) (Titelsuffix)
und [#128](https://github.com/ixylon88/Descent/issues/128)
(Impuls bei Restore). Kein neuer eigenständiger Bug aus der
Zusammenführung; keine Dubletten. Keine pauschale Korrekturzusage.
Sound #4 bleibt vorläufig, RST-09 #120 ohne erreichten Verbraucher.
Die neun DOS-Issues bleiben offen und sind getrennt gegen patch15a
zu bearbeiten. In-Memory-Vermeidung ist keine Disk-Vermeidung;
FVI-02, die FVI-07-Guard-Auslassung und DW-01 bleiben als
Kompatibilitätsentscheidungen getrennt.

Die eigentliche Synergie liegt in drei unterschiedlichen
Abnahmeverträgen: DOS gezielte Korrektur des Quellfehlers,
Win64 vollständige logische Zustandsdifferenz mit effektiver
Ressourcenidentität und erster realer Entscheidung nach
Wiederherstellung, DescentMaster semantische DGSS-Feldvalidierung
und unabhängige Datei-Transaktionen. Ein Seed allein genügt nicht
für PRNG-Fortsetzung; ein Cache-Offset ist keine logische
Texturidentität; ein alter Sound-Cue ist kein neues Ereignis.
Ein gültiger Spielstand darf keine doppelte Bonus- oder
Lebenszyklusabrechnung verursachen. Die Matrix verbindet deshalb
alle W01–W15 mit konkreten R/I-Ankern, ohne ein Diskformat
vorwegzunehmen.

Die zehn Gruppen aus [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
bleiben mit ihren tatsächlichen Restfällen verknüpft: I1-Alignment,
gezielte FVI-08/09- und Kontaktverbraucher, fehlende Retail-Secret-,
Extra-Life-, Geiselverlust- und Fehlerdateipfade sowie der native
Disk-Roundtrip ([Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)).
Gezielte Einzelfälle nur bei konkretem Erkenntnisbedarf, keine
Wiederholung aller erfolgreichen Flüge.

**Prüfung:** Python 3.12.16, [Strukturprüfer](../../modern/tools/verify_d1_runtime_completion.py):
34 Evidenzzeilen, 9 Bug-Zuordnungen, 15 W-Familien, 10 Backlog-Gruppen,
20 relative Links, 20 gepinnte Research- und 4 gepinnte Win64-Blobs
PASS; sieben Negativtests OK. SVG mit Inkscape gerendert und
visuell geprüft. Keine neue Gast-, native C++- oder PIG-Ausführung;
kein neuer Verhaltenspatch. Die CI ist unabhängig davon zu prüfen.

### 01.01.2027 – Abnahmekriterien für 1.5a und den nativen logischen DIFF (PR #367)

Nach der [Abschlussmatrix aus #366](../file-formats/D1_RUNTIME_COMPLETION_MATRIX.md)
werden zwei voneinander unabhängige Abnahmeverträge definiert:
[DOS 1.5a](../file-formats/D1_PATCH15A_ACCEPTANCE.md) und
[Win64 DIFF](../file-formats/D1_NATIVE_DIFF_ACCEPTANCE.md). Beide
sind vorgeschlagene Prüfpläne, noch keine Implementierung oder Freigabe.

![Getrennte Abnahme der DOS-Fehlerkorrektur und des nativen Disk-Roundtrips](figures/d1-acceptance-gates.svg)

Im DOS-Repo gibt es am Stichtag 121 Bug-markierte Issues (120 offen,
#5 geschlossen). Der [vollständige Index](../file-formats/D1_PATCH15A_ISSUE_INVENTORY.tsv)
ordnet sie in zwölf Gruppen ein. Die neun Laufzeitbefunde sind eine
Teilmenge: Titel #127, Tür #44, Trümmer #65, Reclamation #70, FVI
#35/#36/#49, Momentum #128 und Uhr #29. Die vorhandene
Grate-Korrektur #5 bleibt Regression. Fünf weitere Fehlerfallgruppen
für Datei-Transaktionen #115–#117 und #119–#125 trennen Schreib-,
Lese-, Migrations-, Status- und Aktivierungsfehler. Untersuchung
#4/#7, EDITOR-/Debug-#21/#30/#67 und Netzwerk-#71–#80 dürfen nicht
pauschal als bestätigte Retail-Fehler bewertet werden. Das neue
übergeordnete [Release-Plan-Issue DOS #129](https://github.com/ixylon88/Descent/issues/129)
verlangt eine begründete Entscheidung pro Ticket, nicht die
Korrektur aller 120 offenen Tickets in einer Veröffentlichung.
Die Patchserie bleibt auf patch15a; historical und dev unverändert.
Für jeden ausgewählten Fix werden A (Referenz), B (bisherige Serie)
und C (B + ein Fix) mit gleicher qualifizierter Eingabe verglichen:
C erfüllt das korrigierte Prädikat, B/C bleiben für nicht betroffene
Kontrollen äquivalent. Bevor eine Freigabe erfolgt, sind kumulative
Regression, Quellen-/Buildidentität, Datei-/Regelkompatibilität und
offene Entscheidungen erforderlich. Keine Annahme allgemeiner
DOS-Dateisystem-Atomarität bei Stromausfall. #29 erfordert vor einer
Korrektur eine eigene Uhren- und Legacy-Repräsentationsentscheidung,
nicht einfach das Ersetzen eines einzelnen Vergleichs.

Für den nativen Speicher gilt bei geprüftem Ausgangszustand B und
zugelassenem Zustand X die logische Rückgewinnung
R_B(D_B(X)) ≡ X. Außerdem müssen alle jeweils beobachteten
Entscheidungen für gleiche aufgelöste Eingaben und notwendige
Beobachtungsstimuli übereinstimmen, einschließlich Reihenfolge,
Identität, Fristen, RNG-Verbrauch und tatsächlich ausgelöster
Ereignisse. Fehlende Operation auf einer Baseline-ID bedeutet
unverändert, Null ist ein Wert, Entfernung explizit, neue Identität
bleibt neu auch bei wiederverwendeter Slotnummer. Ein erneuter
Load wird stets gegen den ursprünglichen Minenzustand B aufgebaut,
nicht auf den letzten Spielstand angewandt. Versioniertes JSON in
deterministischem ZIP bleibt der geplante Transport; konkrete
Feldnamen, Schema und ausreichende Ressourcengrenzen sind noch offen.

Elf Disk-Gates D00–D10 trennen Identität/Regeln, logische Differenz,
begrenzte Dateiadmission, neutrale Erfassung, Schreib-/Lesetransaktion,
ersten Roundtrip, alle W-Familien, Kampagne, unabhängigen Editor
und Produktabnahme. Fünf Lanes: A gleiches Menü ohne Speichern,
B Speichern und Weiterflug, C echter Kaltstart mit derselben Datei,
D Warmstart nach anderem Spielverlauf, E verfälschte Datei/Fehler
und gültiger Wiederholungsversuch. Noch keine native Disk-Ausführung.
Die erste Abnahme soll den vorhandenen Drei-Raum-Vergleich bis Tick
40 nutzen, ergänzt um eine tatsächlich erreichte nichttriviale
logische Differenz, notfalls in getrennten kleinen Fixtures.
Alle W01–W15 erhalten diskriminierende erste Verbraucher und
Negativkontrollen. Spätere Mine mit korrektem Eintrittsscore und
genau einmaliger Bonusabrechnung, sowie der unabhängige Full-Map-
Edit (1024 → 1536 nur im aktuellen Pilot; Mineneintritt 1024,
Energie 49152, zwei Plasma-Bolzen) folgen als eigene Prüfungen.
Keine gemeinsam benutzte Codec-Implementierung, kein DOS-Import
als Voraussetzung. Dokumentiere unkomprimierte/komprimierte Größe,
Zeit und Spitzen-Speicher an leeren, spärlich und dicht geänderten
Minen; keine Semantik für eine bessere Kompressionszahl opfern.

**Prüfung:** Python 3.12.16, [Katalogprüfer](../../modern/tools/verify_d1_acceptance.py)
121 Issues, 12 Gruppen, 10 Patchfälle, 5 Datei-Fälle, 11 Disk-Gates,
15 W-Familien, 5 Lanes, 7 relative Links, 10 Research-, 4 Win64- und
1 DOS-Dokumentblob PASS, acht Negativtests OK. SVG gerendert und
visuell geprüft. Keine neue DOS-/Win64-Ausführung, kein Test der
zukünftigen Disk-Dateien und kein Fehlerfix. Beide Freigaben sind
unabhängig; die Strukturprüfung ist nicht mit der tatsächlichen
Abnahme gleichzusetzen.

### PR #376 – Verifizierte Originalminenbasis und begrenzte Abholdifferenz

[PR #376](https://github.com/ixylon88/DescentMaster-Revival/pull/376) · [Ausführlicher Forschungsanhang](appendices/D1_STOCK_PLACEMENT_RESEARCH.md) · [Formatvertrag](../file-formats/D1_STOCK_PLACEMENT_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_STOCK_PLACEMENT_RESEARCH.md).
Die vorangegangenen, separat gepflegten Forschungsanhänge #368–375 sind über die [Formatübersicht](../file-formats/README.md) erreichbar. Die unabhängige Prüfung aller 30 Originalminen und vier begrenzter Datei-Roundtrips ist keine Freigabe vollständiger Spielstände.

### PR #377 – Gemeinsamer Eintrittspilot, Originalobjekte und exakte Schreibbasis

[PR #377](https://github.com/ixylon88/DescentMaster-Revival/pull/377) · [Forschungsanhang](appendices/D1_STOCK_PILOT_PLACEMENT_RESEARCH.md) · [Vertrag](../file-formats/D1_STOCK_PILOT_PLACEMENT_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_STOCK_PILOT_PLACEMENT_RESEARCH.md).
Alle 30 Minenidentitäten sind gegen die neue Win64-#317-Diagnose geprüft; vier kombinierte persistente Forschungsprojektionen und 43 Negativkontrollen. Win64-Schreibfreigabe verlangt zukünftig die exakten HOG/PIG-Hashes zusätzlich zur vollständigen Validierung. DOS-Ressourcenzuordnung bleibt gegenwartsbezogen, nicht historisch beweisbar. Kein neuer nativer Lauf, keine Schreibfreigabe.

### PR #378 – Rettungszeitpunkt, Rückmeldung, Simulationstakt und Robotertod

[PR #378](https://github.com/ixylon88/DescentMaster-Revival/pull/378) · [Forschungsanhang](appendices/D1_STOCK_OWNER_RESEARCH.md) · [Vertrag](../file-formats/D1_STOCK_OWNER_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_STOCK_OWNER_RESEARCH.md).
Native Linux-Messung am gepinnten Win64-#317-Baum: Originalminenabholungen und ein getrennt gekennzeichneter künstlicher Robotertod. Rettungsereignis, HUD, ausstehende Tonzustellung, Subtick-Rest und dauerhafte Todesliste besitzen jeweils eigene Autorität. 204 Compilerabhängigkeiten geprüft, 22 persistente Teilprojektionen, 20 native und 19 unabhängige Negativkontrollen. Keine vollständige native Disk-Aktivierung, kein neuer historischer Fehler, keine Schreibfreigabe.

### PR #379 – Dynamische Roboteridentitäten und Zufallszustand bei Nachkommenerzeugung

[PR #379](https://github.com/ixylon88/DescentMaster-Revival/pull/379) · [Forschungsanhang](appendices/D1_GENERATED_ROBOT_RESEARCH.md) · [Vertrag](../file-formats/D1_GENERATED_ROBOT_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_GENERATED_ROBOT_RESEARCH.md).
Fünf getrennte native künstliche Korridorläufe am unveränderten Win64-#317-Baum: Elternzerfall, feste und zufällige Inhalte einschließlich erfolgloser Zufallswahl, partielle und vollständig fehlgeschlagene Erzeugung. Logische Identität, Geburtsort, aktuelle Bewegung, Belegung und Zufallszustand bleiben getrennte Besitzer; selbst eine leere Nachkommenliste kann eine nichtleere Zufallsdifferenz verlangen. 203 geprüfte Compilerabhängigkeiten, vier Helferprüfungen, 35 persistente Teilprojektionen, 9 native und 27 unabhängige Ablehnungen; #378 vollständig erneut bestanden. Keine Originalminen-Kampfbeobachtung, kein neuer historischer Fehler, keine native Disk-Aktivierung oder Schreibfreigabe.

### PR #380 – Tod erzeugter Roboter und dauerhafte Objektidentitäten über mehrere Generationen

[PR #380](https://github.com/ixylon88/DescentMaster-Revival/pull/380) · [Forschungsanhang](appendices/D1_ROBOT_LINEAGE_RESEARCH.md) · [Vertrag](../file-formats/D1_ROBOT_LINEAGE_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_ROBOT_LINEAGE_RESEARCH.md).
Zwei künstliche native Korridorläufe am unveränderten Win64-#317-Baum: sechs erzeugte und wieder entfernte Generationen (IDs 346–351) bei getrenntem 350er-Objektbudget, sieben dauerhafte Todesdatensätze und ein blockierter Enkelversuch ohne spätere Wiederholung. Logische Identität, Rumpf, Effektplatz, Zufallszustand und einmalige Gutschrift getrennt. 203 geprüfte Compilerabhängigkeiten, 40 persistente Teilprojektionen, acht native und 27 unabhängige Ablehnungen; #379 vollständig erneut bestanden. Keine neue Originalminen-, Windows-/DOS-Ausführung, keine native Disk-Aktivierung oder Schreibfreigabe, kein neuer historischer Fehler.

### PR #381 – Fabrikquote, Materialisierungsphase und hierarchische Roboteridentität

[PR #381](https://github.com/ixylon88/DescentMaster-Revival/pull/381) · [Forschungsanhang](appendices/D1_FACTORY_MORPH_RESEARCH.md) · [Formatvertrag](../file-formats/D1_FACTORY_MORPH_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_FACTORY_MORPH_RESEARCH.md).

Vier künstliche native Korridorläufe am gepinnten Win64-#317-Baum: 15 Geburten bei 16 Fabriken, eingefrorener Materialisierungstimer über Ablauf und Wiederaktivierung hinweg, Freigabe und 16. Geburt im Tick eines Robotertodes; dagegen bei erschöpftem Objektbudget verbrauchter Versuch und Typ-RNG ohne neue Identität. Fünf parallele Morphs mit getrennt besessener Punkt-/Kindphase; die zehn weiteren Geburten bleiben erhalten. 203 geprüfte Compilerabhängigkeiten, 26 persistente Teilprojektionen, zehn native und 108 beobachtungsgebundene Datei-Ablehnungen; #380 vollständig erneut bestanden. Keine neue Originalminen-, Windows-/DOS-Ausführung, keine native Disk-Aktivierung oder Schreibfreigabe, kein neuer historischer Fehler. Bestehende Win64-Audits #242/#243 und Speicher-Issue #177 bleiben verknüpft.

### PR #382 – Boss-Gates, Helferbegrenzung und gemeinsame Objektidentitäten

[PR #382](https://github.com/ixylon88/DescentMaster-Revival/pull/382) · [Forschungsanhang](appendices/D1_BOSS_GATE_RESEARCH.md) · [Formatvertrag](../file-formats/D1_BOSS_GATE_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_BOSS_GATE_RESEARCH.md).

Fünf künstliche native Linux-Flüge am gepinnten Win64-#317-Baum: erfolgloser Versuch setzt den Zeitstempel um drei Viertel des Intervalls zurück; Helferlimit verbraucht zwei, Positions-/Budgetblockade vier RNG-Ziehungen. Ersatz nach Rumpflöschung und separatem Effektablauf (bereits behobener [Win64 #250](https://github.com/ixylon88/Descent-Win64/issues/250)); Gate-Morph wächst bereits im Geburtstick, anders als Fabrik-Morph. Eine gemeinsame Liste erhält 15 Fabrikgeburten und eine Gate-Geburt über der nur für Fabriken geltenden Quote; eine ungültige Umordnung wird abgelehnt. 194 geprüfte Compilerabhängigkeiten, 71 persistente Teilprojektionen, elf native und 437 beobachtungsgebundene Datei-Ablehnungen sowie zehn direkte Intervall-/Sichtbarkeitskontrollen einschließlich breitem Zeitversatz; #381 vollständig erneut bestanden, Messdaten bytegleich. Kein neuer historischer Fehler, keine native Disk-Aktivierung oder Schreibfreigabe, keine neue Originalminen-/Windows-/DOS-Ausführung; Mehrboss- und vollständige KI-Zuordnung bleiben offen.

### PR #383 – Boss-Tarnung, Teleportation, Todesrolle und Helfererzeugung

[PR #383](https://github.com/ixylon88/DescentMaster-Revival/pull/383) · [Forschungsanhang](appendices/D1_BOSS_CYCLE_RESEARCH.md) · [Formatvertrag](../file-formats/D1_BOSS_CYCLE_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_BOSS_CYCLE_RESEARCH.md).

Fünf positive künstliche Linux-Lanes am gepinnten Win64-#317-Kern: tatsächliche Laserkontakte, Treffer- und Schusskredit, Teleports, strikt getrennte Zufallszustände, Helfer während der Todesrolle, 137 anhaftende Blitze je Rolle, einmalige Stimme und Explosion, Reaktorübergabe und Türöffnungen. 202 geprüfte Compilerabhängigkeiten, 4.265 gekoppelte Ticks, 93 persistente Teilprojektionen, zehn native und 520 unabhängige beobachtungsgebundene Datei-Ablehnungen. Sechs getrennte Audit-Paare bestätigen den neuen Win64-Fehler [#320](https://github.com/ixylon88/Descent-Win64/issues/320): Bei Tick 433 ist die Tarnung vor und nach Wiederherstellung identisch; ab 434 bleibt sie im ununterbrochenen Todeslauf erhalten, wird aber beim Laden aus der Uhr als beendet rekonstruiert. Die Audit-Paare sind nicht als native Kandidaten zugelassen. Bestehende Audits #252 und #291 werden getrennt geführt; kein neuer historischer DOS-Fehler, keine native Disk-Aktivierung, kein Windows-Rendertest und keine Schreibfreigabe.

### PR #384 – Reaktorübergabe, Countdown, Detonation und Fluchtgrenze

[PR #384](https://github.com/ixylon88/DescentMaster-Revival/pull/384) · [Forschungsanhang](appendices/D1_REACTOR_ESCAPE_RESEARCH.md) · [Formatvertrag](../file-formats/D1_REACTOR_ESCAPE_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_REACTOR_ESCAPE_RESEARCH.md).

Acht künstliche native Linux-Lanes am gepinnten Win64-#317-Baum: null Reaktorschildpunkte sind noch lebendig, negative Schilde bzw. abgeschlossene Bossrolle starten den Countdown und öffnen beide verknüpften Türen genau einmal. Alle fünf Schwierigkeitsgrade, letztes Leben, Boss und Geheim-Exit-Rezept; 202 Quellenabhängigkeiten, 20.011 verglichene Ticks, 231 persistente Teilprojektionen (einschließlich vier ausstehender Tonzustellungen), zehn native und 1555 unabhängig beobachtungsgebundene Datei-Ablehnungen. Die Countdown-Uhr samt Zufallsstrom und Meldungsproduktion lässt sich aus Timer/Tickphase verlustfrei rekonstruieren, ohne bereits aufs Schiff wirkende Impulse zu wiederholen. Vier bewusst vorgegebene Posen belegen reale Portalüberquerung sogar nach Detonation und auf dem sonst tödlichen Überblendungstick 2085: Flucht hat Vorrang; terminale Zustände bleiben außerhalb der laufenden Spielstandszulassung. Neuer Win64-Validierungsfehler [#322](https://github.com/ixylon88/Descent-Win64/issues/322): unmöglicher Wrack-Zufallswert im intakten Reaktor bzw. bei fehlendem Wrack wird akzeptiert; manipulierte Eingabe 2 statt 1 ändert bei Tick 43 bereits den ersten möglichen Wrackblitz. Drei Audit-Beobachtungen sind getrennt und nicht zugelassen. Kein Fehler eines unveränderten Spielstands, kein neuer historischer DOS-Befund, keine native Disk-Aktivierung, kein Windows-Test und keine Schreibfreigabe.

#383 wurde vollständig erneut ausgeführt; die nativen Messdaten sind byteidentisch.

### PR #385 – Tod während des Reaktor-Countdowns, Geiselrettung und einmalige Kampagnenabrechnung

[PR #385](https://github.com/ixylon88/DescentMaster-Revival/pull/385) · [Forschungsanhang](appendices/D1_CAMPAIGN_SETTLEMENT_RESEARCH.md) · [Formatvertrag](../file-formats/D1_CAMPAIGN_SETTLEMENT_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_CAMPAIGN_SETTLEMENT_RESEARCH.md).

Sechs synthetische native Linux-Lanes am gepinnten Win64-#317-Baum: tatsächliche Geiselkontakte, Tod und Überblendung nach Reaktorzerstörung, letzte Leben, reguläre und geheime Flucht, Abschluss der Kampagne. Eintrittspunkte, aktuelle Pilotwerte, Passagiere und abgeschlossene Kampagnenbilanz bleiben getrennt. Normaler Flug zählt 439 zusätzliche Ticks genau einmal; Bonus kann ein Extraleben auslösen; vorzeitig verstorbene Piloten behalten die Kontaktpunkte, aber verlieren die Passagiere. 202 geprüfte Compilerabhängigkeiten, 2822 beobachtete Ticks, 42 persistente Teilprojektionen (38 laufende Schnitte und vier neue Eintritte), sechs native und 294 beobachtungsgebundene Datei-Ablehnungen; elf laufende Todes-/Terminalzustände wurden von der nativen Capture-Zulassung abgewiesen. Neuer bedingter historischer Fehler TRG-04 [DOS #130](https://github.com/ixylon88/Descent/issues/130) und konkreter nativer Win64-Audit [#324](https://github.com/ixylon88/Descent-Win64/issues/324): bei übereinstimmender tödlicher Beschädigung und realer Portalüberquerung blockiert normaler Ausgang, aber Geheimausgang zahlt trotz Tod 14600 Bonus und erhält alle drei Leben. Dieser Sonderpfad ist quarantänisiert; keine Aussage über Erreichbarkeit in Originalminen, keine native Disk-Aktivierung, kein Windows-/DOS-Test, keine produktive Schreibfreigabe. Die vorherige Fluchtzeitkorrektur [Win64 #262](https://github.com/ixylon88/Descent-Win64/issues/262) wird positiv bestätigt.

#384 wurde vollständig erneut ausgeführt und bestanden; seine nativen Messdaten sind byteidentisch.

### PR #386 – Wiederholte Kampagnenfortsetzung, Geheimlevel-Rückkehr und Lebensbonus als Ursache veränderter Waffen-Zufallswerte

[PR #386](https://github.com/ixylon88/DescentMaster-Revival/pull/386) · [Forschungsanhang](appendices/D1_CAMPAIGN_CHAIN_RESEARCH.md) · [Formatvertrag](../file-formats/D1_CAMPAIGN_CHAIN_RESEARCH.md) · [Reproduktion](../../modern/tools/D1_CAMPAIGN_CHAIN_RESEARCH.md).

Fünf künstliche native Kampagnenketten am gepinnten Win64-#317-Baum mit 19 Minenbesuchen und 15 tatsächlichen Resultat-Transaktionen: Geheimlevel −1/−2/−3 verlassen zur normalen Folgemine, auch nach Tod bei −2; normaler Bypass, direkter Start in −2, Abschluss bei Level 27. Die tatsächliche Eintrittsübergabe der beiden Zweige bleibt getrennt von laufenden Pilotwerten und abgeschlossener Bilanz. Gleiche Minenbasis 11 kann nach 10 oder −1 unterschiedliche Punkte und Bilanz besitzen. Vier alternative, strukturell mögliche Vorgänger werden nativ akzeptiert, die Umkehr beim direkten Start wird abgelehnt; beobachtungsgebundener Reader lehnt Veränderungen der tatsächlich gemessenen Historie ab. Zusätzlicher kontrollierter Farb-/Waffenversuch: 47.000 vs 49.800 Eintrittspunkte, je zwei Geiseln, nur einer erhält bereits beim Kontakt Extraleben. Weißer Kampf-Farbblitz verbraucht im Win64-Kern beim Abklingen Waffen-RNG (reiner Pickup-Farbanteil separat); zweite Salve erhält 104857 vs 52428 festen Versatz, Reaktor fällt bei Tick 42 vs 43. Historisches DOS nutzt globale Zufallsziehungen auch für neutrale schnelle Paletten-Fades; kein Nachweis desselben DOS-Tick-Effekts, kein neuer historischer Fehler. 202 Compilerabhängigkeiten, 2016 gekoppelte Kampagnen-Ticks + 120 gekoppelte Farb-Ticks, 133 persistente Fragmente, 75 native und 1471 beobachtungsgebundene Ablehnungen, vier alternative Vorgänger und eine zusätzliche Umkehrverweigerung. 14 zusätzliche Palette-Restore-Schnitte. #385 vollständig erneut bestanden, Messdaten byteidentisch. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#97](https://github.com/ixylon88/Descent-Win64/issues/97); keine Originalminen-/Windows-/DOS-Ausführung, produktive Schreibfreigabe oder native Disk-Aktivierung.

### Abschlussmatrix der 86 Speichergruppen nach PR #386

[Forschungsanhang](appendices/D1_INTEGRATION_MATRIX.md) ·
[Integrationsmatrix](../file-formats/D1_INTEGRATION_MATRIX.md) ·
[Reproduktion](../../modern/tools/D1_INTEGRATION_MATRIX.md).

Die neun Speicherklassen bleiben unverändert. Die Matrix verbindet jede
Gruppe mit dem nativen Besitzer, dem eng begrenzten Laufzeit- oder
Projektionsbeleg, der persistenten Forschungsrepräsentation und dem
nächsten Abnahmekriterium. 69 Gruppen haben einen begrenzten
Folgekonsumenten-/Laufzeitvergleich, fünf eine Projektion oder
Identitäts-/Werteprüfung, zwei hier nur den Vertrag; drei sind
Phasengrenzen, sieben externe Zustände. 42 Gruppen berühren A/P-Klauseln,
45 ein eingeschränktes Fragment (24 Überschneidungen).
Keine Gruppe ist dadurch für eine produktive Datei freigegeben.
Die vollständigen HOG/PIG-Prüfsummen, Basis, Regeln, Kandidatenprüfung
und Transaktion bleiben Schreib-/Änderungsvoraussetzung. Der offene
TRG-04-Fall ist ausgeschlossen; die geschlossenen Win64-Befunde
bleiben als negative historische Evidenz sichtbar. Keine neue
Laufzeitmessung, sondern gepinnte und reproduzierbar geprüfte
Zusammenführung der bisherigen Arbeit.

![Integrationsstand](figures/d1-integration-matrix.svg)

### PR #388 – Unabhängige ANSI-C89-Prüfung der nativen Forschungsdateihülle

[PR #388](https://github.com/ixylon88/DescentMaster-Revival/pull/388) ·
[Forschungsanhang](appendices/D1_RESEARCH_ENVELOPE_C89.md) ·
[Formatvertrag](../file-formats/D1_RESEARCH_ENVELOPE_C89.md) ·
[Reproduktion](../../modern/tools/D1_RESEARCH_ENVELOPE_C89.md).

Der erste rein lesende C89-Baustein prüft A/P-ZIP-Struktur, CRC,
kanonisches Manifest, Delta-SHA-256 und unabhängig registrierte Basis.
Feste 512-Byte-Blöcke statt membergroßer Speicheranforderungen,
keine Extraktion oder Änderung. 419 Hash-Einträge des früheren
#375-Korpus verifiziert. Beide 83 Archivserien geben exakt die
Hüllenmetadaten zurück. Von 120 früher ungültigen Dateien erkennt
diese Stufe 46; 74 bleiben ENVELOPE_ONLY und ausdrücklich nicht
zugelassen, ebenso keine Gleichheitsaussage aus sechs zulässigen
abweichenden Werten. 22 neue Hash-/Blockgrenzen und 39 neue
Ablehnungen; insgesamt 353 Fälle im strengen C89-Lauf und nochmals
353 mit ASan/UBSan (LeakSanitizer umgebungsbedingt deaktiviert).
Alle Eingabebytes und abgelehnten Ausgabeobjekte unverändert.
Nächste Stufe: explizite kanonische Delta-Syntax, Typen und Struktur.
Keine Originalressourcen, neue Flugmessung, Windows-/DOS-Ausführung,
Schreibfreigabe oder neu etablierter Fehler.

![Hüllenprüfung und weiterhin getrennte Spielstandszulassung](figures/d1-research-envelope-c89.svg)

### PR #389 – Unabhängige ANSI-C89-Prüfung der logischen JSON-Differenz

[PR #389](https://github.com/ixylon88/DescentMaster-Revival/pull/389) ·
[Forschungsanhang](appendices/D1_RESEARCH_DELTA_C89.md) ·
[Formatvertrag](../file-formats/D1_RESEARCH_DELTA_C89.md) ·
[Reproduktion](../../modern/tools/D1_RESEARCH_DELTA_C89.md).

Kanonische typisierte JSON-Paare, skalare Feldmitgliedschaft per
Merge-Join mit der unabhängig registrierten Basis, Pflichtanker,
exakte Integer-Grenzen ohne 64-Bit-Arithmetik, elf vollständige
Besitzergruppen und begrenzte Phasenbeziehungen. Lexikografisch
sortierte Indizes müssen numerisch vollständig sein. Hüllenprüfung
und Feldparser verbrauchen dieselben gehashten Bytes. 117 der 120
bekannten ungültigen Dateien werden abgewiesen; zwei Frontiers und
ein fehlender Cue erfordern absolute Kandidatenbeziehungen.
83+83 positive Archive, sechs zulässige Abweichungen sowie 146 neue
Grenzfälle; 438 Fälle pro striktem C89-/ASan-/UBSan-Lauf, zusätzlich
je 353 Hüllenregressionen. LeakSanitizer umgebungsbedingt deaktiviert.
FIELDS_ONLY ist keine Kandidaten- oder Schreibzulassung. Keine neue
Flugmessung, Originalmine, Windows-/DOS-Ausführung oder neuer
historischer Fehler. Nächste Stufe: private absolute Rekonstruktion
und unabhängige Prüfung der Besitzerbeziehungen.

![Feldprüfung und weiterhin getrennte Kandidatenzulassung](figures/d1-research-delta-c89.svg)

### PR #390 – Unabhängige absolute Rekonstruktion des logischen A/P-Kandidaten in C89

[PR #390](https://github.com/ixylon88/DescentMaster-Revival/pull/390) ·
[Forschungsanhang](appendices/D1_RESEARCH_CANDIDATE_C89.md) ·
[Formatvertrag](../file-formats/D1_RESEARCH_CANDIDATE_C89.md) ·
[Reproduktion](../../modern/tools/D1_RESEARCH_CANDIDATE_C89.md).

C = B ⊕ Δ entsteht als disjunkter Merge der nicht ersetzten
Basisblätter (mit Skalarüberschreibungen) und vollständigen
ersetzten Gruppen, aus denselben gehashten Eingabebytes. Numerische
Sequenzindizes bleiben erhalten. Absolute Wert-/Geometrieprüfungen,
exakte 16.16-Orientierungsprodukte in zwei Radix-65536-Anteilen,
Objektpoolpartition, Schussfrontier, Warnreferenzen, Renderpräfix
sowie P-Tombstone-, Palette-RNG- und Cue-Beziehungen. 83+83
Kandidaten ergeben 153.134 exakte Feldzeilenvergleiche gegen die
früheren unabhängigen Autoritäten. Alle 120 bekannten Negativfälle
werden erkannt (auch die drei aus #389), sechs+33 zulässige
Abweichungen unabhängig verglichen. 79 neue Negativkontrollen und
12 Allokationskontrollen; je 416 Kandidaten-, 438 Feld- und 353
Hüllentests mit strengem C89 bzw. ASan/UBSan (LeakSanitizer
umgebungsbedingt deaktiviert). Erfolg erst nach vollständiger
Prüfung; unveränderter Ausgabezeiger und Eingaben bei Verweigerung.
43.583–55.211 angeforderte Heap-Bytes unter Linux x64, keine
16-Bit-/Prozesspeak-Messung. CANDIDATE_ONLY ist keine native
Spielstandszulassung. Keine neue Flugmessung, Originalmine,
Windows-/DOS-Ausführung, produktive Schreibfreigabe oder neuer
historischer Fehler. Nächste Stufe: unabhängige Feldinspektion und
Änderungsplanung auf dem validierten Kandidaten.

![Absolute Kandidatenrekonstruktion und Beziehungen](figures/d1-research-candidate-c89.svg)

### PR #391 – Unabhängige Feldinspektion und prospektive Änderungsplanung in C89

[PR #391](https://github.com/ixylon88/DescentMaster-Revival/pull/391) ·
[Forschungsanhang](appendices/D1_RESEARCH_EDIT_PLAN_C89.md) ·
[Formatvertrag](../file-formats/D1_RESEARCH_EDIT_PLAN_C89.md) ·
[Reproduktion](../../modern/tools/D1_RESEARCH_EDIT_PLAN_C89.md).

Unveränderlicher geprüfter A/P-Kandidat, explizite Feldklassen:
Eintritt, Anker, geordnete Besitzer, gesperrte Skalare und vorerst
genau zwei planbare Ressourcen (aktuelle Energie, Schilde; i32-Fix16.16,
0..6.553.600 roh). Exakte erwartete Altwerte, atomare Planung
einer oder zweier absoluter Änderungen, neue Werte im Plan
besessen, Quelle referenziert statt kopiert. Vollständige
absolute Kandidatenprüfung arbeitet auf der prospektiven Sicht
C′ = C ⊕ P, zwei Pläne bleiben unabhängig. 128 zusätzliche
angeforderte Bytes pro erfolgreichem Plan unter Linux x64, keine
16-Bit-/Prozesspeak-Messung. 172 vollständige Inspektionen,
157.991 exakt klassifizierte Feldzeilen; alle 120 Negativquellen
an beiden Einstiegspunkten verweigert. 198 erfolgreiche
Planaufrufe, 358.076 exakte prospektive und 272.940 unveränderte
Quellzeilenvergleiche. Je 764 Inspektions-/Plantests, 416
Kandidaten-, 438 Feld- und 353 Hüllentests in strengem C89 und
ASan/UBSan (LeakSanitizer umgebungsbedingt deaktiviert).
PLAN_ONLY, keine Dateiänderung, Quell-Hashes bleiben Quellnachweis.
Keine neue Flugmessung, Originalmine, Windows-/DOS-Ausführung,
produktive Editor-/Schreibfreigabe oder neuer historischer Fehler.
Nächste Stufe: unabhängige kanonische Delta-Erzeugung gegen B
einschließlich Rückkehr auf Basiswerte und exakter Rückleseprüfung.

![Feldinspektion und unabhängige Änderungsplanung](figures/d1-research-edit-plan-c89.svg)

### PR #392 – Kanonische logische Neudifferenz und vollständige Rückleseprüfung in C89

[PR #392](https://github.com/ixylon88/DescentMaster-Revival/pull/392) ·
[Forschungsanhang](appendices/D1_RESEARCH_ENCODE_C89.md) ·
[Formatvertrag](../file-formats/D1_RESEARCH_ENCODE_C89.md) ·
[Reproduktion](../../modern/tools/D1_RESEARCH_ENCODE_C89.md).

C′ = C ⊕ P wird gegen die registrierte Anfangsbasis B statt gegen
den zuvor geladenen Zustand verglichen. Bei C′[k] = B[k] entfällt
ein nicht obligatorischer Skalar; Pflichtanker bleiben erhalten,
abweichende Besitzergruppen werden vollständig ersetzt. Die erneute
Quellhüllen- und Basisprüfung verwendet die tatsächlich gehashten
Bytes und die unveränderte Planprovenienz. Ein 512-Byte-Bitfeld
und eine Besitzermaske genügen für die Auswahl; keine zusätzliche
Heap-Allokation oder kopierte Autorität im Encoder. Zählpass vor
provisorischer Member-Ausgabe; bei Sink-Abbruch den gesamten Präfix
verwerfen. DELTA_ONLY ist kein C89-ZIP-Schreiber. Ein unabhängiger
Python-Testcontainer wird vom Python-Orakel und einem frischen
C89-Kandidaten vollständig zurückgelesen. Je 330.553 exakte Zeilen
pro Reader sowie unveränderte Quell- und Planzeilen, 362 erfolgreiche
Member-Ausgaben einschließlich Retry. 356 neue und 356 entfallene
Skalaroperationen, sechs Ersetzungen; 166 inverse Archivfälle
bytegenau zum Original. 120 ungültige Quellen, acht ungültige Pläne,
zwölf Quell- und acht Sink-Abbrüche mit erfolgreichem Retry.
Je 490 Encoder-, 764 Plan-, 416 Kandidaten-, 438 Feld- und 353
Hüllentests in strengem C89 und ASan/UBSan (LeakSanitizer deaktiviert).
Keine neue Flugmessung, Originalmine, Windows-/DOS-Ausführung,
produktive Schreibfreigabe oder neuer historischer Fehler.
Nächste Stufe: C89-Hüllenbildung und Prüfung tatsächlicher Staging-Bytes.

![Kanonische Differenz gegen die authentifizierte Anfangsbasis](figures/d1-research-encode-c89.svg)

### PR #393 – Unabhängige ZIP-Hüllenbildung und Prüfung tatsächlicher Staging-Bytes in C89

[PR #393](https://github.com/ixylon88/DescentMaster-Revival/pull/393) ·
[Forschungsanhang](appendices/D1_RESEARCH_STAGE_C89.md) ·
[Formatvertrag](../file-formats/D1_RESEARCH_STAGE_C89.md) ·
[Reproduktion](../../modern/tools/D1_RESEARCH_STAGE_C89.md).

Zwei Encoderpässe über die unveränderliche Planansicht und erneut
authentifizierte Quelle/Basis. Erster Pass misst Delta-Länge, CRC32,
SHA-256; neues kanonisches Manifest. Zweiter Pass schreibt die ZIP32-
Bytes explizit Little-Endian, vergleicht Maße/Hashes, erst dann
Zentralverzeichnis und EOCD. Archivumfang = 220 + m + d für die
beiden Membergrößen m und d. Kein zusätzlicher Heap-Datenblock im
Writer. Jeder Abbruch verwirft den gesamten provisorischen Präfix.
STAGED_ONLY ist keine Aktivierung. Nach Flush/Close liest ein frischer
unabhängiger C89-Kandidat die tatsächlich erzeugte private Datei
neu und vergleicht sämtliche Zeilen mit C′, einschließlich gesperrter
Werte und geordneter Besitzer. Die Rückleseprüfung benötigt dabei
vorübergehend einen zweiten Kandidaten. 380 exakte C89-ZIP-Dateien
gegen Python-Referenz, darunter 166 inverse Archive bytegleich
zum Original; 345.124 Zeilen pro Reader, Quell- und Planvergleich.
120 ungültige Quellen, acht ungültige Pläne, 14 Quell- und 24
Sink-Abbrüche/Retry (zwei Quellfehler zwischen den Pässen injiziert).
158 Rücklese-/Quittungsverweigerungen mit erfolgreichem Retry,
darunter gültige, aber abweichende Ressourcen, Reihenfolgen oder
Phasen mit korrekten Prüfsummen und Quittung; vier Allokations-
abbruchkontrollen. Je 670 Staging-, 490 Encoder-, 764 Plan-, 416
Kandidaten-, 438 Feld- und 353 Hüllentests in strengem C89 und
ASan/UBSan; LeakSanitizer separat versucht, unter ptrace nicht
lauffähig. Keine Originalressourcen, native Fortsetzung, Windows-/DOS-
Ausführung, 16-Bit-Messung, produktive Schreibfreigabe oder neuer
historischer Fehler. Nächste Stufe: sichere Dateisystemidentität,
private Staging-Erzeugung und Aktivierungs-/Backup-/Restore-Gates.

![C89-Archivbildung und unabhängige Prüfung der geschlossenen Staging-Datei](figures/d1-research-stage-c89.svg)

### PR #394 – Öffentliche C89-Sanitizer-Prüfung mit neu erzeugten Testeingaben

[PR #394](https://github.com/ixylon88/DescentMaster-Revival/pull/394) ·
[Detailanhang](appendices/D1_RESEARCH_PUBLIC_SANITIZERS.md) ·
[Reproduktion](../../modern/tools/D1_RESEARCH_PUBLIC_SANITIZERS.md) ·
[Linux-CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/53302792615).

Nachtrag des bereits gemergten öffentlichen Sanitizer-Schritts:
597 Verweigerungen und 39 unabhängige Hash-/CRC-/Grenzprüfungen;
636 Fälle je strenger C89- und ASan/UBSan-Matrix. Die künstlichen,
unregistrierten Eingaben werden im Test selbst erzeugt. Unter
ptrace kein lokaler LSan-Erfolg; auf GitHub GCC 13.3.0 und Python
3.12.3 dagegen tatsächlich alle vier Laufzeitkontrollen (bounds,
overflow, clean, leak) und beide 636-Fälle-Matrizen bestanden, mit
detect_leaks=1. Keine positive registrierte Kandidatenbildung oder
Schreibfreigabe aus dieser öffentlichen Matrix abgeleitet.

### PR #395 – Dateisystemidentität und sichere private Staging-Erzeugung

[PR #395](https://github.com/ixylon88/DescentMaster-Revival/pull/395) ·
[Format- und Dateisystemvertrag](../file-formats/D1_RESEARCH_FILE_PREPARATION.md) ·
[Reproduktion](../../modern/tools/verify_d1_research_files.py).

Die bestehende native Dateiscope-Abstraktion erhält eine eigene
Research-Variante: genau drei Bindungen, ein explizit gewähltes
Arbeitsverzeichnis, Quelle und Basis lesend sowie maximal eine
exklusive .tmp-Erzeugung. Linux: no-follow-Verzeichnispfad, gehaltenes
Verzeichnis-FD, openat/fstatat, gewöhnliche Einzel-Link-Dateien,
0700-Verzeichnis und 0600-Stage. Win32: vorhandene gehaltene
Verzeichniskette und strenge Einzel-Link-Datei-Handles; nie DELETE.
Zuerst vollständiger Kandidat und unveränderlicher Plan, dann
erneuter Check vor CREATE_NEW/O_EXCL. Stream schreiben, Flush
und Commit, Seal und unabhängiger vollständiger Readback derselben
gehaltenen Datei. Abschließend Quelle und Basis inhaltlich erneut
authentifizieren und alle Bindungen vor dem Schließen prüfen.
Ein Hold aktiviert und löscht nichts; eine bereits erzeugte Datei
bleibt gegebenenfalls in Quarantäne. REVIEWED beweist keine Lease
für eine spätere Aktivierung. Linux schließt konkurrierende
Same-User-Schreibzugriffe nicht generell aus; Win32-ACLs sind
nicht Gegenstand dieses Schritts. Lokale öffentliche Matrix je
26 Fälle in strengem C89 und ASan/UBSan plus die bisherige DGSS-
Regression (113 Scope- und 445 Strukturprüfungen unter UBSan).
Keine lokale LSan-Messung, Originalspielausführung oder neue
historische Fehler-ID. Die echte native Windows- und Leakprüfung
sind CI-Ergebnisse. Nächste Stufe: Aktivierung nur nach frischer
Prüfung samt Backup-/Restore-Vertrag und Abbruchzuständen.

![Gebundener Dateiscope, exklusive Erzeugung und unabhängiger Readback](figures/d1-research-file-preparation.svg)
