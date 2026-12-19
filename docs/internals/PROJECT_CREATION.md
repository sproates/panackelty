# Project creation and bundled HTTP integration

This RM#163 batch connects the installed toolchain to a working author workflow:
create a project, run it, package it, and install its declared tool. An HTTP
starter uses the bundled package without requiring source-layout knowledge.
Delivery takes effect on the validated merge of [PR #926](https://github.com/sproates/panackelty/pull/926) into `next`.

## Implementation

`project_init.panack` owns input validation, templates, bounded bundle copying,
locked graph preparation and publication. It creates a private sibling stage,
writes the manifest/source, optionally copies the HTTP package with bounded
no-follow reads, and checks original/copied tree identities. It prepares the
local-only graph and writes its lock before publishing the directory exclusively.
No shell JSON generation, network acquisition or user-code hook is involved.

A nonempty, linked or invalid destination is refused. Existing empty destinations
are removed with rmdir only after preparation; that operation refuses newly added
contents. Publication refuses any replacement destination. Failure between empty
directory removal and publication can leave that previously empty path absent;
no existing files are removed. Current-directory init is refused by filesystem identity before mutation
(including macOS /tmp and /var aliases)
because replacing its inode would invalidate the caller's working directory.
Initialization is not an atomic snapshot of a concurrently edited bundle; changes
observed by the before/copied/after checks cause refusal.

`bin/panack` dispatches init through the package tool and sets the bundled-package
location from its own installation. Current-directory run selects only
`./panack.json` and reuses the existing descriptor/stdin/signal path. This batch
preserves verify-only run semantics; general dependency editing and automatic
first-run acquisition remain open.

The named HTTP command uses the existing bundled bytecode. It is not inserted into
the mutable user application registry: its identity and lifetime follow the pinned
runtime generation. List/info expose distribution ownership, user application
names already reserve `http-server`, and application lifecycle commands refuse it.
Managed entry supplies the existing runtime-use protection; old standalone launchers
continue to work. No compiler, VM, bytecode or bootstrap change is needed.

## Evidence and remaining limits

The five project-creation integration groups cover create/run/pack/install,
invalid input and destination preservation, current-directory refusal, exact argv
and lock preservation, a moved HTTP project serving a real request, and bundled
server discovery/ownership and a real file response. They also run through a
relocated installation. Protected installation tests cover named HTTP dispatch,
ownership and creation/run through the selected managed runtime. Existing stdin
regressions exercise file, pipe, EOF, closed-descriptor and failure paths.

Independent review found that replacing an empty current working directory broke
the caller shell. The implementation now refuses that case before mutation and
retains same-shell regressions for direct and macOS alias paths. Follow-up review
found no residual blockers. Package-tool build/check, source and relocated
creation suites, protected installation, stdin and existing application-install
regressions pass. Coverage inventory/policy, workflow syntax/routing/layout and
documentation checks pass. Hosted Ubuntu/macOS acceptance remains the integration gate.

The repository guide describes the runnable workflows. Website publication waits
for alpha.17. General `deps add`, automatic run preparation modes, application
repair/rollback, interrupted-use recovery, offline archive-root caching and the
remaining release gates are not completed by this batch.
