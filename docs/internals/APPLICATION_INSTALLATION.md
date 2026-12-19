# Application installation and named dispatch

Integrated into `next` through PR #923 on 19 December 2026. This record preserves
the original batch boundaries; subsequent runtime acquisition and discovery are
described in [the current delivery record](RUNTIME_ACQUISITION_DISCOVERY.md).


The subsequent [lifecycle batch](APPLICATION_LIFECYCLE.md) adds explicit updates,
use leases and resumable cleanup. This first-slice record preserves the original
acceptance evidence; the lifecycle record owns current retention rules.

RM#163's first application slice installs local/HTTPS source archives and runs
their declared commands through `panack NAME`. It builds on installer foundation
PR #915. This is an intermediate implementation; it does
not complete the install/create/run programme or publish alpha.17.

## Ownership and execution

`src/packages/application_metadata.panack` owns command names and descriptions.
`applications.panack` uses existing archive extraction, locked graph resolution,
cache verification and compiler descriptors. It confines all local dependencies
to the acquired application root, preserves the publisher's lock and rejects
applications used as library dependencies. The compiler, VM and bootstrap seed
are unchanged.

`scripts/applications.sh` owns process execution, permissions, private revision
directories, a mutation lock and atomic registry replacement. `bin/panack`
selects the source or installed adapter. Reserved core commands retain their
existing routes. Application arguments pass directly to the saved-bytecode VM.

Each revision contains the source/assets, verified dependencies, compiled command
artifacts, metadata and a copy of the selected VM. Before invocation, the package
tool verifies the complete revision's tree digest. The existing bounded scanner
rejects links and special files and limits the tree to 16,384 entries and 256 MiB.
Publication requires all commands to compile and pass bytecode verification.
There are no author hooks and no application execution during installation.

Compilation is paid at installation. Invocation still performs bounded integrity
I/O proportional to the retained revision; this slice makes no startup-time or
large-application performance claim. The copied VM uses the supported platform's
system libraries. This is retention of a same-version runtime, not a general
cross-platform runtime acquisition mechanism.

## Publication and lifetime

The owned per-user store is `~/.local/share/panackelty/applications-v1`, separate
from the installer's existing runtime directory so legacy runtime removal does
not delete applications. An ownership marker, private directory permissions and
ancestor checks protect manager state. The registry has a 1 MiB limit, enforced
both when read and before a replacement is published.

Install and uninstall serialise through a directory lock. A second mutation fails
clearly rather than proceeding against changing state. Existing commands remain
available while another application is prepared. Publication replaces one
registry file after validation, making every command in an application visible
together. An uncertain rename outcome retains the prepared revision.

Uninstall changes visibility only and removes all names for the selected
application. Immutable revisions remain, including after interrupted publication,
so an in-flight invocation never loses its runtime or files. A damaged revision
can still be unregistered. Cleanup, running-use leases and a shared generation
model with the installer remain later work. Do not infer cleanup safety merely
from an absent registry entry. An interrupted mutation can leave `.lock`; recovery
must establish that its owner has stopped before removing that lock.

Optional application discovery cannot make core help unusable. A damaged store
is reported while core usage still succeeds. The manager's private `umask` is
restored to the caller's value immediately before application execution.

## Acceptance, 19 December 2026

Focused checks passed on macOS arm64 using the existing v10 compiler seed:

- Manifest probe: 55 assertions, including optional metadata and reserved names.
- `tests/application_install.sh`: eight groups covering multi-command archives,
  argv/stdio/cwd/environment/exit status/umask, idempotence, collisions, invalid
  manifests/runtime/digests, lock preservation, contained dependencies, compile
  and publication failures, overlapping mutations, missing final newline,
  registry-size limits, runtime/asset/bytecode corruption, and execution across
  uninstall.
- `tests/application_https.sh`: local TLS fixture, redirect acquisition,
  downgrade rejection, checksum rejection and invocation after server shutdown.
- `tests/application_installed.sh`: actual Makefile installation inventory,
  relocated toolchain in a spaced path, isolated runtime selection, installation,
  execution after moving author sources and removal.
- Existing `tests/package_dependencies.sh`: six groups of dependency acquisition,
  locking, offline restoration, tampering and relocation regressions.

Independent review found three material issues: candidate registry size was not
checked, the manager's umask leaked into application execution, and optional
discovery could fail core help. All are fixed with regression tests. A minor
missing-final-newline listing issue is also fixed and covered. The follow-up
review found no remaining material blocker. This is focused acceptance, not a
claim that the whole compiler/VM suite or Linux acceptance ran.

## Remaining delivery

Root Git sources, local-directory installation, `pack`, other-runtime acquisition,
update/repair/rollback/cleanup and the shared installer/application generation
model remain open. Distribution-owned HTTP registration and project creation are
also later work. The installer foundation still needs signing/notarisation and
clean-Mac graphical acceptance. Website guidance follows alpha.17 publication;
the [repository guide](../guides/APPLICATIONS.md) supplies the current contract.
