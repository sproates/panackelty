# RM#163: Install and run usability

[Roadmap](../../../ROADMAP.md#rm-163) · [Roadmap index](../README.md)

Status: **In progress for alpha.17**, by owner decision on 28 November 2026.
Implementation started on 19 December 2026. No separate GitHub issue is allocated.

The installer/toolchain stack (PRs #915–#921 and #923) is integrated into
`next`. It includes automatic PATH setup, macOS package construction, archive
application installation and named dispatch, updates/cleanup, exact toolchain
commands, shared generations, protected launchers, migration recovery and runtime
retirement. Hosted Ubuntu/macOS checks passed on PR #923's final revision.

The integrated [runtime acquisition and discovery batch](../../internals/RUNTIME_ACQUISITION_DISCOVERY.md)
adds automatic preparation of an application's exact official runtime without
changing the default, available-release listing and stable/alpha channel updates.
Focused local validation and independent review are complete with findings
addressed; [PR #924](https://github.com/sproates/panackelty/pull/924) is merged with hosted checks passed. This does not
complete the consumer journey or publish a release.

The integrated [application publishing batch](../../internals/APPLICATION_PUBLISHING.md)
adds pack, explicit asset selection, directory/Git source snapshots and updates,
and offline Git reuse by full commit. [PR #925](https://github.com/sproates/panackelty/pull/925) is merged with hosted checks passed.

The integrated [project creation batch](../../internals/PROJECT_CREATION.md) adds
init, a self-contained HTTP starter, current-directory run and distribution-owned
HTTP dispatch. [PR #926](https://github.com/sproates/panackelty/pull/926) is merged
with hosted checks passed.

The integrated [dependency preparation batch](../../internals/PROJECT_PREPARATION.md)
adds dependency editing, automatic first-run preparation and locked/offline/frozen
run modes, with preservation of existing pins and interrupted-change recovery.
PR #927 is merged with hosted checks passed.

The integrated [application recovery batch](../../internals/APPLICATION_RECOVERY.md)
adds exact offline repair, complete-command rollback, independent recovery copies
and safe retention of damaged originals. PR #928 is merged with hosted checks passed.

The integrated [invocation recovery batch](../../internals/INVOCATION_RECOVERY.md)
adds inherited lifetime locks and `panack toolchain recover`, which archives
verified abandoned records without changing installed applications or selection.
PR #929 is merged with hosted checks passed. Older unmarked records and interrupted
mutation/maintenance locks remain explicit conservative recovery boundaries.

The integrated [offline HTTPS batch](../../internals/APPLICATION_OFFLINE_HTTPS.md)
adds exact URL/digest reuse from verified retained revisions, including restored
dependencies and recovery-copy fallback. PR #930 is merged with hosted checks passed.

The owner-approved model keeps one `panack` command on PATH. This batch completes
the remaining planned functional source-acquisition gap. Distribution-owned
HTTP registration, project creation, dependency editing
and automatic project-run preparation are integrated. Signing/notarisation, clean-Mac graphical
acceptance and published-version interoperability remain separate release gates.
The [reviewed original design](../../design/INSTALL_CREATE_RUN.md) and
[scope decision](next-release--agreed-scope-2026-10-06.md#alpha17-purpose-and-scope-18-december-2026)
are preserved by the [planning reconciliation](alpha17-planning-reconciliation.md).

The integrated [joined acceptance batch](../../internals/INSTALL_RUN_ACCEPTANCE.md)
records fresh-home author/recipient execution and bounded timing/storage evidence.
PR #931 is merged; the functional journey passed on Ubuntu 22.04/24.04 and macOS 15.

The current [managed-launch batch](../../internals/MANAGED_LAUNCH_PERFORMANCE.md)
reduces permission-probe process launches while preserving validation. Its bounded
measurements support this change. On 21 December the owner accepted the remaining
startup cost as an alpha.17 limitation, following the recorded assessment.
Further optimisation is deferred. Signing provisioning and a clean-Mac rehearsal
have also passed. On 22 December the published alpha.17 package passed graphical
installation, automatic command discovery, two-user lifecycle and reboot checks
on the rehearsal VM after clearing its application state. Public acquisition and
installer-default promotion also passed. Managed cross-version update/rollback
awaits a second compatible published version. Website PR #92 was published on
22 December; deployment and live verification passed in run 51165259056.
The [release acceptance record](../../releases/ALPHA17_RELEASE_ACCEPTANCE.md)
preserves the exact artifact identity and test limits.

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
rewrite. GI#147: Homebrew installation remains in [Future alpha releases](next-release--agreed-scope-2026-10-06.md#future-alpha-releases), without an individual release allocation. Respect
existing installation ownership and explain conflicts rather than replacing an
unrelated installation silently.

This is independently tracked from RM#162: Real-program fixes so it remains visible
in alpha.17. Reuse relevant work from RM#44: Package management rather than repeat
it. Effort is not yet estimated; the design should identify the smallest complete
journey and its implementation dependencies before setting delivery slices.

Application installation adds one-time compilation and bounded integrity I/O on
invocation. The compiler and VM are unchanged; startup performance at large
application sizes has not been accepted. Release acceptance remains open. Offline
HTTPS reuse adds bounded copy/verification I/O without a separate archive cache.
Application recovery retains one additional
bounded full copy of each application revision;
large-installation storage and startup costs remain explicit acceptance limits.
See the acceptance record for concrete tests and limits.

Website follow-up: after alpha.17 is released, the website maintainer must update
installation, toolchain/package guidance and the HTTP playbook to use verified
install and named-run commands. Cover archive, directory and Git sources, pack/file selection, publisher-owned
manifests/locks, exact runtime requirements, discovery and lifecycle limits.
Explain shared-manager migration and interruption recovery when alpha.17 ships;
keep the permanent legacy lock barriers distinct from active-operation locks.
Document exact install/use/list, local versus official provenance and offline
requirements from the toolchain guide at the same release gate.
Include exact update, rollback and its postcommit recovery instructions.
Distinguish application repair/rollback from toolchain rollback. Explain exact
offline recovery, storage cost, legacy limits and preserved quarantined files.
Document `toolchain recover`, inherited-lifetime checks, archived invocation
records, stopped-background-work requirements and conservative older-bootstrap
and unmarked-record limits. Keep invocation recovery distinct from installer
migration recovery and file repair.
Include project creation and named HTTP invocation from the [project guide](../../guides/PROJECTS.md).
Include dependency source options, run modes and interrupted-change recovery from
that guide when alpha.17 ships.
Use the [repository application guide](../../guides/APPLICATIONS.md) as the source.
Include pinned offline HTTPS install/update examples, exact URL matching,
dependency/runtime prerequisites and cleanup retention limits. This batch prepares
repository documentation; it changes no live website content.
