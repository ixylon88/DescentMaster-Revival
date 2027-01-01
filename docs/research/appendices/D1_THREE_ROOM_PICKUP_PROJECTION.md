# 01.01.2027 – Tatsächliche Aufnahme und Identität im Drei-Raum-Spielstand P

Nach [PR #371](https://github.com/ixylon88/DescentMaster-Revival/pull/371)
wird die zuvor geplante Variante P nun empirisch qualifiziert.
Der [technische Nachweis](../../file-formats/D1_THREE_ROOM_PICKUP_PROJECTION.md)
enthält den konkreten Eingabevertrag, die unabhängige Prüfung und
sämtliche Abnahmeeinschränkungen. Dies ist ein Nachtrag zum
[fortlaufenden Forschungsbericht](../DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md).

Zwei Schlüssel besitzen feste Platzierungsidentitäten. Vor dem ersten
vollendeten Tick sind beide vorhanden. Die normale Spielsteuerung
sammelt den blauen Schlüssel in Tick 1 ein und lässt den roten
unberührt. Es wird keine künstliche Aufnahme durch den Parser oder
ein Aufruf der Kontaktfunktion beim Laden vorgenommen.

![Zwei feste Basisobjekte, ein Tombstone und unabhängige Cue-Phase](../figures/d1-three-room-pickup-projection.svg)

Im logischen DIFF muss ein entferntes Basisobjekt ausdrücklich durch
seine Identität bezeichnet werden: Slot 0, Typ Powerup, ID 4.
Der rote Schlüssel bleibt Slot 1, obwohl Slot 0 nicht mehr präsent ist.
Die Spielerkopie besitzt das blaue Schlüsselbit unabhängig davon.
Die Zugehörigkeit zur Basis, der aktuelle Besitz, sichtbarer Tint,
HUD-Meldung und noch auszugebender Ton sind verschiedene Zustände.
Eine gelieferte Meldung beziehungsweise ein gelieferter Ton darf die
Aufnahme nicht erneut auslösen; die wiederhergestellte frühe Zeitlinie
mit ursprünglich ausstehendem Ton darf diesen einmal ausgeben.

In Tick 1 hat der gemischte Tint die Werte (0,0,15), der normale
Kampftint bleibt (0,0,0). Der separate Zufallsstrom und die
FIX-Zeitdifferenzen erklären den Farbverlauf unabhängig vom
nativen Prüfer. In Tick 40 beträgt die blaue Komponente 8.
Der stumme Moment nach der Tonausgabe bei unverändertem Tick und
unveränderter Zeitrestgröße ist ein eigener logischer Zustand.

**Lokale Ergebnisse:** 212 Zustandsaufnahmen mit 258.772 typisierten
Feldzeilen, 168 Fortsetzungsvergleiche und 42 unabhängige
Rekonstruktionen des DIFFs einschließlich Platzierungsmenge bestanden.
50 Vergleiche unterscheiden sich ausschließlich im vorher bereits
qualifizierten Radius-Cache. Sechs native und 23 zusätzliche
P-Negativkontrollen bestanden; die bisherigen zwölf Negativ- und zwei
Unterscheidungskontrollen wurden für A und P wiederholt.
A ist auf dem Win64-Stand 0.0.118-31 nach #308 byteidentisch zum
vorherigen A-Trace. In 207 gemeinsamen A/P-Messpunkten stimmen alle
nicht aufnahmespezifischen Felder überein.

Die valide Rekonstruktion einer logischen Differenz ist noch kein
erfolgreicher nativer Ladevorgang aus dieser Differenz. Der nächste
Schritt ist die explizite Rückkonstruktion nativer Felder und die
transaktionale Abnahme in einem frischen Empfänger. Ein echtes
Dateiformat oder eine Schreibfreigabe des Editors folgt erst danach.
