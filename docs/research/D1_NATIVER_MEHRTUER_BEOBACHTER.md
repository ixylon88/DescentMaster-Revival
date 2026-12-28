# Mehrere aktive Türen: Die Reihenfolge ist eigener Spielzustand

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_MULTI_DOOR_OBSERVER.md)
· [Vorheriger Versuch](D1_NATIVER_TUER_BLOCKADE_UMKEHR.md)

Bei einer einzelnen Tür können wir ihre Phasen und Zeitwerte getrennt
beobachten. Bei mehreren gleichzeitig aktiven Türen kommt die
Reihenfolge der Aktualisierung hinzu. Der bereits als
[DW-04 / DOS #42](https://github.com/ixylon88/Descent/issues/42)
dokumentierte historische Fehler ist im Win64-Kern ausdrücklich
kompatibel beibehalten: Beim Entfernen eines Eintrags rückt sein
Nachfolger auf, doch die Schleife setzt mit dem nächsten Index fort.

![Gleiche beobachtete Türzustände, unterschiedliche aktive Reihenfolge und Folgeticks](figures/d1-native-multi-door-order.svg)

Der Versuch nutzt vier künstliche Korridorsegmente mit drei
unabhängigen gewöhnlichen automatischen Türen A, B, C. Die dauerhafte
Definitionsreihenfolge ist stets A,B,C; die Aktivierungsreihenfolge
wird vor Tick 1 durch drei explizite öffentliche Triggeraufrufe
hergestellt. Das Schiff bleibt im Zentrum des Ursprungssegments,
ohne Kontakt oder Blockade. Alle Fälle werden mit 420 gleichen Ticks
ausgeführt. Vor Tick 330 wird die Tonwarteschlange in allen Varianten
ausdrücklich geleert, um die beobachteten Zustände unabhängig von den
bereits ausgelösten Tonanforderungen zu vergleichen.

## Gleich lange Türclips

Es werden tatsächlich alle sechs Aktivierungspermutationen geprüft.
Bei Tick 350 sind nicht nur Zahl und Menge der aktiven Türen gleich,
sondern sämtliche hier beobachteten Werte einschließlich der
per Identität zugeordneten Zustände, Zeiten, Flags, Durchgangstabelle,
Schiffsdaten, globaler Zeit und leeren Tonwarteschlange.

Im Folgetick 351 schließt die erste Tür vollständig und wird entfernt.
Die zweite rückt nach und wird übersprungen; die dritte wird noch
aktualisiert und ebenfalls entfernt. Bei Reihenfolge ABC bleibt B,
bei ACB bleibt C, bei BAC bleibt A – jeweils auch in der umgekehrten
Reihenfolge mit derselben mittleren Tür. Der übergangene Eintrag
behält Rohzeit 53521 und Frame 1, die zwei anderen sind mit
Rohzeit 54613 inaktiv. Tick 352 schließt den verbliebenen Eintrag;
die Projektionen werden wieder gleich. In diesem Versuch waren alle
drei Durchgänge vor Tick 351 schon gesperrt.

## Unterschiedlich lange Türclips

A und C erhalten die doppelte Spielzeit, B behält die kurze.
Bei Tick 351 wird B entfernt. Je nach Position seines aktiven
Eintrags entsteht ein anderer Ablauf.

| Reihenfolge | B entfernt an Position | Übersprungen | Freigaben A/B/C bei Tick 361 | Letzte Tür inaktiv |
| --- | --- | --- | --- | --- |
| BAC | Anfang | A | 100 | 402 |
| ABC | Mitte | C | 001 | 403 |
| ACB | Ende | keine | 000 | 402 |

Ohne Überspringen erreicht die jeweilige lange Tür bei Tick 361 den
Rohzeitwert 65536 und Frame 2; der Durchgang ist gesperrt. Mit einem
fehlenden Tick-Schritt von 1092 bleibt sie bei 64444 / Frame 3 noch
für einen weiteren Tick passierbar. Bei Tick 362 sind alle Durchgänge
gesperrt. Beim späteren Entfernen von A oder C hängt die Aktualisierung
des verbleibenden Eintrags erneut von seiner Position ab. In ABC
wird C ein zweites Mal übersprungen (Tick 401) und erst 403 entfernt.
Dies sind tatsächlich beobachtete Durchgangsmasken, noch kein
Sicht- oder Kollisionsvergleich eines Verbrauchers der Maske.

## Warum das für Spielstände wichtig ist

Die vollständige *hier beobachtete Projektion* zweier
unterschiedlicher Aktivierungsverläufe stimmt bei Tick 350 überein;
bei denselben Eingaben im Folgetick unterscheidet sie sich dennoch.
Damit kann es keine allgemein korrekte Fortsetzungsfunktion geben,
die allein diese Projektion als Eingabe kennt. Wir müssen die
spielrelevante Reihenfolge erhalten oder ihre äquivalente
Rekonstruktion beweisen; die konkrete Repräsentation im späteren
logischen DIFF ist weiterhin offen.

Neun Fälle à 420 Ticks, 7560 neue Zustands- und 3780 Reportpräfixvergleiche
pro Build, 147 zusätzliche gleiche Vor-Endpunkte der Verlaufspaarungen,
unterschiedliche Folgezustände und Durchgangsmasken, fünf neue
Mutationskontrollen, neun Resetkontrollen. Optimiert und mit UBSan
identische Rohwerte. Kein neuer unabhängiger DOS-Bug,
keine Behauptung über Original-DOS-Laufzeit, keine Änderung am
Spielkern, keine tatsächliche Wiederherstellung.
