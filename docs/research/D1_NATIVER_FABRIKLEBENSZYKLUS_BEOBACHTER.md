# Roboterfabriken: Blockierung, Wiederaktivierung und Freigabe der Quote

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_FACTORY_LIFECYCLE_OBSERVER.md) · [Vorheriger Versuch](D1_NATIVER_FABRIKGRENZEN_BEOBACHTER.md) · [PR #337](https://github.com/ixylon88/DescentMaster-Revival/pull/337)

![Blockierte Fabrik, abgelaufene Formation und Freigabe durch Roboterabschuss](figures/d1-native-factory-lifecycle.svg)

## Belegte Fabriken

Eine belegte Fabrik erzeugt bei überschrittener Warteschwelle kein Gitter. Sie halbiert die gerade gezogene Wartezeit, stößt den Bewohner weg und beschädigt ihn: 4Q beim Piloten, 1Q beim Roboter (Q=65536). Die lokale Kapazität bleibt 5. Der Timer der Aktivierung läuft unabhängig weiter. Zwei synthetische Korridorvarianten mit offenem bzw. abgetrenntem Raum (kein Test einer zugefallenen dynamischen Tür) und stationäre, sehr schwere künstliche Robotermodelle isolieren die Abläufe.

| Versuch | Blockierungsticks | Schilde nach Treffer | Erster Impuls |
|---|---|---|---|
| Pilot, offen | 1 | 96Q | ungleich null |
| Pilot, ohne Ausgang | 1 | 96Q | null |
| Roboter, offen | 1, 75, 153 | Q, 0, −Q | ungleich null |
| Roboter, ohne Ausgang | 1, 75, 173 | Q, 0, −Q | null |

Die Roboter-Fabrik enthält zwei Roboter in Slots 1 und 4. Win64 wählt den letzten aktiven Slot 4, dessen dritte Kollision ihn tötet. Slot 1 bleibt bis dahin bei 10Q. Genau null Schilde sind noch nicht tödlich. Der echte Fabriktod zählt als Abschuss, aber bringt keine Punkte (Ursache Matcen, keine Spieler-Gutschrift). Die historische Segmentliste kann eine andere Reihenfolge liefern; wir setzen beide Reihenfolgen nicht gleich. Das aktuelle In-Memory-Checkpoint-Modell schließt Abschüsse ausdrücklich aus. Alle vorherigen Grenzen wurden vollständig frisch wiederhergestellt.

**Neuer historischer Befund COL-06:** Beide DOS-Materialisierungskollisionen berechnen den Stoßvektor ausschließlich in einer Schleife über fliegbare Seiten, verwenden ihn anschließend aber unabhängig davon. Gibt es keinen fliegbaren Ausgang, bleibt der lokale Vektor uninitialisiert. Das ist ein belegter bedingter Quellfehler, kein beobachteter Absturz. In Win64 beginnt der Vektor bei null; beide nativen Varianten ohne Ausgang bestätigten Schaden, Trefferbericht und Effekt ohne Impuls. Offene Gegenprobe mit Impuls. [DOS #107](https://github.com/ixylon88/Descent/issues/107) für patch15a, verknüpft mit [Win64-Audit #156](https://github.com/ixylon88/Descent-Win64/issues/156) / [#183](https://github.com/ixylon88/Descent-Win64/issues/183). Der bereits bekannte Null-Killer-Zeiger EXP-06 ist separat.

**Neuer Win64-Checkpoint-Bug:** Ohne den unbeteiligten Levelroboter im Pilotenversuch wird derselbe echte Fabriktreffer als ungültiger Wandeffekt abgelehnt (`Invalid wall effect.`). Der versehentliche Zusammenhang zwischen Robotervorkommen und Trefferflashes ist keine gültige Zustandsdomäne. [Win64 #243](https://github.com/ixylon88/Descent-Win64/issues/243).

## Ein tatsächlicher Abschuss befreit die Quote sofort

16 Fabriken aktivieren, 15 tatsächliche Roboter bei Tick 32 (Slots 6–20); letzte Fabrik wartet bei Q/2, bei 121 sind alle Gitter abgelaufen. Eine echte Primärsalve (keine eingesetzte Schadens- oder Abschusszahl) trifft Slot 6 nach sechs weiteren Ticks:

| Versuch | Schuss | Abschuss und Geburt |
|---|---:|---:|
| Fabrik noch aktiv | 130 | 136 |
| Nach Ablauf reaktiviert | 1563 | 1569 |

Der Abschuss wird im Projektil-Durchlauf gezählt, noch bevor der Stationsdurchlauf einsetzt. Der alte Roboterslot ist mit negativen Schilden noch vorhanden, trotzdem entsteht im selben Tick Slot 21 (neue Formation). Jetzt gilt: 16 tatsächlich erzeugt − 1 Abschuss = 15. Die lokale Quote wird wieder voll; das alte Gitter wird nicht neu erzeugt. Der später unsichtbare Slot 6 bleibt Teil der Slotliste.

## Zweiter Win64-Checkpoint-Bug: erreichbares Capture ohne Restore

Im späten Versuch deaktiviert sich die letzte Fabrik bei 1560, weiterhin forming=true. Reaktivierung bei 1561 spendet ein Leben, setzt Kapazität 5 und Timer=1000Q (65536000), behält aber das bisherige Formationsflag. Die volle Quote verhindert Fortschritt. Der Sentinel ist kein tatsächlicher Wartewert von 1000 Sekunden, sondern ein Startsignal bei der nächsten zugelassenen Produktionsvisite. Die Warn-/Lichtobjekte der historischen Aktivierung sind hier nicht nachgebildet.

Bei 1561 und 1562 erzeugt die echte Capture-Funktion einen Checkpoint mit diesem Zustand; die frische Restore-Funktion weist ihn mit `Invalid factory state.` ab, weil ihr Grenzvergleich forming nur bis Q/2 zulässt. Ein gültiger Versuch mit Tick 1560 gelingt anschließend. Die Live-Fortsetzung erzeugt bei 1569 korrekt ohne neues Gitter. [Win64 #242](https://github.com/ixylon88/Descent-Win64/issues/242). Das historische Flagverhalten selbst ist kein neu belegter DOS-Bug. Die dritte Aktivierung bei 3121 verbraucht das letzte Leben, die vierte Anfrage bei 4681 nach Ablauf bleibt wirkungslos.

## DIFF-Konsequenz

Erzeugungszahl, Abschusszahl, aktuelle Lebendigkeit, verzögerter Tod, Aktivierungsleben, Timer/Formationsflag und visuelle Effekte sind getrennte Eigentümer. Die Checkpoint-Validierung muss erreichbare Zustände und Effektursprung erkennen, statt Gameplay dafür zu verändern. 5824 Vergleiche, 461 erfolgreiche Loads, acht erwartete Capture-Ausschlüsse nach Abschüssen, zwei echte abgewiesene Restores und ein eigener erreichbarer Capture-Fehler. Kumulativ 29190/7374/82 (vorherige mutierte Restore-Fälle), 15 bekannte Owner-Capture-Ausschlüsse, zwei Restore- und ein Capture-Fehler getrennt. Optimiert und fail-fast UBSan identisch; altes Präfix unverändert. Kein DOS-Lauf, reale Windows-Spiel-/Dateiversuch, Audioausgabe oder Versuch mit dynamischen Türen. Weiter mit den erzeugten Roboter-Ownern bei Schaden, verzögerter Löschung, Nachkommen und Boss-Erzeugung; [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).
