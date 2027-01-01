# Reproduce boss gate clocks and mixed production

Use the unmodified Win64 source tree pinned by [#378](D1_STOCK_OWNER_RESEARCH.md), commit `646b77547db36059791852702eb2c3c03190b715`. No original resources or executable required. The observer uses invented project regression geometry from the pinned gate continuation test; no original game assets. Debian GCC 14.2.0 C++17, OpenSSL development headers/libcrypto, Python 3.12.16; source hash receipt and build log are produced by the wrapper.

From DescentMaster checkout, with new output directories:

```sh
python3 modern/tools/run_d1_generated_robot_capture.py --scenario gate --win64-root /path/to/Win64 --output gate-native --jobs 6
python3 modern/tools/verify_d1_boss_gate_projection.py --native gate-native --output gate-fragments
python3 modern/tools/run_d1_generated_robot_capture.py --scenario factory --win64-root /path/to/Win64 --output factory-native --jobs 6
python3 modern/tools/verify_d1_factory_morph_projection.py --native factory-native --output factory-fragments
```

Expected gate: 194 pinned dependencies, 71 persisted fragments, 11 native and 437 observation-bound independent reader rejections, 10 direct clock/visibility checks. Native observations end in PASS; compare receipt SHA-256 and exact source pin. Factory regression: 203 dependencies, 26 fragments, 10 native and 108 reader rejections. Other scenarios and default release stay unchanged. No native save-file activation or real original-mine battle is claimed.

For private evidence preservation, copy only the native receipts, build/stderr logs, JSONL observations, verified fragments and summary (including the regression); checksum the copied files with SHA-256 before ZIP packaging. Exclude compiled executables, objects and original game data. For the German SVG schematic, render with Inkscape and visually inspect the exported PNG.
