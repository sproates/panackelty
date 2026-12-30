# Using the toolchain

## Manage installed versions

Alpha.17 supports version management after
establishing a managed installation with the supported installer:

```sh
panack toolchain install 0.1.0-alpha.17
panack toolchain list
panack toolchain use 0.1.0-alpha.17
```

These commands require a release supporting the management protocols.
Alpha.17 is the first published release with that support. `install` obtains and retains the
version without changing the default. `use` selects an already verified version
for subsequent commands and never downloads anything. Installed applications keep
their pinned runtimes. Repeating `use` does not change selection history.

Use `install VERSION --offline` only when that exact runtime has already been
verified from the official release source. A local archive installed with the
installer can be selected, but needs an online official install before it qualifies
for offline official acquisition. Missing or altered inputs fail without selection.

`list` is local. It shows default, previous and explicit-install status, active
applications declaring that version, and official or local provenance. Legacy
copies without receipts appear as unrecorded and cannot be selected. `panack info
NAME` provides the individual application's details. Versions use exact stable or
alpha identifiers; aliases such as `latest` are not accepted.

To discover releases or update to the newest release in a channel:

```sh
panack toolchain list --available
panack toolchain list --available --channel stable
panack toolchain update
panack toolchain update --channel alpha
```

Without a channel, a stable selection follows stable releases; an alpha selection
includes alpha releases and stable successors. Ordering uses version components,
not publication dates. Drafts and other prerelease channels are excluded.
`VERSION` and `--channel` cannot be combined. Offline update requires an exact
version; cached discovery pages never establish which release is newest.

Available listing checks that the platform archive and checksum are advertised
at the official distribution paths. It reports missing assets and explicitly
labels protocol eligibility as requiring acquisition: the release API does not
advertise the archive's management protocol. Acquisition verifies the archive and
protocol before selection. If the newest release cannot be used, update reports
that failure instead of quietly falling back to an older release.

Discovery contacts the public GitHub API only when explicitly requested. Network,
rate-limit, invalid metadata and pagination-limit failures preserve selection;
listing produces no partial catalogue. Discovery is bounded to 80 pages of 25
releases and 1 MiB per page. Normal invocation, local list and use stay offline.

To acquire and select a particular newer release, use:

```sh
panack toolchain update 0.1.0-alpha.17
panack toolchain rollback
```

Update refuses a downgrade, including if another command selects a newer version
while acquisition is in progress. `update VERSION --offline` requires that exact
official runtime to be cached and verified. Repeating an equal update preserves
history. Rollback selects the retained previous toolchain while preserving all
currently installed applications; repeating it toggles the two selections.

If a diagnostic says selection committed but the `current` projection failed,
run the stated `panack toolchain use VERSION` to repair it. Do not repeat rollback
as a recovery step, since it would change the selection again.

Stop tools and their detached background work before reclaiming runtimes:

```sh
panack toolchain uninstall 0.1.0-alpha.17
panack cleanup
```

Uninstall refuses a selected or previous runtime, an application runtime pin,
active or uncertain use, unfinished preparation, or legacy/unrecorded state.
A refusal preserves explicit-install intent. Cleanup retains explicit installs;
uninstall can remove that intent only when no other root retains the version.
Legacy protocol-2 releases remain listed as unprotected and non-reclaimable.
An interrupted retirement can be retried when surviving files are unchanged.
Changed files are preserved for inspection.

