# Beschädigte und explodierende Wände: unabhängige native Fortsetzung

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_BLAST_WALL_CONTINUATION_OBSERVER.md) · [Vorheriger Versuch](D1_NATIVER_FORTSETZUNGS_BEOBACHTER.md)

Eine Wand kann bereits passierbar sein, obwohl sie noch so aussieht wie vor der Zerstörung. Zwei gleichzeitig explodierende Wände können außerdem dieselben einzelnen Wandzustände besitzen und dennoch einen anderen weiteren Spielverlauf verursachen. Die Reihenfolge ist also Teil des logischen Zustands, nicht nur eine Frage der Dateiorganisation.

![Bildhistorie, Passage, Effektordnung und Druckwellen](figures/d1-native-blast-wall-continuation.svg)

## A. Zustand, der sich nicht aus den Trefferpunkten ableiten lässt

Künstlicher Korridor mit drei Räumen, zwei verbundenen Seiten pro Wand und fünf Bildstufen. Nach abgeschlossenem Tick 1 trifft kontrollierter Schaden von 80Q die Wand (Q=65536). Sie besitzt noch 20Q Trefferpunkte, Bild 3 und ist nicht passierbar. Der unabhängige Beobachter speichert diesen Zustand über die tatsächliche CaptureCheckpoint-Funktion. Die Quelle wird vernichtet und eine frische Spielinstanz wiederhergestellt. Ein weiteres Schadensquant von 1 (nicht einem ganzen Schildpunkt) zerstört die Wand. Im Vergleich wird mit einem einzigen Treffer von 80Q+1 dasselbe HP-Ergebnis 1310719 erreicht.

Beide Seiten sind sofort passierbar und geben anhaftende Objekte prinzipiell frei. Die vorherige Bildstufe bleibt dagegen bis einschließlich Alter 3Q/4 erhalten: 3 aus der Vorschädigung, -1 (Grundbild) beim direkten Treffer. Erst darüber wechseln beide auf Bild 4 (letztes Bild). Die Schiff-, Schild-, Effekt- und weiteren beobachteten Spielzustände stimmen zwischen den zwei Schadensgeschichten überein. Das frühere Wandbild muss für grafische Äquivalenz erhalten bleiben; ein Renderer wurde nicht ausgeführt.

| Tick | Alter (roh) | Bild gestuft / direkt | Lebende Feuerbälle |
|---:|---:|---:|---:|
| 1 | 0 | 3 / -1 | 0 |
| 12 | 12015 | 3 / -1 | 1 |
| 46 | 49152 | 3 / -1 | 18 |
| 47 | 50244 | 4 / 4 | 18 |
| 61 | 65536 | 4 / 4 | 32 |
| 180 | 65536 | 4 / 4 | 0 |

Der Wiederherstellungsversuch umfasst den beschädigten Zustand, die gerade gebrochene Wand und fünf weitere Grenzen (46/47/61/120/180). Kontrollierter Kontakt über die öffentliche API, keine künstliche Rekonstruktion des Projektilflugs. Alle tatsächlichen nachfolgenden Flugticks laufen durch den Win64-Kern. Die 32 Feuerbälle entstehen entsprechend der unabhängig berechneten quadratischen Zählfunktion N(A)=floor(32 floor(A²/Q)/Q). Größe, Alter einschließlich Geburtstick, Segment, Clip und Reihenfolge werden separat geprüft, ebenso das Verschwinden nach 2Q Lebenszeit. Ein geordneter Sound-Datensatz bleibt konsumierbar.

## B. Die Reihenfolge ändert den Spielverlauf

Die weiter entfernte Wand 1 und die nahe Wand 0 werden zum selben Zeitpunkt zerstört. Die ununterbrochene Referenz sowie die korrekt wiederhergestellten Instanzen behalten [1,0]. Eine bewusst abweichende, aber gültige Wiederherstellung vertauscht ausschließlich diese Liste zu [0,1]. Alle Einzelzustände und beobachtbaren Projektionen vor dem ersten Tick sind gleich. Das ist keine Fehlermeldung im Port: Es ist ein kausaler Kontrollversuch.

