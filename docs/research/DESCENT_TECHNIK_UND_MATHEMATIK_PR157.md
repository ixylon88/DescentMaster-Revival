# PR #157 – Modellwechsel bei Explosion und Zerstörung

Fortsetzung des [Forschungsberichts](DESCENT_TECHNIK_UND_MATHEMATIK.md)
nach [PR #156](DESCENT_TECHNIK_UND_MATHEMATIK_PR156.md).
[PR #157](https://github.com/ixylon88/DescentMaster-Revival/pull/157) ·
[Formatreferenz](../file-formats/D1_MODEL_REPLACEMENT_VALIDATION.md) ·
[Reproduktion](../../modern/tools/D1_MODEL_REPLACEMENT_VALIDATION.md)

Ein Polygonobjekt kann im Laufe seiner Existenz ein anderes Modell
erhalten. Dying bezeichnet die Variante für die Explosion,
Dead dagegen das nach dem Zerstören verbleibende Modell. Beide sind
separate Tabellen mit 85 vorzeichenbehafteten 32-Bit-Indizes.
Der Wert −1 schaltet die jeweilige Ersetzung aus; die Null ist
ein gültiger Modellindex.

![Zwei Modellreferenzen und unterschiedliche Explosionspfade](figures/d1-model-replacements.svg)

Für N deklarierte Modelle prüfen wir die beiden Tabellen D (Dying)
und E (Dead) unabhängig von den gerade gespeicherten Objekten:

$$
0\leq N\leq 85,\qquad
\forall m\in\{0,\ldots,N-1\}:\quad
D[m],E[m]\in\{-1,0,\ldots,N-1\}.
$$

Nicht belegte Quellen sind hier nicht Gegenstand der Prüfung.
Anders als bei LOD wird keine Kette bis zum letzten Glied verfolgt;
Selbstverweise und Zyklen werden daher nicht allein aufgrund ihrer
Graphstruktur abgelehnt.

Der interessante Teil ist der Übergang selbst. Sei m das
Ausgangsmodell, p die Teilmodellmaske, n(d) die Zahl der Teilmodelle
der ausgewählten Explosionsvariante d:

$$
d=\begin{cases}m&D[m]=-1\\D[m]&\text{sonst},\end{cases}
\qquad
p'=\begin{cases}1&n(d)>1\\p&n(d)=1.\end{cases}
$$

Mehrere Teilmodelle führen zur Erzeugung von Trümmerobjekten: jedes
erhält einen eigenen Teilmodell-Bitwert und übernimmt den
Textur-Override des Elternobjekts; das Elternobjekt erhält Maske 1.
Bei nur einem Teilmodell bleibt die vorherige Maske unverändert.
Der nächste Wechsel (falls E[d] vorhanden ist) ändert nur das
Modell und das Destroyed-Flag. Es ist also nicht automatisch
E[m]! Bei einer fehlgeschlagenen Explosionsobjekt-Allokation
kann der direkte Pfad hingegen E[m] einsetzen, ohne p zu ändern.

Im nächsten Schritt muss deshalb die tatsächlich wirksame
Maske zum jeweiligen Zielmodell passen, beispielsweise
$p'<2^{n(E[d])}$ bei vorhandenem E[d]. Eine Nullmaske benutzt
die Ganzmodell- und LOD-Regeln; eine Nichtnullmaske die
Teilmodellregeln. Die Textur-Override-Prüfung benötigt ebenfalls
das tatsächliche Modell. Zusätzlich müssen gespeicherte
Explosionsziele untersucht werden: der Löschhelfer greift sogar
ohne Renderer-Prüfung auf die Polygon-Render-Union zu.

## Ergebnisse

| Vergleichsmatrix | Akzeptiert | Abgelehnt | Gesamt |
|---|---:|---:|---:|
| Synthetische PIG-Varianten | 4068 | 720 | 4788 |
| Referenz-PIG und Mutationen | 191 | 156 | 347 |
| Summe | 4259 | 876 | 5135 |

Alle 5135 Vergleiche stimmen mit dem unabhängigen Python-Orakel
überein; 876 zusätzliche erwartete Ablehnungen gegenüber #156.
Fünf passende Installationen enthalten bytegleiche Referenz-PIGs
mit 78 deklarierten Modellen, einem Dying- und zwei Dead-Verweisen.
Die privaten Referenzen wurden nur gelesen, Mutationen liefen
auf temporären Kopien; keine privaten Dateinamen oder Prüfsummen
werden veröffentlicht. 1351 C89-PIG- und 85 Ressourcenprüfungen
sowie 18 integrierte Testgruppen (12 neue Fälle) bestanden.
Kein Lauf des Originalspiels und keine vollständige Schreibfreigabe.

Quellen: [BM.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L153-L165),
[BMREAD.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1334-L1356),
[FIREBALL.C: Trümmer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L323-L350),
[Modellwechsel](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L919-L950),
[unmittelbare Explosion](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L954-L1018),
[zeitverzögerte Explosion](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1033-L1132).

**Nächstes Forschungspaket:** konkrete Aufrufpfade mit Modellwechseln,
Masken- und Override-Kompatibilität, gespeicherte Explosionsziele
und Trümmererzeugung. Danach weitere Objektproduzenten, numerische
Geometrie, Netzwerk und Cache-Lebensdauer.

Fortsetzung: [PR #158 – Modellwechsel und Teilmodellmasken](DESCENT_TECHNIK_UND_MATHEMATIK_PR158.md).
