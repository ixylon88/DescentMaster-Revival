# Zerschossene Monitore: gleicher Zwischenzustand, unterschiedliche Zukunft

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_MONITOR_CONTINUATION_OBSERVER.md) · [Vorheriger Versuch: haftende Fackeln](D1_NATIVER_FACKEL_FORTSETZUNGS_BEOBACHTER.md)

Eine gerade zerstörte Bildschirmfläche ist mehr als ein aktuelles Texturbild. Ihr Animationseigentümer besitzt eine konkrete Raumseite, Restzeit und Endtextur einschließlich Rotation. Die historische DOS-Version speichert zwar die geänderte Textur, aber keinen entsprechenden aktiven One-Shot-Eigentümer. Deshalb ist die exakte Fortsetzung aus diesem Datensatz nicht eindeutig. Der Win64-[Fehlerkatalog](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/docs/original-game-fixes.md#restoring-pending-effects) kennzeichnet EFX-01 seit 0.0.118-05 als strukturell vermieden **im nativen In-Memory-Checkpoint**; das gilt noch nicht für einen Dateiloader.

![Zwei mögliche Eigentümer, gemeinsamer Zwischenzustand, getrennte Ziele, belegter und wieder freier Clip](figures/d1-native-monitor-continuation.svg)

## Tatsächliche Treffer und kontrollierte Wiederverwendung

Zwei unabhängige Flugversuche im künstlichen Dreiraumkorridor: echter Lasersalvo bei Tick 1, Kontakte bei Tick 19. Ein eigener undurchsichtiger Wandadapter delegiert die Zerstörung der tatsächlich getroffenen Fläche an den nativen Kern. Keine Abfrage echter Pixel oder UV-Koordinaten. A (0,4) und B (1,5) liegen auf den beiden Seiten einer geschlossenen Wand. Die jeweils andere Fläche bleibt zunächst intakt. Beide aktiven Übergänge benutzen 0x8007, aber A endet auf 0x8002 und B auf 0x8003. Die erste von zwei Laserbolzen erzeugt einen Monitorblitz und einen Cue, die zweite keinen weiteren Monitorblitz; beide gewöhnlichen Waffenblitze existieren separat. A: Clip 3/Größe 3Q/Cue 81, B: Clip 12/Größe 4Q/Cue 82. Q=65536, alle Ressourcen künstlich.

Quellinstanz nach tatsächlichem Treffer gespeichert und zerstört; einmal frisch geladene und nach jeder Grenze wieder frisch geladene Instanzen stimmen bis Tick 141 mit ununterbrochener Referenz überein. Nach Tick 23 wird die jeweils andere Seite kontrolliert über denselben Adapter zerstört (kein weiterer realer Projektilkontakt). Weil die gemeinsame Animation belegt ist, erhält diese Seite sofort ihr eigenes Endbild. Erneute Zerstörung derselben Seite hat keine Wirkung. Nach Tick 50 gehört die gerade frei gewordene Animation einer dritten Fläche C (1,4) mit anderer Rotation 0xc000 und eigenem Endbild 0xc004; kontrollierte Adapteranforderung unmittelbar nach dem Update. Beide alten Zielflächen bleiben unverändert.

| Tick | Zustand des ersten Monitors | Restzeit | C |
|---:|---|---:|---|
| 19 | Zwischenbild, Frame 0 | 8192 | intakt |
| 23 | Zwischenbild, Frame 0 | 3823 | intakt |
| 49 | Zwischenbild, Frame 3 | 0 | intakt |
| 50 | eigene Endtextur | 8192 (C) | 0xc007 |
| 80 | Endtextur | 0 (C) | 0xc007 |
| 81 | Endtextur | 7100 (freier Clip) | 0xc004 |
| 139 | Endtextur | 1092 (freier Clip) | 0xc004 |

Die drei anfangs tatsächlich erzeugten Blitze sind bei Tick 139 unabhängig von den inzwischen abgeschlossenen Oberflächen verschwunden. Beim Capture im exakt letzten Moment bleibt die Animation unbedingt als aktiv erhalten. Sie endet erst, wenn der Zähler **unter null** fällt. Allgemeine Berechnung für Alter a, Periode p, Anfangsframe i, Framezahl m: k=0 für a=0, sonst floor((a−1)/p); Frame=(i+k) mod m; Rest=p−a+kp. Vier weitere, unbeteiligte Animationen behalten ihre Phase unabhängig von den Treffern; Wand- und Objekt-Bitmapwahl geprüft.

Je Richtung sieben gezielt geänderte Restores abgelehnt: fehlende Rotation, vertauschtes Ziel, unmögliches Alter um ein Rohquantum, doppelte aktive/abgeschlossene Fläche, fehlender Monitorblitz-Ursprung bei entferntem Cue, falscher Cue, falscher Clip. Kandidat bleibt beobachtbar frisch, gültiger Retry erfolgreich. Tatsächlicher Cue bei Tick 27 konsumiert; nach erneutem Restore nicht wiederholt. Beide Richtungen: 738 Vergleiche, 250 Loads, 14 abgelehnte Restores, zwei entnommene Cues. Eine anfängliche synthetische Clipwahl (5/4Q) überlappte die zulässige Lava-Waffenblitz-Signatur; mit Clip 12 ist der Negativtest eindeutig. Keine Behauptung, dass alle denkbaren plausiblen Falschangaben erkennbar sind.

## Normale und angehaltene Schleifen

Ohne Treffer sind nach Tick 7 keine Effekt-Deltas nötig. Stopp eines regulären Clips nach Tick 7: Frame 0, Rest 1492; Restart nach Tick 12 bewahrt diesen Rest, Tick 13 Rest 400, Tick 40 Frame 1/Rest 7457. 67 Vergleiche und 34 Loads, jeweils mit erneut frischer Instanz. Drei zusätzliche direkte mathematische Rekonstruktionen bei 3932159/3932160/3932161 Ticks (raw 4294966203/4294967296/4294968388) zeigen die breite Uhr einschließlich 2^32; kein tatsächlich 65.536 Sekunden dauernder Lauf.

**Folgerung für das logische DIFF:** Unveränderte Schleifen lassen sich aus breitem Flugtick und Ressourcen rekonstruieren. Dagegen sind aktive Eigentümer (konkrete Fläche), Animation/Restzeit, Rotation/Ziel, abweichende oder angehaltene Uhren, fertige Flächen und ausstehende unabhängige Blitze/Cues separat zu erhalten. Insbesondere darf ein gemeinsames Zwischenbild nicht als Identität eines Monitors dienen.

Historische Referenz und genaue Win64-Quellen stehen im [technischen Protokoll](../file-formats/D1_NATIVE_MONITOR_CONTINUATION_OBSERVER.md). Bestehender EFX-01 [DOS #95](https://github.com/ixylon88/Descent/issues/95), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#184](https://github.com/ixylon88/Descent-Win64/issues/184), [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301). Keine neuen historischen Fehler, keine echte DOS-Dateiwiederherstellung, kein Originalspiel-/Windows-Lauf, kein Renderer- oder Audioausgabetest.
