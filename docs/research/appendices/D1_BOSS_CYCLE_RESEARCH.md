# Boss-Zyklus, Tarnphase, Todesrolle und Helfererzeugung

[Formatvertrag](../../file-formats/D1_BOSS_CYCLE_RESEARCH.md) · [Reproduktion](../../../modern/tools/D1_BOSS_CYCLE_RESEARCH.md) · [Win64 #320](https://github.com/ixylon88/Descent-Win64/issues/320)

![Boss-Zeitgeber und divergierende Tarnphase](../figures/d1-boss-cycle.svg)

## Experiment

Am unveränderten, gepinnten Win64-#317-Kern wurden künstliche Räume mit gewöhnlichem Boss bzw. Superboss verwendet. Es handelt sich nicht um einen Originalminenkampf. Die drei echten Laserkontakte im lebenden Versuch erfolgen bei Tick 32, 62 und 172. Tarnbeginn 33, Teleport 173 und 294, reguläres Ende nach Tick 453, zweite Tarnung 1086. Die Raumliste bleibt geordnet und darf den Eintrittsraum zweimal enthalten. Ein Treffer beim Teleport bleibt zunächst ausstehend; der Abschuss verschiebt den Teleport-Zeitstempel nochmals um vier Sekunden zurück.

Sei $Q=65536$. Nur innerhalb des mittleren Drittels der Tarnphase ist die Teleportentscheidung freigegeben; alle relevanten Zeitvergleiche sind strikt. Treffer und Schuss verändern den letzten Teleportzeitpunkt um $-2Q$ bzw. $-4Q$, nicht die globale Simulationszeit. Der Superboss erzeugt im lebenden Versuch bei 181, 362, 543, 724, 905 und 1086 je einen Helfer. Sein Gate-Zufallszustand ist getrennt von Teleport und Todesblitzen.

## Todesrolle

| Versuch | Tod | Stimme | Übergabe an Explosion/Reaktor | Rumpf entfernt |
|---|---:|---:|---:|---:|
| Früh | 12 | 212 | 373 | 402 |
| Spät | 311 | 511 | 672 | 701 |
| Gate gleichzeitig fällig | 182 | 382 | 543 | 572 |

Pro Rolle entstehen 137 kleine Blitze, mit jeweils unabhängiger Geburtsposition und verbleibender Lebensdauer. Die Objekte bleiben beim Verschwinden des Bossrumpfs teilweise vorhanden. Die Stimme überspringt die Zufallsziehung für den Blitz dieses Ticks; erfolgreiche Blitze haben weitere Ziehungen für Größe, Richtung und Tonentscheidung. Beim terminalen Tick beginnt der Reaktor-Countdown, und zwei Türöffnungen erfolgen genau einmal. Während der nichtterminalen Rolle darf der Superboss weiterhin Helfer erzeugen. Das Gate bei Tick 543 im dritten Versuch wird trotz Fälligkeit übersprungen (bekannte Win64-Entscheidung [#252](https://github.com/ixylon88/Descent-Win64/issues/252)). Die späte Rolle passiert die Zehn-Sekunden-Grenze ohne die früher fehlerhafte Zurückweisung [#291](https://github.com/ixylon88/Descent-Win64/issues/291).

## Neuer Fehler: Tarnzustand nach Laden während der Todesrolle

Der gezielte Gegenversuch erzeugt zuerst einen nichttödlichen Treffer, Tarnbeginn bei 13 und tödlichen Treffer bei 101. Die Tarnphase endet rechnerisch bei Rohwert 472951, Tick 433. Der laufende Boss-Controller erhöht während der Todesrolle seine Uhr, prüft das normale Tarnende aber nicht mehr. Beim neuen nativen Kandidaten wird aus der Uhr und dem Endzeitpunkt dagegen erneut die Tarnung abgeleitet.

| Tick | Ununterbrochen | Neu wiederhergestellt |
|---:|---|---|
| 101/433 | getarnt | getarnt |
| 434 | getarnt | **enttarnt** |
| 435/462/491 | getarnt (gespeichertes Flag) | enttarnt (gespeichertes Flag) |

Ab 434 unterscheiden sich in der beobachteten Projektion genau die beiden Tarnflags (Controller und Zielobjekt). Die letzten Werte beschreiben Flags, keine Sichtbarkeitsmessung am schon entfernten Rumpf. Dies ist ein reproduzierbarer Win64-Speicherzustandsfehler [#320](https://github.com/ixylon88/Descent-Win64/issues/320); keine neue DOS-Fehlerbehauptung. Insbesondere ist eine reine Zeitdifferenz hier keine verlustfreie Darstellung. Entweder benötigt die Rekonstruktion eine hinreichende Phasenautorität oder es bedarf einer bewussten Änderung des ununterbrochenen Spielverlaufs. Das Speichern und Laden darf nicht heimlich eine solche Änderung bewirken.

## Ergebnis und Grenze

202 geprüfte Compilerabhängigkeiten, 4.265 gekoppelte Ticks in fünf positiven Lanes, 93 persistente positive Projektionen (inklusive zwei Tonzustellungsproben), zehn native und 520 unabhängige Ablehnungen. Sechs gesonderte Audit-Paare (zwei gleiche, vier abweichende) werden nicht als gültige Kandidaten ausgegeben. Die unabhängige Rechnung prüft Rohzeit, Ereignisse und Zufallsfortschreibung; die detaillierten Posen und Feuerzeitgeber bleiben exakt gebundene native Beobachtungen. Keine neue Windows-Render- oder DOS-Laufzeitbeobachtung, kein vollständiger nativer Disk-Spielstand, keine Freigabe zur Spielstandsbearbeitung. Für den nächsten Schritt bleiben der tatsächliche Reaktor- und Fluchtabschluss mit allen zugehörigen Zustandsbesitzern sowie die schrittweise Vereinigung der Feldgruppen wesentlich.
