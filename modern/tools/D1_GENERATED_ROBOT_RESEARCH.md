# Reproduce the generated ordinary robot research

No original resources or savegames needed. Use the external unmodified Win64 tree and Git-blob pin from [#378](D1_STOCK_OWNER_RESEARCH.md), `646b77547db36059791852702eb2c3c03190b715` (merged dev tree `26033558c015187f3c4a4fb013836bd8592f4d8f`). GCC C++17 (tested Debian GCC 14.2.0), OpenSSL development headers/libcrypto, Python 3.12 (tested 3.12.16). Run from the DescentMaster checkout with new output directories:

```sh
python modern/tools/run_d1_generated_robot_capture.py \
  --win64-root /path/to/Win64 --output /path/to/native-generated --jobs 6
python modern/tools/verify_d1_generated_robot_projection.py \
  --native /path/to/native-generated --output /path/to/generated-fragments
```

The runner uses the existing #378 build and dependency-check helper, now accepting an optional adapter path (the default remains the original stock adapter). It compiles unmodified pinned source with strict warnings, saves the build log, receipt and JSONL. Expected: GENERATED ROBOT CAPTURE PASS, 203 pinned dependencies, 54 JSONL lines. Five synthetic flight lanes and four separate direct allocation-helper probes; 9 rejected native candidates with valid fresh-receiver retry. Independent checker verifies receipt, fixture identities, count/RNG, restricted death/clock and dynamic child records and writes 35 canonical JSON files, byte counts and hashes. Expected PASS, 27 independent rejections, 4 allocation probes and lane results as in the [research contract](../../docs/file-formats/D1_GENERATED_ROBOT_RESEARCH.md). 25 distinct file hashes; 220–2035 bytes. Exact generated motion is recorded, not independently integrated.

The prior stock adapter and verifier were rerun successfully (204 dependencies, 22 fragments, 20 native and 19 independent rejects) with the original [#378 commands](D1_STOCK_OWNER_RESEARCH.md) and privately supplied Registered resources. No engine, DOS, or Windows changes. The research JSON is not loaded by Win64; native continuation uses memory checkpoints. Keep the evidence ZIP private (capture logs, receipt, fragment files and manifest only); do not commit actual build outputs or any original resources.
