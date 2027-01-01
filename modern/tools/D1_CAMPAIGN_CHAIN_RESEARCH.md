# Reproduce connected D1 secret-level campaign routes and palette/weapon effects

Use the unmodified Win64 source tree pinned by [#378](D1_STOCK_OWNER_RESEARCH.md), commit `646b77547db36059791852702eb2c3c03190b715`. All mine geometry, glyph and placement data are invented. GCC 14.2.0 C++17, OpenSSL development headers/libcrypto, Python 3.12.16; source hash receipt and build logs are generated. New output directories:

```sh
python3 modern/tools/run_d1_generated_robot_capture.py --scenario campaign-chain --win64-root /path/to/Win64 --output chain-native --jobs 6
python3 modern/tools/verify_d1_campaign_chain_projection.py --native chain-native --output chain-fragments
python3 modern/tools/run_d1_generated_robot_capture.py --scenario campaign-settlement --win64-root /path/to/Win64 --output settlement-native --jobs 6
python3 modern/tools/verify_d1_campaign_settlement_projection.py --native settlement-native --output settlement-fragments
```

Expected: 202 verified compiler dependencies, five chains, 19 visits, 2016 paired campaign steps, 133 restricted live fragments, 15 result transactions, 75 native invalid restore rejections, four alternative structurally valid last-slot probes and one refused reversed predecessor, 1471 independent observation-bound malformed or swapped fragment rejections. Additional 120 paired palette steps (14 restore cuts). Native chain JSONL SHA-256 `85fcfb5ccc71c2c194c81fcca2df66a44d3a435ef5fea6f20a68b6384399eacc`. Native palette/weapon offset arithmetic verified at every recorded probe tick and every chain cut; geometric bolt records are observation-bound, not an independent collision simulation. Fragment identity binds the adapter and source pin; the shared adapter now handles both scenarios. Prior archive from #385 belongs to its original PR revision, not this new adapter hash. Full #385 regression at the changed adapter passed: 2822 observed steps, 42 restricted fragments, six invalid restores, eleven dead/terminal refusals, 294 independent rejections. JSONL byte-identical to #385: `bdeb01affccf1b594098a51c3735d713c4bbb7a46bab8ae790e9a49c0d616a7d`.

Archive the private measurement receipts and logs, restricted fragments, alias/results, palette witnesses and previous regression (no compiler objects, executable or actual game assets). Example from the directory containing the output folders above, with a new staging directory:

```sh
mkdir -p evidence/native evidence/regression/native
cp chain-native/{native-run.json,native-stderr.log,observations.jsonl,build.log} evidence/native/
cp settlement-native/{native-run.json,native-stderr.log,observations.jsonl,build.log} evidence/regression/native/
cp -r chain-fragments evidence/fragments
cp -r settlement-fragments evidence/regression/fragments
(cd evidence && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS && sha256sum -c SHA256SUMS)
(cd evidence && zip -qr ../DescentMaster-PR386-Campaign-Chain-Evidence.zip .)
unzip -t DescentMaster-PR386-Campaign-Chain-Evidence.zip
```

Inspect SVG rendered by `inkscape docs/research/figures/d1-campaign-chain.svg --export-filename=campaign-chain.png`. No general save decoder, actual stock-mine path, native disk activation, DOS/Windows testing or editor write permission.
