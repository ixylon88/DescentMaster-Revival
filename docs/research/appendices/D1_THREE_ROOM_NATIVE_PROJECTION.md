# 01.01.2027 – Native Werte des Drei-Raum-Spielstands

Nach [PR #370](https://github.com/ixylon88/DescentMaster-Revival/pull/370)
prüfen wir den [Feldvertrag](../../file-formats/D1_THREE_ROOM_FIELD_CONTRACT.md)
an tatsächlich extrahierten Werten der synthetischen Mine A.
Der [technische Nachweis](../../file-formats/D1_THREE_ROOM_NATIVE_PROJECTION.md)
enthält Messbedingungen, Feldprüfungen, Reproduktion und Abgrenzung.

Wir benötigen keinen künstlich nachgebauten Flug im Editor. Ein lokal
isolierter C++20-Forschungsbuild benutzt den bestehenden nativen
Kontrollflug und liest die expliziten Felder, während ein separater
Python-Prüfer die Ergebnisse ohne den nativen Validierer interpretiert.
Die normale Win64-Version wird nicht verändert.

207 Zustände enthalten 243.710 typisierte Feldzeilen. Alle 164
Fortsetzungsvergleiche stimmen logisch überein. Bei 46 Vergleichen ist
nur der temporäre Radius-Cache verschieden: 0 direkt nach Restore,
65.536 im laufenden Flug. Der erste reguläre Tick stellt ihn wieder her.
Dagegen bleibt der Zeitgeber der stummen Raketenwarnung relevant,
obwohl keine Warnung ausgegeben wird. Er wird nicht aus der
Warnungsdistanz abgeleitet oder beim Speichern verworfen.

Die vom ursprünglichen Zustand abweichenden Werte werden in einem
abstrakten Modell als typisierte Ersetzungen, geordnete Folgen und
ausdrückliche Zeit-/Zufallsanker dargestellt. An allen 41
Kontrollzeitpunkten gelingt die unabhängige Rekonstruktion aus der
unbespielten Basis. Ein vertauschter freier Poolplatz und ein anderer
stummer Warnzeitgeber bleiben unterscheidbar, auch wenn sie in
Isolation gültig sind. Wir haben damit erstmals die logische
Differenz an tatsächlichen nativen Werten geprüft, nicht nur an
abstrakten Beispielzahlen.

Die Ausgabe ist noch **kein Spielstandformat**. Weder ein nativer
Ladevorgang aus dieser Differenz noch der Editor-Schreibpfad ist
zugelassen. Die nächste getrennte Variante P soll eine echte
Schlüsselaufnahme und die Identität des verbleibenden Basisobjekts
qualifizieren. Erst dann folgen native Konstruktion und
Datei-Rundläufe. Die historische DOS-1.5a-Forschung bleibt davon getrennt.
