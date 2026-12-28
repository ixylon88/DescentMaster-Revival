# Türblockade ist nicht Richtungsumkehr

[Technisches Protokoll und Reproduktion](../file-formats/D1_NATIVE_DOOR_OBSTRUCTION_OBSERVER.md)
· [Vorheriger Versuch](D1_NATIVER_TUER_BEOBACHTER.md)

Eine automatische Tür kann das Schließen anhalten, ohne wieder zu
öffnen. Eine Richtungsumkehr entsteht dagegen durch eine geeignete
Kollision mit einer bereits versperrten Tür. Beide Fälle werden hier im
tatsächlichen portablen Win64-Kern (0.0.116, Paket 32) erreicht, mit
künstlicher Geometrie, ohne Änderungen am Spielkern oder Originaldaten.

Ein expliziter einmaliger öffnender Trigger vor dem ersten Tick legt
für alle vier Fälle denselben Türanfang fest. Das ist eine kontrollierte
Versuchsbedingung, kein im Level ausgelöster Trigger. Die Bewegung
erfolgt danach mit fest vorgegebenen kurzen Schubimpulsen.

![Korridorgeometrie und gemessene Meilensteine der Blockade und Umkehr](figures/d1-native-door-obstruction.svg)

## Blockade vor und nach der ersten Schließbewegung

Die Tür prüft die Position **vor** der Bewegung des aktuellen Ticks.
Ragt die Schiffskugel durch die Portalebene, bleibt der Türzeitwert
stehen (der globale Spielzeitwert läuft weiter). Wenn das Schiff am
Ende eines Ticks nicht mehr hineinragt, setzt die Tür erst im
folgenden Tick das Schließen fort.

Beim frühen Eintritt (Tick 105) beginnt die Vorderseite dennoch bei
Tick 301 den Schließzustand, die Rückseite bleibt Waiting. 41
Schließversuche (302–342) frieren den Zeitwert bei 0 ein, ohne
Schließtonanforderung, Änderung der Berechtigung oder neue Aktivierung.
Im nächsten Tick 343 geht die Tür wieder weiter und synchronisiert
beide Seiten. Die Phasenasymmetrie besteht also an 42 aufeinanderfolgenden
Endpunkten (301–342), nicht nur einen Tick wie im vorherigen unbehinderten
Versuch.

Beim späten Eintritt (309) sind beide Seiten bereits Closing; der erste
Schließton wurde bei Tick 302 angefordert. Jetzt friert die Tür 32
Ticks (310–341) beim Rohzeitwert 8738 ein. Bei Tick 342 geht sie weiter,
ohne den Schließton erneut anzufordern. Keine neue Aktivierung und
kein tatsächlicher Wandkontakt in beiden Blockadefällen.

## Tatsächliche Umkehr von der Rückseite

Im Vergleichsfall sperrt die Tür Tick 331 den Durchgang. Das Schiff
nähert sich aus Segment 1, ohne vorher in das Portal hineinzuragen.
Tick 345 enthält erst die Schließfortschreibung und dann den tatsächlichen
Wandkontakt. Rohzeit vor dem Tick 46967, Tick-Schritt 1093, daher
Schließzeit vor der Umkehr 48060. Bei Clipdauer 65536 entsteht der
neue Öffnungszeitwert 65536 − 48060 = 17476 (nicht 18569).
Die Front wechselt von Seite (0,4) zu (1,5), beide Phasen werden
Opening, der aktive Eintrag bleibt erhalten. Der Animationsframe ist
noch 1; der Durchgang bleibt bis Tick 369 gesperrt. Kein weiterer
Segmentwechsel wurde erreicht. Ein zweiter Kontakt bei Tick 346
aktiviert die schon öffnende Tür nicht erneut.

Eine volle unerledigte Tonwarteschlange kann in einem Headless-Test
eine neue Tonanforderung unterdrücken. Bei identischem Verlauf und
einer ausdrücklich vor Tick 60 geleerten Queue ist der Öffnungswunsch
der Rückseite wieder sichtbar. Alle anderen verglichenen Zustände und
Reportwerte sind in beiden Fällen an 420 Endpunkten identisch. Dies
ist keine Aussage über tatsächliche Tonausgabe oder den normalen
Präsentationsbetrieb.

## Bedeutung für die Fortsetzung

Der beobachtete Zustand kann nicht allein aus Spielzeit, Frame oder
Öffnungsflag abgeleitet werden. Für ein logisches DIFF müssen wir die
aktive Frontidentität und das Verhalten bei einem blockierten Timer
berücksichtigen. Welche Werte zu speichern bzw. verlustfrei zu
rekonstruieren sind, entscheiden erst spätere Wiederherstellungsvergleiche.

Vier Fälle à 420 Ticks; 3360 neue Zustands- und 1680 Reportvergleiche
je Build plus 420 getrennte Vergleiche der beiden Queue-Varianten.
Regulär optimiert und mit UBSan identische Rohwerte, vier Resetkontrollen.
Die historischen Quellpfade sind erneut abgeglichen; kein neuer
eigenständiger DOS-Bug festgestellt. Es bleiben andere blockierende
Objekte, mehrere bzw. gekoppelte Türen, aktive Reihenfolge,
Sichtbarkeitskonsum und die tatsächliche Wiederherstellung offen.
