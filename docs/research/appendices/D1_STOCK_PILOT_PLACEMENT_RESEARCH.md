# Fortsetzung: Pilot und ursprüngliche Abholobjekte auf gemeinsamer Basis

[PR #377](https://github.com/ixylon88/DescentMaster-Revival/pull/377) ·
[PR #376](https://github.com/ixylon88/DescentMaster-Revival/pull/376) ·
[Win64 #317](https://github.com/ixylon88/Descent-Win64/pull/317) ·
[Vertrag](../../file-formats/D1_STOCK_PILOT_PLACEMENT_RESEARCH.md) ·
[Reproduktion](../../../modern/tools/D1_STOCK_PILOT_PLACEMENT_RESEARCH.md).

![Gemeinsame Minenbasis und unabhängige Zustandsbesitzer](../figures/d1-stock-pilot-placement.svg)

Die verifizierte Mineneintrittsbasis enthält neben den Minen- und
Ressourcenidentitäten auch den tatsächlichen Eintrittspiloten,
Schwierigkeitsgrad und Regeln. Eine Differenz wird danach nicht zu
einem neu erzeugten Standardpiloten addiert, sondern ersetzt nur die
veränderten Felder des **zugehörigen** Eintrittspiloten. Das schützt
insbesondere den Eintrittsscore für die Abrechnung einer späteren Mine.
In den nativen Feldern gibt es 23 einzelne speicherbare Blätter,
darunter jedes Munitionsfeld separat. Signatur und normale Lebensphase
folgen dem Eintritt, der Killzähler folgt dem Eintritt und den
Todesdatensätzen (Sättigung); Waffenauswahl des Launchers folgt dem
rekonstruierten Inventar. Keine zweite Autorität.

Für verifizierte Basis B, Eintrittspilot E und Mengen D (eingesammelte
Originalordinale) und P (veränderte getypte Pilotwerte):

```
Anwesenheit(o) = Anfangsanwesenheit(o) AND (o not in D)
Pilot(f) = P(f), wenn f in P; sonst E(f)
```

Der zweite Zusammenhang speichert den absoluten Endwert, nicht den
Zuwachs. Nur bei diesem bewusst kontrollierten Abholversuch ist die
eindeutige Belohnung aus D ableitbar: Schild +12, Energie +12,
Geisel +1 und Score +1000. Im allgemeinen Flug wirken weitere
Zustandsbesitzer, so dass der Pilot nicht aus D berechnet werden darf.
Beim Laden werden keine Abholereignisse wiederholt.

**Ausgeführt:** erneute unabhängige Originalminenprüfung (30 Minen,
998 Masken) gegen die private #317-Diagnose, vier gespeicherte
kombinierte Forschungsfragmente und Rücklesungen: 657 Byte (leer),
699 Byte (Schild Nr. 13), 738 Byte (Geisel Nr. 34), 740 Byte
(Schild/Energie Nr. 2, 6). Rohwerte 7.340.032 = 112 * 65.536.
Das vorhandene native Protokoll nennt die Feldpfade; die exakten Werte
sind in den überprüften nativen Assertions festgelegt, nicht als
einzelne Laufzeitwerte exportiert. 43 Negativkontrollen, drei
abgetrennte Modelle für fraktionale Werte, nichtstandardmäßigen
Eintritt, Byte- und Scoreüberlauf sowie Kill-Sättigung. Kein neuer
nativer Flug. Die erste Geheimemine meldet Schildänderung und genau
eine Abholung, aber kein Originalordinal; kein vollständiges Fragment
dafür konstruiert.

**Präzisierte Schreibregel:** Win64 vergleicht immer die gespeicherten
HOG/PIG-Prüfsummen mit aktuell verifizierten Bytes. Nur exakte
Übereinstimmung beider Dateien kann eine Bearbeitung zulassen; auch dann
müssen die logische Basis, Regeln, der vollständige Kandidat und die
Schreibtransaktion gültig sein. Eine semantisch gleichwertige
HOG-Umsortierung oder anders kodierte Ressource ist nicht automatisch
bearbeitbar. Sechs Modellkontrollen, davon zwei mit tatsächlichen
Ressourcenpuffern im Speicher (HOG-Umsortierung, PIG-Byteänderung bei
unveränderter Gameplay-Prüfsumme). Kein geändertes Originalasset
geschrieben. Existierende Lese-/Wiederherstellungspolitik bleibt
gesondert. [Plan-Issue Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)
enthält diese Anforderung.

DOS DGSS v7 besitzt dagegen keine historisch gespeicherten Prüfsummen.
Die bestehende [Ressourcenkontext-Forschung](../../file-formats/D1_RESOURCE_CONTEXT_PROFILE.md)
korreliert den Spielstand mit den tatsächlich im ausgewählten
Spieleverzeichnis vorhandenen Ressourcen und validiert die aktuelle
Zuordnung. [Receipt-Schema 3](../../file-formats/D1_ACTIVATION_RECEIPT_V3.md)
bindet die geprüften Dateien während der Transaktion. Das beweist
nicht die im historischen Lauf verwendeten Bytes; keine bloße
Namens-/Verzeichnisübereinstimmung erlaubt das Schreiben. Keine neue
DOS-Schreibfreigabe, kein neu belegter historischer Fehler.

Nächster Schritt: exakter Feldvertrag für den gemeinsamen nativen
Disk-Kandidaten, insbesondere externe Autorität für Rettungszeitpunkt,
Rückmeldungen, Spielzeit, Todesliste und gespeicherten Eintritt;
anschließend nativer Datei-Kaltstart mit Vergleich des Folge-Ticks.
