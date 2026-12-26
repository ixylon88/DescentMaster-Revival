# Fortsetzung von PR #290 – eindeutige Objekt-, Zeit- und Versuchszuordnung

Der minimale Beobachter allein kann noch keine DOS-/Win64-Vergleiche
eindeutig zuordnen. Der unabhängige
[Zuordnungsvertrag](../file-formats/D1_VISIBILITY_ALIGNMENT.md)
und das neue Python-Werkzeug
[`verify_d1_visibility_alignment.py`](../../modern/tools/verify_d1_visibility_alignment.py)
trennen drei Ebenen:

1. **Versuchsidentität:** ein extern festgelegter Fall mit unabhängigen
   Ressourcen- und Startzustandsnachweisen, Regel-/Schwierigkeits-/
   Zeit-/Darstellungsprofil; vorab bestimmte Simulationsschritte,
   Anker, Eingaben und gegebenenfalls feste Schrittweite.
2. **Native Objektlebenszeit:** Epoche, Slot, bezeugte Generation,
   ggf. native Signatur und Typ. DOS vergibt Signaturen bei
   `obj_create` und invalidiert sie bei `obj_delete`; die Wiederherstellung
   rekonstruiert den Signaturzähler. Ein alter Slot ist daher kein
   dauerhafter Identifikator. Die entsprechende Win64-Beobachtung
   besitzt bislang keinen Generationsnachweis pro Datensatz.
3. **Logische Identität und Zeitzuordnung:** ein expliziter,
   unabhängiger Zeuge bindet die native Lebenszeit an ein logisches
   Versuchsobjekt; der vorab definierte Anker wird an der tatsächlichen
   Aufrufgrenze gestempelt. Native Zähler sind weder Objektidentitäten
   noch gemeinsame Simulationsschritte. Für `dt` werden die rohen
   16.16-Werte beibehalten; eine native Win64-Spielzeit wird nicht
   ohne gesonderten Nachweis als DOS-`GameTime` behandelt.

Formal wird innerhalb einer beobachteten Epoche $E$ eine partielle
injektive Abbildung $b_E: (s,g)\mapsto\ell$ (Slot, Generation und
logische Instanz) vorgegeben. Für einen Anker $a=(k,h)$ (externer
Schritt und semantischer Ort) darf eine Zeile nur zugeordnet werden,
wenn ihre tatsächlich erfasste Eingabe und ggf. Schrittweite die
Planvorgabe erfüllen und $b_E(s,g)=\ell_a$, einschließlich
festgelegter Signatur-/Typbedingungen. Fehlende oder widersprüchliche
Zeugen werden nicht durch plausible Werte rekonstruiert.

![Eindeutige Beobachtungszuordnung mit erfundenen Testwerten](figures/d1-visibility-alignment.svg)

Im synthetischen Beispiel bezeichnen DOS-Slot 7 (Signatur 37,
FrameCount 900) und Win64-Slot 21 (Updatezähler 12) ausschließlich
über ihre gesondert bezeugten Lebenszeiten dasselbe logische Objekt
`robot-A`. Schritt 0 erfasst den Intervallwächter, Schritt 1 den
Aufruf. Schritt 2 fehlt beidseitig: **unbekannt**, nicht übersprungen.
Weichen Kontext, Plan, beobachtete Eingabe oder feste Schrittweite
nachweislich ab, wird kein Vergleichs-Trace erzeugt. Die ursprünglichen
nativen Daten bleiben in der Ausgabe unverändert verfügbar.
Fehlende innere FVI-Felder werden niemals aus dem KI-Sichtlabel
oder dem Clear-Bit abgeleitet. Der vorhandene v1-Vergleicher bleibt
unverändert; bekannte Unterschiede bleiben auch bei Lücken sichtbar.

**Quellen und Belege:** zwei exakte DOS-Blobs von
[`f6fb1c30`](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)
(`MAIN/OBJECT.C`, `MAIN/STATE.C`) und die zwei exakten Win64-Header
am bisherigen [PR #185](https://github.com/ixylon88/Descent-Win64/pull/185)-Head
`dce6440e3acd5841f3133166b3e6ed836d382244` auf detached Dateien
nachgeprüft; vollständige Blob-IDs und Quellstellen im Detailvertrag.
Python 3.12.16: 65 Zuordnungs-/Projektionskontrollen und 49 unveränderte
v1-Kontrollen lokal bestanden. Dateibasierte CLI-Beispiele einschließlich
beidseitig fehlendem Anker, Ablehnung doppelter JSON-Schlüssel und
nichtendlicher Zahlen geprüft. SVG mit Inkscape 1.4 gerendert und
überprüft. Reproduzierbare Aufrufe in der
[Werkzeuganleitung im Detailvertrag](../file-formats/D1_VISIBILITY_ALIGNMENT.md#reproduction).

**Grenze:** Es bleibt ein unabhängiger Offline-Adapter; der
Versuchsplan belegt nicht selbst die Herkunft seiner Zeugen, Hashwerte
oder die kanonische Zustands-/Eingabekodierung. Noch keine tatsächliche
Messung, keine Implementierungsänderung an DOS/Win64 und kein neuer
historischer Bugbefund; bisherige Audit-Issues bleiben bestehen.
Die Win64-Implementierung ist weiterhin ein gesonderter Entwurf.
Als Nächstes producerseitige Epochen-, Generationen- und Ankerstempel
sowie den qualifizierten Diagnoseexport ausarbeiten; anschließend
innere FVI-Aufrufgrenzen, die DOS-Seite und tatsächliche vergleichbare
Versuche. Keine Schreibfreigabe für Spielstände.

**Fortsetzung:** [Tatsächlich erfasste Lebenszeit- und Versuchsanker
mit nativem Diagnoseexport](D1_SICHTBEOBACHTUNG_PRODUZENT.md).
