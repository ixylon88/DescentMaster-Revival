# Roboterfabriken: drei verschiedene Identitäten

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_FACTORY_CONTINUATION_OBSERVER.md) · [Vorheriger Versuch: Wandtrigger](D1_NATIVER_WANDTRIGGER_FORTSETZUNGS_BEOBACHTER.md)

Eine Fabrik, ihr temporäres Materialisierungsgitter und ihr erzeugter Roboter sind verschiedene Eigentümer. Außerdem ist der Morphzustand **kein zweiter Roboter**: Das schon existente Robotermodell wächst, während die KI bereits in Teilen aktiv ist. Nach Abschluss bleibt dieselbe Objektidentität.

![Tatsächliche Aktivierungs-, Geburts-, Morph- und Slotfolge](figures/d1-native-factory-continuation.svg)

## Tatsächliche Aktivierung und Geburt

Künstlicher Siebenraumkorridor, Schiff (0,0,15) in Raum 0, Q=65536, vorwärts 1–125, rückwärts bis 195. Schwierigkeit 2, Fabrikkapazität bei Aktivierung 5, Restlaufzeit 26Q, drei anfängliche Aktivierungsleben, Gittercliplänge Q. Ein ortsfester Levelroboter in Slot 2, feste Prefixlänge 6 einschließlich der Lücken 0,1,3,4,5. Fabriktabelle ist absichtlich nicht nach Raum sortiert: Station 0 in Raum 4 (Typen 2/5), Station 1 in Raum 3 (Typ 4), Station 2 in Raum 5 (Typ 10). Trigger A verlinkt [Raum 3, Raum 4], aktiviert also **1,0**, aber die Stationsvisite startet Gitter und später Roboter in Reihenfolge **0,1**. B verlinkt Raum 5.

| Tick | Ereignis | Identität |
|---:|---|---|
| 21 | A tatsächlich überquert | Aktivierung 1,0; Gitter in Effektslots 0,1 |
| 51 | Genau halbe Cliplänge | Keiner der beiden Roboter geboren |
| 52 | Beide Fabriken erzeugen tatsächlich Roboter | Slot 6/Typ 2, Slot 7/Typ 4 |
| 100 | Beide Morphs abgeschlossen | Slots 6 und 7 bleiben erhalten |
| 104 | B tatsächlich überquert | Neues Gitter im Effektslot 2 |
| 134 | Genau halbe Cliplänge | Dritter Roboter noch nicht geboren |
| 135 | Dritter Roboter entsteht | Slot 8/Typ 10, RunFrom |
| 141 | Erste zwei Gitter erreichen Speicherlebensdauer 2Q | Effektslots 0 und 1 frei |
| 143 | Tatsächliche Primärsalve | Bolzenslots 1,0; Gitter 2 lebt |
| 173 | Dritter Morph abgeschlossen | Slot 8 bleibt erhalten |
| 195 | Ende des Vergleichs | Drei erzeugte unversehrte Roboter + Levelroboter |

Gitteralter T(n)−T(g), T(n)=floor(nQ/60); Erzeugung strikt >Q/2. Bei Aktivierung a läuft die Abschaltuhr bereits im Aktivierungstick: 26Q−[T(n)−T(a−1)]. Nach Geburt b Wartezeit T(n)−T(b). Alle drei Fabrikzustände und der eigene 32-Bit-RNG unabhängig geprüft. Bei den ersten zwei Gittern RNG 1103527590, 2524885223, beim ersten Mehrtyp-Birth 662824084 → Typ 2; der zweite Einzeltyp zieht nichts. Keine Reset-Ziehung beim Laden. Gleichzeitige Geburt ist nicht gleichzeitige Zuweisung eines Slots: kleinere Tabellenposition wird zuerst produziert. Effekt-/Bolzenpool und Roboterslots sind **getrennte Nummerndomänen**.

## Morph-Punkte sind zeitabhängig, nicht bloß ein Grafikflag

Synthetische Hierarchie: Wurzel mit zwei gegenüberliegenden X-Punkten und Nullpunkt, Kinder auf positiver Y- und negativer Z-Achse, ein Enkel auf negativer X-Achse. Wurzel startet mit halber Ausdehnung, Kinder am Ursprung, Geschwindigkeit entlang ihrer Achse exakt 3Q. Bei Geburt ist Rumpf vollständig vorhanden (Radius Q), Ausrichtung und Abreisepfad gesetzt; erste Morph-/KI-Visite im nächsten Tick. Nichttriviale tatsächliche Ortsänderung während eines aktiven Morphs.

| Teil | Slots 6,7: Start → fertig | Slot 8: Start → fertig |
|---|---|---|
| Wurzel | 53 → 72 | 136 → 145 |
| Kind 1 | 72 → 91 | 145 → 164 |
| Kind 2 | 72 → 81 | 145 → 154 |
| Enkel von Kind 1 | 91 → 100 | 164 → 173 |

