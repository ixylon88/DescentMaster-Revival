# Zwei Explosionsaufrufe und ihre tatsächliche Wirkung

[Technisches Protokoll](../file-formats/D1_NATIVE_RADIAL_RECIPIENT_OBSERVER.md).
Der in #324 beobachtete doppelte Ablaufaufruf EXP-02 wurde nun
mit tatsächlichen Empfängern ausgeführt. Vier künstliche,
unabhängig erzeugte Win64-Kernläufe, keine Originalressourcen.

![Zwei Aufrufe, getrennte Empfängerfilter und Tod erst nach dem Treffer](figures/d1-native-radial-recipients.svg)

Der Schuss entsteht bei z=1,5, der Spieler steht bei z=13.
Mit Spitzenwert 12, Radius 24 und Distanz 11,5 ergibt sich in
jedem Aufruf Schaden 6,25. Der Schild sinkt innerhalb eines Ticks
100 → 93,75 → 87,5. Auch der Impuls wird zweimal übertragen;
rohe z-Geschwindigkeit 136531 → 273062. Das ist erstmals ein
tatsächlicher nativer Schadenszeuge für
[EXP-02 / DOS #48](https://github.com/ixylon88/Descent/issues/48)
und [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183),
nicht nur ein Zähler für Aufrufe oder Animationen. Die reale DOS-Ausführung
bleibt offen.

Empfänger mit derselben Robotertype bleiben verschont, selbst wenn
sie nicht der Urheber sind. Ein Ziel exakt auf der schnellen
Distanzgrenze wird ausgeschlossen. Das Ziel im Nachbarsegment verliert
3 Schildpunkte bei freiem Portal, aber keinen bei gesperrtem Portal.
Der Roboter mit Schild 8 erreicht zuerst exakt 0 und stirbt beim
zweiten Aufruf. Der Roboter mit Schild 4 stirbt bereits beim ersten
Aufruf; der zweite verändert noch seinen Impuls, aber nicht mehr
seinen Schildwert und nicht erneut den Abschusszähler. Ein dritter
erreicht erst nach dem zweiten Aufruf exakt 0 und bleibt aktiv.
Zwei Abschüsse werden gezählt, ohne Punkte für den Piloten.

Die tödlich getroffenen Hüllen verschwinden nicht sofort: Tick 15
beginnt die zweite Explosion, Tick 30 werden die Körper unsichtbar.
Der visuelle Effekt kann sie überdauern. Ohne definierten radialen
Effektclip werden weder die beiden radialen Effekte gespeichert noch
Schaden, Kraft, Todesfolge oder die zwei späteren Todeseffekte
unterdrückt. Die 38 verglichenen übrigen Tickprojektionen sind
identisch. Das ist keine simulierte Allokationsfehlschlagbedingung:
historisches DOS bindet die radiale Wirkung an eine erfolgreiche
Feuerball-Allokation; Win64 trennt hier logische Wirkung und
visuelle Speicherung. Der historische Unterschied war bereits im
statischen Audit vermerkt; kein zusätzlicher Fehler daraus behauptet.
