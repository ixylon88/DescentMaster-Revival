# Fortsetzung von PR #292 – produktive Eingaben, Zeit und differenzieller Speicherzustand

Die [native Beobachter-Erweiterung](D1_SICHTBEOBACHTUNG_PRODUZENT.md)
aus dem Win64-Entwurf bleibt unverändert. Wir untersuchen die aktuelle
Win64-`dev`-Revision
[`ebd9561782520c944d4ccf215f340132dc876221`](https://github.com/ixylon88/Descent-Win64/tree/ebd9561782520c944d4ccf215f340132dc876221)
und die DOS-Referenz `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
Der [Detailvertrag mit Quellenstellen und reproduzierbaren Tests](../file-formats/D1_INPUT_TIME_CHECKPOINT.md)
verbindet die Beobachtung jetzt ausdrücklich mit dem geplanten
[differenziellen Speicherverfahren in Win64-Issue #177](https://github.com/ixylon88/Descent-Win64/issues/177).

## Ein Spielzustand ist nicht nur der letzte Simulationsschritt

Der Win64-Scheduler legt die Spielzeit durch
$T(n)=\lfloor 65536n/60\rfloor$ fest. Die Schrittweite ist
$T(n+1)-T(n)$, also in einer Sekunde 44-mal 1092 und 16-mal 1093
(16.16-Festkomma). Der Rest $P$ enthält Nanosekunden mal 60.
Ein Tick verbraucht eine Milliarde solcher Einheiten. Mehrere Ticks
können in einem Aufruf ausgeführt werden, aber auch gar keiner.
Eingabeereignisse können schon vor dem nächsten Tick gepuffert sein;
Waffenauswahl oder Stop-Cruise können sogar ohne Tick den Zustand
ändern. Sekundärwaffen verwenden die alte, primäre die neue Spielzeit
innerhalb desselben Ticks. Der Abschluss bei Levelausgang oder Tod
besitzt eigene tatsächliche Phasengrenzen.

DOS kalkuliert dagegen FrameTime nach der bedingten Renderphase und
vor der Kontrollabfrage; die aktuelle Spielzeit wird vor Objekt- und
KI-Verarbeitung weitergeschaltet. Diese Zeitbegriffe dürfen nicht
schlicht gleichgesetzt werden. Der DOS-Spielstand speichert GameTime,
rekonstruiert aber bereits bekannte Waffenfristen nach dem Laden.
Das geplante Win64-Format soll genau diese Art von Informationsverlust
vermeiden, ohne sämtliche unveränderten Leveldaten zu duplizieren.

![Tatsächlich gemessener gepufferter Feuertastendruck](figures/d1-input-time-checkpoint.svg)

### Beweis am realen portablen Win64-Kern (erfundene Testvorrichtung)

Wir übertragen in eine frische, identisch konstruierte Testinstanz
ausschließlich die für diese Vorrichtung benutzten Zeit-/Eingabefelder
und die Pose. Kein vollständiger Spielstand oder Restore-Mechanismus.
Bei der Fortsetzung mit demselben nächsten Eingabeaufruf erhalten
wir beobachtbar denselben Zustand. Die gezielten Auslassungen liefern
Gegenbeispiele:

| Ausgelassenes Feld | Tatsächlich beobachtete Folge |
| --- | --- |
| Zeittaktrest P | Referenz erreicht Tick 7, Variante bleibt bei Tick 6. |
| Tastaturrampen | Referenz: Rotationsgeschwindigkeit [6250,-12527,0]; Variante: [4411,-8852,0]. |
| Cruise | Referenz: Position [-293,66,16301]; Variante: [-233,98,14998]. |
| Level-Tick | Referenz: Spielzeit 7645; Variante: 1092. |
| Primärer Feuerpuffer | Bei erhaltenem Puffer 1 Salve / 2 Projektile, ohne Puffer 0 / 0 und unverbrauchte Energie. |

Alle positions-/zeitbezogenen Zahlen sind rohe Festkommawerte,
keine aufgerundeten physikalischen Einheiten. Schwierigkeit 1:
Energieverbrauch 49152 Roh-Einheiten beim tatsächlichen Testschuss,
nicht bei der ausgelassenen Eingabe. Schon bei null Ticks entsteht
also ein für den nächsten Tick relevanter Zustand.

FlushControls entfernt gepufferte Eingaben und Rampen, behält den
Bruchteil der Zeit und Cruise. Suspend entfernt zusätzlich den
Zeitrest; Reset setzt die Levelzeit zurück. Stop-Cruise verändert
Cruise auch bei einem Aufruf ohne Zeitfortschritt. Diese Operationen
dürfen beim read-only Speichern nicht stillschweigend eingeführt
werden. Ein Speicherpunkt kann zunächst am abgeschlossenen, normal
verarbeiteten Poll liegen, sofern der Wiederanlaufzustand mitgesichert
wird. Ein strikter Replay-Schritt benötigt separate, überprüfte
Vorbedingungen. Aus den tatsächlich erfassten Eingaben ergibt sich
später der Nachweis für externe Anker; ein Stempel vor einem ganzen
Mehrtick-Aufruf ist dafür nicht ausreichend.

## Die Renderliste enthält spielrelevanten Zustand

Die Win64-Veröffentlichung hält die gekürzte, geordnete Homing-Liste
und die vollständige Menge als gezeichnet gemeldeter Roboter getrennt.
Das tatsächliche `RenderedRobots`-API liefert bei 51 nacheinander
gemeldeten erfundenen Slots 0–50 folgendes Ergebnis:

![Zwei verschiedene Verbraucher der Renderveröffentlichung](figures/d1-render-publication-state.svg)

Die geordnete Liste hat 26 Einträge (0–24 und 50), die Menge enthält
alle 51. Slot 49 kann deshalb für die Warnungslogik relevant bleiben,
obwohl er nicht mehr in der Homing-Liste steht. Beide Informationen
müssen bei einer Wiederherstellung getrennt erhalten oder nachweislich
gleichwertig rekonstruiert werden. Der optionale Screenshot,
GPU-Ressourcen und reine Darstellungsparameter sind nicht diese
spielrelevante Veröffentlichung. Die Regel ist eine beabsichtigte
Begrenzung, kein neu belegter Fehler.

## Konsequenzen für #177

Das differenzielle Speicherformat kann unveränderte Level- und
Ressourcendaten über die Baseline binden und nur Änderungen sammeln.
Für die feste 60-Hz-Regel ist T(n) aus dem gespeicherten
Tick exakt ableitbar. Andere Zeitgeber, Fristen, gepufferte
Eingaben, stabile Objektlebenszeiten, RNG-Zustände und logische
Verbraucherzustände bleiben getrennte Anforderungen.
Die Grundregel: Ein Feld darf erst entfallen, wenn seine
Rekonstruierbarkeit bzw. Irrelevanz beim nächsten und in weiteren
Schritten im direkten Vergleich belegt ist. Die Version der
Simulationsregeln und die Version der JSON-Struktur bleiben getrennt;
64-Bit-Werte dürfen nicht still über Fließkommazahlen gerundet werden.

## Belege und Grenzen

86 exakt verifizierte Git-Blobs (83 Win64, 3 DOS), 91 Quellanker.
Die nicht bytegenau überlieferte KCONFIG.C-Datei ist aus dem
Quellnachweis ausgenommen. GCC 14.2.0, C++17: tatsächlicher
portabler Versuch mit erfundener Testvorrichtung bestanden.
Python 3.12.16: 4 unabhängige Rechen-/Prüfsummenkontrollen,
26 beobachtete Vergleiche und 10 abgelehnte widersprüchliche
Beobachtungen; 134 bisherige Prüfungen separat bestanden.
Beide SVGs mit Inkscape 1.4 gerendert und visuell geprüft.
Die Identität des lokal benutzten Codes wird auf dem Forschungs-PR
verifiziert.

Kein neuer historischer Bugbefund, keine Änderung an Win64 weder
an dev noch am Entwurf #185, keine Spielstand-/Schemaimplementierung,
kein Originallauf und keine allgemeine Restore-Freigabe. Die
Win64-Integration bleibt bis nach der Arbeit an reproduzierbaren
Builds zurückgestellt. Als Nächstes innere FVI-Aufruf- und
Ergebnisgrenzen qualifizieren und später mit den echten Step-/Input-
Stempeln verbinden.

**Fortsetzung:** [Innere FVI-Aufrufgrenzen und logischer
Diff](D1_INNERE_FVI_GRENZEN_LOGISCHER_DIFF.md).
