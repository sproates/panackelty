# Toolchain installation and upgrades

Status: reviewed command contract for RM#163, 19 December 2026. The
[shared manager foundation](../internals/SHARED_MANAGER_FOUNDATION.md) implements
the first migration/publication batch, pending integration. The
[exact-version batch](../internals/EXACT_TOOLCHAIN_COMMANDS.md) implements
install/use/local-list. [Exact updates and rollback](../internals/TOOLCHAIN_UPDATES_ROLLBACK.md)
are implemented, pending integration. The combined
[protected-entry implementation](../internals/PROTECTED_ENTRY_COORDINATOR.md)
adds migration recovery and reference-aware removal under the agreed
[entry protocol](PROTECTED_TOOLCHAIN_ENTRY.md); discovery remains planned. This extends the
application model in design PR #788 and the implementation in PRs #915–#917.
This document authorises no release,
website publication, system installation or change to a developer checkout.

## User experience

Keep one `panack` command on PATH. A user can obtain another Panackelty version,
select it for ordinary development, or upgrade in one operation. Installed
applications continue using their exact retained runtimes. Users do not need to
find release directories or rewrite shell profiles when changing versions.

Use a `toolchain` namespace so application and language upgrades cannot be
confused:

```sh
panack update my-tool                 # Update an installed application
panack toolchain update               # Upgrade the selected Panackelty toolchain
panack toolchain install 0.1.0-alpha.17
panack toolchain use 0.1.0-alpha.17
panack toolchain list
```

Version examples describe the intended interface, not available release assets.
`install` obtains a version without selecting it; `use` selects an already
installed version without downloading. `update` combines acquisition and selection.
The namespace also gives help and errors an unambiguous subject. Avoid a magic
application name such as `panack update panack` or an overloaded bare `update`.

## Proposed commands

| Command | Behaviour |
| --- | --- |
| `panack toolchain list` | List locally managed versions, selected version, application references and previous selection; no network |
| `panack toolchain list --available [--channel stable\|alpha]` | Query official published releases and show supported versions; do not install or select anything |
| `panack toolchain install VERSION [--offline]` | Acquire and verify exactly VERSION, or verify its existing managed copy; do not change selection |
| `panack toolchain use VERSION` | Select an already installed, verified compatible version for this user; no network |
| `panack toolchain update [VERSION] [--channel stable\|alpha] [--offline]` | Acquire and select an explicit version or resolve a newer release in the selected channel |
| `panack toolchain rollback` | Select the retained previous toolchain and its bundled tools, preserving current user applications |
| `panack toolchain uninstall VERSION` | Remove an unreferenced managed version; refuse selected, previous, application-pinned or leased versions |

`VERSION` and `--channel` are mutually exclusive on update. Version strings must
be exact supported release identifiers; no `latest` alias in an exact-version
slot, ranges, URLs, arbitrary executable paths or package-supplied download hosts.
`panack toolchain --help` explains selection and application pinning.
`panack --version` remains the selected toolchain's version and bytecode protocol.
`panack info NAME` reports the particular application's runtime. Do not add more
PATH executables or per-shell version aliases in this batch.

## Release selection

Without an explicit version/channel, update uses the selected version's channel:
a stable selection follows stable releases; an alpha selection follows alpha
releases and stable successors. Stable excludes prereleases. Alpha includes
stable and alpha releases, ordered by semantic version, not publication date or
lexicographic order. Other prerelease channels are not selected implicitly.
Draft releases and unrecognised version identifiers are excluded.
Available-version listing uses the same default channel when none is supplied.

Resolve the highest release in the requested channel first, then require its
platform artifact and management protocol to be supported. An unsupported newest
release produces a diagnostic naming the requirement and leaves selection intact;
do not silently pretend an older compatible release is the newest. An explicit
version permits a deliberate supported choice. Equal version/digest is a verified
no-op. Different bytes claiming an already retained release/platform identity
are refused and preserved for diagnosis, never overwritten or silently accepted
as an update. Conflicting artifact digests or provenance in refreshed upstream
metadata do not invalidate or replace an intact retained copy; report the conflict
without repinning any application or changing selection. Update never downgrades:
use `install VERSION` then `use VERSION` for an
explicit backwards selection, subject to protocol checks.

`list --available` shows platform/protocol eligibility rather than claiming all
published versions can be selected. Unsupported versions have a reason. The
initial manager/runtime contract starts with the release implementing it; older
alpha.16 archives cannot be assumed compatible merely because they contain a VM.
The official release metadata/archive/checksum path supplies acquisition. Retain
exact release, platform, artifact digest and protocol provenance. Checksums verify
content against the acquired official metadata; they are not an independent
publisher signature or a claim of authenticity beyond that distribution channel.

