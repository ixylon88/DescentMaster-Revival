# Weltzustand und Wiederherstellung im Einzelspieler

Die zuvor untersuchten [Objektidentitäten und Kontrollzustände](D1_EINZELSPIELER_ZUSTANDSUEBERGAENGE.md)
allein genügen nicht. Wände, Türen, Trigger, Reaktor und
Roboterfabriken besitzen ebenfalls dauerhafte und vorübergehende
Kontrollzustände. Beim DOS-Restore wird eine neue Levelbasis mit
gespeicherten Zuständen überlagert; manche laufenden Vorgänge
sind darin überhaupt nicht enthalten.

![Weltzustand: Basis, gespeicherte Werte, ausstehende Aktionen und daraus abgeleitete Entscheidungen](figures/d1-world-restore-contracts.svg)

## Eine zerstörte Wand ist nicht zwangsläufig fertig explodiert

Die Durchlässigkeit wird auf beiden Seiten sofort gesetzt. Erst
strikt nach 0,75 s erhält die Wand die endgültige Textur. Während
der ersten Sekunde werden quadratisch verteilt bis zu 32
Feuerball-Erzeugungsversuche eingeplant, darunter radiale Wirkungen.
Der separate Zeitgeber wird im DGSS-v7-Format nicht geschrieben.
Bereits freigesetzte Objekte bleiben im gespeicherten Objektbestand,
aber dies sagt nicht, welche zukünftigen Ereignisse noch anstehen.

![Durchlässigkeit und Endtextur als verschiedene Schwellen der Wandexplosion](figures/d1-wall-explosion-restore.svg)

Dasselbe Problem tritt beim zerstörbaren Monitor auf: Die
Zwischentextur steht im Spielstand, nicht aber der noch aktive
Eclip mit seiner Zielseite, Restzeit und zerstörter Endtextur.
Die Zwischentextur ist daher kein Beweis, dass die Zerstörung
nach dem Laden korrekt vollendet wird. Bereits vollständig
zerstörte Monitore sind ein anderer Fall. Auch die separat
geführte Wandbindung feststeckender Projektile fehlt im v7-Save.

## Trigger und Fabriken

Einmal-Trigger löschen im Original zwar das TRIGGER_ON-Bit,
prüfen es aber nicht vor einer erneuten Auslösung. Das ist
keine bloße Modellvermutung: Win64s frühere Dokumentation
beschreibt synthetische, ausgeführte DOS-Referenztests und der
Port bildet dieses Verhalten ausdrücklich nach. Bei einer
Korrektur für 1.5a müssen die tatsächlich belegten Triggerflags
der Originallevel berücksichtigt werden. Ein pauschales
nachträgliches Aktivierungsgate wäre keine hinreichende Lösung.
Fehlende Gegen-Trigger und unvollständige Wandpaare sind im
Port dagegen explizit abgegrenzt.

Eine Fabrik hat getrennte Descriptor- und Station-Identitäten.
Aktivierung verbraucht ein Leben, setzt Kapazität und Zeitbudget;
der gespeicherte laufende Produktionszustand darf beim Restore
nicht durch erneutes Auslösen rekonstruiert werden. Die bisherigen
Fehler bezüglich gemischter Stationsindizes, signierter Creator-
Kennung und Roboterzähler bleiben [#26](https://github.com/ixylon88/Descent/issues/26),
[#28](https://github.com/ixylon88/Descent/issues/28) und
[#25](https://github.com/ixylon88/Descent/issues/25) zugeordnet.
Keine Duplikat-Issues. Reaktorobjekt, Bosstod, Reaktorstation und
Anzeige des Countdowns sind ebenfalls verschiedene Verantwortlichkeiten.

## Zehn getrennt nachverfolgte historische Befunde

| Befund | DOS-Issue |
|---|---|
| TRG-01: Einmal-Flag wird beim Dispatch nicht beachtet | [#90](https://github.com/ixylon88/Descent/issues/90) |
| TRG-02: fehlender Gegen-Trigger nicht qualifiziert | [#92](https://github.com/ixylon88/Descent/issues/92) |
| TRG-03: Illusionsumschaltung setzt Gegenwand voraus | [#87](https://github.com/ixylon88/Descent/issues/87) |
| WST-01: laufender Wandexplosionstimer nicht gespeichert (bereits in #173 beschrieben, jetzt separat erfasst) | [#88](https://github.com/ixylon88/Descent/issues/88) |
| WST-02: alter Wandexplosions-Eigentümer kann Minewechsel überleben | [#86](https://github.com/ixylon88/Descent/issues/86) |
| WST-03: verweigerter Explosionsslot lässt Endtextur ohne Zeitgeber | [#89](https://github.com/ixylon88/Descent/issues/89) |
| WST-04: bereits zerstörte Wand kann erneut explodieren | [#93](https://github.com/ixylon88/Descent/issues/93) |
| RST-04: Wandbindung eines feststeckenden Projektils fehlt im Save | [#91](https://github.com/ixylon88/Descent/issues/91) |
| EFX-01: Ziel und Fertigstellung einer laufenden Monitoranimation fehlen | [#95](https://github.com/ixylon88/Descent/issues/95) |
| RCT-01: alternative Reaktor-Link-Leseroutine mit leeren Schleifen; regulärer passende-Größe-Lesepfad nicht betroffen | [#94](https://github.com/ixylon88/Descent/issues/94) |

Win64-Audits [#177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182),
[#183](https://github.com/ixylon88/Descent-Win64/issues/183),
[#184](https://github.com/ixylon88/Descent-Win64/issues/184),
[#156](https://github.com/ixylon88/Descent-Win64/issues/156)
ergänzt. Der Port besitzt eigenständige Listen und Zustände für
Türen, Wandexplosionen und Eclips. Bei kritischen Texturen nach
Reaktorzerstörung ist die Alternativzuordnung noch als zurückgestellt
dokumentiert; das ist kein neu beobachteter Portfehler.
Erste und zweite Mine dürfen selbst bei identischen numerischen
Seitennummern keine gemeinsame ausstehende Aktion besitzen.

Die [technische Detailreferenz](../file-formats/D1_WORLD_STATE_RESTORE_CONTRACTS.md)
enthält gepinnte Quellen, Zustandsmatrix, reproduzierbare Modelle,
Grenzen und eine vorgeschlagene Restore-Reihenfolge. Keine
Originalausführung, keine neuen Port-Laufzeitbeobachtungen und keine
neue Schreibfreigabe. Frühere DOS-Referenztests sind als solche
gekennzeichnet. [Research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
bleibt der Laufzeitvergleich.

Nächster Schritt: die verbleibenden globalen und spielerbezogenen
Kontrollzustände (Eingabepuffer, Waffenwahl/-zeitgeber, Cloak-/
Invulnerability-Übergänge, HUD-/Palette-/Sound-Grenzen, Zufallszustand)
systematisch nach notwendiger Persistenz, Ableitbarkeit und rein
diagnostischem Zustand trennen. Danach die dokumentierten
Speichergrenzen zusammenführen.
