# Öffentliche C89-Sanitizer-Prüfung

[PR #394](https://github.com/ixylon88/DescentMaster-Revival/pull/394) ·
[Werkzeug und Reproduktion](../../../modern/tools/D1_RESEARCH_PUBLIC_SANITIZERS.md) ·
[Linux-CI](../../../.github/workflows/research-sanitizers.yml).

Die CI baut die sechs Codec-Implementierungseinheiten in strengem
ANSI-C89. Alle öffentlichen Eingaben werden neu und bewusst
unregistriert im temporären Verzeichnis erzeugt. Die Prüfung umfasst
597 Verweigerungen und 39 unabhängige SHA-256-/CRC32-/Grenzprüfungen.
Hüllen-, Feld- und Kandidatenprüfer müssen übereinstimmen, Eingaben
und Ausgabe-Metadaten unverändert lassen. Fehlende Kandidaten/Pläne
dürfen keinen Encoder-/Staging-Callback auslösen.

Lokal mit GCC 14.2.0 und Python 3.12.16: je 636 Fälle bestanden im
strengen Build und unter ASan/UBSan. Ein separater Fehlerkontrolltest
erkennt die absichtliche Heap-Grenzüberschreitung und den absichtlichen
vorzeichenbehafteten Überlauf. Die LeakSanitizer-Kontrolle konnte lokal
wegen ptrace bereits für den sauberen Prozess nicht laufen. Die
Linux-CI muss alle Laufzeitkontrollen inklusive des absichtlichen
acht Byte großen Lecks sowie die öffentliche Matrix mit aktivierter
Leckprüfung bestehen. Die Kontrolle ist kein Bestandteil des Editors.

Gültige registrierte Kandidaten und erfolgreiches Staging sind nicht
Gegenstand dieser öffentlichen Matrix; es folgt keine Schreibfreigabe,
Dateisystemaktivierung oder native Spielkompatibilitätszusage.
Nächster Schritt: Dateisystemidentität und sichere Staging-Erzeugung.

**CI-Nachtrag:** Der [Linux-Lauf zu PR #394](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/53302792615)
war grün: alle vier Laufzeitkontrollen einschließlich des Lecks und
je 636 öffentliche Fälle im strengen und im tatsächlich mit LSan
instrumentierten Build. Die Chronik ist in den
[Forschungsbericht](../DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md)
übernommen; dieser Anhang bleibt Detailverweis.