Bei den ersten Feuerbällen in Tick 12 sind die Segmente 2,1 gegenüber 1,2 angeordnet. Auch die Position des zur selben Wand gehörenden Feuerballs ist unterschiedlich: Die zwei jeweiligen Zufallsziehungen werden anderen Wandflächen zugewiesen. Bereits in diesem Tick ändern sich Bewegungs- und Schildzustand. Die korrekt wiederhergestellten Instanzen stimmen bis Tick 182 mit der ununterbrochenen Referenz überein; eine wird nach jedem Tick bis 181 neu angelegt. Beide Wandexplosionen enden bei Tick 61, aber die Wirkungen bleiben erhalten.

| Tick | Schild [1,0] / [0,1] (roh) | Schiff z [1,0] / [0,1] (roh) |
|---:|---:|---:|
| 12 | 6373066 / 6487543 | 1841591 / 1836010 |
| 46 | 6325836 / 6217837 | 1928844 / 1878907 |
| 61 | 6200972 / 6141464 | 1954784 / 1917459 |
| 180 | 6200972 / 6141464 | 2016322 / 1951472 |

Zwei noch nicht konsumierte Stereo-Cues bleiben auch nach dem Verschwinden der Effekte erhalten. Eine erneute Wiederherstellung nach ihrer Entnahme erzeugt keine Wiederholung. Fünf ungültige Zustände werden abgewehrt: fehlende oder doppelte aktive ID, verfrühtes Endbild, verfrühter Sound, unmögliches Alter um eine Q16.16-Einheit. Der jeweils frische Kandidat bleibt beobachtbar unverändert; korrekter Retry gelingt.

## Historische Relevanz und nächste Grenze

Im historischen DOS-Code werden beide Wandseiten sofort als zerstört markiert. Die separate, aufsteigend verarbeitete Explosionsliste enthält Zeit und Ausgangsseite, erzeugt positionsabhängige Zufallsfeuerbälle und jedes vierte Mal eine Druckwelle. Die alte v7-Speicherung übernimmt Texturen, Wandzustand und aktive Türen, nicht aber diese Liste. Genau das ist bereits **WST-01 [DOS #88](https://github.com/ixylon88/Descent/issues/88)**. Der native Versuch zeigt, dass dieser Verlust grundsätzlich spielrelevant sein kann, jedoch keinen konkreten Originallauf oder die Gleichheit der DOS- und Win64-Zufallsfolgen. Kein zusätzlicher bestätigter DOS-Bug; die gesonderte Kapazitätsgrenze WST-03 #89 wurde nicht getestet.

Für ein differentielles logisches Savegame gilt: stabile Paaridentität, Trefferpunkte, Ausgangsseite, gegebenenfalls das gehaltene Bild, Fortschritt, *geordnete* Folge aktiver Explosionen, Zufallszustand, noch lebende Effekte und konsumierbare Cue-Daten bewahren oder äquivalent rekonstruieren. Nicht nach ID sortieren. Keine Formatfestlegung und keine Annahme, dass gleiches Bild gleiche Physik bedeutet.

Neue Prüfungen: 735 explizite Fortsetzungsvergleiche, 193 erfolgreiche Loads (davon eine valide Gegenprobe), 5 abgelehnte Restores; alle bisherigen Fälle laufen erneut. Linux x86-64, GCC 14.2.0, optimiert und UBSan erfolgreich, Ausgabe bytegleich. Keine privaten Workflows, Originaldaten, realen DOS-/Windows-Spiel- oder Datei-Reloads. Keine Engineänderung. Keine tatsächlich haftende Leuchtfackel erzeugt; ihre weitere Behandlung ist ein eigener Versuch, sobald [Win64 #239](https://github.com/ixylon88/Descent-Win64/pull/239) integriert und gepinnt ist. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) offen.
