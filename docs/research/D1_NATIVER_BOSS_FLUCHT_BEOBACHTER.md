# Boss-Tod, Countdown, Flucht und neue Level-Zuständigkeit

[PR #342](https://github.com/ixylon88/DescentMaster-Revival/pull/342) · [Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_BOSS_EXIT_OBSERVER.md).

![Übergabe, exakter Weißbild-Grenzfall und Kamerafehler](figures/d1-native-boss-exit.svg)

Separater Win64-Pin 0.0.118-13 (7775e595a38558481e8e6347fb2cc49b171618a6). 450 abgeschlossene Ticks mit frischer Gate-Wiederherstellung nach jedem Tick, zwei Geburten 181/362, zusätzlich zwei frische Restores unmittelbar vor Audioausgabe: Herkunft, Zustand und Morph-Punkte erhalten, der vorgemerkte transiente Gate-Sound wird bewusst verworfen (entsprechend Port-Dokumentation). Eine manipulierte Aufnahme ohne den letzten Helfer wird atomar abgewiesen, gültiger Retry erfolgreich.

## Übergabe

| Beobachtung | Tick |
|---|---:|
| Boss terminal, Countdown startet | 365 |
| Boss-Rumpf entfernt | 394 |
| Erste Countdown-Stimme | 425 |
| Normaler Ausgang | 678 |
| Alternativ ohne Flucht: Weißbild >64 und Leben verloren | 2408 |

Die beiden Helfer bleiben in beiden Fällen vorhanden. Bei Erreichen des Ausgangs überspringt Win64 Roboter-/Projektil-/Fabrik-/Countdown-Update dieses Ticks. Ab dann gehört die Bildsequenz einer separaten Instanz: LookBack 195, Outside 399, Stopped 520, Finished 701 (lokale Fluchtticks). Die alte Fluginstanz bleibt auch bei weiteren Eingaben unverändert. Eine neue synthetische Mine übernimmt den entsprechenden Pilotenzustand, nicht dessen alte Objektidentitäten oder Zeitgeber.

## Exakter Grenzfall

Separater vorab ausgelöster Countdown, kalibrierte unveränderliche Startposition, reale räumliche Triggerüberquerung: Weißbild >64 wird erstmals in Tick 2044 fällig. Genau dann gewinnt der Normal- oder Geheimausgang, im folgenden Tick wäre es bereits zu spät. Bei letztem Leben folgt Game Over. Keine Originallaufzeitmessung. Im DOS-Quellfluss liegt der Countdown ebenfalls hinter dem durch den Ausgang übersprungenen Stationspass. DOS hält aber während der Bildsequenz nicht den gesamten Objektlauf an: GameTime läuft weiter, CT_MORPH wird vor SUSP_ROBOTS verarbeitet, CT_AI samt Physik wird übersprungen, Waffen/Explosionen/Trümmer und andere Controller bleiben erreichbar. [Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141), [#8](https://github.com/ixylon88/Descent-Win64/issues/8): Kompatibilitätsfrage, keine pauschale Gleichheit.

## EL-01 – exakte Null der Kamerauhr

Historisches [ENDLEVEL.C:785–810](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ENDLEVEL.C#L785-L810): 2Q Zeit, Kamera 125 %. Nach 64 Schritten à 2048 (32 Hz) liegt die Uhr exakt bei null, danach bleibt der positive Guard dauerhaft falsch, Geschwindigkeit wird nicht reduziert. Drei mathematische Randfälle ausgeführt. Win64 verwendet bereits <=0; im langen synthetischen Tunnel gemessene frühere/spätere Kamerageschwindigkeit ungefähr 61,94/49,55 statt dauerhaft 125 %. [DOS #110](https://github.com/ixylon88/Descent/issues/110), bug/patch15a; [Win64 #255](https://github.com/ixylon88/Descent-Win64/issues/255), strukturell vermieden.

3.536 gepaarte Flugtickvergleiche, 701 weitere Freeze-/Fluchttickvergleiche, 452 frische Restores, 10.219 isolierte Race-Ticks, optimiert/UBSan bytegleich. Keine DOS-/Windows-Spiel-, Renderer-/Audioausgabe, echte Levelübergabe oder Dateischreibfreigabe. Nächster Schritt: tatsächliche Bonus-/Geisel-/Piloten- und Missionszustände normaler, geheimer, verlorener und letzter Level.
