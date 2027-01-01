# Fortsetzung: Eine logische Differenz für die erste Originalmine

[PR #376](https://github.com/ixylon88/DescentMaster-Revival/pull/376).

Nach [PR #375](https://github.com/ixylon88/DescentMaster-Revival/pull/375)
und [Win64 #315](https://github.com/ixylon88/Descent-Win64/pull/315)
hat [Win64 #316](https://github.com/ixylon88/Descent-Win64/pull/316)
die begrenzte In-Memory-Rekonstruktion eingesammelter Originalobjekte
bereits ausgeführt. Diese Fortsetzung liefert die davon unabhängige
Minenbasis und ein eng begrenztes persistentes Forschungsfragment.
[Vertrag](../../file-formats/D1_STOCK_PLACEMENT_RESEARCH.md) ·
[Werkzeug und Reproduktion](../../../modern/tools/D1_STOCK_PLACEMENT_RESEARCH.md).

![Unabhängige Minenbasis und Fixobjektdifferenz](../figures/d1-stock-placement-diff.svg)

Das Original enthält 77 Objektdatensätze in Level 1; darunter 24
Powerups und zwei Geiseln. Ihre Reihenfolge im RDL ist nicht die
Reihenfolge der nativen Abholobjekte: zuerst kommen alle Powerups,
dann die Geiseln. Ein Schild mit Originalordinal 13 erscheint in Slot 5;
die Geisel mit Originalordinal 34 in Slot 24. Zwei weitere tatsächliche
Kontakte betrafen Originalordinal 2 und 6 (Slots 0 und 3). Die
ursprüngliche Datensatznummer ist daher die persistente Identität,
nicht der temporäre Slot oder der Powerup-Typ.

Für eine verifizierte Minenbasis B sei b(o) der anfängliche
Anwesenheitszustand eines festen Abholobjekts und D die geordnete
Menge eingesammelter, zugelassener Originalordinale. Dann gilt

```
p(o) = b(o) AND (o not in D)
```

Ein anfänglich schon fehlendes Objekt bleibt ohne Differenzeintrag
fehlend. Ein gleichartiges zweites Schild bleibt erhalten. Die
Konstruktion ersetzt nicht das vollständige native Objektmodell;
Punkte, Energie, Schild, Geiseln an Bord, dynamische Drops und alle
weiteren Zustandsbesitzer folgen separat.

**Ausgeführt:** Unabhängige Python-Auswertung der privaten
Originalressourcen, aller 30 RDL-Minen (27 regulär + drei geheim),
998 unabhängig dekodierter Wandmasken und des bereits vorhandenen
nativen Win64-#316-Protokolls. Alle fünf Hashwerte je Mine sowie die
Anzahlen stimmen. Insgesamt 2.227 Roboter, 1.701 Powerups, 118
Geiseln. Vier tatsächliche Datei-Roundtrips des Forschungsfragments:
leere Differenz (509 Byte), Schild 13 (511 Byte), Geisel 34 (511 Byte),
Schild/Energie 2 und 6 (512 Byte). Die beobachteten Kontakte stammen
aus dem früheren nativen Versuch, nicht aus einem neuen Flug.
25 Negativkontrollen (darunter falsche Minen-/Ressourcenbasis,
doppelte/sortierwidrige Ordinale, falscher Objekttyp, Wiederbelebung
eines modellierten anfänglich fehlenden Objekts, gültiger Wiederholungsversuch)
und fünf synthetische RLE-Prüfungen.

Bei der ersten Geheimen Mine wurde im alten Lauf genau ein Gegenstand
beim ersten Tick eingesammelt; ohne protokolliertes Originalordinal
wird bewusst keine Identität abgeleitet. Ganze HOG/PIG-Hashes sind in
diesem Schritt zusätzlich zur semantischen Basis Pflicht; damit ist die
Forschungsadmission strenger als die native Identitätspolitik für
Ressourcenvarianten. Keine neue DOS-/Win64-Ausführung, kein
vollständiger Spielstand, kein Editor-Schreibzugriff und kein neu
belegter DOS-Fehler. Die nächste sinnvolle Schnittstelle ist die
gemeinsame Autorität für Pilotwerte und eingesammelte Objekte auf
derselben Basis, erst danach der echte native Datei-Kaltstart.
