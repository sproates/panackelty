# Protected toolchain entry and removal

Status: agreed protocol design, with the combined implementation on the
protected-toolchain-removal development branch, 19 December 2026. See the
[implementation and acceptance record](../internals/PROTECTED_ENTRY_COORDINATOR.md).
This is installation protocol 3, not a bytecode-version change. Integration and
release acceptance remain pending.

Recovery additionally serialises admission with an OS-held file lock. It publishes
marked recovery locks with atomic no-replace rename and archives the journal only
after retiring its locks. Already-admitted mutations check for a pending journal
under their mutation lock. These close interruption and replacement-lock gaps found
during implementation review.

## Why another entry protocol is needed

The protocol-2 bootstrap reads a selected runtime before that runtime's dispatcher
registers a use lease. A paused reader can therefore hold a path to files that
maintenance considers unused. Moving lease creation earlier inside the same
versioned dispatcher does not close that interval. The existing native supervisor
also lives inside the release that would be removed.

Introduce **bootstrap entry protocol 3** and **runtime entry capability 1**.
These are installation protocols, not a bytecode-version change. Do not infer
support from the release number, the existing toolchain-command capability or
management protocol 2. The implementation must define and validate exact owned
capability records and include them in the applicable receipts:

- the stable bundle has `entry-protocol` containing `3`;
- eligible releases have `runtime-entry` containing `1` and
  `management-protocol` containing `3` in `share/panackelty/`;
- protocol-3 generations add `entry` containing `bootstrap-v3` to the existing
  generation records and include that record in their digest;
- runtime receipts retain the verified entry capability, rather than deriving
  reclamation eligibility from a mutable release file alone.

Keep the entry reader, maintenance coordinator and native supervisor together in
the immutable, installer-owned `bootstrap-v3/` directory outside `releases/`. Publish the complete
entry bundle and its identity before making it reachable. Preserve earlier entry
bundles; this batch does not reclaim the mechanism that protects other files.
A future change to that mechanism needs its own migration.

## One selection, protected before use

Ordinary entry performs the following sequence:

1. Validate the owned entry bundle and storage ancestors without opening any
   reclaimable runtime code. Acquire the protocol-3 launch gate.
2. Read and validate one committed generation. Resolve the selected runtime, or
   an explicitly requested retained slot, and all runtime files needed for this
   invocation while the gate is held.
3. Create a fresh execution root recording the pinned generation and runtime
   identities. Partial records and uncertain roots block maintenance. Failure
   before registration must not launch runtime code.
4. Hand the root and command to the stable native supervisor, release the gate,
   and start the internal driver. A failure between registration and supervision
   leaves a conservative root; it never grants deletion permission.
5. Keep the generation pinned through core dispatch and application lookup. Do
   not reread `active` and execute a different runtime under the original root.
   The supervisor removes its root only after confirmed child termination.

Use the function-only handoff below, not a public `--already-leased` argument or a
generation/lease name in the environment. Caller-supplied strings may request an
exact runtime, but cannot assert that protection exists.

### Function-only internal driver

Move the command implementation into a non-executable shell library installed as
`libexec/panackelty/driver.sh`, containing function definitions only. Running it
with `sh` defines functions and exits without selecting or executing a runtime.
There is no private command-line mode that bypasses ordinary registration.

The stable coordinator constructs a launch descriptor from its validated snapshot
while holding the gate: the generation directory, runtime directory, any pinned
application revision, requested operation and original argument vector. Paths
come from validated records; only the operation and user arguments come from the
caller. Registration records the same identities before the gate is released.
The descriptor is in-memory invocation data, not a caller-selected file to trust.

The native supervisor receives that coordinator-owned invocation and executes
`/bin/sh -c` with a fixed script from the immutable stable bundle. That script
sources exactly the protected runtime's function library and calls
`managed_driver GENERATION RUNTIME OPERATION [ARG...]`. Pass these values as
positional arguments, never interpolate them into shell source or use `eval`.
The fixed script and driver functions must not consult environment variables to
override those selected identities. Application lookup uses the passed generation;
refreshing for mutation uses the protected additional-root rule below.

