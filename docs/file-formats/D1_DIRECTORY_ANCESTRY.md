# D1: experimental directory ancestry observation (Win32)

Refs #54. Following schema-3 receipt-only archival in
[PR #231](https://github.com/ixylon88/DescentMaster-Revival/pull/231).
The existing recovery adapter pins and rechecks selected directory
leaves. This does not inspect every parent component: an ordinary
leaf reached through a junction is not itself a reparse point.

This increment isolates a read-only capability probe. It is not
linked into the editor, activation, confirmation or recovery paths.
No save, Stage, resource or receipt is opened or changed by it.

![Root-first directory observation](../research/figures/d1-directory-ancestry.svg)

## Narrow path and handle contract

The portable C89 prefix model accepts only explicit absolute ASCII
drive paths, 3–259 bytes excluding NUL. No UNC, extended/device
path syntax, drive-relative addressing, alternate stream separator,
non-ASCII input, forward slash, empty component, dot/dot-dot or
trailing dot/space. A trailing backslash is allowed only for the
drive root. It intentionally does NOT normalize; do not pass an
arbitrary user path through normalization and claim its original
components were checked. Normal Unicode/legacy path support remains
outside this capability experiment.

For a path of k directory components below the drive root, produce
k+1 exact prefixes. For example:

    C:\
    C:\Games
    C:\Games\Descent
    C:\Games\Descent\Saves

The maximum accepted chain has 129 handles (one root, 128
one-character components); the fixed prefix table has capacity 130.
Invalid input clears the portable output.

The native probe checks for DRIVE_FIXED, then opens each prefix from
root to leaf with FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_EXISTING,
FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT.
Request directory-read access but do not enumerate directory contents.
Each accepted prefix must be a disk directory with a nonzero file
index and no reparse attribute. All observed volume serials must
match the first and no two prefix IDs may alias. Keep every handle
open; refusing a component closes the entire acquired prefix chain
in reverse order. Do not traverse a refused component.

Once the chain is complete, recheck its held objects and independently
reopen each exact prefix in order, comparing volume/file-index
identities and directory/reparse attributes. Repeat before closing
all handles. The diagnostic returns observed only when the first
complete check passes; final check and cleanup must also succeed.

No fallback to a parent, different drive or resolved junction.
No permanent lease, no writes or rename/delete requests by the probe.
Root drive mappings (including SUBST), malicious reparse attribute
changes, intermediate transient namespace changes, additional
filesystem-specific aliases and handle-relative resolution are **not**
certified. No comprehensive race-free ancestry, historical identity,
power-loss durability or editor write gate is claimed. Native
integration must separately consider the rights to create/rename
files in the selected directory while these read handles remain held.
The historical identity and remaining semantic pending bits stay set.

## Reproduction

Local GCC 14.2 strict C89/UBSan (from checkout root):

    gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all modern/platform/dms_directory_prefixes.c modern/tests/test_directory_prefixes.c -o /tmp/dms-directory-prefix-tests
    /tmp/dms-directory-prefix-tests

Measured **3803/3803** checks passed. The matrix covers the root,
nested components, 28 malformed examples with cleared output,
maximum depth/path length, bound and NULL arguments.

Native MSVC/x86 developer prompt (the same commands are in
[modern-win32.yml](../../.github/workflows/modern-win32.yml)):

    cl /nologo /W4 /WX /TC /MT /D_CRT_SECURE_NO_WARNINGS modern/platform/dms_directory_prefixes.c modern/tests/test_directory_prefixes.c /Fe:modern/out/dms-directory-prefix-tests.exe
    modern/out/dms-directory-prefix-tests.exe
    cl /nologo /W4 /WX /TC /MT /D_CRT_SECURE_NO_WARNINGS modern/platform/dms_directory_prefixes.c modern/platform/dms_directory_chain_win32.c modern/tests/test_directory_chain_win32.c /Fe:modern/out/dms-directory-chain-tests.exe
    python modern/tools/verify_d1_directory_chain.py modern/out/dms-directory-chain-tests.exe

Python 3.12.16 syntax checked locally. Native driver creates a
disposable directory tree with a synthetic marker, not game data.
Expected: 19 observations, including ordinary root/parent/leaf,
missing component/file, noncanonical input, an actual junction
and an ordinary nested target reached through the junction. During
the synchronized held probe the driver requires 3 compatible
directory-reader opens and 3 sharing violations for competing
DELETE access, with successful before/after DELETE-access controls.
Three pre-existing DELETE opens must hold acquisition precisely at
their corresponding prefixes; the chain must be acquirable again
after release. The marker bytes and native ID must be unchanged.
The driver creates a junction using fixed synthetic leaf names and
removes only that junction plus its own temporary tree.

**CI result (PR #232, final commit `c01745b8c87504d86124c7e052e0a6dd522771a0`):**
[Modern GCC/Linux and MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50171602751)
passed. The [native job](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50171602751/job/154720820382)
reported 3803/3803 prefix model checks, all 19 directory-chain observations,
3 competing DELETE holds and 3 compatible directory-reader opens; synthetic
bytes/ID remained unchanged. The existing native handle activation capability
suite remained 805/805. The
[legacy build](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50171602733)
passed without native ancestry execution. Windows results are CI observations,
not local execution; no original-game run or historical OS qualification.

Sources: [portable path plan](../../modern/platform/dms_directory_prefixes.c),
[native chain](../../modern/platform/dms_directory_chain_win32.c),
[portable tests](../../modern/tests/test_directory_prefixes.c),
[native diagnostic](../../modern/tests/test_directory_chain_win32.c),
[synthetic driver](../../modern/tools/verify_d1_directory_chain.py).

For the subsequent integration of this probe into experimental schema-3
transactions, see [D1_DIRECTORY_ANCESTRY_V3.md](D1_DIRECTORY_ANCESTRY_V3.md).
