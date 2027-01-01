# Reproduce reactor countdown, escape edges and wreck RNG admission

Use the unmodified Win64 source tree pinned by [#378](D1_STOCK_OWNER_RESEARCH.md), commit `646b77547db36059791852702eb2c3c03190b715`. Invented regression corridor only; no original game assets or original executable required. GCC 14.2.0 C++17, OpenSSL development headers/libcrypto, Python 3.12.16; source hash receipt and build logs are generated. New output directories:

```sh
python3 modern/tools/run_d1_generated_robot_capture.py --scenario reactor-escape --win64-root /path/to/Win64 --output reactor-native --jobs 6
python3 modern/tools/verify_d1_reactor_escape_projection.py --native reactor-native --output reactor-fragments
python3 modern/tools/run_d1_generated_robot_capture.py --scenario boss-cycle --win64-root /path/to/Win64 --output cycle-native --jobs 6
python3 modern/tools/verify_d1_boss_cycle_projection.py --native cycle-native --output cycle-fragments
```

Expected reactor: 202 verified compiler dependencies, 20,011 paired ticks, 231 positive fragments, 10 native and 1555 independent observation-bound rejections, 8 terminal observations, 4 controlled escape probes, 4 pending cue probes and 3 quarantined audit records. Native JSONL SHA-256 `c5f79bda5eca10bc6a3026e0824526beccbb9556cd7a85feacfb982556aa5b86`. The capture PASS includes discovery of the expected invalid RNG admission (#322); not every edited checkpoint is valid. Expected previous cycle regression: 202 dependencies, 4265 paired ticks, 93 positive fragments, 10 native and 520 independent rejections, six audit pairs. Independent model assumes measured contacts and handoff ticks and bounded geometry; it does not simulate general FVI.

Archive private native receipts, logs, JSONL, fragments, quarantined audit and terminal observations, and regression results, with SHA-256 sums (exclude the checksum manifest itself). Verify ZIP integrity; exclude binaries, objects, original assets and any personally identifying inputs. Render the German SVG with Inkscape and inspect. No product codec, original-mine battle, disk activation or Windows renderer validation.

The complete #383 boss-cycle regression was rerun: all expected checks passed; its native JSONL is byte-identical to #383 (SHA-256 `ede54ffc0c3455fceebf93a8547b3d42000505674aa2c807701e22a0f443ece5`).
