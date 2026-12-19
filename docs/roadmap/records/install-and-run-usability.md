# RM#163: Install and run usability

[Roadmap](../../../ROADMAP.md#rm-163) · [Roadmap index](../README.md)

Status: **In design for alpha.17**, selected by the owner on 18 December 2026.
Implementation has not started. No separate GitHub issue is allocated.

The [install, create and run design](https://github.com/sproates/panackelty/blob/docs/alpha17-ergonomics-status/docs/design/INSTALL_CREATE_RUN.md) defines
the revised application-distribution model: one `panack` command on PATH,
consented shell integration, independently published tools, named invocation,
matching runtimes and managed updates/removal. Project creation supports authors;
it is not a prerequisite for using a tool.
Independent review and its addressed findings are recorded there. This builds on
the 28 November scope below, rather than reopening accepted language work.

The release purpose is [useful tools that are easy to develop, install and
run](next-release--agreed-scope-2026-10-06.md#alpha17-purpose-and-scope-18-december-2026).
Owner correction, 19 December: the primary journeys are serving a user folder
through the preinstalled HTTP tool and installing/running an independent author's
crawler. Creating a service is the supporting author journey. The earlier
project-setup-only proposal missed the application-distribution requirement.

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

- **Install Panackelty:** leave one `panack` command discoverable in fresh supported
  shells, offering PATH configuration during installation. No per-tool binaries
  on PATH, manually created symlinks or required knowledge of internal directories.
  Include a signed and notarised macOS arm64 `.pkg` alongside the terminal
  installer, delivering RM#120 / GI#255 within this programme. Both routes use
  the same per-user application manager; graphical installation handles system
  command discovery without manual PATH edits. Signing and clean-Mac acceptance
  remain explicit delivery prerequisites.
- **Create:** initialise a project and declare/add dependencies through supported
  tooling, without requiring a handwritten manifest or manual copying of bundled
  packages. Panack can locate the HTTP package shipped with its installation.
- **Install and run tools:** an independent author declares commands/dependencies
  and publishes a complete archive or repository. Users install through `panack`
  and invoke `panack NAME`; they do not create manifests, copy libraries or navigate
  application source. The bundled HTTP server uses the same application model.
- **Manage tools:** preserve exact dependency/runtime selections, provide explicit
  updates/removal, reject command collisions and retain a working installation
  after failed updates. Normal invocation never acquires or updates dependencies.
- **Preserve correctness:** keep explicit dependency records, reproducible locks
  and integrity checks. Existing locked versions are respected; preparing a run
  must not silently update them. Define first-run lock creation, restoration,
  offline behaviour and user-visible execution/trust boundaries in the design.
- **Explain failures:** installation, missing dependency, network, incompatible
  version and lock/integrity failures explain what happened and how to proceed.
- **Prove the journey:** from a clean supported machine, establish `panack` on
  PATH, serve the user's folder through the preinstalled tool and install/invoke
  an independently published crawler without consumer-written manifests. Also
  prove author creation/package/local-install and explicit update, repair, rollback,
  offline and failure behaviour.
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
it. The revised design provisionally estimates a large implementation in 4–6
substantial batches, with runtime-protocol and lifecycle dependencies stated.
This supersedes the smaller project-setup-only estimate.

This design changes no executable behaviour. Application installation/dispatch and
PATH integration are proposed, not delivered. Existing project execution remains
supported; the author workflow also proposes convenient preparation while preserving
explicit locks and verify-only paths.
Website changes are required when the workflow is implemented and reviewed;
this decision does not itself change or publish website content.
