# Objekt- und materialabhängige Wandkollisionen

Fortsetzung von [PR #302: historische Kollisionsreaktion](D1_HISTORISCHE_KOLLISIONSREAKTION.md)
und Teil des [Research-Issues #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
Die [englische Detailreferenz](../file-formats/D1_WALL_MATERIAL_CALLBACKS.md)
enthält Quellpositionen, Rechenregeln, Vergleichsstände und Testaufrufe.

![Materialprädikate für Spieler und Projektil sowie die Identitätsfehler COL-01 und COL-02](figures/d1-material-and-stuck-walls.svg)

## Warum eine Wand nicht für jedes Objekt dieselbe Bedeutung hat

Der geometrisch akzeptierte Treffer ist erst der Anfang. Der historische
Handler unterscheidet Spieler, Roboter, Waffe und Trümmer sowie Aufprall
und Streifen. Ein Powerup kann trotz fehlender spezieller Wandreaktion
physikalisch an der Wand reagieren. Der Handler kann das Objekt zum
Löschen markieren; erst ein überlebendes Objekt erreicht die eigentliche
Stick-/Slide-/Bounce-Entscheidung.

* Spieler: Schädlichkeit ist die positive Schadensrate der **Grundtextur**.
  Beim Aufprall auf eine schädliche Fläche entfällt sogar die normale
  Tür-/Wandverarbeitung. Der Streifkontakt benutzt je erreichtem Callback
  die volle FrameTime. Unverwundbarkeit unterdrückt Schaden, aber nicht
  sämtliche visuellen, akustischen und mechanischen Effekte.
* Projektil: Material ist das Volatilitätsflag der aktuellen Grundtextur
  **oder** der vorhandenen Überlagerung (untere 14 Bit der Textur-ID).
  Abprallende Projektile überspringen den speziellen Wandhandler;
  bei anderen kann die Überlagerung zuerst zerstört und die Wand verändert
  werden, bevor die Volatilität geprüft wird.
* Roboter: Nicht jeder Roboter kann durch Körperkontakt eine Tür öffnen.
  Der Brain oder ein fliehender Roboter braucht eine geschlossene,
  unverschlossene Tür mit exakt KEY_NONE. Beschuss einer zerstörbaren
  Wand hingegen wird vor der lokalen Schützenprüfung berücksichtigt.

Die rechnerische Aufprallschwelle des Spielers liegt bei
2796160 Fix-Rohwerten bzw. 42,666015625 Einheiten pro Sekunde.
Die Lautstärke ist beim ersten Awareness-Ereignis noch null und wird
erst 20 Rohwerte später positiv. Schaden setzt mehr als zehn Schildpunkte
voraus, schützt aber nicht davor, unter zehn zu fallen.
Der Wandkontakt übergibt vor dieser Geschwindigkeitsprüfung den Rohwert
20 (nicht 20 Fix-Einheiten). Ob diese geringe Stärke beabsichtigt ist,
bleibt offen.

Bei acht Schadenseinheiten pro Sekunde und 1/16 s FrameTime ergibt
ein erreichter Streif-Callback 1/2 Schaden; zwei solcher Aufrufe
würden bereits 1 ergeben. Die tatsächliche Aufrufzahl ist nicht
durch dieses Rechenbeispiel bewiesen. Beim experimentellen Vergleich
müssen die Aufrufe daher einzeln gezählt werden.

## Zwei neue historische Fehler

**COL-01:** Das Wandfeld verwendet -1 als frei. Die Wand 0 ist gültig
und wird beim Anlegen akzeptiert, aber der periodische Cleanup entfernt
einen gültigen Eintrag für Wand 0 auch bei passender Objektsignatur.
Das Projektil selbst wird dadurch nicht gelöscht; eine spätere Türfreigabe
kann es übersehen. Falls die statisch nullinitialisierte Tabelle ohne
weitere Initialisierung oder Neuzählung alle 32 Einträge durchläuft,
kann außerdem der Zähler von 0 auf -32 gelangen. Dies ist bedingt,
keine beobachtete Retail-Startsequenz; die Wand-0-Verwechslung ist
davon unabhängig. FrameCount hängt am Rendern, nicht an einer
garantierten Zahl von Simulationsschritten.

**COL-02:** Die beim Anlegen gespeicherte Signatur schützt beim
Wandöffnen nicht: Der Code testet nur den aktuellen Objekttyp im
gespeicherten Slot. Wird dieser nach Ablauf des alten Projektils vor
dem nächsten Cleanup für ein neues Projektil benutzt, kann dessen
Lebenszeit auf 1/4 s gesetzt werden. Das kann verkürzen oder verlängern.
Die Quellbedingungen sind belegt, die konkrete Häufigkeit und eine
Retail-Aufrufsequenz nicht.

Beide Bugs sind einzeln für patch15a erfasst:
[DOS #53](https://github.com/ixylon88/Descent/issues/53) und
[DOS #54](https://github.com/ixylon88/Descent/issues/54).
Im aktuellen Win64-Quellstand hängt die Wandbindung direkt am lebenden
Projektil. Die Freigabe setzt höchstens 1/4 s Restzeit; dadurch kann
sie diese nicht verlängern. Beide spezifischen DOS-Fehlermechanismen
sind in diesem inspizierten Pfad strukturell vermieden, noch ohne
Laufzeitnachweis. Ein gemeinsames Audit verbleibt in
[Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182);
die Material- und Zeitbeobachtungen gehören zu
[#183](https://github.com/ixylon88/Descent-Win64/issues/183) und
[#141](https://github.com/ixylon88/Descent-Win64/issues/141).

## Prüfergebnisse und nächste Arbeit

12 historische und 7 Win64-Quellblobs bytegenau überprüft. Die
datenfreien Python-Modelle prüfen 36 Materialkombinationen,
168 Aufprallbedingungen, 64 Roboter-Tür-Bedingungen, 8 Wanddispatch-Fälle,
Streifschaden, strikte Hiss-Schwelle, Explosionsparameter und
die Eintrags-/Identitätsbedingungen einschließlich 32 Ringpositionen.
Die vorherige Prüfung der 102401 axialen Kontaktpositionen mit
drei Varianten bleibt grün. Keine Originalspielausführung,
keine privaten Ressourcen, keine Änderung an Spiel- oder Editorcode.

Für die tatsächlichen Laufzeitvergleiche bleiben die Beobachtungspunkte
in der Detailreferenz und #301 offen. Der lokale DOS-Messzeuge
[DOS #50](https://github.com/ixylon88/Descent/issues/50) ist weiterhin
die Voraussetzung. Nächster statischer Schritt: Objekt-Objekt-Kollisionen,
insbesondere Impulsaustausch, Persistenz, Objektlöschung, Ignore-Liste
und Retry-Budget. Schon jetzt zeigt die aktivierte Erkennung
Geisel/Waffe mit leerem Kollisionshandler, warum geometrischer Treffer
und tatsächliche Schadensreaktion nicht gleichgesetzt werden dürfen.

Die [Objekt-Objekt-Fortsetzung](D1_OBJEKT_OBJEKT_IMPULS.md) behandelt die Impulsformel, Empfängerregeln, persistente Treffer, Punktezuordnung und das Retry-Budget.
