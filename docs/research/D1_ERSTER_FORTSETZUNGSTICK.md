# Der erste Fortsetzungstick als überprüfbarer Vertrag

Die [Persistenzmatrix](D1_PERSISTENZ_MATRIX.md) aus PR #312 wird
hier in konkrete Vergleichsversuche überführt. Die
[englische Methodik](../file-formats/D1_CONTINUATION_PROTOCOL.md),
[Vergleichsprojektionen](../file-formats/D1_CONTINUATION_PROJECTIONS.md)
und maschinenlesbaren Tabellen sind die detaillierte Referenz.

## Eine zulässige Grenze ist nicht beliebig

Der vorgeschlagene erste Win64-Versuch findet nach einem **vollständig
abgeschlossenen gewöhnlichen Simulationstick** statt. Ein äußerer
Advance-Aufruf kann null, einen oder mehrere Ticks verarbeiten.
Restzeit, bereits verbrauchte und noch ausstehende Eingaben müssen
unterschieden werden. Ein Abbruch an der Tür einer C++-Funktion,
ein unterbrochener FVI-Aufruf oder eine Terminaltransition sind
keine automatisch zulässigen Speichergrenzen.

Historisches DOS v7 speichert dagegen mitten in der Eingabephase.
Bereits vor diesem Punkt können Eingaben gewirkt haben; der
Objektdurchlauf folgt später. Auch das Speichern selbst kann durch
Thumbnail und Morph-Normalisierung den laufenden Zustand verändern.
Die DOS-Grenze darf daher nicht als identischer nativer Tick
behandelt werden. Ein gemeinsames Beobachtungsvokabular bedeutet
keine numerische Gleichheit zwischen den Engines.

## Vier kontrollierte Läufe

![Vier kontrollierte Fortsetzungsläufe](figures/d1-continuation-lanes.svg)

A ist die Kontrolle mit gleicher Menüwirkung, aber ohne Capture.
B erfasst den Snapshot und läuft ohne Restore weiter.
C rekonstruiert aus genau diesem unveränderlichen Snapshot in einer
frischen Umgebung, D verwendet ihn in einem isolierten Kandidaten
mit gezielt anderer vorheriger Historie.

- A gegen B untersucht die Wirkung der Erfassung selbst.
- B gegen C untersucht die Wirkung der Wiederherstellung.
- C gegen D untersucht, ob nicht beabsichtigte Altzustände in die
  Fortsetzung gelangen.

Bedingungen sind identischer Engine-Build, Ressourcen, logisch
aufgelöste Eingabe und kontrollierte Versuchsphase. Tatsächlich
erreichte Entscheidungen, RNG-Aufrufe und Kandidatenreihenfolgen
sind Ergebnisse, nicht künstlich gleichzuschaltende Eingaben.

Sei X der Zustand an einer zugelassenen Grenze, S die Erfassung,
R die Rekonstruktion, F die Fortsetzung unter festgelegten Eingaben
und P die betrachtete semantische Projektion. Das gewünschte
Verhältnis für eine nicht verändernde Erfassung ist

```text
P(F(X)) = P(F(R(S(X))))
```

und unabhängig davon ist die Wirkung von S auf den laufenden
Zustand zu beobachten. Gleichheit einer endlichen Projektion
in einem Versuch beweist weder vollständige Zustandsgleichheit
noch alle zukünftigen Fortsetzungen.

## Die erste beobachtete Abweichung

![Anker und unvollständiges Präfix](figures/d1-continuation-anchors.svg)

Vor und nach Erfassung (P0/P1), isolierte Rekonstruktion (R0),
Tickbeginn (T0), beobachtete Entscheidungen (D) und Commit (T1)
bilden je nach Kontrast eine explizite Ankerfolge.
Ein nicht erreichter Zweig ist keine erfolgreiche Prüfung seiner
Werte; fehlende Beobachtung ist kein Nullwert. Bei einem bekannten
Unterschied hinter einem unbekannten Präfix bleibt der Unterschied
gültig, aber die früheste geplante Abweichung ist nicht gesichert.
Selbst ein vollständig beobachtetes Präfix beweist nicht die erste
Ursache. Abgeleitete Werte müssen in der konkreten Verbraucherphase
beobachtet werden; Listenreihenfolgen und stabile Identitäten
dürfen nicht durch Mengenvergleich verschwinden.

## Umfang und Prüfung

86 Zustandsgruppen → 86 Projektionen; 15 Versuchsgruppen mit
Stimulus, Positiv-/Negativkontrollen, Ankern und transitiven
bekannten Voraussetzungen (28–43 Gruppen je Versuch).
Dies ist kein vollständiger Mitglieder- oder Dateiformatentwurf.
Offene Feedback-Entscheidungen und noch unbekannte Verbraucher
bleiben offen.

Der datenfreie [Prüfer](../../modern/tools/verify_d1_continuation_protocol.py)
prüft Katalog und Abschluss zweifach, 7 fehlerhafte Katalogmutationen,
35 Vergleichs-/Negativfälle und 13 ungültige Records. 1872 isolierte
abstrakte Kalt-/Warm-Fortsetzungen sowie fünf Kandidatenmutationen,
eine Capture-Mutation und ein unvollständiger erster Anker wurden
lokal geprüft. 32 gepinnte Git-Blobs wurden bytegenau bestätigt.
Das erfundene Modell ist ausdrücklich keine Implementierung der
Engine oder ihres Zufallszahlengenerators.

**Noch kein Spiel ausgeführt, keine reale Speicherdatei
rekonstruiert, keine Produktions-Speicherfreigabe.** Kein neuer
unabhängiger DOS-Bug wurde nachgewiesen. Die bereits bestehenden
Audit- und Bug-Issues bleiben getrennt. Der erste lokale historische
AI-Boundary-Versuch ([DOS #50](https://github.com/ixylon88/Descent/issues/50))
und die native Planungsarbeit ([Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177))
bleiben offen; die Laufzeitbelege werden unter
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
verfolgt.

Nächster kleiner Schritt: einen schmalen, lesenden Beobachter für
den normalen abgeschlossenen nativen Tick und dessen
Nichtbeeinflussung konkret vorbereiten, bevor eine echte
Rekonstruktion oder Serialisierung implementiert wird.
