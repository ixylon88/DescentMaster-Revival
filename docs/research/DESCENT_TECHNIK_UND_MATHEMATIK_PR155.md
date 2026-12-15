# PR #155 – C89: Textur-Override und Teilmodellmaske

[PR #155](https://github.com/ixylon88/DescentMaster-Revival/pull/155) ·
[Formatreferenz](../file-formats/D1_OVERRIDE_VALIDATION.md) ·
[Reproduktion](../../modern/tools/D1_OVERRIDE_VALIDATION.md)

Fortsetzung von [Descent – Technik und Mathematik der Engine](DESCENT_TECHNIK_UND_MATHEMATIK.md). Dieser eigenständige Abschnitt ergänzt den Forschungsbericht; die historischen Dokumente bleiben unverändert.

Ein Detail aus der LOD-Forschung betrifft nicht das Modell
selbst, sondern die Liste, die der Aufrufer ihm übergibt.
Bei einem Texture Override besitzt der Aufrufer zehn
Bitmap-Index-Plätze, aber er befüllt davon nur so viele,
wie das **Startmodell** benötigt. Modell B darf normalerweise
eine andere Anzahl eigener Texturen besitzen als Modell A.
Wird jedoch dessen Ersatzliste verwendet, könnte B auf einen
Platz zugreifen, den A überhaupt nicht initialisiert hat.

![Ersatztexturen: initialisierte Einträge, Ganz- und Teilmodell](figures/d1-override-list-validation.svg)

Im synthetischen Beispiel braucht A drei Texturen und
B fünf. Bei der normalen Liste ist das erlaubt. Bei einem
Ganzmodell-Override dürfte B dagegen die Plätze 3 und 4
lesen: sie sind zwar physisch vorhanden, aber nicht
initialisiert. Bei einer gültigen Teilmodellmaske wird
LOD umgangen, sodass nur das aktuelle Modell berücksichtigt
werden muss. Null ist eine gültige Textur-ID; erst −1
bedeutet „kein Override“.

Sei n die Anzahl der deklarierten Teilmodelle und p der
vorzeichenlos interpretierte 32-Bit-Rohwert der Maske.
Wir verlangen unabhängig vom Override:

$$
0\leq p < 2^n,\qquad 1\leq n\leq 10.
$$

Sei c(m) die Texturanzahl des Startmodells m und S(m)
die Menge aus m und allen Nachfolgern seiner bereits
geprüften LOD-Kette. Beim aktiven Override gilt:

- Teilmodell (p ungleich Null): c(m) <= 10.
- Ganzmodell (p = 0): c(m) <= 10 und
  max(c(j) für j in S(m)) <= c(m).

Die zweite Bedingung betrachtet konservativ alle Ketten-
nachfolger, unabhängig vom aktuellen Blickpunkt. Die normale
Modellliste bleibt von dieser speziellen Grenze unberührt.
Das ist keine globale Forderung nach abnehmenden Texturlisten.

Der C89-Kern speichert zwei Bits in einem Byte je Modell
für die beiden Aufruferfälle. Er verwendet dafür die schon
vorhandene Deskriptor- und LOD-Schleife; 85 zusätzliche
temporäre Bytes und 85 logische Metadatenbytes je Instanz,
kein neuer Heap oder zusätzlicher Asset-Lesevorgang.
Die Bitmap-ID stammt aus der bereits geprüften Textures-
Tabelle und den zugehörigen Eclip- und Low-Memory-Kandidaten.
In der Referenz sind das zusammen 765 bzw. 592 verschiedene
Bitmap-Kandidaten, alle mit 64 x 64 Pixeln und gültiger ID.
Die Anzahl sagt nichts über die tatsächlich gezeichneten
Flächen oder Cache-Lebenszeiten aus.

### Prüfungen

Die aus dem vorherigen Arbeitsstand wiederhergestellte
Implementierung wurde erneut lokal kompiliert und getestet.
1282 PIG-Prüfungen und 64 Ressourcenprüfungen in C89/UBSan
(gegenüber 1265 und 52 zuvor), keine Fehler. Das Python-
Orakel kombiniert den alten Validator mit einem unabhängig
formulierten Mengen-/Maskenprädikat.

| Matrix | Akzeptiert | Abgelehnt | Gesamt |
|---|---:|---:|---:|
| Synthetische Objektdatensätze | 3192 | 9038 | 12230 |
| Referenz-Objektdatensätze | 8593 | 15203 | 23796 |

Alle 36026 Vergleiche stimmen überein. Fünf passende PIG-
Vorkommen, 78 Modelle erlauben beide Override-Modi.
Von 1769 Objektplätzen in 15 unterschiedlichen, direkt
zur passenden Installation zugeordneten In-Level-Spielständen
sind 661 aktive Polygon-Objekte; alle bestehen, alle haben
Maske Null, neun verwenden eine Ersatztextur. Das ist eine
isolierte Objektprüfung, kein vollständiger Spielstandtest.
Die 12 neuen integrierten Fälle und alle 16 Gruppen der
Streaming-Selbsttests bestehen; Originalarchiv unverändert.
14 Python-Selbsttests des bisherigen Modellinspectors
bestehen ebenfalls. Abbildung gerendert und kontrolliert.

Quellen: [ursprünglicher Override-Aufrufer](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L674) ·
[LOD und Teilmodellzeichnung](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L527-L607).
Kein Spieltest, kein lokaler Plattformbuild, keine
Schreibfreigabe. Die CI wird getrennt geprüft.
Nächster Schritt: innere Waffenmodelle, insbesondere der
tatsächlich gespeicherte Typ und Renderer sowie ihr eigener
LOD-/Teilmodell-Kontext. Modellwechsel, Netzwerk, numerische
Geometrie und Cache-Lebensdauer bleiben separat. #54 offen.

Fortsetzung: [PR #156 – Inneres Waffenmodell](DESCENT_TECHNIK_UND_MATHEMATIK_PR156.md).
