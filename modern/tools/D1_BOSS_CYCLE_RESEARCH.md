# Reproduce boss cycle and rolling cloak audit

Use the unmodified Win64 source tree pinned by [#378](D1_STOCK_OWNER_RESEARCH.md), commit `646b77547db36059791852702eb2c3c03190b715`. Invented project regression geometry only; no original game assets or original executable required. GCC 14.2.0 C++17, OpenSSL development headers/libcrypto, Python 3.12.16. Use new output directories:

```sh
python3 modern/tools/run_d1_generated_robot_capture.py --scenario boss-cycle --win64-root /path/to/Win64 --output cycle-native --jobs 6
python3 modern/tools/verify_d1_boss_cycle_projection.py --native cycle-native --output cycle-fragments
python3 modern/tools/run_d1_generated_robot_capture.py --scenario gate --win64-root /path/to/Win64 --output gate-native --jobs 6
python3 modern/tools/verify_d1_boss_gate_projection.py --native gate-native --output gate-fragments
```

Expected cycle: 202 pinned compiler dependencies, 4265 paired ticks, 93 positive fragments, 10 native and 520 independent observation-bound reader rejections. Six audit JSON files: controls 101/433, known mismatch 434/435/462/491 (#320). Native capture PASS means it **detected the expected mismatch**, not that all restores agree. The audit lane is not an admitted candidate. Positive roll flash counts 137 each. Native JSONL SHA-256 `ede54ffc0c3455fceebf93a8547b3d42000505674aa2c807701e22a0f443ece5`. For gate regression expect 194 dependencies, 71 fragments, 11 native and 437 independent reader rejections, 10 direct checks. Source-binding hashes, exact observations and comparison results are emitted by the two tools. The independent model is conditional on the controlled laser contact/shot observations; it checks transitions, not all physics.

Preserve private receipts, logs, JSONL, fragments, audit observations and regression results in a checksummed ZIP. Exclude compiled executables, objects and original assets. Render the German SVG with Inkscape and inspect. No native disk activation or gameplay change.

The complete #382 gate regression was rerun: all expected checks passed; its native JSONL is byte-identical to #382 (SHA-256 `39637024921eb3face657516ee025ae135b614127a885a5ea940571cd3f633f2`).
