# Die 86 Speichergruppen: Integrationsstand nach #386

[Integrationsmatrix](../../file-formats/D1_INTEGRATION_MATRIX.md) ·
[Maschinenlesbarer Registerstand](../../file-formats/D1_INTEGRATION_MATRIX.tsv) ·
[Reproduktionsanleitung](../../../modern/tools/D1_INTEGRATION_MATRIX.md)

Die ursprüngliche Klassifikation bleibt unverändert. Eine semantische
Gruppe bezeichnet eine Verantwortung, nicht ein einzelnes Byte oder
ein bereits freigegebenes JSON-Feld. Die neue Matrix verbindet die
historische Verantwortung mit dem Win64-Zustandsbesitzer, der
begrenzten Versuchsevidenz, dem Stand der persistenten Repräsentation
und dem nächsten unterscheidenden Abnahmekriterium.

![Drei unabhängige Sichtweisen auf dieselben 86 Gruppen](../figures/d1-integration-matrix.svg)

## Auswertung

| Laufzeit-/Projektionsevidenz | Gruppen |
|---|---:|
| R: begrenzter gepaarter Versuch oder Folgekonsument | 69 |
| P: begrenzte Projektion, Identitäts- oder Werteprüfung | 5 |
| C: hier nur Vertragsgrundlage | 2 |
| G: Zulassungsgrenze | 3 |
| X: externer/ausgeschlossener Zustand | 7 |
| Summe | 86 |

42 Gruppen berühren mindestens einen unabhängig kodierten A/P-Teil
(davon 24 zusätzlich ein späteres Fragment); 21 weitere besitzen
nur eingeschränkte Fragmente. 13 haben hier keinen solchen
qualifizierten Teil, zehn liegen außerhalb des Live-DIFFs.
Ein A/P-Feld kann eine feste, abgeleitete oder Basis-Klausel sein;
ein aktiver Sonderfall ist damit nicht automatisch abgedeckt.
Die späteren beobachtungsgebundenen Fragmente sind kein allgemeiner
Decoder und keine native Aktivierung ihrer Dateien.

Der logische Zustand ist relativ zu einer unabhängig aufgebauten
Basis B zu interpretieren. Die zulässige Rekonstruktion hat die Form
R(B, Δ); die entscheidende zusätzliche Prüfung ist die Gleichheit
des nächsten beobachteten Zustands mit dem der ununterbrochenen
Referenz unter gleicher Eingabe. Das ist nur für die jeweils
gemessene Versuchsbedingung belegt; aus einer Projektion kann nicht
auf die vollständige Äquivalenz aller Folgezustände geschlossen werden.
Auch gültige Werte können einen anderen Folgezustand bewirken
(z. B. Pool-Reihenfolge, verdeckte Palette und Waffen-RNG).

## Konsequenz für Editor und Port

Die 76 potenziell relevanten Gruppen sind für ein produktives
Speicherformat weiterhin gesperrt; die zehn externen/ausgeschlossenen
Gruppen benötigen eigene Zuständigkeits- oder Phasengrenzen. Vor
einer Schreib-/Änderungsfreigabe sind **beide vollständigen HOG/PIG-
SHA-256-Werte** einschließlich der logischen Basis, Regeln,
Kandidatenprüfung und Transaktionsprüfung erforderlich.
EquivalentInputs allein ist keine Schreibfreigabe. Die Lesepolitik
ist getrennt zu entscheiden. Der Editor soll zuerst unabhängig
lesen und validieren, anschließend eine gezielte Full-Map-Änderung
in einem vollständig geprüften Kandidaten erproben.

Die zugehörigen Befunde #291, #307, #320 und #322 in Win64 sind
geschlossen; die frühere negative Evidenz wird nicht nachträglich
als positive Messung gezählt. TRG-04 (Descent #130 / Win64 #324)
bleibt eine quarantänisierte, nicht zugelassene Fortsetzung.

## Prüfgrenze

Diese Konsolidierung prüft 20 gepinnte Dokumente/Tabellen, die
eindeutige Mitgliedschaft der 86 Gruppen, die native Zuordnung und
die referenzierten Abschnitte. 13 gezielte fehlerhafte Matrixvarianten
werden verworfen. Frühere Laufzeitdaten behalten ihren ursprünglichen
Quellstand und Versuchsumfang. Keine neue DOS-/Windows-Ausführung,
keine neuen Originaldaten, keine allgemeine native Speicherfreigabe,
kein neu etablierter Fehler. Die Integrationsmatrix ist der
Arbeitsplan für die nächste Implementierungsphase, kein Ersatz
für einzelne Feldverträge und Abnahmetests.
