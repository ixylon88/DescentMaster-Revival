# Spielabbruch, Kampagnenneustart und Highscore-Transaktion

[PR #347](https://github.com/ixylon88/DescentMaster-Revival/pull/347) ·
[Technische Quellen und Reproduktion](../file-formats/D1_NATIVE_CAMPAIGN_RESET_OBSERVER.md).

![Abbruch, Minenreset, Kampagnenneustart und separate Highscore-Transaktion](figures/d1-native-campaign-reset.svg)

## Drei verschiedene Rücksetzungen

DOS unterscheidet den gewöhnlichen Spielabbruch (keine Bestenlistenbuchung)
vom endgültigen Spielende. Neue Kampagne: neue Spielerstatistik,
Schiff und Minenbesitzer; getrennte Pilotdaten und Bestenliste bleiben.
Der globale GameTime-Zeitbezug ist davon getrennt. Win64 unterscheidet
außerdem den Diagnose-Minenreset von RunCampaign: letzteres setzt
ScoreProgress auf null, ersteres setzt nur die aktuelle Mine auf ihre
Eintrittsbasis zurück.

| Ereignis im synthetischen Lauf | Score | Lokale Ticks | Verbuchte Ticks |
|---|---:|---:|---:|
| Level 10 abgeschlossen | 12.500 | 61 | 61 |
| Nächste Mine gespielt | 13.623 | 90 | 61 |
| Nein / Escape | 13.623 | 90 (Tickrest bleibt) | 61 |
| Fortsetzung → Ja / Abbruch | 13.623 | 91 | 61 (wird verworfen) |
| Kontrollvariante Minenreset | 12.500 | 0 | 61 |
| Neue Kampagne | 0 | 0 | 0 |

Beim Minenreset wurden unter anderem Geisel-/Schlüsselplatzierungen,
Roboter/Fabrik, Tür, Reaktor, RNG und Projektilverwaltung mit einem
neuen Eintritts-Owner verglichen (90 gepaarte Folgeticks). Kein Tick-0-
Checkpoint zugelassen. Neuer Pilot und leeres Aggregat separat, auch
dort 90 gepaarte Folgeticks. Der tatsächliche AbortDialog liefert
Resume bei Nein/Escape und Leave bei Ja; der Beobachter orchestriert
den Besitzerwechsel, keine echte SDL-/Windows-Eingabe.

## Highscore-Gutschrift als eigene Transaktion

Der tatsächliche LevelResults-Owner verbucht den Zwischenbonus einmal
und liefert die nächste Mine einmal. Der unabhängige native finale
Lauf erreicht 42.500 Punkte, Ending und Bonus genau einmal. Eine
unbestätigte Gewinnerseite ändert die Tabelle nicht. Bestätigung
liefert genau einen TakeSave-Impuls; echte 294-Byte-Datei geschrieben,
erneutes Save ohne Load abgewiesen. Finale Seite verlassen ohne
weitere Buchung. Im separaten Last-Life-Lauf Game Over nach 1.000
Geiselpunkten, kein Bonus, kein nächstes Level, nicht platzierte
Zeile nur angezeigt. Normale Bestenlistenansicht bleibt read-only.

## Neue historische Befunde

- **SCO-05**, [DOS #115](https://github.com/ixylon88/Descent/issues/115):
  falsch große oder ungültige Highscore-Datei wird zur leeren Tabelle,
  danach kann ein positiver Score sie ohne Reparaturentscheidung ersetzen.
- **SCO-06**, [DOS #116](https://github.com/ixylon88/Descent/issues/116):
  direktes truncating write und ungeprüftes Schreiben/Schließen können
  die vorige Tabelle bei einem Dateifehler verlieren.
- **SCO-07**, [DOS #117](https://github.com/ixylon88/Descent/issues/117):
  explizite Rücksetzung der Bestenliste (Ctrl+R, bestätigt) ignoriert
  fehlgeschlagene Löschung. Win64 besitzt diese explizite Funktion
  derzeit nicht; keine unbemerkte Löschoperation, Feature-Vergleich offen.
  Alle drei: [Win64 #264](https://github.com/ixylon88/Descent-Win64/issues/264).
- **RST-08**, [DOS #118](https://github.com/ixylon88/Descent/issues/118):
  Sekundärwaffen-Zeitgeber wird beim neuen Spiel nicht neu verankert.
  Ein noch zukünftiger Deadline aus der abgebrochenen Kampagne kann
  den ersten Schuss der neuen Kampagne verzögern. Win64 setzt den
  lokalen Timer zurück; tatsächlicher Raketen-/Fackelversuch:
  32768/16384 rohe Q16-Zeit, Side-Port 1 → 0/0/0 → identische erste
  Schüsse. [Audit #141](https://github.com/ixylon88/Descent-Win64/issues/141).
  Bestehende RST-05/06/07 (Fackelzeit, Spreadfire-Wechsel, Raketenseite)
  um Neuspiel-Grenze ergänzt, keine Duplikate.

In Win64 bleiben neun synthetisch beschädigte Originaldateien
byteidentisch, stale Baseline, belegtes Staging und ungültiger
Schreibvorschlag werden abgewiesen. Gültiger Retry und unabhängige
Diagnose-Datei erfolgreich. DOS-Fehler quellseitig nachgewiesen; keine
behaupteten Retail-Datenverluste, keine Windows-/Stromausfallprüfung.

## Konsequenz für DIFF

Spieler-/Minenzustand, Kampagnenaggregat, Profil, Bestenliste und
kurzlebiger Bestätigungszustand sind getrennte Besitzer. Kein neuer
Spielstand darf nach Laden einen schon konsumierten Levelwechsel oder
eine schon abgeschlossene Highscore-Gutschrift wiederholen. Keine neue
Capture-Freigabe an Tick 0, Tod, Flucht oder Ergebnis-/Highscore-Seite.

126 geprüfte Quellblobs am Win64-Pin 0.0.118-15, 50 Core-Quellen,
vier Szene- und drei Format-Implementierungen; GCC 14.2.0/Linux,
optimierter und fail-fast UBSan-Lauf identisch. Keine echte
Spiele-/Audiowiedergabe, keine Änderungen an Gameplay/Format.
