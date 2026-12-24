# Package tool

`http_release.panack` validates official HTTP release and asset identities. The
application parser separates command syntax from installation authority: ordinary
admission rejects reserved names, while dedicated HTTP preparation accepts the
single official package/command shape. The manager binds the publisher receipt
into the application revision before granting the reserved command. See
[independent HTTP ownership](../../docs/internals/INDEPENDENT_HTTP_TOOL.md).

`app-source-cached` copies a verified retained application's source and restored
dependency cache into private staging, checking whole-revision and copied-source
digests before publication. Offline HTTPS install/update selects an exact original
URL and archive digest; see [the acceptance record](../../docs/internals/APPLICATION_OFFLINE_HTTPS.md).

`toolchain_versions.panack` compares canonical stable/alpha versions without host
numeric conversions. The internal `toolchain-compare` operation supplies update
ordering; the adapter checks both before acquisition and under its mutation lock.

The toolchain manager also reuses `app-hash`/`app-verify` for runtime tree receipts.
Its shell adapter separately checks executable permissions and management
capabilities; the tree digest records paths, entry types and contents, not modes.

The shell adapters share `scripts/manager.sh` for protocol-2 generation validation
and publication. `manager-install.sh` owns migration; `bootstrap-dispatch.sh`
selects versioned `dispatch.sh`, which leases core invocations. Package manifests,
archive acquisition and compilation policy remain in Panackelty. See the
[manager contract](../../docs/internals/SHARED_MANAGER_FOUNDATION.md).

`application_runner.c` is the native process adapter for installed tools: signal
forwarding, child wait/reap and observed-exit lease release. It owns no manifest,
acquisition or compilation policy. The Panack tree scanner emits per-entry
identities for [resumable cleanup](../../docs/internals/APPLICATION_LIFECYCLE.md).
`invocation_lease.h` contains the adapter's OS lifetime-lock, record-validation and
atomic archival operations for [interrupted invocation recovery](../../docs/internals/INVOCATION_RECOVERY.md).
Descriptors 6/7/8/9 are reserved respectively for a nested invocation's outer
lifetime, saved project stdin, admission and the current invocation lifetime.
Manifest, dependency and compilation policy remain in Panackelty.

`application_metadata.panack` validates application command metadata;
`applications.panack` acquires a root archive, restores the publisher's locked
graph within its boundary and emits one compiler descriptor per command. The
installed shell adapter owns only process/filesystem publication. The
[application contract](../../docs/internals/APPLICATION_INSTALLATION.md) records
runtime retention, atomic registration and validation. No compiler or VM policy
is duplicated here.

`main.panack` is the independent Panackelty package-tool entry point. Make
builds it as `build/tools/panack-packages.bc` with the saved compiler seed.
Package-tool source edits rebuild that artifact only. The launcher routes
project commands through the tool, which writes a temporary schema-1
resolved-project descriptor for the compiler.

JSON parsing and descriptor records live in `src/project_model/`. Active package
manifest policy lives in `manifest.panack` here. The old shared manifest parser
remains frozen as compiler input to preserve the existing bootstrap artifact;
package commands do not call it. Removing that unused copy requires a separately
reviewed compiler/bootstrap cleanup, not a new package feature. This
directory owns package command behaviour, lock handling, source acquisition,
archive parsing and cache policy. It must not import compiler
implementation modules. The compiler treats the descriptor as untrusted input
and keeps its own package-root identity and source-containment checks.

Local directory dependencies remain live at their declared paths. Local tar.gz
archives are streamed into private staging directories, verified, and published
under the application's .panack_modules directory. Generic host adapters provide
confined filesystem operations, zlib decompression and OpenSSL SHA-256. Panack
owns tar parsing, Unicode collision checks, graph resolution, lock serialization,
selective updates and canonical tree hashes.

Run `panack deps lock --project panack.json` to create a lock. Use
`deps update --project panack.json [ALIAS...]` for deliberate changes and
`deps restore --project panack.json [--offline]` to rebuild materialization
without changing the lock. Ordinary project commands only verify existing state.
HTTPS archives use the same extraction and verification pipeline, fed by bounded
`http/stream` reads. Redirects and lock/cache policy stay in Panack; libcurl supplies
verified TLS. Offline restore requires an already verified remote cache. Git
refs and full commits are integrated through the same explicit command lifecycle.

