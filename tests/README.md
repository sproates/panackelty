# Tests

`sh tests/worker_foundation.sh` checks reusable native task identities, scope
supervision, typed outcomes and join claims, stale completion rejection,
allocation failures and saved generic async/worker paths. The
manual `application=worker-foundation` profile runs it on Linux/macOS. This is
an internal PW1 prerequisite, not public source worker acceptance.

`sh tests/map_access.sh` checks Map snapshots, optional lookup, native ownership,
generic inference/rejection, intrinsic cache tags and the grouped-order replay.
The manual `application=map-access` profile runs the focused gate on Linux/macOS.
The normal functional runner includes `map_access`; native modules include the
selected `map-access` contract.

`sh tests/checked_numeric.sh` checks exact Rat-to-Nat conversion, native type
defence and privacy, the compiler seed, retained rational behaviour and the stock
report with numeric quantities. The manual `application=numeric` profile runs it
on Linux and macOS. The normal functional runner includes `checked_numeric`; the
native module suite includes `checked_numeric_contracts`.

`sh tests/application_pack_lock.sh` checks publisher/recipient agreement for
dependency-free applications with absent, current, stale and refreshed locks.
It verifies that refusal writes neither archive nor checksum and leaves the
lock unchanged, then runs the recipient restoration policy on the corrected
archive. Build with `make native package-tool` first. The publishing suite includes
this regression; the manual `application=pack-lock` profile runs it alone on
Linux and macOS, without installation, network acquisition or full verification.

For documentation repairs backed by accepted executable evidence, the manual
profile's `application=documents` route runs document/link and workflow-contract
checks only. Select it after reviewing the diff and identifying the evidence
being reused; it does not execute examples or replace checks for changed code.
The [B5 replay record](../docs/roadmap/records/idiomatic-b5-replay.md) demonstrates
that distinction. Every product profile job is excluded from this selection.

For the selected B3 composition lessons, run `sh tests/composition_examples.sh`.
It checks source/saved timing, gzip and HTTP stream/body examples, a controlled TLS
failure, boundary-test mutation and diagnostic repair. The manual profile's
`application=composition` route runs this focused gate on Linux and macOS.
Application-wide evidence is reused as recorded in the
[current teaching ledger](../docs/roadmap/records/idiomatic-coverage-current.md).