This is a process-coordination boundary, not a sandbox against the installation's
owner. Explicitly sourcing internal functions, executing internal VM files, or
manually invoking the process adapter is unsupported manual execution, like
modifying installed files. Such operations get no managed-lifetime guarantee and
must be stopped before cleanup. The public trampolines cannot reach the internal
function call without stable registration. No public command accepts a lease
pathname, descriptor number or environment flag as proof that registration or
maintenance exclusion has already happened.

Maintenance similarly calls function-only versioned helpers from its stable
lock-owning coordinator. It never calls an externally selectable `--already-locked`
mode. Keep the native adapter's role limited to process launch, supervision and
conservative cleanup of the coordinator's root; it is not an authorisation service.

Application invocations retain their application-revision protection as well as
the manager/runtime root. They use the pinned registry for lookup. Mutation
commands may refresh the current generation only under the mutation lock. The
original root remains registered until exit, and maintenance refuses every such
root globally. Together with mutation exclusion, this protects additional helper
runtimes used during the transaction. A future selective per-runtime collector
would need explicit additional roots before accessing those helpers.

This extends the existing supervised-child guarantee. It does not prove the
termination of detached descendants. Cleanup continues to require that users
stop tools and their background work. Unknown roots are preserved; PID existence,
PID age and PID reuse never authorise reclamation.

## Maintenance has no exempt ordinary lease

`panack cleanup` and `panack toolchain uninstall VERSION` enter a distinct stable
maintenance path. That path acquires the mutation lock and then the launch gate,
reads the current generation, and refuses every existing ordinary or uncertain
execution root. It creates no ordinary invocation lease of its own.

The stable coordinator holds both locks for the entire transaction. The executing
manager and helper runtimes are explicit transaction roots and cannot be removal
candidates. Load versioned helper logic only after those roots are established.
Keep destructive orchestration within this lock-owning coordinator; do not expose
a worker CLI or environment flag that lets a caller assert that locks are already
held. There is therefore no caller-selected lease to exclude and no self-blocking
cleanup lease.

Ordinary entry holds only the launch gate and releases it before running code
that can need the mutation lock. Selection and maintenance use mutation lock,
then launch gate. An interrupted coordinator must retain protection if termination
of any helper is uncertain. The protocol must specify safe recovery diagnostics;
a shell exit trap alone must not release locks while a child may still use files.

## Every public entry has a defined route

| Entry | Required behaviour |
| --- | --- |
| `panack` on PATH | Enter the stable protocol-3 reader; select under the gate |
| macOS package command | Enter the same per-user stable reader, with equivalent migration/refusal behaviour |
| `current/bin/panack` | Resolve the committed default under the gate; do not treat the compatibility symlink as a second selection authority |
| A new retained runtime's `bin/panack` | Request that exact managed slot through stable entry; verify and protect it before opening payload |
| Packaged HTTP launcher | Use the same protected exact/default selection; retain the selected runtime for its full supervised execution |
| Source-checkout application/toolchain management | Route managed user-state operations through stable entry; refuse an unsupported installation rather than bypass its locks |
| Ordinary source-checkout compiler execution | Remain independent; it does not reclaim or manage installed runtimes |
| Manually extracted/unmanaged distribution | Remain outside managed reclamation; do not silently enrol or delete it |
| Internal VM, driver or helper path | Not a public managed entry; must not claim protected execution or accept caller-provided protection exemptions |

For entry-capable distributions, public launchers become payload-free
trampolines. Move the current launcher body to an internal driver. Reading a
trampoline must not read VERSION, load a package tool, run the VM or inspect
stdlib before stable entry establishes protection. Preserve command arguments,
working directory, stdin/stdout/stderr, exit status and signal forwarding. Retain
the Linux project-stdin regression introduced in PR #922.

Distinguish compatibility `current` entry from a deliberate exact-slot request
before resolving symlinks away. A runtime that is retired before its request
obtains the gate reports unavailable; it must never execute a partially removed
runtime or silently choose another version.

## Migration and old readers

Protocol 2 remains a supported retained layout, but it cannot enable runtime
removal. Protocol-3 migration is explicit and requires the operator to stop legacy
commands, installers and detached background work first. Terminal installation
and macOS package preparation enforce the same requirement. No silent migration
on ordinary command startup and no rewriting verified release contents.

