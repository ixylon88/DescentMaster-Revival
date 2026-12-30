# Kampagnenweite Zeit, Punkte und Statistik

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_CAMPAIGN_OBSERVER.md)
· [PR #346](https://github.com/ixylon88/DescentMaster-Revival/pull/346).

![Zwei gewöhnliche Tode, Geheimlevel, Rückkehr und einmalige Kampagnenbuchung](figures/d1-native-campaign.svg)

## Was bleibt, was wird abgerechnet?

Ein neues Schiff ist nicht eine neue Mine. Die ersten beiden Tode im
synthetischen Level 10 erhalten 25.123 Punkte, einen gezählten Robotertod,
die bereits entfernte Geisel und die lokale Flugzeit. Der Passagier ist
verloren. Erst beim tatsächlichen Minenwechsel werden Zeit, ursprüngliche
Minenpopulation und gerettete Geiseln dem Kampagnenaggregat gutgeschrieben.
DOS zählt die Nenner schon beim Eintritt; Win64 erst beim Abschluss.

| Zustand | Flugticks der Mine | Kampagnenticks verbucht | Punkte | Leben | Gerettet / ursprünglich |
|---|---:|---:|---:|---:|---:|
| Continue 1 | 245 | 0 | 25.123 | 2 | – |
| Continue 2 | 707 | 0 | 25.123 | 1 | – |
| 10 → −1 | 768 | 768 | 34.223 | 1 | 0/2 |
| −1 → 11 | 61 | 829 | 46.723 | 1 | 1/4 |
| Game Over in 11 | 2044 | 2873 | 47.723 | 0 | 1/6 |

Die echte Win64-Funktion ScoreProgress liefert 47 ganze Sekunden und
16% Rettungsquote (abgeschnitten), 100% Robotertodesquote (1/1). Die
Geisel im letzten Level bringt noch 1.000 Punkte, aber keine Rettung und
keinen Abschlussbonus. Die künstlichen Minen sind keine Originallevels.
Der Prüfer führt den Koordinator bewusst selbst aus; die GUI-Pfade sind
separat statisch untersucht.

## Eine fehlende Zeitkomponente

Nach dem normalen Ausgang des Geheimlevels läuft der echte separate
Fluchtcontroller noch 748 Ticks (12,47 s). Der vorherige Flugbesitzer
bleibt bei 61 Ticks eingefroren. Das Kampagnenaggregat steht bei 829
Flugticks / 13 ganzen Sekunden; mit den beobachteten Fluchtticks wären es
1577 / 26. DOS aktualisiert die Spielerstatistik vor der Endlevel-Verzweigung,
Win64 übergibt beim Abschluss nur flight->Ticks(). [Win64 #262](https://github.com/ixylon88/Descent-Win64/issues/262).
Kein behaupteter exakt gleich langer DOS-Fluchtlauf.

## Drei getrennte historische Grenzfehler

- **SCO-02:** Ein vorzeichenbehaftetes Stundenbyte kann 128 Stunden nicht
  speichern, sobald der strikte 3600Q-Übertrag ausgelöst wird. [DOS #112](https://github.com/ixylon88/Descent/issues/112);
  im Win64-Kampagnenaggregat strukturell vermieden, [Audit #141](https://github.com/ixylon88/Descent-Win64/issues/141).
- **SCO-03:** Die historischen signed-short Robotertodeszähler können
  32768 nicht repräsentieren. Win64 verschiebt das Problem durch uint16:
  zwei echte Abschüsse mit kontrolliert initialisierten Zählern ergeben
  32767 → 32768 und 65535 → 0. [DOS #113](https://github.com/ixylon88/Descent/issues/113),
  [Win64 #261](https://github.com/ixylon88/Descent-Win64/issues/261).
- **SCO-04:** Der Quotient kann trotz darstellbarer Eingabezähler über
  die signed-short-Grenze hinausgehen, Beispiel 328/1 → 32800%.
  150% sind hingegen legitime Statistik, da erzeugte Roboter nicht zum
  Eintrittsnenner gehören. Win64 multipliziert breit und begrenzt auf
  32767. [DOS #114](https://github.com/ixylon88/Descent/issues/114), [Win64 #261](https://github.com/ixylon88/Descent-Win64/issues/261).

Quellseitig belegte Grenzen, kein behaupteter DOS-Absturz oder Nachweis
ihrer Erreichbarkeit in der unveränderten Originalkampagne.

## Bedeutung für DIFF

Separat erhalten: Kampagnenaggregat, aktueller Minenzustand und
Eintrittsbasis, Pilot (Score, Leben, kumulative Todeszahl), bereits
gutgeschriebene Rettungen, aktuell an Bord befindliche und verlorene
Geiseln sowie Zeiten mit vollständigen Tickresten. Finish ist additiv,
nicht idempotent. Derselbe Minenabschluss darf nur einmal verbucht
werden. Zwei Teilzeiten von 59 und 1 Tick ergeben eine Sekunde, nicht
null. Der gerundete Highscore allein reicht deshalb nicht als Savegame.
Keine neue Speicherfreigabe in Tod, Flucht oder Abschluss.

GCC 14.2.0, optimierter und fail-fast UBSan-Lauf samt 108 geprüften
Quellblobs: PASS und identische Ausgabe. Kein reales DOS-/Windows-Spiel,
GUI oder Dateischreibtest; keine Engine-Änderung.
