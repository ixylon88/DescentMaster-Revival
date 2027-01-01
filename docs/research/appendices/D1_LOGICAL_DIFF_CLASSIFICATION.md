# 01.01.2027 – Logische Speichergruppen (Ergänzung zu PR #368)

Dieser einzelne Nachtrag gehört zur
[Fortsetzung des Forschungsberichts](../DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md)
und dokumentiert den bereits gemergten
[Research-PR #368](https://github.com/ixylon88/DescentMaster-Revival/pull/368).
Er enthält keine neue Versuchsreihe und begründet keine zweite Chronik.

## Basis und Differenz

Die Priorität liegt nach #367 auf dem gemeinsamen Speichervertrag für
Descent-Win64 und DescentMaster. Die DOS-Korrekturen für 1.5a bleiben
separat nachverfolgt.

Die vollständige
[86-Gruppen-Klassifikation](../../file-formats/D1_LOGICAL_DIFF_CLASSIFICATION.md)
und der [logische Vertrag](../../file-formats/D1_LOGICAL_DIFF_CONTRACT.md)
bewahren die früheren Gruppen und Beobachtungsfamilien.

![Neun Klassen und Wiederherstellung auf frischer Basis](../figures/d1-logical-diff-classes.svg)

Die frische Basis B = Construct(L,R,E) benötigt die identifizierten
effektiven Ressourcen L, Simulationsregeln R und den ursprünglichen
Pilotzustand beim Mineneintritt E. Der abgeschlossene Kampagnenledger H
ist separat zu erhalten, nicht aus dem aktuellen Score oder aus
verbliebenen Robotern zu errechnen. Jede Wiederherstellung geht von
einer frischen geprüften Basis aus; Spielstände bilden keine Delta-Kette.

| Primäre Klasse | Anzahl |
| --- | ---: |
| Kontext / Basisidentität | 5 |
| Erforderliche Anker | 6 |
| Exakte Wertänderungen | 31 |
| Objektlebenszyklus | 7 |
| Reihenfolge / Historie | 18 |
| Bedingte Ableitung | 6 |
| Externe Zustände | 7 |
| Zulässigkeitsbedingungen | 3 |
| Kausale Rückkopplung / Ausgabe | 3 |
| Gesamt | 86 |

Ein ausgelassener Wert bedeutet unverändert und ist von explizitem
Nullwert, false und fehlendem Ziel getrennt. Entfernung und Geburt
sind eigenständige Operationen; numerische Slots allein garantieren
keine Objektidentität. Eine geordnete fachliche Ereignisfolge darf nicht
durch die bloße kanonische Sortierung einer Datei ersetzt werden.

## Begründung und Konsequenzen

- Türen: Phase, Zeit, aktuelles Open-Bit und aktive Reihenfolge müssen
  zusammenpassen; ein Richtungswechsel ist nicht aus der Zeit allein
  rekonstruierbar.
- KI: Der Pfad hat einen tatsächlichen Eigentümer. Die übernommene
  Information darf nicht durch einen erfundenen historischen
  Speicherpool oder eine nicht vorhandene Ereignisliste ersetzt werden.
- Objekte: Entfernte Level-Objekte, neu erzeugte Nachkommen und Drops
  benötigen unterscheidbare Identitäten und referenzielle Integrität.
- Sicht und Effekte: Die kausale Information für weitere Spielschritte
  muss von Vorschau, Darstellungszustand und bereits ausgelieferter
  Ausgabe getrennt bleiben.

Die Kandidaten für Rekonstruktion sind TIME-03, OBJ-07, AI-13,
WALL-05, RCT-04 und OBS-05. Unter den zulässigen Uhrenbedingungen
gilt für die feste Tick-Umrechnung
T(n) = floor(n/60) · 65536 + floor((n mod 60) · 65536/60).
Relative Zeitgeber bleiben getrennt. Jede Ableitung erfordert
Äquivalenz beim ersten tatsächlich erreichten Verbraucher; die
Gruppenklassifikation ist keine pauschale Disk-Auslassungsfreigabe.

Für den Editor gilt weiterhin: Erkennen, Vorschau, vollständige
Validierung, unabhängige Schreibfreigabe. Speicherbarkeit allein erlaubt
keine isolierte Bearbeitung eines Felds; eine Änderung der Basis,
Eintrittsdaten oder Regeln braucht eine eigene Qualifikation.

## Reproduzierbarkeit und nächster Schritt

Der [Prüfaufruf und seine Grenzen](../../../modern/tools/D1_LOGICAL_DIFF_CLASSIFICATION.md)
dokumentieren die erneute lokale Prüfung des gemergten Standes:
86 Gruppen, neun Klassen, 15 Beobachtungsfamilien, 324 abstrakte
Wert-Roundtrips und neun Unit-Tests. Der durch #368 eingeführte
Katalogprüfer ist nicht der native Datei-Codec.

Als Nächstes folgt der genaue Feldvertrag für den zuerst zugelassenen
Drei-Raum-Checkpoint: Einheiten, Wertebereiche, Eigentümer, Zustandsprädikate
und referenzielle Identitätsdomänen. Danach erst folgen konkretes
Dateischema und native Schreib-/Ladeversuche.

Die [native Abnahme](https://github.com/ixylon88/Descent-Win64/issues/177)
und das [übergeordnete Research-Issue](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
bleiben offen. Keine Spielstands- oder Patch-Freigabe.
