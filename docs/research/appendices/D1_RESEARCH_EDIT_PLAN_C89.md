# Unabhängige Feldinspektion und Änderungsplanung in ANSI C89

[Formatvertrag](../../file-formats/D1_RESEARCH_EDIT_PLAN_C89.md) ·
[Reproduktion](../../../modern/tools/D1_RESEARCH_EDIT_PLAN_C89.md) ·
[Vorherige Kandidatenprüfung](D1_RESEARCH_CANDIDATE_C89.md) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

## Was der Editor sehen und planen darf

Der geprüfte Kandidat C aus #390 ist unveränderlich. Jede reale
Autoritätszeile ist mit Name, Typ, Rohwert und Klasse lesbar.
Eintrittswerte, Anker (Zeit, Zufall, Identitätsfortschreibung),
geordnete Besitzergruppen und sonstige Skalare bleiben gesperrt.
Rezept, Gates, Beobachtungen, Cache und abgeleitete Spiegel sind
keine Autoritätszeilen. Die zwei zunächst explizit planbaren Werte
sind die aktuelle Pilotenergie und die aktuellen Schilde, als
i32-16.16-Rohwert zwischen 0 und 6.553.600 (100 Einheiten).
1 ist 1/65536 Einheit; kein Float, keine Rundung oder implizite
Begrenzung. Eintrittsenergie und -schilde sind davon getrennt.

![Unveränderlicher Ausgangszustand und kleine Änderungspläne](../figures/d1-research-edit-plan-c89.svg)

## Prospektiver logischer Zustand

P enthält einen oder zwei explizite, unterschiedliche absolute
Skalarersetzungen mit genauem erwartetem Altwert. Für C′ = C ⊕ P
gilt: für k in P ist C′(k) der neue geplante Wert, sonst exakt C(k).
Falscher Typ, veralteter erwarteter Altwert, No-op, Duplikat,
ungültiger Rohwert, gesperrtes Feld oder ein später Fehler einer
Mehrfachänderung führen zur vollständigen Ablehnung, nicht zu
teilweiser Änderung. Der gemeinsame absolute Kandidatenprüfer
liest die prospektiven Werte aus P, die übrigen aus C; keine
zweite Kopie der vollständigen Zeilenliste erforderlich.

Ein Plan besitzt seine neuen Werte und hält eine Referenz auf C.
Auch nach Freigabe des ursprünglichen Aufrufers und anderer
Pläne ist er lesbar. Zwei Pläne beziehen sich unabhängig auf
denselben Ausgangszustand und werden nicht hintereinander
angewendet. Angeforderter Speicher pro erfolgreichem Plan unter
Linux x64: **128 Bytes zusätzlich**; der Kandidat wird gehalten,
nicht kopiert. Kein Prozesspeak, Allokator-Overhead oder 16-Bit-
Nachweis. Die Quell-Hashes bezeichnen ausschließlich das geprüfte
ursprüngliche Archiv, nicht die prospektiven Daten.

## Befund

172 vollständige Inspektionen (83+83 frühere Writer-Archive und
sechs zulässige abweichende Zustände): 157.991 exakte klassifizierte
Feldzeilen. Davon 72.240 gesperrte Skalare, 77.323 Besitzerzeilen,
4.816 Eintrittswerte, 3.268 Anker und 344 planbare Ressourcen
(je zwei). Die 120 bekannten fehlerhaften Archive werden an
beiden Einstiegspunkten verweigert, 240 Ablehnungen ohne
Kandidat- oder Planvorschau.

198 erfolgreiche Planaufrufe mit zwei unabhängigen Vorschauen
ergeben **358.076** exakte prospektive Feldzeilenvergleiche gegen
das separate Python-Orakel. 272.940 Zeilenvergleiche des
unveränderten Ausgangszustands nach Planerfolg, Ablehnung oder
API-Prüfung. 38 exakte Suchen, 22 neue Einzel-/Alternativpläne,
110 neue verweigerte Anforderungen, vier+vier verfolgte
Allokationskontrollen und zwei API-/prospektive Negativkontrollen
(einschließlich Fehlschlag eines zweiten Plans bei noch lebendem
ersten). Testweise werden die ursprünglichen Anforderungsstrings
überschrieben und die Quellreferenz sowie der erste Plan
freigegeben; der zweite bleibt vollständig korrekt.

764 Fälle je strengem C89- und ASan/UBSan-Lauf; zusätzlich je 416
Kandidaten-, 438 Feld- und 353 Hüllentests. Eingabebytes und
verweigerte Ausgabezeiger unverändert; verfolgte Allokationen
freigegeben. LeakSanitizer umgebungsbedingt deaktiviert; keine
neue Flugmessung, Originalmine, Windows-/DOS-Ausführung,
produktive Schreibfreigabe oder neu belegter historischer Fehler.

## Nächste Stufe

PLAN_ONLY bedeutet nur eine in-memory zulässige Änderung im
begrenzten A/P-Forschungsprofil. Noch keine neue Datei, kein
nativer Checkpoint, keine UI- oder produktive Editierfreigabe.
Anschließend muss D_B(C′) unabhängig gegen die tatsächliche
ursprüngliche Basis B erzeugt werden. Setzt ein Plan einen
Nichtanker auf seinen Basiswert zurück, muss dieser Eintrag
im neuen Delta entfallen, obwohl sich C′ von C unterscheidet.
Die vollständige unabhängige Rückleseprüfung bleibt erforderlich,
bevor eine Dateitransaktion überhaupt erwogen wird.
