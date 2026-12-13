# Compatibility

The current independent Win32 reader recognizes selected headers, not
every game release with that header. Historical editor reconstruction,
independent reader support, and permission to write are separate topics.
See the [editor compatibility table](../../modern/README.md#supported-pilot-files-and-save-slots),
[executable inventory](../file-formats/EXE_VERSION_INVENTORY.md) and
[historical D1 format research](../file-formats/D1_HISTORICAL_FORMATS.md).

| Reference edition | Observed pilot | Observed save | Current independent editor |
|---|---|---|---|
| D1 Shareware 1.0–1.3 | RLPD 4 | No separate sample | Not supported |
| D1 Shareware 1.4 / Test Flight 1.5 | RLPD 5 | DSSS 5 | Not supported; partial layout |
| D1 Registered 1.0 / Saturn | RLPD 7 | DGSS 6 | Pilot header recognized; save not supported |
| D1 Registered 1.4 / 1.4a / 1.5 (Anniversary/Venture) | RLPD 7 | DGSS 7 in sampled 1.4/1.4a/1.5/Anniversary/Venture | Headers recognized; variant and full write validation pending |
| D2 Demo 1.0 | RLPD 17 | DGSS 19 | Not supported |
| D2 Registered 1.0 / 1.1 (Abyss) | RLPD 21 / 23 | DGSS 22 | Pilot headers not accepted; save header recognized |
| D2 Registered 1.2 (Vertigo/Venture) | RLPD 24 | DGSS 22 | Pilot browsing and save reading; existing limited edits require validation |

No general write certification follows from this inventory. The full
input/staged-output validation contract remains under development.
The historical reconstruction and legacy patch are not authorized
public releases.
