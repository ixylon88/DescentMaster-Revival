# PR #158 – Modellwechsel: Die Teilmodellmaske hängt vom Explosionspfad ab

Fortsetzung des [Forschungsberichts](DESCENT_TECHNIK_UND_MATHEMATIK.md)
nach [PR #157](DESCENT_TECHNIK_UND_MATHEMATIK_PR157.md).
[PR #158](https://github.com/ixylon88/DescentMaster-Revival/pull/158) ·
[Formatreferenz](../file-formats/D1_EXPLOSION_TARGET_MODELS.md) ·
[Reproduktion](../../modern/tools/D1_EXPLOSION_TARGET_MODELS.md)

Warum genügt eine gültige Modell-ID nicht? Die Teilmodellmaske ist
eine Menge von Bitpositionen, die Wurzeln des aktuell gewählten
Modells bezeichnet. Ein Wechsel kann diese Menge ungültig machen.

![Beispiel einer zurückgesetzten oder unveränderten Maske bei zwei Explosionspfaden](figures/d1-explosion-target-models.svg)

Im Beispiel bezeichnet p=8 ausschließlich Wurzel 3 des Modells A
mit vier Wurzeln. Ist das Explosionsmodell B zweigeteilt, erhält das
Elternobjekt anschließend q=1 (Wurzel 0), ein Trümmerobjekt die
Maske 2 (Wurzel 1). Ein zerstörtes Modell C mit nur einer Wurzel
kann q=1 darstellen. Der direkte Dead-Wechsel A→C behält hingegen
p=8 und verletzt die Grenze 8 ≥ 2¹.

Seien D[m] die Dying- und E[m] die Dead-Referenzen. Eine vorhandene
Referenz wird als ID, eine fehlende als −1 dargestellt. Die
gemeinsame Zeichenprädikatsfunktion P(m,p,v) prüft den Modellindex,
die zulässigen Wurzeln und ggf. die Texturliste für Override v
(einschließlich der bisherigen Auswahl des inneren Waffenmodells).
Für eine bereits geplante Explosion gilt:

$$
d=\begin{cases}m&D[m]=-1\\D[m]&\text{sonst},\end{cases}
\qquad q=\begin{cases}1&n(d)>1\\p&n(d)=1.\end{cases}
$$

- Spawn: P(d,q,v) und bei vorhandenem E[d] zusätzlich P(E[d],q,v).
- Delete: bei vorhandenem E[m] zusätzlich P(E[m],p,v).

Bei n(d)>1 passen alle Trümmer-Bits, da 2^i < 2^n(d) für
1 ≤ i < n(d). Die Nichtnullmasken verwenden dieselbe
Teilmodell-Override-Kapazität; Trümmer haben kein inneres
Waffenmodell. Bei Nullmaske gilt dagegen die Prüfung für das
ganze Modell einschließlich möglicher LOD-Auswahl.
Override, Geometrie und Submodellmaske sind unterschiedliche
Prüfbedingungen. Die Prüfung deckt nur die Zeichen-Kontexte ab,
nicht die vollständige Erzeugung oder Physik der Trümmer.

Wir verfolgen nur im Spielstand aktiv vorgesehene Übergänge:
CT_EXPLOSION mit nichtnegativem Spawn- oder Delete-Timer, jeweils
bezogen auf ein derzeit vorhandenes, nicht zum Löschen markiertes
Polygon-Zielobjekt. Sind beide Stufen für ein Ziel aktiv, werden
beide Pfade konservativ vom gespeicherten Ausgangszustand geprüft.
Zeitliche Reihenfolge, wiederholte Modellwechsel, Ziel-Lebensdauer
und nichtpolygone Union-Zugriffe sind noch nicht bewiesen.

Beide Tabellen benötigen 170 zusätzliche logische Metadatenbytes;
je 44 Bytes genügen, um die beiden Zielmengen während des
Objektlesens zu markieren. Danach wird nur jedes markierte Ziel
einmal nachgelesen, ohne zusätzliche Heap-Allokation und ohne
einen zweiten vollständigen Lesedurchlauf.

## Ergebnisse

| Vergleichsmatrix | Akzeptiert | Abgelehnt | Gesamt |
|---|---:|---:|---:|
| Synthetische Zeichenübergänge | 40421 | 48334 | 88755 |
| Hypothetische Varianten auf Referenz-Polygonobjekten | 15864 | 13881 | 29745 |
| Summe | 56285 | 62215 | 118500 |

Alle Vergleiche stimmen mit dem unabhängigen Python-Orakel überein.
In 4948 synthetischen Fällen bestand das Ausgangsobjekt die bisherige
Ressourcenprüfung, aber der geplante Modellwechsel nicht. Die 5135
Vergleiche aus #157 stimmen ebenfalls weiterhin exakt überein.
1357 PIG-, 104 Ressourcen-, 332 Struktur- und 32 Objektprüfungen
bestanden in C89/UBSan, zusätzlich 19 integrierte Testgruppen
(28 neue Fälle) und 14 Python-Tests.

**Wichtige Einschränkung:** Die fünf passenden Installationen
und 15 verschiedenen zugeordneten Originalspielstände enthalten
661 aktive Polygonobjekte, jedoch **keine gespeicherte aktive
Explosionsstufe**. Die 29745 Referenzvarianten sind deshalb
hypothetische Stufen und Masken/Overrides auf temporären
Objektkopien, keine beobachteten ursprünglichen Explosionen.
Keine neuen Ablehnungen bei bisher gültigen aktuellen
Objektvarianten dieser Referenzmatrix. Das private Archiv blieb
unverändert und wird nicht veröffentlicht.

Quellen: [FIREBALL.C 919–950](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L919-L950),
[Trümmer 323–350](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L323-L350),
[verzögerte Stufen 1033–1132](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1033-L1132),
[OBJECT.C 2034–2059](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2034-L2059).

**Nächstes Forschungspaket:** aktive Explosionsziele außerhalb des
Polygon-Renderers, insbesondere der unbedingte Zugriff des
Löschhelfers auf die Render-Union. Lebensdauer, Ziel-ID/-Slot,
mehrere Stufen sowie nicht bereits gespeicherte Explosionspfade
bleiben gesondert zu untersuchen. Kein Originalspieltest oder
Schreibfreigabe.
