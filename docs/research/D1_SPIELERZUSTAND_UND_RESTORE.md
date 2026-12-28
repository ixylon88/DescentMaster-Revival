# Spielerzustand, Waffenzeitgeber, Anzeige und Zufall beim Restore

Fortsetzung von [PR #310](D1_WELTZUSTAND_UND_WIEDERHERSTELLUNG.md).
Die [technische Detailreferenz](../file-formats/D1_PLAYER_RESTORE_CONTRACTS.md)
enthält gepinnte Quellen, Zustandsübergänge, Prüffälle und die Abgrenzung
zum aktuellen Descent-Win64. Betrachtet wird historisches Registered
Descent 1.5, Einzelspieler, v7-Speicherstand innerhalb eines Levels.

## 1. Was der Spieler-Datensatz nicht enthält

Die gespeicherten Werte für Schild, Energie, Punkte, Inventar,
Waffenauswahl, Tarnung und Unverwundbarkeit sind nicht gleichbedeutend
mit einem vollständigen Zustand der Spielersteuerung. Der historische
Restore konstruiert zuerst die Mine, liest den Spielerzustand ein und
setzt einige Uhren bewusst neu. Andere Zustände liegen außerhalb des
Spieler-Datensatzes und fehlen im Spielstand.

![Gespeicherte Werte, ausgehender Sitzungszustand und Restore-Grenze](figures/d1-player-restore-boundaries.svg)

Sei S der gespeicherte Zustand und H die Geschichte der ausgehenden
Sitzung. Für einen exakten logischen Restore wäre die erste nachfolgende
Entscheidung bei gleichen Eingaben nur von S und der Levelbasis abhängig.
Historisch ist sie teilweise auch von H abhängig.

Beispiel: Ein Spielstand enthält GameTime = 10 s. In der ausgehenden
Sitzung wurde die letzte Raketenwarnung auf derselben Renderseite bei
100 s erzeugt. Die historische Warnuhr bleibt beim Restore erhalten:
Bei weiterhin gültiger Warnvoraussetzung kann sie erst wieder nach
rund 90 s (zuzüglich Warnintervall) auslösen. Dies folgt aus der
Quelllogik, nicht aus einer neuen Messung im Originalspiel.
Auch die Leuchtkugel-Sperre und die alternierenden Abschusspositionen
können vom vorherigen Spiel abhängen.

## 2. Nachgeholte Salven

Ist ein Schusszeitgeber länger überfällig, kann ein historischer
Schussaufruf mehrere Salven abarbeiten. Der Rückgabezähler wird
akkumuliert und bei jeder Iteration erneut für den Energieabzug benutzt.
Bei konstantem Energiepreis C pro Salve, jeweils erfolgreicher Zulassung,
hinreichender Energie und hier ohne Rundung ergibt sich

```text
E_linear(n) = C n
E_DOS(n)    = C (1 + 2 + ... + n) = C n(n+1)/2.
```

![Linearer gegenüber kumuliertem Energieverbrauch bei fünf Salven](figures/d1-catch-up-energy.svg)

Für drei nachgeholte Salven mit C = 2 fallen statt sechs zwölf
Energieeinheiten an. Die Munition folgt einer anderen Abzugslogik;
die Formel darf nicht pauschal auf alle Waffen und Ressourcen
übertragen werden. Ein bereits eingecheckter synthetischer
DOS-Referenzlauf im Win64-Repo bestätigt den Effekt.
Win64 erhält diese historische Abrechnung bisher bewusst. Die normale
feste 60-Hz-Simulation schränkt die Mehrfachsalven ein; das ist keine
allgemeine Garantie für alle Dispatch- und Wiederanlauffälle.

## 3. Abbruch, Auswahl und Zustand

Der Wechsel weg von Fusion verwirft den ausstehenden automatischen
Abschuss, nicht jedoch zwingend den bereits geladenen Energiezustand.
Ein späterer Wechsel zurück kann an diese alte Ladung anknüpfen, ohne
die Initialgebühr erneut einzuziehen. Die erste Gebühr wurde bereits
entrichtet; es handelt sich nicht um kostenlose Energie.
Der laufende Restore setzt ausstehende Aktionen dagegen nicht als exakte
Fortsetzung aus dem gespeicherten Spiel wieder ein.

Einige Zustandsdomänen, die für einen logischen DIFF auseinanderzuhalten
sind:

- Gelöste Eingabe einer Simulationseinheit, logische noch nicht
  verbrauchte Eingabekante und Betriebssystem-Eingabewarteschlange.
- Waffenwahl, nächster Schuss, vorige Dispatch-Uhr, alternierende
  Abschussphase, Fusion-Ladung und noch ausstehender Abschuss.
- Aktive Tarnung/Unverwundbarkeit, Startzeit und Ablauf; der historische
  Timeout prüft strikt größer als 30 Sekunden, nicht größer gleich.
- Echter geladener Punktestand, kurzfristiger Punktehinweis und
  bereits verbrauchtes Soundereignis.
- Zufallszustand und Reihenfolge der Verbraucher. Die
  DOS-Palettenabnahme kann bei kurzen Frames selbst ohne sichtbaren
  Farbton einen Zufallswert verbrauchen. Ein gemeinsamer Seed allein
  genügt daher nicht für eine identische Fortsetzung.

Auch die Cruise-Einstellung wird pro Eingabeauswertung in
Fünf-Prozent-Schritten geändert; die Anzahl der Auswertungen ist
relevant. Render-/Warnphase, Eingabe, Zeitfortschritt und primärer Schuss
sind beim Vergleich getrennt zu beobachten.

## 4. Einzelbefunde und Nachverfolgung

| DOS-Bug (erwarteter Fix: patch15a) | Beobachtung | Win64-Audit |
| --- | --- | --- |
| [#96 / WPN-01](https://github.com/ixylon88/Descent/issues/96) | Kumulativer Energieabzug bei nachgeholten Salven | [#141](https://github.com/ixylon88/Descent-Win64/issues/141): bewusst nachgebildet |
| [#97 / WPN-02](https://github.com/ixylon88/Descent/issues/97) | Fusion: abgebrochener Termin bei erhaltener Ladung | [#141](https://github.com/ixylon88/Descent-Win64/issues/141): bewusst nachgebildet |
| [#98 / RST-05](https://github.com/ixylon88/Descent/issues/98) | Geerbte Leuchtkugel-Sperrzeit | [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| [#99 / RST-06](https://github.com/ixylon88/Descent/issues/99) | Geerbte Spreadfire-Ebene | [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| [#100 / RST-07](https://github.com/ixylon88/Descent/issues/100) | Geerbte Raketen-Abschussseite | [#177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| [#101 / HUD-01](https://github.com/ixylon88/Descent/issues/101) | Volle HUD-Liste entfernt älteste Meldung vor Duplikatprüfung | [#141](https://github.com/ixylon88/Descent-Win64/issues/141): bewusst nachgebildet |
| [#102 / HUD-02](https://github.com/ixylon88/Descent/issues/102) | Raketenwarnung übernimmt spätere absolute Warnuhr | [#177](https://github.com/ixylon88/Descent-Win64/issues/177): relative Uhr |
| [#103 / HUD-03](https://github.com/ixylon88/Descent/issues/103) | Kurzfristiger Punktehinweis überlebt älteren Punktestand | [#177](https://github.com/ixylon88/Descent-Win64/issues/177): explizite Feedback-Löschung |
| [#104 / AUD-01](https://github.com/ixylon88/Descent/issues/104) | Neuer Schlüssel fordert im Einzelspieler zweimal den Sound an | [#141](https://github.com/ixylon88/Descent-Win64/issues/141): ein Ereignis |

Bei #104 ist die doppelte **Anforderung** belegt, nicht eine akustisch
beobachtete Verdoppelung; der veröffentlichte historische Backend-Code
erlaubt diesen Schluss nicht. Bei #103 ändert sich nur die
Punkteanzeige, nicht der gespeicherte Punktestand. Für die anderen
Befunde bleiben die jeweiligen Laufzeitvoraussetzungen maßgeblich.
Die bereits erfassten Zeitüberlauf- und RNG-/Persistenzbefunde werden
nicht als neue Fehler dupliziert.

## 5. Nachweisgrenze und nächster Schritt

Der [datenfreie Prüfer](../../modern/tools/verify_d1_player_restore_contracts.py)
verifiziert optional 13 historische und 21 aktuelle Dateien anhand
exakter Git-Blob-IDs, prüft die bereits vorliegenden synthetischen
Referenzdaten sowie die begrenzten, unabhängigen Modelle. Dies ist
kein neuer DOS-/Win64-Laufzeitmitschnitt. Die weiteren Zeugen stehen
unter [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).

Als Nächstes sollen die bisher getrennt erforschten Zustände in eine
gemeinsame Eigentümer-, Feldgültigkeits-, Phasen- und Persistenzmatrix
überführt werden: historische v7-Felder, normierte bzw. fehlende
Zustände, Win64-DIFF-Kandidaten, ableitbare Werte und explizit nicht
wiederzugebende externe Ereignisse. Zunächst Forschungs- und
Validierungsgrundlage, kein neues Speicherformat und keine Schreibfreigabe.
