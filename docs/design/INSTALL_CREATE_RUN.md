# Install, create and run

Design for [RM#163: Install and run usability](../roadmap/records/install-and-run-usability.md),
18 December 2026. Proposed command and package behaviour for alpha.17; this
document is not a claim that the new commands are implemented. The owner selected
the journey and requested this design and independent review before implementation.

## Outcome

Someone can install Panackelty, create a useful HTTP service, and run a crawler
obtained from another author without building the compiler, locating its internal
directories, copying library packages or writing setup files by hand. The same
project and lock work after moving the installation or project to another supported
machine with the matching release.

Keep the existing compiler, package manager and dependency verification. The work
is a usable front door to those capabilities, plus portable access to bundled
packages. It does not add a registry, language syntax, a general worker constructor,
multicore scheduling, a sandbox, Homebrew or another execution engine.

## What exists

Source inspected at core `5d82962adc148881367fad5a4d02b1a160eef418`:

| Existing capability | Evidence and remaining gap |
| --- | --- |
| Verified, per-user installer with rollback versions | `scripts/install.sh`; activation, checksum verification, ownership refusals and explicit PATH guidance already exist |
| Relocatable launcher and installed package tool | `bin/panack`, `Makefile`; launcher already discovers its own distribution |
| Local, archive and HTTPS Git dependencies | `src/packages/`; lock/update/restore, integrity checks and bounded acquisition already exist |
| Strict preparation before compilation | `src/packages/main.panack`; ordinary project execution currently verifies existing state and never restores it |
| Exact toolchain requirement | `src/packages/manifest.panack`; manifests must match the invoked toolchain version |
| Complete example programs | HTTP State service and HTML catalogue crawler; manifests currently name checkout-relative package directories |
| Installed HTML and HTTP packages | `Makefile`; crawler source exists but the native install target does not include it |

No project initialisation or dependency-add command is currently provided. This
design deliberately changes the default project-run preparation policy; it does
not present automatic acquisition as existing behaviour.

## The user journey

### Install once

Keep the existing inspected-installer and manual-archive routes. At release,
the installation guide leads with the existing per-user installer, explicitly
selecting `0.1.0-alpha.17`. Its default is advanced only by release promotion.
The guide keeps the download-and-review alternative and actual platform/runtime
requirements. No new download service or automatic toolchain switching is needed.

The installer finishes with the exact executable path, the active version and
one next command. If PATH needs attention, it prints the command for the current
shell and explains how to make that choice persistent; it does not edit shell
startup files silently. An unrelated installation remains a refusal, not a target
for takeover. The existing archive/checksum, staged activation and rollback rules
remain. A fresh terminal must be able to run `panack --version` after following
those instructions.

### Create and run a service

Proposed commands, after installation:

```sh
panack init status-service --example http-status
cd status-service
panack run -- 8082
```

The first command copies the complete, maintained HTTP State service into a new
directory with a portable manifest, a lock and a short README. It includes decimal
uptime and the shared request count. The first run needs no dependency download.
The HTTP guide explains the source and tests responses, request counting and error
handling. Port 8082 is an application argument, not a Panack option.

For a project without a starting example:

```sh
panack init my-tool
cd my-tool
panack run
panack deps add http
```

The initial program prints `Hello, world.`. Adding HTTP makes its exports available
to source imports; it does not edit application code or replace the starter.

### Run a crawler

The second maintained example makes the installed journey reproducible:

```sh
panack init catalogue-crawler --example catalogue-crawler
cd catalogue-crawler
```

This curated copy includes a small `fixture/` project containing the existing
catalogue/product HTTP responses, a bundled HTTP dependency and its own lock.
It is a maintained companion to this example, not the compiler's full test suite
or another template system. Initialisation prepares both project locks offline.
From the crawler directory, start it in a second terminal:

```sh
panack run --project fixture/panack.json -- 8080
```

In the first terminal:

```sh
panack run -- --jsonl http://127.0.0.1:8080/catalogue
```

The example does not start a hidden server. Acceptance checks the same known
records as the current crawler application. The standalone consumer archive also
includes this fixture, so the acquisition walkthrough requires no compiler checkout
or manually located installed HTTP executable. Real-site use remains subject to
the documented selectors, scope, robots and pacing policies.

For someone else's program, the author supplies a normal project directory or
archive containing source, `panack.json`, preferably `panack.lock.json`, and usage
instructions. The reader downloads from the author's stated location, verifies
the supplied digest where available, inspects the project, unpacks into a fresh
directory and enters the directory containing `panack.json`. Then:

```sh
panack run -- --jsonl http://127.0.0.1:8080/catalogue
```

This command prepares declared dependencies and runs the program. The guide must
show a concrete downloadable example and its exact extraction commands at release;
acceptance uses a separately staged consumer archive, not a compiler checkout or
`init` output alone. The archive contains only the consumer project and any
explicitly vendored local dependencies. Publishing a new general package registry
or accepting `panack run URL` is outside this design.

## Command contract

| Command | Behaviour |
| --- | --- |
| `panack init DIRECTORY` | Create a dependency-free application in a new or empty directory |
| `panack init DIRECTORY --example http-status` | Copy the maintained HTTP service and prepare its bundled dependencies offline |
| `panack init DIRECTORY --example catalogue-crawler` | Copy the maintained crawler and prepare HTTP, HTML and crawl offline |
| `panack init --help` | List these two examples and the default starter without touching a project |
| `panack deps add http` | Add the bundled HTTP package under alias `http` and write a consistent manifest/lock |
| `panack deps add ALIAS --bundled NAME` | Explicit alias for a named bundled package |
| `panack deps add ALIAS --path PATH` | Add a live local directory dependency |
| `panack deps add ALIAS --archive LOCATION` | Add a local tar.gz or HTTPS archive using existing acquisition rules |
| `panack deps add ALIAS --git URL [--ref REF] [--subdir PATH]` | Add an HTTPS Git dependency using existing full-commit locking |
| `panack run` | Select `./panack.json`, prepare dependencies, compile and execute its entry point |
| `panack run --locked` | Require an existing matching lock; restore only the versions and bytes it records |
| `panack run --offline` | Forbid dependency-acquisition network access; permit verified local preparation |
| `panack run --frozen` | Require matching prepared state; no lock creation, restoration or dependency network access |
| `panack run --project PATH` | Select an explicit manifest; otherwise use the same project-run preparation policy |
| `panack check --project PATH`, `panack compile --project PATH` | Retain existing verify-only preparation; explicit dependency commands remain available |

`deps add`, `deps lock`, `deps restore` and `deps update` gain the same default
`./panack.json` selection when `--project` is omitted. Existing explicit forms
remain supported. No command searches parent directories for a project. `init .`
is allowed only when the current directory is empty. Existing source-file and
saved-bytecode execution remain available and do not prepare an unrelated project.

Bare names in `deps add` mean bundled packages only, never registry lookup. The
first public bundle names are `http`, `html` and `crawl`; the static HTTP tool's
private support package is not implicitly exposed. Unknown names list the supported
choices and explicit source forms. Standard-library imports need no dependency.

Filesystem arguments to `deps add --path` and local `--archive` are resolved
against the caller's working directory, including when `--project` selects a
manifest elsewhere. Accept absolute filesystem arguments too. Before writing,
convert the selected location to a normalised, `/`-separated path relative to the
declaring manifest's directory. Never store the caller's absolute home or checkout
path. For example, from `/work`, adding `--path libraries/util` to
`--project apps/report/panack.json` stores `../../libraries/util`; the absolute
argument `/work/libraries/util` selects the same location and stored declaration.
Normalise lexical `.`/`..` components; retain existing identity, symlink and
containment validation during acquisition. Panack does not expand variables or
`~` itself. HTTPS locations and Git subdirectories keep their existing URL and
repository-relative rules.

Paths outside the project are allowed where existing local-dependency rules allow
them. Relative spelling does not make an external directory self-contained:
moving the application alone may break that dependency. The command/guide explains
this for an external local source. Distributing such a project requires preserving
the declared relative layout or deliberately replacing the dependency source.
Acceptance moves the whole application/local-dependency layout, and separately
checks the clear failure when only the application is moved. Bundled dependencies
have no such directory-layout requirement.

Initial package names use `app.` plus the directory basename with hyphens converted
to underscores, validated against the existing package-name grammar. Invalid names
require `--name PACKAGE`; nothing else is silently stripped or guessed. The initial
version is `0.1.0`, source directory `src`, entry `main.panack`, exports empty and
toolchain the exact invoked release. No VCS initialisation or editor launch occurs.
Generate `.gitignore` for `.panack_modules/` and explain that the manifest and lock
belong in version control. Refuse nonempty directories rather than overwriting files.

The two examples are checked copies of existing applications and companions,
versioned with the release. No user template execution or template/plugin system
is introduced. `init` finishes only after its generated project has passed package
preparation; an interrupted creation leaves either no new directory or a clearly
incomplete, non-overwritten directory with recovery guidance.

### Arguments and streams

Project-run options appear before `--project PATH`, or before `--` when using the
current directory. In explicit-project and file modes, arguments after the target
continue to belong to the application, preserving the existing forwarding rule.
One immediate `--` separator after the selected target is removed. In current
directory mode, application arguments require `--`; unknown pre-separator options
fail rather than accidentally becoming a source path. Thus:

```sh
panack run --offline --locked --project app/panack.json -- --offline
```

The first `--offline` controls dependency preparation; the last is passed to the
application. `--locked` and `--offline` compose. `--frozen` implies both plus
verify-only materialisation; redundant combinations are accepted. These preparation
flags are rejected for direct source/bytecode targets rather than implying that
they restrict the running application's network or filesystem effects.

Progress and preparation diagnostics go to stderr, leaving stdout and stdin for
the application. Warm successful runs are quiet. Cold runs briefly report lock
creation or restoration and identify the dependency source using the existing
terminal-safe diagnostic rules. No confirmation prompt consumes program input.
Help explains that running an acquired project executes its code with the existing
runtime's authority; dependency checks do not make it sandboxed or trusted.
Preparation never invokes project code, install scripts or lifecycle hooks.
After execution begins, propagate the program's exit status and signals as today.

## Dependency and lock behaviour

| Project state | Default `run` | `--locked` | `--offline` | `--frozen` |
| --- | --- | --- | --- | --- |
| No dependencies | Run; no new lock required | Require a lock, even for an empty graph | Run | Require lock and prepared state |
| Dependencies, no lock | Resolve declared sources, create lock, materialise, then run | Fail before acquisition | Create lock only if all resolution/materialisation can finish locally | Fail |
| Matching lock, verified materialisation | Run without dependency network access or lock writes | Same | Same | Same |
| Matching lock, missing materialisation | Restore pinned state, then run | Same | Restore from available verified caches/local sources or fail | Fail with restore guidance |
| Interrupted publication record, or present packages with absent/stale cache state | Stop; require explicit `deps restore` recovery | Same | Same; recovery must use `deps restore --offline` to remain offline | Same |
| Corrupt materialisation | Fail with an explicit `deps restore` remedy; do not hide corruption by automatically replacing it | Same | Same | Same |
| Changed manifest, broken lock, digest mismatch or changed bundled contents | Fail without changing the lock or executing the application | Same | Same | Same |
| Wrong toolchain version | Fail before acquisition; name the required version | Same | Same | Same |

The no-dependency locked case is attainable with existing `deps lock`, which
records an empty graph. `init` may leave the default dependency-free starter
unlocked; example projects with dependencies always have a lock.

Missing is distinct from corrupt or interrupted publication. Automatic restoration
applies to an absent whole cache or missing entries under matching cache state,
only when no interrupted operation is recorded and every present entry verifies.
Present package directories with absent/stale state require explicit restore;
their presence alone does not prove a completed publication. If a present entry fails verification, stop and retain the
diagnostic. Explicit `deps restore` may replace corrupt materialisation using
the locked source and digest, never accept changed content. `deps update` remains
the deliberate way to change selected dependency identities. A moved Git branch
or replaced remote archive never changes an existing lock during `run`.

Without a lock, offline resolution is limited to bundled/local directories and
local archives. Remote archives and Git selectors require initial online locking,
even if some unrelated cached snapshot exists; do not guess a version from cache.
With a lock, remote dependencies may be restored offline from its verified source
cache. There is no automatic toolchain download or version fallback.

`deps add` resolves a candidate manifest/graph and pins the newly selected source.
Existing locked dependencies stay pinned. An existing alias is a refusal unless
its declaration is exactly the same, in which case verify and report no change.
A conflicting transitive dependency fails with context; do not silently update
unselected dependencies to make addition succeed. An already inconsistent
manifest/lock must be reconciled explicitly before `add`. A project with no lock
may lock its existing declarations and the addition together, reporting that fact.

### Bundled dependencies are portable identities

Proposed manifest form (an additive source kind in the existing schema):

```json
"dependencies": {
  "http": {"bundled": "http"},
  "html": {"bundled": "html"},
  "crawl": {"bundled": "crawl"}
}
```

The launcher supplies its own bundle root to the package tool, just as it supplies
its version and stdlib root today. Manifest input cannot set that root. The package
tool resolves the named entry from a versioned distribution catalogue, validates
its package identity and canonical source-tree digest, and produces the existing
resolved-project descriptor. The compiler receives ordinary validated package
roots, not a second dependency resolver. Unknown source kinds remain errors in
older tools; no compatibility wrapper or bytecode-version change is required.

A bundled lock source records kind `bundled`, the catalogue name, exact toolchain
release, package identity/version, manifest digest and canonical tree digest. It
contains no installation path or platform-specific archive digest. The same source
package must hash identically in both supported native distributions. Relocation
changes resolution paths, not the lock. Installed bundle packages are read-only
inputs; project commands never modify them or copy them into each project.

Bundle verification is content verification, not independent publisher
authentication. The existing release checksum/trust model still applies. An
altered installation fails even if its path and printed version are unchanged.
Catalogue generation and release acceptance verify actual package bytes; catalogue
digests cannot replace recomputing or safely verifying the relevant contents.
Internal caches must not turn verification into an unchecked version-string test.

Ship `crawl` alongside HTTP and HTML in alpha.17. Convert the crawler's bundled
HTTP dependency to the same portable identity so a direct HTTP import and its
transitive import resolve to one package. Preserve graph conflict rules: another
physical package claiming the same identity is not silently substituted. Existing
explicit local dependencies remain live and retain their current semantics.

The catalogue and curated example copies are generated from checked-in package
and example sources. Development builds supply the same catalogue contract from
their checkout, with regeneration dependencies on relevant source/manifests.
Stale catalogue hashes fail with regeneration guidance; this does not install a
development build as the stable toolchain. Exact toolchain matching stays in place;
upgrading the installed toolchain alone does not rewrite projects or their locks.

### Writes and interruption

Use the existing confined filesystem and staging primitives. Serialize package
mutations within one project; warm verification must not observe an in-progress
manifest/lock update. Recheck input identities/digests before publishing results.
Do not claim that two filesystem renames form a single atomic operation.

Preparation currently checks `.panack_modules/.state/lock.json` against the exact
serialised dependency lock (`src/packages/acquisition.panack`). Treat that state
file and affected package publications as part of the operation, not just the
manifest/lock pair. State is required for archive/Git materialisation. Bundle-only
and live-local graphs need no materialisation state; update the existing
tree-digest-based predicate to distinguish the new bundled source kind. When state
is required, it represents the complete lock including any bundled edges.

For `deps add`, stage the proposed manifest, lock and verified materialisation
before changing authoritative project files. Keep a bounded operation record with
old/new manifest and lock digests, validated backups, old/new state-file bytes or
absence, and identities/digests of affected cache entries. Publish individual
package entries atomically, then the exact state file only after the selected
graph verifies. Keep the operation record until the manifest/lock pair, every
required package and the state file agree. Readers never execute through a live
or interrupted operation, even if the manifest and lock already match each other.

`panack deps restore [--offline]` is the recovery command. After establishing
that no live writer owns the operation, inspect the recorded states. If both
manifest and lock match the new pair, finish materialising that pinned graph and
publish its state. If they match the old pair or a recorded mixed pair, restore
the old pair and materialise its pinned graph before publishing old state.
For first-lock creation that leaves the manifest unchanged, retain a fully
published new lock and restore those pins; if no new lock was published, remove
only recorded staging and leave the project unlocked, with explicit `deps lock`
guidance. This exception does not apply to `deps add` on an unlocked project:
there, absence is the recorded old lock state. Complete the addition only when
both new manifest and new lock match. Otherwise restore the old manifest and
absent lock, removing only recorded outputs, including a new lock/state belonging
to that incomplete addition. A new lock paired with the old manifest is therefore
a rollback, not permission to retain the newly selected dependency. No recovery
resolves a floating ref or accepts new source bytes.

Replaced package entries may no longer represent the old graph, so restoring
metadata backups alone is not success. Reverify or restore the selected graph's
contents, respecting offline policy, before writing its state. A package entry
that no longer matches a recorded publication digest, or manifest/lock files
outside the recorded old/new states, indicates external change: refuse automatic
recovery and give manual reconciliation guidance. Offline recovery can remain
blocked if the required pinned bytes are unavailable; retain the record and do
not run the application. Do not delete unrelated packages or user files.

Without an operation record, absent/stale state beside present packages does not
establish an interruption. Report it as unverifiable state and require explicit
restore, which revalidates/rebuilds the locked graph and publishes state last.
Default `run` never treats unrecorded corruption as a successful interrupted write.

Normal failure/signals clean owned staging and release the per-project lock.
Uncatchable interruption leaves an actionable recovery record. Do not reclaim a
lock held by a live process; the implementation must test stale-lock recovery and
concurrent `add`/`run`, not rely on best-effort shell cleanup. Cross-project global
caches and a general transaction service are not part of this work.

## Failure experience

Reuse the package tool's structured diagnostics. Each failure names the selected
project and relevant dependency, explains the known cause and offers a command
that is valid for that state. Examples to verify during implementation:

- No current-directory manifest: `No panack.json in this directory. Run panack init
  in an empty project directory, or select a manifest with --project PATH.`
- Missing lock with `--locked`: recommend explicit `panack deps lock`; do not
  silently create it or recommend update when no lock exists.
- Missing dependency in frozen mode: recommend `panack deps restore`, retaining pins.
- Offline cache miss: identify the missing locked source and explain that online
  restore is needed; do not label it corruption.
- Toolchain mismatch: identify required/current versions and the supported install
  command, without modifying the user's installation.
- Invalid bundle or archive digest: identify the integrity failure; do not suggest
  `deps update` as a generic repair for potentially altered content.
- Missing optional Git executable: explain that it is needed for this cold Git
  acquisition, not ordinary warm runs or bundled projects.
- Nonempty init destination, conflicting alias, interrupted transaction and port
  already in use: preserve user files and explain the next concrete action.

## Architecture and finite delivery plan

The package tool owns initialisation, manifest edits, bundle resolution, lock
policy and preparation. The launcher owns command dispatch, installation discovery,
argument forwarding and process lifecycle. The compiler consumes the existing
resolved descriptor and retains its independent containment checks. Implement
new package logic in Panackelty; do not add a Node/Python project manager.

| Batch | Deliverable | Evidence required before integration |
| --- | --- | --- |
| 1: Portable bundles | Catalogue/source kind and lock encoding; shipped crawl package and transitive HTTP identity; staged native layout | Relocated consumer, cross-platform source hashes, modified bundle rejection, unknown source/name errors, unchanged local/archive/Git contracts |
| 2: Create and add | Default starter, two maintained examples, dependency-add forms and coherent manifest/lock/state mutation | Exact generated files, nonempty/name/alias refusals, cwd versus explicit-project paths, absolute-to-relative storage, preserved pins, recovery at every package/state publication boundary and simultaneous operations |
| 3: Prepare and run | Current-directory command selection, first-lock/restore policy, locked/offline/frozen modes, help and diagnostics | Matrix above, no app start on failure, no warm dependency network, argument/stdin/stdout/exit/signal parity |
| 4: Installed journeys and guides | Installer conclusion, concrete consumer download, updated complete guides and release packaging acceptance | Fresh supported installation, HTTP responses/counts, standalone crawler records, relocation, offline rerun and failure recovery |

Provisional implementation size: medium-to-large, about 3–4 substantial PRs,
combining adjacent batches when the reviewed diff is manageable. The schema and
interruption work drive uncertainty; there is no fixed hours promise. This design
batch is documentation only. Do not begin runtime/compiler work or reopen accepted
ergonomics, concurrency or parser performance merely because they underpin a demo.

## Acceptance and stopping condition

Run the journeys against a staged native distribution on supported Linux and
macOS, outside the compiler checkout and with a fresh user/project location.
The release gate repeats the installed-consumer journey against the published
candidate bytes before website promotion. Development staging is not installed
as the user's stable release. Check actual output and filesystem/network effects,
not just command exit success.

Acceptance covers: default Hello World; HTTP uptime/count with expected failures;
standalone crawler JSON Lines and nonzero incomplete-crawl exit; project and
installation relocation; fresh/warm/offline runs; an acquired consumer with a
locked remote dependency; initial locking; pinned Git after a moved ref; missing
Git on cold versus warm runs; changed manifest/bundle/archive; interrupted add;
concurrent mutations; wrong release; application arguments, streams and signals.
Inject interruption before/after each manifest/lock replacement, each package
publication and state publication. Verify old-pair recovery with new cache entries,
new-pair completion with missing/stale state, first-lock publication, external
edits, offline recovery failure and refusal to execute until consistency returns.
Include every interruption boundary in `init my-tool` followed by `deps add http`
with no previous lock, especially old manifest plus new lock and new manifest
plus absent lock. Both must recover the old unlocked project rather than leave a
lock for a dependency the manifest does not declare.
Local fixture servers provide deterministic network and failure oracles. No general
real-site crawler benchmark or new performance target is added.

Use focused package/launcher/installer and consumer checks for each batch, reusing
unchanged compiler and parser evidence. Run broader checks only for actual shared
behaviour affected, plus existing hosted/release gates. Record setup commands and
observed manual interventions, so extra steps cannot be hidden by a prepared cache.

RM#163 is complete when a new reader can follow the documented install/create/run
journeys using the shipped release, dependencies remain reproducible, failures
have verified remedies, and the guides match those commands. Website content can
be prepared in advance using finished release prose; publication waits until
alpha.17 has been released. Published article changes remain separately reviewed.

## Design review

Independent review on 18 December checked the current installer/package facts,
proposed command flow and both release-scope records. Two findings were addressed:
package-state publication is now part of interruption recovery with an explicit
recovery command and boundary tests; filesystem add arguments now have defined
cwd resolution, manifest-relative storage and relocation limits.
Follow-up review separated ordinary first-lock recovery from adding to an unlocked
project. The latter explicitly treats absent lock as the old state and rolls back
mixed publication. The curated crawler also includes its own local site companion
so its complete installed journey does not require compiler test fixtures.
Final independent review approved the revised design with no remaining material
findings. Implementation must still pass the acceptance cases above.
Documentation and local-link checks pass. These are design checks, not evidence that the new
commands or recovery implementation already work.
