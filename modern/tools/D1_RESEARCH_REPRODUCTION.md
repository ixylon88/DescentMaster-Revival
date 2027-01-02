# Independent reproduction of the D1 research work

Run from a fresh checkout of the exact PR commit or merged revision. These
tools are not the editor and do not activate any save. The public lane
generates artificial inputs; successful registered candidates additionally
require the separate, authorized reference-evidence package. Do not copy
that package, its extracted members, logs or generated fixtures into Git.

## Requirements and one-command runner

Linux or Ubuntu under WSL2, Git, GCC with C89 and ASan/UBSan/LSan runtimes,
and Python 3.9+ (standard library only). The original CI used Ubuntu 24.04.
The runner records actual compiler/Python versions, Git blob IDs and SHA-256.
The public control deliberately exercises bounds, overflow and leak errors;
the compiler flags and all commands are in the checked-in Python programs.
Use a new private output directory outside the checkout:

```sh
python3 modern/tools/run_d1_research_validation.py \
  --ref HEAD --out /tmp/d1-public-result \
  --bundle /tmp/d1-public-result.zip
```

By default both strict C89 and sanitized lanes must succeed, including the
intentional LeakSanitizer control. A runtime that cannot run LSan (for example
under ptrace) is not a pass. For a deliberately limited local ASan/UBSan run,
add `--no-lsan`; the report records the omitted leak check. `--mode strict`
or `--mode sanitized` selects just one lane.

The runner does not download any private inputs, install packages, push,
start the game, or overwrite output. An authorized holder of the registered
reference archive can additionally run:

```sh
python3 modern/tools/run_d1_research_validation.py \
  --ref HEAD --evidence /path/to/authorized-reference.zip \
  --out /tmp/d1-local-result --bundle /tmp/d1-local-result.zip
```

Each existing reader verifies the registered archive against its built-in
expected digest. Its manifest/oracle/negative controls remain independently
implemented in Python. The input archive is read-only and its digest is
checked again at the end. The complete staging matrix remains the public
reproduction route.

| Work step | Checked-in standalone entry point |
| --- | --- |
| #388: envelope | `verify_d1_research_envelope.py` |
| #389: delta fields | `verify_d1_research_delta.py` |
| #390: candidate | `verify_d1_research_candidate.py` |
| #391: edit plan | `verify_d1_research_edit.py` |
| #392: encoder | `verify_d1_research_encode.py` |
| #393: ZIP staging | `verify_d1_research_stage.py` |
| #394: public generated cases and runtime controls | `verify_d1_research_public.py`, `verify_d1_sanitizer_runtime.py` |
| #395: native staging / file identity | `verify_d1_research_files.py` |
| Research receipt and old DGSS regression | `verify_d1_research_receipt.py`, `verify_d1_receipt_regression.py` |
| Fresh held-stream and intent review | `verify_d1_research_review.py` |
| Native research receipt recording | `verify_d1_research_record.py` |
| Closed research receipt examination | `verify_d1_research_reopen.py` |
| Source comparison, local inventory, evidence ZIP | `research_evidence.py`, `test_research_evidence.py` |

All paths in the table are relative to `modern/tools/`. The registered six
standalone readers accept `--evidence`, `--cc`, `--sanitize` and `--report`;
the file gate accepts `--evidence` optionally. The public lane does not prove
registered positive candidate creation. See the format-specific documents and
historical PRs for the individual earlier matrices, source paths and digests.
Native file preparation and fresh review on Windows use the standalone
`verify_d1_research_files.py --cc cl` and `verify_d1_research_review.py --cc cl` in a Visual Studio Developer Command
Prompt. The Linux runner does not establish Windows, Win16 or DOS execution.

## Evidence and retained local tools

The new runner replaces repeated shell build loops, per-matrix invocation,
manual compiler/runtime recording, source hash-list preparation and ZIP
assembly. Its output directory contains separate command logs, reports where
supported, source-path list, source snapshot and a run record. Absence of private
input, uncommitted mode and disabled LSan are explicit. Failure retains logs.
A local evidence bundle uses sorted members, fixed ZIP timestamps, SHA-256
manifest, exclusive creation and independent readback. The manifest checks
integrity, not authenticity. A bundle containing a private run is private.

For an offline source comparison, the `--tree-json` alternative requires the
complete independently obtained GitHub recursive tree JSON for the actual
commit. It is not a trust root by itself. Use `--uncommitted` only during
development: this records hashes but makes no reference verification claim.

```sh
python3 modern/tools/research_evidence.py snapshot \
  --root . --ref HEAD --paths /tmp/d1-public-result/source-paths.json \
  --report /tmp/verified-source.json
python3 modern/tools/research_evidence.py inventory \
  --workspace /path/to/retained-scratch-copies --checkout . \
  --ref HEAD --report /tmp/scratch-inventory.json
python3 modern/tools/research_evidence.py bundle \
  --directory /tmp/d1-public-result --output /tmp/d1-public-repeat.zip
python3 modern/tools/test_research_evidence.py
```

