# Fortsetzung von Flugzuständen: Reihenfolge und der letzte Nanosekundenrest

[Technisches Protokoll](../file-formats/D1_NATIVE_LIVE_CONTINUATION_OBSERVER.md),
Fortsetzung von [#328](https://github.com/ixylon88/DescentMaster-Revival/pull/328).
Win64-Pin `bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00` nach
[Win64 #238](https://github.com/ixylon88/Descent-Win64/pull/238);
87 exakte Quellblobs/48 Implementierungen. Der unabhängige Beobachter
nutzt erstmals die echte öffentliche In-Memory-Wiederherstellung.
Eine Referenz läuft durch, eine getrennte Quelle wird zerstört; die
frisch aufgebauten Kandidaten erhalten ausschließlich das gespeicherte
logische In-Memory-Objekt. Kein Nachspielen früherer Eingaben.

![Kausalität der aktiven Türreihenfolge und Übernahme des Tickrests](figures/d1-native-live-continuation.svg)

## Reihenfolge ist ein Teil des Zustands

Drei gleichzeitige automatische Türen A/B/C, ein gewöhnlicher
waffenloser Roboter, Spieler in Raum 1. In Tick 350 sehen zwei
Checkpoint-Varianten mit vertauschten ersten aktiven IDs vor dem
nächsten Tick in den geprüften öffentlichen Feldern genau gleich aus.
Im nächsten Tick entfernt der Schleifenablauf die erste Tür und
überspringt den nachgerückten Eintrag. A-B-C lässt B bis Tick 352
aktiv, B-A-C lässt A aktiv; C-A-B lässt A aktiv, A-C-B lässt C aktiv.
Die Robotersichtbarkeit ist dabei in Tick 351 jeweils null;
eine abweichende KI-Entscheidung wird hier nicht behauptet.
Die korrekt wiederhergestellte Variante stimmt mit der durchlaufenden
Referenz in den geprüften Tür-, Flug- und KI-Feldern überein.
Auch nach jedem erneuten Aufbau bleibt die Projektion identisch.
Alte Diagnose-Callbacks werden nicht erneut ausgelöst.

Das Original persistiert bereits die Reihenfolge: STATE.C schreibt
die Anzahl und das Array ActiveDoors in seiner aktuellen Ordnung
und liest beide wieder ein, WALL.C aktualisiert sie in dieser
Reihenfolge. Statischer Quellbeleg, keine Originalausführung.
Für unseren späteren logischen DIFF folgt: Nicht nur die geänderten
Türzustände nach stabiler ID erhalten, sondern auch die eigene
geordnete aktive Liste; sie ist nicht aus gleichen Einzelwerten
eindeutig rekonstruierbar.

## Ein einzelner Nanosekundenschritt verändert den nächsten Tick

Ein anderer künstlicher Flug hat in Tick 1 zwei lebende Laserbolzen,
gehaltene Rampen und bereits gepufferte Primär-/Sekundär-/Flare-Taps.
20 ms plus 2 ms ergeben einen Rest von 320000000 (ns × 60).
Nach 11333333 weiteren ns fehlen noch 20 skalierte Einheiten zur
Tickgrenze. Der nächste ns führt exakt zu Tick 2 und Rest 40.
Direkt vor dieser Grenze geht ein Kandidat nochmals vollständig
durch die Wiederherstellung.

Mit Taps entstehen in beiden korrekt geladenen Läufen genau wie
in der Referenz eine Rakete und eine Leuchtfackel; ohne Taps
bleiben die zwei vorherigen Bolzen. Runden 5 gegen 6,
Energie 6406144 gegen 6455296 roh (98,5 minus 0,75 Energie).
Primär ist noch in der Abklingzeit. Die nächste Flugfolge
bis Tick 30 bleibt identisch, einschließlich neuer Feueranforderung
und vier gemeinsam einmal gelesener ausstehender Kampfsoundereignisse.
Es geht um Queue-Inhalte, nicht Wiedergabe oder vollständige HUD-Daten.

Vier falsche Checkpoint-Varianten je Türlauf (ungültiger
Tickrest, doppelte aktive ID, doppelter freier Projektilslot,
falscher Roboterslot) werden auf demselben frischen Kandidaten
abgelehnt; danach funktioniert der gültige Zustand. Wiederherstellung
in einen nicht frischen Flug wird separat abgelehnt. Kein Capture
vor dem ersten Tick, im Tumbling oder Ghost: erwartete Ablehnung,
keine Änderung der öffentlichen Projektion. Kein neuer DOS-Fehler,
keine Freigabe für Todesspielstände oder Datei-Serialisierung.

[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141).
