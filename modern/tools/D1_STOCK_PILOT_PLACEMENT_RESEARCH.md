# Reproduce the combined independent research

Python 3.12.16; standard library only. Reuse the two independently
reviewed #376 resource/placement parsers, no Win64 codec import.
Use the private original Registered 1.5 HOG/PIG from #376 and
the user-supplied Win64 diagnostics package 0.0.118-36.
Do not extract or commit commercial resources or private archives.
The tool reads four specific reference members directly, verifies
their pinned SHA-256 against the package manifest and checks the
recorded exact #317 revision, then re-reads the original inputs to
prove no modifications. The reported aggregate is independent of
the earlier native executable; no new run is attempted.

```sh
python3 modern/tools/verify_d1_stock_pilot_diff.py \
  --hog /private/DESCENT.HOG --pig /private/DESCENT.PIG \
  --package /private/Descent-Private-Diagnostics-0.0.118-36.zip \
  --output /private/pilot-placement
```

Output must be a new directory. Expect 30 mines, 998 masks, 23 typed
pilot leaves, four persisted fragment readbacks (657, 699, 738, 740
bytes), 43 rejected-input controls, three detached model results, six
resource/write-policy controls. No unlogged secret ordinal is inferred.
Output includes the four JSON projections, summary and four pinned input
log/revision members, all private. #376 standalone regression can still
be run against its separately pinned probe log.

Reference package used in this run:
`eadb6947490fa06742185ff55103ab812236e166b4b12a58f83099ea2b3eb3ef`;
individual source hashes are in the tool. Prior native test #317 at
646b77547db36059791852702eb2c3c03190b715. Inputs must match the pinned
members and all actual resource fingerprints. Hash and package identity
are separate from native candidate completeness. No private files,
unverified context, personal names or resource data in the repository.
