# D1RX interrupted forward rotation and independent restart

Scope: research activation only, following the [one-step forward contract](D1_RESEARCH_FORWARD.md).
A process-local offer is lost when its process dies. It is not a serialized
permission, and neither a missing completion report nor an earlier successful
report determines the current on-disk state. A new process must reconstruct the
closed receipt, the identities and full content of both roles, all dependencies
and the independently supplied Save/Restore request. Only that fresh observation
can support a new explicit forward offer.

| Checkpoint | Meaning | Expected namespace if no foreign changes |
|---|---|---|
| 1 | After the native offer / before acquiring the portable fixture streams | Input state |
| 2 | After guarded handoff, before rename | Input state |
| 3 | Immediately after rename returns | Next state on success; preserve source and foreign target on refusal |
| 4 | After content/identity/semantic verification, before closure | Next state |
| 5 | After successful scope closure, before returning result | Next state |

For the first route, input is ORIGINAL_IN_SLOT and next is
ORIGINAL_IN_BACKUP; for the second, input is ORIGINAL_IN_BACKUP and next is
STAGE_IN_SLOT. No prior offer or successful result crosses the restart boundary.
STAGE_IN_SLOT may be reconstructed but no further forward rename is permitted.
Receipt, basis, optional Restore source, and non-moved identities remain
unchanged. A refusal or foreign layout is never automatically repaired.

## Reproducible experiments

`verify_d1_research_restart.py` builds an opt-in checkpoint probe. The parent
waits for a specific flushed marker, confirms the child is alive, terminates it
from outside the process (SIGKILL on POSIX; TerminateProcess on Windows), and
checks the termination code. A distinct non-kill exit, timeout, wrong marker
or unexpected output fails the test. Ordinary builds have no callback.
An independent filesystem snapshot compares identities and exact bytes with
the expected single operand move. The fresh C process receives the original
independent request and reads the actual surviving files. A separate fresh
offer/ action is required for every remaining step; the final state refuses
any additional move.

- Public POSIX: 10 externally killed isolated fixture workers (two routes,
  five boundaries). Synthetic data remains semantically refused; the fixture
  worker, not production C, moves files. Identity uses device/inode and bytes.
- Public Windows: eight actual native guarded namespace-only interruptions
  (two routes, four boundaries); two additional failed no-replace calls and
  two late source reoccupations. Real Win32 IDs and bytes are independently
  checked. Synthetic data does not mint a semantic offer.
- Optional registered A/P reference: 40 independent interruptions per platform
  (two profiles, Save/Restore, two routes, five boundaries), including fresh
  semantic reconstruction and continuation through the terminal refusal.
  POSIX uses fixture moves and synthetic receipt IDs corroborated by actual
  fixture identities; Windows uses real receipt recording and native
  offer/action. The private evidence is not published.

These are process lifetime experiments at explicit boundaries, not interruptions
inside a syscall, a filesystem driver fault, a machine reset, or loss of cached
writes following power failure. In particular POSIX fixture rename is not an
implementation of the native no-replace action. The verified outcome does not
authorize production editor writes or cleanup/archiving of receipts.