For earlier source versions, inventory supports repeated `--ref` and
`--tree-json` values: compare actual Git blob identities rather than filenames.
Earlier retained codec versions were found in #388–#394 and earlier #299, not
duplicated as obsolete scripts in the current tree. The historical DOS witness
driver remains in the historical-source repository, on
[research/d1-ai-boundary-witness, pinned commit](https://github.com/ixylon88/Descent/blob/7fb331257b9809f70ba954e62ede563b61b85684/tools/run_ai_witness_research.py)
(blob `197c250dbadb6142bbcfa179c2c9f25d532081e2`).
Keep that source-specific driver with its source revision. Intermediate local
fixture-export experiments and their local compact-subset replacement are
not part of the public tree; the complete existing staging matrix provides
the public reproducibility route without exporting derived fixtures.
This audit covers retained local code copies, not vanished one-off commands or
unavailable previous execution environments; the earlier merged research
instructions remain the reference for their original experiments.

See [Research receipt contract](../../docs/file-formats/D1_RESEARCH_RECEIPT.md)
and [native file preparation](../../docs/file-formats/D1_RESEARCH_FILE_PREPARATION.md).

Native research receipt recording uses the checked-in
`verify_d1_research_record.py`. The common Linux runner covers the portable
binding and explicit unsupported native path. In a Visual Studio Developer
Command Prompt, `python modern/tools/verify_d1_research_record.py --cc cl`
covers the native synthetic writer, collision refusals and independent
wire parsing. With authorized private reference evidence add
`--evidence C:\path\to\authorized-reference.zip` to exercise the actual
high-level Save and Restore recording paths. Keep generated receipts
and private evidence outside Git. See [the recording contract](../../docs/file-formats/D1_RESEARCH_RECORD.md).

Closed receipt examination uses `verify_d1_research_reopen.py`. The common
Linux runner includes the public routing/refusal matrix and, with
`--evidence`, the private registered portable examination under explicitly
synthetic IDs. Real Win32 binding is never inferred on Linux. On Windows,
`python modern/tools/verify_d1_research_reopen.py --cc cl` exercises the
native strict scope and negative semantic path with synthetic files; the
optional `--evidence C:\path\to\authorized-reference.zip` adds actual
registered native recording/reopening in each independently arranged
layout. See the [closed-observation contract](../../docs/file-formats/D1_RESEARCH_REOPEN.md).

Separate confirmation uses `verify_d1_research_confirm.py`, included in the
common strict/sanitized runner and public MSVC workflow. The optional private
reference supplies registered A/P Save/Restore streams. Native positive
confirmation requires the authorized reference on Windows; public native
tests exercise refusal and seven separate metadata/ancestry comparisons with
synthetic files. The portable comparator cannot create a native offer. See
[confirmation contract](../../docs/file-formats/D1_RESEARCH_CONFIRM.md).

Controlled single-step forward rotation uses
`verify_d1_research_forward.py`; the common Linux strict/sanitized runner
and public MSVC workflow include it. The portable prediction uses shared
private fixture generation from `verify_d1_research_confirm.py`. The
native public scope experiment uses synthetic ordinary files, explicitly
tests late destination collision and source reoccupation, and does not
fabricate a semantic offer. Authorized private reference evidence on a
Windows Developer Prompt is required to exercise the full native semantic
action. See [the forward rotation contract](../../docs/file-formats/D1_RESEARCH_FORWARD.md).

External termination and restart uses `verify_d1_research_restart.py`.
The common Linux strict/sanitized runner and public MSVC workflow execute
the public fixtures; add the authorized reference with `--evidence` to
exercise the registered positive reconstruction chain. Standalone:
`python3 modern/tools/verify_d1_research_restart.py --cc gcc` (Linux;
add `--sanitize` for ASan/UBSan) or
`python modern/tools/verify_d1_research_restart.py --cc cl`
(Windows Developer Prompt). The optional private Windows run exercises the
real semantic offer/action rather than a synthetic namespace probe.
See [restart experiment contract](../../docs/file-formats/D1_RESEARCH_RESTART.md).

Completed receipt retirement uses `verify_d1_research_archive.py`, included
in the Linux strict/sanitized runner and public MSVC workflow. Standalone
`python3 modern/tools/verify_d1_research_archive.py --cc gcc` (Linux;
add `--sanitize`) or
`python modern/tools/verify_d1_research_archive.py --cc cl`
(Windows Developer Prompt). The optional authorized `--evidence` input
enables four registered Save/Restore scenarios and twenty actual externally
terminated workers with a fresh reconstruction. On Windows the private
lane uses the actual native offer/action; the public lane tests only
synthetic refusal and the shared native namespace move contract. POSIX
moves fixtures only. See [retirement contract](../../docs/file-formats/D1_RESEARCH_ARCHIVE.md).

Read-only successor handover uses `verify_d1_research_successor.py`,
included in the common Linux strict/sanitized runner and public MSVC
workflow. Run `python3 modern/tools/verify_d1_research_successor.py --cc gcc`
(Linux, add `--sanitize`) or
`python modern/tools/verify_d1_research_successor.py --cc cl`
(Windows Developer Prompt). The optional authorized `--evidence` input
provides eight A/P Save→Save, Save→Restore, Restore→Save, Restore→Restore
positive scenarios plus 108 refusals. The prospective receipt is compared
with an independent Python wire oracle but never written. Native Windows
positive reference data remains separate from public synthetic fixtures.
See [successor handover](../../docs/file-formats/D1_RESEARCH_SUCCESSOR.md).

Prospective persistent generation association uses
`verify_d1_research_generation.py`, included in both public workflows and
the full strict/sanitized Linux runner. Standalone:
`python3 modern/tools/verify_d1_research_generation.py --cc gcc`
(add `--sanitize`) or
`python modern/tools/verify_d1_research_generation.py --cc cl`.
The separate optional authorized reference adds all eight registered
Save/Restore transition pairs. The Python oracle independently seals both
D1RX wires and the captured archive binding, with fixture-only exclusive
D1GL creation, separate process readback and second fixture rotation.
No actual native D1GL record/write API exists yet.
See [D1GL contract](../../docs/file-formats/D1_RESEARCH_GENERATION.md).