Use `$root/.manager-lock-v3` and `$root/.launch-lock-v3`, with ordinary roots in
`$root/roots-v3/`. Here `$root` is the existing per-user installer directory.
During migration, acquire the old mutation lock, old launch gate, new mutation
lock and new launch gate, in that order, before exposing protocol-3 state. Hold
all four through publication and completion. New entry refuses a busy gate;
neither a new launch nor a new selection can race completion after `active` changes.
Keep those old lock names permanently occupied after commit, just as protocol 2
already preserves the protocol-1 barriers. A legacy writer paused after its
ownership check must not acquire an obsolete lock after migration. A pre-existing
old lock or execution root is a refusal, not permission to remove it automatically.

Stage the complete stable entry, protocol-3 generation and recovery records before
publication. Define one atomic commit record selecting the new generation and
entry capability. Ownership markers and `current` remain completion records or
projections, not separate authorities. Both terminal and macOS entry must interpret
that same commit. Do not independently switch an entry selector and a runtime
selector and claim the pair is atomic.

Before commit, failed migration leaves the protocol-2 selection authoritative and
restores any installer-owned command-link change. After commit, retry completes
projections and ownership markers without restoring an old whole-state registry.
Keep both bootstrap versions and all legacy releases throughout recovery.
The authoritative commit remains the atomic replacement of `active` with the new
generation name. There is no second `entry-active` selector. The stable entry can
read protocol 2 for transition and protocol 3 for protected operation; it never
rewrites the old generation. The transition is:

| State | Durable records and command behaviour | Recovery |
| --- | --- | --- |
| Existing protocol 2 | `active` names a protocol-2 generation; old entry and locks apply | Ordinary operation; deletion unavailable |
| Prepared | Old and new mutation/launch locks held in the documented order; complete `bootstrap-v3/` and a protocol-3 generation staged; `active` still old | Discard only owned uncommitted staging; release acquired locks in reverse order; old selection remains authoritative |
| New entry reachable, before commit | Installer-owned PATH link may point to `bootstrap-v3/dispatcher`; `active` still old | New entry recognises protocol 2 and uses the verified retained old bootstrap, or reports migration in progress while old locks are held; precommit failure restores the old command link |
| Committed | Atomic `active` replacement names the complete protocol-3 generation, whose digest covers `entry=bootstrap-v3` | New entry uses protocol-3 gates and roots; old entry refuses the unsupported generation; do not restore old `active` |
| Completion pending | New generation remains authoritative; all four locks remain held; owner markers and `current` projection may be incomplete | Resume only matching committed migration under the same old/new exclusion; keep old lock directories occupied; finish records without changing applications or selection |
| Complete | Protocol-3 generation, owner marker and projections agree; permanent old barriers remain | Normal protected operations; legacy copies remain non-reclaimable |

Before publishing `active`, create the permanent-barrier records inside the
already-held old lock directories. Their durability does not grant permission to
commit; on precommit rollback remove only this transaction's markers and locks.
After commit never remove those directories, even if writing the new owner marker
failed. Protocol-3 readers accept the old owner marker only when a valid committed
protocol-3 generation and matching migration journal prove interrupted completion.
An arbitrary mismatch is a refusal.

The migration journal records its transaction identity, old and new generation,
entry-bundle identity, old command-link target, whether the command link previously
existed, and the exact transaction-created barrier markers before making new entry
reachable. Bound and validate every field as owned data, not shell source. The
commit test is `active == journal.new_generation`, followed by verification of that
generation's complete digest and entry identity. `active == journal.old_generation`
means precommit; any other generation refuses journal replay. Recovery checks those records against the committed generation while
holding the same old/new exclusion. Uncertain postcommit failure retains the new
locks as well as the permanent old barriers. Recovery must first establish that
the interrupted coordinator and helpers have stopped; it does not infer this from
PID reuse or automatically steal a lock. If the active generation no longer
matches the journal, refuse stale completion rather than overwrite a later
selection's projection. Successful completion releases only the new gate and
mutation lock; old barriers remain permanently occupied.

Precommit replay may remove only journal-owned staging and barrier markers and
restore the exact prior command-link state. Postcommit replay may complete only
the matching owner markers, permanent barriers, command link and `current`
projection derived from the committed generation; it cannot restore registry
contents, select another runtime or recreate missing release payload. Unexpected
link targets, changed entry contents, mismatched records and unowned additions
are refusals. Preserve the journal on refusal and mark it complete only after
all completion records verify.

