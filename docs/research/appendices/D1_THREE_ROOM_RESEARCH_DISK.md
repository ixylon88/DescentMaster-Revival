# 01.01.2027 – Erster persistenter Drei-Raum-DIFF

Forschungs-PR [#374](https://github.com/ixylon88/DescentMaster-Revival/pull/374),
nach [#373](https://github.com/ixylon88/DescentMaster-Revival/pull/373)
und dem [nativen Rückkonstruktionsnachweis](D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md).
[Technische Formatspezifikation](../../file-formats/D1_THREE_ROOM_RESEARCH_DISK.md)
und [Werkzeuganleitung](../../modern/tools/D1_THREE_ROOM_RESEARCH_DISK.md).
Nachtrag zum [fortlaufenden Forschungsbericht](../DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md).

![Versionierter Umschlag, logischer DIFF, unabhängiger Leser und native Wiederherstellung](../figures/d1-three-room-research-disk.svg)

Anstatt einen kompletten Zustand zu speichern, enthält jede Datei
nur die Änderung D gegenüber der separat registrierten Basis B.
Im Manifest stehen Version, Regelidentität, Profil, Phase und
SHA-256 der Basis und der Differenz. Der Leser darf die Basis
nicht aus einem beliebigen von der Datei behaupteten Hash ableiten.
Er verlangt die für A beziehungsweise P registrierte Basis.
CRC und Hash prüfen Konsistenz, keine Authentizität und keine
inhaltliche Übereinstimmung mit einem früheren Flug.

Die eigentliche logische Operation lautet
R = apply(B, D). Unveränderte bekannte Werte werden aus B
übernommen, erforderliche Anker bleiben explizit. Für geänderte
geordnete Mengen wird die komplette Reihenfolge durch nummerierte
Felder erhalten. Der blaue Schlüssel besitzt in P eine explizite
Entfernungsoperation; die Identität des roten bleibt erhalten.
Der Radius-Cache ist kein zulässiger Deltaeintrag.

**Erste Größenmessung, ohne Kompression:** In A umfassen die 41
DIFF-Dateien 566.174 Byte statt 1.683.184 Byte für entsprechende
vollständige logische Zustandsdateien (−66,36 %). In P sind es
593.509 statt 1.734.502 Byte (−65,78 %). Beide zusammen benötigen
33,93 % der vergleichbaren vollständigen Zustandsdateien. Die
Basis wird dabei nicht pro Spielstand mitgeführt. Dieses Resultat
bezieht sich nur auf unsere zwei synthetischen Profile; es ist
keine allgemeine Kompressions- oder Leistungszusage.

**Abnahme:** 83 echte auf der Festplatte geschriebene und unabhängig
zweimal gelesene ZIP-Dateien; alle 83 nativen Rückkonstruktionen
und ihre vollständigen Fortsetzungen bestanden (1.764 native
Zustandsvergleiche und 166 unabhängige Rücklesevergleiche).
89 ungültige Archive/Inhalte, vier falsche Basisfälle, zehn
simulierte Schreib-/Aktivierungsfehler und zwei bereits beschädigte
alte Slots werden erkannt. Gültige, aber abweichende Werte und
Reihenfolgen bleiben unterscheidbar. Der externe Decoder besitzt
keine Schreibfreigabe. Die ursprünglichen Projektionen, Feldwerte und nativen
Rücklesedaten sind byteidentisch zu #373 (sechs Vergleiche).

Die Schreibtransaktion betrifft die Datei; die Ladetransaktion
betrifft den nativen Kandidaten. Ein gültiger Dateihash allein
ersetzt keinen der beiden Prüfwege. Atomarer Austausch im
getesteten Einzel-Schreiber-Ablauf ist keine allgemeine
Stromausfall- oder Mehrprozess-Garantie.

**Projektstatus:** Erstes enges persistentes Forschungsformat
qualifiziert. Keine produktive Win64-ZIP-Implementierung, kein
integriertes Spielmenü und keine DescentMaster-Schreibfreigabe.
Die nächste unabhängige Codec-Implementierung im Port muss gegen
diese Dateien und die Negativfälle geprüft werden, bevor der Editor
kontrollierte Änderungen vornimmt. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)
bleibt offen; kein neuer historischer DOS-Befund.

Fortsetzung: [Interoperabilität unabhängiger DIFF-Codecs](D1_THREE_ROOM_CODEC_INTEROP.md).
