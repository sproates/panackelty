# Interrupted invocation recovery

This RM#163 batch adds `panack toolchain recover` to protected installations.
It takes effect on validated integration into `next`. It does not publish
alpha.17, replace a stable installation or change compiler/VM semantics.

## What recovery establishes

A protected invocation registers a versioned record and holds an exclusive
operating-system lock on its `supervisor` file before releasing the launch gate.
Descriptor 9 is inherited by the native supervisor, its child and ordinary
fork/exec descendants. The record contains a diagnostic PID and, for outer
runtime invocations, the selected runtime/generation. Neither a PID nor an age
is used as proof that work has stopped.
Project stdin uses descriptor 7. Nested application leases preserve the outer
runtime lifetime on descriptor 6 while descriptor 9 carries the inner lease.
Normal record removal holds its independent lock through unlink and directory
removal; explicit recovery cannot archive a concurrently emptied record.

If a supervisor is killed, a surviving child still holds the lock. Even after a
normal child exit, the supervisor closes its own reference and probes through an
independent open before removing the record. A background descendant that still
holds the inherited description keeps the record protected. The code never
explicitly unlocks a shared description: that would also unlock descendants.
Once every holder exits, the kernel releases the lock. A reboot has the same
effect without a separate boot-ID or PID-reuse algorithm.

Arbitrary programs can deliberately close inherited descriptors, for example
when daemonising. The existing requirement to stop tools and their detached
background work still applies. This is lifecycle bookkeeping, not a sandbox or
proof that every possible descendant has stopped.

## Admission and retained evidence

Recovery executes in the stable bootstrap, outside reclaimable runtimes. It
holds the existing descriptor-8 admission lock throughout, creates no self lease
and no persistent launch gate, and refuses existing launch, mutation or migration
barriers. An entry that already passed admission must finish registration under
its launch gate before recovery can inspect roots. New entry cannot cross
admission during the inspection. Nested application registration remains covered
by its live outer invocation and the launch gate.

The native adapter accepts only owned, non-symlink directories with a bounded
`use.*` name, one ordinary single-link `supervisor` file and the complete known
record format. It validates directory/file identities, permissions and contents,
and acquires each record's lock through a separate open. It preflights all
records before moving any. A live holder, unknown/legacy record, extra file,
symlink, archive collision or validation error causes refusal. Enumeration is
bounded to 4,096 records; OS descriptor limits can cause an earlier safe refusal.

Each abandoned record is atomically renamed, without replacement, into the owned
`recovered-invocations` directory. Its complete evidence is retained. A killed
recovery may have archived some records, but cannot expose a partially deleted
record: retry handles the remainder. Admission is released when its final OS
descriptor closes, including after recovery is killed. Recovery does not change
the selected generation, application registry or retained application/runtime
files. Normal cleanup is a separate command.

## Compatibility and explicit limits

The recovery-capable stable bundle is installed by new installations and protected
migration. Previously installed development `bootstrap-v3` bundles remain
immutable; selecting a newer runtime does not replace them or retroactively add
lifetime evidence. Their runtime command reports that the bootstrap lacks recovery
support. No released protocol-3 interoperability is claimed by this batch.
The additive runtime `invocation-lifetime` capability, version 1, promises this
descriptor discipline. New protected entry and runtime selection require it;
runtime-entry remains 1 so old conservative bootstraps can still execute new
payloads. Application drivers probe the immutable bootstrap's native capability
and retain conservative unmarked leases when that bootstrap lacks support.

Unmarked legacy records, partial records, standalone source-checkout application
leases and interrupted mutation/maintenance/migration locks remain conservative
manual or transaction-specific recovery boundaries. They are never cleared by
PID-only inference or a force option. The installer retains its separate
`--recover-managed-state` migration procedure. Unknown state must be inspected;
rebooting does not make an unmarked record verifiable.

## Focused acceptance

Protected-entry tests cover ordinary arguments/stdio/status, concurrent selection
and maintenance exclusion, killed supervisors with live orphan children, normal
exit with inherited background work, recovery after final holder exit, repeated
recovery, legacy records, extra files, symlinks and unknown lock barriers.
Installed acceptance exercises both a core source invocation and a named installed
application, plus project `run`, proving live-child refusal, recovery after exit, unchanged generation
and successful subsequent cleanup.

A native test wraps the platform rename in its own translation unit and terminates
a recovery immediately after the first successful retirement. Retry preserves both
complete records. It also tests empty retry and archive collision, under normal
and address/undefined-behaviour sanitizers. A competing recovery at the normal
unlink boundary must refuse rather than archive incomplete contents. Project
stdin tests verify the inherited lock descriptor through preparation and compiler
children with each supported local shell. There are no production fault hooks.
Managed-generation and migration checks cover the affected launch consumers;
legacy invocation tests retain their existing signal/uncertainty contract.
A frozen pre-recovery native supervisor and entry library, taken from PR #928's
merge commit, also exercise new application drivers under an actual older
bootstrap: invocation works with conservative unmarked records and explicit
recovery reports the unsupported capability.

Focused macOS arm64 checks passed, including the native sanitizer cases,
installed and relocated journeys, toolchain/manager/migration tests, legacy
lifecycle regression, stdin preservation and documentation/layout checks.
Review findings corrected a normal-cleanup race, a project stdin descriptor
collision and missing old-runtime capability enforcement. Regression tests cover
each finding; follow-up review found no remaining blocker.

These are focused local checks. Hosted Ubuntu/macOS checks remain the integration
gate, and signed installers, clean-machine acceptance and interoperability between
published releases remain release gates. Website guidance waits for alpha.17.
