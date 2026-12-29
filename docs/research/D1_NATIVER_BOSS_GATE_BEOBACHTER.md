# Boss-Helfer: Obergrenze, Tod und Wiederholungsversuche

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_BOSS_GATE_OBSERVER.md) · [PR #340](https://github.com/ixylon88/DescentMaster-Revival/pull/340)

![Helfergrenze, zwei Todesphasen, freigegebene Quote und blockiertes Objektbudget](figures/d1-native-boss-gate.svg)

## Die Obergrenze ist nicht die Zahl in der Bedingung

Bei Schwierigkeit d wird ein Gate erst gesperrt, wenn vor der Geburt mehr als 2d+3 aktive Boss-Helfer vorhanden sind. Daher sind 4/6/8/10/12 möglich. Das ist keine neu belegte Fehlberechnung. Nach einer erfolgreichen Geburt wartet der Boss strikt länger als I=(5−d/2) Sekunden; nach einem fehlgeschlagenen Versuch strikt länger als I/4. Keine sofortige Wiederholung im selben Tick. Der Effekt wird bereits oberhalb des halben Intervalls angefordert; nach dem rückdatierten Fehler bleibt er im erreichten Bereich. Zwei Zufallsziehungen für Typ/Raum selbst bei voller Helferquote, vier bei zugelassenem Count, aber fehlendem Platz oder Objektbudget.

Bei Schwierigkeit 2: erster Versuch bei 241, Wiederholung bei 302, danach 363, falls weiterhin blockiert. Ein gewöhnlicher Roboter oder Pilot am ersten Punkt verhindert die Geburt; ein neuer zufälliger Punkt ist bei 302 möglich. In der vollen 349-Slot-Präfix-Variante scheitern alle drei; keine neue Identität, kein neues Gitter, kein Gate-Cue.

## Ein Abschuss ist nicht die Freigabe des Rumpfes

Zwei tatsächlich abgefeuerte Salven in getrennten Flügen, d=0, mit identischem Gate-Takt. In einem fällt der Retry in den Todestimer, im anderen in die sichtbare Explosion (siehe Bild). Der Rumpf hat negative Schilde und zählt weiter als Boss-Helfer. Erst nach tatsächlicher Entfernung fällt die Quote von vier auf drei. Der Wiederholungsversuch bei 1657 erzeugt Slot 10, nicht erneut den alten Slot 6. Ein Kill/123 Punkte, keine Energie, obwohl der künstliche Typ feste Energieinhalte hat.

## Ein neuer Win64-Audit: Lebensdauer der Identität ≠ Kapazität

[Win64 #250](https://github.com/ixylon88/Descent-Win64/issues/250). Gleiches Experiment mit 345 statt 6 Basisslots (größtenteils leer). Nach vier Geburten und dem Tod des ersten Helfers bleiben 349 logische Slots plus der Pilot belegt, obwohl nur drei Helferrümpfe aktiv sind. Bei 1657 scheitert der Versuch erneut; bei 1733 und 1809 sind auch alle temporären Effekte weg, der Platz ist geometrisch zulässig, und dennoch gibt es keine Geburt. Der normale Vergleichslauf erzeugt bei 1657 den Ersatz. Der Port bewahrt absichtlich geordnete Identitäten, zählt diese aber zugleich als Aufnahmebudget. Diese Reproduktion ist kein Nachweis eines Problems in einem bestimmten Kampagnenlevel. Zu entscheiden ist, ob und wie physisches Budget und logische Identitätshistorie getrennt werden sollen, ohne alte Referenzen erneut an wiederverwendete Besitzer zu hängen.

Der historische DOS-Quelltext gibt normale gelöschte Objektplätze an die Freiliste zurück. Er zählt den Typ und das Creator-Tag, nicht die Schilde; Löschmarkierung und tatsächlich freigegebener Slot sind getrennt. Zeitpunkte eines DOS-Retail-Laufs bleiben offen. Die bestehende historische Ziellistenduplikation KI-13 und der Statistikfehler gewöhnlicher Fabriken KI-18 bleiben eigene Befunde. **Kein neuer DOS-Bug** hier.

## Inhaltsregel

Energie aus Boss-Helfern wird unterdrückt, auch wenn ein bereits besessenes Quad-Upgrade zunächst in Energie umgewandelt wurde. Ein Schild bleibt bestehen; ein besessener Vulcan kann stattdessen Munition liefern. Die unterdrückte direkte Energie zieht keinen Zufall; ersetzte Energie verbraucht zunächst die Ersetzungsziehung. Der Gate-Zufallsstrom ist davon unabhängig. Acht direkte Item-Fälle sowie tatsächliche Helfer-Tode bestätigen die hier untersuchte feste Inhaltsregel.

## Aussage für den späteren DIFF

Der Zeitpunkt des letzten Versuchs (inklusive Rückdatierung), getrennte Zufallszustände, Herkunftstag, unveränderliche Identität, negativer Schildwert, Todesphase und aktive Hülle sind unterschiedliche Zustände. Quotenfreigabe, Effekte und echte Allokation sind ebenfalls getrennt. Fehlgeschlagene Versuche brauchen keine fiktiven neuen Objekte, wohl aber ihre Zeit-/RNG-Folgen. Der Boss-Checkpoint ist bei diesem Pin bewusst noch ausgeschlossen.

420 Zeitfälle/40 Retry-Paare, 800 Ziehungs-/Cap-Fälle, acht Inhaltsfälle, zehn echte native synthetische Laufpaare mit 15.058 Tickvergleichen und 22 bewusst abgewiesenen Captures; optimierte und UBSan-Ausgabe bytegleich. Keine Originalspielausführung oder Schreibfreigabe. Nächster Schritt: Tarnung, Teleport und eigene Schadens-/Todesphasen des Bosses in Wechselwirkung mit dem Gate.
