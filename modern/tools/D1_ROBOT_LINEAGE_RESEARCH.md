# Reproduce the generated robot lineage research

Use the unmodified pinned Win64 tree and Git-blob source manifest from [#378](D1_STOCK_OWNER_RESEARCH.md), commit `646b77547db36059791852702eb2c3c03190b715` (merged dev tree `26033558c015187f3c4a4fb013836bd8592f4d8f`). Tested with Debian GCC 14.2.0 C++17, OpenSSL development headers/libcrypto, Python 3.12.16; no game data required. From the DescentMaster checkout use new outside-checkout output directories:

```sh
python modern/tools/run_d1_generated_robot_capture.py --scenario lineage \
  --win64-root /path/to/Win64 --output /path/to/native-lineage --jobs 6
python modern/tools/verify_d1_robot_lineage_projection.py \
  --native /path/to/native-lineage --output /path/to/lineage-fragments
```

The existing native runner defaults to the #379 release adapter; only explicit `--scenario lineage` selects the new adapter. Source verification, strict warnings and compiler dependency verification remain unchanged. Expected ROBOT LINEAGE CAPTURE PASS, 203 pinned dependencies, 67 JSONL records. The independent Python decoder shares #379's canonical/RNG utilities and verifies the two measured finite chains, source-bound fixture identity, age/ID/count closure, sparse state, RNG and budget. Expected PASS, 40 canonical fragment readbacks (all distinct, 217–1010 bytes), 8 native and 27 independent rejections. Chain: 6 generated records (IDs 346–351), 7 deaths, logical extent 352, peak sampled budget 350, final reserved/active budget 347, final kills 14/score 3110/offspring RNG 3535774167. Blocked: 1 generated, 2 deaths, logical extent 348, final budget 348, kills 9/score 1910/RNG 2516284547. No additional birth after capacity frees.

The default prior [#379 reproduction](D1_GENERATED_ROBOT_RESEARCH.md) was rerun successfully (203 dependencies, 35 prior files, 9 native and 27 independent rejects), independently exercising the default scenario. Keep proof logs and fragments private (no original resources or binaries included). Research JSON is not directly loaded by Win64; native continuation uses memory checkpoints. [Field contract](../../docs/file-formats/D1_ROBOT_LINEAGE_RESEARCH.md).
