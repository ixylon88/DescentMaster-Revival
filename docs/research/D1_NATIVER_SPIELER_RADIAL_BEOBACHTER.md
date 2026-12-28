# Radialer Spielerschaden, Unverwundbarkeit und Eintritt in die Todessequenz

Ergänzung zur [Empfängerbeobachtung](D1_NATIVER_RADIALER_EMPFANG_BEOBACHTER.md)
und zum [technischen Protokoll](../file-formats/D1_NATIVE_PILOT_RADIAL_OBSERVER.md).
Der Versuch verwendet dieselben künstlichen Räume und acht Roboterslots,
keine Originalressourcen. Beide echten EXP-02-Aufrufe des radialen
Roboterschusses erfolgen in Tick 1. Je Aufruf: Schaden 6,25Q=409600,
Impuls in z=136531, Q=65536. Der Positionswechsel erfolgt nicht schon
im Geburtstick. Die zwei separat beobachteten Aufrufe ermöglichen eine
präzise Trennung zwischen Schildwert, Todesflag, physikalischer
Bewegung und Todessequenz.

![Schildgrenze, Impuls, Schutz und Zeitablauf](figures/d1-native-pilot-radial.svg)

Exakt null ist überlebbar. Ein einziger negativer Rohwert (-1) ist
bereits tödlich. Wird der Spieler beim ersten Aufruf tödlich getroffen,
verliert er beim zweiten keine weiteren Schildpunkte und sieht keinen
zweiten Schadensblitz; der zweite physikalische Impuls wirkt dennoch.
Der rote Paletteintrag beträgt nach einem akzeptierten Treffer
(24,-3,-3), nach zwei (30,-6,-6), begrenzt auf 30. Unverwundbarkeit
verhindert Schildabzug und Schadensfärbung, nicht den Impuls.
Die Todesflagge wird unmittelbar sichtbar, die Todessteuerung
initialisiert sich erst am Tickende, mit verifiziert freier Kameraposition.
Drei Leben bleiben in allen 16 Ticks erhalten; keine Ghostphase,
Ausrüstungsabgabe oder Wiedergeburt untersucht.

Mit den künstlich vorgegebenen Startzeiten s=t1-30Q bzw.
s=t1-30Q-1 ist die angezeigte Restzeit beim Treffer exakt 0 bzw. -1.
Beide Aufrufe sind noch geschützt, da das Flag erst nach den
Aufrufen am Tickende gelöscht werden kann. Bei Gleichheit bleibt
es noch bis zur Ablaufprüfung am Ende von Tick 2 gesetzt; der Startzeitwert bleibt
erhalten. Kein Treffer nach der Flaglöschung in dieser Konfiguration.
DOS prüft die Ablaufgrenze vor der Zeitfortschaltung und dem
Objektdurchlauf; die Phasen sind getrennt zu vergleichen, auch wenn
die Treffer in diesen Anfangszuständen statisch denselben Schutz haben.

## DMG-01: Unerreichbarer blauer Trefferblitz

Im historischen COLLIDE.C kehrt die Schadensfunktion mit
gesetztem Unverwundbarkeitsflag sofort zurück. Die nachgeschaltete
zweite Abfrage desselben Flags kann niemals wahr sein; der ausdrücklich
kommentierte blaue Trefferblitz ist unerreichbar. Win64 hat keine
solche tote Verzweigung und bestätigt stattdessen das tatsächlich
erreichbare Verhalten (kein Schaden, kein Farbblitz). Ob ein blauer
Blitz gewollt war, ist damit nicht aus der tatsächlichen Spielausführung
geklärt. [DOS #106](https://github.com/ixylon88/Descent/issues/106)
und [Win64 #231](https://github.com/ixylon88/Descent-Win64/issues/231)
halten die Entscheidung fest: unerreichbaren Code bereinigen oder
eine ausdrücklich gewählte visuelle Verhaltensänderung für patch15a
definieren. Kein weiterer aktueller Port-Bug behauptet.

Für den späteren logischen Speicherzustand ist wichtig: Schutzflag,
Startzeit, Schildwert, Todesflag, Todesphase, Impuls und Palette sind
nicht austauschbar. Die Beobachtung belegt keinen vollständigen
Restore-Vertrag. 224 neue Zustands- und 112 Report-Präfixvergleiche,
63 lokale Vergleichsmutationen; sieben Resets. Optimiert und fail-fast
UBSan erfolgreich; 46500/23070/194 kumulativ je Build. Alle bisherigen
Beobachter erneut ausgeführt. Kein echter DOS-/Windows-Spieldurchlauf,
keine Änderung am Spielkern oder Speicherformat.
