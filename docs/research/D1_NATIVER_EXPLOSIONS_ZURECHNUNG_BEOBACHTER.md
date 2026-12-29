# Spielerexplosion: Zurechnung, Extraleben und zwei Kapazitätsgrenzen

Fortsetzung von [PR #327](https://github.com/ixylon88/DescentMaster-Revival/pull/327)
am neuen Win64-Pin `728f3254045dde1857e31f681301857dbff9d9aa`.
[Technisches Protokoll mit Quellen, Rohwerten und Reproduktion](../file-formats/D1_NATIVE_BLAST_CREDIT_OBSERVER.md).

![Spielerexplosion, Abschusszurechnung und getrennte Kapazitätsgrenzen](figures/d1-native-blast-credit.svg)

## Eine Korrektur im Port verändert auch die Folgezustände

[Win64 PR #234](https://github.com/ixylon88/Descent-Win64/pull/234)
ergänzt die fehlende Spieler-Radialwirkung aus #327. Der unabhängige
Beobachter misst nun erneut alle bisherigen Fälle gegen 87 verifizierte
Quellblobs (48 Implementierungen). Mit exakt derselben Geometrie
erhält der bis dahin bei null Schilden stehende Roboterslot 7 in Tick
122 den erwarteten Rohschaden 1887087 (16.16), statt unverändert zu
bleiben. Die radiale Wirkung trifft auch bewegliche Roboter, die beim
früheren Roboterschuss wegen gleicher Roboterart ausgeschlossen waren;
der geschlossene Portalpfad bleibt gesperrt.

Zwei Robotertode in Tick 1 zählen, aber der Schütze ist Roboter 0;
keine Punkte. In Tick 122 stammt der dritte Abschuss vom Spieler:
100 Punkte. Mit Anfangsstand 49900 und einem Leben wird dadurch bei
50000 sofort ein zusätzliches Leben gutgeschrieben, obwohl der
Spieler im Ghostzustand ist. Erst bei der späteren ausdrücklichen
Fortsetzung wird ein Leben abgezogen. Das letzte Leben ist somit
gerettet; die entsprechende Kontrollinstanz mit Score 1234 erreicht
dagegen GameOver. Beide Einzelereignisse sind über die öffentliche
Kill-Warteschlange in separaten, konsumierenden Läufen überprüft.

Historisch führt FIREBALL.C bei erfolgreicher Allokation die
Empfängerprüfung mit Spieler als Parent aus, COLLIDE.C zählt
Robotertode und GAUGES.C vergibt Extraleben bei Überschreiten jeder
50000er Grenze; GAMESEQ.C belastet das Leben später. Bedingt auch
im DOS-Quelltext vorgesehen, keine DOS-Laufzeitmessung.

## Nicht jede volle Liste ist derselbe Objektmangel

1. **Logische Kapazität für die Spielerexplosion.** Sechs künstliche
   Kontrollen mit 347–349 reservierten Levelindizes, aber nur einem
   relevanten Roboter. Bei 348 reservierten Indizes reicht die
   geschätzte Kapazität für die Explosion gerade aus: plus Spieler =
   349. Wird zuvor ein Quad abgelegt, ist der Schätzwert 350,
   ohne radialen Schaden und Impuls; Ghost und einmaliger Sound
   bleiben. 351 im letzten Kontrollfall bedeutet keinen tatsächlich
   überfüllten gemeinsamen DOS-Objektpool: die Stores sind getrennt.
   Im DOS-Code schaltet die erfolgreiche Fireball-Allokation die
   radiale Wirkung und den damit verknüpften Sound frei.
2. **Begrenzte visuelle Wirkungsliste.** Tatsächlich durch
   Primärfeuer 128 sichtbare Impact-Einträge aufgebaut und mit einem
   laufzeitgleichen Fall ohne Clip verglichen. Anschließend löst eine
   kurzlebige Sekundärwaffe EXP-02 zweimal aus. Beide Fälle führen zu
   demselben Schaden (-256902 Restschild), einem Abschuss, 100 Punkten
   und identischer Flugprojektion. Im vollen Puffer werden die zwei
   ältesten Slots (26,27) wiederverwendet, alle anderen Einträge
   bleiben bis auf ihr Alter identisch. Volle visuelle Liste
   unterdrückt im Port keinen Radialschaden.

[Win64 #233](https://github.com/ixylon88/Descent-Win64/issues/233),
[#183](https://github.com/ixylon88/Descent-Win64/issues/183),
[DOS EXP-02 #48](https://github.com/ixylon88/Descent/issues/48),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) und
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
Kein neuer eigenständiger DOS-Bug. Die getrennten Kapazitätsmodelle,
Cue-Bedingungen und ausstehende echte DOS-Allokationsprüfung bleiben
sichtbar. Kein Speicherschema und keine Engine verändert.
