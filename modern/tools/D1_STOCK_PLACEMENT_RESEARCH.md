# Independent Registered stock-placement research

Python 3.12.16; standard library only, reuse the repository's
`inspect_d1_side_textures.py` compiled-mine parser. No shared Win64 codec,
no C++ executable or DOS emulator needed. Obtain the authentic Registered
1.5 `DESCENT.HOG` and `DESCENT.PIG` from your authorized local installation;
the private reference used here was `Descent-15/` in the supplied
D1+D2 archive. Do not copy game resources to this repository. From the
private Win64 #316 diagnostics package (0.0.118-35), extract
`checks/Placements-35/probe.log`; verify the package manifest and the pinned
hash specified in the [contract](../../docs/file-formats/D1_STOCK_PLACEMENT_RESEARCH.md).
For example with 7-Zip, extract exclusively those paths to a separate private
directory (or use the equivalent archive UI).

```sh
python3 modern/tools/verify_d1_stock_placement_diff.py --self-test \
  --hog /private/DESCENT.HOG --pig /private/DESCENT.PIG \
  --probe /private/probe.log --output /private/stock-fragments
```

Output must be a new directory; inputs are read only and compared
byte-for-byte after the run. Expected whole-file hashes:
```
HOG 83d76ff0c46bb2e7348a49bdd287ad764abeda0d851bfb16b42c1ede93b21052
PIG 093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe
```
Expected summary: PASS, 30 mines, 998 masks, 2,227 robots, 118 hostages,
1,819 combined prefix placements, four canonical on-disk roundtrips,
25 invalid operations rejected, synthetic RLE operand and four invalid row
checks. The output contains four research JSON fragments and one summary;
no original geometry, texture pixels, savegame or pilot data. Retain the output
privately. The prior native probe is accepted only at its pinned SHA-256;
changing the reference requires a deliberate separately reviewed pin.
The separate `--self-test` option needs no original data.
