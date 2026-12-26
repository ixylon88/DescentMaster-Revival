# Fortsetzung von PR #291 – native Versuchsanker und Diagnoseexport

Im [vorigen Forschungsschritt](D1_SICHTBEOBACHTUNG_ZUORDNUNG.md) war die
Objekt- und Zeitzuordnung noch ein unabhängiges Modell. In diesem
Schritt wurde der experimentelle
[Win64-Beobachter in PR #185](https://github.com/ixylon88/Descent-Win64/pull/185)
am Commit
[`de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9`](https://github.com/ixylon88/Descent-Win64/commit/de9bcd47f7972bf0e4f88f4d3de4bf648a481fe9)
um tatsächlich erfasste Lebenszeit- und Ankerstempel erweitert.
[Detailvertrag mit Quellstellen und Reproduktion](../file-formats/D1_VISIBILITY_PRODUCER.md).

## Lebenszeit im eng begrenzten Beobachtungspfad

Win64 behält in diesem gepinnten Pfad die Slots der platzierten
Level-Roboter zwischen Reset/Neubindung bei. Dynamische Objekte werden
hinter dem Level-Präfix angehängt. Eine inaktive Leiche liefert keinen
neuen KI-Datensatz; der Slot wird in diesem Pfad nicht neu belegt.
Homing-Referenzen ohne tatsächlichen KI-Körper sind keine auswählbaren
Beobachtungsobjekte. Der Beobachter speichert daher eine native
Generation für die gebundene Level-Lebenszeit und eine gesonderte
Aufnahme-Epoche. Die Generation ändert sich bei Reset/Neubindung; eine
frische Aufnahme ohne Reset ändert nur die Epoche. Alte Zeilen
behalten ihre Identitäten. Beide Zähler sind lokal, ohne Wraparound:
bei Erschöpfung darf keine neue Aufnahme begonnen werden. Eine
globale logische Objektidentität wird nicht behauptet.

## Stempel am tatsächlichen Durchlauf

Der externe Treiber darf genau einen Stempel für den nächsten
`MoveRobots`-Durchlauf bereitstellen. Bereits belegte oder ungültige
Stempel werden abgelehnt. Beim Eintritt in den wirklichen Durchlauf
wird der Stempel verbraucht – auch wenn der ausgewählte Roboter nicht
aktualisiert wird. `UpdateRobot` übernimmt ihn unmittelbar mit der
tatsächlich erreichten Route. Fehlende Stempel bleiben null, ohne
Rückrechnung aus dem nativen Zähler. Der Export ist erst nach Ende
der Aufnahme zulässig. Keine Speicher-/Dateioperation im KI-Aufruf,
keine zusätzliche Sichtabfrage und keine Veränderung der Gameplay-Regeln.

![Einmalige native Versuchszuordnung und tatsächlicher Beispielbefund](figures/d1-visibility-producer.svg)

Diesmal stammen die drei nativen Zeilen aus einem **wirklich
ausgeführten C++-Test des Win64-Kerns** (künstlicher Korridor), nicht
aus einer vollständig erfundenen JSON-Datei. Der unabhängige
Python-Adapter validiert den Export mit einem separat definierten
Versuchsplan und bezeugter Testkonstruktion. Native Zähler 0, 1, 2
bleiben genau diese Zähler. Nur Zeilen 0 und 2 sind den Schritten
17 und 18 zugeordnet. Die tatsächliche Zeile 1 ist unzugeordnet;
Schritt 19 fehlt im Planvergleich. Beide Lücken bleiben erhalten.

Die Eingabe- und Startzustandsbeschreibung dieser Testvorrichtung
ist ausdrücklich begrenzt; ein vollständiger Eingabecodec für
FlightSimulation, die reale Ressourcenerfassung und der DOS-Beobachter
sind noch nicht implementiert. Auch die native Win64-Spielzeit wird
noch nicht als DOS-GameTime ausgegeben.

## Lokale Belege

- GCC 14.2.0, C++17, strikte Warnungen: tatsächlicher portabler
  C++-Test bestanden. Vier Varianten der 32-Schritte-Probe; im
  erfassten Modus jetzt auch die vorbereiteten Versuchsanker.
- 3 Source-Header-Prüfmethoden (85 Einträge des detached Teilindex).
- Python 3.12.16: 20 neue Adapterprüfungen, 65 bisherige Zuordnungs-
  und 49 v1-Prüfungen bestanden. Export über echte Dateieingabe und
  generische Join-/Projektionspfade unabhängig abgeglichen.
- Das SVG wurde mit Inkscape 1.4 gerendert und visuell geprüft.
  Exakte Git-Blob-IDs für die tatsächlich benutzten Fassungen geprüft.

Kein neuer bestätigter DOS-Fehler, keine neuen Bug-Issues und keine
Spielstand-Schreibfreigabe. Der Win64-PR bleibt experimentell, gegen
den mittlerweile weiterentwickelten dev-Branch noch nicht integriert.
Keine reale Mission, Windows-Paketierung, DOS-Lauf oder vollständige
Nichtbeeinflussung von Zeit-/RNG-Zuständen behauptet. Als Nächstes
die tatsächlich angewendeten produktiven Eingaben und native
Spielzeit qualifizieren und die inneren FVI-Aufrufgrenzen erfassen.

**Fortsetzung:** [Produktive Eingaben, Zeit und differenzieller
Speicherzustand](D1_EINGABEN_ZEIT_UND_SPEICHERZUSTAND.md).
