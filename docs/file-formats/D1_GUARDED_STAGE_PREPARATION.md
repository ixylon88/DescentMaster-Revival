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

## Retaining the original stage stream (PR #197)

The close/reopen phase described above is historical. Preparation now
registers the new stage in the scope at creation and keeps the original
native handle and C update stream alive through both independent reviews.
The internal stage API has only three states: ordinary read entry,
unsealed writer, sealed stage. An unsealed writer cannot be borrowed
or released by the parser; such misuse gives a sticky BUSY hold.
A path already recorded as missing cannot become a stage.

On Win32, CREATE_NEW requests GENERIC_READ | GENERIC_WRITE with
share mode zero; on POSIX, O_RDWR | O_CREAT | O_EXCL with mode 0600.
The stream is `w+b` (wrapping the already-created handle, not reopening
the path). Seal performs fflush, _commit/fsync, native identity comparison
and fseek to offset zero. This is the C update-stream transition from
writing to reading; the scope then accepts normal read borrows of the
same FILE pointer. Trusted internal borrowers must not write after seal.
Only the new stage's metadata baseline is refreshed. The independent
byte comparison and semantic parser still inspect actual on-disk file
contents through that handle, not the copy buffer or planned bytes.
`retained=1` means this transition succeeded, not that review passed.

Windows path checks now request FILE_READ_ATTRIBUTES, with all sharing
flags, not a competing data open. This does not relax the held handle's
sharing mode. On the sealed Win32 stage only, compare volume/file ID,
size, creation time and link count; last-write publication may be
deferred until the writer closes, so it is not a stability predicate
for this exclusive stage. Ordinary read entries retain the previous
metadata comparison. See Microsoft documentation for
[CreateFileA](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilea),
[GetFileInformationByHandle](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfileinformationbyhandle)
and [file times](https://learn.microsoft.com/en-us/windows/win32/sysinfo/file-times).
On POSIX, the original full metadata predicate still applies:
in-place modification and pathname substitution are possible but the
tests detect persistent changes and retain the original object for reads.

![Retained stage stream](../research/figures/d1-stage-retained-handle.svg)

There is no stage close/reopen gap within this operation. The data
acquisition count includes one creation for the stage; metadata-only
path verification is not counted as a data-stream acquisition.
The scope still closes all handles at finish; no lease, historical
origin proof, race-free namespace guarantee, activation, directory
durability guarantee or editor write authorization follows. The
same holds for an incomplete reviewed stage. Failed created stages
remain quarantined; no automatic deletion by path.

### Regression and private test preparation

GCC 14.2.0, C89 strict warnings, UBSan, Python 3.12.16:
86 native scope checks, 332 structure checks, 33 guarded-review
differential cases, eight valid synthetic stages and one quarantined
semantic hold passed. Native tests cover same-pointer borrowing,
unsealed borrow/release refusal, sticky failure, cached absence
and (POSIX) substitution and in-place mutation. Win32 tests also
check that competing data read/write, delete and rename are denied;
their actual execution is a separate CI result.

The original load-test generator additionally runs the native retained
stage preparation and independently compares the result to each
expected output. Its synthetic self-test and a private archive run
passed (five incomplete cases, one control and four edits, two source
trials including one hold). The source, resources and archive remained
unchanged. This was a preparation test, not another in-game load test.
No private file names, contents or hashes are published here.

```sh
python3 modern/tools/prepare_d1_load_tests.py /tmp/dms-d1-structure-tests --self-test
python3 modern/tools/prepare_d1_load_tests.py /tmp/dms-d1-structure-tests --archive PRIVATE.7z --out NEW.zip
python3 modern/tools/verify_d1_original_roundtrip.py --self-test --diagnostic /tmp/dms-d1-structure-tests
python3 modern/tools/verify_d1_streaming_positions.py /tmp/dms-d1-structure-tests --self-test
```

Native Windows coverage runs the same synthetic tools without private
inputs. Pending identity and semantic bits remain 3.
