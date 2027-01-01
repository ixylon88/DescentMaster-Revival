# Reproduce death, rescue and campaign settlement

Use the unmodified Win64 source tree pinned by [#378](D1_STOCK_OWNER_RESEARCH.md), commit `646b77547db36059791852702eb2c3c03190b715`. Invented five-room regression corridor, no original assets, no original executable. GCC 14.2.0 C++17, OpenSSL development headers/libcrypto, Python 3.12.16; source hash receipt and build logs are generated. New output directories:

```sh
python3 modern/tools/run_d1_generated_robot_capture.py --scenario campaign-settlement --win64-root /path/to/Win64 --output settlement-native --jobs 6
python3 modern/tools/verify_d1_campaign_settlement_projection.py --native settlement-native --output settlement-fragments
python3 modern/tools/run_d1_generated_robot_capture.py --scenario reactor-escape --win64-root /path/to/Win64 --output reactor-native --jobs 6
python3 modern/tools/verify_d1_reactor_escape_projection.py --native reactor-native --output reactor-fragments
```

Expected: 202 verified compiler dependencies, 2822 observed steps, 38 live cuts plus four successor fragments, six native invalid restore rejections, eleven native capture refusals (active death and terminal flight), 294 independent observation-bound malformed-fragment rejections, six ordinary results plus one quarantined audit. Native JSONL SHA-256 `bdeb01affccf1b594098a51c3735d713c4bbb7a46bab8ae790e9a49c0d616a7d`. PASS includes positive reproduction of the expected TRG-04 bug (Win64 #324, DOS #130); do not admit the audit result as a positive candidate. The independent model assumes the controlled geometry and measured contact timing and normal fly-through duration; it does not simulate general FVI or all state owners. Preserve the observed owner projections exactly, not arbitrary terminal records.

The full #384 regression was rerun: 202 dependencies, 20,011 paired ticks, 231 positive fragments, 10 native and 1555 independent rejections. Native JSONL is byte-identical to #384 (`c5f79bda5eca10bc6a3026e0824526beccbb9556cd7a85feacfb982556aa5b86`).

Archive the private measurement receipts and logs, restricted fragments, audit/results and previous regression (no compiler objects, executable or actual game assets). Example from the directory containing the output folders above, with a new staging directory:

```sh
mkdir -p evidence/native evidence/regression/native
cp settlement-native/{native-run.json,native-stderr.log,observations.jsonl,build.log} evidence/native/
cp reactor-native/{native-run.json,native-stderr.log,observations.jsonl,build.log} evidence/regression/native/
cp -r settlement-fragments evidence/fragments
cp -r reactor-fragments evidence/regression/fragments
(cd evidence && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS && sha256sum -c SHA256SUMS)
(cd evidence && zip -qr ../DescentMaster-PR385-Campaign-Settlement-Evidence.zip .)
unzip -t DescentMaster-PR385-Campaign-Settlement-Evidence.zip
```

Inspect SVG rendered by `inkscape docs/research/figures/d1-campaign-settlement.svg --export-filename=campaign-settlement.png`. No general save decoder, actual stock-mine reachability, DOS/Windows testing, native disk activation or editor write permission.
