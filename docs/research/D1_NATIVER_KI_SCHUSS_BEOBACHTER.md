# Nativer KI-Schuss: Waffenmündung, Schussentscheidung und Geburtstick

[Technisches Protokoll und exakte Quellen](../file-formats/D1_NATIVE_AI_FIRE_OBSERVER.md).
Der Versuch verwendet Paket 34 mit künstlichen Korridoren,
zwei Mündungen, kurzer Lebensdauer; bei Schwierigkeit 4 ist
die Zielstreuung null. Bewegung des Roboters und Spielers
ausgeschlossen. Keine echten Ressourcen.

![Gültige Nullkoordinate, blockierte Mündung, tatsächliche Schussereignisse und Geburtstick](figures/d1-native-ai-fire.svg)

## KI-23: Verwechslung von Koordinate und Status

Die Mündung wird von Modell- in Weltkoordinaten transformiert:
bei unveränderter Ausrichtung beispielsweise z=-2+2=0.
Im tatsächlichen Versuch sind beide Mündungen in Raum 0
geometrisch gültig; Sichtklasse 2, fälliger Schuss, logisches Fire.
Trotzdem 120 Ticks ohne Schuss, Index 0, Feuerzeitgeber -131072.
Verschiebt man Roboter und Spieler gemeinsam um +1 in z,
gibt es unter sonst gleichen relativen Geometriebedingungen
9 tatsächliche Schussereignisse (1,9,17,47,55,63,93,101,109).
Im historischen Quelltext wird Auswahlstatus ebenfalls aus
(0,0,0) abgeleitet; dort unterbleibt der Schuss, anschließend
wechselt aber der Mündungsindex. In Win64 bleibt er dagegen
bei der Nullmündung hängen. Keine Aussage über die Häufigkeit
in Originalleveln oder einen DOS-Lauf. Eigenständige
[DOS #105](https://github.com/ixylon88/Descent/issues/105)
für patch15a und
[Win64 #229](https://github.com/ixylon88/Descent-Win64/issues/229)
für den Audit/Fix, noch keine Implementierung.

Eine tatsächlich von einer Wand blockierte erste Mündung
verhält sich anders: Index wechselt bei Tick 1 von 0 auf 1,
Feuerzeitgeber bleibt fällig, bei Tick 2 Schuss, Rückstoßpose
und Rücksetzen auf 8192. Kurzer Feuerabstand Q/8, nach je drei
Schüssen Q/2. Beim Öffnen von A bei Tick 80 feuern die beiden
Portalvarianten erstmals; kurze Mündung immer in Raum 0
(Sichtstrahl zuvor blockiert), künstlich lange Mündung zuvor
ungültig, danach in Raum 1. Roboter selbst bleibt in Raum 0.
Der deaktivierte Feuer-Kontrolllauf zeigt ebenfalls logisches
Fire ohne einen Schuss.

## Geburtstick und tatsächlich gespeicherter Zustand

Die Projektilphase läuft noch im Erzeugungstick. Der erste
Schuss beginnt bei z=65536+32768 und endet Tick 1 bei
z=100488, life=3004, Eigentümer 0, Raum 0. Die Lichtdauer
ist bereits 20753, Flash-Alter 1092 am ursprünglichen
Mündungspunkt. Tick 4 ist der künstlich kurzlebige Bolzen
ohne Treffer gelöscht; der nächste nutzt denselben Slot.

Die Geschwindigkeit wird auch ohne Kollision aus dem
gerundeten Bewegungsschritt rückgerechnet; die Rohwerte
131071,131011,130951 für die ersten drei Ticks sind exakt
durch eine unabhängige ganzzahlige Rekurrenz bestätigt.
Nicht einfach nominale Waffengeschwindigkeit oder Position
der Mündung auf einen gespeicherten Tickendzustand übertragen.

Sechs Läufe zu je 120 Ticks, 24 tatsächliche Schüsse in den
Hauptläufen, getrennte Zustands-/Reportpräfixe, sechs
Mutationen; optimiert und UBSan identisch. Noch keine
tatsächlichen Treffer, Schäden, Originaldaten, Ausgabe
über den Renderer oder Wiederherstellung.
