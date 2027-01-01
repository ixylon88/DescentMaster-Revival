# Recheck the D1 integration matrix

From a clean DescentMaster checkout with Python 3 (standard library only):

```sh
python3 modern/tools/verify_d1_integration_matrix.py
# With the exact Win64 document checkout at c4bfbfda96d8d37b1fe736c5ae83976bfbc2816b:
python3 modern/tools/verify_d1_integration_matrix.py --win64-root /path/to/Descent-Win64
# Rebuild the human-readable view after intentional reviewed changes:
python3 modern/tools/verify_d1_integration_matrix.py --write
```

The first command verifies the pinned DescentMaster input blobs,
classification and historical register joins, all 86 ordered rows,
native-owner-status distribution, A/P contract group membership,
research references, excluded phases, current product blockade and
the generated Markdown. The optional Win64 checkout additionally
verifies the three pinned native document blobs, every exact owner
mapping and every referenced section heading. Deliberate changes to
pinned inputs require review and an explicit new evidence pin. A valid
hash is an identity check, not proof of semantic correctness.

Observed local Python run: 86 unique groups, 76 blocked, 10 outside.
R/P/C/G/X = 69/5/2/3/7; AP/F/AF/NONE/OUT = 18/21/24/13/10.
11 negative matrix mutations reject without the native checkout,
13 with it (including wrong owner and wrong heading). Both commands
check deterministic Markdown. The check is data-free, not a new
runtime trial, native loader, editor integration or Windows build.
No game assets, private evidence or executable images are needed.

Human-reviewed choices remain explicit in the TSV. The checker
enforces linkage and scope consistency, not the truth of every
experiment claim; consult the exact pinned research and native
continuation sections for measured conditions.
