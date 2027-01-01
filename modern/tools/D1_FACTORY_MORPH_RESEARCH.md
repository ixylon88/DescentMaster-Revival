# Reproduce factory and morph research

Use the exact unmodified Win64 source tree from [#378](D1_STOCK_OWNER_RESEARCH.md), commit `646b77547db36059791852702eb2c3c03190b715`. No original game data needed. Debian GCC 14.2.0 C++17, OpenSSL development headers/libcrypto, Python 3.12.16; see native receipt for compiler and exact hashes. From DescentMaster checkout, with new output directories:

```sh
python3 modern/tools/run_d1_generated_robot_capture.py --scenario factory --win64-root /path/to/Win64 --output factory-native --jobs 6
python3 modern/tools/verify_d1_factory_morph_projection.py --native factory-native --output factory-fragments
python3 modern/tools/run_d1_generated_robot_capture.py --scenario lineage --win64-root /path/to/Win64 --output lineage-native --jobs 6
python3 modern/tools/verify_d1_robot_lineage_projection.py --native lineage-native --output lineage-fragments
```

Expected factory: 203 pinned dependencies, 26 persistent fragments, 10 native and 108 independent fragment rejections. Compare the receipt's SHA-256 with observations; native JSONL ends with PASS. Lineage regression: 40 prior fragments, 8 native and 27 independent rejections. Other scenarios and default release stay unchanged. Local observer and verifier are research-only and do not modify native gameplay, game assets or real save files. The verifier checks a controlled schedule and selected fields, not complete native state. The independent model and native source pin are explicitly bound to these invented fixtures. The report's SVG is a vector schematic, not game artwork.

For private evidence preservation, copy only the native receipts, build/stderr logs, JSONL observations, verified fragments and summary (including the regression); checksum the copied files with SHA-256 before ZIP packaging. Exclude compiled executables, objects and original game data.
