# 01.01.2027 – Exakter Feldvertrag für den ersten Drei-Raum-Spielstand

Ergänzung zur [Fortsetzung des Forschungsberichts](../DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md)
nach [PR #369](https://github.com/ixylon88/DescentMaster-Revival/pull/369).
Dies ist ein einzelner Nachtrag, keine neue fortlaufende Chronik;
die technischen Detaildokumente bleiben autoritativ.

Der [Feldvertrag](../../file-formats/D1_THREE_ROOM_FIELD_CONTRACT.md)
und die [maschinell prüfbare Tabelle](../../file-formats/D1_THREE_ROOM_FIELDS.tsv)
konkretisieren die 86 Speichergruppen als 150 Klauseln mit 257 benannten
Mitgliedern in 31 Satzfamilien (einschließlich Kontext,
Ableitungen und ausdrücklicher Ausschlüsse). Nicht jede Gruppe ist im
ersten Dialog-/Dateiversuch zugelassen. Dieselbe Struktur für den
ursprünglichen und den aktuellen Pilotzustand bedeutet insbesondere
nicht dieselbe Autorität: Der Eintritt bleibt Basisanker.

Der vorhandene native Kontrollflug A hat eine erfundene Drei-Raum-Mine,
einen stationären Roboter und keine Pickup-Platzierungen. Nach 20 ms
ist Tick 1 abgeschlossen, zwei Laserbolzen leben, Energie = 98,
und zwei Homing-Raketen stehen zur Verfügung. Der Vergleich in #226
prüfte die Wiederherstellung im Speicher bis Tick 40; eine native
Dateiwiederherstellung folgt erst noch. Für die tatsächliche Abnahme
eines entfernten Basisobjekts planen wir P als getrennte Variante
mit zwei festen Schlüsselplatzierungen. Der blaue Schlüssel muss
wirklich aufgenommen werden; der rote bleibt Grundlage. Keine
nachträgliche simulierte Aufnahme durch einen Parser.

![Drei logische Identitätsräume und belegte/freie Poolplätze](../figures/d1-three-room-field-contract.svg)

Wesentlich sind drei unabhängige Identitäten: Roboterplatzierung,
Pickup-Platzierung und Pilotprojektil. Der fortlaufende Schusszähler
identifiziert in diesem Profil einen direkten Pilotschuss unabhängig
vom wiederverwendbaren Pool-Slot. Der Besitzerwert -1 bedeutet Pilot,
während -1 in den beiden Zielreferenzen kein Ziel bedeutet.
Roboter-Slot 0 ist leer, obwohl der Index innerhalb der Basis liegt.

Der freie Teil des gemeinsamen Pools (128 Bolzen- plus 128 Effektplätze)
ist eine geordnete Folge F. Belegte Indizes O und F bilden disjunkt
sämtliche 256 Plätze. Der nächste Allokator verwendet F[0], nicht
min(F). Ein Bolzen mit Lebensdauer genau null kann noch wirksam sein.
Ebenso erhalten wir den vorherigen begrenzten Homing-Array-Präfix
und die vollständige Menge gesehener Roboter getrennt.

Die Tick-Zeit wird als T(n) = floor(n/60) · 65536 +
floor((n mod 60) · 65536/60) abgeleitet. Aus dem Skalenrest
r = 200000000 nach Tick 1 werden durch weitere 13,333,333 ns
999999980 Einheiten bei weiterhin Tick 1; eine Nanosekunde später
ist Tick 2 mit r = 40 erreicht. Freie Slotreihenfolge, der gepufferte
Raketeninput, der unabhängige Launcher-Frame und der ursprüngliche
Eintritt sind eigene Informationen, keine Ableitungen aus Position
oder der aktuellen Anzahl der Schüsse.

Private C++-Mitglieder benötigen explizite portable Abbildung:
Kampffarbwerte, optional gemischte Darstellung, Pickup-RNG,
abgeschlossene Fade-Phase, tatsächliche Vorwarnungszeit auch
während ruhiger Ticks, ausstehende/ausgelieferte Audioereignisse
und alle relevanten unabhängigen RNG-Wörter. Eine alte
Launch-Diagnose ist dagegen kein erneut auszuführender Start.
Kein Struct-Abbild, keine rohen Zeiger, keine implizite
Float-Konvertierung großer Ganzzahlen.

**Neuer Win64-Audit: [#307](https://github.com/ixylon88/Descent-Win64/issues/307).**
Der native Kontakt mit schädigenden Wänden (Lava) führt einen
eigenen Zufallsstrom und eine Sperrzeit für das nächste Zischen.
Beide Mitglieder werden beim Reset initialisiert, aber nicht vom
LauncherCheckpoint übernommen. Deshalb ist für allgemeinere
Spielstände ein expliziter Vergleich beim nächsten echten Kontakt
notwendig; dies ist zunächst ein statisch belegter Auslassungsbefund.
Der Drei-Raum-Flug A/P hat keinen schädigenden Wandadapter und ist
nicht betroffen. Kein neuer historischer DOS-Bug abgeleitet.

Ein Datei-Codec muss zuerst die deklarierte Basis und die Phase
erkennen, sämtliche Feldtypen, Abhängigkeiten, Reihenfolgen und
Referenzen prüfen, auf frischer Basis wiederherstellen und die
Kandidatenprojektion vor der Aktivierung vergleichen. Ein ungültiger
Ladeversuch darf weder die laufende Sitzung noch den letzten guten
Spielstand ersetzen. Für DescentMaster bleibt zunächst die vollständige
Inspektion und ein validierter unveränderter Roundtrip vorgesehen;
eine einzelne Energieänderung am Live-Pilot ist ein separat
vorgeschlagener Editor-Test, keine allgemeine Schreibfreigabe.

**Prüfung:** [Aufrufe und Grenzen](../../../modern/tools/D1_THREE_ROOM_FIELD_CONTRACT.md).
Python 3.12.16; 150 Klauseln, 257 Mitglieder, 31 Satzfamilien,
86 Gruppenzuordnungen, vier Forschungs- und 43 Code-/Test-Blobs.
14 Unit-Tests einschließlich geänderter Feldautorität, Slotpartition,
Referenztypen, begrenzter Tombstones, Restzeit und Null-/false-
Unterscheidung PASS. Diagramm gerendert und betrachtet. Kein
C++-Build, keine neue Laufzeitausführung, keine durchgeführte
Pickup-Variante P, kein natives Datei-Roundtrip und kein DOS-Fix.

Nächster Schritt: tatsächliche explizite Extraktion der nativen
Mitglieder und unabhängige logische Projektion für A, P als getrennten
Fixture-Versuch implementieren und qualifizieren. Danach erst die
Versionierung und konkrete Repräsentation mit den fünf Datei-Testlanes.
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)
bleibt offen.
