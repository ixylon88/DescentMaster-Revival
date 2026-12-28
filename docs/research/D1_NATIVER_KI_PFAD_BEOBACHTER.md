# Nativer KI-Pfad: Erzeugung, Verwerfen, Beibehalten und Wiedererfassung

[Technisches Protokoll und exakte Quellen](../file-formats/D1_NATIVE_AI_PATH_OBSERVER.md).
Der Versuch verwendet weiterhin ausschließlich künstliche Korridore
und den echten Win64-Simulationstick aus Paket 34, ohne Originaldaten.
Der Roboter darf sich drehen, hat jedoch Translationsgeschwindigkeit
null. Ausdrücklicher öffentlicher Kontaktalarm vor Tick 100;
kein realer Kontakt. Tür B bzw. A erneut geöffnet durch einen
öffentlichen Trigger, nachdem ihr aktiver Eintrag beendet ist.

![Pfad beim Sichtverlust, gespeicherte Wegpunkte und aktuelle Verfolgungsart](figures/d1-native-ai-path.svg)

## Eine geplante Route ist keine Garantie für das Erreichen des Spielers

Im Korridor mit A zwischen Raum 0/1 und B zwischen 1/2 steht der
Roboter in 1, der Spieler in 2. B wird bei Tick 331 gesperrt, A ist
noch frei. Beide Robotertypen erhalten exakt denselben Ausweichpfad
(3 Punkte, von Raum 1 nach 0), nicht zum unerreichbaren Spieler.
Bei der Mittelpunkteinfügung liegt der Übergang bei z=18,75:
20 − (40 − 20)/16. Rohwerte z=2621440,1228800,0.
Die Pfaderzeugung ist durch genau einen tatsächlichen öffentlichen
PursuitPath-Callback pro Lauf belegt. Erinnerung auf 524288
erneuert, Alarmstufe gelöscht, Modus Follow, Index 0. Die gespeicherte
letzte Spielerposition bleibt erhalten.

Beim nächsten Tick (332) verwirft Normal die logische Route nach
einem Schrittversuch, Modus Still, Länge/Index null. Die Arraywerte
sind nicht physisch gelöscht. Station bleibt Follow mit Index 1.
Auch wenn A ab 361 gesperrt ist, bleibt der vorher erstellte Pfad
unverändert. Kein Roboter bewegt sich körperlich zum Wegpunkt.
Bei wieder freier B (391) kehrt Station direkt zum Modus Direct
zurück, behält Länge 3 und Index 1 bis zum Versuchsschluss 500.
Normal erfasst zunächst im Still-Modus, durch den neu entstandenen
Kontaktalarm wechselt er erst 392 zum Modus Direct.

## Der isolierte Roboter

Wenn der Roboter in Raum 0 steht und A bei 361 schließt, ist
kein benachbarter Raum erreichbar. In Win64 entsteht trotzdem
eine wohlgeformte Einpunkt-Route (eigener Segmentmittelpunkt);
beide Typen verwerfen die logische Route bei 362, ohne ungültigen
Wegpunktzugriff im getesteten Ablauf. A wird vor 404 erneut
getriggert, Sichtklasse 2 ab 483, Direct ab 484.
Dies ist ein tatsächlicher Datenpunkt zu dem **bereits erfassten**
historischen [KI-10 / DOS #19](https://github.com/ixylon88/Descent/issues/19),
kein neuer DOS-Fehler, kein originaler DOS-Lauf. Start=Ziel und
andere Randfälle werden hier nicht abgedeckt.

Für die spätere differenzielle Speicherung: aktuell verfolgter Pfad,
erzeugter aber unbenutzter Pfad und logisch verworfener Pfad
(bei möglicherweise weiterhin vorhandenen Arraywerten) sind
unterschiedliche Begriffe. Auch ein inzwischen gesperrter Weg
kann ein legitimer alter Pfad sein. Nicht aus aktueller Geometrie
ableiten, nicht allein aus Länge auf aktiven Modus schließen.
Ob unbenutzte Werte ohne Verhaltensänderung weggelassen werden
können, bleibt mit einer tatsächlichen Wiederherstellung zu prüfen.

Vier Läufe zu je 500 Ticks, exakte fest vorgegebene Übergangsanker
und Rohwerte, unabhängige gebundene/ungebundene Präfixe, sechs
lokale Vergleichsmutationen; keine Speicherimplementierung.
Siehe technisches Protokoll für Reproduktion, Quellen und Grenzen.
