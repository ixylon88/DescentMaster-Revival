# PR #379 – Logische Roboteridentitäten, Nachkommen und Zufallszustand

[PR #379](https://github.com/ixylon88/DescentMaster-Revival/pull/379) · [Feldvertrag](../../file-formats/D1_GENERATED_ROBOT_RESEARCH.md) · [Reproduktion](../../../modern/tools/D1_GENERATED_ROBOT_RESEARCH.md) · [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

![Quellzustand, Objektbelegung und Zufallsfortschreibung bei der Erzeugung](../figures/d1-generated-robot-rng.svg)

## Die Identität eines Roboters ist keine Belegungsnummer

Die feste Minenbasis reserviert den vollständigen ursprünglichen Präfix. Neue Roboter werden in einer gemeinsamen Reihenfolge angehängt: logische Identität = Präfixlänge plus Index in der Liste der erzeugten Roboter. Das native Modell unterscheidet Kind, Roboterfabrik und Boss-Gate. Ein Kind bezieht sich auf den vorher existierenden, bereits zerfallenen Elternroboter; Geburtsort und aktuelle Position sind unterschiedliche Felder. Der native Code bewahrt auch nach Entfernung eines erzeugten Rumpfs dessen Identität, während nur der aktive Rumpf den entsprechenden Platz belegt. Letzteres ist ein Quellbefund; im neuen Versuch wird die Entfernung des ursprünglichen Elternroboters tatsächlich beobachtet, nicht die Entfernung eines erzeugten Kindes.

Der Versuch verwendet einen erfundenen Korridor mit einem ursprünglich vorhandenen Roboter in Slot 1; es handelt sich nicht um Kampfbeobachtungen in einer Originalmine. Bei Tick 7 stirbt er infolge des echten nativen Waffenflugs. Bei Tick 21 entsteht der Explosionszustand und es wird sein Inhalt freigesetzt. Bei Tick 36 verschwindet der Elternrumpf, während die Referenz auf sein ursprüngliches Auftreten bestehen bleibt. Der wiederhergestellte Flug und der ursprüngliche Flug stimmen in den beobachteten Feldern bei jedem dazwischenliegenden Takt überein. Bis Tick 66 ändern die tatsächlich erzeugten Roboter ihre Position, ihre Geburtsorte und ihre IDs bleiben erhalten. Die Geburtsmeldung wird einmal abgefragt; aus der Wiederherstellung entsteht keine neue Meldung.

## Der fehlgeschlagene Versuch ist nicht zustandslos

Der 32-Bit-Zufallszustand folgt der Abbildung
`s' = (1103515245*s + 12345) mod 2^32`.
Der 15-Bit-Wert ist `r = (s' >> 16) & 32767`. Bei zufälligen Inhalten wird zuerst die Wahrscheinlichkeit geprüft und nur im Erfolgsfall eine Anzahl ausgelost. Beim Streuen der Geschwindigkeitsrichtung werden drei Zufallswerte **vor** der Kapazitätsprüfung abgerufen.

Für q angeforderte Roboter und c verfügbare Plätze gilt im untersuchten nativen Helfer:
`erzeugt = min(q,c)`, `Streuabrufe = 3*min(q,c+1)`.
Hinzu kommen null, ein oder zwei Zufallsabrufe der Anzahlauswahl. Ist kein Platz da, bleibt ein angefordertes Kind aus, aber der erste fehlgeschlagene Versuch verbraucht drei Abrufe.

| Variante | Angefordert | Erzeugt | Zufallsabrufe | Neuer Zustand |
| --- | ---: | ---: | ---: | ---: |
| Fest | 2 | 2 | 6 | 2516284547 |
| Wahrscheinlichkeit 0/16 | 0 | 0 | 1 | 1103527590 |
| Wahrscheinlichkeit 16/16, Maximum 8 | 2 | 2 | 8 | 2633739833 |
| Ein freier Platz | 2 | 1 | 6 | 2516284547 |
| Kein freier Platz | 2 | 0 | 3 | 662824084 |

Die letzten beiden Fälle reservieren künstlich einen Präfix der Länge 347 bzw. 348; neben ihm belegen Pilot und Explosion je einen Platz. Sie beweisen den Unterschied zwischen tatsächlichen Identitäten und dem für das Ereignis verfügbaren Objektbudget, nicht das Verhalten eines so großen kommerziellen Levels. In vier zusätzlichen Helferprüfungen bestätigen wir auch die Abrufzahlen bei drei angeforderten Kindern und 0, 1, 2 oder 3 Plätzen: 3, 6, 9 bzw. 9.

**Konsequenz für DIFF:** Eine leere Liste erzeugter Objekte bedeutet keineswegs, dass der Zufallszustand unverändert geblieben ist. Der Zufallsstrom ist ein eigener Besitzer; er wird nur dann ausgelassen, wenn er tatsächlich auf seinem Anfangswert steht. Ebenso ist die Geburtsmeldung keine zweite Autorität für dieselbe Erzeugung.

## Belege und Grenzen

GCC 14.2.0 und Python 3.12.16; unveränderter Win64-#317-Baum mit 203 verifizierten Compilerabhängigkeiten; fünf native Flugläufe, vier getrennte native Helferprüfungen, 35 persistente Teilprojektionen (25 unterschiedliche Prüfsummen), 9 native Ablehnungen mit gültiger Wiederholung und 27 unabhängige Negativkontrollen. Die Dateien umfassen 220–2035 Bytes. Der vollständige Regressionstest #378 mit dem gemeinsamen Build-Helfer ist ebenfalls bestanden (204 Quellabhängigkeiten, 22 Teilprojektionen, 20 native und 19 unabhängige Negativkontrollen). Gegenkontrolle der Feldwerte, nicht eine unabhängige Physikintegration. Die Kinder besitzen in dieser Versuchsanordnung keine aktiven Waffen, animierten Modelle oder KI-Pfade. Die Quelle unterscheidet weitere Besitzer, die bislang nicht in diese Forschungsdateien aufgenommen werden. Kein neuer DOS-Fehler, keine neue Windows-/DOS-Ausführung, keine vollständige native Disk-Aktivierung oder Schreibfreigabe. Die Erzeugung weiterer Generationen, Tod erzeugter Roboter, Fabrik- und Gate-Zustände bleiben nächste separate Prüffälle.
