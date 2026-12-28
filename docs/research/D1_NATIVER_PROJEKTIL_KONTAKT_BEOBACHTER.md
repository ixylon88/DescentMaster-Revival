# Vom Schuss zum Treffer und zur Objektlöschung

[Technisches Protokoll](../file-formats/D1_NATIVE_PROJECTILE_CONTACT_OBSERVER.md)
mit exakter Quellenbindung, Rohwerten, Versuchsvoraussetzungen und Prüfer.
Die künstlichen Korridore enthalten keine Originalspielressourcen.

![Treffer, Weiterflug, Lebensdauergrenze und doppelter Effektaufruf](figures/d1-native-projectile-contact.svg)

Beim gewöhnlichen Spielertreffer in Tick 10 sinkt der Schild von 100
auf 99. Die Position bleibt in diesem Tick gleich, aber der Impuls ändert
bereits die Geschwindigkeit (Q16.16 roh 327614). Das Projektil verschwindet.
Beim persistenten Schuss beträgt der neue Rohwert 327675 und das Projektil
fliegt weiter; last_hit=-2 kennzeichnet den Spieler. Es verursacht keinen
weiteren Spielertreffer bis zum Ende des Laufs. Erst Tick 28 beendet es
am geschlossenen Portal. Das normale Spielertrefferereignis ist kein
allgemeines Impact-Ereignis. Beim Wandkontakt enthält dessen Callback
den Projektilzustand *vor* der Kontaktpunktübernahme. Der separat
erzeugte sichtbare Effekt enthält den tatsächlichen Kontaktpunkt.
Eine Piloten-Salve mit zwei Bolzen erreicht bei Tick 15 die Wand,
mit zwei voneinander unabhängigen Aufrufen und Effekten.

## Der bereits identifizierte EXP-02 jetzt als nativer Zeuge

Zwei radiale kurze Roboterschüsse unterscheiden sich lediglich um eine
Rohwerteinheit der Anfangslebensdauer. Exakt null ist noch zulässig:
1092−1092=0, der Bolzen fliegt in Tick 1 bis z=100488. Erst bei
−1092 in Tick 2 wird er entfernt. Bei 1091−1092=−1 erfolgt dies
bereits in Tick 1 vor der Bewegung, an z=98304. In beiden Fällen
werden zwei allgemeine Impact-Aufrufe desselben Bolzens sowie zwei
separat allokierte Effekte beobachtet (Alter jeweils 0, kein nahes
Ziel im Explosionsradius). Die zwei Aufrufe bedeuten nicht zwei
abgefeuerte Projektile. Ein doppelter Schildverlust wurde hier nicht
gemessen.

Der historische DOS-Quellfehler [EXP-02 / DOS #48](https://github.com/ixylon88/Descent/issues/48)
hat zwei terminale Aufrufstellen. Der aktuelle Win64-Port bildet diese
ausdrücklich aus Kompatibilitätsgründen nach; der tatsächliche
Host-Lauf bestätigt das. [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183)
bleibt der Ort der Audit-/Kompatibilitätsentscheidung; keine neue
Fehler-ID und noch keine Korrektur. Keine echte DOS-Ausführung oder
Beobachtung von Originallevels. Die geplante differenzielle
Speicherung muss einen eindeutigen Tick-Endzustand samt Besitz,
Restleben, Trefferidentität, Impuls, Effektposition und -alter
berücksichtigen; eine Wiederherstellung ist hier nicht getestet.
