# Erzeugte Roboter: Schaden, Tod, Nachkommen und Boss-Verstärkung

[Technisches Messprotokoll und Reproduktion](../file-formats/D1_NATIVE_GENERATED_ROBOT_OBSERVER.md) · [PR #338](https://github.com/ixylon88/DescentMaster-Revival/pull/338).

![Drei unterschiedliche Erzeugungswege und ihr Lebenszyklus](figures/d1-native-generated-robot.svg)

## Der Abschuss beendet nicht sofort die Objektidentität

Der künstliche Fabrikroboter besitzt zunächst vier Schildpunkte. Zwei echte Lasersalven bringen ihn auf zwei bzw. genau null Schildpunkte, erst die dritte tötet ihn. Bei Tick 58 ist der Rumpf noch sichtbar, der Morphkontext noch vorhanden; ab 59 ist die Morph-Phase abgebrochen. Der unsichtbare Verzögerungstimer läuft schon im Abschusstakt. Erst Tick 72 erzeugt die zweite Explosion, zwei Nachkommen und ein Trümmerteil. Die Identität des Elternobjekts bleibt erhalten, auch wenn der Rumpf bei Tick 87 verschwindet. Die bewegliche Explosion hat einen eigenen Zeitgeber. Ein Kill ist folglich weder eine Rumpfentfernung noch eine Geburt.

Besonders anschaulich ist die Reihenfolge: Slot 6 = Fabrik, Slots 7 und 8 = Nachkommen von 6, Slot 9 = zweite Fabrik. Die letzten drei haben denselben Typ 3, aber die Nachkommen besitzen im künstlichen Datensatz einen anderen Radius und einen anderen Erzeuger als der spätere Fabrikroboter. Ein DIFF, das nur Robotertyp und Anzahl speichert, kann das nicht rekonstruieren. Der aktuelle Native-Checkpoint unterscheidet beide Varianten und speichert die tatsächliche Reihenfolge. Das ist noch kein Dateiformat.

165-mal wurde nach dem vollständig ausgeführten Tick ein neuer Flug aufgebaut und geladen, im Vergleich zu einem nie gespeicherten Kontrollflug. Jede Grenze einschließlich Schaden, Nullschild, Tod, Zerfall, Nachwuchs, zweiter Fabrikgeburt und Rumpfentfernung wird geprüft. Drei absichtlich beschädigte Varianten werden abgewiesen. Bereits konsumierte Geräusche sowie die vor dem Entnehmen gespeicherten Kill-/Geburtsberichte werden beim Restore nicht erneut ausgegeben.

## Der Boss zählt zur Fabrikquote, die Nachkommen nicht

Der zweite Korridor hat 15 Fabriken und einen Superboss. 14 Fabriken erzeugen ihre Roboter bei Tick 211. Die letzte Fabrik erreicht bei Tick 240 die halbe Cliplänge. Der Boss erzeugt bei Tick 241 den fünfzehnten Roboter, noch bevor die Station verarbeitet wird; deren Formation bleibt eingefroren. Alle fünf Morphkontexte sind zu dieser Zeit belegt, daher startet der Helfer direkt als fertiger Rumpf. Bei Tick 482 entsteht ein weiterer Helfer, diesmal mit Morph. Die Fabrik bleibt trotz 16 erzeugter Roboter eingefroren.

Das sind unterschiedliche Zähler: Fabrik und Boss erhöhen den Herstellungszähler M; direkte Nachkommen nicht. Die Fabrik darf nur bei M < K + 15 (K = registrierte Kills) weiterarbeiten. Boss-Gating unterliegt dagegen einem eigenen Zähler lebender Boss-Helfer, dem Objektbudget und Platzbedingungen. Der historische Vergleich belegt dieselbe Trennung der globalen Statistik von der direkten Ei-Erzeugung. Der Grenzfall der Boss-Helferzahl und ihr verzögerter Tod werden noch gesondert gemessen. Bosse sind am neuen Pin weiterhin bewusst vom Checkpoint ausgeschlossen, bereits vor der ersten Geburt.

Die beiden Win64-Checkpoint-Bugs aus #337 wurden inzwischen mit #244 behoben; die weiteren PRs #245–247 ergänzten die neuen Owner. Die alten Spezialfälle wurden in diesem Schritt nicht erneut ausgeführt. DROP-01 (historischer Ei-Radius), KI-13 (doppelte Boss-Zielliste) und KI-18 (Statistik trotz fehlgeschlagener Fabrikallokation) sind bereits mit den entsprechenden DOS- und Win64-Issues erfasst; keine neu belegte eigenständige DOS-Fehlerursache. Alle Messwerte stammen aus künstlichen, datenfreien Win64-Kernläufen, nicht aus DOS oder der kommerziellen Kampagne.
