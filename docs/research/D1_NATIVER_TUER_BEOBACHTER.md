# Eine bewegliche Tür am nativen Tick-Ende

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_DOOR_OBSERVER.md) · [Vorheriger Korridorversuch](D1_NATIVER_KORRIDOR_BEOBACHTER.md)

Eine geometrisch vorhandene Öffnung bedeutet noch nicht, dass sie
durchquerbar ist. Eine durchquerbare Tür bedeutet wiederum nicht,
dass das Schiff die Segmentgrenze bereits passiert hat. Der tatsächliche
portable Win64-Kern (0.0.116, Paket 32) wird darauf untersucht, ob diese
drei Ereignisse und die Zeit-/Phasenwechsel nach einem gewöhnlichen Tick
unabhängig beobachtbar sind, ohne die beobachtete Projektion zu verändern.

![Gemessener Zeitablauf einer automatischen Tür; Zustände und Durchgang getrennt](figures/d1-native-door-phases.svg)

In drei künstlichen Korridorsegmenten (je 40 Einheiten) trifft ein
Schiff mit Radius 5 eine gewöhnliche automatische Tür. Zwei Varianten
mit identischen Eingaben: unverschlossen bzw. verriegelt. Beide
erreichen tatsächlich Wandkontakt bei Tick 4. In der automatischen
Variante entsteht die Öffnung durch diese Kollision, nicht durch einen
künstlichen direkten Aufruf der Öffnungsfunktion. Bei Tick 44 wird
der Durchgang auf beiden Seiten freigegeben, bei Tick 54 beginnt die
Wartephase und bei Tick 56 wechselt das Schiff tatsächlich ins
Nachbarsegment. Bei der verriegelten Tür bleibt es im Ursprungssegment.

Die historische Timer-Eigenheit wurde im Win64-Kern bewusst erhalten:
Beim Eintritt in die Wartephase bleibt der Öffnungszeitwert 54613
stehen. Der Schließübergang beginnt daher bereits bei Tick 305,
nicht erst fünf Sekunden nach Tick 54. Bei diesem Übergang ist die
Vorderseite schon im Zustand Closing, die Rückseite noch Waiting.
Erst Tick 306 synchronisiert im erreichten unbehinderten Fall beide
Phasen und erzeugt die Schließton-Anforderung. Die beidseitige
Durchgangsberechtigung bleibt in diesen Ticks gleich. Tick 335
sperrt den Durchgang, Tick 355 entfernt den aktiven Eintrag.
Der inaktive Status enthält weiterhin den alten Zeitwert.

Das sind getrennte Feldbedeutungen für ein künftiges logisches DIFF:
Zeitwert, aktive Mitgliedschaft, beide Phasen, Frame, Berechtigung und
Tonereignis dürfen nicht durch denselben booleschen Wert ersetzt werden.
Der vorliegende Versuch legt weder ein konkretes Speicherformat fest
noch fordert er die Persistierung einer bestimmten Darstellungsqueue.
Ein Tonereignis in der Queue beweist keine Tonausgabe.

Je Build wurden 1680 neue Zustands- und 840 Reportvergleiche,
25 lokale Vergleichsrecord-Mutationen sowie zwei Reset-Kontrollen
bestanden; regulär optimiert und mit UBSan. Einschließlich der
vorherigen Beobachtungen 2760 Zustands- und 1200 Reportvergleiche.
Keine Änderungen am Spielkern, keine privaten Workflows, keine
Originalspieldaten, keine reale Wiederherstellung.
Der historische DOS-Timerbefund ist kein neu gefundenes unabhängiges
Bug-Issue; die explizite Win64-Kompatibilität ist hier bestätigt.
Die Laufzeitforschung bleibt offen. Nächster enger Versuch:
Schließblockade (Zeitstillstand) gegenüber kollisionsbedingter Umkehr
der Öffnungsphase trennen.