VS Code support has an isolated [extension test suite](../editors/vscode/DEVELOPING.md#maintain-and-test).
Run `npm test` in `editors/vscode` for TextMate scope checks and source-corpus
tokenization, then package and run `npm run test:editor` for VSIX installation
and real editing behaviour. These checks do not build the compiler or run full
validation. Node is used here for VS Code’s own extension/test ecosystem.

`sh tests/developer_tools.sh` checks the complete developer-tools project from
source and verified saved bytecode, pattern cases, package relocation, discovery
bounds, subprocess streams/termination and repeat/changed/failing builds. It is
registered through the async-stdlib example suite; ordinary CLI/package prerequisites are sufficient.


`sh tests/html_crawl_docs.sh` extracts the complete HTML/crawl guide programs,
creates projects with the actual packages, and checks source and verified saved
bytecode against a local Panackelty HTTP server. It covers decoded text, missing
matches, duplicate discovery, robots denial and invalid input. Build the ordinary
CLI/package tool, `build/tools/http-server.bc` and `build/vm/http_client` first.
This focused command is independent of the full compiler/runtime suite.

`sh tests/managed_launch_profile.sh` measures managed launch operations and counts
selected external utility invocations in a separate untimed run. It uses a
disposable installed runtime; see [method and limits](../docs/internals/MANAGED_LAUNCH_PERFORMANCE.md).
`tests/manager_permissions.sh`, included in `make manager-check`, verifies grouped
path checks and failure refusal.

`sh tests/http_startup_profile.sh BUNDLED_HOME INDEPENDENT_HOME NEW_RESULTS_DIRECTORY`
compares published HTTP selections in disposable managed homes, with direct VM
controls, alternating samples and a checked first HTTP response. Installation is
outside the timed path. It also records separate component probes and untimed
utility counts. This optional diagnostic is not a full-suite gate and sets no
performance threshold; see [setup, results and limits](../docs/roadmap/records/http-startup-comparison.md).
`tests/http_dispatch_profile.sh` alternates baseline and candidate adapters in one
disposable runtime and restores its original files. `tests/application_admission.sh`,
registered in `make manager-check`, checks malformed current/pinned registries,
legacy admission and revalidation after mutation/lease gates are acquired.

`make install-run-acceptance` joins the packaged terminal installer, fresh-shell
PATH discovery, author/recipient project publication, stateful HTTP service and
application lifecycle in temporary homes. It reports bounded startup/storage
observations without imposing performance thresholds. See the
[acceptance evidence and remaining gates](../docs/internals/INSTALL_RUN_ACCEPTANCE.md).

`make protected-entry-check` builds the native supervisor and runs deterministic
protocol-3 coordinator fixtures: selection races, interruption, idle/blocked
maintenance, malformed records and process behaviour. See the
[evidence and activation limits](../docs/internals/PROTECTED_ENTRY_COORDINATOR.md).
It also checks invocation lifetime locks, live orphan/descendant refusal and
record archival. `tests/invocation_recovery.c` injects death after an atomic
retirement and a competing recovery at normal cleanup's unlink boundary.
Installed acceptance covers direct source, project run and named applications,
plus the frozen pre-recovery bootstrap fixture's conservative fallback.

The toolchain suite includes exact updates, rollback, postcommit recovery and
concurrent selection ordering. `toolchain_versions_unit.panack` checks stable/alpha
comparison, large components and invalid identifiers through the normal probe runner.

`make toolchain-check` tests exact install/use/list with complete installed
artifacts, controlled official-download fixtures, offline provenance and selection
failures. It does not require network access or modify the user's installation.

`make manager-check` tests installed shared-generation dispatch, legacy migration,
application publication, core leases and interruption recovery in temporary homes.
The [acceptance record](../docs/internals/SHARED_MANAGER_FOUNDATION.md) describes
fault injection, the frozen v1 installer fixture and remaining platform limits.

`make application-check` tests application archives and named dispatch, including
local TLS acquisition and lifecycle update/cleanup, signals and interrupted
retirement recovery. The TLS fixture also covers pinned offline HTTPS source
reuse, cached remote dependencies, no-network assertions, recovery-copy fallback,
corruption refusal and cleanup expiry, repeated through the relocated CLI.
`sh tests/application_recovery.sh` covers exact offline
repair, rollback, quarantine and recovery-copy retirement. Its cases also run
through the relocated distribution. `sh tests/application_installed.sh` checks the actual
installed inventory and relocated CLI using already-built VM/compiler/helper
artifacts. The [acceptance record](../docs/internals/APPLICATION_INSTALLATION.md)
describes its boundaries. Manifest validation also runs through
`tests/runner/package_manifest_unit.panack`.

The source policy permits only the named optional third-party comparison scripts
under `tests/comparisons`; it still rejects other interpreter sources and caches.
The isolated native environment includes `curl`, `ps` and `pgrep` for crawl
acceptance. `crawl_harness_diagnostics.sh` checks failure evidence and exit status
without compiling a fixture. Catalogue/lifetime failures print bounded captured
output, and nested crawl suites have separate validation-profile labels.
`project_stdin.sh` checks the actual launcher with a controlled VM under each
available shell, including `dash`: file/pipe input, EOF, closed stdin, cache
dispatch and child failure statuses. Both harness regressions own their temporary
directories and work before a compiler build.
The manual Validation profile workflow accepts `crawl_regression_trial=true`
to run policy/preflight controls and source/saved lifetime acceptance on Ubuntu
22.04, Ubuntu 24.04 and macOS 15. It retains fixture output, errors, server counts
and memory observations without running unrelated profiling campaigns.

`string_updates` and `string_updates_async` cover expression interpolation,
multiline whitespace and local updates in source and saved bytecode. Checker
cases cover effects, invalid targets, guards and malformed text. Lexer, source-map
and checked-body cache contracts cover nested strings, original coordinates and
fresh/restored bytecode parity.

`named_arguments` and `named_arguments_async` exercise declaration labels/defaults,
record destructuring and evaluation order through source and saved bytecode.
`named_arguments.sh` checks cache reuse, changed labels/defaults and positional-only
destructured parameters. Compiler suites cover invalid calls, guards, effects,
pattern scope and full-versus-cached effect diagnostics.

`ergonomic_values` and `ergonomic_values_async` cover Option defaults, contextual
records and updates, and direct callable invocation through source and saved
bytecode. Their diagnostic contracts are in the compiler checker and parser suites.
`ergonomic_values.sh` verifies cold/warm artifact parity, caller rechecking against
cached imports and invalidation after imported record layout and fallback changes.

Optional [bounded bytecode fuzzing](fuzz/README.md) exercises native decoding and
verification without executing input programs.

## Fixture inventory preflight

`sh tests/fixture_inventory.sh` checks example bookkeeping without building or
running the compiler. `make check` runs it before policy tests and native builds.
It compares top-level and namespace examples with their `.stdout` files and the
ordered example list in `functional/cases/runner_smoke/main.panack`, checks the
example count in `runner/main.panack`, and verifies the smoke transcript total
from its case/example/failure lists and failure-mode selection.

When adding or removing an example, update its expected output, the runner's
example count, and the smoke test's example list and total together. Run this
preflight before full validation. It reports exact stale entries and does not
rewrite expectations. Its bounded source reader rejects unsupported declaration
forms; intentional runner-format changes must update the reader and its tests.
It does not validate program behavior, arbitrary assertion logic, or all other
harness summary counts. The independent executable assertions and full
`make check` remain required.

`sh tests/fixture_inventory_test.sh` exercises additions, removals, namespace
examples, missing/orphan outputs, duplicate/order errors, stale counts and totals,
unsupported declarations, and rejection before the Makefile starts later phases.
All mutations run in a temporary checkout, including a path containing spaces.

The [website repository](https://github.com/sproates/panackelty-website) owns assembly, previews, published-release
acceptance and deployed-byte checks. [Panackelty Browser](https://github.com/sproates/panackelty-browser)
owns browser/runtime integration tests. Core retains native and runtime-bundle
contracts; `make check` requires neither Node, Playwright nor WASI.

The suites combine Panackelty probes, native C tests, shell harness checks,
and public CLI tests. The runner (`runner/main.panack`) includes selected success cases, examples and expected failures. The anonymous-
function cases exercise ordinary and async callbacks through source execution
and saved bytecode; CLI explanation cases also query anonymous body locations.
`make functional` also checks the self-hosted compiler driver and exercises
`runner_smoke` from source and saved bytecode.

The complete compiler-source fixture uses a [module progress watchdog](compiler_watchdog/README.md)
instead of an aggregate compilation deadline. Module passes and other compiler
stages each have a 90-second hang allowance; the enclosing 600-second process
limit is a final backstop. Failure evidence is retained under
`build/validation/compiler-watchdog` and archived by hosted validation.
`make compiler-watchdog-check` exercises deliberate stalls and recovery using
native test helpers, without changing the installed compiler or its seed.

`make semantic-impact-experiment` runs the bounded compiler-evidence prediction
experiment with Node 24+. It runs in pull-request Linux/macOS compiler CI; the
post-merge push keeps the full product suite and skips this same-tree experiment.
Native `make check` remains interpreter-free. See the
[experiment report](experiments/semantic_impact/README.md) for scope and reproduction.

Panackelty has six core validation paths, plus the repository policy and
isolated-environment proof:

- `unit` tests exercise implementation internals directly. Panackelty probes
  cover compiler, bytecode, VM, host and standard-library behavior.
  Small source snippets isolate internal behavior and failures.
- `harness` checks repository/CI policy, distribution, timing, seed rejection
  and fixture-runner failures using shell and native Panackelty subprocesses.
  Run `make harness`; see [HARNESS_MIGRATION.md](HARNESS_MIGRATION.md).
- `functional` tests treat the `panack` command as a black box. They compile or
  run complete `.panack` programs on the VM, capture their output, and compare it
  with the expected observable behavior.
- `native-check` uses only the native VM, compiler seed, and POSIX tools. It
  proves the stage-2/stage-3 fixed point and runs the success, failure, and
  malformed-artifact conformance corpus.
- `release-smoke` extracts and relocates the final download archive, then uses
  only that toolchain from a fresh working directory and a runtime-only `PATH`.
- `quick-start` verifies the packaged README's download checksum, installation,
  first program and exact transcript, upgrade, and removal instructions.

Run a level independently with `make unit`, `make functional`,
`make native-check`, `make release-smoke`, or `make quick-start`. Run the full
development validation with `make check`.
Each command prints its wall-clock duration and configured timing reference; an
over-reference run also prints a warning without hiding the underlying test
result. The current warning values are historical while GI#106 reassesses the
validation NFRs; a warning is not an acceptance decision.
The unit phase times `unit-impl`, including the native harness and Panackelty probes, and propagates any failure.

Locally, `make check` first runs policy checks and prepares the native test
executables. It then runs unit validation alongside the bootstrap proof. With
the default `VALIDATION_JOBS=4`, the unit suite receives three workers and
bootstrap receives one; `VALIDATION_JOBS=1` keeps those phases serial. The full
functional suite and quick-start/package checks still run afterward. This
changes phase scheduling only: every phase and assertion still runs. Hosted CI
continues to use its workflow-defined jobs.

For incremental work, use `make check-compiler`, `make check-bytecode`, or
`make check-vm`. Each runs the owning unit-test subtree plus representative
public-CLI workflows. The configured 15-second timing warning is a historical
comparison under GI#106 review, not a current acceptance gate. `make unit` runs
every internal test.

For a single Panackelty probe during a red/green loop, build the native VM once
and run the probe file directly from the repository root:

```sh
make native
sh tests/run_probe.sh tests/runner/compiler_lexer_unit.panack
```

This compiles the selected probe when its cache entry is missing or stale, then
executes all assertions in that file on every invocation. It does not run the
other probes, public-CLI cases, native contracts, functional suite or bootstrap;
use the relevant `check-*` target and ultimately `make check` for broader
validation.

`tests/run_probe.sh` caches compiled probe bytecode under `build/probes` (or
`BUILD_DIR/probes`). Its key covers the selected VM, compiler seed, runner and
dependency scanner, the entry source, and its static `stdlib/`, `project/` and
quoted relative import closure, including implicit `core.panack`. Added,
removed or changed dependencies invalidate reuse even if timestamps are
restored. An unfamiliar or unresolved import falls back to hashing all
Panackelty sources in the repository and selected standard library. Cached
bytecode has a checked digest; failed compilation and inputs changed during
compilation are never published. Every invocation executes the probe and its
assertions. Instrumented VMs have separate keys and build directories. `make clean`
removes the complete probe artifacts. The optional development compiler cache
is described below.

### Development compiler cache

`make compiler` uses `tests/run_probe.sh --incremental --compile` to produce
`build/compiler/candidate.bc`. Complete-artifact hits still skip compilation.
On a miss, the selected seed and VM enable checked-module reuse with their exact
identities. Ordinary probes do not opt in, even when a cache directory is present
in the environment. Test execution remains fresh.

Module payloads live outside the source tree under
`$XDG_CACHE_HOME/panackelty/compiler-probes`, or
`$HOME/.cache/panackelty/compiler-probes`. `PANACKELTY_COMPILE_CACHE_DIR` can
select another parent directory; a checkout/entry-specific subdirectory prevents
unrelated candidates from replacing each other's cache. An unavailable or invalid
cache falls back to ordinary compilation. Set `PANACKELTY_COMPILE_CACHE_TRACE=1`
to inspect compiler cache decisions on artifact misses; other compiler diagnostics
are not suppressed. `make clean` removes build outputs and complete artifacts,
but leaves this disposable external module cache. Delete its parent to clear it.

`make compiler-fresh` bypasses both caches and writes the same candidate path.
It is useful for a byte-for-byte comparison after an edit. Neither target changes
bootstrap proof or CI behaviour.

### Probe execution and shared suites

Nine heavy compiler suites keep their standalone `tests/runner/compiler_*_unit.panack`
entry points, with unchanged assertions in `tests/runner/compiler_suites/`.
The contracts suite runs standalone because its validation types would take the
combined program over the v10 nominal declaration limit. The other eight use two
shared artifacts: module bindings, loader confinement and package source limits share
`compiler_process_shared_unit.panack`, while the remaining five share
`compiler_shared_unit.panack`. Separating the process/workspace imports keeps
the artifacts within the unchanged v10 limit as compiler declarations grow.
Make prepares each artifact once, then uses the existing worker
pool to run each selected suite in a separate VM process. Selection is explicit;
an unknown or missing suite fails with status 2. Full and focused targets retain
their existing suite selections. Only compilation is shared, never test results.

To run one suite using the shared artifact:

```sh
PANACK_PROBE_GROUP=compiler_checker_unit \
  sh tests/run_probe.sh tests/runner/compiler_shared_unit.panack
```

The standalone checker command still works and compiles only its own import
closure. Changing any shared suite or transitive import invalidates the shared
artifact. `tests/unit/harness/compiler_shared.sh` proves exact selection, fresh
assertions, failure propagation, dependency invalidation and recovery from corrupt
or incomplete cached artifacts. Both commands are development checks; required
pre-merge, nightly and release validation remain unchanged.

The compiler integration driver and snapshot helper use the same cache; fixture
programs still exercise the public CLI. The shell harness compiles its runner
once per group and reuses it across isolated failure-injection scenarios.
Compiler probes schedule integration and contract checks first to avoid a long
final worker tail. Make-driven validation uses four workers by default; set
`VALIDATION_JOBS=1` for serial execution or choose a limit from 1 to 32. Setup
and fixture mutation remain serial. The worker pool buffers stdout/stderr and prints
results in the requested order, waits for every probe, and propagates failures.

### HTML and crawler validation scheduling

`make functional-groups` prepares the native fixtures and runs the document,
end-tag recovery, HTML foundations and worker/crawler groups. Full `make functional` includes this
target once. The original `sh tests/html_document.sh`, `sh tests/html_end_tags.sh`
and `sh tests/worker_dispatch.sh` commands still run their complete groups.

These groups schedule 46 independent suites/cases through one bounded Make pool.
`RUNTIME_VALIDATION_JOBS` accepts 1 to 4 and defaults to 2. Use 1 for a serial
comparison.

Use `make functional-groups RUNTIME_VALIDATION_GROUP=html` for the 40 HTML leaves
without workers/crawling, or `RUNTIME_VALIDATION_GROUP=foundations` for the eight
newly pooled suites: references, text, script, open tags, tree, topology,
attributes and page structure. The manual profiling workflow exposes the same
selections and defaults to `all`. The tokenizer remains outside this pool.

Use `RUNTIME_VALIDATION_GROUP=handles` for the five independent public-handle
leaves: values/ownership, privacy, products, recovered preparation and sections.
`sh tests/html_handles.sh` retains their complete standalone aggregate. The
shared program keeps 53 CLI selectors and adds one typed native ownership entry;
the native harness accepts that entry explicitly or standalone `main`.

The four-worker hosted experiment failed at the lifetime fixture's first source
checkpoint on Linux and did not reduce its elapsed time. Keep the default two
workers for hosted acceptance; larger settings remain available for explicit
diagnostic/local runs, not a claim of accepted higher-concurrency timing.
The focused `tests/html_check.mk` keeps its existing outer worker
pool and runs each nested group with one worker to avoid multiplying concurrency.
Recovery cases retain their original assertion blocks, selected individually so
the pool can schedule their compilation and execution independently.
Every scheduled suite runs even if another fails; any failure fails the group.
Each suite retains its own fixture workspace, HTTP peers and output assertions.
The catalogue partial-output case waits for an explicit server acknowledgement
of startup before its row assertion. It uses prepared bytecode; the row/failure
handshake and fixture response deadline remain unchanged.

Before scheduling HTML suites, the runner compiles `html_validation.panack` once.
This entry point imports 54 assertion/corpus/profile/generator/ownership modules.
CLI cases select one program per invocation; native ownership uses its typed entry.
Existing source/saved comparisons, counts, golden outputs, privacy failures and
oracle mutations are preserved.
The bundle shares compilation, not test results or runtime state. Its artifact
exists only inside the current run's private directory. Corpus/profile modules
expose their existing runner with explicit arguments; their standalone `main`
passes the same host arguments. `html_validation_test.sh` checks selection,
argument forwarding, standalone fallback and error propagation.

Direct leaf-script invocations retain their standalone source entry points.
Set `RUNTIME_VALIDATION_PREPARED=0` on a group run when investigating standalone
entry-point compilation. This is useful for relevant compiler/import changes;
ordinary parser assertion changes use the shared compilation by default. Files
mutated by negative compiler tests are never taken from the prepared bundle.
In particular, the references suite shares its immutable generators but still
compiles and reruns the changed generated fixture independently. Tree-suite
real-site projects retain their descriptor/import boundary and source/saved
success and wrong-oracle checks. Their compilations use the per-entry cache.

The catalogue, product and identifier applications each retain real project
source execution for a successful case and an application failure. Their complete
behavioural matrices use freshly compiled, verified bytecode. Every input,
golden output, error, streaming handshake and server-statistics assertion remains;
the matrices no longer repeat project loading for every case. The nested-section
application already uses this arrangement. This is deliberate source integration
coverage plus complete behavioural coverage, not a claim that every matrix cell
still runs through both launch modes.

A private cache outside the checkout survives for the duration of the group run.
Each source/project entry has its own cache directory, avoiding eviction when
tests alternate between programs. The compiler still checks source/import,
descriptor and toolchain identity and verifies artifacts. Runtime arguments,
fixture files, execution and assertions are never cached. The runner removes the
cache at completion; there is no persistent CI cache or download. Set
`RUNTIME_VALIDATION_REUSE=0` to measure the previous suite-local cache behaviour.

For measurements, set `VALIDATION_PROFILE_FILE` to an absolute TSV path and
`PANACK_VALIDATION_CALLS` to an existing absolute directory. The former contains
suite wall times; the latter records command kind, elapsed whole seconds, exit
status and source/artifact path in one file per invocation. Source/run timings
include compilation and execution; explicit compile and saved-bytecode calls
help distinguish those costs. Long-lived peers terminated during cleanup do not
produce completed-call records. The lifetime suite is timed only as a whole,
preserving the VM process tree used by its memory assertions. Nested suite
durations overlap their parents and must not be summed twice. Non-zero invocation statuses can be expected
negative cases; the enclosing suite determines whether their assertions passed.

`sh tests/validation_groups_test.sh` checks exact scheduling, concurrency bounds,
failure propagation, cleanup, command streams and cache routing with fixtures.
`sh tests/validation_cache_test.sh` checks reuse and dependency invalidation
through the real compiler. Neither substitutes for executing the full affected
groups after changing their harness.

The manual **Validation profile** workflow accepts `runtime_groups_trial=true`
to run only these groups on Linux and macOS. `runtime_workers` and `runtime_reuse`
control the comparison. It uses the release jobs' restricted native-tool PATH;
suite timings distinguish the assertion workload from clean native preparation.
The job has a 150-minute hang backstop with one worker and 90 minutes with two to
four, allowing the measured serial workload to finish. These are not performance
acceptance thresholds.
Command timings and runner identity are archived even on failure. Ordinary
pushes and pull requests do not start this measurement workflow.

The complete workflow builds the stage-2 self-hosted compiler once, before the
native oracle corpus. Oracle and functional compiler-driver checks and the
compiler program's compiled-output case reuse
that verified artifact, and the later bootstrap phase extends it to stage 3 for
the byte-identical fixed-point proof. Other programs are still compiled through
the public CLI before their bytecode output is checked. The ordinary proof runs in
the bootstrap phase. That phase also exercises a fresh seed refresh on a
temporary copy with an allowlisted `PATH`, independently of cached stages.
`seed_refresh.sh` uses a fake VM for fast unit/focused-compiler failure injection:
bad digests, hash failures, verifier/compiler failures, stage mismatches, runtime
and expected-output failures, signals, locks, symlinks, concurrent edits,
successful publication and an unchanged fixed point. See `bootstrap/README.md`
for the refresh contract.
The compiler fixture allows 90 seconds for source execution and compilation,
which can build the complete compiler. Ordinary fixture commands retain 20
seconds; phase timing warnings remain independent of command timeouts.
The CLI commands and explanation fixtures run many nested checks and permit
120 seconds for each source/bytecode execution and 60 seconds for compilation.
Their enclosing harness permits 360 seconds for compilation, both executions
and runner overhead. Cold compiler-module probes
permit 300 seconds to compile and execute; ordinary integration commands retain
90 seconds. The complete 370-assertion fixture runner has a separate 600-second
aggregate deadline. These bounds preserve every assertion and fresh execution;
they are not performance targets. Promotion validation exposed the former
180-second aggregate cutoff and a cold driver build reaching its 90-second
enclosing limit on hosted runners.
The isolated native-tool environment includes `openssl` for the independent
TLS test server and certificate generation; a missing executable is reported
explicitly by the TLS fixture. A private CA signs a separate server certificate
with server-authentication extended key usage. Explicit request configuration
prevents host defaults from duplicating extensions on OpenSSL 1.1.1.
OpenSSL checks its server purpose,
and macOS additionally verifies the chain against Apple's SSL policy
using the allowlisted `security` utility before starting the fixture server.
Source coverage collection and publication are independent of release readiness.
See [public coverage publication](#public-coverage-publication) for schedules,
manual runs and the source revision measured.
The harness exercises explanation fixtures in
both source and saved-bytecode forms under the same aggregate deadline.
`make check` creates a fresh temporary report session. The oracle corpus runs
`runner_smoke` on its selected VM; that smoke program executes the full fixture
runner through the public CLI and captures its actual report only after checking
exit status, signal, stdout and stderr. The later functional phase reuses this
report and compares its exact bytes through both source and bytecode smoke
execution. A missing or changed report fails. The session is removed on success
or failure, and ambient report overrides are cleared at entry. Test results
are never reused between check invocations. The nested fresh-run command has a
180-second bound for cross-platform variance; it still requires the complete,
byte-exact 364-case report. Standalone `make functional` and
`runner_smoke` still execute the full runner themselves; standalone oracle,
sanitizer and coverage targets retain their own complete corpus execution.

The Check workflow keeps the full seven-lane Linux validation and five-suite
Linux/macOS matrix for pull requests and pushes to `main`. A full pull request
to `next` runs one bounded Linux smoke: it builds the native VM and stage-2
compiler, runs one source program, compiles it to bytecode, verifies the
bytecode and runs it, then exercises the P5 late-DNS timeout/cancellation case
in source and saved-bytecode mode. It skips compiler experiments, the larger
Linux suites, macOS jobs and package builds. A merge push to `next` skips that
product smoke; the nightly run checks the complete branch. Documentation and
workflow routes retain their short checks, and `main` validation is unchanged.
Superseded PR runs are cancelled.

The nightly workflow resolves the selected branch once, then checks out that
immutable commit in every matrix lane. Each lane verifies its checkout against
the resolver output before running tests. The aggregate fails if resolution or
any lane fails, is skipped or is cancelled, and reports the pinned source SHA.
Branch movement during a run cannot mix source revisions. Shell-only source
agreement regressions run in the isolated compiler suite; Ruby YAML wiring
assertions run in the dedicated workflow validation suite. The workflow runs all
five clean suite partitions on Linux and macOS plus all seven Linux validation
lanes. It builds and uploads one distribution per platform in the
`conformance-bytecode` partition; the bootstrap lane retains fixed-point and
seed-refresh checks without repeating package creation. Manual runs can select
a branch, including a repair branch before merge; `next` is the default. Select
the workflow revision containing this input when testing an unmerged change.
Full Check runs targeting `main` retain the complete matrices
and package checks. GitHub only starts scheduled workflows defined on the
repository's default branch, so the nightly workflow must be present on `main`
even though its scheduled job checks out `next`. CI uses these shared targets:

| Suite | Shared coverage |
| --- | --- |
| `compiler` | Policy, full harness, report-capture and seed-failure controls, all compiler probes |
| `runtime` | Native VM/oracle contracts, host/bytecode probes, complete functional phase |
| `bootstrap` | Fixed-point bootstrap and independent seed refresh; nightly package smoke runs once in the bytecode-conformance partition |
| `conformance-source` | Every native source conformance program |
| `conformance-bytecode` | Every native compile/bytecode conformance program, negative cases and CLI checks, archive smoke and quick start; nightly uploads archive |

After each nightly platform's `conformance-bytecode` partition, CI separately runs
`sh tests/release_install_readme.sh` with network access. It downloads the pinned
public release by executing the current README's platform block, then checks the
README program/transcript and optional home-directory installation in a temporary
workspace. This tests released user instructions on Ubuntu x86_64 and macOS arm64;
it is separate from the offline `make check` and freshly built archive gates.

Ubuntu validation runs the first three suites, three sanitizer partitions
(`sanitize-vm`, `sanitize-oracle`, `sanitize-runner`), and independent coverage.
These jobs use Ubuntu 24.04. Coverage uses its preinstalled, explicitly versioned
Clang, llvm-cov and llvm-profdata 18 tools, verifies their availability, and fails
if any is missing. It does not install packages or restore cached coverage.
The sanitizer partitions execute VM contracts, oracle fixtures/programs excluding
the nested functional runner, and that runner respectively. `SANITIZE_SUITE`
selects a partition; its default `all` preserves the complete standalone proof.
The coverage target calls the same complete sequence. Partition regression
checks compare operation multiplicity and inject compilation, verification,
execution, stderr and output failures. Each packaging platform runs all five
ordinary suites. The canonical `make unit` calls the same `unit-harness`, `unit-runtime` and
`unit-compiler` targets, and `make check` remains the complete local command.
Distribution builds own a copied VM in their temporary checkout and assert that
the shared VM inode and bytes remain unchanged, so concurrent compiler commands
cannot observe a relink.

Canonical unit validation overlaps harness and compiler suites after native setup,
then runs the runtime suite only if both succeed. The default four-worker budget
assigns one worker to the harness and three to compiler probes; one worker retains
serial execution and stops at the first failure. CI compiler validation sets three
workers explicitly: one for the harness and two for compiler probes. The macOS
matrix retains five jobs to avoid a sixth job waiting for a runner.
Native conformance also uses bounded workers (four by default). Each program
keeps its source/compile/bytecode assertions together in an isolated temporary
directory; NUL-delimited arguments preserve paths containing spaces. The nested
`runner_smoke` corpus runs after the ordinary worker pool has drained, so its
bounded compiler build does not compete with another conformance program.
Its complete source/compile/bytecode observations and deadlines are unchanged. Negative
fixtures and CLI/archive checks still run after every program succeeds.
Bootstrap overlaps the ordinary fixed-point check with the isolated native
seed-refresh proof. They read the same immutable sources and seed but build
separate stages; no generated compiler stage or proof result is shared between them.
Both must succeed before quick-start or conformance gates proceed.
Runtime validation overlaps the native corpus with host/bytecode probes using
the configured worker limit after building shared native prerequisites. Only
the native corpus captures the functional runner report; probe artifacts are
separate. A one-worker setting retains serial execution. Failure controls use a
FIFO rendezvous to prove both branches execute concurrently and propagate either failure.
The stable required checks aggregate all applicable jobs, including failures
and cancellation. A package artifact is usable only with successful package
gates for its revision; upload alone does not certify the entire matrix.

Native compilation stays local to each job, avoiding an artifact-transfer
dependency. Bootstrap and instrumented builds remain isolated. No persistent
cache is needed for the CI duration target. The default native build uses `-O2`;
functional and native process tests exercise the same optimised VM. Native tests
use the production build graph rather than maintaining separate source lists.
`make native-sanitize` additionally runs native module, loader, and execution
coverage against an isolated instrumented build.

`make worker-application-check` compiles the bounded application-completion
fixture to saved v10 bytecode, removes its staged source and runs the native
owner against that artifact. This case is also registered in
`typed-execution-check` and the sanitizer VM shard. Running the native module
binary without its `worker-application` artifact argument does not execute this
case. The fixture uses controlled sink and host gates; it does not establish real
storage durability or backend quiescence. Its scope and fixed capacities are
recorded in the [application-completion design](../docs/roadmap/records/worker-application-completion-acceptance.md).

Set `VALIDATION_TIMINGS_FILE` to append tab-separated phase, duration, budget,
and exit-status records. CI publishes those records in the workflow summary and
retains them as a per-run artifact so timing regressions remain visible.

### Public coverage publication

[Public coverage](https://coverage.panackelty.com/) contains two independently
identified reports: native C VM coverage from `main` and Panackelty source
coverage from `next`. Read each report's commit, date and scope before treating
it as evidence for a release. Neither report promises whole-language coverage.

Core **Check** uploads `native-coverage-<run-id>` on full-validation runs.
**Source coverage** runs weekly on Monday at 03:23 UTC: the scheduled job on
`main` dispatches collection on `next`. To collect sooner, select **Source
coverage → Run workflow → next**. Collection uploads
`source-coverage-<run-id>`. Both report artifacts have 90-day retention.
Preparation may be reused, but tests execute afresh and counters are not cached.

The separate [coverage publisher](https://github.com/sproates/panackelty-coverage)
runs on Monday at 05:23 UTC, or through **Coverage Pages → Run workflow** on its
`main` branch. It does not publish on pushes. It selects successful native
`main` push reports and source `next` workflow-dispatch reports; older `next`
Check push reports remain a migration fallback. Each selection must belong to
the current branch's ancestry. The publisher validates both reports and their
provenance, prevents rollback, and verifies every deployed file. Missing or
expired artifacts, failed validation and failed collection leave the previous
report visible. See the [publisher's operating instructions](https://github.com/sproates/panackelty-coverage#readme)
for selection and recovery details. Publishing does not execute core code.

Coverage collection and publication are independent of promotion and release
readiness. Report freshness and percentages are not release gates. Required
product validation and fast coverage-policy checks still apply. An old report
is evidence for its recorded commit, not automatically for the current release.

Website publication never selects, downloads or verifies those report bytes.
The website retains `/coverage/` and `/coverage/html/` as links to the new report;
old deep LLVM source URLs are not mirrored. The homepage and documentation link
directly to the independent host. Review previews use the same landing pages,
which explicitly say the report may describe a different source revision.

### Website publication

The [website repository](https://github.com/sproates/panackelty-website) owns website tests and publishing. Core Check
does not wait for browser or website CI. Coverage publication remains independent.

The specification-to-test map and prioritized coverage backlog live in
[`COVERAGE.md`](COVERAGE.md). Update it when a language promise or its automated
evidence changes.

`stdlib/testing` supplies pure structured assertions and an explicit reporter
for new Panackelty-hosted tests. Its initial end-to-end case is
`functional/cases/testing_library`; the lexer, parser, resolver, type-checker, and purity unit probes now also
use it directly.
`stdlib/testing_files` exposes sorted immediate fixture directories and
temporary workspaces; `functional/cases/testing_fixtures` exercises their
creation, enumeration, and explicit cleanup.
`stdlib/testing_commands` supplies byte-exact process and host-error
assertions; `functional/cases/testing_commands` verifies those via the public
CLI. Make orchestrates shell, C and Panackelty checks.


Direct bytecode/verification coverage runs in
`tests/runner/bytecode_unit.panack`, `tests/runner/bytecode_native_unit.panack`
and the native C verifier contracts in `tests/unit/vm/native_modules.c`.
These share fixed version-9 and malformed artifact vectors and compare exact
canonical artifacts and disassemblies. Fixture provenance and wire-format
expectations are documented in
`tests/fixtures/bytecode/contract_cases/README.md`.

Add new behavioral tests to the owning native/Panackelty probe;
`make unit` includes all these checks.

`unit/vm/resumable.c`, linked into the native module contracts, checks exact
instruction-budget boundaries, direct/indirect calls, interleaved independent
VMs, array/byte/range iterators, deep frame growth, terminal outcomes, fake-host
re-entry and suspended cleanup. The native allocation-failure suite sweeps
resumable creation, deep completion, traps and destruction while suspended.
The public `callables` fixture also executes 20,000 recursive calls through
source and saved bytecode. Sanitizer and coverage gates include these contracts.
`unit/vm/tasks.c` checks parent/child joins, failure propagation, cancellation
around every wait/delivery transition, inherited virtual deadlines, fairness,
queue saturation/retry, stale generations and cross-session identities. Three
verified corpus programs replay through pending print acknowledgements with the
original stdout expectations. Allocation sweeps include session admission,
repeated wait/delivery, cancellation, host failure and destruction while pending.
The fixed fake host has no OS producer; native cancellation is not yet tested.
`fixtures/execution` holds fixed performance inputs; the optional native module
command `resume FILE.bc BUDGET` captures `print` with a fake host to measure
instruction-budget overhead. Reproduction and limitations are in
[VALIDATION_PROFILE.md](VALIDATION_PROFILE.md).

`runner/stdlib_unit.panack` directly checks stable generic sorting, immutable
inputs, large exact values and literal Unicode suffix boundaries. It runs in
`unit-runtime-probes`; the checker probe rejects effectful/nonboolean sorting
callbacks. The collections functional case and example exercise the public
CLI in source and saved-bytecode modes.

`tests/unit/harness/distribution.sh` covers both conventional staged
installation and the download archive. Its archive test builds the packaging
layout, validates the complete file set, relocates the extracted
directory, and runs a standard-library program through `bin/panack`. Its
checksum test independently verifies the digest emitted by `package-checksum`.
`tests/release_archive_smoke.sh` is the separate release gate: it starts from
the `.tar.gz`, creates all program inputs outside the checkout, and covers help,
version, checking, source and bytecode execution, arguments, bundled standard
library imports, and malformed-bytecode rejection without development tools.
It also runs the two-application shared-library check against the packaged,
relocated compiler, VM and standard library, then moves the application/library
tree and repeats check, source execution and saved-bytecode execution from an
unrelated working directory. The archive includes `packages/http` beside its
example package; the gate checks and runs that example in source and bytecode
against an independent loopback client with development tools absent from
`PATH`.
`tests/quick_start.sh` extracts its program and expected transcript from the
README inside the final archive, installs that archive under an isolated home,
runs the documented commands with development tools absent from `PATH`, then
exercises the replacement-style upgrade and complete removal procedures.

`tests/unit/harness/layout.sh` locks the packaging workflow to the two supported
runner/architecture pairs, the package command, checksum and
provenance uploads, and the absence of tag or release triggers. It separately
requires the tag workflow to match `VERSION`, depend on complete validation and
both matrix packages, recheck downloaded assets, and confine write permission
to the final prerelease publication job. Website layout/publication checks live
in the website repository.

Structurally valid artifacts that forge dynamically unsafe states live in
`tests/fixtures/vm_contracts`. The native Panackelty probe executes the reviewed bytes and requires fixed
status/streams; C probes also check all 21 successful return kinds.

Portable file-I/O source programs and dynamic host assertions now live in
`tests/functional/cases/cli_environment_files` and `tests/runner/host_runtime_unit.panack`.
They check identical text/binary round trips, disk bytes, missing and denied
paths, invalid UTF-8 content and embedded-NUL rejection through the native CLI.

Each test-only functional case has its own directory under
`tests/functional/cases` containing `main.panack` and `expected.stdout`. Supporting
modules live beside `main.panack`. A case may use `source.path` instead of `main.panack`
to test a program elsewhere in the repository. The harness discovers these
directories automatically, then selects the cases listed in `runner/main.panack`.
When adding a case, update that list and count, the `runner_smoke` transcript
expectations, and the counts exercised by `fixture_inventory_test.sh`.
The Panackelty functional runner currently executes cases sequentially.

The control-flow fixtures cover checked Result handling, conditional extraction,
loop exits, callback-local returns, explicit cleanup and imported async process
exit. `tests/control_flow.sh` additionally verifies completion evidence after
cached imports and caller edits, then rejects stale proof after a wrapper starts
returning normally. It runs in the functional phase and accepts
`PANACK_TEST_COMPILER` for focused candidate-compiler development checks.

`runner/compiler_parser_unit.panack` imports the parser directly and checks
192 fixed expectations for expressions, blocks, types, and programs.
Its 38 groups cover valid input and exact malformed-input diagnostics.
`runner/compiler_lexer_unit.panack`
similarly covers the eight direct lexer contracts.
`runner/package_manifest_unit.panack` covers the isolated P3 manifest parser:
schema and identity validation, exact toolchain matching, logical export and
dependency records, duplicate/unknown keys, SemVer and relative paths, malformed
UTF-8/JSON, and input/depth limits. It validates parser behavior only; the
compiler driver and package loader do not use manifests yet; the probe has 25
fixed assertions.
`runner/compiler_resolver_unit.panack` covers 26 exact source and module-graph
expectations in 12 groups, including diagnostic paths and positions. All run in `make unit` and
`make check-compiler`; each reports failures and exits nonzero on a mismatch.
The checker probe, `runner/compiler_checker_unit.panack`, also runs in both
targets. It checks 31 source fixtures, three module graphs and three sorting
callback contracts, requiring `ok`
for success and preserving diagnostic substrings for failures.
Read `fixtures/compiler_checker/README.md` when adding
a checker case. `runner/compiler_purity_unit.panack` follows the same pattern
for ten fixed source fixtures and one cross-module contract. Its maintenance contract is in
`fixtures/compiler_purity/README.md`. Both probes require `ok` for success
and check specific diagnostic substrings on failure.

Expected CLI failures live under `tests/functional/failures`. Each failure has
its own directory containing `main.panack` and `expected.stderr`; the harness runs
it through both `panack check` and `panack compile`, requires exit status 1 with
exact diagnostics and no stdout, and verifies that compilation leaves no
bytecode artifact. Case-directory paths in diagnostics are normalized to
`<case>` so import failures remain portable across checkout locations.

User-facing programs under `examples` are also discovered automatically. Their
expected output lives under `tests/functional/expected/examples` with the same
stem and a `.stdout` extension, keeping every documented example executable.
The release archive includes the complete directory so links in its language
tour resolve to the same programs validated by this harness.

`make native-oracle-contracts` checks fixed independent arithmetic, signatures,
artifacts and the full program corpus. Unit, focused VM, sanitizer and coverage
gates include it. See `ORACLE_REPLACEMENT.md` for the complete audit and retained
bootstrap-specific checks.
The `string_boundaries` functional case covers ASCII and mixed-width Unicode,
combining characters, empty strings, NULs, and derived string values through
source execution, saved bytecode, and native conformance. Native unit tests
retain out-of-range indexing and invalid slicing failures.

Native hardening also includes `make native-fault` (test-only allocation and
syscall injection) and `make native-coverage` (Clang/LLVM line and branch reports
under `build/coverage`). Both fault sweeps and arithmetic/mutation properties are
included in ordinary VM tests. CI additionally runs the sanitizer corpus and
uploads the HTML coverage report. CI explicitly installs matching Clang and LLVM
packages; local tool overrides are `LLVM_CC`, `LLVM_COV` and `LLVM_PROFDATA`.
No fault-injection controls enter production.

The remaining direct compiler contracts now run in
`tests/runner/compiler_contracts_unit.panack` (201 assertions) and
`tests/runner/compiler_integration_unit.panack` (133 assertions), under both
`make unit` and `make check-compiler`. The integration probe is prepared once,
then runs its frontend (27), namespace (72), driver (33) and snapshot (1)
groups through the bounded worker pool. Each group keeps its own temporary
workspace; together they retain the full assertion set while allowing the
independent driver and snapshot fixture compilations to overlap. They cover
emitter instructions, diagnostic rendering and source snapshots, loader/imports
and driver commands, generics, inference, types and host boundaries. The probes
use fixed expectations; their provenance is recorded in
`tests/ORACLE_REPLACEMENT.md`. Seed regeneration uses verified self-hosted stages.


Direct VM execution and loader contracts run in `tests/runner/vm_unit.panack`
against the portable corpus in `tests/fixtures/vm_contracts`. Its 177 assertions
include native module, bigint and allocation-failure wrappers; header isolation
runs in `tests/native_headers.sh`. `make native-vm-contracts` runs this group,
and `make unit`, `make check-vm`, sanitizer and coverage gates include it.
The VM corpus checks 61 fixed execution contracts, including 21
per-artifact C return-kind assertions. Fixed independent arithmetic expectations
and builtin signatures run in `make native-oracle-contracts`.

Direct host, runtime and standard-library assertions run in
`tests/runner/host_runtime_unit.panack` with reviewed source and malformed
bytecode fixtures in `tests/fixtures/host_runtime`. The probe asserts native
process, file, path, environment and timing contracts and exact testing-library
reports. Direct C host checks and forced failures run under instrumentation.
The [fixture guide](fixtures/host_runtime/README.md) describes direct native
evidence, fixed oracle fixtures and bootstrap cross-checks. Functional source
and bytecode cases verify public behaviour on both supported platforms.

`make policy` checks the source tree for forbidden interpreter dependencies and
runs adversarial policy controls. It is part of `make check`.
`make check-no-interpreter` repeats full validation, native conformance and
packaging with an allowlisted command environment.

Manual release request controls run in `unit/harness/release.sh`: confirmed main
commit and version, canonical tag requests, rejected events/branches/inputs, and
missing, empty or duplicate release notes. The workflow keeps publication behind
full validation and both platform packages, with exact source provenance.

Release publication controls use disposable local Git repositories and a stubbed
GitHub CLI boundary to verify real annotated-tag creation, same-tag retries, and
rejection of lightweight or wrong-commit tags before publication. Development
validation therefore requires Git; downloaded toolchains are unaffected.

### Native filesystem race fixture timing

The complete native-module process has a 60-second deadline. Its confinement
fixture retains 500 asserted reads against 20,000 symlink replacement cycles.
Focused macOS runners measured the same filesystem group at 2.965s and 13.817s;
full runtime runs exceeded the former 20-second process deadline. This allowance
accommodates observed filesystem scheduling variability without reducing the
race workload or changing product deadlines. Other native commands retain their
existing bounds. Progress checkpoints distinguish static reads, completion of
raced reads, and joining the replacement process; they survive a timeout.
The focused Linux/macOS workflow runs both the isolated group and the normal
timed process harness before a full integration run. The longer allowance is
fixture robustness, not evidence of a product performance improvement.


## Detailed validation profiling

Set `VALIDATION_PROFILE_FILE` to an **absolute** path outside `build/` to
append opt-in, headerless TSV observations. Columns are run context, label,
parent label (`-` at the root), elapsed wall-clock seconds, and exit status.
`VALIDATION_PROFILE_RUN` names the experiment. Labels contain no tabs/newlines.
The wrapper preserves command arguments, stdout/stderr and exit status; failure
to append a report warns without changing the command result. With profiling
unset it directly executes the command. Budget warnings and their existing
`VALIDATION_TIMINGS_FILE` format remain unchanged.

```sh
profile_dir=$(mktemp -d)
export VALIDATION_PROFILE_FILE="$profile_dir/profile.tsv"
export VALIDATION_TIMINGS_FILE="$profile_dir/budgets.tsv"
make clean
VALIDATION_PROFILE_RUN=clean sh tests/profile_command.sh clean/check make check
for component in compiler bytecode vm; do
  VALIDATION_PROFILE_RUN="warm-$component" \
    sh tests/profile_command.sh "warm/check-$component" make "check-$component"
done
```

Record the source commit, host/runner image, compiler version, build flags and
whether native prerequisites and probe caches already existed with each experiment. Do not run
other builds concurrently. Repeat measurements only when noise or a regression
needs investigation. A clean check includes builds; the focused baseline starts
after the full check has populated ordinary native outputs and probe caches.
Parent rows include their children, and worker observations can overlap:
**do not sum nested rows**. One-second resolution is intended to find large
costs, not benchmark tiny operations. Probe rows include their source compilation
and execution; harness groups include their subprocesses. Fixture rebuilds can
appear more than once under different parents. Observations include profiling
overhead, and are not CPU measurements or end-to-end GitHub workflow duration.

Every Check packaging suite archives its clean suite profile,
including failure rows, separately from budget records. Expected negative-control
commands may have nonzero rows inside a successful harness group. `Validation profile`
collects an initial focused run and an immediate cached repeat for each
compiler/bytecode/VM target on both supported platforms when manually dispatched.
It does not run automatically on PRs because the six hosted component checks can
take a long time; regular PR validation remains in `Check`. The Linux profile
installs the same libcurl development dependency as the Linux smoke workflow.
The initial run starts with native prerequisites built; later components can
reuse helpers built by earlier ones. Existing required checks, sanitizers and
release gates remain in place. Findings and next investigations live in
[`VALIDATION_PROFILE.md`](VALIDATION_PROFILE.md).


## Change-aware CI

Use the same selector locally and in CI:

```sh
bash scripts/validate_change.sh --plan origin/next
bash scripts/validate_change.sh --run origin/next
```

The plan reports `route`, affected `components` and required `checks`. Local
selection compares the merge base with the working tree and index and includes
untracked, non-ignored files. The run checks branch/index/worktree whitespace,
then executes `make docs` alone for `docs`, the routing, workflow YAML, result
gate and repository layout contracts for `workflow`, and `make docs` plus
canonical `make check` for `full`. CI runs those focused contracts on the
workflow route and adds platform, sanitizer and coverage gates for full product
validation. No route caches test outcomes.
Use a different base ref when appropriate. Invalid local refs fail visibly;
missing CI history and empty diffs conservatively select full validation.
`make docs` remains available for a focused document check; it does not itself
classify changes. `make ci-check` exercises selection and execution regressions
without building the compiler, and remains part of `make check` through policy.

| Changes | Selected route |
| --- | --- |
| Informational files explicitly listed in `scripts/ci_docs.sh`, including status, historical records, licence text and reviewed process pages | Documentation and local links |
| README positioning/public-coverage copy within its bounded markers | Documentation; the remaining file must be unchanged |
| Existing guide/reference/design/selected component docs with only supported local Markdown link destinations changed | Documentation; prose, inline/fenced code and examples must be unchanged, and destinations must exist |
| The two VM benchmark files with only the document path in their recognised first-line comment changed | Documentation; the complete remaining C source must match |
| Workflow files and explicit routing, result-gate and CI-contract files | Focused workflow validation |
| Specification prose, executable examples, product code, mixed changes or unknown files | Product validation |
| Missing history, malformed inputs, executable/symlink files or unsafe staged changes | Product validation; failed routing cannot pass a gate |

An arbitrary Markdown extension is not sufficient for the documentation route.
Guide/reference/design content remains a product input unless it meets the narrow
link-only comparison. Unsupported link syntax falls back to product validation.
The comparison checks base, index and working-tree content; a staged semantic
change cannot be hidden by an unstaged reversal. New files cannot use link-only
comparison. Renames are checked as a deletion and an addition.

On product routes, main PRs and main pushes run full Linux validation and both
platform package matrices. A next PR runs bounded Linux smoke and report-integrity
checks; the next merge push does not repeat that smoke. Full next suites and
packages run in **Nightly packages**. This is deferral, not evidence that those
suites passed on the PR. The canonical local `make check` is unchanged.

Every Check run has a **Validation evidence summary** listing the selected route
and observed results. Skipped work is identified as inapplicable, deferred to
Nightly packages, or unexpectedly not run. Failed, cancelled and missing results
are never labelled as passed. The nightly summary reports its full matrices.
Matrix results are aggregate; individual jobs provide lane-level details.

The stable `test`, `Package (linux-x86_64)` and `Package (macos-arm64)` names are
branch-protection policy gates. Green means the selected route satisfied its
requirements, not that a package was necessarily built. Their names and protection
settings are unchanged. Source coverage checks validate report integrity and
collection policy; there is no minimum coverage percentage. Source report
collection/publication remains independent of these checks.

### Component dependencies and retained coupling

`scripts/validation_components.sh` records core component ownership.

| Input owner | Dependencies and consumers that must retain evidence |
| --- | --- |
| Compiler | Compiler/harness probes, emitted bytecode, source/bytecode functional cases, self-hosting fixed point, installed toolchain |
| Bytecode contract | Compiler emitter, native verifier/VM, malformed fixtures, conformance, embedded/Wasm execution, package compatibility |
| VM/runtime and TCP | Native modules, fault tests, host probes, source/bytecode functional cases including real TCP peers, sanitizer and coverage runs; compiler itself runs on VM |
| Standard library | Compiler and runtime probes, bootstrap library identity, source examples, installed and browser libraries |
| Examples | Functional expected outputs, source/bytecode conformance, packaged examples |
| Package inputs | Installed documents/version, native toolchain, quick-start extraction, both supported platform archives |
| Shared or unknown | Conservative union of all consumers, including Makefile, seed, specifications, selectors and workflows |

The [GI#106 component change-impact map](VALIDATION_PROFILE.md#gi106-change-impact-map)
ties representative regression assertions to their focused local targets,
full acceptance paths and hosted CI partitions. It also records where overlap is
known at recipe/fixture level and where assertion-level equivalence is still
unproven.

The [GI#106 findings and options](VALIDATION_PROFILE.md#gi106-findings-and-options)
summarise the current measurements, their limits and the workflow choices still
under consideration.

The native integration envelope remains full for every non-document component. Existing focused `check-compiler`, `check-bytecode` and `check-vm`
targets help during development but do not replace acceptance checks. The
launcher builds the native VM, Panackelty probes execute on it, and packaging and
bootstrap combine components; the earlier independent VM audit does not prove
safe omission of those integrations. Separate compilation and dependency-aware
artifact reuse remain later work under #106.

Core Check uses the conservative shared selector. No core workflow builds Wasm
or provisions browser engines; browser and website repositories validate their
explicit dependency updates independently.

The fast path checks changed whitespace, empty/NUL-containing documents,
conflict markers, and local inline/image/reference link destinations outside
code fences. It also checks incoming links to allowlisted files, catching broken
references after deletion/rename. Remote URLs and heading fragments are not
validated; this is deliberately not a general Markdown renderer or network
crawler. Content still needs human review.

The existing `test`, `Package (linux-x86_64)` and `Package (macos-arm64)` results
remain stable as short, two-minute-bounded result gates. On docs changes the package-named jobs run only short guards on
Ubuntu and explicitly report that full validation is not applicable; they do
not claim a platform build took place. They verify that classification and docs
checks succeeded and full work was skipped. On full changes they require the
separate cancellable execution jobs to succeed; package gates require the whole
platform matrix. Those execution jobs retain their original platforms and all
gates. Only short result jobs use `always()`: putting it on an expensive job
would keep superseded builds running after cancellation. Per-PR cancellation
uses the `validation-...` concurrency group to separate this rollout from older
unconditional jobs. No branch-protection settings need changing. Workflow-wide path filters
are avoided so required check results are never left pending due to filtering.
Release validation and the separate profiling workflows retain their
existing triggers and gates.

## Native async TCP

`tests/tcp.sh` is part of `make functional` and hosted runtime validation. It
runs complete source and saved-bytecode programs through `panack` against the
independent C loopback fixture `tests/tcp_server.c`. It verifies exact binary
response content (including fragmented transfers and NUL), empty/exact-limit
responses, limit errors, stalled-peer timeout, refusal, and source type/effect
rejection. The refusal fixture releases an ephemeral loopback port before the
attempt; tests do not use a fixed service port or external network.

`tests/unit/vm/tcp.c` runs with native module, sanitizer and coverage suites:
concurrent independent fast/stalled executions, capability denial, external
completion rejection, timeout, cancellation, invalid inputs and forged call
metadata. Allocation sweeps include socket tracking and typed completion cleanup.
The network example lives under `examples/network` because it requires a peer;
`tests/tcp.sh` executes that exact example with its ephemeral port substituted.
`tests/fixtures/tcp/legacy-name.hex` was compiled by the alpha.10 seed from
`pure tcp_exchange(): Nat { 7 }` and `main(): Void { print(tcp_exchange()) }`.
The native bytecode suite checks, runs (expecting `7`) and disassembles it, proving
the new reserved intrinsic does not shadow old saved user functions.
All networking fixtures bind only loopback and own their cleanup.


Finite TCP server coverage uses `unit/vm/tcp_server.c` for owner/host contracts,
`unit/vm/native_faults.c` for allocation and descriptor cleanup, and
`tcp_serve.sh` with independent `tcp_client.c` peers for public source and saved
bytecode. These run through canonical unit/functional targets. Loopback binding
must be permitted. Playground runtime tests assert explicit WASI rejection.

The same integration script covers the additive streaming mode: a complete
source program and its saved bytecode read one bounded chunk from an independent
client that deliberately leaves its write side open while waiting for the
response. The native owner unit tests also cover the cumulative request bound and
reject the read service outside a server-owned streaming child.

`http_package.sh` runs parser and routed-policy cases from source and saved
bytecode, then exercises the public `http/server` facade with an independent C
peer. It covers framing, Expect negotiation, handler errors/index/arithmetic
faults, first-send preservation, request/connection capacity, byte limits and the
real ten-second deadline. Corrected contract examples compile verbatim; socket
copies change only their fixed demonstration port. Active-request close and
destroy are controlled by a second listener, with bounded observations of the
one-second drain and immediate cancellation. Old exports and wrong callback
context types are compile-time rejection cases.

`continuous_service.sh` checks process lifetime, readiness failure and signals.
`static_http.sh` checks confinement and file policy plus source/bytecode runs of
both public examples against a relocated installation; its independent peer
checks the ordinary POST echo and contextual query-header responses.
`release_archive_smoke.sh` repeats both examples through the extracted archive
from an unrelated directory.
HTTP client tests remain independent. Native tests cover opaque ownership,
invalid handles, request fault classification and cancellation safety.

## Website validation ownership

Prepared browser environments and publication timings belong to the [website repository](https://github.com/sproates/panackelty-website).
Historical core measurements remain in the validation profile as dated evidence.

`make source-mapping-experiment` runs the native-PC source-map acceptance tests, requiring
Node 24+ in addition to the native toolchain. It is separate from interpreter-free
`make check` and runs after the isolated compiler suite on Linux and macOS for
pull requests. Post-merge checks retain the regular source-map unit and CLI tests.
See [the experiment](experiments/source_mapping/README.md) for its exact scope,
trust boundary and printed size/timing evidence.

`make source-coverage-experiment` runs the bounded GI#131 feasibility harness
with the same Node/native requirements in pull-request compiler CI on Linux and
macOS. Post-merge checks retain the production coverage CLI tests.
It verifies exact instruction attempts, function entries, expression-start-line
reach, identity failures and incomplete collection, then prints cost samples.
See its [decision and denominator limits](experiments/source_coverage/README.md).
This is neither a production collection command nor a suite coverage baseline.


`compiler_source_spans_unit.panack` checks frontend expression spans with fixed
Unicode code-point/line/column expectations and nested range traces. It runs with
the native compiler unit suite; no external interpreter is required. Public CLI
location regressions live in the compiler integration suite. These checks prepare
U2 instruction mapping but do not establish a runtime source-map contract.


The U2 `compiler_instruction_sources_unit.panack` suite checks actual emitted
instruction indices and source ranges, lowered/unavailable attribution, optional
map/plain byte identity and original imported/generic locations. It runs under
`make unit` and `make check-compiler`. `make source-mapping-experiment` additionally
checks validated public CLI mappings against real native VM traps. The former
test-only sidecar and compiler adapter are removed.

`compiler_source_maps_unit.panack` and `compiler_source_maps_cli.panack` run in
both `make unit` and `make check-compiler`. They exercise the sidecar contract,
bounds and the public CLI on complete programs, including execution, exact
lookup output, stale closure, corrupt maps and alias-safe output failures.
The CLI suite also compiles a staged two-module project with same-named
declarations, requiring identity-qualified lookup and rejecting ambiguous bare
names and mismatched module identities. It runs those CLI cases through the
freshly prepared stage-2 compiler so they test this source tree's driver rather
than an older checked-in seed.
They need no Python or Node interpreter. The additional native observer suite
constructs binary forgeries and checks actual runtime PCs; its decoder is only
an adversarial test helper, never a production lookup implementation.

### U3 subtraction explanation acceptance

`tests/runner/compiler_explanations_unit.panack` checks independently expected
constant/guard proof rules, false and nested branches, guard-origin replacement,
mutation invalidation/refresh, loop-carried bounds, unsupported domains and
generic definitions. It compares diagnostic arrays with ordinary checking and
verifies ordinary checking retains no evidence. It runs in `make unit` and
`make check-compiler`.

The `cli_explanations` functional case runs complete projects through `./bin/panack`,
asserting imported generic source locations, accepted/rejected/unavailable
results, ordinary source/bytecode behavior, absence of execution, whole-program
purity failure, parser/resolver failures and argument errors. The canonical
functional runner executes the case from source and compiled bytecode; its
runner-smoke expectations include it. Full acceptance remains `make check`.

### Indexed declaration lookup acceptance

`compiler_contracts_unit.panack` checks fixed lookup results across duplicate
and missing declarations, independent namespaces, interleaved imports and merged
module indexes. `compiler_integration_unit.panack` executes the imported
`fixtures/compiler_contracts/indexed_lookup` project with generic constructors,
guarded values and forward function references. These run in both ordinary
compiler validation and canonical `make check`; existing source-map and
explanation tests continue to cover attribution and proof evidence.

## U3 effect explanation acceptance

The existing explanation unit probe adds fixed effect expectations for declarations,
callable parameters/bindings/fields, widening, async/await, nested calls, branches,
loops, generic definitions, match payloads, source ranges and unlocated ASTs.
Retention-on/off diagnostics and empty ordinary evidence are compared. Public CLI
coverage adds imported generic rejection, allowed ordinary/async calls, callable
classification, discarded await and explicit unavailability after frontend errors.
No tests are removed; existing subtraction cases remain. The contract is
[documented here](../docs/guides/COMPILER_EXPLANATIONS.md).

Validation: 196 explanation unit assertions, 36 explanation CLI assertions and
343 functional cases pass through canonical `make check` (150s). Existing
compiler-contract fixtures also preserve exact baseline output/status/artifacts
across 227 cases. Performance and fixed-point evidence are in
[the validation profile](VALIDATION_PROFILE.md#u3-local-effect-explanations--2026-10-03).

### Runtime provenance experiment

`make runtime-provenance-experiment` requires Node 24+ and the native toolchain.
It runs real-VM derivation, bounded-history, unavailable-evidence and public-CLI
assertions plus CPU/RSS observations. The retention unit checks also run in
`make check`; the complete experiment runs in pull-request Linux/macOS compiler
CI, while post-merge push checks retain the full product suite. See its
[scope, privacy policy and findings](experiments/runtime_provenance/README.md).
No production runtime tracing command or alternate interpreter is added.

### Staged namespace resolution

`compiler_module_bindings_unit.panack` checks raw qualified syntax and original
cross-module declaration identities through selective aliases, namespace/enum
re-exports and repeated aliases. Negative cases cover private or hidden transitive
bindings, wrong binding kinds, conflicting lexical imports, missing/duplicate/cyclic
graphs and namespace values. A layered diamond checks one completed visit per
module. The existing diagnostic functional case runs qualified default-import,
type, function-reference and pattern sources through `panack check`, `compile`
and `run`, asserting the migration diagnostic and absence of bytecode output.
These tests exercise an internal, fail-closed resolution slice; checked namespace
execution and coordinated source migration subsequently completed in PR#358;
this earlier checkpoint is retained as historical test evidence.

## Reproducible build and validation baseline

Run the bounded baseline from the checkout root, with no other builds or trials
running on the host:

```sh
sh scripts/build_baseline.sh /tmp/panack-build-baseline macos-arm64-local 3 all
```

The output directory must be new and outside the checkout. Use a neutral host
label, without a login, hostname or personal identity. The default three repeats
are bounded to 1–5. `all` observes three clean `make check` runs, three unchanged
warm `make check-compiler` runs, then three runs of each small probe scenario:
unchanged, unrelated source edit, direct imported dependency edit and transitive
imported dependency edit. `probes` runs only the probe matrix after native setup;
it does not establish full/focused validation performance. Every trial is
sequential; normal validation retains its two internal workers.

The harness clones into an owned disposable directory and overlays the candidate,
including tracked changes/deletions and untracked non-ignored files. It retains
`source.tar`, `source.sha256` and the base commit/tree so the exact candidate can
be reconstructed even before publication. The archive includes the harness;
the probe fixture is generated afterward from that pinned script, with a relative
input manifest per observation. Ignored local configuration is excluded. Keep the
external evidence private until reviewed: raw source archives and logs can contain
local development content. The original checkout and its caches are not modified.

`environment.txt` records neutral host/OS/hardware, compiler and Make versions,
fixed `-O2`, serial Make dispatch, two validation workers and seed/VM/stage-2 hashes.
Inherited build/test overrides and budget overrides are cleared, retaining the
historical 120/15/75/60-second values for full/focused/functional/bootstrap so
older profiles remain reproducible. These values are not current acceptance
targets; GI#106 is reassessing validation NFRs and test cadence.
The native-tool allowlist retains available `sysctl`/`sw_vers` host metadata;
platform commands absent from a restricted PATH report `unavailable`.
Project caches are removed before each clean full check; OS page caches are
uncontrolled. Warm focused runs reuse the final clean run's artifacts. Each probe
trial starts with a copy of the same successfully primed baseline cache at the same
path. Unrelated edits preserve output `42`; direct/transitive edits must output
`43`. All probes execute; cached test results are never used. These recorded
baseline observations used the old repository-wide source fingerprint. The
dependency-aware pilot retains compiler/seed/VM invalidation and separately
verifies its import-closure key.

`samples.tsv` records external POSIX `time -p` elapsed seconds in the C locale,
status and completed
instrumented probe-build/probe-run/native-build command counts. Native build
commands include both compilation and linking; they are not translation-unit
counts. `profile.tsv` preserves existing whole-second inclusive component rows.
Summed probe compilation/execution seconds are aggregate observed worker time,
not a wall-clock decomposition: concurrent and nested observations overlap.
Within the standalone tiny probe, compile and execution labels are separate, but
whole-second resolution can report zero. Neither probe timings nor aggregate unit
timings establish compliance with a validation NFR. The former 120-second clean
and 15-second focused comparisons remain useful historical labels only; they do
not define GI#106 completion or an active pass/fail gate. The owner will decide
whether to adopt replacement requirements after the workflow assessment.

`summary.tsv` reports every scenario's sample count/minimum/median/maximum.
Individual logs, stderr, timing, workload `.status` and `.timer-status` files
remain available, including failed runs. The timed shell records the workload
status independently so a timer or wrapper cannot replace the workload result.
The timer is resolved to an absolute executable path; implicit shell exit is
disabled only while capturing its explicitly checked status.
A failed workload retains its original status; a failed timer also prevents a
successful sample even if the workload passed.
A `COMPLETE` marker appears only after every command and exact probe output passes;
failure stops the sequence with a nonzero status. Disposable work is removed on
completion or interruption. Results measure one host/revision, not a universal
budget guarantee or evidence of a before/after speedup.

`tests/build_baseline.sh`, included in canonical policy validation, uses a tiny
fixture repository, fake toolchain and the real compiled-probe cache driver to
check isolation, candidate snapshot fidelity, actual cache-hit/miss counts,
output checking, failure propagation, repeat bounds and overwrite rejection.
The timing regression runs through the restricted native-tool PATH, verifies
every sample invokes its external timer, preserves workload failure 9 when a
mock timer returns 1, rejects timer failure after workload success, and also
exercises dash when available.
The native-tool allowlist resolves the executable from PATH because some shells
report a `time` keyword rather than an executable from `command -v`.
These regression tests do not substitute for real-toolchain baseline trials.

### Source inventory contracts

The compiler/unit routes include `runner/compiler_source_inventory_unit.panack`
and `runner/compiler_source_inventory_cli.panack`: literal original-syntax
expectations plus public command, identity, failure and bytecode-equivalence tests.
See [source inventory](../docs/reference/SOURCE_INVENTORY.md).

### Portable dependency bundle completeness

The browser-runtime bundle includes `http_transport.c` and `http_transport.h`
because the VM execution layer references the transport owner even on portable
hosts. Its `__wasi__` branch retains explicit capability rejection; it does not
link native libcurl into that target. Bundle generation includes the HTTP state, runtime and built-in implementation
files, plus the VM fault header. It rejects any missing locally included header
before writing the manifest. The independent browser consumer compiles and links
the complete bundle as its integration check. The immutable alpha.13 dependency archive predates this packaging repair;
consumers must pin the corrected source revision rather than replace that asset.

The native header contract also syntax-checks the portable HTTP transport branch
without curl, catching native-only declarations leaking into that branch.

HTTP playbook coverage: the existing installed-example runs check POST/PUT/DELETE
byte echo, query/header access, fallback 404 and known-path 405. The contextual
query-header assertion is restricted to the installed example; the original
contract fixture uses its unchanged common checks. `tests/http_package.sh` also
runs the public lifecycle program from source and bytecode and compares shutdown
output. The playbook embeds the matching example source and manifests.

### Source-coverage plan reuse

`make source-coverage-baseline` uses the local preparation cache described in the
[source-coverage reference](../docs/reference/SOURCE_COVERAGE.md#local-preparation-cache).
Use `node scripts/source_coverage_baseline.cjs OUTPUT --no-plan-cache` for an
uncached comparison. Every collection executes its selected assertions afresh.
`make source-coverage-report-tests` checks bounded readers, cache integrity and
real compiler/VM parity, including a dependency edit that changes program output.

Hosted preparation selection/import tests run in `source-coverage-report-tests`
and the fast source-policy job. The real parity fixture also exercises a new
runner's trust key and a fresh execution after import. Hosted acceptance requires
separate cold and warm Source coverage dispatches on `next`; compare the logged
preparation decisions, full session lists/nonces and static report identities.
Preparation transport never bypasses the collector or its policy gate.


## Interactive compiler explanations

Build the explorer and exercise the public terminal command from the checkout root.

```sh
make explain-tool
expect tools/explain/test.exp
```

The PTY test navigates accepted and rejected programs, opens a supporting
condition, returns to the previous selection and checks terminal restoration
on quit and Ctrl-C. Set `PANACK_BIN` to an installed executable to repeat the
checks against the distribution. The source-map CLI suite covers reverse lookup
and artifact validation. The instruction-source suite checks origins for every
instruction in its real-source fixtures and unchanged executable bytes.

## Language/data curriculum checks

Run `sh tests/language_data_examples.sh` for the 24 B2 units, using the existing
named-example source/saved transcript assertions. Run `sh tests/language_guides.sh`
for the linked canonical port program and the other complete guide examples.
`sh tests/fixture_inventory.sh` and its mutation suite guard registration; compile
the runner-smoke fixture without executing the whole functional suite when only
names/counts change. The manual Validation profile input `language_data_examples`
runs these focused checks on Linux and macOS and excludes unrelated profiling.
See the [delivery record](../docs/roadmap/records/idiomatic-b2-language-data.md).

### Guarded scalar interpolation

Run `sh tests/guarded_interpolation.sh` for GAP-008 acceptance: installed-candidate
source/saved execution, rejection without artifacts, and the affected checker,
module-binding and CLI explanation suites. The manual Validation profile input
`guarded_interpolation` selects the same focused Linux/macOS route. It does not
refresh the bootstrap seed or invoke full verification.

### Site-audit application

`sh tests/site_audit.sh` builds only the native/package prerequisites and the
application fixtures. It checks the controlled twelve-address site, exact sorted
serial/concurrent reports, real overlap, robots exclusion, invalid arguments,
capacity/link limits, failure reporting, distribution preparation and installed
named dispatch. The fixture and JSON assertions are Panackelty programs; shell
only launches processes and compares results. The opt-in `site_audit` Validation
profile runs the same scope on Linux/macOS without full verification.

## Practical I/O examples

`sh tests/practical_io_examples.sh` checks B3 source/saved input reports,
confinement, environment/argument failures, create-only publication and cleanup,
retained resource examples and migrated public HTML contracts.
`tests/html_example_contracts.sh` is shared by this focused gate and the existing
HTML suites; internal parser/corpus assertions remain in those suites.
The dedicated `practical_io_examples` profile selects Linux/macOS only.

## Configured developer tasks

`sh tests/developer_tasks.sh` checks strict JSON configuration, source/saved named
task execution, a 20-file build sequence, launch inputs, failure stop, timeout
cleanup, packed relocation and installed use. `sh tests/developer_tools.sh`
retains the existing discovery/build/process boundary cases. The opt-in
`developer_tasks` profile runs these focused gates on Linux/macOS and reuses
compilation artifacts/cache; it does not invoke full verification.

## Stateful work queue

`sh tests/work_queue.sh` checks the A4 model and strict JSON contract, source/saved
HTTP service/client operation, concurrent unique IDs and capacity, idempotent
completion, malformed requests and peers, listener shutdown/restart, and installed
named dispatch after distribution relocation. A worst-case escaped-title list
exceeds 64 KiB and exercises bounded client decoding and chunked console output.
The exclusive `work_queue` manual profile runs this focused gate on Linux/macOS.
No compiler, HTTP runtime or general worker implementation changes are involved.

## Exact ledger reconciler

`sh tests/ledger.sh` checks A5's strict schema/domain rules, exact arithmetic and
checkpoint semantics, independent source/saved text and JSON reports, input and
transaction bounds, output failure and packed installed use after relocation.
A 1024-entry fixture exercises both report formats and console chunking. The
exclusive manual `ledger` profile runs on Linux/macOS; Linux additionally checks
`/dev/full`. No full compiler/runtime verification is required for this isolated
application; unchanged JSON, filesystem and installer evidence is reused.

## File inventory and change reporting

`sh tests/inventory.sh` checks A6's strict snapshot schema, deterministic content
comparison, same-size changes, binary/Unicode paths, literal exclusions, traversal
and size bounds, stale-size detection, digest cleanup, create-only publication,
source/saved parity and installed relocation. Multi-chunk reads use an independent
digest oracle; a 256-file snapshot exercises multi-chunk publication. The exclusive
manual `inventory` profile runs on Linux/macOS; Linux also checks failed stdout.

Select either application through `profile.yml` with `application=inventory` or
`application=ledger`; the default `none` retains the existing profile behaviour.
They share one choice input to stay within GitHub's 25-input dispatch limit.

## Catalogue collection

`sh tests/catalogue_collector.sh` checks A2 against a local Panackelty HTTP server:
category identity, duplicate/paginated discovery, exact prices, CSV escaping,
source/saved serial/concurrent report parity, real overlap, partial failures,
policy skips, capacity bounds and packed installation after source relocation.
It also checks retained site-audit distribution preparation after extracting the
shared helper. The manual profile uses `application=catalogue` on Linux/macOS;
no live shop or full verification is involved.

### Public-worker nightly integration contracts

`sh tests/nightly_worker_contracts.sh` checks the legacy consumers of the public
worker ABI: typed bytecode versions, native corpus diagnostics, exact registry
rows and owner grants, compiler help in source and bytecode, native-module output,
and the installed/archive file inventory. The `core` and `package` selections
are reused by worker-foundation and installed worker acceptance respectively.
The manual Validation profile choice `nightly-worker-contracts` runs both on
Linux and macOS without full verification. See the
[nightly diagnosis](../docs/roadmap/records/nightly-worker-contract-drift.md).

### Bounded public-worker performance replay

`sh tests/worker_performance.sh` checks native completion notifications and the
retained host/lifecycle cases, then runs the fixed sixteen-file serial/W1/W4
comparison with one warm-up and seven rotated samples. Output correctness is
asserted; timing budgets are assessed in the record rather than flaky CI assertions.
The manual `worker-performance` profile runs this on Linux and macOS.

The separate `worker-diagnosis` profile runs `tests/worker_diagnosis.sh`. It exports
the committed source to a disposable directory and instruments that VM only;
production sources and the checkout VM are untouched. Its one initial and one
repeated observation per case measure host work, ready-result gaps, idle waits
and pumping. These overlapping, instrumented totals are not acceptance timings.
See the [reproduction, correction and samples](../docs/roadmap/records/public-worker-subprocess-diagnosis.md).

`sh tests/examples_distribution.sh` checks the native installed inventory, crawler
bytes, relocated auditor/collector source and saved-bytecode help, vendored
preparation and rejection of a missing crawler dependency. It reuses existing
application behaviour evidence and does not build or publish a release.

`make docs` also checks the release policy offline through the existing Ruby
workflow-check tooling. `ruby tests/release_policy.rb` exercises stale installer
coordinates, acceptance identity, missing/changed validation modes and profiles,
and coherent promotion without coupling published defaults to development
`VERSION`. The workflow-contract suite includes these mutation controls; neither
check builds native tools, contacts GitHub or publishes a release.
