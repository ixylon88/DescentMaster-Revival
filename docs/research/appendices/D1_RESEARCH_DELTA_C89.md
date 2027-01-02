# Unabhängige ANSI-C89-Prüfung der logischen JSON-Differenz

[Formatvertrag](../../file-formats/D1_RESEARCH_DELTA_C89.md) ·
[Reproduktion](../../../modern/tools/D1_RESEARCH_DELTA_C89.md) ·
[Vorherige Hüllenprüfung](D1_RESEARCH_ENVELOPE_C89.md) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

Die physische Hülle allein genügt noch lange nicht: Ein Verfasser kann
für eine fehlerhafte Differenz ebenfalls CRC und SHA-256 berechnen.
Darum liest der neue unabhängige C89-Baustein die typisierten JSON-Werte
und die registrierte Minenbasis gemeinsam. Genau die verbrauchten
Bytes gehen in die Hüllenprüfung ein. Kein zweiter ungeprüfter Lesepfad,
keine Extraktion und keine Ausgabe veränderlicher Spielzustände.

![Prüfgrenzen und nächste Stufe](../figures/d1-research-delta-c89.svg)

## Struktur und Mathematik

Die Schlüsselreihenfolge ist lexikografisch, die logische Reihenfolge
einer Objektgruppe numerisch. Beispiel: 0, 1, 10, 2. Die exakte
aufsteigende Schlüsselreihenfolge erzwingt eindeutige Namen. Bei n
verschiedenen vollständigen Gruppen und sämtlichen Indizes aus
{0,...,n−1} ist die Indexmenge vollständig. Damit lassen sich auch
große Gruppen ohne allgemeine JSON-Baumstruktur prüfen. Elf explizite
Besitzergruppen prüfen den Umfang ihrer ersetzten Blätter, ihre
Typen, lokalen Werte und bestimmte Identitäten getrennt.

Die skalaren Schlüssel werden per Merge-Join mit B abgeglichen:
nicht gespeicherte Beobachtungen, Rezeptdaten und abgeleitete Spiegel
sind ausgeschlossen. Eintritts- und Zeit-/Zufallsanker sind Pflicht,
unveränderte Nichtanker sind redundant. Dezimalstellen werden exakt
verglichen; weder IEEE-754-Verlust oberhalb 2^53 noch native 64-Bit-
Arithmetik sind für diese Typprüfung erforderlich.

Der Restzeitgeber regulärer Ticks ergibt sich aus
(60 − (40n mod 60)) mod 60, denn 10^9 mod 60 = 40.
Erster, gepufferter und verbrauchter Cue-Schnitt haben eigene Regeln.
Dies ist eine begrenzte Phasenprüfung, keine komplette Rekonstruktion.

## Befund

83 Python- und 83 C++-Archive wurden getrennt geprüft (419 verifizierte
Hash-Einträge des vorhandenen #375-Handoffs). Von 120 bekannten
Negativfällen wurden 46 bereits durch die Hülle und jetzt weitere 71
durch die logische Stufe abgefangen. Zwei fehlerhafte Schussfrontiers
und ein fehlender wartender Cue bleiben bewusst als Negativfälle
der nächsten Stufe dokumentiert. Sie besitzen zulässige Feldformen,
aber inkonsistente Beziehungen im vollständigen Zustand. Sechs
zulässige abweichende Werte zeigen, dass nicht bloß die beobachtete
Datei oder ihr Hash erkannt wird.

146 unabhängige Grenzfälle (32 feldgeprüft, 114 verweigert),
insgesamt 438 Fälle je striktem C89- und ASan/UBSan-Lauf; beide
353-Fall-Hüllenregressionen bestanden. LeakSanitizer war
umgebungsbedingt deaktiviert. Alle Eingaben und verweigerten
Ausgabeobjekte unverändert. Kein neuer historischer DOS-Fehler,
keine neue native Flugmessung, keine Windows-/DOS-Ausführung.

## Fortsetzung

Der private nächste Kandidat ist A = B ⊕ Δ: nicht genannte Werte,
vollständige numerische Reihenfolgen und Beziehungen zwischen
Objektpool, Frontier und wartendem Cue rekonstruieren und mit den
unabhängigen früheren Orakeln vergleichen. FIELDS_ONLY bedeutet
lediglich diese Vorprüfung; die gesamte Integrationsmatrix, die
HOG/PIG-Prüfsummen und die Transaktionsgrenze bleiben unangetastet.
