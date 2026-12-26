# Fortsetzung von PR #293 – innere FVI-Aufrufgrenzen und logischer Diff

Aufbauend auf [Eingaben, Zeit und Speicherzustand](D1_EINGABEN_ZEIT_UND_SPEICHERZUSTAND.md)
untersuchen wir den tatsächlich erreichten inneren Sicht-/Kollisionsaufruf.
[Technischer Vertrag, Quellen und Reproduktion](../file-formats/D1_INNER_FVI_BOUNDARIES.md).
Win64-Basis [ebd9561](https://github.com/ixylon88/Descent-Win64/tree/ebd9561782520c944d4ccf215f340132dc876221),
DOS-Basis [f6fb1c30](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Der Beobachter-Entwurf #185 bleibt während der reproduzierbaren
Build-Arbeit unangetastet.

## 1. Was der äußere Rückgabewert nicht verrät

Ein RobotSight-Aufruf kann bereits am fehlenden/inaktiven Pilotkontakt
scheitern. Erst danach wird mit Radius Q/4 (Q=65536) die echte
Intersection aufgerufen. Ein erfolgreiches Sichtsignal steht sowohl
für None als auch für Object mit lokalem Kontaktindex 0. In einem
tatsächlichen Test hat der gedachte Zielpunkt keinen Objektkontakt,
in einem anderen wird der Spieler getroffen: beide Male true.
Die Mündungsabfrage verwendet Radius null und verlangt einen
aufgelösten Raum; die Homing-Sicht Radius 16 ohne Objekte.
Der Reaktor erhöht im ersten Raum die Kandidatenradien, verwendet
aber für die eigentliche Wandprüfung Radius null.
DOS und Win64 kodieren die Typen Object und Bad-P0/Invalid sogar
mit verschiedenen Zahlen. Darum immer semantisch zuordnen.

Der portable Win64-Kern wurde mit und ohne eine unabhängige
Forschungsinstrumentierung in einer temporären Kopie der
Kollisionsübersetzungseinheit ausgeführt. Die öffentlichen
Ergebnisse und Zahlen der Wand-Callbacks sind in allen 24 Fällen
identisch. Die Instrumentierung beobachtet die tatsächlichen
Ereignisse; sie stellt keine zweite Abfrage und keine Spielrekonstruktion dar.

In einem Vergleich haben Pilot und Hindernis denselben numerischen
Trefferabstand 2146304. Zuerst wird Kontakt 1 geprüft und ausgewählt,
danach Kontakt 0. Der strikte Vergleich erlaubt keinen Austausch
bei Gleichstand. Die KI erhält false. Wird der zweite Kontakt
inaktiv, erhält sie true. Auch zwei geometrisch identische,
aber logisch verschiedene Kandidaten A und B werden bei
vertauschter Vektorreihenfolge mit demselben lokalen Trefferindex 1
identifiziert – nur die unabhängige Bindung unterscheidet A und B.
Der Index ist somit keine stabile Objektidentität.

## 2. Tatsächlicher Retry und gemischter Rückgabedatensatz

![Tatsächlich ausgeführter Radius-null-Retry mit beibehaltenem Typ](figures/d1-inner-fvi-retry.svg)

Bewusst extreme künstliche Geometrie, kein echter Spielstand:
Raum von z=-20 bis 20, Start z=0, Prüfradius 60, Ziel z=10.
Der erste Pass findet eine Wand mit Punkt z=-40, dem kein Raum
zugeordnet werden kann. Der zweite Pass verwendet Radius null,
meldet None und z=10 im Raum 0. Der endgültige Rückgabewert
bleibt Wall, behält die erste Wandnormale und Seite 4, enthält
aber Punkt und Raum des Retries. Ein zweiter Test mit Ziel z=40
liefert im Retry Wall bei z=20. Der Unterschied ist ein tatsächlich
ausgeführter Port-Nachweis für die bereits bekannte FVI-05-Regel
([DOS #39](https://github.com/ixylon88/Descent/issues/39),
[Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178)),
kein neuer historischer Fehler oder Nachweis seiner Erreichbarkeit
mit normalen Roboter-/Schiffsradien.

Ebenso tatsächlich beobachtet: Drei Räume werden in der Reihenfolge
0,1,2 besucht, der Wandtreffer liefert aber den Pfad [0,2].
Bei freier Sicht entsteht [0,1,2]. Die bereits bekannte
FVI-07-Kopiergrenze ([DOS #49](https://github.com/ixylon88/Descent/issues/49))
ist im Win64-Port beibehalten, ohne den historischen uninitialisierten
Quellpräfix zu übernehmen. Eine absichtlich lange Punktabfrage
erreicht die 99-Raum-Grenze; ihr Invalid-Ergebnis ist belegt und
nicht etwa eine verlorene Diagnosezeile.

Für die spätere Messung sind tatsächliche Eintritts-, Auswahl-,
Rückkehr- und Verbrauchsgrenzen mit gültigen Feldern zu trennen.
Keinen Pfad aus bloßen maskierten Flächen oder aus der Renderliste
ableiten. In DOS nicht beschriebene Felder und nicht ausgeführte
Zweige bleiben unbekannt bzw. ausdrücklich übersprungen.

## 3. Warum das für unseren logischen Diff wichtig ist

![Konkrete Datenbasis, logische Unterschiede und spätere Rekonstruktion](figures/d1-logical-diff-fvi.svg)

Die Idee für [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)
ist ein **logischer Diff bezogen auf die konkreten, initialisierten
Spieldaten**, nicht ein binärer Patch oder ein Eingabeprotokoll.
Den Spielzustand aus der passenden Baseline und den logischen
Abweichungen wiederherstellen. Eine unveränderte Levelwand muss
nicht erneut gespeichert werden. Eine geänderte Tür, ein entferntes
oder hinzugekommenes Objekt, ein unabhängiger Timer oder eine
entscheidungsrelevante Reihenfolge hingegen darf nicht mit
„unverändert“ verwechselt werden. Auch das explizite Zurücksetzen
auf einen Standardwert ist von einem fehlenden Eintrag zu trennen.

Umgekehrt muss ein abgeschlossener FVI-Aufruf nicht mitsamt
Rekursionsstack, temporären Masken und Diagnosespur gespeichert
werden. Nur die für spätere Aufrufe/Verbraucher relevante logische
Information bleibt erhalten. Ob sie exakt aus der Baseline bzw.
dem Zustand abgeleitet werden kann, entscheidet ein Vergleich
mit der ununterbrochenen Fortsetzung, nicht ein bloßes
Speichergrößen-Argument. Die Version der Regeln und die Version
der Darstellung sind unabhängig. Noch keine Festlegung eines
Schemas, keine Produktionsimplementierung.

## 4. Verifikation und Ausblick

Python 3.12.16, GCC 14.2.0 (C++17, striktes Warnungsprofil):
18 exakt geprüfte Git-Blobs und 95 Quelltextanker, zwei tatsächliche
Builds, 24 übereinstimmende öffentliche Fallausgaben, 1028 erfasste
innere Ereignisse, 111 Beobachtungsprüfungen und 8 zurückgewiesene
Widersprüche. 134 bestehende Producer-/Zuordnungs-/Schemakontrollen
und 4 frühere Rechenprüfungen erneut bestanden; die 36 Prüfungen
des bestehenden #293-Exports bestanden separat (Export nicht neu
erzeugt). Beide SVGs mit Inkscape 1.4 gerendert und visuell geprüft.

Keine neuen Bug-Issues nötig; FVI-05/FVI-07 bleiben über bestehende
Issues verfolgt. Kein DOS-Lauf oder realer Level, kein Win64-Branch-
oder Speicherformat-Eingriff, keine zeitneutrale Instrumentierung
bewiesen. Forschungsbericht als verlinkte kleine Fortsetzung.
Als Nächstes: Feldgültigkeit und verschachtelte begrenzte
Messdatensätze für die spätere native Erfassung definieren, dann
die tatsächlichen DOS-Aufruf-/Ausgabepfade zuordnen.

**Fortsetzung:** [Feldgültigkeit und verschachtelte FVI-Messdatensätze](D1_FVI_FELDGUELTIGKEIT_MESSBAUM.md).
