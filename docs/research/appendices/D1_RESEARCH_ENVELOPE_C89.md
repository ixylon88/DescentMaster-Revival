# Erste rein lesende C89-Stufe für das native Forschungsformat

[Detailvertrag](../../file-formats/D1_RESEARCH_ENVELOPE_C89.md) ·
[Reproduktion](../../../modern/tools/D1_RESEARCH_ENVELOPE_C89.md) ·
[Integrationsmatrix](../../file-formats/D1_INTEGRATION_MATRIX.md)

![Prüfgrenzen zwischen Dateihülle und vollständiger Spielstandszulassung](../figures/d1-research-envelope-c89.svg)

Die künftige unabhängige Editor-Implementierung muss auch auf älteren
Zielplattformen ohne moderne C++-Bibliotheken funktionieren. Der neue
ANSI-C89-Baustein prüft deshalb unabhängig, mit festen 512-Byte-Blöcken
und ohne dynamische Speicheranforderung, die bestehende A/P-Dateihülle.
Die beiden ZIP-Mitglieder werden nicht auf die Festplatte extrahiert.
Die registrierte ungespielte Basis B bleibt eine getrennte Eingabe.

CRC32 der Mitglieder, SHA-256 der Delta-Bytes und Abgleich mit der
fest registrierten Basis dienen unterschiedlichen Zwecken. Die
Prüfung der exakten Bytes ist keine Prüfung ihrer logischen Bedeutung.
Ein manipuliertes Delta, für das jemand neue korrekte Prüfsummen
berechnet, kann weiterhin unsinnige Werte enthalten. Selbst die
zulässige Beschriftung „buffered“ sagt noch nicht, dass die tatsächliche
Phasenlage dazu passt. Darum veröffentlicht der Leser nur den Status
ENVELOPE_ONLY mit Profil, deklarierter Phase, Byteanzahl und Hashes.
Auf Ablehnung bleibt auch das Ausgabeobjekt unverändert.

Der wiederhergestellte synthetische #375-Datensatz wurde anhand seiner
eigenen 419 Hash-Einträge geprüft. 83 byteidentische Python/C++-Paare
wurden als 166 getrennte Eingaben ausgewertet. Von 120 früher
abgewiesenen Fällen deckt die neue Stufe 46 ab; die übrigen 74 sind
bewusst nur hüllengeprüft, nicht zugelassen. Hinzu kommen sechs
zulässige, aber unterschiedliche frühere Werte, 22 synthetische
Hash-/Blockgrenzen und 39 neue Ablehnungen. Insgesamt 353 Fälle im
strengen GCC-C89-Lauf und nochmals 353 unter ASan/UBSan; LeakSanitizer
ist wegen der Laufzeitumgebung deaktiviert. Alle erwarteten Stufen
und unveränderten Eingabebytes wurden geprüft.

Die nächste Stufe prüft die exakte Delta-Syntax, Typen und die
Feld-/Sammlungsstruktur. Danach folgen unabhängige Rekonstruktion,
semantische Prüfung und erst dann eine Editor-Zulassungsentscheidung.
Keine Originalressourcen, neue native Flugmessung, DOS-/Windows-
Ausführung, Schreibfreigabe oder neue Fehlerbehauptung.
