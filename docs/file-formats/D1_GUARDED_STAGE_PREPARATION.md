# D1 guarded stage preparation (diagnostic only)

Refs #54 and #190. This is the first integration increment toward a
safe editor write operation. The existing Win32 editor and historical
builds remain unchanged; no write authorization or active slot
replacement is added. Original-game controlled tests are still a
separate prerequisite.

## One operation, one native read scope

The previous guarded plan and staged review each open and finish their
own scope. A stable result from two independently finished scopes
does not bind the source and dependent resources between phases.

`dms_d1_prepare_guarded_stage` opens the source in one scope, runs the
integrated installation plan review, and checkpoints all acquired
bindings before creating anything. A checkpoint verifies the same
metadata and absent paths as finish, but **does not close streams**.
A failed checkpoint is sticky. The same source stream is borrowed
again at offset zero; the independently reviewed byte triples are
applied in a bounded 4096-byte streaming copy. Old bytes and full
patch consumption are checked. Only a new path ending in `.tmp` is
accepted; CREATE_NEW on Win32 and O_CREAT|O_EXCL with mode 0600 on
POSIX refuse existing destinations (including hardlink aliases).
Win32 rejects alternate data stream and device namespace syntax.
Use a dedicated, controlled scratch directory, never a game slot.

The new output stream is flushed, committed/fsync'd and its native
file identity recorded before close. This verifies the file data
write, not directory durability or future activation. Reacquire its
path using the same read scope and compare the created and reacquired
physical identities. This close/reopen boundary is explicitly an
observed identity check, not a race-free namespace operation.
The new stage and all source/resource bindings are rechecked before
independent byte comparison and integrated staged semantic review.
Then finish checks again before releasing any held streams.

In Win32 the existing read scope denies ordinary competing write/delete
opens on the held input/resource objects. On Linux metadata stability
is observed but concurrent writers are not excluded. Cached missing
paths cannot silently become newly selected dependencies during either
phase. This is not a historical installation identity proof.

## Outcomes and limitations

| Preparation status | Meaning |
|---:|---|
| 0 | Argument held (including non-.tmp stage name) |
| 1 | Source/plan held before output |
| 2 | Stage creation, copy, flush or read acquisition failed |
| 3 | Actual staged semantic review held |
| 4 | Native scope not stable-observed |
| 5 | Prepared and reviewed, still INCOMPLETE |

The scope, plan and staged statuses are separate. Pending identity
and semantic bits remain 3 on visited incomplete candidates. A
stage created before failure may remain as quarantine, explicitly
reported by stage_created; never auto-delete a path that may have
been substituted. No output from any diagnostic status should be
activated automatically, even status 5. There is no lease after
finish and no guarantee of protection against transient replacements,
filesystem-specific identifiers, mapped writes or unusual namespaces.
The existing Win32 stage/backup activation requires delete sharing
for rename/ReplaceFileA; it cannot simply be called with the current
read-only scope handles held. A subsequent increment
must establish the activation and recovery contract (including Restore
and all destinations), and explicitly address residual identity/semantic
limits. The editor's gate stays closed.

## Reproduction

Use the GCC C89/UBSan build command and MSVC native test executable
from [D1_READ_SCOPE.md](D1_READ_SCOPE.md). Python 3 and no private game
files are required. From the repository root:

```sh
python3 modern/tools/verify_d1_stage_preparation.py /tmp/dms-d1-structure-tests
python3 modern/tools/verify_d1_guarded_review.py /tmp/dms-d1-structure-tests
```

The diagnostic flag `--prepare-guarded-stage SOURCE NEW.tmp GAME_DIR`
takes the same 16 intent values and zero or more patch triples as
`--guarded-review-installation`. Exit 3 signals incomplete reviewed
stage, 1 signals a hold. Use only synthetic/explicitly disposable files.
The driver constructs and compares byte expectations independently.

Executed locally with GCC 14.2.0 and UBSan:
50 native checks and 332 structure checks passed; 33 prior differential
review decisions matched (32 stable-observed). Eight independently
expected outputs (one no-op, seven edits) were generated and compared
byte-for-byte, with four data streams held per case (source, PIG, HOG,
stage; one absent loose RDL). Four invalid plans and two invalid
source/context cases created no stage. Existing destination and
hardlink alias were preserved, and an active-slot filename refused.
A byte-perfect but resource-invalid stage (raw laser 255) was created
and quarantined, not accepted. Source and resources remained unchanged.
Win32-specific ADS refusal and MSVC testing are covered separately by CI.
No private reference run or in-game execution was performed for this
increment.
