# Protected entry, migration and runtime retirement

The combined protocol-3 implementation is delivered to `next` by
[PR #923](https://github.com/sproates/panackelty/pull/923). New archives include payload-free public launchers,
function-only command/application drivers and runtime-entry capability 1. This
changes installation protocols, not compiler, VM or bytecode semantics.
The [invocation recovery extension](INVOCATION_RECOVERY.md) adds inherited
lifetime locks and explicit archival of abandoned records. Its additive runtime
capability prevents dispatch of older drivers that do not preserve those locks.

The stable `bootstrap-v3` bundle lives outside reclaimable releases. It verifies
its owned files, takes admission and launch exclusion, pins one generation and
registers an execution root before starting runtime code. PATH, `current`, exact
retained runtimes, the HTTP launcher, macOS bootstrap and source-checkout managed
commands enter this route. Ordinary source compilation remains independent.
Application lookup uses the pinned registry; mutations refresh selection only
under mutation exclusion and refuse a pending migration journal.

The native process adapter forwards signals and preserves input and exit status.
Interrupted or failed handoffs retain protection. Maintenance takes mutation and
launch exclusion, refuses every ordinary or uncertain root, and creates no exempt
self lease. It retains both locks if child termination is uncertain. Detached
background work must still be stopped explicitly before cleanup.

## Migration and recovery

Protocol-2 migration requires `--migrate-managed-state`, acknowledging that legacy
tools, installers and background work have stopped. Old mutation/launch barriers
remain permanently occupied after commit. Before commit, a published new entry
bundle can still dispatch the verified protocol-2 generation. Old runtime bytes
remain unmodified, legacy and non-reclaimable.

The journal records the old/new generation, runtime, bundle identity, original
command/current projections and transaction identity. `active` is the only commit
point. Recovery validates the exact journal, bundle, generations, projections and
lock ownership before changing state. Unknown records are preserved on refusal.

Use the same verified archive and installer arguments with
`--recover-managed-state` only after stopping all relevant work. Precommit recovery
archives the uncommitted transaction and retries installation. Postcommit recovery
completes only the matching generation's projections; it never republishes an old
registry or selects a different runtime.

Admission uses an owned regular file and an OS `flock` held through a shell file
descriptor. Closing the final descriptor releases it, including after process
termination. Runtime entry releases admission after taking the launch gate;
recovery holds admission throughout. This is separate from conservative execution
roots and maintenance locks, which must not be cleared from PID/timeout guesses.

Recovery locks are prepared with their ownership marker and published by an atomic
no-replace directory rename (`renamex_np` on macOS, `renameat2` on Linux). Retired
locks move into the journal without losing ownership evidence. The journal moves
to migration history only after lock reconciliation. Installer cleanup never
removes a replacement lock acquired under the old name.

If interruption happens before a migration journal exists, retain the existing
installer's conservative stopped-process/manual inspection procedure. Unknown
execution roots or interrupted maintenance are not cleared by migration recovery.
No command automatically concludes that detached work has stopped.

## Retirement

`panack toolchain uninstall VERSION` removes an eligible exact runtime;
`panack cleanup` also retires unused non-explicit runtimes. Both retain current
and previous selections, the executing manager/helpers, current and previous
application runtime pins, preparation state, legacy and unknown data. Refused
uninstall preserves explicit-install intent.

The package tool verifies the complete receipt and produces entry identities.
An inventory, intent and generation record precede the atomic move into retirement.
Retry accepts only unchanged surviving entries. Original receipts move out of the
live receipt namespace and remain in tombstones. Exact reinstallation verifies
the retired tree and archive identity, then archives the old retirement record;
conflicting bytes cannot reuse that identity.

## Focused evidence and limits

- `make protected-entry-check`: deterministic selection/gate races, pinned roots,
  exact requests, input/arguments/status, signals, failed handoff, conservative
  interruption, OS admission release after a killed owner and atomic lock publish.
- `make manager-check`: installed generations, application publication, migration,
  pre/postcommit faults, unknown-record preservation, recovery interruption and
  already-admitted mutation races around completion.
- `make protected-installation-check`: real installed public paths, source
  independence, retention/explicit intent, uninstall, tombstone reinstallation,
  before/after-move recovery, changed survivors, application inventory failure,
  protocol-2 migration, precommit macOS fallback and legacy retention.
- Existing toolchain, application lifecycle, relocated inventory, installer,
  macOS package and project-stdin checks cover their affected consumers.

The native coordinator passes on local macOS and a Linux ARM64 `dash` container,
including macOS AddressSanitizer/UBSan checks. The package fixture builds and
expands a genuine unsigned macOS package without installing it on this machine.
The `Installed toolchain checks` workflow runs the focused installed suites on
Ubuntu 22.04, Ubuntu 24.04 and macOS 15. Its results are recorded on PR #923.
Signed/notarised clean-Mac installation and interoperability between two published
compatible releases remain release gates. No stable installation or website is changed.

Independent implementation review found and resolved error-propagation,
interrupted recovery, lock ownership, source-routing and legacy-listing gaps.
The final review found no remaining integration blockers after the deterministic
completion-race tests and relocated installation passed.
