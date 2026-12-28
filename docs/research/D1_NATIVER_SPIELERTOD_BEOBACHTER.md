# Vom tödlichen Treffer über die Schiffsexplosion zum neuen Schiff

[Technisches Protokoll](../file-formats/D1_NATIVE_PILOT_DEATH_OBSERVER.md),
[vorheriger Grenzwertversuch](D1_NATIVER_SPIELER_RADIAL_BEOBACHTER.md).
Drei künstliche Instanzen à 138 Ticks, echter tödlicher Roboterschuss
im ersten Tick. Die unabhängige Uhrrekurrenz ist
`T(n)=floor(nQ/60)-floor(Q/60)`, Q=65536.
Erst bei T>2Q explodiert das Schiff, also hier in Tick 122 und nicht
121. Zu diesem Zeitpunkt geht das Schiff ohne Änderung des
Zentrums vom vorherigen Tick in den Ghost-Zustand über, Impuls und
Rotationsgeschwindigkeit werden null. Leben bleiben bis zur
Bestätigung unverändert. Zwei künstliche Trümmerteile bewegen sich
schon im Entstehungstick, ebenso die abgelegten Gegenstände.
Eine separate Audio-Warteschlangenbeobachtung zeigt je genau einen
kleinen Feuerball-Sound (31) und einen Schiffsexplosions-Sound (11).
Keine Hardware-/Audiowiedergabe getestet.

![Strikte Todeszeitgrenze, Ghost, Ausrüstung und fehlender radialer Effekt](figures/d1-native-pilot-death.svg)

Bei bewaffnetem Piloten entstehen genau 20 Gegenstände einschließlich
einer Vulcan mit 200 Schuss; ohne Vulcan, aber mit 200 Schuss Munition,
22 Gegenstände einschließlich dreier Munitionsboxen. Die Reihenfolge
und alle Item-IDs sind einzeln bestimmt und geprüft, Restzeiten und
Animationszustand werden weitergeführt. Eine Variante mit ausdrücklich
deaktivierter Ausrüstungsabgabe erzeugt keinen Drop; diese Kontrolle
hat zugleich nur ein verbleibendes Leben und ist kein vollständiges
Arcade-Modell. Die Verlustmeldung für zwei Geiseln wird einmalig bei
der Explosion eingestellt, die eigentliche Geiselzahl bleibt bis
zur Bestätigung erhalten.

Erst die anschließende bestätigte Fortsetzung verbraucht ein Leben.
Bei zwei Leben wird das Schiff am Startpunkt mit 100Q Energie und
Schild sowie neuer Rookie-Ausrüstung wiederhergestellt. Schlüssel,
Score, Abschusszahl, Uhr und abgelegte Gegenstände bleiben erhalten;
Todestrümmer und Kamera gehören nicht zum neuen Schiff. Beim letzten
Leben endet das Spiel. Ein Fortsetzungsaufruf exakt bei 2Q wird
abgewiesen, eine Wiederholung nach akzeptierter Fortsetzung ebenfalls.

## Win64-Abweichung: Die radiale Wirkung der Spielerexplosion fehlt

DOS erzeugt bei Spielertod eine radiale Explosion mit den Spitzenwerten
50Q Schaden, 150Q Kraft und Radius 40Q, daneben eine gewöhnliche
Explosion ohne weiteren Radialschaden. Win64 verarbeitet im untersuchten
Pfad Sound, Ghost, Trümmer und Ausrüstungsabgabe, nicht aber den
Spieler-Radialschaden. Roboter 7 steht sichtbar bei (12Q,0,1,5Q) mit
exakt null Schild und unveränderter Geschwindigkeit, während das
Schiff bei (0,0,915163) explodiert. Die unabhängige schnelle Distanz ist
1111771 (etwa 16,96 Spieleinheiten); die bedingte Formel des historischen
Quelltexts ergäbe dort 1887087 Rohschaden (etwa 28,79 Schildpunkte).
Die native Beobachtung: null Schaden, null Geschwindigkeitsänderung,
kein weiterer Abschuss und Score unverändert 1234. Der DOS-Wert ist
aus der Formel, nicht aus einer ausgeführten DOS-Messung, und setzt
erfolgreiche Allokation/Sichtbarkeit voraus.

[Win64 #233](https://github.com/ixylon88/Descent-Win64/issues/233)
erfasst die Abweichung, [#183](https://github.com/ixylon88/Descent-Win64/issues/183)
bleibt übergeordnet. Kein neu belegter historischer DOS-Fehler.
Der historische Code setzt beim Tod den Objekt-Schildwert auf
1000Q separat vom Spielerschild; auch die Palette wird zurückgesetzt.
Dies ist eine weitere Quellenunterscheidung, keine Behauptung über
das sichtbare Verhalten eines DOS-Laufs. Die historische
Spielerexplosion ist gewollt, nicht mit EXP-02 zu verwechseln.
Optionaler Blau-Blitz (DMG-01): Präferenz für eine abschaltbare
grafische Fehlerbereinigung in [Win64 #231](https://github.com/ixylon88/Descent-Win64/issues/231)
notiert; Standard unverändert, DOS-Entscheidung separat.

828 neue Zustands- und 414 Report-Präfixvergleiche, 21 Mutationen,
je drei Reset-, vorzeitige Fortsetzungs- und getrennte Audiokontrollen.
Kumulative Zahlen pro Build 47328 / 23484 / 215; alle bisherigen
Fälle erneut ausgeführt und optimiert sowie mit fail-fast UBSan
bestanden, Ausgabe identisch. Keine Wiederherstellung aus einem
Spielstand, keine Originalressourcen, kein Spielkernpatch.
