# Unabhängige absolute Rekonstruktion des A/P-Kandidaten in C89

[Formatvertrag](../../file-formats/D1_RESEARCH_CANDIDATE_C89.md) ·
[Reproduktion](../../../modern/tools/D1_RESEARCH_CANDIDATE_C89.md) ·
[Vorherige Feldprüfung](D1_RESEARCH_DELTA_C89.md) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

## Von der Differenz zur absoluten Autorität

Für die Menge R aller als Ganzes ersetzten Besitzergruppen und die
skalare Abbildung S entsteht der vollständige logische Kandidat
C = B ⊕ Δ. Die alten Gruppen aus R werden aus B entfernt,
S überschreibt die entsprechenden skalaren B-Werte, und die neuen
Gruppenblätter werden hinzugefügt. Nicht genannte Werte bleiben
exakt B. Die beiden sortierten Folgen werden disjunkt zusammengeführt.
Die numerischen Objektindizes werden erhalten, nicht aus der Reihenfolge
der JSON-Schlüssel oder aus den belegten Slots neu erfunden.
Rezept, Gates, abgeleitete Spiegel und Pilotradius-Cache bleiben
außerhalb der Autorität.

![Absolute Rekonstruktion und Prüfung](../figures/d1-research-candidate-c89.svg)

Die privaten Zeilen entstehen aus genau den Bytes, die der Hüllenleser
prüft. Sie werden erst nach erfolgreicher Hüllen-, Feld- und
Kandidatenprüfung als unveränderlicher Lesezustand freigegeben.
Bei jeder Verweigerung wird der temporäre Kandidat verworfen; der
Ausgabezeiger bleibt unverändert. Kein Schreibpfad.

## Mathematik der Beziehungen

Für 256 Projektilplätze gilt mit den Mengen U der belegten und F der
freien Plätze: U ∩ F = ∅ sowie U ∪ F = {0,…,255}. Die Reihenfolge
von F bleibt eine eigenständige Information. Schussidentitäten sind
streng aufsteigend, höchstens so groß wie die Schussfrontier; auch
Warn- und Gefahrreferenzen unterliegen dieser Frontier. Die
übrigen Beziehungen betreffen unter anderem aktive Pfad- und
Lichtpositionen, Flare-Anheftung an tatsächliche Wände und Reihenfolge
der Renderkandidaten.

Orientierungsvektoren werden exakt beurteilt: für q=65536 gelten
9q²/10 ≤ |v|² ≤ 11q²/10 und für verschiedene Basisvektoren
|v·w| ≤ q²/10. Die Produkte werden als Paar (hi,lo) bezüglich
der Basis q aufgeteilt. Die relevanten Summen passen in begrenzte
signed-long-Anteile und vorzeichenlose 32-Bit-Produkte. Kein Float
und keine native 64-Bit-Arithmetik; Grenzwerte beider Vorzeichen
sind unabhängig getestet.

P verlangt insbesondere ID 4 / Slot 0 als entfernten blauen Schlüssel,
den passenden Pilotenschlüssel, den unabhängigen Palette-RNG und
exakt den zum Schnitt gehörenden wartenden Cue. Die rote Platzierung
bleibt unverändert. Der ursprüngliche Python-Feldprüfer dient
lediglich im Test als separater Vergleich, nicht im C89-Kern.

## Ergebnis

Alle 83 Python- und 83 C++-Archive wurden getrennt gelesen.
37.671 A- und 38.896 P-Feldzeilen je Schreiberserie, also **153.134**
kanonische Zeilenvergleiche; byteidentisch mit den vier früher
gesicherten Autoritätsserien pro Profil sowie dem erneut ausgeführten
unabhängigen Python-Reader. Alle 120 bekannten Negativfälle werden
jetzt erkannt, insbesondere die beiden Frontiers (RELATION) und der
fehlende wartende P-Cue (PICKUP). Sechs frühere und 33 neue zulässige
Abweichungen wurden gegen das unabhängige Orakel überprüft; 79 neue
Negativkontrollen, zehn injizierte Speicherfehler und zwei
Allokationserfolge. Je 416 Kandidatentests im strengen C89- und
ASan/UBSan-Lauf, zusätzlich beide Varianten von 438 Feld- und
353 Hüllenregressionen. Keine Eingabemutation; auf Ablehnung weder
Kandidatausgabe noch verbleibende vom Test verfolgte Allokation.
LeakSanitizer war umgebungsbedingt deaktiviert.

Unter Linux x64 beanspruchte die erfolgreiche Kandidatenstruktur
43.583–55.211 angeforderte Heap-Bytes, kein Prozessspitzenwert und
noch keine 16-Bit-Messung. Einzelne kleine Zeilenallokationen vermeiden
eine zusammenhängende große Tabelle. Speicherverbrauch und
Plattformgrenzen bleiben bei späterer Integration gesondert zu prüfen.

## Weiter

CANDIDATE_ONLY bezeichnet nur den vollständigen logischen A/P-Kandidaten.
Er ist weder ein nativer Checkpoint noch ein produktiv zugelassener
Spielstand. Nächste Stufe ist die rein lesende, feldbezogene
Inspektion bzw. Planung zulässiger Änderungen; ein separater
prospektiver Kandidat muss vollständig validiert werden, bevor überhaupt
eine Dateiänderung erwogen wird. HOG/PIG-Prüfsummen, alle produktiven
Besitzergruppen und die Transaktionsgrenze bleiben offen.
Keine neue Flugmessung, Originalmine, Windows-/DOS-Ausführung oder
neuer historischer Fehler.
