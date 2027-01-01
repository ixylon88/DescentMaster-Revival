# Reproduce the stock owner timeline research

Requires Python 3.12 (tested 3.12.16), GCC C++17 (tested Debian GCC 14.2.0), OpenSSL development headers/libcrypto, an external Win64 checkout at `646b77547db36059791852702eb2c3c03190b715` (identical tree to merged dev `26033558c015187f3c4a4fb013836bd8592f4d8f`), and privately supplied Registered 1.5 resources. The observer never modifies the external sources or input resources.

Exact SHA-256:
- DESCENT.HOG: 83d76ff0c46bb2e7348a49bdd287ad764abeda0d851bfb16b42c1ede93b21052
- DESCENT.PIG: 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe

From the DescentMaster checkout, with new output directories outside the Win64 checkout:

```sh
python modern/tools/run_d1_stock_owner_capture.py \
  --win64-root /path/to/Win64 --hog /path/to/DESCENT.HOG \
  --pig /path/to/DESCENT.PIG --output /path/to/native-observations --jobs 6
python modern/tools/verify_d1_stock_owner_projection.py \
  --hog /path/to/DESCENT.HOG --pig /path/to/DESCENT.PIG \
  --native /path/to/native-observations --output /path/to/fragments
```

The runner compiles the separate research adapter and pinned native sources with warnings as errors, checks the Git blob list and actual compiler dependencies, and writes the source/input/adapter receipt, build log and JSONL observations. Expected: OWNER CAPTURE PASS (204 pinned dependencies), 44 observation lines. The independent verifier shares the prior independent stock and pilot parsers, checks all 30 bases and 998 wall masks, verifies selected native results and persists canonical JSON plus a hash/byte-count summary. Expected PASS, stock_fragments=16, synthetic_fragments=6, native_rejections=20, independent_rejections=19. Native restore checks require a fresh Flight; three separate guards verify rejection of already-live receivers. Neither tool loads the JSON files in Win64; native continuation uses memory checkpoints.

The earlier [pilot and placement reproduction](D1_STOCK_PILOT_PLACEMENT_RESEARCH.md) remains separate. Only generated receipts, observations and research fragments are retained privately; no original game resources or compiled binaries enter the repository. No new Windows or DOS execution. The [format contract](../../docs/file-formats/D1_STOCK_OWNER_RESEARCH.md) defines the research boundary.
