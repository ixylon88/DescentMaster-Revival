# D1 research ZIP: native guarded file preparation

[Canonical ZIP staging](D1_RESEARCH_STAGE_C89.md) ·
[Established DGSS read scope](D1_READ_SCOPE.md) ·
[Retained stage stream](D1_GUARDED_STAGE_PREPARATION.md) ·
[Public tests](../../modern/tools/D1_RESEARCH_PUBLIC_SANITIZERS.md) ·
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)

## Scope and namespace

Research-only; no active slot, backup, receipt, rename, delete, restore,
editor integration or authorization. One explicitly selected, trusted
private scratch directory, one source ZIP, one external basis, one
fresh `.tmp`. The current increment supports all three files in that
directory only; the inputs need not have specific extensions. The
leaves are ASCII (alphanumeric endpoints, up to 64 characters, interior
alphanumerics, period, underscore, hyphen); reserved DOS device stems,
case-folded aliases, path separators, ADS, dot components and non-tmp
outputs are refused. No directory search or automatic target retry.
The caller selects disposable research copies and controls the
directory's access permissions. On Win32 this does not assert an ACL
or exclusive control over all possible filesystem actors.

Reuse the native `DmsReadScope` rather than implementing a second
file identity/cache or stage writer. New separate **research** mode:
at most three bindings, one designated creation, no recovery receipt,
rotation or DELETE request. Existing DGSS modes are unchanged.

- Linux: walk the absolute directory path from root using no-follow
  directory opens, reject empty/dot components and symbolic links at
  acquisition and observation. Pin its final directory descriptor.
  Require the current effective user to own a directory with mode 0700,
  and recheck that identity and mode. Use only `openat`/`fstatat` for
  the research leaves, with no-follow and ordinary single-link checks.
  `O_NONBLOCK` prevents a FIFO hang before ordinary-file validation.
  Stage: exclusive O_CREAT|O_EXCL, mode 0600, same directory descriptor.
  A moved or substituted directory cannot redirect the creation to a
  replacement directory. Reobservation detects persistent substitution;
  it does not prevent same-user concurrent edits or transient changes.
- Modern Win32: reuse the existing retained ordinary fixed-drive
  directory chain including its ancestry (no reparse points, no
  DELETE sharing). Strict ordinary, single-link file metadata; source
  and basis request read access with read sharing only; the new
  CREATE_NEW stage requests read/write with share zero. Metadata checks
  use separate attribute-only handles without reopening data streams.
  No Win16, DOS or legacy NT capability is inferred.
- Existing destination, symlink, hardlink alias, directory, malformed
  or missing input are holds. Successful create is never a truncate.
  A stage created before a later hold remains quarantined in place;
  never automatically remove a path that may now name another object.

## Exact phase order

1. Validate names; retain directory and separately acquire both input
   streams. Verify directory and logical file identities. Both streams
   are distinct stable held objects, not a series of pathname reads.
2. Build the complete C89 candidate and immutable edit plan on these
   streams. Release parser borrows (not native handles). Recheck scope
   and directory **before creating anything**.
3. Exclusive creation through the retained binding. Borrow the same
   source and basis. Two-pass canonical C89 writer reauthenticates
   source and basis and streams actual bytes to the private stage.
   Refusal means quarantine the whole prefix, not retry.
4. Release parser borrows; flush and commit/fsync and compare stage
   physical identity, including single-link status before refreshing
   the stage baseline. Seek to zero; transition the original C update
   stream to sealed reader. Check all bindings.
5. Independently parse/validate **actual disk bytes** from that same
   stage stream and the original basis against every planned row.
   No pathname close/reopen gap within the scope; this is the native
   retained-stream variant of the earlier independent closed-file
   verifier. It never trusts a buffer or receipt instead of reading.
6. Reauthenticate the actual held source and basis against the original
   plan's profile, phase, size and hashes. Recheck all directory and
   file bindings, release scope/native handles, check directory binding
   again and close it. Only then return REVIEWED. This is observation
   of this operation, not a lease for later activation.

Raw phase fields are meaningful only when their accompanying
`*_checked` field is true. `stage_created` and `stage_sealed` are
observations, not write approval. The separate scope result may be
stable even when an independent directory or semantic predicate held.
`source_rechecked` is set only after full content identity matches.
An uncertain final observation suppresses REVIEWED. No directory
fsync/commit, atomic multi-file snapshot, historical identity proof,
malicious same-user isolation, crash recovery or save-slot activation
follows. Activation must reacquire and revalidate everything in a
separate future increment; it cannot consume a stale REVIEWED result.

![Native research preparation and refusal](../research/figures/d1-research-file-preparation.svg)

## Reproduction

Run GCC (strict ANSI C89, warnings as errors), Python 3 standard library:

```sh
python3 modern/tools/verify_d1_research_files.py --cc gcc
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 LSAN_OPTIONS=exitcode=23 \
python3 modern/tools/verify_d1_research_files.py --cc gcc --sanitize
```

The public tool generates disposable unrelated data, exercises the
shared file lane with an artificial payload (not a registered
candidate), then proves malformed source refusal through the full
preparation wrapper. Linux: 25 file cases plus one wrapper refusal;
Windows: 16 file cases plus one wrapper refusal, including held-source
sharing denial (native Windows CI uses MSVC). Linux tests include
symbolic/hardlink aliases, FIFO, nonprivate directory, directory
substitution, changed source, stage substitution and link creation
before seal. Every success compares the bytes read from the retained
writer and the path, and on Linux checks mode 0600. Protected
existing targets/aliases retain their bytes. The separately selected
positive A/P reference test is an optional local-only lane; supply
the registered reference archive to `--evidence /path/to/retained.zip`.
It never exports fixture data or invokes native gameplay. The public
CI does not require that input.

Locally GCC 14.2.0/Python 3.12.16: public strict and ASan/UBSan
matrices passed; prior DGSS scope and structure regression passed
113 and 445 checks respectively under UBSan. Local leak detection
remains unavailable under ptrace (explicit detect_leaks=0 for local
sanitized builds); the separate public CI has a real LSan negative
control and runs the public filesystem lane with leaks fatal.
Native Windows execution and CI are reported separately.
