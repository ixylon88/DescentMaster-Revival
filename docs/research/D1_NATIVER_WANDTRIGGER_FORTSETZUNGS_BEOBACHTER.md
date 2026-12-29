# Wand-Trigger: gelöschtes ON-Bit, Material und Durchlass

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_WALL_TRIGGER_CONTINUATION_OBSERVER.md) · [Vorheriger Versuch: Reaktor](D1_NATIVER_REAKTOR_FORTSETZUNGS_BEOBACHTER.md)

Eine vermeintlich einmalige Aktion kann erneut ausgelöst werden. Historisches Descent löscht zwar TRIGGER_ON, prüft das Bit beim erneuten Überschreiten der Triggerfläche aber nicht. Descent-Win64 bewahrt diese Eigenheit absichtlich. **Der gelöschte Zustand muss erhalten bleiben, ist aber keine Aktivierungssperre.** Eine zurückgeladene Türaktion darf folglich nicht erneut ausgeführt werden, wohl aber eine tatsächlich später erneut überquerte Fläche.

![Tatsächliche Hin- und Rückflüge, Türzustand und minimaler Wand-DIFF](figures/d1-native-wall-trigger-continuation.svg)

## Echte Überquerungen

Künstlicher Fünfraum-Korridor, Schiff (3,0,15) in Raum 0, Q=65536. Nur die ferngesteuerte verriegelte Automatiktür 2/4↔3/5 blockiert geometrisch. Trigger A (0→1) steuert diese Tür und enthält gleichzeitig Illusion ON und OFF: ON läuft zuerst, OFF gewinnt. Ein ungepaartes Linkziel läuft zuerst und wird bei beiden Illusionsoperationen diagnostiziert übersprungen; die gültigen folgenden Ziele bleiben wirksam. Trigger B (1→2) besitzt eine gegenüberliegende Wand ohne Trigger. Beide Illusionsziele haben verschiedene Ausgangszustände: Tür nicht versteckt, Portal B versteckt. Auf dem Rückweg ist B ohne Trigger, A hat einen gewöhnlichen Illusion-ON-Trigger. Der feste Eingabeplan bewegt das Schiff tatsächlich hin, zurück und wieder hin; keine direkte Triggerinjektion im Hauptversuch.

| Tick | Ereignis | Gelöschte ON-IDs | Tür versteckt | B versteckt | Tür passierbar |
|---:|---|---|---|---|---|
| 21 | A hin, Öffnen | 0,1 | ja | ja | nein |
| 104 | B hin | 0,1,2 | nein | nein | ja |
| 174 | B zurück, kein Trigger | 0,1,2 | nein | nein | ja |
| 255 | A zurück, trotz ON=0 | 0,1,2 | nein | nein | ja |
| 323 | Schließ-Cue | 0,1,2 | nein | nein | ja |
| 504 | A erneut hin, erneutes Öffnen | 0,1,2 | ja | ja | nein |
| 584 | B erneut hin | 0,1,2 | nein | nein | ja |

Fünf Aktivierungen, vier übersprungene Illusionsaktionen (je zwei bei A hin), zwei Öffnungs-Cues (54), ein Schließ-Cue (55). Die zuvor geschlossene Tür öffnet bei Tick 504 tatsächlich wieder. Auch die Kombination versteckt und mechanisch passierbar wurde in Zwischenticks beobachtet: Das Materialbit 32 und das Durchlassbit 2 sind unabhängig. Es wurde kein Bild gerendert.

Separate Quelle bei Tick 21 gespeichert und zerstört; danach Referenzflug ohne Restore, einmaliger Restore und an jeder abgeschlossenen Grenze bis 640 frisch geladene Spur. Kein Wiederabspielen der Trigger-/Türberichte, ausstehender Tür-Cue bleibt vorhanden, nach Entnahme erneut restauriert und kein erneuter Cue. Wall-Paar und dessen kanonische Identität (kleinere Wall-ID) sind entscheidend: Bei A werden nur Wand 4/Fläche (3,5)/versteckt und die gelöschten ON-IDs gespeichert, obwohl die Linkfläche (2,4) die Wand-ID 5 hat. B ist anfangs schon versteckt, also kein B-DIFF. Bei B wird nur Wand 2/(2,5)/sichtbar gespeichert; das Türmaterial kehrt zur Basis zurück. Physischer Türzustand und geordnete Animation gehören weiterhin dem Türeigentümer und werden nicht aus Material oder Triggerhistorie abgeleitet.

