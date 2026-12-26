# DOS-FVI: Schreibstellen und Ziel-ABI eines kleinen Messzeugen

Fortsetzung von [#295 – Feldgültigkeit und Messbaum](D1_FVI_FELDGUELTIGKEIT_MESSBAUM.md).
[Technische Detailreferenz, Quellanker, Messplan und reproduzierbare Prüfungen](../file-formats/D1_DOS_FVI_WITNESS_SITES.md).
Referenzen:
[historisches DOS f6fb1c30](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
[reproduzierbare DOS-Referenz dc623d63](https://github.com/ixylon88/Descent/tree/dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac).
Keine Änderung am Spiel, an dessen DOS-Branches, an Win64 oder am
Speicherformat. Die DOS-Forschung bleibt der nächste Schwerpunkt.

## 1. DOS ist hier nicht gleich 16 Bit

Die originale Makefile nennt bereits den 386-C-Compiler und den
DOS/4G-Linker. Die heutige Referenz verwendet Watcom mit `-zp1`,
also Byte-Packing. Die 32-Bit-Zeiger und Ints nehmen je vier
Bytes ein, ein Short zwei; das historische `fix` ist ein
32-Bit-Long mit 16 Nachkommabits.

| Feld der FVI-Abfrage | Offset (Byte-Packing) | Größe |
| --- | ---: | ---: |
| p0, p1 (Zeiger) | 0, 4 | je 4 |
| Startsegment, Radius | 8, 12 | je 4 |
| thisobjnum (signed short) | 16 | 2 |
| Zeiger auf Ignorierliste | 18 | 4 |
| Flags | 22 | 4 |
| **Gesamt** | | **26** |

Bei einer Vier-Byte-Ausrichtung liegen die letzten beiden
Felder stattdessen bei 20 und 24; Gesamtgröße 28. Das
Ergebnisobjekt selbst hat in beiden Modellen 448 Bytes.
Ein passendes Ergebnislayout allein wäre also keine ausreichende
ABI-Prüfung. Die Originaldeklarationen aus den gepinnten
Header-Blobs wurden temporär und unverändert bis auf Kommentare
in zwei freestanding GCC-i386-Modellen geprüft. Beide
Layoutmodelle bestanden; ein tatsächlicher Watcom-Lauf ist
damit noch nicht belegt.

Das Messformat soll überhaupt keine Zeiger enthalten und
keine nativen Strukturen als Ganzes kopieren. Der Radius 1/4
beispielsweise ist im Spiel der Rohwert 16384, nicht eine
Gleitkomma-Näherung. Identitäten benötigen Objekt-Slot **und**
Signatur; Vorzeichen und Sentinels werden bewahrt.

## 2. Die kleinste sinnvolle Beobachtung

![Messstellen im ursprünglichen FVI-Ablauf und unabhängiger Messpuffer](figures/d1-dos-fvi-witness-sites.svg)

Wir wählen zuerst einen tatsächlich erreichten Aufruf von
`player_is_visible_from_object`
([AI.C:993–1035](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L993-L1035)).
Er nutzt Radius 1/4, transparente Wände plus Objektprüfung,
und verlangt keine Segmentliste.
Der Mündungspunkt kann bei einer fehlgeschlagenen Segmentortung
auf die Roboterposition zurückgesetzt werden; der Originalcode
bewegt daraufhin sogar den Roboter in Richtung Segmentmitte.
Ein vor der Prüfung gespeicherter Mündungspunkt wäre in diesem
Fall **nicht** der tatsächliche Anfragepunkt. Der Zielpunkt
ist die vom Roboter angenommene Spielerposition, nicht
zwangsläufig die tatsächliche Position des Schiffs.

Die Quellstellen sind einzeln benannt: Wrapper-Eintritt,
Startprüfung, erster Pass, tatsächliche Masken, ausgewählte
Objekt- und Wandkontakte, Rekursion, Rücksprung,
Wiederherstellung ausgewählter Globals, gegebenenfalls
Radius-null-Retry und öffentliche Rückgabe. Die abschließende
KI-Entscheidung 0/1/2 ist getrennt von der FVI-Rückgabe:
Ein freier Strahl ist noch kein Beweis, dass das Ziel im
Sichtkegel liegt. Nur auf dem tatsächlich erreichten Zweig
ist das neu berechnete Skalarprodukt vorhanden.

Besondere Vorsicht ist beim bereits bekannten
[FVI-03, DOS #38](https://github.com/ixylon88/Descent/issues/38)
geboten: Der Spezialtest kann nach einem erfolglosen
Geradenlöser nicht beschriebene Parameter benutzen.
Auch eine spätere Schreiboperation macht einen davon
abhängigen Punkt nicht automatisch beobachtbar.
Der erste Messzeuge unterdrückt solche Punktwerte konservativ.
Kein zusätzlicher Geometrieaufruf, keine Initialisierung
der ursprünglichen lokalen Variablen, kein Eingriff in
die ursprüngliche Entscheidung.

Auch bei den bekannten
[globalen Feldherkünften #36](https://github.com/ixylon88/Descent/issues/36)
und dem
[Radius-null-Retry #39](https://github.com/ixylon88/Descent/issues/39)
bleiben Herkunft und Wert getrennt; die frühe
[BAD_P0-Rückgabe #37](https://github.com/ixylon88/Descent/issues/37)
darf weder aus einer Normale noch aus einer Liste künstlich
ein Ergebnis machen. Die
[Listen-Kopiergrenze #49](https://github.com/ixylon88/Descent/issues/49)
und die [bedingte Besuchsgrenze #7](https://github.com/ixylon88/Descent/issues/7)
bleiben eigene, bereits verfolgte Themen. Der erste AI-Zeuge
erhebt keinerlei Anspruch, die Spieler-Physikliste zu prüfen.

## 3. Messpuffer und seine eigene Grenze

Ein kleiner unabhängiger C89-Prototyp verwendet 256 Einträge
zu je 36 Bytes (9216 Bytes) und höchstens 16 offene
Beobachter-Scopes. Jeder Eintrag besitzt eine fortlaufende
Nummer, eigene Scope-/Elternidentität, Ereignisart,
Gültigkeitsmaske und vier vorzeichenbehaftete Rohwerte.
Die Grenzen gelten ausschließlich für die Aufzeichnung,
nicht für die Spielrekursion. Der Puffer soll statisch
außerhalb des Spielstacks gespeichert werden.

Wird die Grenze überschritten, bleibt das vorhandene Präfix
erhalten – weder werden alte Einträge überschrieben noch
fehlende Rücksprünge erfunden. Selbst ein vollständig gefüllter
Puffer gilt nur dann als vollständige Aufzeichnung, wenn das
tatsächliche Abschlussereignis hineingepasst hat. Null, -1
und nicht vorhanden sind verschiedene Aussagen. Im Messcode
werden keine nicht freigegebenen Quellfelder gelesen.
Ereignisgrammatik, Auswahl des konkreten Aufrufs, Feldherkunft
und Export sind noch keine implementierte DOS-Integration.

## 4. Prüfungen und nächster Schritt

Python 3.12.16 / GCC 14.2.0: neun exakte Quellblobs,
159 Quellanker, je 25 ABI-Prüfungen im gepackten und im
ausgerichteten i386-Modell. Der C89-Prototyp besteht je
201691 Prüfungen sowohl optimiert als auch mit UBSan.
Er wurde zusätzlich als gepacktes freestanding-ELF32-i386-Objekt
übersetzt; kein Watcom-Objekt, kein hermetischer DOS-Spieltest.
Der Prüfablauf ist
[reproduzierbar](../../modern/tools/verify_d1_dos_witness.py);
der [C89-Messpuffer](../../modern/tools/probe_d1_dos_witness.c)
liegt im selben PR. Die Abbildung wurde mit Inkscape 1.4
gerendert und visuell geprüft.

Als Nächstes sollen die notwendigen echten Watcom-ABI-Prüfungen,
der kontrollierte Referenzlauf und die praktische, auf einen
einzigen AI-Aufruf begrenzte DOS-Messintegration vorbereitet
werden. Beide Referenzausführungen (unverändert und instrumentiert)
müssen getrennt reproduzierbar bleiben. Timing,
Versuchsidentitäten, tatsächlich ausgeführte Schreibstellen
und Präfixvollständigkeit sind eigene Nachweise. Erst danach
wäre ein Vergleich mit dem Win64-Entwurf sinnvoll.
Dieser Schritt beweist keinen zusätzlichen eigenständigen
Spielbug, keinen DOS-Absturz und keine Laufzeitgleichheit.

**Fortsetzung:** [Ein erster isolierter KI-Sichtbarkeits-Messzeuge](D1_DOS_AI_MESSZEUGE_VORBEREITUNG.md).
