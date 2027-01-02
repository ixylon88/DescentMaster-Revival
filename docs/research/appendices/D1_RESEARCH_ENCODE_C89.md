# Unabhängige kanonische Differenz aus einem Änderungsplan (PR #392)

[Formatvertrag](../../file-formats/D1_RESEARCH_ENCODE_C89.md) ·
[Reproduktion](../../../modern/tools/D1_RESEARCH_ENCODE_C89.md) ·
[PR #391 – Änderungsplanung](https://github.com/ixylon88/DescentMaster-Revival/pull/391) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).

![Authentifizierte Basis, kanonische Neudifferenz und unabhängige Rückleseprüfung](../figures/d1-research-encode-c89.svg)

## Bezugszustand und Kanonisierung

Der Plan aus #391 beschreibt C′ = C ⊕ P. Die neue Datei darf aber
keine Differenz gegen den zuvor geladenen Zustand C enthalten.
Sie muss dieselbe unabhängig überprüfte Anfangsbasis B verwenden.
Für einen nicht obligatorischen Skalar k gibt es daher drei Fälle:
C′[k] = B[k] (weglassen), C′[k] ≠ B[k] bei C[k] = B[k] (einfügen),
C′[k] ≠ B[k] und C[k] ≠ B[k] (neuen absoluten Wert speichern).
Obligatorische Eintritts-/Zeit-/Zufallsanker sind auch bei Gleichheit
enthalten. Ganze geordnete Besitzergruppen werden nur bei einer
Differenz der vollständigen typisierten Blätter ersetzt. Numerische
Sequenzindizes bleiben unverändert.

Der neue ANSI-C89-Encoder vergleicht den lexikografisch sortierten
Plan mit einem Cursor auf den tatsächlich gehashten Basisbytes.
Der Originalcontainer wird erneut authentifiziert und sein Profil,
Zeitanker, Basis-/Delta-Hash und Delta-Umfang gegen die unveränderte
Quellprovenienz abgeglichen. Der Encoder speichert keine Kopie
von B oder C′: 4096 Auswahlbits benötigen 512 Bytes, hinzu kommen
Besitzermaske und begrenzte Cursor-/Ausgabedaten auf dem Stack.
Keine zusätzliche Heap-Allokation durch diesen Encoder.
Ein Zählpass prüft zunächst den gesamten Ausgabeumfang, dann
fließen die kanonischen JSON-Fragmente in einen privaten Sink.
Kein Sink-Aufruf vor erfolgreicher Authentifizierung und Vorprüfung.
Bei einem Schreibabbruch des Sink muss der gesamte Präfix verworfen
werden; die Ausgabemetadaten werden erst bei Erfolg übernommen.
Die Quelle und der Plan bleiben wiederverwendbar.

## Unabhängiges Rücklesen und Umkehrung

Die Python-Testumgebung berechnet die erwartete Differenz unabhängig
mit Wörterbüchern und vergleicht die exakten JSON-Bytes. Der Test-
ZIP-Schreiber (noch nicht C89) erzeugt Manifest, neuen SHA-256 und
STORED-Container. Ein frischer C89-Kandidat und der unabhängige
Python-Reader prüfen die jeweils gesamte absolute Autorität.
Es ist nicht ausreichend, nur die geänderten zwei Werte zu vergleichen.
Auch alle unveränderten Objektidentitäten, RNG-Zustände, Zeitgeber,
geordnete freie Slots und Rückmeldungen müssen gleich bleiben.

166 ursprüngliche Archivfälle, sechs zulässige abweichende Quellen,
166 inverse Pläne sowie Abbruch-/Retry- und API-Kontrollen.
356 Skalaroperationen eingefügt, 356 bei Rückkehr auf B entfernt,
sechs ersetzt. Alle 166 inversen Archive stimmen bytegenau mit dem
ursprünglichen Archiv überein. Je 330.553 exakte Quell-, Plan-, Python-
und C89-Rücklesezeilenvergleiche; 362 erfolgreich erzeugte
Delta-Member (einschließlich Wiederholungen) mit 9.536–16.464 Bytes.
Alle 120 bekannten fehlerhaften Quellen und acht unzulässigen Pläne
werden abgelehnt. Zwölf veränderte/inkompatible Quellkonstellationen
erreichen den Sink nicht, acht Sink-Abbrüche verwerfen den Präfix.
Die Wiederholung auf dem unveränderten Plan gelingt danach.

Je 490 Encoderfälle und 1.971 Regressionen (764 + 416 + 438 + 353)
unter strengem C89 bzw. ASan/UBSan; LeakSanitizer umgebungsbedingt
deaktiviert. Keine native Flugmessung, Originalmine, Windows-/DOS-
Ausführung, 16-Bit-Heap-/Stackmessung oder neue historische Bug-Evidenz.
DELTA_ONLY ist keine Dateischreib- oder native Zulassung.
Nächster Schritt: unabhängige C89-Hüllenbildung und vollständige
Prüfung der tatsächlich gestagten Bytes; Ressourcenidentität und
sichere Dateitransaktion sind weiterhin getrennte notwendige Gates.