13 isolierte ungültige Restores, darunter fehlender Eigentümer, falsche Zahl oder ON-Paarung, unsortierte/doppelte IDs, falsche/unerreichbare/ungeänderte Wandidentität und ungültige Launcher-Freiliste; frischer Kandidat beobachtbar unverändert, gültiger Retry möglich. Zusätzlich zwei abgelehnte Captures bei absichtlich verschobener Triggeruhr bzw. widersprüchlicher Türmaterialkopie; Reset stellt Baseline wieder her. Keine Authentisierung beliebiger plausibler Falschangaben.

## Einseitige Quelle und Zeitwerte

Zweiter echter Flug ab Raum 3 bei (3,0,134), Anfangsgeschwindigkeit (0,0,10Q). Bei Tick 19 Übergang 3→4: Quellenwand 6 hat gar keine gegenüberliegende Wand. Nur Trigger 3 verliert ON; sein unbekanntes High-Bit 0x8000 bleibt erhalten, keine Illusionsänderung oder Deferral. Frische Restores bis Tick 80. Direkte separate Dispatch-Kontrolle mit vorgegebenem Pfad [3,4,3] und identischem Endraum: kein Trigger, keine Veränderung; kein physisches Hin-und-zurück innerhalb eines Ticks beobachtet.

Für T(n)=floor(nQ/60) und Anfangstimer a>=0 sei k der erste Tick mit T(k)>a. Dann ist der Zeitwert a−T(min(n,k)); negative Anfangstimer bleiben unverändert. Genau null ist noch nicht der Endzustand, erst die erste negative Restzeit bleibt bestehen. Beispiel a=3300: Rest 24 bei Tick 3, −1069 bei Tick 4. Bei a=Q/2: null bei 30, −1092 bei 31. Unabhängige binäre Suche für k statt nativer Ceiling-Formel, alle sieben Uhren in jedem Laufzeittick geprüft. Bei INT_MAX beträgt der Rest bei 1966079 Ticks 1092, bei 1966080 −1 und auch viel später −1 (fünf direkte Rekonstruktionen bis 1966080000; kein tatsächlicher Langzeitflug).

**DIFF-Folgerung:** breite abgeschlossene Tick-Uhr plus unveränderliche Timer-Baseline für die Uhren; tatsächlich gelöschte ON-IDs; nur vom Ausgangsmaterial abweichende kanonische Wandpaare einschließlich Segment/Seite; unabhängig geordnete Türmechanik und ausstehende Ausgabe. Niemals alte Triggeraktionen zur Wiederherstellung abspielen. Die historische DOS-v7-Speicherung besitzt dagegen vollständige Wand-, Tür- und Triggerdatensätze einschließlich Timer und nutzt FrameTime, nicht die native feste Uhr.

## Historische Befunde und Prüfstatus

TRG-01 [DOS #90](https://github.com/ixylon88/Descent/issues/90): absichtlich beibehaltenes Wiederholen; getrennte Kompatibilitätsentscheidung für Patch 1.5a. TRG-02 [DOS #92](https://github.com/ixylon88/Descent/issues/92): gegenüberliegende Wand ohne Trigger wird im nativen Port sicher behandelt. TRG-03 [DOS #87](https://github.com/ixylon88/Descent/issues/87): ungepaarte Illusionsziele werden sicher übersprungen, gültige nachfolgende Links bleiben wirksam. Kein neu belegter unabhängiger DOS-Bug; kein beobachteter DOS-Absturz, keine Aussage zur Erreichbarkeit mit Originalressourcen. Exakte Quellen und Hashes im technischen Protokoll. [Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182), [#177](https://github.com/ixylon88/Descent-Win64/issues/177) und [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) bleiben offen.

1.988 Fortsetzungsvergleiche, 690 erfolgreiche Loads (einschließlich Retry und vorbereitendem Load für Capture-Ausschluss), 13 abgelehnte Restores, zwei ausgeschlossene Captures, fünf direkte Langzeituhr-Rekonstruktionen. Native synthetische, datenfreie Port-Ausführung, keine DOS-/Windows-Spiel- oder Datei-Wiederherstellung, Renderer, Audioausgabe, echte Assets, Generator-/Schadens-/Exittrigger oder gleichzeitige physische Mehrportalkreuzung innerhalb eines Ticks. Keine Spielkern-/Formatänderung.
