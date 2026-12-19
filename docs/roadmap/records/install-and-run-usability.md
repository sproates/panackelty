# RM#163: Install and run usability

[Roadmap](../../../ROADMAP.md#rm-163) · [Roadmap index](../README.md)

Status: **In progress for alpha.17**, by owner decision on 28 November 2026.
Implementation started on 19 December 2026. No separate GitHub issue is allocated.

The [toolchain installation and upgrade proposal](../../design/TOOLCHAIN_INSTALL_UPGRADES.md)
defines a separate `panack toolchain` namespace for runtime acquisition and default
selection, preserving installed application pins. It is a design proposal;
the [exact-version batch](../../internals/EXACT_TOOLCHAIN_COMMANDS.md) implements
install/use/local-list, with receipts and offline verification, pending integration.
[Exact updates and rollback](../../internals/TOOLCHAIN_UPDATES_ROLLBACK.md) are
implemented in the next batch, pending integration. Discovery, removal and
application-driven other-runtime acquisition remain. Removal depends on the
[protected-entry requirements](../../design/TOOLCHAIN_REMOVAL_HANDOFF.md) and the
[explicit entry/migration protocol](../../design/PROTECTED_TOOLCHAIN_ENTRY.md).
The latter is design work, not implemented removal or a new bytecode version. The
[shared manager foundation](../../internals/SHARED_MANAGER_FOUNDATION.md) now
implements generation publication and migration, core use leases and versioned
manager dispatch. Focused review is complete with findings addressed; integration
is pending. Runtime reclamation remains follow-on work.

The owner-approved application model uses one `panack` command for installed tools.
The [installer foundation](../../internals/INSTALLER_FOUNDATION.md) adds automatic
Bash/zsh PATH setup and macOS arm64 package construction/bootstrap, incorporating
RM#120 / GI#255. The [application batch](../../internals/APPLICATION_INSTALLATION.md)
adds local/HTTPS archive installation, publisher locks, compile-once commands,
retained runtimes, list/info/uninstall and named dispatch. Focused review and
validation are complete pending integration. This still leaves the complete
consumer journey and remaining lifecycle work. The
[lifecycle batch](../../internals/APPLICATION_LIFECYCLE.md) implements explicit
archive updates and resumable cleanup with supervised invocation leases;
review findings are addressed and focused acceptance passes. Signing,
notarisation and clean-Mac graphical acceptance remain open. The design and wider
scope correction are recorded in PRs #788 and #787; this slice does not complete
the programme or publish a release.

## Problem and intended outcome

Preparing the HTTP status-endpoint walkthrough exposed avoidable setup work:
readers need to locate the installation directory, copy its bundled HTTP package,
write a manifest and explicitly generate a lock before running the program.
Alpha.16 already includes the required compiler, standard library and HTTP package.
A source checkout is not required, but the current tutorial still exposes too much
installation and package-management machinery.

Make installation, project creation and running someone else's program coherent
user workflows. Design the end-to-end experience first, then implement it; this is
an implementation commitment, not only a usability assessment.

## Agreed scope and acceptance

- **Install:** a supported installation leaves the user able to invoke Panack,
  with clear version and command-discovery guidance. Ordinary use does not require
  knowing the toolchain's internal directory layout.
- **Create:** initialise a project and declare/add dependencies through supported
  tooling, without requiring a handwritten manifest or manual copying of bundled
  packages. Panack can locate the HTTP package shipped with its installation.
- **Run:** provide one normal command that prepares declared dependencies and runs
  an acquired third-party program. Cover acquisition and the transition into this
  command in the documented journey; do not assume a compiler source checkout.
- **Preserve correctness:** keep explicit dependency records, reproducible locks
  and integrity checks. Existing locked versions are respected; preparing a run
  must not silently update them. Define first-run lock creation, restoration,
  offline behaviour and user-visible execution/trust boundaries in the design.
- **Explain failures:** installation, missing dependency, network, incompatible
  version and lock/integrity failures explain what happened and how to proceed.
- **Prove the journey:** from a clean supported machine, install the release,
  create and run the HTTP status service with decimal uptime and shared request
  count. Also run an existing third-party project from a fresh directory, repeat
  it with its lock, and verify the documented offline and failure behaviour.
- **Document:** update installation, package and run guidance and the HTTP
  walkthrough to match the verified commands. Record the actual steps required.

Agree concrete commands and acceptance transcripts before implementation. The
outcome is fewer necessary manual steps; no arbitrary step count or invented CLI
syntax is imposed by this scope record.

## Boundaries and delivery

Build on the existing installer and package manager. This does not automatically
add a package registry, a sandbox, new platforms, Homebrew or a package-manager
rewrite. GI#147: Homebrew installation retains its alpha.18 allocation. Respect
existing installation ownership and explain conflicts rather than replacing an
unrelated installation silently.

This is independently tracked from RM#162: Real-program fixes so it remains visible
in alpha.17. Reuse relevant work from RM#44: Package management rather than repeat
it. Effort is not yet estimated; the design should identify the smallest complete
journey and its implementation dependencies before setting delivery slices.

Application installation adds one-time compilation and bounded integrity I/O on
invocation. The compiler and VM are unchanged; startup performance at large
application sizes has not been accepted. Remaining batches cover additional root
sources, pack, other-runtime acquisition, repair/rollback, uncertain-lease recovery,
offline HTTPS root caching, distribution-owned HTTP registration and
project creation. See the acceptance record for concrete tests and limits.

Website follow-up: after alpha.17 is released, the website maintainer must update
installation, toolchain/package guidance and the HTTP playbook to use verified
install and named-run commands. Cover supported archive sources, publisher-owned
manifests/locks, exact runtime requirements, discovery and lifecycle limits.
Explain shared-manager migration and interruption recovery when alpha.17 ships;
keep the permanent legacy lock barriers distinct from active-operation locks.
Document exact install/use/list, local versus official provenance and offline
requirements from the toolchain guide at the same release gate.
Include exact update, rollback and its postcommit recovery instructions.
Use the [repository application guide](../../guides/APPLICATIONS.md) as the source.
This batch prepares repository documentation; it changes no live website content.
