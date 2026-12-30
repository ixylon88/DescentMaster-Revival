# Speichern und Laden: die Minengrenze ist keine Profilgrenze

[Technische Evidenz](../file-formats/D1_NATIVE_PROFILE_BOUNDARY_OBSERVER.md)
· [Manifest](../file-formats/D1_NATIVE_PROFILE_BOUNDARY_EVIDENCE.json).

![Kandidat für eine Minenfortsetzung und getrennte Dateibesitzer](figures/d1-native-profile-boundary.svg)

Ein Pilot kann bereits Level 10 erreicht haben, aber einen älteren
Spielstand in Level 7 öffnen. Level 7 benötigt die damals gültigen
Minenwerte, Zeit, Eingabepuffer, Waffen, den Eintrittsscore und das
bis zu diesem Zeitpunkt verbuchte Kampagnenaggregat; das aktive
Profil darf dadurch nicht von Level 10 auf Level 7 zurückgesetzt
werden. Highscore und Maschinenoptionen sind andere Besitzer.
Der tatsächliche Win64-Spielstanddialog besitzt momentan nur die
Vorschau, während die Profil-/Options-/Highscore-Besitzer bereits
echte Dateien verwalten.

Native Kontrollrechnung in 0.0.118-16: aktueller Score 13.623,
Eintritt 12.500 oder fälschlich 0, Schwierigkeit 3. Der wirkliche
Bonusalgorithmus liefert 1.100 bzw. 13.600 Skillpunkte. Die
Differenz 12.500 ist kein Rundungsproblem, sondern eine falsche
Eintrittsbasis. Das aktuelle FlightCheckpoint enthält nicht die
vollständige Eintrittsbasis oder ScoreProgress des übergeordneten
Viewer. Tatsächlicher ScoreProgress: 91 + 90 = 181 Ticks (3 s),
gegenüber 90 Ticks (1 s), wenn die frühere Mine vergessen wird.
Die spätere Minenabrechnung kann also trotz korrektem laufendem
Spielerzustand falsch sein. Kein tatsächlicher Datei-Restore
wurde ausgeführt.

Im nativen Menüversuch gilt: ALPHA 5→7, BETA 1 bleibt; frühere,
negative und nicht registrierte Slots erhöhen das Profil nicht.
Gesperrtes Profil-Staging: Fortschritt 8 in der Sitzung, 7 auf
Datenträger, globale Effekte dennoch 6; expliziter Retry
erfolgreich. Umgekehrt bei blockierten Optionen: Profil 9
gespeichert, Effekte Sitzung 5/Datei 6; Retry erfolgreich. Beide
Fehler melden eine Sitzung-only-Änderung. Das verzögerte
Wiederholen wurde direkt am Datei-Owner ausgeführt, nicht durch
ein automatisches Wiederholen des Menüs. Ein alter Writer wird
abgewiesen, Level 7 senkt Profil 10 nicht, fünf malformed
Dateien und die Bestenliste bleiben unverändert.

Sieben historische Befunde als getrennte patch15a-Issues:
[SAV-01 #119](https://github.com/ixylon88/Descent/issues/119),
[RST-09 #120](https://github.com/ixylon88/Descent/issues/120),
[PLR-01 #121](https://github.com/ixylon88/Descent/issues/121),
[PLR-02 #122](https://github.com/ixylon88/Descent/issues/122),
[PLR-03 #123](https://github.com/ixylon88/Descent/issues/123),
[CFG-01 #124](https://github.com/ixylon88/Descent/issues/124),
[CFG-02 #125](https://github.com/ixylon88/Descent/issues/125).
Die direkte Save-/Restore-Dateifunktion und DOS-Migration fehlen
noch in Win64 ([#177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#4](https://github.com/ixylon88/Descent-Win64/issues/4)); die
geprüften Profil-/Options-Schutzpfade vermeiden die übrigen
historischen Ursachen strukturell ([Audit #265](https://github.com/ixylon88/Descent-Win64/issues/265)).
Quellfehler, kein behaupteter DOS-Datenverlust oder Absturz.

Der Ablauf für ein zukünftiges Laden: vollständige Validierung
und Kandidat aus verifizierter Basis B, bereits verbuchtem
Aggregat C und aktiver Mine L; erst danach alte laufende
Instanz ersetzen. Das Profil P erhält allenfalls separat
einen regelkonformen monotonen Fortschritts-Grant. Optionen O
und Highscore H bleiben getrennt. Abgelehnte Kandidaten
dürfen keinen Grant, keine Bestenlistengutschrift und keine
Minenabrechnung auslösen. Diese Invarianten sind ein
Entwurf, kein Dateiformat.

Native Linux/x86-64 mit GCC 14.2.0, optimiert und fail-fast
UBSan; identische Protokolle. 88 native, fünf zusätzliche
statische Win64- und sechs DOS-Blobs geprüft. Kein
DOS-/Windows-GUI- oder Stromausfalltest.
