# PR #156 – Inneres Waffenmodell: dieselbe Maske, andere Wurzelmenge

Fortsetzung des [Forschungsberichts](DESCENT_TECHNIK_UND_MATHEMATIK.md)
nach [PR #155](DESCENT_TECHNIK_UND_MATHEMATIK_PR155.md).
[PR #156](https://github.com/ixylon88/DescentMaster-Revival/pull/156) ·
[Formatreferenz](../file-formats/D1_INNER_WEAPON_VALIDATION.md) ·
[Reproduktion](../../modern/tools/D1_INNER_WEAPON_VALIDATION.md)

Das äußere Modell einer Waffe steht im gespeicherten
Objekt. Das optionale innere Modell stammt dagegen aus der
Waffendefinition. Der Zeichner kann bei geringem Abstand
beide nacheinander darstellen. Dabei übergibt er dieselbe
Teilmodellmaske und dieselben Winkel. Ein gültiger Index
für das äußere Modell ist also noch nicht notwendigerweise
ein gültiger Index für das innere.

![Zwei Modellkontexte mit derselben Teilmodellmaske](figures/d1-inner-model-validation.svg)

Seien a und i die Modell-IDs, n(m) die jeweilige Anzahl der
Wurzeln des Modells m und p die gespeicherte Teilmodellmaske.
Für eine mögliche Innenzeichnung gilt zusätzlich zur
äußeren Prüfung:

$$
0\leq i < N,\quad i<85,\quad
1\leq n(i)\leq 10,\quad 0\leq p<2^{n(i)}.
$$

Zusammen lautet die Maskengrenze
$p < 2^{\min(n(a),n(i))}$. Im Bild besitzt A vier und B zwei
Wurzeln. Die Maske p=4 wählt Wurzel 2: 4 < 16 gilt außen,
4 < 4 gilt nicht innen. Bei p=0 werden dagegen beide Modelle
als Ganzmodelle mit jeweils eigener LOD-Kette ausgewählt;
die normalen Texturlisten sind unabhängig. Eine Nichtnullmaske
umgeht die LOD-Auswahl in beiden Zeichnungen.

Die Prüfung folgt dem tatsächlich gespeicherten Objekttyp
und Renderer, nicht allein dem nominalen Waffentyp. Bei
einem Texture Override wird das Innenmodell gar nicht
gezeichnet. Negative innere IDs (nicht nur −1) überspringen
die zweite Zeichnung; Null dagegen ist ein gültiger
Modellindex. Wir betrachten den Nahsicht-Zweig konservativ
als erreichbar, ohne eine bestimmte Kameraposition
vorauszusetzen.

Im C89-Kern genügt dieselbe Teilmodell-Prüffunktion
für beide Aufrufe. Aus der ohnehin gelesenen Waffentabelle
werden 30 weitere Bytes in die Metadaten übernommen;
kein zusätzlicher Asset-Lesevorgang, keine zusätzliche
Heap-Allokation.

## Ergebnisse

| Matrix | Akzeptiert | Abgelehnt | Gesamt |
|---|---:|---:|---:|
| Synthetische Objektprüfungen | 12336 | 43599 | 55935 |
| Referenz-Objektvarianten | 901 | 318 | 1219 |
| Gezielte Referenz-Ressourcenmutationen | 7372 | 5732 | 13104 |
| Summe | 20609 | 49649 | 70258 |

Alle Vergleiche stimmen mit dem unabhängigen Python-Orakel
überein. 4430 zusätzliche Ablehnungen gegenüber #155.
1297 PIG- und 85 Ressourcenprüfungen bestanden.
14 neue integrierte Fälle, alle 17 Streaming-Testgruppen
und 14 Python-Tests bestanden. Die 36026 Vergleiche aus
#155 erneut ohne Abweichung.

Wichtig: Alle 661 Original-Polygonobjekte in 15 zugeordneten
In-Level-Spielständen bestehen zwar, aber nur eines ist ein
Polygon-Waffenobjekt und keines aktiviert das mögliche
Innenmodell. Wir haben somit noch kein positives originales
Innenmodell-Spielstandsbeispiel. Die gezielten synthetischen
Fälle und disponiblen Kopien liefern diesen Testumfang.
Keine vollständige Spielstandprüfung, kein Lauf des
Originalspiels und keine Schreibfreigabe.

Quellen: [OBJECT.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L674) ·
[POLYOBJ.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POLYOBJ.C#L532-L607) ·
[WEAPON.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.H#L140-L156) ·
[STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L948-L954).

**Nächstes Forschungspaket:** spätere Modellwechsel (insbesondere
dying/dead-Referenzen und ihr Masken-/Override-Kontext),
getrennt vom normalen Waffenmodell-Aufbau. Netzwerk,
numerische Geometrie und Cache-Lebensdauer bleiben offen.

Fortsetzung: [PR #157 – Modellwechsel bei Explosion und Zerstörung](DESCENT_TECHNIK_UND_MATHEMATIK_PR157.md).
