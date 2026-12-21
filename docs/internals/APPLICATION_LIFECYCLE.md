# Application updates and cleanup

Integrated into `next` through PR #923 on 19 December 2026. This record preserves
the original batch boundaries; subsequent runtime acquisition and discovery are
described in [the current delivery record](RUNTIME_ACQUISITION_DISCOVERY.md).
Application repair, rollback and recovery-copy retention are now described in
[the recovery record](APPLICATION_RECOVERY.md), superseding this batch's deferral.


The [shared manager foundation](SHARED_MANAGER_FOUNDATION.md) now publishes
application registries through the shared runtime/application generation and
extends supervised leases to core commands. Its migration and recovery contract
supersedes the separate-registry publication described by this original batch.

This RM#163 batch extends application installation PR #916 with archive updates,
running-use leases and explicit cleanup. It remains an intermediate delivery,
integrated with the installer and application-installation PRs.
It does not publish alpha.17 or complete the shared installation-generation model.

## Updates and retention

`panack update NAME [--source ARCHIVE] [--sha256 DIGEST] [--offline]` uses the
installed application's package identity and recorded source. Local paths are
saved absolutely. Replacement source and archive pins become authoritative only
when all commands have compiled and the registry is atomically replaced. Updates
may add or remove commands; collisions with other applications fail beforehand.
The publisher's lock remains authoritative. Existing runs retain their old files.

Each new immutable revision records the immediate previous revision and its
digest. Cleanup follows that direct pin, retaining one previous revision rather
than the whole chain. Uninstall drops every command and retention root for the
application. Repair and user-facing rollback remain later work.

## Use leases and signals

The shell adapter registers a randomly named lease under a short maintenance
gate before looking up a command. Listing and info also lease their reads.
Cleanup holds the gate while inspecting and removing revisions; it refuses all
active or uncertain leases. Install/update/uninstall and cleanup share the
existing mutation lock. Updates never delete revisions.

`src/packages/application_runner.c` is a process-only native adapter installed
beside the VM. It forks the VM with normal termination-signal dispositions,
preserves file descriptors and caller permissions, forwards HUP/INT/QUIT/TERM,
and waits for exit. `waitid` with `WNOWAIT` retains the child's identity until
signal forwarding is blocked and the child is reaped. Only observed exit permits
lease release. A killed runner leaves an uncertain lease; PID reuse never proves
that a lease is idle. Compiler and VM semantics are unchanged. Panack still owns
archive, graph and tree-identity policy.

The lease covers the launched VM, not arbitrary detached descendants. Cleanup
requires users to stop tools and their background work. Automatic stale-lease
recovery using boot identity is deferred. Interrupted mutation/registration locks
also require verified manual recovery; ordinary operations never clear them
from a PID check.

## Resumable deletion

New revisions have receipts containing their full tree digests. Cleanup validates
active/direct-previous roots and eligible inactive revisions before retiring any
candidate. Unknown or unfinished directories and older revisions without receipts
are retained. Changed candidates fail validation without deletion.

Before atomically moving a candidate into the owned `retired` namespace, the
package tool records a bounded per-entry digest inventory and rechecks the full
revision pin. Each entry digest binds path, kind, length and content through the
existing tree-digest implementation. On retry, every remaining entry must match
that inventory. Missing entries are permitted because deletion may already have
removed them; added or changed entries prevent removal. Links and special files
remain rejected by the bounded scanner. Successful deletion removes the receipt
and retirement inventory. No crash-durability guarantee beyond the existing
filesystem primitives is implied.

## Acceptance, 19 December 2026

The native adapter builds with warnings treated as errors, and the updated
package tool builds and passes bytecode verification. Eight focused lifecycle
groups pass on macOS arm64, covering recorded-source updates from another
directory, atomic command changes, identity/collision/digest/compile/publication
failures, current/previous retention, altered candidates, partial deletion/retry,
external changes after retirement, real INT/TERM delivery, killed-supervisor
retention, assets read after uninstall, unknown directories and the maintenance
gate. Existing installation coverage checks argv, stdio, cwd, environment, exit
status and umask through the new supervisor. HTTPS coverage includes recorded-URL
update and downgrade refusal; the subsequent offline HTTPS batch adds pinned
cache reuse and negative cases. Relocated installation checks the actual
packaged adapter.

Independent review identified ignored Ctrl-C in the initial shell supervisor and
unsafe interrupted-deletion recovery. The native runner and retirement inventory
address those findings with regression cases. Follow-up review found no remaining
material blocker. These are focused checks, not whole-project or Linux acceptance.

Invocation adds a supervisor and lease registration; large-application startup
performance is not claimed. Current exact-runtime and local/HTTPS archive limits
remain. Subsequent batches integrate Git/working-directory sources, pack,
other-runtime acquisition, repair/rollback, supported invocation recovery and
shared installer/application generations. The current
[offline HTTPS batch](APPLICATION_OFFLINE_HTTPS.md) adds pinned source reuse.
Retained revisions consume space
until explicit cleanup. Website guidance remains pending alpha.17 release; see
the [application guide](../guides/APPLICATIONS.md) for supported commands.