Für einen achsenparallelen Punkt mit Start x₀ und Ziel x₁: D=floor(|x₁−x₀|/3), E=T(n)−T(s−1) ab Starttick s, Rest max(0,D−E). Solange Rest positiv, x=x₀+3 sign(x₁−x₀)E; danach x=x₁. Die unabhängige geschlossene Formel prüft jeden Rohpunkt, Resttimer und Phase; sie benutzt weder den nativen Morph-Schritt noch dessen Festkomma-Multiplikation. Ein Kind mit höherer Nummer beginnt bereits im Fertigstellungstick seines Elternteils. Sie vergleicht nicht durch eine zweite Physiksimulation die gesamte KI- oder Flugbewegung.

DIFF: Phase aller Teile, aber nur wachsende Teile mit aktueller Position/Resttimer; verdeckte Ausgangspunkte und fertige Ziele sind aus Modell ableitbar. Nach Abschluss keine Morph-Einträge mehr, Roboteridentität und aktueller Bewegungs-/KI-Zustand bleiben. Der frische Modellbesitzer wird gebunden; schwache Referenzen auf alte Baseline-Modelle verfallen beim Zerstören der Instanz.

## Wiederherstellung und Ausgabehistorie

Separat initialisierte Quelle nach tatsächlicher Kreuzung bei 21 gespeichert und zerstört; Referenzflug ohne Capture/Restore, einmalig frisch geladen und nach jeder abgeschlossenen Grenze bis 195 erneut frisch geladen. Gleiche vollständige beobachtete Schiff-/Piloten-/Waffen-/Effektzustände, Fabriken, Roboterslots, Bewegung, KI/Pfad, Gelenke, Morph-Punkte, Triggerflags/-timer sowie explizite Draw-Reihenfolge [7,6,2] ab 65 und [8,7,6,2] ab 145 (öffentlicher Adapter, kein Renderer). Ein gültiger Verlauf benötigt nicht einfach eine Liste der Typen, sondern die **Geburtsreihenfolge**. Gezielte strukturell zulässige Gegenprobe vertauscht beide vollständigen Erzeugungsdatensätze bei 52: Slot 6 erhält Typ 4 statt 2, Slot 7 Typ 2 statt 4. Keine Behauptung, dass dies mit denselben Eingaben erreichbar wäre; die Validierung authentisiert keine beliebige plausible Vorgeschichte.

Historisch bereits dokumentierte native Sound-Policy: alte Gitter-Cues werden beim Load absichtlich verworfen. Capture konsumiert sie nicht: bei 21 zwei noch ausstehende Cues in Stationsreihenfolge 0,1, Stereowerte 36895/36895 und 45087/45087. Neue tatsächliche Aktivierung bei 104 liefert Cue 2 (36893/36893) in allen Laufzeitspuren einmalig; zusätzliche frische Instanz aus genau diesem noch ausstehenden Zustand bleibt gemäß Policy still. Anders als bei den Countdown-Cues keine Garantie identischer Audiohistorie. Keine tatsächliche Wiedergabe.

17 isolierte abgelehnte Restores bei Gitter- und Geburtsgrenze (Fabrikzahl/Cliplänge/Masken, fehlendes Gitter/falsches Alter/Pool-Slot, falsche Station/Typ, falsche Hierarchie oder Punktzahl/Restzeit, Draw-Verweis auf Lücke); Kandidaten beobachtbar frisch und gültige Retrys. Reset rekonstruiert den leeren Erzeugungsanhang, feste Level-Slots und Fabrikbasis.

**Historischer Unterschied:** DOS-v7 speichert Stationen und Matcen-Deskriptoren, aber der Schreiber beendet vorhandene Morphe im laufenden Objektbestand vor dem Schreiben (gespeicherte Physik zurück, kein temporärer Punktzustand in Datei). Win64 lässt beim Capture nachweislich aktiven Morph unverändert. Schon bekannte DOS-Befunde KI-16 [#28](https://github.com/ixylon88/Descent/issues/28), KI-17 [#26](https://github.com/ixylon88/Descent/issues/26), KI-18 [#25](https://github.com/ixylon88/Descent/issues/25), KI-20 [#31](https://github.com/ixylon88/Descent/issues/31), KI-21 [#32](https://github.com/ixylon88/Descent/issues/32). KI-16 absichtlich kompatibel, übrige im nativen Port strukturell vermieden gemäß Fehlerkatalog; nicht alle jeweiligen Grenzfälle im neuen Versuch ausgeführt. Kein neuer unabhängiger DOS-Bug oder beobachteter Absturz.

529 Fortsetzungsvergleiche, 181 erfolgreiche Loads (darunter Gegenprobe/Gitter-Cue-Policy-Kontrolle), 17 abgelehnte Restores. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#156](https://github.com/ixylon88/Descent-Win64/issues/156), [#176](https://github.com/ixylon88/Descent-Win64/issues/176), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) bleiben offen. Datenfreie native In-Memory-Ausführung, keine DOS-/Windows-Spiel- oder Datei-Wiederherstellung, Originalassets, Renderer, Audioausgabe, Schaden/Tod, belegte Fabrik, Quotengrenze oder fünf-Morph-Grenze, Boss-Gating, Wiederaktivierung/Ablauf oder Nachkommen.