No background updater, startup network request or automatic channel promotion.
Normal command invocation and `use` remain offline. `update --offline` requires an
explicit VERSION; it cannot resolve “newest” from stale release metadata. Offline
install/update require a verified cached official archive/runtime and matching
provenance. Missing inputs fail without selection. A new local-archive toolchain
import command is outside this initial syntax; the installer retains its explicit
archive/checksum route.

## Default selection and application runtimes

Selection is per user and persists across terminals. It affects ordinary compiler
commands, project/source execution and distribution-owned tools. There is no
implicit directory discovery, `.nvmrc` equivalent, shell-local override or
project-version switching in this batch. Existing manifests still declare their
exact toolchain requirement; a mismatch in ordinary project commands remains an
explicit diagnostic.

An application install/update instead requests its exact declared runtime from
the manager. Acquire that official compatible version if absent, without changing
the user's default. Compilation and bytecode verification use that runtime's
compiler, standard library and bundled-package catalogue. Named invocation uses
the stored revision pin and never downloads or recompiles. Updating the default
cannot rebuild, repin or remove installed user tools.

Application `install/update --offline` propagates through root acquisition,
dependency resolution and exact-runtime preparation. A locally available source
and dependency graph do not permit downloading a missing runtime. Require verified
cached runtime inputs and provenance; otherwise fail without network access,
application-registry changes or default selection changes.

Selecting an older toolchain must still preserve the current user registry and
support its schema, preparation protocol and invocation contracts. Refuse an
incompatible selection before changing anything. Compatibility is explicit
metadata, not inferred from a successful `--version` call or version ordering.

## One activation transaction

Complete the shared-generation design before exposing selection commands. An
installer-owned dispatcher reads one committed per-user generation identifying
selected toolchain, compatible manager, bundled-tool records and current user
application records. One mutation lock serialises installer and application
changes. Acquisition prepares immutable content outside the active generation;
final publication validates against the current state under that lock.

A selection stages its runtime, manager and bundled records, checks ownership,
protocols, registry/core-command collisions, integrity and smoke tests, then
atomically replaces the generation selector. It cannot independently update a
runtime symlink and the application registry. Any legacy `current` symlink is
only a compatibility projection, never a second authority. Before commit, failure
keeps the old selection. After commit, recovery reconciles bookkeeping from the
committed generation. Document filesystem durability limits rather than claiming
power-loss atomicity for unrelated writes.

Reserve `toolchain` as a core command. Preflight existing user commands against
all candidate core and bundled names before selection or migration. A conflict
fails with the application identity and the conflicting name; do not shadow it.
Distribution-owned `http-server` follows default selection. User application
commands and runtime pins survive unchanged.

Retain the previous verified toolchain selection and its bundled identity for
rollback. Rollback creates a new generation using that selection plus the
*current* user application registry. Never restore a stale whole registry and
silently discard applications installed since the upgrade. Recheck collisions,
protocols and integrity; do not download, rebuild or bypass an incompatibility.
A successful selection makes the former default the new previous selection.
Selecting the already active release/platform/artifact identity by any route,
including repeated `use` or exact `update`, is a verified no-op: leave the current
generation and previous selection unchanged. Rollback without a previous selection
reports that fact without mutation. Consecutive successful rollbacks toggle the
two retained selections, always preserving the current user application registry.

## Migration and macOS ownership

Migrate only recognised owned installer/application layouts. Stage the new
versioned ownership records and shared generation, preserve source/digest/runtime
pins, validate all records, then commit once. Keep the old state recoverable until
commit. Migration failure changes neither visible commands nor default runtime.
An old installer must refuse to mutate the new layout. Test that refusal against
the existing installer, not just the new implementation.

Legacy application runs from a dispatcher without leases cannot be assumed idle.
The first migration requires stopping tools and their background work. Preserve
legacy copies conservatively until their retention/ownership can be established;
do not infer that a missing new-format lease makes them safe to remove.
Developer checkouts and unowned/manual installations are not adopted or modified.
Explain how to establish a managed installation through the supported installer.

The macOS package owns its system bootstrap and payloads. Toolchain commands run
as the invoking user, never request sudo or change `/Library`, `/etc/paths.d` or
system receipts. They may install a newer per-user runtime while using the system
bootstrap only if its hand-off protocol supports the resulting generation.
Otherwise stop and explain that a newer signed macOS package is required. Package
upgrades change the default for new users; existing users retain their committed
selection until an explicit user command. Terminal and package routes must reach
the same user generation, without installing a competing PATH command.

