# Ein erster isolierter DOS-Messzeuge für KI-Sichtbarkeit

Fortsetzung von [PR #296](D1_DOS_FVI_MESSSTELLEN_ABI.md).
[Technische Detailreferenz, Quellanker, Anwendung und Tests](../file-formats/D1_DOS_AI_BOUNDARY_WITNESS.md).

![Separater DOS-Referenzbuild und isolierte Messvariante](figures/d1-dos-ai-witness-overlay.svg)

Die reproduzierbare DOS-Referenz bietet eine für unsere Forschung
sehr günstige Trennung: Die historischen Quellen bleiben unverändert,
die beiden geprüften Referenzpatches wirken nur auf eine Buildkopie.
Wir legen für den Messzeugen eine weitere private Kopie an.
Nur die drei übersetzten Module AI, FVI und GAME werden später
durch instrumentierte Module ersetzt; die ursprünglichen Spielobjekte,
Bibliotheken und Referenz-EXE bleiben unverändert. Eine zusätzliche
ABI-Prüfdatei prüft dann mit dem echten Watcom-Compiler die gepackten
Strukturen gegeneinander. Sie wird nicht ins Spiel gelinkt.

Die erzeugten privaten Quellen/EXEs werden **nicht** in dieses
öffentliche Forschungsrepository übernommen. Der vorbereitete
Builder und die unabhängigen Messdateien liegen hier im PR.

## Was zuerst gemessen wird

Ein tatsächlich erreichter Roboter-Aufruf im normalen Einzelspiel,
ohne Demo. Als Auswahl dienen vorab Level, minimale Framenummer
und optional Roboterslot. Die tatsächliche Identität (Slot und
Signatur), Zeitwerte, Schwierigkeitsgrad und effektive FVI-Anfrage
werden erst beim Originalaufruf erfasst. Eine vorab passende Nummer
ist noch kein Nachweis gleicher Versuchsbedingungen.

Erster Pass und tatsächlicher Radius-null-Retry werden getrennt
erfasst. Beim BAD_P0-Pfad gibt es keinen Pass. Wichtig: Der Retry
darf seine eigene Rückgabe haben, während der öffentliche Typ weiterhin
aus dem ersten Pass stammt. Der KI-Caller trifft danach seine eigene
Entscheidung 0/1/2. Das Skalarprodukt wird nur auf dem tatsächlich
erreichten Zweig gespeichert; bei versperrter Sicht ist es abwesend.
Die ungeklärten Trefferkoordinaten, Normalen, Objekt-/Seitenfelder,
Pfadlisten und inneren einzelnen Besuche bleiben im ersten Schritt
bewusst ausgenommen. Es geht zunächst um verlässliche Grenzen des
Aufrufs, ohne eine geometrische Gewissheit vorzutäuschen.

Die Beobachtung endet nicht durch einen Eingriff ins Spiel. Erst
bei der vorhandenen Programmabschlussfunktion wird der kleine
Puffer in D1WIT.TSV exportiert. Bleibt die Datei aus, wissen wir
noch nicht, warum. Ein unvollständiges Messpräfix wird als solches
erkannt. Ein gültiger leerer Export bedeutet nur, dass die
Auswahl bis zum Export nicht erreicht wurde.

## Tatsächliche Prüfungen

14 gepinnte Git-Blobs und die drei angewandten Quelltext-Overlays
wurden geprüft. Zehn unabhängige native Adapter-/Decoder-Fälle
(GCC 14.2.0, optimiert und UBSan), zehn erkannte abgeschnittene
Dateien und zehn Prüfungen gegen Überschreiben bereits vorhandener
Ausgaben bestanden. Auch die 201691 C89-Prüfungen je Build und
beide i386-Layoutmodelle aus PR #296 bestehen erneut.
Das Bild wurde mit Inkscape 1.4 gerendert und visuell kontrolliert.

**Grenze des Befunds:** Watcom und DOSBox sind hier nicht verfügbar.
Die drei privaten Quelltextkopien sind tatsächlich erzeugt, aber
nicht für DOS kompiliert. Die optionale Ziel-ABI- und Linkpipeline
ist vorbereitet und noch nicht ausgeführt. Es gibt noch keinen
echten DOS-Lauf und keinen Nachweis von Zeit- oder
Verhaltensgleichheit. Es wurde kein neuer unabhängiger DOS-Bug
belegt; die bestehenden
[FVI-Provenienzfehler in DOS](https://github.com/ixylon88/Descent/issues/39)
und das [Win64-Audit #178](https://github.com/ixylon88/Descent-Win64/issues/178)
bleiben maßgeblich. Beide Spielrepositories bleiben unverändert.

Als Nächstes: den tatsächlichen Watcom-ABI-Check und den separaten
Messbuild in der privaten DOS-Referenzumgebung ausführen, anschließend
zuerst den datenfreien Starttest und dann den kontrollierten
Level-1-Versuch mit dem Originalspiel durchführen. Erst bei einem
vollständigen Messdatensatz werden die inneren Besuche und
Feldherkünfte vertieft.

## Statische Fortsetzung während der ausstehenden DOS-Läufe

Der nächste unabhängige Quellpfad ist
[Durchlässigkeit einzelner Wandtexel und der geometrische Kontaktpunkt](D1_FVI_TEXEL_KONTAKTPUNKT.md).
Er qualifiziert FVI-08 (Kugelmitte statt Flächenkontakt bei FQ_TRANSPOINT)
und ergänzt die Probleme der inneren Trefferdaten um die Herkunft der UV-Koordinaten.
Die tatsächliche DOS-Referenzmessung bleibt unverändert offen.
