# Fortsetzung von PR #294 – Feldgültigkeit und verschachtelte FVI-Messdatensätze

[Voriger Schritt: innere FVI-Aufrufgrenzen und logischer Diff](D1_INNERE_FVI_GRENZEN_LOGISCHER_DIFF.md).
[Technische Detailreferenz, Quellanker und reproduzierbare Prüfungen](../file-formats/D1_FVI_FIELD_VALIDITY_AND_NESTING.md).
DOS-Referenz [f6fb1c30](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
Win64-Referenz [ebd9561](https://github.com/ixylon88/Descent-Win64/tree/ebd9561782520c944d4ccf215f340132dc876221).
Die DOS-Forschung geht vor; keine Änderung an Win64 oder dessen
Beobachter-Entwurf #185 während der reproduzierbaren Build-Arbeit.

## 1. Beschrieben, vorhanden und fachlich gültig sind verschiedene Aussagen

![Feldgültigkeit: vorhandene Rohwerte, nicht beschriebene Felder und Herkunft](figures/d1-fvi-field-validity.svg)

Beim historischen BAD_P0-Rückgabepfad werden Typ, Startpunkt und
behauptetes Startsegment beschrieben; Seite und Objekt werden sogar
beide ausdrücklich auf null gesetzt. Null bedeutet hier nicht
„getroffenes Objekt 0“. Wandnormale, Segmentlisten-Zähler und Liste
werden dagegen bei diesem Rückgabepfad überhaupt nicht beschrieben.
Bei normaler Rückkehr schreibt fvi_sub den Zähler zunächst
**unabhängig** von FQ_GET_SEGLIST. Die Liste selbst wird nur bei
angeforderter Liste beschrieben. Eine Liste mit Zähler 0 kann auch
einen physisch zuvor beschriebenen ersten Speicherplatz besitzen;
dieser liegt dann außerhalb der logischen Liste.

Bei gewöhnlicher Rückkehr übernimmt der Wrapper auch die globalen
Wand-/Objektfelder. Nicht alle Globals werden beim äußeren Eintritt
zurückgesetzt, und ein verlorener rekursiver Kandidat stellt
nicht sämtliche Wandfelder wieder her. Das ist der bereits bekannte
FVI-04-Befund ([DOS #36](https://github.com/ixylon88/Descent/issues/36)).
Zusammen mit dem Radius-null-Retry ([DOS #39](https://github.com/ixylon88/Descent/issues/39))
ergibt sich: Der gemeldete Typ alleine beweist nicht, dass Punkt,
Segment, Seitenidentität und Normale gemeinsam aus einer Abfrage
bzw. demselben ausgewählten Kontakt stammen.

Ein geschriebenes Feld erhält daher einen Rohwert nur dann,
wenn dieser wirklich beobachtet wurde. Zusätzlich dokumentieren
wir die Bedeutung (aktiv, inaktiv, ungeklärt, behauptet) und die
tatsächlich bekannte Herkunft. Die Quelltextanalyse der DOS-Seite
ist keine Messung von Bytes. Für nicht beschriebene oder unklar
initialisierte Felder erzeugen wir keine scheinbar plausiblen Werte.
Der bisherige BAD_P0-Befund bleibt in
[DOS #37](https://github.com/ixylon88/Descent/issues/37) verfolgt,
die fehlerhafte Listen-Kopiergrenze in
[DOS #49](https://github.com/ixylon88/Descent/issues/49).

Ein zusätzlicher bemerkenswerter Punkt: `fvi_nest_count` zählt
rekursive Eintritte fortlaufend, ohne beim Rücksprung
reduziert zu werden. Die Folge Wurzel, Kind A, Kind B nach Rückkehr
von A und neue Retry-Wurzel ergibt die abstrakten Paare
(Zähler,Tiefe) (0,0), (1,1), (2,1), (3,0). Der Retry beginnt also
bei Tiefe null, aber nicht mit Zähler null. Beim NONE-Pfad ohne
aufgelösten Raum wird der nicht-null-Zähler für die Listenbehandlung
benutzt. Diese Zusatzqualifikation gehört zum bestehenden Retry-Audit,
nicht zu einem neu nachgewiesenen unabhängigen Laufzeitfehler.

## 2. Eine Abfrage ist ein Baum und keine Folge beliebiger Treffer

![Tatsächlich verschachtelte Besuche und eine künstliche Aufzeichnungsgrenze](figures/d1-fvi-nested-prefix.svg)

Ein tatsächlicher Aufruf enthält einen oder mehrere Pässe, jeder
Pass enthält verschachtelte Besuche. Die Rückkehr eines Kindbesuchs
ist ein Ereignis des Kindes; die Übernahme oder Nichtübernahme
seines Ergebnisses ist ein Ereignis des Elternbesuchs. Ein neuer
Pass erhält seine eigene Wurzel und behält unter Umständen eine
bereits gefüllte native Besuchsliste.

Für die Diagnose nutzen wir lokale Scope-IDs, Elternreferenzen,
Ereignisnummern und tatsächliche Abschlussgründe. Das macht die
Baumstruktur auch in einer flachen, begrenzten Ereignistabelle sichtbar.
Die in #294 erfassten 1028 inneren Ereignisse werden dadurch zu
206 Bereichen (Fälle, Abfragen, Pässe, Besuche). Kein Zugriff auf
einen nicht ausgeführten Kindbesuch, keine künstliche Ergänzung
eines Rückgabewertes. Die separate öffentliche Ausgabe beendet
den Fall; ein nur vorhandener innerer Rückgabewert beweist diese
Beobachtung nicht.

Die drei Räume 0,1,2 des tatsächlichen Wandtreffer-Falls werden
besucht, aber als Bewegungspfad liefert die Abfrage [0,2]. Der
innere Beobachter enthält lediglich Pfad-Zähler, nicht die tatsächlichen
Listenelemente. Wir übernehmen allein den separat beobachteten
öffentlichen Pfad, statt ihn aus Besuchen zu errechnen.

Die lange Punktabfrage mit 99 Besuchen und 98 Abbruch-Rückgaben
ist ein **vollständig beobachteter algorithmischer Abbruch**,
kein Überlauf des Diagnosespeichers. Umgekehrt bedeutet eine
unvollständige Messung nicht, dass das Spiel abgebrochen hat.
Alle 1052 möglichen Präfixgrenzen aus den 24 Fällen wurden
unabhängig projiziert, einschließlich der Grenze unmittelbar
vor der extern beobachteten Fallbeendigung. Sie verändern keine
schon erfassten Ereignisse und schließen keinen noch offenen Bereich.
Diese künstlichen Schnitte sind keine tatsächlich verlorenen
Laufzeit-Messdaten.

## 3. Tatsächlicher Feldursprung beim Radius-null-Retry

Im bewusst extremen, künstlichen Retry-Fall aus #294 lautet
Ereignis 7 Wall, Ereignis 8 liefert noch keinen Raum, Ereignis 13
meldet None bei z=10 (Raum 0), Ereignis 14 übernimmt ausgewählte
Felder. Das finale Ereignis 15 berichtet weiterhin Wall. Die
Quelle für Typ, Normale und Seite ist das beobachtete Ereignis 8;
Punkt und Raum kommen aus Ereignis 13. Diese Zuordnung bleibt am
finalen Datensatz erhalten. Beim Gegenversuch mit Wall-Retry stammen
auch die Wandfelder aus dem Retry. Die Diagnose macht diesen
Unterschied sichtbar, ohne den historischen Rückgabewert zu korrigieren.
Die Rohwerte selbst beweisen keine Erreichbarkeit mit normalen
Schiffs- oder Roboterradien.

## 4. Verifikation und Ausblick

Die beiden tatsächlichen C++17-Builds des portablen Win64-Kerns
mit und ohne temporäre Instrumentierung wurden frisch ausgeführt.
Alle 24 öffentlichen Ausgaben (inkl. Callback-Zahlen) stimmen
überein; die beiden TSV-Dateien stimmen außerdem bytegenau mit
den #294-Ergebnissen überein. GCC 14.2.0, Python 3.12.16:
18 exakt geprüfte Git-Blobs, 168 Quellanker,
18 neue Feld-/Scope-Prüfungen, 1052 Präfixkontrollen, 22
abgelehnte widersprüchliche Ereignisfolgen und 31 zusätzliche
reine DOS-Quellvertrags-/Zähler-/Listenmodellprüfungen.
Die 119 bisherigen #294-Kontrollen und 134 ältere
Producer-/Zuordnungs-/Schemaverifikationen, 4 frühere Rechenprüfungen
sowie die 36 Prüfungen des vorhandenen #293-Exports bestanden
erneut (letzterer Export wurde nicht neu erzeugt).
Beide Abbildungen mit Inkscape 1.4 gerendert und visuell geprüft.

Keine historischen DOS-Läufe, keine Behauptung neuer Bugs, keine
Änderung an Win64, Speicherformat oder Beobachtungsversion 1.
Der Forschungstext bleibt eine verlinkte kleine Fortsetzung.
Als Nächstes: die tatsächlich beobachtbaren DOS-Schreibstellen
und Ein-/Ausgangsgrenzen gegen die Ziel-ABI qualifizieren, dann
einen kleinen originalquellennahen DOS-Messzeugen planen,
der unbeschriebene Daten nicht liest und die Entscheidungen nicht
verändert. Erst später echte Laufzeitvergleiche und das
logische Speicherverfahren.

**Fortsetzung:** [DOS-FVI: konkrete Messstellen, Ziel-ABI
und begrenzter Messzeuge](D1_DOS_FVI_MESSSTELLEN_ABI.md).
