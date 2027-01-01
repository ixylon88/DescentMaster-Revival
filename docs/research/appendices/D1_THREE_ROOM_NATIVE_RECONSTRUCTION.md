# 01.01.2027 – Native Rückkonstruktion des Drei-Raum-Spielstands A/P

Forschungs-PR: [#373](https://github.com/ixylon88/DescentMaster-Revival/pull/373).
Nach [PR #372](https://github.com/ixylon88/DescentMaster-Revival/pull/372)
wird die bislang nur separat geprüfte logische Differenz erstmals
tatsächlich in einen nativen Checkpoint zurückübersetzt.
Dieser Nachtrag zum [fortlaufenden Forschungsbericht](../DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md)
und der [technische Nachweis](../../file-formats/D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md)
dokumentieren die Abnahme und ihre Grenzen.

![Unabhängige logische Rekonstruktion, nativer Kandidat, transaktionaler Wechsel und Fortsetzung](../figures/d1-three-room-native-reconstruction.svg)

Für jeden zulässigen Speicherzeitpunkt bilden wir aus der Basis B und
dem beobachteten Zustand S die Differenz D. Die unabhängige Rekonstruktion
R = rebuild(B, D) muss denselben logischen Zustand wie S ergeben.
Der native Empfänger erhält ausschließlich R als typisierte benannte
Felder. Er entsteht aus der unveränderten registrierten Basis; ein
gespielter nativer Checkpoint wird nicht übernommen. Die alte laufende
Instanz wird erst nach Rücklesen und Übereinstimmung der Autorität
ersetzt. Getrennt hiervon wird die komplette weitere Zeitlinie mit
dem ununterbrochenen Referenzflug verglichen.

| Prüfungen | A | P |
|---|---:|---:|
| Native Wiederherstellungen | 41 | 42 |
| Vollständige Fortsetzungen | 41 | 42 |
| Native Zustandsvergleiche | 861 | 903 |
| Unabhängige Rücklesevergleiche | 82 | 84 |
| Abgelehnte native Testfälle | 13 | 16 |

Alle bestanden. Die Variante P erhält auch die Identität des entfernten
blauen Schlüssels, des verbleibenden roten Schlüssels sowie den
ausstehenden beziehungsweise bereits ausgegebenen Ton. Bei allen 29
negativen nativen Prüfungen bleiben Identität und Felder der laufenden
Instanz unverändert. Zwei unabhängige Vergleichsprogramme (native
Vergleichsschleife und Python-Rücklesen) prüfen nicht nur eine
Gleichheit von Dateibytes.

[Win64 #309](https://github.com/ixylon88/Descent-Win64/pull/309)
bestätigt die Einordnung des Radius-Caches. Der Cache gehört nicht
in den Spielstand: Im frischen Empfänger ist er 0 und im normalen
Referenzflug 65536. Erst der nächste reguläre Tick erzeugt den
richtigen Wert erneut, auch nach zwischenzeitlichen Null-Tick-Phasen.
Die physische Radiusdefinition bleibt hingegen Teil der Basis.
Nur diese genau bezeichnete vorübergehende Abweichung ist zulässig.

**Projektstatus:** Das enge A/P-Modell ist nun bis zur tatsächlichen
nativen Fortsetzung qualifiziert. Der Austausch enthält noch die
vollständige rekonstruierte logische Autorität, keine komprimierte
Datei. Es gibt keine Freigabe für allgemeine Minen, DOS, Produktion
oder Editor-Schreibzugriff. Nächster Schritt im
[Win64-Speicherplan #177](https://github.com/ixylon88/Descent-Win64/issues/177)
ist ein kleines versioniertes Forschungs-Dateiformat mit unabhängigem
Leser, strikten Grenzen und transaktionaler Aktivierung. Der
historische Bugbestand bleibt unverändert.

Fortsetzung: [Erster persistenter Drei-Raum-DIFF](D1_THREE_ROOM_RESEARCH_DISK.md).