Publication is atomic for each individual cache entry. Graph validation precedes
publication; a failure partway through publishing several entries requires
restore. It never makes a partially extracted package visible to the compiler.
P02 acceptance is recorded in `docs/design/PACKAGE_LOCAL_ACCEPTANCE.md`.

P03b adds controlled Git acquisition as internal Panack modules. `git_snapshot.stage_git_commit`
accepts an explicit absolute Git executable, a credential-free HTTPS URL, an
object format and a full commit ID. It returns an owned staging handle, source
key and canonical tree digest; the caller must publish or close that handle.
That low-level API does not read manifests or change graphs. P03c's `git_refs`,
`git_acquisition` and `git_cache` connect it to public commands, locks and shared
source caches. Package manifest records live here so Git fields do not change
the compiler's frozen project-model input. Ref resolution occurs only on explicit
lock/update; restore uses locked commits and prepare verifies existing snapshots.

Git 2.29 or newer is a native-tool dependency for this path. Before acquisition,
Panack queries the selected executable in an isolated environment and checks its
version; unrecognisable output is distinguished from an old version. Verified
cached packages and ordinary builds do not query or invoke Git. Git receives an exact
private environment and no inherited configuration. Raw blobs are extracted
without checkout filters, then copied and hashed in 64 KiB chunks. The entire
commit tree is validated before symlinks are created. The limits and acceptance
fixtures are recorded in `docs/design/PACKAGE_GIT_ACQUISITION_ACCEPTANCE.md`.

`diagnostic.panack` owns structured package problems, labelled dependency context
and terminal-safe rendering. Codes are assigned at detection boundaries; the
command boundary renders the cause, relevant paths, explanation and recovery guidance. Internal phase labels are not displayed. `input_diagnostic.panack` adds package JSON explanations and line/column locations without changing the shared compiler parser.
Cache verification keeps its original failure instead of collapsing missing and
corrupt state. Git modules return structured package problems so process, reference, content
and link failures retain their codes and recovery guidance. Git process status
is retained without raw stderr; ls-remote status 2 means no matching reference,
while other exit statuses do not establish a network or authentication cause. The
[verified examples](../../docs/design/PACKAGE_DIAGNOSTIC_EXAMPLES.md) are checked
against public CLI fixtures, including execution of suggested recovery commands.

Archive parsing, extraction and tree verification also return structured problems.
The HTTP stream fold accepts a caller-owned error type, so an extraction failure
stops the download without becoming an HTTP protocol error. Filesystem access
failures retain their host cause and path; a tree checksum mismatch remains
distinct from changed compressed archive bytes.

Diagnostic explanations belong at the point that knows the cause. Use
`explain_problem` when the general error family cannot explain a particular
failure accurately. Do not list competing known causes in one message or turn
a failed Git exit status into an invented network diagnosis.

`command_diagnostic.panack` validates operations and arguments before package
files are accessed. A selected update requires an existing lock before resolving
dependencies. Input reads retain filesystem causes and explicit byte limits;
graph conflicts carry both package locations and versions where available.

P04a's [source audit and acceptance](../../docs/design/PACKAGE_DIAGNOSTIC_ACCEPTANCE.md)
accounts for every package module and records the completed diagnostic boundary.
HTTP redirects reject unsupported schemes before another request, distinguish
known destination failures and never print server-supplied redirect values.
Checksum-verified official HTTP acquisition alone permits signed HTTPS queries
at the exact GitHub release-asset host, after an exact official versioned source
URL. Generic package URLs retain their query prohibition and all redirect limits.

The package entry point owns `panack deps --help` and the equivalent
lock/update/restore help forms. Help returns before project input is accessed.
The shell launcher adds package-command discovery to compiler help without
changing or rebuilding the compiler artifact. Installed workflow acceptance is
recorded in the [P04b checklist](../../docs/roadmap/records/dependency-management--idea.md#p04b-installed-workflow-acceptance).
