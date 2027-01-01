# 01.01.2027 – Interoperabilität unabhängiger DIFF-Codecs

Forschungs-PR [#375](https://github.com/ixylon88/DescentMaster-Revival/pull/375), unabhängiger [Win64-PR #311](https://github.com/ixylon88/Descent-Win64/pull/311).

Nach [#374](https://github.com/ixylon88/DescentMaster-Revival/pull/374)
und dem [ersten persistenten Format](D1_THREE_ROOM_RESEARCH_DISK.md)
prüfen wir nun zwei tatsächlich unabhängige Implementierungen:
Python und C++ im Win64-Projekt. Dies ist ein Nachtrag zum
[fortlaufenden Forschungsbericht](../DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md);
[technischer Nachweis](../../file-formats/D1_THREE_ROOM_CODEC_INTEROP.md).

![Zwei unabhängige Codec-Pfade mit Prüfung der rekonstruierten Autorität](../figures/d1-three-room-codec-interop.svg)

Bei einem gewöhnlichen Roundtrip können ein fehlerhafter Schreiber
und ein gleichartig fehlerhafter Leser übereinstimmen. Hier verwenden
beide Pfade dieselbe dokumentierte Grammatik, aber getrennten
Programmcode. Aus B und D entsteht jeweils dieselbe logische
Autorität R. Der C++-Schreiber erzeugt D aus den vollständigen
neutralen Feldwerten, nicht aus kopierten Python-Dateien.

Alle 83 ursprünglichen Dateien werden durch den unabhängigen
C++-Leser korrekt rekonstruiert. Umgekehrt erzeugt der C++-Schreiber
83 Dateien, die der Python-Leser korrekt versteht. Beide Dateisätze
sind byteidentisch, einschließlich ZIP-Metadaten. Die 76.567
typisierten Feldzeilen stimmen in beiden Richtungen überein.

Zusätzlich lehnen beide Leser 120 konkret erzeugte ungültige Archive
ab (89 bisherige, 31 neue). Sechs gültige Abweichungen – Energie,
Pool-Reihenfolge und Warnzeit – werden als verschiedene Zustände
erkannt. Der Cache ist weiterhin kein persistentes Feld.

Die tatsächlich durch den C++-Schreiber erzeugten Dateien gelangen
ohne erneutes Python-Encoding in den nativen Prüfharness: 83
Wiederherstellungen, 1.764 Zustandsvergleiche und 166 unabhängige
Rücklesevergleiche. Der endgültige C++-Build liefert dieselben
83 Dateibytes wie der ausgeführte Lauf. Die sechs Projektionen,
Autoritätsdateien und nativen Rücklesedaten sind byteidentisch
zu #374.

**Projektstatus:** erstes interoperables, enges Forschungsformat.
Win64s eigenständiger Codec ist ein Diagnosewerkzeug, kein
produktiv eingebundener Savegame-Lader. Vollständige native
Kandidatenkonstruktion im Port, transaktionale Schreiboperationen
im Port, C89-Reader des Editors und dessen Schreibfreigabe bleiben
getrennte Arbeitsschritte. Kein neuer historischer DOS-Befund.
