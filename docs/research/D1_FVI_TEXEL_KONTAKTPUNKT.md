# FVI-08: Welchen Wandpixel trifft ein Geschoss?

Forschungs-PR: [#298](https://github.com/ixylon88/DescentMaster-Revival/pull/298).
Fortsetzung der [Messzeugen-Vorbereitung](D1_DOS_AI_MESSZEUGE_VORBEREITUNG.md).
Der echte DOS-Lauf bleibt in [Descent #50](https://github.com/ixylon88/Descent/issues/50)
vorgemerkt. Die statische Forschung kann unabhängig davon weitergehen.

[Technische Detailreferenz mit Quellenankern, exakten Rohwerten und Verifikation](../file-formats/D1_FVI_TRANSPOINT_UV.md).

![Normaler Wandkontakt und dominanzachsenbasierte Texturprojektion](figures/d1-fvi-transpoint-contact.svg)

## Eine überraschende geometrische Inkonsistenz

Für die Sicht des Roboters genügt bei FQ_TRANSWALL die Kategorie der
durchsichtigen Wand. Für ein physikalisches Geschoss mit FQ_TRANSPOINT
interessiert dagegen der konkrete Texel. Der Radius stammt explizit aus
der Objektgröße, nicht aus einer stets punktförmigen Abfrage.

Die Bewegung endet zunächst am **Kugelmittelpunkt** C. Der Kontaktpunkt
H auf der Wand ist C − r n. Genau diesen Kontaktpunkt berechnet Descent
bereits in der normalen Flächentrefferprüfung. Doch diese Berechnung
bleibt lokal; zur folgenden Texturprüfung übergibt die Engine stattdessen
C. Die Texturprojektion streicht lediglich die betragsmäßig größte
Komponente der Normalenrichtung. Dadurch verschwindet bei einer
schrägen Wand nicht der ganze Normalenversatz.

Mathematisch gilt für die Projektion Q in die beiden verbleibenden
Koordinaten: Q(C) − Q(H) = r Q(n). Für achsenparallele Flächen oder
Radius null ist dieser Unterschied null; bei einer schrägen Fläche kann
er den abgetasteten Pixel verändern.

Die unabhängige 16.16-Rechnung für eine plane, streng im Inneren getroffene
Wand mit Normale ungefähr (3/5,0,4/5) und Radius 1/4 liefert:

| | UV (als Rohwerte) | Texturkoordinate bei 64×64 |
|---|---|---|
| Original: Mittelpunkt | (32768,32768) | (32,32) |
| Kontakt: Normalenprojektion | (30311,32768) | (29,32) |

Liegt das Loch bei (29,32), kann ein Geschoss an dieser Stelle zu
Unrecht blockiert werden; liegt es bei (32,32), ist auch der umgekehrte
Fehler möglich. Die lokale Wandentscheidung ist belegt, nicht der
endgültige Ausgang eines vollständigen rekursiven FVI-Laufs.

**Wichtig:** Der Kugelmittelpunkt ist für das Bewegungsergebnis
weiterhin richtig. Eine spätere Korrektur darf nicht die zurückgegebene
Position verändern, sondern muss die Kontaktposition für die
Materialprüfung getrennt erhalten. Kanten und Sonderpfade bleiben
zunächst getrennt zu untersuchen.

## Welche Textur ist überhaupt gemeint?

Die Wandkategorie, die aktuelle Grund-/Overlay-Textur, ihre Drehung,
der Paging-Zustand, die eventuelle RLE-Expansion und die tatsächlichen
Palettenwerte sind verschiedene Bedingungen. Eine transparente
Wandkategorie bedeutet noch nicht, dass die angetroffene Stelle
durchsichtig ist. Bei einer zusammengesetzten Textur ist auch der
Overlay-Wert 254 nicht automatisch gleich dem im Endbild verwendeten
Lochwert 255: Dies hängt vom Supertransparenzpfad ab.

## Relevanz für beide Projekte

- [Descent #51 (FVI-08)](https://github.com/ixylon88/Descent/issues/51):
  eigener historischer Bug mit Regressionskriterien für patch15a.
- [Descent-Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178):
  konkret übernommener Auditfall. In der gepinnten Port-Version erhält
  die Texturprüfung ebenfalls den Mittelpunkt, obwohl die geometrische
  Flächenprüfung bereits den normalverschobenen Punkt benutzt.
  Die Port-Korrektur ist als ausdrückliche Kompatibilitätsentscheidung
  zu behandeln.

## Tatsächliche Prüfungen

Python 3.12.16; 13 exakte Git-Blobs aus beiden Repositories,
ein schräger Flächentreffer, zwei entgegengesetzte Lochanordnungen,
drei Radius-/Achs-Kontrollen und 13 Wrap-Fälle bestanden.
Der [Verifier](../../modern/tools/verify_d1_fvi_transpoint.py) enthält
ausschließlich unabhängige Daten und begrenzte ganzzahlige Rechnungen.
Die Änderungen betreffen nur das unabhängige Forschungsrepository.
Es wurde kein DOS- oder Win64-Programm ausgeführt und keine GitHub
Action manuell gestartet; keine Originallevel oder Spieltexturen wurden
geprüft. Insbesondere wäre ein Absturz oder eine konkrete Fehlerhäufigkeit
im Originalspiel hieraus nicht ableitbar.

Als Nächstes lohnt die getrennte Qualifikation der UV- und
Kontaktsemantik bei triangulierten Seiten und bei Kanten-/Punkttreffern,
bevor der Messzeuge um konkrete Texel-Felder erweitert wird.

## Fortsetzung: gefaltete Seiten und Kanten

[PR #299 – Gefaltete Wand und falscher Kantentreffer (FVI-09)](D1_FVI_GEFALTETE_WAND_KANTENTREFFER.md)
trennt die beiden UV-Dreiecke und belegt einen vollständig freien
Kugelweg, für den die historische gewöhnliche Kantenprüfung dennoch
einen Wandtreffer liefert. Dieser Fehler ist von FVI-08 unabhängig.
