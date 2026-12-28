# Ein erster lesender Laufzeitbeleg am nativen Tick

Fortsetzung von [PR #313](D1_ERSTER_FORTSETZUNGSTICK.md).
[Technisches Protokoll und reproduzierbare Aufrufe](../file-formats/D1_NATIVE_TICK_OBSERVER.md).

Der erste Versuch nutzt den tatsächlichen portablen Win64-Kern
(0.0.116, Quellstand 168901a8c828b7778c2eca6bf529c2859a42b497,
Paketnummer 31), aber **keine Spieldaten**. Er erzeugt eine
künstliche Flugumgebung ohne Kollisionsgeometrie, Türen, Waffen,
Roboter oder andere Übergangseigentümer. Der reguläre Spielkern
wurde nicht verändert; seine öffentlichen lesenden Schnittstellen
genügen für diesen begrenzten Versuch.

Der äußere Aufruf kann null, einen oder mehrere Ticks verarbeiten.
Bei einem Neustart und der vorgegebenen ganzzahligen Zeitfolge

```text
E(n) = ceil(n × 1 000 000 000 / 60) ns
r(n) = 60 × E(n) − n × 1 000 000 000
```

ergibt sich rechnerisch die Restfolge 20, 40, 0 (wiederholt).
Der Rest wurde nicht aus dem privaten Feld ausgelesen. Jeder
Aufruf wird über den tatsächlich sichtbaren Tickzähler geprüft;
der öffentliche Spielzeitwert folgt der 16.16-Zeit
floor(n × 65536 / 60). Ein Mehrtick-Aufruf wird nicht irrtümlich
als Einzeltick behandelt. Eine erzwungene Pause nach mehr als
100 ms führt zu keinem Tick. FlushControls und Suspend haben
unterschiedliche Wirkungen auf eine zuvor angefallene Teilzeit.
Das sind hier beobachtete Eigenschaften des nativen Kerns,
nicht Messungen in DOS.

## Nichtbeeinflussung mit unabhängigen Präfixen

![Lesender Beobachter und unabhängige Präfixkontrollen](figures/d1-native-tick-prefixes.svg)

Eine Instanz läuft 120 Ticks und kopiert nach jedem Tick die
Spielerposition, Geschwindigkeit, Rotationsgeschwindigkeit, alle
neun Orientierungswerte, Turnroll, Segment, Tick und Zeit.
Eine separate frische Kontrollinstanz durchläuft jeweils nur
das Präfix bis Tick n, ohne die Zwischenzustände zu kopieren;
an dessen Ende wird derselbe Wertvergleich durchgeführt.
So können wir eine zwischenzeitliche Abweichung finden, die
bis zum letzten Tick wieder verschwunden wäre. Beide Läufe
qualifizieren jeden Tick durch denselben öffentlichen Tickzähler.
Der Vergleich findet nach dem Aufruf statt und speist weder
Laufzeitverbrauch noch Beobachtung zurück in die Simulation.

Drei Eingabefolgen: neutral, Translation mit Richtungswechsel,
gemischte Dreh-/Cruise-Eingaben. In beiden optimierten Linux-
Host-Builds (einmal regulär, einmal UBSan) stimmten alle 360
Präfixendpunkte mit den beobachteten Werten überein. Alle
24 absichtlichen Mutationen lokaler Vergleichsrecords wurden
erkannt. Der Sechs-Tick-Endpunkt mit gehaltenen Eingaben
stimmte mit sechs Einzelaufrufen überein. 77 gepinnte Git-Blobs,
darunter 42 C++-Implementierungsdateien, wurden vorher bytegenau
verifiziert.

Die Versuche **sind keine vollständigen Spielstandtests**:
Wir testen hier einen ausgewählten echten nativen Zustand ohne
Kandidatenerstellung oder Restore. Weder private Puffer,
RNG, Geometrie, KI, Sichtbarkeit noch Ereigniswarteschlangen
sind damit qualifiziert. Kein vollständiger Beleg für W02/W03
aus dem ersten Fortsetzungsprotokoll, keine Abdeckung der
Ressourcenzulassung W01 und kein neuer historischer DOS-Bug.

Der nächste kleine Schritt ist derselbe Vergleich mit der
bereits vorhandenen künstlichen Korridor-Geometrie: zuerst
gewöhnliche Bewegung ohne Wandkontakt, dann ein kontrolliert
erreichter Wandkontakt inklusive separater Ergebnisprovenienz.
Die historische DOS-Messung und ein echtes Save/Restore bleiben
eigenständige Versuche.