The macOS package bootstrap must support this transition before migration. It
enters the verified `bootstrap-v3/` bundle when present, which interprets `active`,
rather than choosing a release from the compatibility symlink. With no new bundle,
it retains the verified protocol-2 route. A package bootstrap lacking this explicit
capability refuses migration. The new per-user bundle and its identity publish by
one directory rename; interruption cannot expose half a bootstrap.

Existing protocol-2 runtime launchers cannot gain protected-entry behaviour
without changing their verified contents. Mark them **legacy/unprotected and
non-reclaimable**. Preserve them even after migration. New receipts distinguish
entry-capable runtimes explicitly. `list` explains legacy retention, and an
uninstall request reports the reason rather than pretending to remove them.
Old release selection remains subject to protocol compatibility; retaining bytes
does not promise that an old manager can operate protocol-3 state.

## Runtime retirement

Only entry-capable, fully recorded, user-owned managed runtimes can become
candidates. Under protected maintenance, enumerate roots before changing intent
or moving files:

- current and previous selections;
- executing manager and every transaction helper;
- ordinary or uncertain invocation roots;
- current and retained-previous application pins;
- in-progress preparation and installation state;
- explicit installs, except the exact uninstall target when all other roots
  permit removal;
- legacy/unprotected, unrecorded, altered, system-owned and manual installations.

Refuse explicit uninstall while any other root retains the target. A refused
request preserves explicit-install intent. General cleanup never consumes that
intent. Legacy generations are audit records, not whole-state rollback targets;
only the current generation's documented rollback roots retain releases.

Reuse verified entry-inventory retirement. Persist the candidate inventory,
reverify its receipt and complete contents, then atomically move it into retirement.
Persist the uninstall intent and original receipt with the retirement record so
retry cannot accidentally make a refused or interrupted uninstall look like
ordinary cleanup. Retried deletion may remove only unchanged surviving entries
covered by that inventory. Changed survivors or new entries stop deletion.

Retain a bounded tombstone identifying the removed release, receipt and generation
references. Do not leave a live selectable receipt for missing runtime bytes, and
do not discard the evidence needed to interpret old generations. Reinstallation
of the exact official identity must have an explicit tombstone-to-live transition;
conflicting bytes cannot reuse its identity. Selection and update remain separate
transactions and cannot silently repair a missing selected runtime by choosing
another release.

## Implementation and acceptance batch

Implement protected entry, migration and retirement together on one development
branch. Deletion remains disabled until the deterministic entry tests pass and
independent review accepts the complete diff. Do not change compiler, VM or
bytecode semantics for this installation protocol. Keep manifest, version and
inventory policy in Panackelty; stable process and filesystem coordination belong
to the existing native/shell adapter boundary.

| Area | Required evidence |
| --- | --- |
| Ordinary entry | Pause before selection, after selection, after root registration and before exec; change selection twice; prove the original runtime remains protected |
| Application entry | Pause registry lookup and runtime handoff while uninstall/cleanup is attempted; retain both registry snapshot and revision protection |
| Maintenance | Idle removal succeeds; every ordinary/uncertain root refuses it; no arbitrary lease argument bypasses refusal; own manager cannot be a candidate |
| Public paths | Exercise PATH, current, exact retained slot, HTTP launcher, source management and macOS entry; no payload read precedes protection |
| Migration | Fresh install, protocol-2 refusal without explicit migration, stopped-state migration, paused legacy writer, every publication interruption and recovery on terminal/macOS paths |
| Roots | Selected, previous, manager, helper, application/current-previous pins, explicit install, preparation, legacy, altered and unknown data |
| Retirement | Interrupt before/after move and during deletion; retry unchanged survivors; refuse changed/new survivors; preserve receipt/tombstone interpretation |
| Process contract | Stdin including Linux dash, arguments, cwd, output, exit status, signals, failed exec and uncertain termination |
| Installation | Relocated complete archives and package fixtures; retain two real compatible published releases and clean-Mac package acceptance as separate release gates |

Use focused installed-manager, application lifecycle, launcher and retirement
checks. Run affected platform checks once the batch settles. Do not repeat a
whole compiler/runtime suite merely because installation scripts changed.

Website impact: no live changes. Release documentation must describe the final
implemented migration and legacy-retention behaviour with alpha.17; this design
does not authorise publication or a stable-installation change.
