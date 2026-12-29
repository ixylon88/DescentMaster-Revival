# Boss-Lebenszyklus: Tarnung, Sprung, Treffer, Helfer und Tod

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_BOSS_LIFECYCLE_OBSERVER.md) · [PR #341](https://github.com/ixylon88/DescentMaster-Revival/pull/341)

![Zeitgeber, gleichzeitiger Sprung/Treffer/Gate/Schuss, Sterbephase und terminale Abweichung](figures/d1-native-boss-lifecycle.svg)

## Mehrere unabhängige Uhren

Die Tarnung dauert sieben Sekunden, nach zehn Sekunden Pause (jeweils strikte Grenze) oder bei einem vorgemerkten Treffer beginnt eine neue Tarnung. Nur im mittleren Drittel und bei mehr als acht Sekunden Teleportabstand darf der Boss springen. Ein Treffer unter Tarnung zieht zwei Sekunden von der letzten Sprungzeit ab; ein tatsächlich ausgelöster Boss-Schuss vier Sekunden. Hat der Sprung Vorrang, bleibt der Treffer bis zur nächsten erreichten Visite gespeichert. Die Gate-Uhr läuft getrennt davon.

Bei Schwierigkeit 4 und tatsächlichen Primärsalven bei 37/67/177 wurde bei Tick **181** genau diese Reihenfolge beobachtet: Teleport in Raum 5, Versuch und Geburt des ersten Helfers (Slot 6), Schuss. Der Treffermerker vom vorherigen Tick bleibt bestehen. Last_teleport=T(181)−4Q, Gate_last=T(181), bei Tick 182 Last_teleport=T(181)−6Q. Zweiter Sprung bei 302 in Raum 0. Die getrennte gewöhnliche Boss-Variante wiederholt diese Treffer-/Sprung-/Schussabfolge ohne Gate und kann mittlerweile frisch gespeichert und in-memory restauriert werden.

Bei einem getarnten Spieler in 800Q Entfernung ist das Gate zunächst gesperrt. Beide Vergleichsbosse springen bei 742 aus Raum 20 nach 11 (nun 440Q entfernt). Beim getarnten Spieler wird der alte Vor-Sprung-Abstand weiterhin in Tick 742 berücksichtigt; erster erfolgreicher Gate-Versuch erst bei 743. Ungetarnt und sichtbar schafft das Gate bereits bei 181 den ersten Helfer.

## Selbst ein sterbender Boss erzeugt noch Helfer

In vier synthetischen Läufen tatsächlicher negativer Schildwert (Null ist nicht tödlich), genau ein Kill/123 Punkte. Zwei Gates bei 181/362 während des Sterbens im sichtbaren und getarnten Zustand. Die Tarnung ändert sich während des Sterbens nicht, keine weiteren Teleports. Todessound nach strikt mehr als 217580 Rohwerten, terminaler Übergang/Reaktor nach strikt mehr als 6Q. Der danach verzögerte Zerfall und die Entfernung des Rumpfs sind getrennt. Viermal 137 kleine Flash-Callbacks, je ein Voice- und Blast-Cue. Die drei gated Todesläufe lösen einen tatsächlichen Countdown-Zustand aus (kein kompletter Countdown, keine Flucht).

Beim besonders konstruierten Grenzfall Kill 182, Gate 362, Terminal 543: Der normale Gate-Termin wäre wieder überschritten. Win64 beendet jedoch die KI vor dem Gate und friert dessen Uhr/RNG ein. Der historische DOS-Wrapper ruft auch nach dem terminalen Todesschritt noch den Gate-Zweig auf; seine endgültige Allokation wurde im DOS-Spiel nicht gemessen. [Win64-Audit #252](https://github.com/ixylon88/Descent-Win64/issues/252): bewusst zu klärender Ordnungsunterschied, kein neuer DOS-Bug.

## Neuer historischer Sound-Logikfehler

[DOS #109 (AUD-02)](https://github.com/ixylon88/Descent/issues/109) und [Win64 #254](https://github.com/ixylon88/Descent-Win64/issues/254): Bei kleinen Robotereffekten wird die Lautstärke verdoppelt, doch der Tonaufruf steht im else-if des Robotertests. Daher spielt selbst der frühe explizite Sound-Flag 1 des Bosses keinen kleinen Explosionston ab. Die eigene Todesstimme und der terminale Blast sind davon unabhängig. Win64 liefert derzeit den Flash, aber keinen probabilistischen kleinen Boss-Explosionston aus. Das entspricht dem historischen hörbaren Ausbleiben auf Quell-/Cue-Ebene; keine Retail-Audioaufnahme. Optional zu korrigierender Audiovertrag, keine Änderung ohne Entscheidung.

Zusätzlich offene Reset-Frage: Die beiden historischen lokalen AI-Initialisierer löschen Boss_been_hit, nicht aber Boss_hit_this_frame; ein ausgehendes Latch muss in der vollständigen Level-/Spielübergangssequenz weiter qualifiziert werden. Win64 setzt den vollständigen Zyklus zurück, in allen zehn nativen Läufen geprüft.

## Ergebnis für Fortsetzung und DIFF

Der neue Win64-Pin 0.0.118-12 erlaubt bereits 2.003 erfolgreiche frische gewöhnliche Boss-Restores, darunter der exakt vorgemerkte Treffer bei 181 und dessen Verbrauch bei 182. Vier absichtliche ungültige Boss-Records bleiben ohne Teilpublikation, gültiger Retry erfolgreich. Aktive Gates und eigener Boss-Tod sind weiterhin explizit ausgeschlossene Besitzer: 37 Grenzprüfungen sowohl direkt am Launcher als auch am Flight-Capture. Der Countdown-Fall besitzt zusätzlich einen noch nicht zugelassenen Ghost-Reaktor-Owner.

576 direkte Tarn-/Teleportfälle, 1.266 direkte Todesuhr-/RNG-Schritte, zehn native Laufpaare mit 8.600 Tickvergleichen, 23 Geburten (fünf bei sterbendem Boss), acht Teleports. Optimiert und fail-fast UBSan bytegleich. Kein Spielkern-/Formatwechsel, keine realen DOS-Zeitpunkte, Renderer-/Audiowiedergabe oder Dateischreibfreigabe. Nächster Schritt: tatsächliche Countdown-/Exit-Übergabe, verbliebene Helfer und Level-Teardown.