Migration from protocol 2 requires the installer flag `--migrate-managed-state`,
after stopping legacy tools, installers and background work. If the installer
reports an interrupted migration, repeat the same verified archive and arguments
with `--recover-managed-state` after stopping all relevant processes. Recovery
checks the journal's exact committed state; never remove permanent legacy barriers
or clear uncertain execution roots based on process IDs or age. See the
[recovery contract](../internals/PROTECTED_ENTRY_COORDINATOR.md#migration-and-recovery).

Use `panack toolchain --help` for the implemented forms and see the
[exact-command contract](../internals/EXACT_TOOLCHAIN_COMMANDS.md) and
[update/rollback contract](../internals/TOOLCHAIN_UPDATES_ROLLBACK.md) for limits.

### Recover after an interrupted invocation

If a launcher was killed and cleanup reports uncertain execution roots, first
stop your tools and any background work they started. Then run:

```sh
panack toolchain recover
panack cleanup
```

Recovery checks operating-system lifetime locks, so it refuses a record while a
surviving child still holds it. It never decides that a process has stopped merely
because its PID is missing or old. Once the final holder exits, recovery archives
the complete record and leaves your selected toolchain, application registration
and application files unchanged. Cleanup is a separate step to reclaim eligible
files. Retrying recovery is safe, including after recovery itself was interrupted.

This requires a recovery-capable protected installation. Previously installed
development bootstraps remain immutable; selecting a newer runtime does not add
this capability to them. Older unmarked records, incomplete or edited records,
and interrupted installation/mutation locks are preserved with an error. There
is no force option. Standalone source-checkout application leases retain their
existing manual recovery boundary.

Recovered records remain under the installation's `recovered-invocations`
directory for inspection. They no longer prevent cleanup. Programs that deliberately
close inherited descriptors cannot be tracked this way, which is why stopping
detached background work remains necessary. See the
[invocation recovery contract](../internals/INVOCATION_RECOVERY.md) for exact limits.

## Use the toolchain

Panack source files use the `.panack` extension. Compiled programs use `.bc`.

Alpha.17’s `panack compile` produces only v10.
The same writer handles source execution, checks and source maps.
Remove any old `PANACKELTY_EXPERIMENTAL_TYPED=0` setting before using the
launcher. Its VM accepts only v10; recompile older saved bytecode
from source using the matching compiler and standard library. The published
alpha.16 toolchain still emits v9. Keep that older toolchain to run its saved
artifacts; bytecode compatibility across releases is not promised.

```sh
# Type-check without producing bytecode
panack check hello.panack

# Compile beside the source, or choose an output path
panack compile hello.panack
panack compile hello.panack -o hello-release.bc

# Run source or verified bytecode
panack run hello.panack
panack run hello.bc

# Inspect the generated instructions
panack disasm hello.panack
panack disasm hello.bc
```

Arguments after the input path are passed to the program.

### Incremental compilation

Use `panack compile --incremental hello.panack -o hello.bc` to reuse work across
separate invocations. `panack check --incremental hello.panack` uses the same
private cache. Panack chooses the storage directory and exits after each build;
there is no watch process to manage. Missing or unusable cache data falls back
to fresh checking. See [the reuse boundaries and measurements](INCREMENTAL_COMPILATION.md).
Incremental compilation is available from alpha.16.

### Explain checked types, guarded conversions, subtraction and effects

```sh
panack explain example.panack --function remaining
```

The explanation query shows inferred local types and their checked initializer
evidence, proof-bearing conversions into guarded types, checked array
`map`/`reduce` callback contracts, and why a `Nat` subtraction is proved or
unproved, using the checker's actual constants or guard bounds and their source
locations. It also explains how array elements, conditional results and match
arms combine into a checked result type, and local
call and await effect boundaries, including why pure or
async code rejects a call, and reports whole-program acceptance separately. Unproved does not
mean a runtime failure was demonstrated; unsupported explanations remain explicit.
A body type error in another function need not hide valid local effect evidence;
global declaration type errors still make it unavailable. Original diagnostics and
whole-program rejection are preserved. The command does not execute your program. See the
[query contract and example](COMPILER_EXPLANATIONS.md) for scope and limits.

### Locate an instruction in its source

Compile with an optional map, then validate a function/instruction location:

```sh
panack compile hello.panack -o hello-mapped.bc --source-map hello.pmap
panack locate hello-mapped.bc --source hello.panack --source-map hello.pmap --function main --instruction 0
```

Use fresh output filenames. Lookup recompiles the exact source closure and
accepts the pair only if both artifact and map match; stale or missing evidence
returns `source-map: unavailable`. The map is separate from the executable.
Sidecars contain complete source text, including imports and comments. Read the
[trust, privacy and compatibility contract](SOURCE_MAPS.md) before sharing
one. Automatic source-aware runtime errors remain future work.

## Locked local dependencies on next

Projects with dependencies require `panack.lock.json`. `panack run` creates it
when missing, or you can prepare it explicitly before verification:

```sh
panack deps lock --project panack.json
panack check --project panack.json
panack run --project panack.json
```

Local directories are used in place; edits to their source files are live.
Local `.tar.gz` dependencies are verified and extracted under `.panack_modules`.
Changed manifests or archive bytes require `panack deps update --project
panack.json`. Add root dependency aliases after the manifest path to restrict an
update to those dependencies and their required subgraphs. Changes outside that
selection are refused. The lockfile is stored beside the selected manifest;
the generated `.panack_modules` cache is stored in that same directory.
Run `panack deps --help` for the command reference.

`panack deps restore --project panack.json --offline` verifies the locked local
archives and rebuilds missing or corrupt materialization without rewriting the
lock. Check and compile only verify the existing lock and cache. Run can create
a missing lock and restore genuinely missing files, without changing existing
pins or replacing altered files. `--frozen` requires complete preparation;
`--locked` requires an existing lock, and `--offline` forbids network acquisition.
A project without dependencies needs no lock for check/compile; run creates one
for a consistent project workflow. See [dependency addition and run modes](PROJECTS.md).

### Package diagnostics on next

Package failures explain what happened, why the operation cannot proceed and
what to check or do next. They include an error-family code, the project,
operation, failed phase and available dependency context. Transitive failures
show the declaring chain. Failures go to stderr with status 1; successful command
output is unchanged.

A corrupt cache calls for explicit `deps restore`, which preserves
pins. An integrity mismatch requires investigation: recover the
original content before deliberately accepting an update. Git failures include
exit status and the requested identity, but do not expose raw stderr or pretend
an ambiguous failure proves a particular server problem. See the
[verified diagnostic examples](../design/PACKAGE_DIAGNOSTIC_EXAMPLES.md) for real
messages and tested recovery commands.

### HTTPS archives on next

Use an HTTPS archive declaration such as
`"utilities": {"archive":"https://example.org/utilities.tar.gz"}`. The archive
must contain `panack.json` at its root and obey the same extraction limits as a
local archive. URLs and redirect targets cannot contain credentials, queries or
fragments. Up to five HTTPS redirects are allowed; the lock retains the original
URL and compressed SHA-256.

Initial `deps lock` or an unlocked first run downloads and verifies the package.
Later `deps lock`, check and compile only verify existing state. Run restores
missing entries at the existing pins. `deps restore` reuses a
verified cache or downloads the pinned bytes when repair is needed. Changed
remote bytes fail without changing the lock. Use `deps update [ALIAS...]` to
accept a deliberate change; unselected remote dependencies retain their pins.
`deps restore --offline` requires verified remote entries already in the cache.
It can still restore local archives from their declared paths.

### Git dependencies on next

Declare a dependency with an HTTPS repository URL:

```json
"utilities": {
  "git": {
    "url": "https://example.org/utilities.git",
    "ref": "v1.2.0",
    "subdir": "packages/utilities"
  }
}
```

`ref` may be a branch, tag or full commit ID. Omit it to select the remote
HEAD during explicit lock/update. Omit `subdir` for a package at the repository
root. Abbreviated object IDs and revision expressions are rejected; disambiguate
branch/tag names with `refs/heads/...` or `refs/tags/...`.

Install Git 2.29 or newer on PATH for initial acquisition and cold restore.
Git runs with private configuration and no credential helpers, hooks or filters.
Use a direct HTTPS URL without credentials, query or fragment; Git redirects
are rejected. TLS verification stays enabled. `CURL_CA_BUNDLE`, when set by the
caller, supplies the trusted certificate bundle for both archive and Git transport.

The lock pins a full commit. Moving a branch or tag changes nothing until
`deps update`. Restore fetches only that commit; an unavailable commit fails.
Verified warm and offline commands do not invoke Git or access the network.

Packages from one repository commit share a snapshot under
`.panack_modules/.sources/<source-key>`. Relative sibling dependencies may stay
within that snapshot; they cannot read outside it. Shared packages in a diamond
resolve to one physical root. If a selective update would give the same package
two different roots, it fails without changing the lock; update the affected
root aliases together. A package's imports cannot follow links into a sibling's
private files.

Snapshots are limited to 16,384 entries and 256 MiB expanded content. The fetched
Git pack has no pre-fetch byte quota. Cross-source acceptance and final installed
workflow acceptance remain subsequent programme work.

## Diagnostic colours

Compiler errors and non-interactive explanations can use terminal colours to
separate error labels, diagnostic headers, carets and explanation labels. Source
text, positions, message wording and exit status are unchanged. Colour is never
the only indication of an error: the `error:` label and caret remain present.

```sh
panack check program.panack
panack check --color=never program.panack
panack explain --color=never --text program.panack --function main
panack explain --color=always --text program.panack --function main > explanation.txt
NO_COLOR=1 panack check program.panack
```

Place `--color=auto|always|never` immediately after `check`, `compile`, `run`,
`disasm` or `explain`, before options such as `--project`, `--incremental`,
`--source-errors` or `--text`. Repeated leading colour options use the last value.
Arguments after the input file are not inspected or rewritten.

- `auto` is the default. Each output stream must be attached to a supported
  terminal and `NO_COLOR` must be absent. Redirecting stdout does not disable
  colours on a terminal stderr, or vice versa.
- `always` explicitly enables colours in these human-readable reports, including
  redirected reports, and overrides `NO_COLOR` and terminal detection.
- `never` keeps these reports plain everywhere.

An empty `NO_COLOR` also disables automatic colour. Empty, `dumb` and unrecognised
`TERM` values default to plain text. The supported families are ANSI, Linux,
VT100/VT220, xterm, screen, tmux, rxvt, st and WezTerm. Styling uses the terminal's
own red/cyan palette and bold emphasis, with no background colours. Other terminal
setups can use an explicit override.

The first delivery covers compiler-driver errors and text explanations. It does
not recolour program stdout/stderr, JSON, bytecode, source maps, package-manager
messages, native VM failures or the interactive explorer. VS Code's captured
compiler diagnostics remain plain. `--text` chooses a report rather than the
interactive interface; combine it with `--color=never` when plain text is required.

This implementation follows alpha.20. Its [delivery record](../roadmap/records/terminal-diagnostic-colours.md)
tracks candidate acceptance and the compiler-seed/release prerequisites; the
published alpha.20 toolchain is unchanged.
