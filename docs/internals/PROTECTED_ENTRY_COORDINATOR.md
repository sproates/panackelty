# Protected entry coordinator: implementation progress

The protocol-3 coordinator and native supervisor modes are implemented on the
protected-toolchain-removal development branch. They are **not activated or
installed by the current installer**. Public launchers and managed generations
still use protocol 2; runtime removal remains unavailable. This is the first
implementation portion of the combined
[entry, migration and retirement design](../design/PROTECTED_TOOLCHAIN_ENTRY.md),
not completion of that batch.

`scripts/protected-entry.sh` verifies the owned stable bundle and capability,
then loads its function-only coordinator. The coordinator acquires the launch
gate before reading the generation, validates and pins its runtime, and registers
an execution root before handing off to the stable native supervisor. An exact
runtime request still takes the gate and registers protection. Function arguments
carry the pinned paths; user arguments are never interpolated into shell source.

Maintenance acquires mutation then launch exclusion, refuses every ordinary or
uncertain root, and calls its internal function without creating a self-blocking
lease. The supervisor preserves those locks on interrupted or failed handoff.
Signals and exit statuses 126/127 conservatively retain protected roots/locks;
they are not automatically treated as proof that all helpers stopped. The legacy
supervisor invocation retains its existing behaviour.

Release clears local cleanup ownership before removing the gate name. This
prevents an interrupted old launcher from removing a replacement gate already
acquired by another process. Failure to enumerate roots refuses maintenance;
it cannot be interpreted as an empty store. Malformed selection, capability or
generation integrity prevents runtime execution.

## Focused evidence

`make protected-entry-check` builds only the process adapter and exercises owned
fixture generations and function-only drivers. Deterministic filesystem wrappers
pause before gate acquisition, while selection is protected and after registration.
There are no production test hooks.

The checks cover two selection changes before entry and after registration,
original-generation retention, replacement-gate ownership under interruption,
exact-slot selection, idle maintenance, uncertain roots, failed enumeration,
malformed selector/protocol/digest, failed exec, stdin/arguments/status, legacy
supervisor cleanup, and interrupted maintenance retaining both locks.

The suite passes locally on macOS and in a Linux ARM64 container using `dash`.
The supervisor also passed the focused cases with AddressSanitizer and UBSan.
This is not hosted Ubuntu x86_64 acceptance or a complete installed-toolchain test.
Independent review found the gate-release race and multi-record selector gap;
both are fixed and covered by regressions, with the corrections reviewed.

## Remaining before activation

- Generate/install the actual function-only command drivers and route every public
  entry, including applications, HTTP and source-checkout management.
- Verify complete runtime receipts and ownership/migration journals, not only the
  generation/capability checks exercised by the coordinator fixture.
- Implement protocol-2 migration, old/new barriers and exact recovery replay.
- Integrate application-revision protection and mutations that refresh selection.
- Implement root-aware retirement, interrupted deletion and tombstones.
- Run the combined installed-layout, migration, application and platform acceptance,
  then obtain review of the complete integration before enabling deletion.

The fixture driver deliberately supplies no retirement implementation. It proves
the coordinator's locking and handoff contract, not the remaining reclamation
policy. No stable installation, release or website publication changes here.
