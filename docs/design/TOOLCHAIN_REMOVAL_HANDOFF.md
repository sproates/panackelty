# Safe runtime removal: close the launch handoff first

The [protected-entry protocol design](PROTECTED_TOOLCHAIN_ENTRY.md) specifies the
new stable entry, protocol capabilities, public launch routes, migration states
and combined implementation acceptance. The requirements below remain the safety
boundary. The [combined implementation record](../internals/PROTECTED_ENTRY_COORDINATOR.md)
now describes protected removal and its evidence, pending integration.

The protocol-2 baseline left runtime removal disabled. Its stable bootstrap reads a generation
and then executes its versioned dispatcher. Core invocation leases start inside
that dispatcher. A reader paused between those operations has no lease, so an
empty lease directory alone cannot authorise deleting the runtime it has read.
Application invocation and management entry have similar handoffs to audit.

## Required entry contract

Before reclaiming runtime bytes, the stable entry must acquire the shared launch
gate *before* reading a runtime selection. It must publish a supervised execution
root for every runtime file it will execute while holding that gate, then release
the gate and transfer control. The supervising entry and its required code must
live outside reclaimable runtime directories. Existing active and uncertain roots
remain conservative; PID reuse must never authorise deletion.

Pin one generation snapshot under the gate. Later dispatch must retain that
snapshot, or acquire protection for any additional runtime before accessing it;
protecting an initial selection while executing a newly resolved one is insufficient.

Maintenance needs a distinct entry path: establish protection for the executing
manager/runtime, acquire the mutation lock and maintenance gate in one documented
order, then refuse all other active or uncertain roots. Do not use an arbitrary
caller-supplied lease identifier to exempt the maintenance process. Normal cleanup
must work when idle and must not refuse its own established execution root.
Use mutation-lock then launch-gate order for maintenance, matching selection.
Ordinary entry holds only the launch gate while registering protection and releases
it before running a command that might need the mutation lock.

The frozen protocol-2 bootstrap cannot acquire these guarantees merely because
new versioned dispatcher code exists. Introduce an explicit bootstrap handoff
capability and migration. Existing users must stop legacy commands and background
work before migration; preserve legacy runtime copies until that transition is
established. Terminal and macOS package entry must use the same protected path.
Do not silently replace a bootstrap with incompatible code or infer capability
from the selected version number.

Audit every supported entry, including `current/bin/panack`, retained runtime
launchers, source-checkout management commands and packaged tools. Each must join
the protected entry contract or be explicitly refused/excluded before its runtime
can be reclaimed. Terminal/macOS equivalence alone does not close those bypasses.

## Removal transaction

Under the protected maintenance entry, compute all roots before retirement:
selected and previous runtime, executing manager, active/uncertain invocation,
current and retained-previous application pins, in-progress preparation and
explicit installs. `uninstall VERSION` may remove that version's explicit-install
intent only if every other retention check permits removal. Preserve unrecorded,
altered, system-owned and manual installations with a diagnostic.

Reuse the existing entry-inventory retirement protocol. Verify the complete
candidate and its receipt, persist its inventory, then atomically move it to a
retirement directory. Retries may remove only unchanged surviving entries covered
by that inventory. Unknown additions or changed survivors stop deletion. Record
which receipts and generation audit references remain after retirement; old
generations must never become whole-state rollback candidates.

## Bounded implementation and acceptance

Deliver the protected entry/migration and removal transaction as one reviewed
batch. First prove the handoff with deterministic paused-process tests; do not
enable deletion before those tests pass. Keep the implementation within the
existing manager and native process adapter responsibilities, with no compiler or
VM changes. If the entry contract requires a broader protocol change, record that
design explicitly before implementing reclamation.

Acceptance must cover a reader paused before selection, between selection and
execution, and at application/maintenance entry; selection changing twice while a
reader is paused; idle maintenance; another live or uncertain invocation; every
retention root; explicit install followed by cleanup; retirement interruption;
changed/new survivors; and terminal/macOS migration from the previous bootstrap.
Keep two real compatible published releases as a separate interoperability gate.
