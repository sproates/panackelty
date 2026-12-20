# Install Panackelty, install tools, run tools

<!-- reconciliation-note:start -->
> **Historical reviewed design, preserved 20 December 2026 from PR #788 at
> `0a3d50bb6d332705ed01d0ba7e6335263c1bd757`.** The original proposal and review history below
> are retained. Functional installation and application delivery are integrated
> through PR #931; the original gap list and batch estimate are no longer current.
> Use [the complete user journey](../guides/SHARE_A_TOOL.md),
> [application commands](../guides/APPLICATIONS.md) and
> [toolchain commands](../guides/TOOLCHAIN.md) for implemented behaviour.
> The [reconciliation map](../roadmap/records/alpha17-planning-reconciliation.md)
> records subsequent decisions. Startup acceptance, signed package delivery,
> clean-Mac and published-version acceptance remain in the
> [release checklist](../releases/ALPHA17_RELEASE_READINESS.md).
<!-- reconciliation-note:end -->


Design for [RM#163: Install and run usability](../roadmap/records/install-and-run-usability.md),
revised 19 December 2026 following the owner's correction. These are proposed
commands and contracts, not implemented features. This revision supersedes the
18 December design's emphasis on project creation and manually acquired projects.

## The experience we are designing

**Put one command on PATH: `panack`. Install and launch applications through it.**

Someone serving a folder should not navigate a release archive, locate an example's
manifest, copy dependencies or initialise a project. Someone distributing their
own Panackelty program must be able to give equally simple instructions without
having their code bundled into Panackelty itself.

Proposed everyday use:

```sh
panack http-server --root .
panack install https://tools.example.org/catalogue-crawler-1.2.0.tar.gz
panack catalogue-crawler --jsonl https://shop.example/catalogue
```

The addresses above illustrate an independent publisher; they are not existing
releases. The HTTP server comes preinstalled. An unrelated author's crawler is
installed by the second command. Neither requires another executable on PATH.
The current working directory remains the user's working directory, so `.` refers
to their files, not the tool's installation. Every argument after the tool name
belongs to that tool, including `--help`, `--offline` and `--version`.

Separate the two audiences:

- **Tool users:** install Panackelty, install a tool, invoke its name. They never
  author a manifest, edit dependency paths or create an application lock.
- **Tool authors:** create a project, declare commands and dependencies, develop
  it, and publish a complete package or repository. Project tooling supports this
  workflow; it is not a prerequisite for using someone else's program.

The first-party HTTP tool exercises the same application metadata, installation
record and dispatch protocol as independent tools. Preinstallation is a delivery
choice, not a special route unavailable to other authors.

## Existing foundations and actual gaps

Inspected at core `5d82962adc148881367fad5a4d02b1a160eef418`:

| Already present | Remaining work |
| --- | --- |
| `scripts/install.sh`: verified per-user install, owned command link, retained versions and staged activation | Make PATH integration part of installation; currently it prints instructions and leaves shell setup to the user |
| `bin/panack`: distribution discovery, compiler/package-tool dispatch and process handling | Named installed-tool dispatch and application management |
| `src/packages/`: local, archive and HTTPS Git acquisition, locks, restore and diagnostics | Root application acquisition, command metadata, packaging and user-level tool storage |
| `Makefile`: installed HTTP/static HTTP/HTML libraries, HTTP executable and examples | Preinstalled application records; installed crawl library; portable bundle identities |
| HTTP State and catalogue crawler applications | Author-ready distributable examples without compiler-checkout-relative paths |

Keep existing archive limits, verified transport, dependency integrity, compiler
containment and runtime verification. This is not a registry, sandbox, language
change, general task scheduler, Homebrew project or package-manager rewrite.
Existing capabilities are reused, but the missing application layer is real work.

## 1. Install Panackelty and establish PATH once

Offer a signed macOS `.pkg` alongside the inspected terminal installer and
manual-archive options. Both managed routes must make `panack` available without
manual PATH edits. Release promotion selects alpha.17;
this design neither installs an unpublished build nor changes the live installer.

For the per-user terminal installer, the default command directory remains
`~/.local/bin`. The only new PATH-facing
entry is `panack`. If fresh login and interactive shells both resolve this
installation's `panack`, no shell-file edits are needed. The invoking session's
PATH alone does not establish persistent setup. Do not choose arbitrary writable PATH directories or replace an unrelated
`panack`. An explicit `--bin-dir PATH` can select a user-controlled location.

If command discovery needs configuration, interactive installation offers to
configure the detected supported shell, showing the exact files and change. Use
an explicit yes/no choice, with no silent edit. Read consent from the terminal,
not the installer script's stdin. Noninteractive installation uses `--configure-path`
or `--no-configure-path`; when neither is supplied and setup is needed, stop before
activation with an actionable choice rather than claiming installation is complete.
Choosing no configuration is a supported manual route, but not acceptance of the
friction-free managed journey.

Support the existing native platforms and their Bash/zsh workflows. For zsh,
respect the selected `ZDOTDIR` (or home) and cover interactive and login startup.
For Bash, cover `.bashrc` and the login file Bash actually selects (`.bash_profile`,
`.bash_login`, `.profile`, in that order); if none exists, create `.bash_profile`.
Insert small marked blocks that add the chosen absolute directory only when
absent. Preserve all other content and permissions; refuse unsafe/unowned targets
or unsupported shell arrangements with precise guidance. Record exactly which
blocks were inserted. Repeat installation must not duplicate blocks or PATH entries.
Acceptance includes a custom ZDOTDIR, existing login-to-rc sourcing and spaces in
paths. Implementation must properly quote shell text, not interpolate it as code.

The installer verifies command lookup in fresh supported shells without executing
project code. It cannot change the environment of its invoking shell. If needed,
the final instruction is to open a new terminal, with an optional one-line current
session adjustment. The normal instructions must not require users to locate
internal directories, create symlinks or edit startup files themselves.

Uninstall removes only its owned command link and unchanged marked shell blocks.
Modified blocks are left in place with an explanation. Existing manual installs
are not silently adopted. Keep the current archive verification, staged activation
and rollback safeguards. The terminal route needs no administrator access. Shell integration
is part of the tested installer, not merely a paragraph at the end of a guide.

### macOS graphical installer

The normal journey is download the `.pkg`, open it, complete Apple's Installer,
open Terminal and run `panack http-server --root .`. Include the runtime and
preinstalled HTTP application in the package; installation and first invocation
must work without downloading another component. Initially support macOS arm64,
matching the existing native release; reject unsupported systems before activation.
This delivers the graphical-installer work recorded under RM#120 / GI#255 as
part of RM#163, without adding Intel Mac or Windows support.

The `.pkg` installs a root-owned bootstrap and immutable release payload under
`/Library/Panackelty`, with the single owned command link `/usr/local/bin/panack`.
Use the standard Installer administrator authorisation for these system files.
Do not run application compilation or publisher code as root, infer a target user
from the console session, or edit any user's shell profile from package scripts.
Register `/usr/local/bin` through an owned `/etc/paths.d/panackelty` entry where
needed, preserving existing entries. Standard macOS Terminal login shells must
find the command without user configuration. Custom shells that bypass system
PATH setup retain the explicit terminal-installer route; do not claim arbitrary
shell configurations are covered by the graphical installer.

The system payload is a read-only runtime source, not a shared application
registry. At the first ordinary invocation, the bootstrap prepares the invoking
user's owned installation generation from the included payload, without network,
project creation or a setup command. Subsequent application installation, runtime
acquisition and command execution run as that user and use the same per-user
manager, records and transaction protocol as the terminal route. No privileged
background service or separate version-manager command is introduced.

First use selects one immutable system payload identity, copies it to private
user staging and verifies the complete copy before committing a user generation.
System updates and uninstall use a separate root-owned mutation lock; they never
execute or interpret user-owned transaction records as privileged instructions.
They may remove a payload while first-use copying is in progress. In that case
copying must abort cleanly with no active partial generation, remove only its own
staging, and explain retry after installation finishes or after a reinstall.
An update cannot make one copy combine bytes from different release identities.
Once verified private bytes exist, user activation no longer depends on system
payload availability. Already prepared user runtimes and data remain untouched.

Keep a verified per-user copy of every runtime referenced by a user generation;
do not leave user records dependent on removable system payload paths. Updating
the `.pkg` changes the default for new user installations. Existing user generations
and installed-tool pins remain unchanged until an explicit compatible toolchain
upgrade through the managed terminal installer. That installer must recognise the
system bootstrap and update the user's generation without adding a competing
`~/.local/bin/panack` link. Reopening a `.pkg` is therefore not a silent upgrade
of every user's tools. Explain this distinction in installer completion/help.

Define a stable, versioned bootstrap-to-user-generation hand-off. Before changing
a user generation, the terminal installer checks the installed system bootstrap's
supported hand-off versions. If a newer bootstrap is needed, refuse before commit
and direct the user to the matching `.pkg` upgrade. Package replacement must retain
support for every hand-off version supported by the installed bootstrap, recorded
in root-owned installation metadata. A downgrade that drops such support is refused
without replacing the working bootstrap, even if no active user is known to need
it. This conservative rule avoids scanning or migrating other users' registries
as root. User generation changes cannot expand the system compatibility promise.

Privileged preflight refuses an unrelated `/usr/local/bin/panack` or incompatible
owned system layout. It does not inspect users' shell profiles or registries.
Ordinary user invocation or the terminal installer diagnoses a prior per-user
installation and PATH conflicts, preserving it without silent migration. Both
entry points dispatch the same existing user generation when compatible. Package
completion means the system installation succeeded, not that every user's custom
shell was inspected. Package upgrade/reinstall uses the shared versioned activation
contract for system payload selection and preserves earlier working state on failure.
Package receipts are bookkeeping, not authority to overwrite unowned files or
delete user registries. Stage versioned payloads rather than overwriting files in use.

Provide a documented, administrator-authorised system uninstall operation that
removes only owned system links, PATH entries and payloads. Preserve per-user data
by default and explain that system-route users then need a reinstall or explicit
per-user terminal activation to regain the command. Whole-user removal remains a
separate explicit choice governed by the retention rules below. Do not assume
forgetting a package receipt uninstalls its files.

Release delivery includes Developer ID signing of executable payloads, Developer
ID Installer signing of the package, notarisation and a stapled ticket. Follow
[Apple's distribution guidance](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution/).
Verify the final downloaded artifact under normal Gatekeeper policy on a clean
supported Mac, including offline installation with the stapled ticket. Signing
credentials and release automation are delivery prerequisites, not assumed to
exist. If unavailable, report the `.pkg` deliverable as blocked; never substitute
instructions to disable Gatekeeper or present an unsigned artifact as acceptance.

## 2. Install and manage independent applications

| Proposed command | Contract |
| --- | --- |
| `panack install ARCHIVE [--sha256 DIGEST] [--offline]` | Verify a local `.tar.gz` or HTTPS archive, prepare its pinned graph/runtime, compile its commands and activate the installation |
| `panack install --git HTTPS_URL --ref REF [--subdir PATH] [--offline]` | Obtain a repository application through existing Git acquisition; record the resolved full commit |
| `panack install --path DIRECTORY [--offline]` | Install a snapshot using the same inventory and validation as `pack`, not a live path alias |
| `panack list` | List installed applications, command names, versions and bundled/user ownership |
| `panack info NAME` | Show the owning application, source, exact pins and required runtime for a command |
| `panack update NAME [--source ARCHIVE] [--ref REF] [--sha256 DIGEST] [--offline]` | Install an updated revision from its recorded source or replacement archive; never update during invocation |
| `panack repair NAME [--offline]` | Recreate missing/altered managed artifacts using exact recorded root, dependency and runtime pins; never resolve newer sources |
| `panack rollback NAME` | Reactivate the most recent retained, verified previous application revision and its complete command/runtime set; fail on conflicts or unavailable contents |
| `panack cleanup` | Explicitly reclaim unreferenced inactive retained versions and owned staging under the maintenance rules below |
| `panack uninstall NAME` | Remove the user-installed application owning NAME and all its registered commands |
| `panack NAME [ARGUMENTS...]` | Invoke an installed command with the application's pinned environment |

There is no bare-name registry resolution. Archive URLs use the existing HTTPS
archive constraints; Git acquisition uses existing credential-free HTTPS rules
and requires Git only for cold acquisition. For immutable/versioned archive URLs,
updating to a different URL uses `panack update NAME --source HTTPS_ARCHIVE`.
Do not claim that rereading an immutable URL discovers the publisher's latest version.
Git updates resolve the recorded selector, or an explicitly supplied new ref.
Local archive updates reread the recorded file; local-directory updates take a
fresh snapshot through the pack inventory. These locations are needed for explicit
updates only; invocation uses the installed snapshot even if the original moves.
`--source` accepts a replacement local/HTTPS archive, not an implicit change to
another source kind.
A supplied archive digest must match; without one, the downloaded root digest is
recorded as the first-install pin, not misrepresented as independent authentication.

Updates must retain the installed manifest package identity. Command additions
and removals are allowed as one replacement set, checked for collisions before
activation and reported afterwards. The old source/digest remains history, not
an expected digest for new bytes: `--sha256` constrains the new archive, otherwise
the explicit update records its newly selected digest. Change source and pins
only on successful activation. Repair and rollback never select new bytes.
Offline Git update keeps the recorded full commit unless `--ref` supplies another
full commit already in verified cache; it never resolves a branch/tag from stale
cache. Source-inappropriate options are usage errors before acquisition.

The publisher includes `panack.json`, source and an author-generated lock whenever
there are dependencies. Consumers do not create missing metadata or repair a
broken package. An incomplete package fails with a publisher-oriented diagnosis.
Installation checks all dependency pins and preserves the supplied lock exactly.
Root source provenance is recorded separately: URL/commit, package identity,
version, root digest, selected runtime and command mappings. A Git application's
root lock controls its graph, as for existing projects. A package's manifest and
lock may not depend on directories outside the delivered archive/repository.

Installation may use the network and writes only managed storage. It does not run
application code, project install hooks or arbitrary build scripts. Compilation
uses the matching trusted Panackelty toolchain and retains its bounds/checks.
Downloading an application does not make its later execution trusted or sandboxed.
Progress/errors go to stderr; commands retain their own stdin/stdout and exit status.
No confirmation question consumes application stdin. Show the installed command
names and a concrete next invocation when installation succeeds.

## 3. Authoring and publishing a tool

The author can use `panack init DIRECTORY`, `panack deps add ...`, ordinary project
execution and explicit lock/update commands. Initialisation creates a small working
application, not a compulsory template for all tools. Default package names use
`app.` plus a validated directory-derived identifier; offer `--name PACKAGE` for
other names. Refuse nonempty destinations. No Git init or editor launch is implicit.

Proposed additive manifest metadata, with paths relative to the existing `source`:

```json
"commands": {
  "catalogue-crawler": "main.panack"
}
```

An optional top-level `description` supplies plain UTF-8 application help text,
limited to 1,024 bytes. Reject NUL, render other control characters safely, and
fall back to package identity when absent. It is shared by the application's
commands and is never interpreted as markup or executable text.

A command names a source entry file with the ordinary application entry contract,
not a shell fragment or function expression. Validate containment, regular-file
identity and the selected entry through the existing compiler descriptor. Multiple
commands are permitted; they form one installed application and are updated or
removed together. Libraries need not declare commands. Existing root `entry`
continues to control project `panack run`; installation requires explicit commands.

`panack pack --output catalogue-crawler-1.2.0.tar.gz` validates the application,
its commands and locked graph and produces a distributable source archive plus
its checksum. `panack pack --list` shows the exact proposed file inventory without
writing an archive. The author can test the actual deliverable with
`panack install ./catalogue-crawler-1.2.0.tar.gz`, then upload it to their release hosting,
or publish a complete repository consumed by the Git install form. No Panackelty
installer change, central registry, global command wrapper or approval from the
language author is needed to distribute a tool.

Packing is verify-only: it does not update the author's lock or acquire missing
dependencies. Give explicit lock/restore guidance when preparation is needed.
The package inventory includes the manifest, lock and source directory. Additional
runtime assets are explicitly declared with an additive `files` array of
project-relative files/directories. Paths are confined to the package and must
satisfy existing archive/symlink/collision rules; exclude managed caches, operation
records and the output archive being generated. Do not recursively package an entire working directory
by default. Local dependencies must be inside the delivered tree, explicitly
included and valid under existing graph rules; otherwise packaging rejects them
and explains how the author can vendor them or select a portable source. The
consumer never rewrites those declarations. Document that the author is responsible
for reviewing the inventory before publishing, including files under source.

Application assets need a supported, cwd-independent location. Add a launcher-set
`PANACKELTY_APPLICATION_ROOT` environment value for installed applications, exposed
through the existing environment stdlib. It identifies the retained application
snapshot, is not user configuration, and is not a writable working directory.
Authors resolve declared assets there; users' relative arguments still resolve
against their actual cwd. The dispatcher overrides inherited values for installed
tools; project-run sets it to the selected project root so the same source works
in development. No new language syntax or implicit `chdir` is introduced.

## 4. Dispatch, collisions and invocation

Only `panack` is placed on PATH. A per-user managed registry maps command names
to immutable installation records and prepared command artifacts. Do not search
the current directory, PATH or remote sources for an unknown command. List close
installed names and show install/help guidance without executing a guess.

Command names follow `[a-z][a-z0-9-]*`. Reject every existing core command and alias
(including check, compile, run, deps, explain, disasm, coverage-run and
coverage-session) and the new management names install, update, repair, rollback,
cleanup, uninstall, list, info, init and pack. Keep one authoritative reserved-name inventory shared by help,
validation and dispatch. Existing explicit source/bytecode invocation remains
supported; filenames are not interpreted as installed command names.

A conflicting installed or bundled name is an error before activation. Never
silently replace another application. Reinstalling the same pinned application is
idempotent verification; updates require `update`. New core commands in a later
release cannot silently shadow existing tools: upgrade preflight must detect a
collision and refuse activation with a migration/removal remedy. Tool metadata
cannot override core command resolution.

`panack --help` shows core operations and installed tool names with a brief
publisher-provided description rendered safely as text. `panack NAME --help`
passes through to the application's own help. No registry scan executes programs.
Manager progress is absent on ordinary warm invocation. Invocation does not fetch,
update or rebuild dependencies or runtimes; missing or altered prepared state
fails with reinstall/repair guidance rather than changing what runs.

Preserve stdin, stdout, stderr, cwd, exit status and signals. Resolve the VM,
compiler/bundles and root using installation records, not the caller's PATH or
ambient toolchain override variables. Application configuration remains available
through its ordinary environment. Retained command artifacts are checked by the
matching runtime before execution. Do not introduce a second execution engine.

## 5. Matching runtimes and bundled libraries

The installer establishes the user-facing dispatcher. Application installation
selects the exact manifest-required Panackelty release. Reuse a verified compatible
managed runtime or acquire that exact published supported release through the
existing archive/checksum pipeline. This does not replace the global `panack`
selection. Keep tool-specific runtime pins, so upgrading Panackelty does not quietly
change installed tools. An unavailable release/platform or incompatible installation
protocol is a clear installation failure, not a fallback to a different compiler.

The initial implementation supports alpha.17 application metadata/protocol, not
an assertion that arbitrary old releases understand it. Define and validate a
versioned manager/runtime preparation protocol; unsupported combinations fail
before activation. Runtime downloads happen during install/update or explicit repair, with their
normal progress messages. A package-provided runtime URL is never executed;
published Panackelty distribution metadata controls runtime acquisition. Host
system prerequisites remain the documented supported-platform requirements.

Bundled dependencies use portable declarations such as `{"bundled":"http"}`.
The invoked runtime's catalogue resolves HTTP, HTML, crawl and the existing static
HTTP package to verified package identities/digests. Source-package hashes must
match across supported platforms; locks contain release/package identity and
canonical digests, not the installation path or platform archive digest. Add crawl
to native packaging. Its HTTP dependency must resolve to the same package as a
root HTTP dependency. Explicit local dependencies retain their live project semantics.

The package tool creates the existing resolved-project descriptor. The compiler
retains its independent checks and does not acquire dependencies. Catalogue hashes
are checked against actual contents, including same-version modified bundles.
A development checkout supplies the same catalogue contract without installing
it as the user's stable release. This work requires no new bytecode version.

The bundled `http-server` is registered using the same command metadata and
prepared artifacts. Its distribution-owned record is refreshed only by a
Panackelty upgrade, not `panack update http-server`; that command explains the
ownership. `panack rollback http-server` is likewise refused: bundled revisions
follow the committed Panackelty generation. `panack repair http-server` may restore
the current generation's exact bundled bytes without selecting another revision.
User applications cannot replace it. Keep the existing standalone
`panack-http-server` launcher for current integrations, but do not create additional
PATH-facing entries for it in new installations. This design does not break
existing preview tooling or remove user-owned command links.

## 6. Managed storage, updates and interruption

Store managed runtime/application versions and the registry under the per-user
Panackelty installation, separate from user projects. The location is an internal
implementation detail; `info` may reveal it for diagnosis. Data-directory discovery
must be deterministic across the dispatcher and selected runtimes and compatible
with the existing installer's ownership marker. Specify its on-disk version and
refuse unowned directories rather than adopting arbitrary contents.

Stage root source, dependencies, runtime and all command artifacts before
activation. Publish immutable content/version directories first, then atomically
replace one registry generation covering the complete application and all its
command names. Readers see either the old or new record, never a partial command
set. Failed downloads, checks, compilation, name conflicts or publication retain
the previously working version. Do not claim the atomic registry rename makes
multi-directory publication atomic; orphan staging is not an active installation.

### One committed installation generation

The installer and application manager share one mutation lock and generation
protocol. A stable, installer-owned bootstrap behind the sole PATH command reads
one committed generation identifying the dispatcher/runtime selection, registry
schema and complete bundled/user command map. Stage the new runtime, compatible
dispatcher and bundled records together, then atomically select that generation.
Separate replacement of `current` and the registry is not the activation protocol.
Any legacy `current` link is a compatibility projection of the committed generation,
reconciled during completion/recovery, not a second source of truth for dispatch.

Before activation, interruption retains the old generation; afterwards recovery
completes bookkeeping from the committed generation. Validate versioned record
formats before activation. Downgrades require a candidate dispatcher/bootstrap
that understands the registry and preserves installed user records, otherwise
refuse without changing selection. Revise the ownership marker so older installers
refuse the new layout rather than recursively removing it. Bootstrap replacements
are atomic and retain protocol compatibility; a protocol transition requires an
explicit tested migration. No claim of crash durability exceeds the underlying
filesystem primitives.

### Retention and maintenance

Each managed invocation obtains a version-use lease before launch and releases it
after the launched VM exits. Track process identity beyond a reusable PID. Retain
an uncertain lease after abnormal supervisor termination until absence can be
established; an OS boot-identity change establishes that an old invocation no
longer runs. Launcher death alone does not establish VM termination.

Uninstall removes registry visibility immediately; update and rollback replace
visibility atomically. Neither automatically deletes immutable versions or runtimes.
This avoids claiming complete tracking of detached/reparented descendants. This
feature is not a daemon/service manager.

`panack cleanup` is an explicit maintenance operation requiring the user to stop
tools and their background work first. Refuse known active or uncertain leases,
serialize against launches/mutations and delete only unreferenced owned versions
and staging whose identities validate. Keep the active generation and one previous
verified application revision for rollback, plus all referenced runtimes. Do not
retain a rollback pin for an uninstalled application: once use leases clear,
cleanup can reclaim all of its otherwise unreferenced versions. Do not
promise to detect arbitrary detached children; authors deliberately leaving such
processes must not rely on installation assets remaining after explicit cleanup.
Explain this maintenance precondition in help. Noninteractive cleanup never assumes
an uncertain lease is idle. Normal install/run needs no cleanup action. Never
remove manually installed runtimes or unrelated user data.

Repair stages a verified replacement from the exact recorded root source/commit,
dependency and runtime pins. It cannot accept changed publisher bytes or choose a
newer release. Quarantine altered owned artifacts for diagnosis, and switch only
after replacement verification. If exact inputs are unavailable, report that
limitation and preserve the record. Quarantine is logical while a version has an
active/uncertain lease; do not move files out from under an existing invocation.
Physical quarantine/removal waits for the same maintenance preconditions.
Rollback selects a retained previous revision
only after integrity/name checks, without downloads or compilation. Cleanup reports
retained rollback space explicitly. Whole-install removal is a separate explicit
destructive choice and refuses active/uncertain invocations.

Expose `panack install --offline ...` and `panack update --offline NAME`: no
acquisition network, only verified local packages/source caches and runtimes.
Missing inputs fail without activation. This restriction concerns installation,
not a later tool's network use.
Initial offline HTTPS-archive installation requires an explicit digest and its
verified cached source; initial offline Git installation requires a full commit
and verified cached snapshot. Do not infer a first version from a cached URL/tag.
Offline archive update uses the recorded digest unless a new expected digest is
explicitly supplied and cached. Local archives/directories can be snapshotted
offline without a prior cache, provided their locked graph and runtime are available.
Interrupted operations are reported and recoverable
through retry of the same management command; recover only owned records whose
identities/digests still match. Never overwrite external edits as recovery.

Installer uninstall and tool uninstall have distinct meanings. The Panackelty
installer must refuse to remove managed applications/runtimes that remain in use
or installed without an explicit whole-install removal choice; its existing
recursive uninstall needs revision. Ordinary `panack uninstall NAME` removes only
that application's command visibility, not global PATH or other tools; report
retained versions and the cleanup command.

## 7. Project development remains supported

Project commands remain useful for authors, but are not the installation journey.
`panack init`, `deps add` and convenient current-directory `run` remain supporting
work. `panack run` selects only `./panack.json`; no parent search. `--project PATH`
selects an explicit manifest. Direct source/bytecode execution stays available.

Default project run can create a missing lock and restore absent dependencies.
Existing pins never move. `--locked` requires a matching lock, `--offline` forbids
dependency-acquisition network, and `--frozen` requires already prepared state.
Check/compile retain verify-only preparation. None of these modes sandboxes the
application. Tool invocation is different: an installed application is already
prepared and never performs first-run dependency resolution.

Dependency-add forms reuse local path, local/HTTPS archive and HTTPS Git sources,
plus bundled packages. Bare `deps add http` means the named bundled package, not a
registry search. Filesystem arguments resolve from the caller's cwd, even with
`--project` elsewhere; store normalised manifest-relative paths. Absolute arguments
are converted, not embedded in the manifest. Moving a project alone cannot make
external local dependencies portable; packaging rejects references outside the
published application tree. Git subdirectories remain repository-relative.

Retain the reviewed project mutation safeguards: stage candidate metadata/graph,
preserve unselected pins, distinguish missing from corrupt entries, and account
for `.panack_modules/.state/lock.json` as well as manifest/lock changes. Present
packages with absent/stale state require explicit `deps restore`; a matching
state plus genuinely absent materialisation permits restoration. A recorded
interruption prevents execution until explicit restore recovery finishes.

Recovery completes a matching new manifest/lock pair, or restores the old pair
and its pinned graph for mixed publication; publish cache state last. Record old/new
metadata, affected entry identities/digests and backups until consistency is verified.
External changes cause refusal, not overwritten recovery. For `deps add` on an
unlocked project, absent lock is the old state: complete only the matching new pair,
otherwise restore the old manifest and absent lock. The ordinary first-lock
exception retains a published lock only when the manifest was unchanged.
Offline recovery never resolves floating refs or fetches missing bytes. Bundled/live
local graphs need no archive/Git materialisation-state file. Root application
installation instead uses isolated staging and registry generations; do not confuse
its transactions with edits to a developer's project.

## 8. Delivery and acceptance

This is a broader, corrected feature than the previous project-setup proposal.
Provisional size: large, roughly 4–6 substantial implementation PRs. Reassess the
runtime protocol and process-retention details before splitting work further.
Do not use that estimate as a commitment to many tiny slices or unbounded research.

| Batch | Deliverable and acceptance |
| --- | --- |
| Installer and PATH | Terminal installer and signed/notarised macOS `.pkg`, one command link, shell integration, idempotent upgrades/uninstall, fresh-shell lookup, existing-command/permission failures, noninteractive choices |
| Portable application contract | Commands/files metadata, bundle identities, pack/inventory, complete independent-author fixture and matching-runtime protocol |
| Install and dispatch | Staged archive/Git/local applications, dependency/runtime preparation, registry activation, named invocation and preinstalled HTTP server using that route |
| Lifecycle and recovery | Update/removal/rollback policy, collisions, retained running tools, offline paths and interruption at each activation/publication boundary |
| Author workflow and guides | Init/add/project-run conveniences and reviewed project recovery, practical author/consumer guides, full installed acceptance |

Three primary acceptance journeys:

1. **Fresh user serves their folder:** follow the managed installer, accept PATH
   integration if needed, open a new terminal when required, then run
   `panack http-server --root .` from an arbitrary folder. No source navigation,
   manifest editing or second PATH entry. Preserve existing server semantics.
2. **Independent author distributes a crawler:** build a normal project, declare
   its command, generate its lock and package it. Host the package on a local
   HTTPS acceptance fixture independent of the language distribution. A second
   clean user runs `panack install URL` then `panack catalogue-crawler ...` from
   another directory. Verify exact records, runtime isolation and no user setup
   files. Also exercise the Git and local snapshot forms. Publish a real example
   location in the final guide rather than leaving illustrative URLs there.
3. **Author develops a service:** initialise a project, add HTTP, write/run the
   maintained status service, and distribute it through the same command metadata.
   Complete examples and a local catalogue fixture support deterministic tests;
   curated examples never substitute for the independent-author journey.

Author acceptance includes pack-to-local-archive installation and identical
inventory for local-directory installation. Update cases cover wrong package
identity, changed command sets, new digest expectations, local snapshots and
offline Git commits. Repair preserves exact pins; rollback/cleanup exercise the
retention boundaries. Inject interruption at runtime, registry, dispatcher and
generation publication, including concurrent installer/application mutations and
downgrade refusal.

Run the fresh-user journey through both terminal and macOS graphical installers.
For the macOS arm64 `.pkg`, cover a standard non-admin account with
administrator authorisation supplied separately, two distinct users with isolated
registries, offline first invocation, receipt/reinstall/interruption handling,
existing per-user installations, system upgrades preserving user pins, explicit
per-user upgrades through the system bootstrap, command conflicts and system
uninstall preserving user data. Verify Finder-launched Installer and fresh Terminal
behaviour on a clean Mac; a shell-only package build is not graphical acceptance.
Retain two different user generations across a package upgrade/reinstall. Verify
refusal of unsupported user upgrades and package downgrades that drop hand-off
support. Overlap first-use copying with package update/uninstall and interrupt
copying: no partial user generation may become active, and existing user runtime
copies must remain intact.
This additional release artifact and platform acceptance belong to the installer
batch; reassess the provisional batch estimate after its packaging prototype.

Both supported native platforms must cover missing PATH, custom shell startup
files, an unrelated existing command, exact runtime unavailable/already present,
root/dependency digest mismatch, missing publisher lock, multiple command collision,
new core-name collision on upgrade, stdin/stdout/exit/signal forwarding, cwd/assets,
interrupted install/update, offline cache miss, concurrent mutations, uninstall
while running and relocation of a complete owned installation. No tool invocation
may fetch or silently update. Use existing checked examples and focused
installer/package/launcher tests; broader checks follow actual implementation risk.

Stop when users can install Panackelty once, obtain independently authored tools
and invoke them through `panack`, with reliable updates/removal and matching guides.
Preserve accepted ergonomics, concurrency and parser/crawler scope. No website
publication before alpha.17 release; no published article edits in this design task.

## Review history

The 18 December review corrected project path bases, cache-state recovery and
unlocked-project additions. Those safeguards are retained, but that approval did
not cover this substantial 19 December application-model revision.

Fresh independent review of the revised model identified five material gaps,
all addressed: a shared dispatcher/registry activation generation; concrete
repair/rollback/cleanup contracts; direct local-archive installation; exact update
identity/pin rules; and bounded retention rather than universal process-tree
tracking. Follow-up clarifications cover fresh-shell verification, description
metadata, repair downloads and bundled-tool ownership. The follow-up review found
no remaining material design issues. Documentation/local-link checks pass in both
planning branches. This is design approval, not implementation or runtime acceptance.

The macOS `.pkg` addition received a further independent review. Both material
findings are addressed: enforceable system-bootstrap/user-generation compatibility,
and verified first-use copying with a clean abort during concurrent system removal.
The privileged preflight boundary is also explicit. Package signing, graphical
installation and runtime behaviour remain implementation acceptance work.