## Retention, cleanup and failures

Extend existing invocation leases to core toolchain commands as well as installed
applications. Protect in-progress preparation, active default, previous selection,
application revisions and their runtimes. Shared cleanup retains all those roots.
A retained previous application revision also pins its runtime. Successful
uninstall may remove only an unreferenced owned version; it must obey the same
maintenance gate, stopped-background-work precondition and uncertain-lease refusal
as cleanup. System package payloads and unowned files are outside user cleanup.

An explicit `toolchain install VERSION` creates a user retention root even when
that version is not selected or referenced by an application. Cleanup preserves it
until `toolchain uninstall VERSION` can remove it without violating the other
roots. Installing an already cached or automatically acquired version explicitly
adds this retention intent. Automatically acquired application runtimes and
disposable acquisition caches do not gain an explicit-install root. An update's
new runtime is protected by selection/history; it does not implicitly add a
permanent explicit-install root.

Maintenance commands must not take the ordinary invocation lease that they would
then refuse themselves. The stable dispatcher enters the maintenance gate and
pins its executing dispatcher/manager/runtime identity for the transaction before
handing control to cleanup/uninstall. Keep these maintenance roots outside the
candidate set, and refuse every other active or uncertain lease. Release the gate
and temporary roots only after maintenance exits. An interrupted maintenance
transaction remains conservative; no arbitrary caller-supplied token grants a
lease exemption. Test idle cleanup as well as refusal while another command runs.

Unknown or altered state is preserved with a diagnostic. Reuse the entry-inventory
retirement protocol so interrupted removal can resume without deleting external
changes. No automatic repair, force removal or PID-only stale-lease clearing.
Uncertain leases and interrupted locks remain explicit recovery boundaries until
a separately tested process/boot-identity recovery mechanism is implemented.

Acquisition, unsupported release/platform, protocol incompatibility, unavailable
offline inputs, command conflicts and integrity errors must identify the failed
operation and leave the active generation unchanged. Progress goes to stderr;
ordinary invocation remains quiet. Version discovery is an explicit network
operation, not a side effect of help, list or execution.

## Implementation sequence and acceptance

1. **Shared manager/generation foundation and migration:** unify ownership,
   mutation/maintenance locks, selection and runtime references. Prove legacy
   migration, old-installer refusal and terminal/package coexistence.
2. **Exact-version commands:** install/use/list, exact update, rollback/uninstall,
   preparation protocol and application runtime acquisition. Prove two compatible
   toolchains can coexist, change default and run differently pinned tools.
3. **Release discovery and end-to-end acceptance:** channel update and available
   listing, offline cache/provenance checks, failure recovery and complete guides.

This is a proposed three-PR sequence, not an estimate that each is small. Bundle
adjacent steps if the implementation stays reviewable. Preserve focused checks;
no compiler/VM semantic change or bytecode-version change is intended.

Required acceptance includes stable/alpha selection order, unavailable newest
release, no-op/equivalent identity, changed same-version bytes, unsupported older
archives, offline hit/miss, concurrent app/default changes, collision refusal,
interruption before/after commit, stale projection recovery, running old compiler
and application across upgrade, rollback after installing another application,
all runtime retention roots, interrupted cleanup and clean relocated installation.
Specifically test A → B → `use B` → exact update B → rollback restoring A; absent
history and repeated rollback; changed upstream metadata with intact local bytes;
explicit install B → cleanup → use B; reclamation of an unreferenced automatically
acquired runtime; maintenance preserving its own execution files; and offline
application preparation with source/dependencies present but runtime missing,
then with all verified inputs cached.
Use controlled release fixtures for negative/network cases and actual compatible
release artifacts for final acceptance. If two such published releases do not yet
exist, record that acceptance gate explicitly rather than substitute a fixture
and claim released-version interoperability.

Update repository installation/toolchain/application guides with implementation.
Publish matching website guidance only after alpha.17 release, through RM#163's
existing website handover. Signing/notarisation and clean-Mac package acceptance
remain independent open gates.

## Design review

Independent review supports the namespace and install/use/update distinction.
Corrections make no-op selection preserve rollback history, reject conflicting
same-version provenance, retain explicitly installed versions, separate
maintenance protection from ordinary leases, and propagate application offline
intent into runtime acquisition. Available-list defaults and rollback behaviour
are explicit. These are design decisions and acceptance requirements, not results
from executing an implementation.
Follow-up review found no remaining material design concerns; implementation,
migration and released-version interoperability still need the specified checks.
