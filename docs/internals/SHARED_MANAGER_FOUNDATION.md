# Shared installation manager

Integrated into `next` through PR #923 on 19 December 2026. This record preserves
the original batch boundaries; subsequent runtime acquisition and discovery are
described in [the current delivery record](RUNTIME_ACQUISITION_DISCOVERY.md).


The subsequent [exact-version command batch](EXACT_TOOLCHAIN_COMMANDS.md) adds
install/use/list and runtime receipts. The boundaries below describe the original
foundation batch; later records cover runtime reclamation and the remaining commands.

This first implementation batch for RM#163 gives the installer, application
manager and command dispatcher one committed view of the user's installation.
Integration is complete. It does not yet implement the proposed `panack toolchain`
commands, release discovery, runtime removal or user-facing rollback.

## One committed selection

Under `~/.local/opt/panackelty-installer`, `active` names an immutable directory
in `generations/`. Its protocol-2 records contain the default runtime, compatible
manager runtime, previous runtime, bundled-tool policy (`runtime`), application
registry and integrity digest. Records are bounded data, never sourced as shell
code. Ownership, permissions, names and integrity are checked before dispatch.

The installer and application adapter hold `.manager-lock` while publishing.
Every record write and digest operation must succeed before an atomic rename of
`active`, the single commit point. Application changes copy the selected runtime
and previous selection into the new generation. Runtime changes copy the current
application registry without changing application pins. Selecting the same
runtime identity preserves both the generation and previous selection.
Conflicting archive bytes for a retained release identity are refused before
publishing a destination. `current` is a compatibility projection, not authority.

The command on PATH points to `bootstrap/dispatcher`. The bootstrap reader and
its receipts publish together as one staged directory; this stable protocol-2
reader loads the selected runtime's versioned dispatcher and manager. Compatible
manager changes therefore travel with a runtime. Replacing the bootstrap protocol
itself needs a future explicit migration. The macOS package uses protocol 2 and
reads the same per-user selection.

## Migration and recovery

The first migration from installer/application ownership v1 requires
`--migrate-managed-state`: the operator must stop legacy tools and installers
first. Existing application revisions and their recorded pins are verified and
preserved. Reserved-command collisions are diagnosed before commit. `toolchain`
is reserved now, but its commands report that they are not implemented.

Both old `.lock` directories become permanent migration barriers. They prevent
an old installer or application mutation paused after its ownership check from
resuming against the migrated installation. Never remove those barriers as part
of ordinary recovery. New mutations use `.manager-lock`; invocation registration
and maintenance coordinate through the application's `.use-lock`.

Before commit, failure leaves the old selection authoritative and restores the
command link. After commit, failure retains the new authoritative generation and
reports incomplete completion. Once the installer process has stopped, remove
only the reported `.manager-lock` and `.use-lock` directories, then rerun the
installer. The permanent `.lock` barriers must remain. A retry completes ownership
markers and projections without replacing the committed generation.

Core commands acquire supervised use leases, as installed applications already
do. Application dispatch refreshes its registry under the lease-registration gate
so uninstall and cleanup cannot leave it using a stale, deleted revision. Existing
core runs can finish on their original runtime while a new default is selected.

## Retention and limits

This batch retains all runtime copies and generation directories. Runtime
reclamation must cover the bootstrap-to-dispatch handoff before it is enabled.
Historical generation records are audit evidence, not whole-state rollback roots;
explicit application cleanup may remove revisions absent from the current roots.
Managed whole-installation removal is refused until reference-aware removal exists.
The bundled policy record does not register the HTTP tool yet.

The next batch implements exact-version acquisition, selection and listing on
this foundation, followed by discovery, rollback/removal and supported-platform
acceptance. No published release or stable local installation changes here.

## Focused evidence

`make manager-check` exercises the real installed layout in temporary homes:
first installation, idempotence, conflicting identity refusal and retry, shared
application publication, migration, stale-reader ordering, running-core upgrades,
versioned manager dispatch, macOS bootstrap selection and failure recovery.
Injected failures cover record writes, selector rename, bootstrap copying and
postcommit ownership completion. A paused legacy installer tests the permanent
migration barrier against the actual former implementation.

`tests/fixtures/installer_v1.sh` preserves `scripts/install.sh` from commit
`775a0a6f` for that compatibility boundary; it is not a second maintained installer.
The upgrade fixture changes local version metadata to distinguish selections.
It proves dispatch and retention, not interoperability between two published
releases. Package tests use an unsigned package and sandboxed installation scripts;
signed/notarised distribution and clean-Mac graphical acceptance remain open.

The existing installer, application install/lifecycle and relocated inventory
checks cover the affected consumers. Compiler, VM and language semantics are
unchanged, so a whole-project compiler suite adds no relevant acceptance here.
