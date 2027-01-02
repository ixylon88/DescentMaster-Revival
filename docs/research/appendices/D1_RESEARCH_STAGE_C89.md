# Unabhängige ZIP-Hüllenbildung und Rücklesen der Staging-Datei (PR #393)

[Formatvertrag](../../file-formats/D1_RESEARCH_STAGE_C89.md) ·
[Reproduktion](../../../modern/tools/D1_RESEARCH_STAGE_C89.md) ·
[PR #392](https://github.com/ixylon88/DescentMaster-Revival/pull/392) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).

![Zwei Encoderpässe und unabhängige Prüfung der geschlossenen Datei](../figures/d1-research-stage-c89.svg)

## Vom logischen Delta zum exakten Archiv

Der Encoder aus #392 liefert kanonische Delta-Fragmente. Ein erster
Pass zählt und berechnet CRC32 sowie SHA-256 über genau diese Bytes,
ohne dafür das ganze Delta im Heap zu halten. Daraus entsteht das
Manifest mit dem **neuen** Delta-Hash. Die ZIP-Hülle wird mit einer
expliziten Little-Endian-Darstellung von 16-/32-Bit-Werten gebildet,
nicht mit der Speicherrepräsentation einer Compilerstruktur. Ein
zweiter Encoderpass schreibt das Delta direkt in einen privaten Sink.
Länge, CRC32, SHA-256 und logische Zählwerte müssen wieder identisch
sein, bevor Zentralverzeichnis und EOCD folgen. Bei m Manifest- und
d Delta-Bytes hat der kanonische Container genau 220 + m + d Bytes.
Für die Ausgabe ist kein zusätzlicher Heap-Datenblock erforderlich.

Die beiden Passagen authentifizieren die stabile Eingabe und Basis
jeweils erneut. Die Quelländerung zwischen den Passagen ist bewusst
als Testfehler injiziert (keine Garantie bei konkurrierenden
Änderungen). Auch ein teilweise geschriebener Header oder
Dateipräfix wird vollständig verworfen. STAGED_ONLY bescheinigt
ausschließlich die gelungene Hüllenbildung, nicht die tatsächliche
Existenz, Aktualität oder Haltbarkeit einer Datei.

## Tatsächliche Datei rücklesen

Nach erfolgreichem Flush und Close wird die private Staging-Datei
neu als Nur-Lese-Strom geöffnet. Der unabhängige Hüllen-/Feld-/Kandidaten-
Leser rekonstruiert einen frischen absoluten Kandidaten und prüft
sämtliche Domänen. Neben dem Abgleich von Profil, Phase, Basis, Länge
und neuen Delta-Zählwerten/Hash vergleichen wir die vollständigen
Zeilen explizit mit C′. Auch ein syntaktisch und semantisch gültiges
anderes Archiv mit neu berechneten Prüfsummen und passender Quittung
muss als MISMATCH abgelehnt werden. Das verifizierte Ziel ist die
beabsichtigte Änderung, nicht irgendein gültiger Zustand.
Für die Rückleseprüfung existiert vorübergehend der zweite
rekonstruierte Kandidat; die Speicherersparnis des Writers gilt
nicht für den gesamten Prüfprozess. Keine 16-Bit-Heap-/Stackmessung.

380 tatsächlich geschriebene Archive sind bytegenau identisch zum
unabhängigen Python-Schreiber, darunter alle 166 inversen Archive
zum ursprünglichen Gesamtarchiv. Je 345.124 exakte Zeilen pro
unabhängigem Rückleser und Quell-/Planvergleich. Größen 10.052–16.978
Bytes. 120 ungültige Quellen und acht ungültige Pläne vor Ausgabe
abgelehnt. Zwölf frühe und zwei zwischen den Passagen injizierte
Quellfehler, 24 Sink-Abbrüche mit erfolgreichem Retry. 120 bisher
ungültige Container auch als Staging-Dateien verweigert, 38 neue
Rücklese-/Quittungsfehler (darunter gültige abweichende Freislot-
Reihenfolgen mit korrektem Hash); 158 erfolgreiche Rücklese-Retrys
und vier gezielte Allokationsabbruchkontrollen. Die Eingaben bleiben
unverändert, die absichtlich beschädigte synthetische Testkopie
wird wiederhergestellt.

Je 670 Staging-, 490 Encoder-, 764 Plan-, 416 Kandidaten-, 438
Feld- und 353 Hüllentests in strengem C89 sowie ASan/UBSan.
LeakSanitizer zusätzlich versucht, scheitert unter ptrace der
Ausführungsumgebung; kein LeakSanitizer-PASS. Verfolgte Allokationen
bei den vier injizierten Abbrüchen werden freigegeben.
VERIFIED_STAGE ist eine notwendige, nicht hinreichende Voraussetzung
für die spätere Aktivierung. Dateisystemidentität, exklusive
Staging-Erzeugung, sichere Aktivierung, Backup/Restore, vollständige
HOG/PIG-Prüfung und native Fortsetzung bleiben getrennte Aufgaben.
Keine Originalressourcen, neue Flugmessung, historische Fehler oder
produktive Schreibfreigabe.
