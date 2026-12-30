# Respawn: aktive Fluchtpfade und Trefferuhren des Bosses

[PR #345](https://github.com/ixylon88/DescentMaster-Revival/pull/345) · [Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_RESPAWN_AI_OBSERVER.md). Win64 0.0.118-14 / cf34a118567678d3c78c9bd954da8fd0b68d8a0f, neuer unabhängiger Quellenpin. Historischer DOS-Quellvergleich f6fb1c30a06725b403dfa7db4b251ecea1c3efc1, keine DOS-Ausführung.

![Pfadinvalidation und zwei unterschiedliche Boss-Uhren](figures/d1-native-respawn-ai.svg)

## 1. Der Roboter darf bleiben – aber sein Pfad?

DOS ruft beim gewöhnlichen Respawn [ai_reset_all_paths](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L1239-L1251) auf: Für CT_AI wird hide_index=-1 und path_length=0 gesetzt, anschließend der gemeinsame Wegpunktbestand bereinigt. Modus und Cursor werden dabei nicht pauschal gelöscht. Ein späterer Pfadkonsument erzeugt einen neuen Pfad. Das ist keine neue Mine und kein neuer Roboter. Der bereits dokumentierte [KI-05 / DOS #16](https://github.com/ixylon88/Descent/issues/16) kann bei verbleibendem STATION FOLLOW_PATH genau diesen leeren Pfadzustand empfangen; der Endpunkt wird dort vor seiner Gültigkeitsprüfung gelesen. Das ist eine weitere statische Vorbedingung des bekannten Fehlers, kein erneut belegter Absturz oder neuer DOS-Bug.

Im künstlichen Acht-Raum-Lauf entsteht bei Tick 31 ein realer Fluchtpfad über Räume 3,4,5,6,7, Cursor 1. Bei 40 tötet der Schuss eines dritten Roboters den Piloten, 161 Explosion, 166 Continue. Der fliehende Roboter behält Pfad, Cursor, Bewegung und übrige verglichene KI-Felder über Continue; er läuft auch in der Todesphase weiter. In einer frischen Kontrollinstanz wird ausschließlich der logische Pfad verworfen, nicht seine Identität, Bewegung oder RNG. Schon bei 167 ergeben sich verschiedene Positionen: roh z=8762123 gegenüber 8753933, Differenz 8190/Q, ungefähr 0,125 Einheiten. Die Kontrollinstanz hat Cursor 0 statt 1 und verbraucht eine neue Pfad-Zufallsziehungskette (RNG 836760821 statt 2516284547). [Win64 #260](https://github.com/ixylon88/Descent-Win64/issues/260) erfasst diese Abweichung. Der Kontrolllauf verwendet bewusst den Win64-Planer; kein behaupteter DOS-Pfadverlauf.

## 2. Zwei historische Trefferfelder, zwei Uhren

DOS führt getrennt Boss_been_hit (Schadenshandler) und Boss_hit_this_frame (Waffenkontakt). [AI.C:603–606](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L603-L606) löscht beim neuen Schiff nur Boss_been_hit. Boss_hit_this_frame bleibt davon unberührt und beeinflusst [Tarnung bzw. Teleportzeit](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2480-L2525). Beide werden im historischen Spielstand separat abgelegt. Win64s cycle.hit entspricht dem Kontakt-Latch, kein Grund, es beim Respawn aufgrund des anderen Namens zu löschen.

Der Boss lebt im Test weiter (Boss-Level ohne physischen Reaktor), sein kontrollierter AI-Zähler steht ab 40 auf 43690. Zwei noch fliegende Pilotengeschosse treffen bei 155, Schild 100Q→98Q und hit=true. Nach 126 Ticks ohne Boss-AI-Zeit liegt der globale Flugzeitwert bei Continue 181316, der Boss-Zeitwert noch bei 43690 (Differenz 137626). Auf Tick 167 wird der Latch verbraucht und der Boss tarnt sich; lokale Startzeit 44782, globale Flugzeit 182408. DOS verwendet für diese Entscheidung GameTime und hat im betreffenden Boss-Dispatch keinen pauschalen Abbruch bei Spielertod. Ob und wann dieser konkrete Übergang im historischen Spiel erreicht wird, ist weiterhin ein gesonderter DOS-Versuch, kein im Original gemessener Zeitunterschied. Audit #156/#141.

## 3. Fortsetzung und Gültigkeit

127 Capture-Abweisungen während Tod 40–166. Danach 33 frische Restores (166–198), 33 gepaarte Folgeticks (167–199), ein absichtlich ungültiger Pfadcursor wird ohne Publikation abgewiesen, gültiger Retry erfolgreich. Bei 199 erneuter Tod, gegnerisches Feuer noch aktiv; keine isolierte Ursachenbehauptung. Der logische DIFF braucht die Route (oder explizite Invalidation), die Pfad-RNG, die eigene Boss-Uhr und den unverbrauchten Hit-Latch unabhängig von Schiffsgeneration, FlightTime und persistenter Roboteridentität.

Optimierter Test und UBSan erfolgreich, identische Ausgabe; acht frühere Reihen nur Blobprüfung. Kein Gameplay-/Formatwechsel, keine neuen Capture-Freigaben, keine echten DOS-/Windows-Level oder Dateischreibtests. Als Nächstes kampagnenweite Zeit-, Punkte- und Statistikfortschreibung.
