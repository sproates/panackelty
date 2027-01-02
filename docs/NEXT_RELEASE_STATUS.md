# Next release status

GI#170: [named/default callback consistency](roadmap/records/named-callback-inference.md)
is integrated through #1074. [Map insertion context and diagnostics](roadmap/records/map-context-inference.md)
is integrated through #1075. The [nested-guard diagnostic follow-up](roadmap/records/map-guard-diagnostics.md)
is integrated through #1076. The [primary-cause correction](roadmap/records/primary-cause-diagnostics.md)
reports callback-effect and generic conflicts without dependent duplicates, preserving
independent errors and existing checks. It takes effect on validated integration.
The wider programme remains open; no release is allocated.

Assessment history: the [bounded assessment](roadmap/records/inference-diagnostics-assessment.md)
reproduces callback inference inconsistency through named/default calls and a
separate Map empty-value context failure. The recommended first batch is callback
consistency, preserving existing input-only inference and rejection rules.
The selected corrections are recorded above. Release allocation remains unselected.

GI#265: the [non-alpha readiness assessment](roadmap/records/nonalpha-readiness-assessment.md)
credits completed work. F1 corrects release-policy drift and adds an offline
consistency check with mutation controls. Compatibility/support promises, performance
dispositions and final candidate acceptance remain explicit owner/release decisions.
The [release-promises proposal](roadmap/records/nonalpha-release-promises.md)
records the owner’s direction: a few more alphas, approximately two or three,
followed by concurrent LTS and experimental tracks. This is not a fixed countdown.
Detailed compatibility, support lifetime, platform and promotion rules remain
undecided, with no change to the published alpha policy. No new language feature, version or publication is selected. GI#310 remains parked
pending release selection; its accepted scope is unchanged.

GI#310 examples delivery and release-handover consolidation are complete: 67
learning units, six applications and the three selected owner walkthroughs.
The [handover](roadmap/records/idiomatic-release-handover.md) maps source, native,
installer, application and website deliveries to retained evidence and specifies
candidate-specific checks. The owner accepted the website preview; PR #100
remains an unpublished draft. Native crawler inclusion and package documentation
are corrected, with focused Linux/macOS evidence retained in the
[distribution record](roadmap/records/idiomatic-distribution-readiness.md).

Park further programme work until release selection. Exact version/lock alignment,
final source links, selected-artifact acceptance and publication remain. GI#310
stays open for those release-dependent steps. This consolidation uses documentation
checks only; no release is allocated or published.

GI#1013 public workers are complete. PW1–PW6 functional acceptance is integrated through core #1052 and browser #28; the owner accepted the performance scope after #1056 (`536dfa56`) on 2 January 2027. GAP-001 is resolved on next, with no further tuning selected. See the [owner acceptance](roadmap/records/public-worker-pw6-acceptance.md#owner-acceptance-2-january-2027). Release allocation and publication remain separate; this completion update uses documentation checks only.

GI#555: compiler-error and text-explanation colouring is accepted on `next`,
not yet released. The owner accepted the first scope on 31 December 2026;
[completion evidence](roadmap/records/terminal-diagnostic-colours.md#owner-acceptance-31-december-2026)
reuses focused Linux/macOS checks. The PW1 seed refresh includes this compiler work; a future release must pair it
with the native terminal metadata support. Wider CLI styling is
optional and unselected; no release allocation or publication is implied.

[Alpha.20 is published](releases/ALPHA20_RELEASE_ACCEPTANCE.md). Native delivery
reused accepted packages and focused evidence; no full verification ran. The signed
macOS installer and public assets passed verification. This Mac now runs alpha.20.
Browser 0.6.0 is published from its accepted artifact.

Installer defaults and documentation select alpha.20.
Published installation passed Ubuntu 22.04/24.04 and macOS 15. VS Code 0.3.0 is public,
with its actual 0.2.0 upgrade accepted. Website PR #98 is published, including the
browser playground and runtime-diagnostics guide. Main-to-next reconciliation
preserves the released tree and both branches' ancestry on integration of this
change, reusing the accepted validation. See the
[reconciliation record](releases/ALPHA20_RELEASE_ACCEPTANCE.md#development-branch-reconciliation).

GI#139: the VS Code 0.3.0 candidate adds Run with source diagnostics, interactive
terminal execution and clickable workspace locations. See the
[editor integration contract](../editors/vscode/RUNTIME_DIAGNOSTICS.md). An additive
source-map location line supports navigation without changing bytecode or map
identity. Publication and release allocation remain separate; alpha.19 is detected
as unsupported before application execution. Focused evidence is recorded in the
delivery PR; existing #994 runtime evidence is reused.


GI#136 / RM#50: the first source-aware runtime diagnostic delivery is complete.
PRs #992–#994 deliver bounded native capture, project-aware replay and automatic
source/saved/project diagnostics through `run --source-errors`. The initial
policy remains opt-in: ordinary runs keep their existing path. Default activation
and cache integration are follow-ups rather than completion gates. See the
[accepted design and cost evidence](roadmap/records/source-aware-runtime-errors-design.md),
[runtime guide](guides/RUNTIME_ERRORS.md) and
[implementation record](roadmap/records/runtime-failure-capture.md).
Focused Linux/macOS checks and sanitizers passed on the implementation revision;
this completion batch reuses them and checks documentation only. No full
verification, release allocation or website publication.

GI#139 / RM#54: basic VS Code support is implemented in [the editor extension](../editors/vscode/README.md), delivered by [PR #983](https://github.com/sproates/panackelty/pull/983) on integration. It provides alpha.19 syntax highlighting and editing configuration with standalone VSIX packaging. TextMate scope tests, all 1,079 tracked source files and isolated installed-editor acceptance on macOS (VS Code 1.96.4 and 1.147.0) pass. No compiler/runtime changes or full verification. Focused hosted minimum/stable editor acceptance passes on Linux/macOS. Marketplace publication, Windows editor-host acceptance and richer language-server features remain separate.

GI#586: [PR #982](https://github.com/sproates/panackelty/pull/982) delivers HTTPS error reporting on integration. `TlsVerificationFailure` now distinguishes certificate/trust verification from other TLS failures across HTTP clients and streams. Package downloads use a specific verification diagnostic; default TLS rendering omits raw native text. Existing exhaustive enum matches need the additional case. Focused local real-TLS, package-acquisition and unit checks pass. The PR records the final Linux/macOS acceptance; integration requires those focused jobs to pass. The manual HTTP workflow builds the package coordinator and runs only the affected reporting checks. No full verification ran. Release allocation remains unassigned.

## Alpha.19 and independent HTTP installation accepted

[Alpha.19](releases/ALPHA19_RELEASE_ACCEPTANCE.md) was published on 24 December
2026 after owner-approved PR #972. It fixes official HTTP asset acquisition.
Both native archives and the signed/notarised installer passed focused acceptance;
unchanged component validation was reused and no full verification ran.

HTTP server 0.1.0 now passes real public installation, serving, recovery, rollback
and uninstall on Linux and macOS with the alpha.19 manager and retained alpha.18
runtime. This Mac's stable installation is alpha.19, with older releases retained.
Website/default-pin promotion is complete through core PR #974 and website PR #97.
The live website selects alpha.19 and documents both maintenance releases.
Main-to-next reconciliation is complete on integration of this change, preserving
the later public-HTTP acceptance harness and retiring the one-off alpha.19
validation exception. The browser remains alpha.17; unrelated future scope is unallocated.
See the [reconciliation record](releases/ALPHA19_RELEASE_ACCEPTANCE.md#development-branch-reconciliation).

## Alpha.18 native maintenance release published

[Alpha.18](releases/ALPHA18_RELEASE_ACCEPTANCE.md) was published on 23 December 2026
from `e119656f` after owner-approved PR #969. It supplies the toolchain support
needed for independent HTTP releases. The focused release workflow passed using
recorded core evidence and fresh archive/installer acceptance; no full verification
ran. Public-download and isolated alpha.17-to-alpha.18 upgrade checks passed.
Stock alpha.18 rejects GitHub's signed HTTP asset redirect. That limitation is
corrected by published alpha.19 and accepted as described above. See the
[publication and installation record](releases/HTTP_0_1_0_ACCEPTANCE.md).
Future language scope remains unallocated.

## Future alpha release planning

Owner decision, 22 December 2026: alpha.17 is released; the former alpha.18,
alpha.19 and alpha.20 allocations are combined as **Future alpha releases**.
The work and its boundaries remain, without individual release assignments or
an automatic one-release shift when priorities change. The next release’s scope
will be selected explicitly. See the [current planning record](roadmap/records/next-release--agreed-scope-2026-10-06.md#future-alpha-releases).
The alpha.17 completion evidence and dated allocation history below remain intact.

## Release efficiency work, 23 December 2026

**Current position, 26 December:** the independent HTTP application is published
and functionally accepted, including command migration and recovery. The
[bounded startup comparison](roadmap/records/http-startup-comparison.md) is complete:
local repeat-launch readiness medians are 0.56–0.73 seconds independently installed
and 0.24–0.27 seconds bundled. Direct VM controls point to managed dispatch as the
next optimisation target. Performance is not accepted and GI#106 remains open.
The selected follow-up removes duplicate generation/registry checks within each
application-admission phase, retaining fresh validation at mutation and lease
gates. Its interleaved local comparison improves independent readiness medians
from 0.600 to 0.525 seconds, with 35 fewer external utility calls. The bounded
change is integrated through PR #977; broader startup acceptance remains open.
The generic release-reuse rehearsal still needs an eligible producer: alpha.19's
focused release skipped complete validation and its producer capture. Do not run
full verification solely to manufacture that evidence. Dated checkpoints below
record the delivery sequence rather than reopening completed HTTP work.

The owner selected the validation-reuse rules and independent HTTP application
pilot from the [release boundary plan](roadmap/records/release-boundaries-and-validation-reuse.md).
The implementation branch adds a Panackelty eligibility checker with strict
identity/status/expiry rules and a source application packaged against published
alpha.17. Local rejection contracts and the isolated HTTP install/serve/update/
rollback lifecycle pass; the latter took 8 seconds on macOS, excluding runtime
acquisition. [Focused hosted acceptance](https://github.com/sproates/panackelty/actions/runs/51292474910)
passed on Linux and macOS in 37 seconds overall, including runtime acquisition;
the application lifecycle took 12s/14s respectively. PR #959 is merged into `next`
as `039127d7`, after focused required checks. Full validation, core smoke and package
builds were not selected. This is a pilot, not a published application.

The follow-up implements canonical environment capture, isolated validation and
authenticated GitHub evidence acquisition. Focused fixtures cover input/attempt
binding, successful validation followed by failed packaging, archive integrity,
expiry races, malformed metadata and failure preservation. PR #960 merged into
`next` as `4887869f` after all required focused checks passed on `5436f943`.
The merged tree matches that checked revision. The [release plan](roadmap/records/release-boundaries-and-validation-reuse.md)
links the hosted evidence. Full validation, core smoke and package builds were
not selected; the post-merge push reused the validated tree.
Live positive acceptance awaits the first ordinary required release-validation job
producing a real capture. PR #962 implements optional manual-release reuse,
merged into `next` as `62a3c249` after focused checks on `ea89fc26`:
blank evidence inputs run fresh checks, while an explicit run/attempt must pass
authenticated acquisition before complete validation can be skipped. Invalid
evidence stops the release. Reuse audits cannot become fresh producer records.
Focused selector and workflow contracts cover this route; live reuse acceptance
remains open. Reserved-command migration was subsequently delivered. The native
archive slice now implements independent per-platform reuse from original
successful package jobs, with exact source/digest/inventory checks, attempt-bound
artifacts and preserved build provenance. Fresh builds remain the default;
signing and final publication gates still run. Live archive acceptance requires
a real producer and an authorised unpublished rehearsal. PR #963 merged as
`4d90daf3` after focused checks on `c2500169`. An explicit `rehearsal=true` route
now requires all producer identities, forbids fresh validation/native builds and
excludes publication while retaining signing and complete asset verification.
Live acceptance was blocked at this checkpoint by the older alpha.17 producer,
which lacked the new evidence. Promotion to `main` subsequently completed, but
the focused alpha.18/19 releases did not create complete-validation producer
evidence. Wait for an ordinary required producer; no full run is started solely
for this acceptance.
No language release or release allocation is made.

The next selected task has an
[independent HTTP command ownership and migration design](roadmap/records/independent-http-command-ownership.md).
It retains `panack http-server`, makes independent updates explicit, and defines
publisher authority, recovery, launcher migration and toolchain compatibility.
The [first implementation](internals/INDEPENDENT_HTTP_TOOL.md) now provides
official ownership, managed dispatch, retained-copy repair/rollback, explicit
return to the bundle and capability-checked installer/toolchain transitions.
Online repair now reconstructs missing or damaged HTTP payload pairs from recorded
official bytes and the retained toolchain, with exact original-pin admission.
Offline repair still requires an intact copy; a missing recovery record or runtime
stops reconstruction. Publication and live released-version acceptance subsequently
completed. The startup comparison above records the outstanding performance
limitation. Focused checks replace full verification
for this batch; the release-evidence live rehearsal remains separately blocked.

The [independent HTTP publication integration](internals/HTTP_TOOL_PUBLICATION.md)
adds manual main-only rehearsal/publication, exact source/runtime pins, one archive
checked on Linux and macOS, and create-only tag/draft/asset verification. Release
jobs use published runtimes and do not rebuild core or sign installers. Alpha.18 now supplies the published ownership-capable toolchain and the workflow
is on main. The live rehearsal passed on Linux and macOS using the published
alpha.18 runtime, with publication disabled. HTTP 0.1.0 was subsequently published
with owner approval after verified recovery of its draft. Its public installation
limitation and focused fixes are recorded above. Subsequent stock alpha.19
consumer acceptance passed on Linux and macOS, closing the installation gate.

## Current alpha.17 completion checklist

Updated 22 December 2026. Use [Alpha.17 release readiness](releases/ALPHA17_RELEASE_READINESS.md)
for the agreed scope, completed guides/examples, acceptance decisions and release order.
Ergonomics, native-owned cooperative concurrency and the first parser/crawler
version retain their accepted implementation status. Installation is functionally
integrated; the owner accepted managed startup as a known alpha.17 limitation.
Signing provisioning, the pristine-Mac rehearsal and final published-package
graphical/lifecycle checks passed. Final-package testing used the rehearsal VM
with active Panackelty state cleared, including two users and post-reboot execution.
Cross-version managed transitions await a second compatible published version.
Repository HTML/crawl docs are merged through PR #934; the refreshed website
snapshot was published through owner-approved [website PR #92](https://github.com/sproates/panackelty-website/pull/92).
Production deployment and live verification passed on 22 December. Alpha.17 native packages
and the browser-runtime dependency bundle were published on 22 December through
[run 51101352685](https://github.com/sproates/panackelty/actions/runs/51101352685).
All 11 public assets match the tested artifacts; macOS signing, notarisation and
downloaded-package Gatekeeper checks passed. Native, browser and website publication
are complete. Practical demonstrations and repository ergonomics/concurrency guides
are now integrated through PRs #936, #938 and #939.

**Developer-tool demonstrations:** the [completion batch](roadmap/records/developer-tools-examples.md)
delivers configurable discovery, subprocess handling and a tiny build loop with
source/saved and package-relocation acceptance. The [typed HTTP batch](roadmap/records/typed-http-exchange.md)
completes GI#166; the [language guides](roadmap/records/alpha17-language-guides.md)
complete the repository ergonomics/concurrency guide gap.

**Release candidate preparation:** `VERSION`, bundled project manifests and
regenerated locks now select `0.1.0-alpha.17`. The changelog and v10 migration
guidance are published. Native alpha.17 and website downloads are live; the public installer
now selects alpha.17 through PR #953. The [acceptance record](releases/ALPHA17_RELEASE_ACCEPTANCE.md)
records source promotion through [PR #945](https://github.com/sproates/panackelty/pull/945),
whose original candidate validation passed on 21 December. The current promotion
refresh incorporates PRs #946–#948 from integration baseline `6754982e`, including
the validated project-input cache improvement and refreshed compiler seed.
The refreshed candidate is now merged into main through owner-approved
[PR #949](https://github.com/sproates/panackelty/pull/949), at `1035d897`, with
all 33 checks passed and the merged tree identical to the validated head.
Publication notes were finalised in owner-approved PR #950. The first release
attempt passed complete validation and Linux native archive smoke, then stopped
on an incomplete browser-runtime source inventory. The focused correction and
remaining artifact acceptance are recorded in the release acceptance document.
PR #951 corrected that inventory; the successful retry published native archives,
the signed macOS package and the browser-runtime dependency bundle at `03e7a020`.
Public archive installation/acquisition passed on Ubuntu 22.04, Ubuntu 24.04 and
macOS 15. Browser v0.5.0 is published and its public checksum verified. Final
macOS package checks passed; [the delivery record](internals/MACOS_RELEASE_DELIVERY.md#published-alpha17-package-acceptance-22-december-2026)
distinguishes the cleared application baseline from the earlier pristine-OS test.
The final guide/evidence PR #954 merged as `22c6dd86`. Website PR #92 merged as
`1ddbe190`; [publication run 51165259056](https://github.com/sproates/panackelty-website/actions/runs/51165259056)
reused the exact validated PR artifact and passed live page, playground asset and
provenance comparisons. Both article release notes are live; an interactive
production playground run printed `Hello, browser!`. Publication work is complete.
Managed cross-version update/rollback remains unavailable until a second compatible
release exists. Validation speed remains the agreed first post-release priority.

**Validation efficiency:** the owner requested measurement and improvement of the
three largest runtime groups after the release checks took over two hours.
The [runtime-validation record](history/performance/RUNTIME_VALIDATION_REUSE.md)
records all 34 units passing locally and on both hosted platforms, with group
elapsed time reduced by 48.2% on Linux and 40.4% on macOS. PR #946 also corrects
a source-startup wait and the profiling job's backstop; the record distinguishes
macOS's complete successful tests from its subsequent job-boundary cancellation.
This work does not reopen parser/crawler functionality or publish alpha.17.
The follow-up shares HTML test compilation and prepares repeated application
matrices, retaining explicit source integration cases. Both hosted platforms pass
all 34 units with two workers: 25m34s on Linux and 23m29s on macOS. The four-worker
experiment failed Linux's first source lifetime checkpoint and was slower there;
that scheduling change is reverted, with no relaxed assertions or timeouts.
PR #948 then moves validated project-input reuse ahead of parsing, retaining
descriptor, dependency-content and physical-root checks. All 34 units and the
cache regressions pass on both hosted platforms: **10m14s on Linux and 14m09s on
macOS**, meeting the under-15-minute investigation target for these groups.
The same performance record contains the matched local comparison, hosted
observations and limits. Wider GI#106 acceptance remains the owner's decision.
These changes are integrated and promoted to main. Complete runtime validation
now takes roughly 50 minutes on Linux and 60 minutes on macOS. The owner agreed
that validation speed is the first post-release engineering priority, targeting
complete release validation below 30 minutes without losing coverage. That goal
requires measured feasibility work; it does not delay alpha.17 publication or
close GI#106.

26 December: the [bounded validation-cost diagnosis](history/performance/VALIDATION_COST_DIAGNOSIS_2026_12.md)
reuses successful nightly profiles instead of launching full verification. Fresh
runtime validation remains 43m05s on Linux and 61m39s on macOS. The existing
34-suite pool takes 9m00s/14m02s; serial HTML groups outside it consume another
11m25s/17m55s. The proposed next batch extends per-entry/shared preparation to
the eight costly serial HTML groups, retaining the two-worker limit and complete
assertions. The complete local tree-suite feasibility pair passed in 236.91s
and 182.72s using the existing per-entry cache, with identical invocation/outcome
inventories and output. No validation implementation is changed by this diagnosis.
Even eliminating all serial HTML time would not meet the complete
under-30-minute goal on macOS; GI#106 and whole-validation acceptance remain open.

The [eight-suite implementation](history/performance/HTML_FOUNDATION_VALIDATION_REUSE.md) extends shared compilation from 36 to 53 programs and the bounded pool from 34 to 42 leaves. The default still runs every leaf; focused selectors cover the 36 HTML leaves or the eight newly pooled foundations. Standalone entry points, real-site project checks and mutable-reference invalidation remain. A passing local two-worker pair takes 254.41s with standalone programs and 93.62s with shared preparation (63.2% less elapsed time). Focused hosted acceptance passed all 36 selected HTML leaves on Linux/macOS. PR #979 is merged. This is focused evidence, not a new whole-validation timing claim.

The [bounded handle-suite follow-up](history/performance/HTML_HANDLE_VALIDATION_REUSE.md) shares ownership preparation and schedules five independent groups with the existing two-worker limit. The complete local pair passes in 241.95s before and 133.18s after (45.0% less elapsed time; 16.9% less combined CPU). All five groups pass focused Linux/macOS acceptance. Assertions and project/privacy boundaries are retained. PR #980 merged at `791ea55b`; whole-validation acceptance remains open.

The [bounded nested-runner diagnosis](history/performance/NATIVE_ORACLE_RUNNER_DIAGNOSIS_2026_12.md) preserves all 646 assertions and rejects a broad disposable-cache change: local elapsed time is 178.19s without it and 179.86s with it. The temporary observer is removed. The follow-up passes all three complete CLI groups in 89.40s but finds no useful shared-preparation change: the proof group spends 15.02s in subprocesses and only 0.12s matching output. This bounded investigation stops without code changes; the next scheduled nightly profile will guide further work. No full verification ran and GI#106 remains open.

The [planning reconciliation](roadmap/records/alpha17-planning-reconciliation.md)
preserves unique material from PRs #787, #788 and #790 and supersedes those older
proposals on validated integration. Release gates remain unchanged.

## Delivery evidence and historical checkpoints

The dated entries below preserve delivery evidence. Statements such as "next",
"remaining" and earlier release allocations describe their checkpoint, not a
second current backlog. The readiness checklist above supersedes those status
claims, including the older scope section near the end of this file.

**Managed launch cost, 20 December 2026:** the current
[bounded investigation](internals/MANAGED_LAUNCH_PERFORMANCE.md) identifies shell
process overhead and batches permission probes without removing checks. Forty
fewer utility launches improve observed timings; startup acceptance remains open.

**Install/create/run acceptance, 20 December 2026:** the integrated
[joined journey](internals/INSTALL_RUN_ACCEPTANCE.md) passes locally with separate
author/recipient homes, automatic PATH discovery, a stateful HTTP service and
application publication/update/rollback. PR #931 is merged with all hosted checks passed. Bounded measurements expose managed
startup cost; performance acceptance and release gates remain open.

**Offline HTTPS application sources, 20 December 2026:** the integrated
[batch](internals/APPLICATION_OFFLINE_HTTPS.md) adds exact URL/digest selection
from retained source and dependency caches, recovery-copy fallback and unchanged
cleanup boundaries. PR #930 is merged with hosted checks passed. Signing,
notarisation, clean-Mac graphical acceptance and published-version interoperability
remain release gates.

**Interrupted invocation recovery, 20 December 2026:** the integrated
[batch](internals/INVOCATION_RECOVERY.md) adds `panack toolchain recover`, inherited
lifetime locks, interruption-safe record archival and additive runtime capability
checks. Live descendants block recovery; legacy/partial records and unknown lock
barriers remain preserved. PR #929 is merged with hosted checks passed.

**Application repair and rollback, 20 December 2026:** the integrated
[batch](internals/APPLICATION_RECOVERY.md) adds exact offline repair and complete
command-set rollback with independent recovery copies, immutable history and
preserved damaged originals. PR #928 is merged with hosted checks passed.
Invocation recovery is integrated through PR #929. Website guidance waits
for alpha.17.

**Dependency addition and project preparation, 20 December 2026:** the integrated
[batch](internals/PROJECT_PREPARATION.md) adds path/archive/Git/bundled dependency
addition, pin-preserving run preparation, strict/offline modes and interrupted
change recovery. PR #927 is merged with hosted checks passed; remaining
application lifecycle and release acceptance stay open. Website guidance waits
for alpha.17.

**Project creation and bundled HTTP, 19 December 2026:** the integrated
[batch](internals/PROJECT_CREATION.md) adds `init` with an optional HTTP starter,
prepared manifests/locks, current-directory run and named bundled-server dispatch.
[PR #926](https://github.com/sproates/panackelty/pull/926) passed hosted checks and
is merged into `next`; no website or release is published.

**Application publishing and source installation, 19 December 2026:** the current
[batch](internals/APPLICATION_PUBLISHING.md) adds `pack`, explicit asset selection,
immutable directory/Git installs, source-aware updates and offline Git commit reuse.
Integrated into `next` through [PR #925](https://github.com/sproates/panackelty/pull/925), with hosted Ubuntu/macOS checks passed; no release or website is published.

**Runtime acquisition and release discovery, 19 December 2026:** the current
[batch](internals/RUNTIME_ACQUISITION_DISCOVERY.md) adds automatic exact-runtime
preparation for applications, available-release listing and stable/alpha channel
updates. It preserves application pins and default selection, and refuses missing
offline runtime inputs. Focused local validation and independent review are complete, with both findings
addressed. Integrated into `next` through [PR #924](https://github.com/sproates/panackelty/pull/924), with hosted checks passed.
The installer/toolchain stack, PRs #915–#921 and #923, is merged into `next`.
Published-version interoperability and macOS release acceptance remain open.

**Protected entry and retirement, 19 December 2026:** the combined
[implementation](internals/PROTECTED_ENTRY_COORDINATOR.md) routes public launchers
through stable supervision, pins generations before execution, migrates protocol-2
state with exact journal recovery, and provides reference-aware runtime uninstall
and cleanup. Retirement preserves original receipts and supports exact
reinstallation. Focused installed/interruption evidence is recorded alongside
remaining release gates. PR #923 delivers the batch with focused Ubuntu/macOS checks; no release,
stable local installation or website has been changed.

**Exact updates and rollback, 19 December 2026:** `toolchain update VERSION
[--offline]` acquires and selects without downgrading or adding explicit retention.
Rollback preserves the current application registry and toggles retained selections.
See the [delivery record](internals/TOOLCHAIN_UPDATES_ROLLBACK.md). Integrated into `next` through PR #923. Protected removal is covered above. Release discovery and application runtime acquisition are covered by the batch above.

**Exact-version toolchain commands, 19 December 2026:** `panack toolchain install
VERSION [--offline]`, `use VERSION` and local `list` are integrated into `next` through PR #923. Receipts preserve official/local provenance and explicit retention;
selection verifies contents, executable permissions and capabilities while keeping
application pins unchanged. See the [acceptance record](internals/EXACT_TOOLCHAIN_COMMANDS.md).
Update, rollback and protected removal are covered above. Release discovery and application runtime acquisition are covered by the current batch.
Published-version interoperability is not yet proven.

**Shared manager foundation, 19 December 2026:** the
[implementation record](internals/SHARED_MANAGER_FOUNDATION.md) covers atomic
runtime/application generations, legacy migration, versioned manager dispatch
and supervised core-command leases. Focused acceptance and independent review
are complete with findings addressed; integration is complete through PR #923. Exact-version
commands and protected runtime removal are covered above; discovery is covered by the batch above.

**Toolchain installation/upgrades design, 19 December 2026:** the
[proposal](design/TOOLCHAIN_INSTALL_UPGRADES.md) separates `panack toolchain`
commands from application updates and specifies pinned runtimes, shared-generation
activation, migration, rollback and release discovery. The implemented subset
is recorded above; the current batch adds discovery and application runtime acquisition.

**Application updates and cleanup, 19 December 2026:** explicit archive updates
replace the complete command set and retain the prior revision. Native supervised
invocation protects running tools with use leases; explicit cleanup preserves
active/previous revisions and resumes interrupted deletion while refusing altered
survivors. Focused tests and independent review pass with findings addressed;
integration is complete through PR #923. See the [lifecycle record](internals/APPLICATION_LIFECYCLE.md).
Repair/rollback are integrated through PR #928. Invocation recovery is integrated
through PR #929; the current batch adds offline HTTPS source reuse. Shared generations are
covered by the foundation above.

**Application installation and dispatch, 19 December 2026:** local/HTTPS archives
can declare named tools, restore publisher-locked dependencies and compile once
at installation. `panack NAME` runs retained bytecode/runtime from the caller's
directory; list/info/uninstall and atomic multi-command registration are included.
Focused tests and independent review are complete, with findings addressed;
integration is complete through PR #923. See the [application acceptance record](internals/APPLICATION_INSTALLATION.md).
Git/working-directory root sources and pack are integrated through PR #925.
Built-in HTTP dispatch and project creation are integrated through PR #926;
dependency editing and automatic run preparation through PR #927. Remaining
lifecycle work is recorded above. RM#163 is still in progress; no release is published.

**Installer foundation, 19 December 2026:** automatic Bash/zsh PATH integration,
verified local-archive installation and the macOS arm64 `.pkg` build/bootstrap
are integrated into `next` through PR #923. Focused tests cover shell migration,
interruption and sandboxed package activation. Independent review is complete and
all findings are addressed. See [foundation contracts and acceptance](internals/INSTALLER_FOUNDATION.md).
Signing/notarisation credentials and clean-Mac graphical acceptance remain open;
no `.pkg` is published or installed as this Mac's stable toolchain. The application
batch above adds named tools; the shared manager foundation adds generations.
The foundation does not complete RM#163 or reopen accepted language/library work.

**Nightly regressions, 19 December:** [PR #922](https://github.com/sproates/panackelty/pull/922)
corrects comparison-source policy, missing isolated fixture tools and lost project
stdin in the launcher's background `dash` children. Cross-shell controls and a
Linux before/after lifetime reproduction cover the correction. The PR records
integration and exact-source hosted acceptance; the
[investigation](roadmap/records/nightly-launch-resilience.md) distinguishes its
focused three-platform gate from full scheduled nightly confirmation.

**HTML/crawl repository documentation:** the current batch supplies complete
HTML, crawler execution/policy/report/frontier and URL references, two practical
guides, checked complete programs and canonical package navigation. The
[surface inventory](internals/HTML_CRAWL_DOC_COVERAGE.md) records coverage and
validation. [Website documentation](roadmap/records/html-crawl-documentation.md)
has a reviewed nine-page snapshot and phone/desktop layout evidence in website
draft PR #92. Owner preview review and release-time production integration remain.
Publication remains gated on alpha.17 release; this does not accept further
parser performance work or publish a website.

**HTML parser and crawler: first version accepted by the owner on 18 December
2026.** The [acceptance decision](roadmap/records/html-functional-completion.md#first-version-acceptance)
credits the completed functional programme and accepts this version with its
recorded performance limits. The Beautiful Soup speed target remains unmet;
further optimisation is deferred and does not block first-version acceptance.
Release allocation, installed-consumer release acceptance and publication remain
separate. No release or website publication is authorised by this decision.

The owner-authorised [bounded performance feasibility pass](roadmap/records/html-performance-feasibility.md)
has completed its fixed-workload experiment. Ordinary complete extraction has a
1,549 ms median; costs remain spread across parsing, preparation and extraction.
The recommendation is no further small HTML-library batch as a credible route to
the agreed target. Independent review is approved and its feedback addressed;
the record takes effect on validated integration. Performance
target attainment remains open; the later first-version acceptance above removes
further architecture/performance work as an implementation-acceptance prerequisite.
No production change or further performance batch is authorised by this pass.

The [comparative correctness/usability assessment](roadmap/records/html-comparative-acceptance.md)
supplies the final functional-completion evidence on validated integration:
30 handbook outcomes, four preserved responses and six complete crawl scenarios,
with independent oracles and explicit backend/policy differences. Review findings
are addressed. Performance remains unaccepted; no new tuning batch or release
allocation/publication is selected by this checkpoint.

The [crawl lifetime acceptance](roadmap/records/crawl-lifetime-acceptance.md)
passes repeated concurrent crawling, retained/released output checkpoints,
deterministic failures and recovery in one process. Source and saved v10 each
complete 296 application fetches with exact records and reports. Raw RSS readings
are recorded without claiming leak proof or performance acceptance. PR #910
delivered this bounded functional acceptance.

The [supported-conformance audit](roadmap/records/html-supported-conformance.md)
consolidates parser and tokenizer evidence, corrects stale restrictions and adds
174 previously unselected trees without parser changes. PR #909 delivered the audit:
925 of 928 unique locally pinned tree cases are selected; three historical
instruction expectations are explicit exclusions.

The [nested-section handbook example](roadmap/records/html-nested-sections.md) uses the public HTML API and JSON encoder to preserve parent/child ownership, ignore inert/foreign subtrees and validate all records before output. PR #908 delivered the complete application with explicit limits and error paths.

The [HTML/crawl functional-completion plan](roadmap/records/html-functional-completion.md) prioritises complete applications, supported-conformance evidence and sustained crawl acceptance. Dedicated performance tuning is paused; existing gains and the unmet Beautiful Soup target remain recorded. PR #907 delivered exact JSON encoding, catalogue JSON Lines and detailed failure reporting. No release allocation is implied.

The [first HTML pipeline batch](roadmap/records/html-pipeline-batch.md) is complete within the owner’s two-hour cap, with independent review findings addressed. Complete extraction improves by 28% on 1,024 cards and 75% on long text; stable real-page medians improve by 49–69%. The eight-workload comparison still misses the Beautiful Soup target. No second batch is automatic; lifecycle/crawl acceptance, broader conformance and publication remain open.

[Direct navigation construction](roadmap/records/html-direct-navigation-build.md) removes the empty-slot rewrite during public document preparation. The change reduces preparation work without increasing limits; raw parsing remains the larger performance target. Delivery takes effect on validated integration, with overall performance acceptance still open.

[Larger extraction workloads](roadmap/records/html-extraction-scale.md) now provide exact-output and memory/timing evidence for 128–1,024 cards. All records pass under default budgets, but parsing/preparation dominates a substantial throughput gap against the external backends. Performance is not accepted; that historical diagnosis is complete and functional completion now takes priority.

[Real-site acceptance](roadmap/records/html-real-site-acceptance.md) extends the
catalogue evidence with four unchanged production responses from three origins,
one actual next-page traversal, offline source/saved checks and independent
extraction comparisons on validated integration. Wider conformance, larger-workload
memory/throughput and release acceptance remain open.

[Practical catalogue acceptance](roadmap/records/crawl-practical-acceptance.md) adds
pagination and CSV export with an independently specified local-shop fixture.
Source/saved checks and a bounded Beautiful Soup/Scrapy comparison provide
application evidence on validated integration. Broader comparative and release
acceptance remain open.

[Wider parser conformance](roadmap/records/html-wider-conformance.md) adds all 115
tests2/tests6 cases in both scripting modes, including 13 fragments and doctype
identifier comparisons, on validated integration. No parser implementation changes
were needed for these cases. Wider corpus and comparative acceptance remain open.

RM#191 / GI#789, current on 18 December 2026: public HTML parsing/querying and
development packaging, live extraction, a bounded same-origin frontier and rolling
concurrent crawling are delivered on `next`. [Typed routes and processing identity](roadmap/records/crawl-routes-identity.md)
add run-owned registration for different context types, bounded indexed admission
and a complete catalogue-to-product example on validated integration. Independent
review feedback is addressed; focused source/saved, native/sanitizer and compiler
bootstrap checks passed. This does not allocate a public release.

[Bounded redirect handling](roadmap/records/crawl-redirect-handling.md) adds explicit
same-origin following, chain deadlines and final-URL discovery.

[Robots policy and pacing](roadmap/records/crawl-robots-pacing.md) add prepared site
rules, coordinated request starts and explicit skipped-fetch outcomes.

[Bounded GET retries](roadmap/records/crawl-retry-handling.md) add opt-in transient
recovery within the original deadline, without replaying handlers or sink writes.
Delivered in [PR #892](https://github.com/sproates/panackelty/pull/892), with
independent review findings addressed and local/hosted checks passed.

[Explicit origin scopes](roadmap/records/crawl-scope-policy.md) add multi-origin
allowlists, destination-specific site policies and bounded in-scope redirects.
Independent review findings are addressed and focused validation passed; delivery
takes effect on validated integration into `next`.

[Direct route captures](roadmap/records/crawl-route-captures.md) let registered
handlers retain bounded immutable configuration, including generic factory results.
Delivery takes effect on validated integration into `next`.

The [recorded fostered-table budget breach](roadmap/records/html-foster-budget.md)
is resolved on validated integration without raising limits.

The [document-tree audit](roadmap/records/html-tree-conformance.md) expands the
pinned corpus from 90 to 109 selected trees on validated integration. The three
remaining exclusions are historical processing-instruction expectations; the
current instruction corpus is checked separately.

Remaining programme work is wider parser conformance and
practical/comparative acceptance against Beautiful Soup/Scrapy. Public release
and website reference publication remain outstanding. The [milestone register](roadmap/records/html-crawl-milestones.md)
is the current detailed status; historical percentages are not current estimates.

## Historical HTML/crawl delivery notes

The entries below retain their original checkpoints. Statements of remaining
work and provisional estimates in them are superseded by the current summary and
milestone register above.

RM#191 / GI#789: [typed source crawl invocation](roadmap/records/crawl-source-run.md) adds the local `crawl/run` entry point, acknowledged async sinks, explicit finalisation and an opaque report. Source/saved HTTP execution and cancellation exercise the bridge. Delivery takes effect on validated integration into `next`; multi-page frontier, URL policy, retries and comparative acceptance remain ahead.

RM#191 / GI#789: [native terminal observations](roadmap/records/crawl-terminal-observations.md) retain the first observed stop reason and a bounded copied sink diagnostic. Real HTTP report projections read owner facts, including failure after acknowledgement and preservation of earlier stops. Delivery takes effect on validated integration into `next`; the source async bridge remains ahead.

RM#191 / GI#789: [source report contract](roadmap/records/crawl-report-contract.md) adds an opaque single-page report with separate handler, stop, delivery and sink outcomes. Source/saved assertions and real HTTP projections check the contract. Delivery takes effect on validated integration into `next`; the typed async execution bridge and source run entry point remain ahead.

RM#191 / GI#789: [single-page invocation ownership](roadmap/records/crawl-invocation-owner.md) composes bounded typed context admission, HTTP-capable worker execution, acknowledged output, cancellation and guarded teardown. Two real-HTTP routes exercise different context types. Delivery takes effect on validated integration into `next`; the source package entry point and full crawler remain ahead.

RM#191 / GI#789: [source emission acknowledgement](roadmap/records/crawl-source-emission.md) connects typed source sends to explicit sink outcomes, with invocation-bound authority, completion-pressure handling and cancellation accounting. Real HTTP handlers emit sequential records through the adapter. Delivery takes effect on validated integration into `next`; public one-page crawl composition remains ahead.

RM#191 / GI#789: [bounded item delivery](roadmap/records/crawl-item-delivery.md) adds typed snapshot ownership, explicit sink acknowledgement and failure outcomes, cancellation accounting and separate finalisation. The real-HTTP extraction fixture delivers records after worker teardown. Delivery takes effect on validated integration into `next`; public emission and the complete one-page adapter remain ahead.

RM#191 / GI#789: [owned-worker HTTP integration](roadmap/records/crawl-http-worker-gate.md) adds an explicit native transport grant and exercises typed source routes against a real local HTTP server. Delivery takes effect on validated integration into `next`; acknowledged item delivery and the public crawl adapter remain ahead.

RM#191 / GI#789: [live HTML extraction](roadmap/records/html-live-extraction.md) composes the public HTTP and HTML packages in a complete single-URL selector command. Local Panackelty-server cases cover source/saved success and failures. Delivery takes effect on validated integration into `next`; crawler orchestration and comparative acceptance remain open.

RM#191 / GI#789: [recovered-page preparation](roadmap/records/html-recovered-preparation.md) replaces quadratic ordering/remapping with paged indices and balanced assembly. The batch targets complete extraction from 512/1,024-row recovered pages within existing defaults. Delivery takes effect on validated integration into `next`; broader conformance, comparative acceptance and crawling remain open.

RM#191 / GI#789: [HTML packaging](roadmap/records/html-package.md) makes the public API an explicit `panackelty.html` dependency, imported as `html/document`, and includes it in development native archives. The product and dynamic-ID examples use that dependency. Delivered on `next` through [PR #874](https://github.com/sproates/panackelty/pull/874); publication, larger recovered-page preparation, comparative acceptance and crawling remain open.

RM#191 / GI#789: [input-character recovery](roadmap/records/html-input-character-recovery.md) retains control/noncharacter input with diagnostics across tokenizer contexts, preserves state-specific NUL recovery and admits 72 previously unsupported corpus cases. Delivery takes effect on validated integration into `next`. Public queries/packaging, broader conformance, crawling and comparative acceptance remain open.

RM#191 / GI#789: [HTML validation reuse](roadmap/records/html-validation-reuse.md) enables disposable validated compilation caches and one parallel focused cycle, preserving all assertions and source/bytecode coverage. This reduces development overhead without changing parser scope. Delivery takes effect on validated integration into `next`.

RM#191 / GI#789 uses [delivered and remaining milestones](roadmap/records/html-crawl-milestones.md), superseding historical percentage estimates below. The current [template batch](roadmap/records/html-template-content.md) adds separately owned contents, nested/table recovery and extraction isolation. Delivery takes effect on validated merge of [PR #864](https://github.com/sproates/panackelty/pull/864) into `next`. SVG/MathML support is already integrated through [PR #863](https://github.com/sproates/panackelty/pull/863). Public queries and crawling remain undelivered.

RM#191 / GI#789: [processing instructions](roadmap/records/html-processing-instructions.md) add distinct inert nodes, malformed-target recovery and placement throughout supported document contexts. Independent review corrected combined transient-output accounting. All 437 native assertions and 122 pinned trees pass, with two checked template exclusions. The performance follow-up did not reproduce the earlier large-foster slowdown; mixed costs and comparative acceptance remain explicit. Delivery takes effect on validated integration into `next`; fixed weights and the provisional 24.75-point estimate remain unchanged.

RM#191 / GI#789: [noscript policy and recovery](roadmap/records/html-noscript-recovery.md) adds explicit scripting-disabled fallback parsing and scripting-enabled raw text. Head recovery, body formatting/scope and table interactions are covered under the existing limits. All 18 pinned noscript trees are selected; focused native registration becomes 426 assertions. Delivery takes effect on validated integration into `next`; fixed weights and the provisional 24.75-point estimate remain unchanged. Further specialised contexts, public queries and crawling stay open.

RM#191 / GI#789: [doctype recovery and document modes](roadmap/records/html-doctype-recovery.md) adds complete doctype lexical states, retained declaration metadata and no-quirks/limited-quirks/quirks selection. The pinned corpus covers 772 supported declarations and 52 explicitly unsupported input-character cases. Independent review adds mode-boundary and precedence tests. Delivery takes effect on validated integration into `next`; the fixed weights and provisional 24.75-point estimate remain unchanged. Remaining specialised contexts, public queries and crawling stay open.

RM#191 / GI#789: [wrapper attributes and self-closing recovery](roadmap/records/html-wrapper-attribute-recovery.md) adds missing attributes from repeated html/body starts without replacing earlier values or changing node identity. Non-void self-closing starts remain open and diagnose after tree processing. Review corrections cover charged attribute scans, table lookahead and resource/error ordering. Pinned coverage selects 90 trees and 270 attribute cases; focused native registration has 406 assertions. Retained performance costs are mixed and comparative acceptance remains open. Delivery takes effect on validated integration into `next`; fixed weights and the provisional 24.75-point estimate are unchanged. Further tokenizer/document modes, templates, foreign content, public queries and crawling remain ahead.

RM#191 / GI#789: [head, document and special-tag recovery](roadmap/records/html-head-special-tag-recovery.md) adds early-end insertion-mode recovery, inert head metadata, image/br aliases and keygen void insertion. Review fixes preserve table context on stray template ends and cover late metadata provenance. Pinned coverage selects 89 trees; focused native registration has 396 assertions. Explicit tables cost 8.6–8.7% more in the retained controls, with overall performance acceptance open. Delivery takes effect on validated integration into `next`; fixed programme weights and the provisional 24.75-point estimate are unchanged. Duplicate wrapper attributes, non-void self-closing recovery and further parsing contexts remain open alongside public queries and crawling.

RM#191 / GI#789: [generic elements and additional text modes](roadmap/records/html-generic-elements-text-modes.md) removes the ordinary-name allowlist and adds inert iframe/noembed/noframes content, persistent plaintext tokenisation and late-title head restoration. Review fixes distinguish dialog's block start from its non-special stack category. Pinned coverage selects 70 trees and 14 text cases; focused native registration has 386 assertions. Measured costs, including slower small controls and explicit tables, remain explicit. Delivery takes effect on validated integration into `next`; fixed programme weights and the provisional 24.75-point estimate are unchanged. Specialised document rules, public queries, crawling and comparative acceptance remain open.

RM#191 / GI#789: [body elements and ruby annotations](roadmap/records/html-body-element-recovery.md) adds media/fallback containers, menu/dir, scope-dependent annotation endings and supported body content inside lists, headings and pre/listing. Review additions cover select interaction and table scope despite fostered parentage. The pinned corpus selects 68 trees; the focused native collection has 379 assertions. Largest ordinary-page controls improve slightly; explicit tables cost about 18 ms more. Delivery takes effect on validated integration into `next`. Remaining body/document rules, public queries, crawling and comparative acceptance stay open; fixed programme weights and the provisional 24.75-point estimate are unchanged.

RM#191 / GI#789: [select and option recovery](roadmap/records/html-select-option-recovery.md) adds current body-based select rules, omitted option/group endings, input/separator recovery and scope/formatting/table interactions. Review corrections preserve both separator diagnostics and strict error precedence. All retained HTML suites, 369 native assertions, 66 pinned trees, 90 integrity checks and complete extraction pass. Independent review supports the bounded performance disposition. Delivery takes effect on validated integration into `next`; programme weights and the provisional 24.75-point estimate are unchanged. Remaining body/document recovery, public queries, crawling and comparative acceptance stay open.

RM#191 / GI#789: [form and input recovery](roadmap/records/html-form-input-recovery.md) adds stable form pointers, nested-start recovery, retained open descendants and table form/hidden-input handling. Review corrections preserve formatting lookup after stack removal and explicit pre-body boundaries. All retained HTML suites, 361 native assertions, 90 integrity checks and complete extraction pass. Independent review supports the recorded mixed performance costs and retained controls. Delivery takes effect on validated integration into `next`; the provisional 24.75-point estimate and scope weights are unchanged. Remaining body/select contexts, public queries, crawling and comparative acceptance stay open.

RM#191 / GI#789: [misplaced table content recovery](roadmap/records/html-foster-recovery.md) adds foster insertion, preceding-text coalescing, buffered table characters and formatting/adoption placement. Complete trees now include 63/112 pinned upstream cases. Review corrections cover colgroup transitions, lexical-error ordering and source provenance. Large valid-table controls cost 7–9% more; the 512-row foster case uses 27.8 million work units, above the example allowance. These costs remain explicit while functional delivery continues. Integration into `next` leaves the provisional 24.75-point estimate unchanged. Special table/body contexts, public queries, crawling and comparative acceptance remain open.

RM#191 / GI#789: [structured HTML tables](roadmap/records/html-table-structure.md) adds captions, columns, sections, rows and cells, including omitted wrappers/endings, nested tables and formatting isolation. The pinned selection grows to 55/112 trees. Foster parenting and special table fallback remain explicit gates. Delivery takes effect on validated integration into `next`; the provisional programme estimate stays 24.75 points with unchanged weights. Next: misplaced table content, then remaining contexts, public queries and crawling. Comparative acceptance remains open.

RM#191 / GI#789: [formatting markers and button recovery](roadmap/records/html-formatting-markers.md) adds applet/marquee/object marker lifecycle and scope barriers, plus button recovery without markers. Complete-tree tests cover adoption inside markers, independent nested anchors, strict error/work precedence and continued outer formatting. The pinned selection grows to 47/112 trees. On validated integration into `next`, this delivers another parser subset; the coarse programme estimate remains 24.75 points with unchanged weights. Tables and further insertion modes, public queries, crawling and comparative acceptance remain open.

RM#191 / GI#789: [HTML adoption recovery](roadmap/records/html-adoption-recovery.md) integrates ordered subtree moves, all fourteen formatting names and distinct nested-anchor/nobr start rules. Stable identities preserve pending text, attributes and provenance through canonical output. Complete-tree tests include inner-loop eviction, repeated repairs and the eight-iteration boundary; the pinned selection grows to 41 of 112 trees. On validated integration into `next`, parser completion advances provisionally to 55%, or 24.75 programme points with unchanged weights. Marker contexts, further insertion modes, public queries and crawling remain open. No release or website publication changes.

RM#191 / GI#789: [active-formatting reconstruction](roadmap/records/html-formatting-reconstruction.md) admits crossed formatting ends and formatting carried across paragraph/list/ordinary closures for the six existing formatting names. Clones preserve attributes and provenance. Full adoption, nested anchors and marker contexts remain open. On validated integration into `next`, the provisional parser estimate becomes 50%, contributing to 23.5 programme points with unchanged weights. The inline-link control costs 6.6% more at 512 fragments; retain regression checks while continuing functional delivery. No release allocation changes.

RM#191 / GI#789: [ordered tree repair](roadmap/records/html-tree-repair.md) adds activation, insertion, detachment, subtree and child moves, forest checks and canonical output with remapped parents/depths. Functional tests preserve complete output, payload provenance and failure atomicity. Parser integration accompanies formatting recovery next. Functional delivery takes priority over further storage experiments, with regression checks retained. Delivery takes effect on validated integration into `next`; release allocation and the provisional 22.25-point programme estimate are unchanged.

RM#191 / GI#789: the [measured topology slot-store candidate](roadmap/records/html-topology-backend.md) provides stable IDs, persistent snapshots and bounded page copies for later tree repair. Independent storage checks, six source/saved test groups and 307 native assertions pass; the paged candidate improves large-update workloads but has slower reads and small-workload regressions. Parser activation, transactional moves and materialisation remain the next gate. Delivery takes effect on validated integration into `next`; programme scope and the 22.25-point estimate are unchanged.

RM#191 / GI#789: the [extraction tree-order checkpoint](roadmap/records/html-extraction-tree-order.md) corrects lost late anchor text and records the reviewed [formatting recovery design](roadmap/records/html-formatting-recovery-design.md). Indexed fallback and guarded decrement reduce the measured candidate costs. Independent review supports the bounded correction; mixed end-to-end timings and fallback limits remain documented. Delivery takes effect on validated integration into `next`. Programme scope and the 22.25-point estimate are unchanged.

RM#191 / GI#789: [ordinary inline elements](roadmap/records/html-inline-elements.md) adds twenty text-level names and corrects dialog search barriers while retaining its container start/end rules. Early profiling led to grouped name checks and separate block-start classification. Independent code review feedback is addressed; all ten HTML suites, 298 native assertions and 90 integrity checks pass. Independent final review supports the recorded bounded performance trade-off. Delivery takes effect on validated integration into `next`; the provisional estimate stays 22.25 points with unchanged scope weights.

RM#191 / GI#789: [heading and definition-list recovery](roadmap/records/html-heading-definition-recovery.md) adds nearest-heading endings, dl/dt/dd and omitted definition endings with distinct start/end scope. Independent review feedback is addressed. All ten HTML suites, 290 native assertions, 90 integrity checks and source/saved depth controls pass. Early performance controls remain recorded; delivery takes effect on validated integration into `next`. The provisional estimate remains 22.25 programme points with unchanged scope weights.

RM#191 / GI#789: [body-ending recovery](roadmap/records/html-body-end-recovery.md) retains open elements across body/html endings and resumes trailing content with diagnostics; admitted ordinary end tags respect structural barriers. Independent review feedback is addressed. All ten HTML suites, 275 native assertions, 90 integrity checks and source/saved depth controls pass; three retained script cases now assert recovery. Mixed performance cohorts remain recorded. On validated integration into `next`, the combined recovery slices advance the provisional parser estimate to 45%, or 22.25 programme points with unchanged scope weights.

RM#191 / GI#789: [paragraph and list recovery](roadmap/records/html-paragraph-list-recovery.md) adds scoped p/li endings, block/item recovery and synthetic stray-end paragraphs while retaining explicit formatting boundaries. All ten HTML suites, 261 native assertions, 90 integrity checks and source/saved deep-scope controls pass. Independent review approved the implementation and recorded performance trade-off after early profiling removed a redundant pass. Programme completion remains provisionally 21%; delivery takes effect on validated integration into `next`.

RM#191 / GI#789: [ordered text edits](roadmap/records/html-ordered-text-edits.md) remove the many-edit budget regression (1,506,826 → 62,740 work at size 512) and keep edit state out of ordinary allocation helpers. All ten HTML suites, 248 native assertions and 90 integrity tests pass. Independent review supports concluding this bounded optimisation pass and resuming paragraph/list recovery with performance controls retained. Two merge fixtures cost 6–8% more than the prior slice; ordinary controls are mixed and overall performance acceptance stays open. Delivery takes effect on validated integration into `next`; provisional programme completion stays 21%.

RM#191 / GI#789: [deferred text updates](roadmap/records/html-deferred-text.md) avoid rebuilding the arena for each coalesced fragment. Measured size-512 merge fixtures improve 23.9–40.9%; a repeatable ordinary article-page cost of about 4% remains open. Independent review approved the implementation and explicit performance trade-offs, including higher conservative work charges on many independent edits. All ten HTML suites, 245 native assertions and 90 integrity tests pass. Delivery takes effect on validated integration into `next`. Next: investigate non-merging-page edit-state overhead; overall provisional completion remains 21%.

RM#191 / GI#789: [indexed attribute detection](roadmap/records/html-attribute-index.md) preserves first values, source order and exact conservative work budgets while reducing measured 512-attribute medians by 45.7–73.2%. Independent review approved the implementation, Unicode boundary regression and mixed small-control disposition. All ten HTML suites, 240 native assertions and 90 coverage-integrity tests pass. Delivery takes effect on validated integration into `next`; early optimisation remains active and the provisional overall estimate remains 21%.

RM#191 / GI#789: [early parser optimisation](roadmap/records/html-early-optimisation.md) is active now, ahead of further syntax-recovery features. The first change bounds text-sibling scans at their parent, reducing 512-section profile medians by 61.8–65.0%. Independent review, all ten HTML suites, 238 native assertions and 90 coverage-integrity tests pass; delivery takes effect on validated integration into `next`. Performance investigation continues alongside implementation; it is not deferred to final comparative acceptance. The provisional overall estimate remains 21%.

RM#191 / GI#789: [structural end tags and EOF recovery](roadmap/records/html-scoped-end-tags.md) adds scoped structural endings and retained EOF trees. Independent review approved the pre-body boundary correction; all ten HTML suites and 236 coverage assertions pass. Delivery takes effect on validated integration into `next`. The provisional overall estimate becomes 21%, with parser completion 40% and unchanged scope weights. No release allocation changes.

RM#191 / GI#789: [ordinary page structure](roadmap/records/html-page-structure.md) adds semantic containers, void elements and preformatted content. Independent review approved the correction for ignored syntax before the initial newline. All nine HTML suites and 226 focused coverage assertions pass; delivery takes effect on validated integration into `next`. No release allocation changes.

RM#191 / GI#789: [tag and attribute recovery](roadmap/records/html-attribute-recovery.md) adds first-value duplicate retention, malformed-value recovery and end-tag diagnostics while keeping unsupported tree rules explicit. All eight focused HTML suites pass, including 266 accepted upstream attribute cases and 24 explicit unsupported cases. Independent review approved the code, plan and recorded performance disposition. Delivery takes effect on validated integration into `next`; no release allocation changes.

The [HTML coverage batch](roadmap/records/html-coverage-depth.md), 15 December 2026,
adds complete-tree oracles, generated boundary matrices and measured source
coverage for the five production HTML modules. It strengthens evidence for the
existing subset without changing parser behaviour or release allocation. Delivery
takes effect on validated integration into `next`.

The [HTML tag-opening recovery slice](roadmap/records/html-tag-open-recovery.md)
adds malformed opening and bogus-comment recovery, strict diagnostic precedence
and an upstream selection. The suite has 148 document checks; delivery takes
effect on validated integration into `next`, without release allocation.

The [HTML script-text slice](roadmap/records/html-script-text.md) retains scripts
as inert text, including HTML's escaped and double-escaped states. It adds a
pinned script corpus and complete extraction fixture. Delivery takes effect on
validated integration into `next`; no release allocation or publication is selected.

The [HTML text-element slice](roadmap/records/html-text-elements.md) adds textarea,
style and xmp text modes, NUL/EOF diagnostics and leading-newline handling. The
document suite has 125 checks, with a pinned text-mode corpus and saved-page
example. Delivery takes effect after review and validated integration into `next`;
no release allocation or website publication is selected.

The [HTML text-assembly follow-up](roadmap/records/html-text-assembly.md) improves
reference-heavy body/title parsing while preserving tree boundaries, diagnostics
and limits. It includes 85 document checks and before/after profiles; delivery
takes effect on integration into `next`. This is internal development work, with
no release allocation or website publication selected.

The [JSON standard-library batch](roadmap/records/json-stdlib-parsing.md) was reviewed
alongside the HTML changes in PR #827. It provides exact numeric
values, Unicode, ordered objects, diagnostics and limits, and replaces the two
new Node generators with Panackelty tools. All 88 JSON checks, 318 corpus cases,
source/saved-v10 examples and relocated-installation checks pass. Review findings
are addressed; delivery takes effect when current-head hosted acceptance passes
and PR #827 merges. No release allocation is selected.

The [ordinary-page HTML batch](roadmap/records/html-references-structure.md) adds
full named references, numeric recovery, omitted document wrappers
and simple omitted paragraph/list-item endings. Seventy-five focused document
checks pass; the 2,231-name corpus passes in both text and attribute contexts,
in source and saved v10. Focused local validation and hosted checks at `b1f630df`
passed. The broad local run was stopped; no full-suite result is claimed.
Delivery is through [PR #827](https://github.com/sproates/panackelty/pull/827);
this status takes effect on merge. General HTML parsing and crawling remain unfinished.

The [small-document HTML batch](roadmap/records/html-document-extraction.md) adds
a runnable saved-page title/link extractor, bounded document parsing and 55 focused
checks. The restricted grammar is explicit; this is not an installed package or
general HTML acceptance. Full local validation passed in 1,137 seconds; all
applicable hosted checks passed at `5b4fc884`.

## HTML tokenizer implementation

RM#191 / GI#789 now has an internal comment scanner on
`feature/html-tokenizer-foundation`. Forty focused checks and 198 pinned upstream
comment cases pass in source and saved v10. Full local validation passed in 1,149
seconds; hosted integration checks passed at `41c370a7`. The [implementation record](roadmap/records/html-tokenizer-foundation.md)
defines exact coverage, limits and remaining work. This starts HTML implementation;
it does not provide a general parser or public package. Original programme weights
and 0/100 whole-area acceptance remain unchanged; no release allocation is implied.

## Nightly reliability

26 December: [nightly run 51931557330](https://github.com/sproates/panackelty/actions/runs/51931557330)
tested `54ff9161` and failed the Linux package-runtime lane in
`crawl_batch_artifact`, where the native harness expected `checks` to return Ok.
The other Linux runtime lane and macOS runtime passed; the final summary correctly
failed because one workload failed. Artifact upload succeeded. The assertion
discarded the returned error, so the failing subcase and underlying cause remain
unconfirmed. This is not evidence of a packaging or upload fault.

The diagnostic follow-up prints the VM error and rendered Result before retaining
the failing assertion, and prints bounded server/output evidence with the shell
phase before cleanup. An invalid-URL regression requires the real error text;
preparation-failure checks preserve the original status. No timeout, assertion or
retry policy is relaxed. Local passing runs do not close the intermittent failure;
The focused Linux x86-64 investigation did not reproduce the failure:
[run 51955803512](https://github.com/sproates/panackelty/actions/runs/51955803512)
passed three complete source/saved/native crawler fixtures on Ubuntu 22.04;
[run 51957085753](https://github.com/sproates/panackelty/actions/runs/51957085753)
passed three native controls and three native runs with one CPU competitor per
logical CPU. Both used the new diagnostic; no full verification ran. The latter
tested `f0b53295`. Workflow isolation, failure propagation and local documentation
checks passed. The opt-in `crawl_batch_trial` profile route retains this bounded
experiment and excludes other profiling jobs. PR #976 delivers the diagnostic
and reproduction support, not a confirmed underlying crawler fix. The original
nightly incident remains open pending an identified failing subcase; passing
reruns and contention controls are not closure evidence.

The [Ubuntu dependency isolation repair](roadmap/records/ci-ubuntu-dependency-isolation.md)
addresses a separate, confirmed Linux setup failure: an unrelated runner package
feed returned HTTP 403 before fuzzing began. All Linux dependency setup now uses
isolated signed Ubuntu sources, fresh indexes and bounded acquisition retries.


The [nightly investigation](roadmap/records/nightly-launch-resilience.md) separates
four intermittent macOS launch failures from one transient installer HTTP 500.
[PR #824](https://github.com/sproates/panackelty/pull/824) adds bounded download
retries, a reproduced macOS curl error-classification fix and failure-stage diagnostics.
The precise macOS launch cause remains unconfirmed after 30,000 successful
hosted probe launches; a passing rerun does not close that investigation.

## Bytecode retirement

The production toolchain uses v10 exclusively. The compiler emits v10 and the
native VM rejects v9 during checking, execution and disassembly, including
nested invocation. Saved v9 programs must be recompiled from source.

Native bytecode fixtures, VM execution and mutation corpora, and generated
coverage/provenance programs now use v10. The [retirement record](roadmap/records/v9-reader-retirement.md)
tracks the migration and diagnostic changes. Historical reference-codec tests
retain their independent v9 data and assertions. They do not provide production
compatibility. The superseded worker-payload experiment and its v9 lowerer are
retired, with historical evidence and a production-test coverage map retained.
No release allocation has changed.

## Current concurrency decision record

[PR #808](https://github.com/sproates/panackelty/pull/808) is in `next`.
Hosted checks passed before and after integration. The
[post-merge checks](roadmap/records/concurrency-integration-acceptance.md)
reproduced the v9 seed, three identical v10 builds and the original v9 seed
again. The saved worker passed its application and file-backend checks.

The development launcher defaults to v10. The [example follow-up](roadmap/records/concurrency-integration-acceptance.md#example-follow-up)
brings typed compilation and verification from 44 to 61 of 61 entry points.
The two compiler formats produced identical typed output for each example.
[PR #809](https://github.com/sproates/panackelty/pull/809) passed hosted
checks before and after merging into `next`. The [merged comparison](roadmap/records/merged-concurrency-performance.md)
shows that the large VM slowdown has been recovered. The
[v10 module cache](roadmap/records/typed-module-cache.md) now reuses checked
modules and their reachable instructions. Local edits benefit most.
Changes to widely imported modules still invalidate much of the project.
The subsequent seed migration is separate from this acceptance.

[PR #810](https://github.com/sproates/panackelty/pull/810) passed full local
validation and hosted checks before and after integration. The [default
build assessment](roadmap/records/v10-default-performance.md) measured
17.85 seconds from an empty cache, 0.05 seconds unchanged, 6.74 seconds
after a local edit and 16.89 seconds after a shared edit.

On 14 December 2026 the owner accepted the native-owned cooperative
implementation and its measured costs after reviewing [PR #811](https://github.com/sproates/panackelty/pull/811).
The [performance scorecard](roadmap/records/standing-performance-engineering--ongoing.md#development-default-after-pr-810)
keeps shared invalidation, array timing and worker copy costs under GI#263.

### Accepted scope, 14 December 2026

Native-owned cooperative concurrency is **100% complete** on the
11 December weights. Public worker construction, multicore execution and
the HTML and crawler packages are outside this scope. GI#789 remains open.

| Area | Evidence | Weight | Complete | Points |
| --- | --- | ---: | ---: | ---: |
| Scheduler, queues, cancellation and ownership | Validated | 30% | 100% | 30 |
| Typed v10 execution and composite transport | Worker path and examples verified and accepted | 30% | 100% | 30 |
| Application completion and file backend | Saved worker passed | 10% | 100% | 10 |
| Performance analysis and acceptance | Measured costs accepted | 20% | 100% | 20 |
| Writer, seed and integration | v10 default merged and rollback verified | 10% | 100% | 10 |
| Total | Accepted | 100% | 100% | 100 |

Acceptance adds the remaining three points for typed execution and four
for performance to the previous 93. Release allocation remains separate.
The dated assessments below preserve the evidence available at each checkpoint.

## Retained VM assessment, 13 December 2026

The [retained VM assessment](roadmap/records/concurrency-retained-vm-assessment.md)
found v9 median build times 2.90–3.88% faster than the pre-concurrency
VM, with 2.27–7.65% higher peak RSS. Typed execution added 8.24–15.19%
to those build times. Cooperative workers took 1.66–1.84 times the
serial interval. Four independent VM processes delivered 3.76–3.81
times the throughput of one. Single-VM workers remain cooperative.
Performance acceptance and integration remain open.

The [schema handle trials](roadmap/records/compact-schema-reads.md) reduced typed instruction
counts without a reliable elapsed-time gain across both encodings.
The [call entry trial](roadmap/records/compact-call-entry.md) also left the VM unchanged.
The [field name trial](roadmap/records/packed-schema-field-names.md)
saved time on typed uncached builds but slowed eight of nine substantial
v9 builds in the wider comparison. The allocator stays unchanged.

The [typed return study](roadmap/records/typed-return-cost.md)
found call release more expensive than result checking. Reusing idle
contracts reduced median typed rebuild time by 3.6% in a diagnostic VM.
The [16-slot implementation](roadmap/records/scoped-call-reuse.md)
saved 0.14–0.40 seconds at the paired median across substantial typed
builds. V9 build times were mixed. The [frame storage change](roadmap/records/frame-storage.md)
then improved all six retention pairs against the VM before call reuse.
All nine substantial typed builds improved. Cold typed builds used
8.34 MiB more peak RSS at the paired median.
The [six-round follow-up](roadmap/records/cold-compiler-memory.md)
found faster combined builds in every round and mixed peak RSS.
Sampled peak live heap differed by 1,344 bytes.
The [cached assembly change](roadmap/records/balanced-cached-assembly.md)
reduced elapsed time in 15 of 16 cold and edited pairs. Peak RSS
rose in six of eight v9 pairs and fell in all eight typed pairs.
The [refreshed compilers](roadmap/records/refreshed-compiler-comparison.md) beat
historical v9 at the median on uncached and cold builds. After an
edit, v10 took 4.12% longer than historical v9 and 13.88% longer
than current v9. The typed tree used 8.01% more peak RSS than
historical v9.
The [shared string table](roadmap/records/shared-cache-texts.md)
then reduced the typed edit gap from 13.12% to 7.82% in a separate
trial. The wider v9 check found mixed timings and a paired median
peak RSS increase of 11.22 MiB on the codec edit. Two diagnostic
pairs showed only 3,952 extra bytes of sampled peak live heap.
The [native lookup filter](roadmap/records/native-value-lookup.md)
saved about half a second on cold builds for both encodings.
The edited gap between medians stayed at 0.425 seconds in that
comparison. The [call trials](roadmap/records/typed-call-arguments-and-reuse.md)
left the compiler and 16-slot VM unchanged. More slots helped cold
typed builds but gave mixed edit timings and slowed the typed tree.
[Reusing frame storage](roadmap/records/live-call-frame-setup.md) saved 55 ms
at the paired median over eight repeated v10 edits. All four typed
tree pairs improved. Cold compilation showed no clear time saving.
[Scalar array checks](roadmap/records/scalar-array-validation.md) cut a repeated
array workload from 150 to 100 ms. All four v10 edits improved,
while twelve cold pairs split evenly. The [cumulative v10 comparison](roadmap/records/cumulative-v10-performance.md)
found the current compiler and VM faster in all 30 uncached, cold
and edited pairs. With default output, median edit time fell from
7.180 to 6.075 s. With v10 output, it fell from 32.285 to 31.485 s.
A v10 artifact miss still triggers a full build.
[Sorting by emitted name](roadmap/records/typed-function-ordering.md)
then cut median uncached v10 output time from 31.395 to 16.980 s.
Edited builds fell from 31.070 to 16.635 s, with 21.92 MiB higher
median peak RSS. The
[typed body trials](roadmap/records/typed-body-reuse.md) reused 67 of 70
modules. The smaller cache saved 0.22–0.29 s per edit but added
7.34–7.84 s cold and over 50 MiB of peak memory after editing.
The [compiled function trial](roadmap/records/typed-code-reuse.md)
reused 1,231 of 1,283 functions. It saved 3.45–3.47 s on the
same edit and added 0.29–0.31 s cold. With
[verification and fallback](roadmap/records/verified-typed-reuse.md), the
saving was 2.96–3.16 s. Adding a reachable helper lost all hits.
[Matching by name and identity](roadmap/records/typed-function-matching.md)
retained 1,231 hits on both insertion and removal. The prototype
cost 0.53–0.57 s on a shared parser edit. The
[performance recommendation](roadmap/records/compiler-performance-recommendation.md)
is to stop the trials and keep the cache separate from PR #808.
[Development integration](roadmap/records/concurrency-integration-acceptance.md)
passed hosted checks and merged into `next`. The [coverage inventory](../tests/COVERAGE.md) now accounts
for the typed modules and both worker adapters. Final performance
acceptance remains open.

The [compact base layout](roadmap/records/compact-base-values.md)
reduced peak RSS in all 18 substantial paired compiler builds.
Median paired uncached savings were 50.09 MiB on v9 and 21.22 MiB
on v10. Worker snapshot charges stayed the same. The typed execution
gap remains open.

The [empty array comparison](roadmap/records/v9-live-value-memory.md#distinct-empty-arrays-in-the-vm)
found that skipping empty slot allocations kept literals distinct and
reduced uncached build time in all six pairs. Median paired peak RSS
fell by 8.58 MiB on v9 and 5.44 MiB on v10. Keep separate identities.
Sharing changes which payloads fit worker snapshot limits.

The earlier checkpoints below retain their original measurements.

## Earlier concurrency decision record, 12 December 2026

This was the 12 December summary for GI#789's supporting concurrency work on
feature/typed-worker-transport. It retains the scheduler optimisations from
1faecf6a and adds the 12 December stored-parameter eligibility correction.
The earlier optimisation search paused. On 12 December the owner clarified that
performance is not settled and remains open to revisiting. The [final-candidate reassessment](roadmap/records/concurrency-final-performance-reassessment.md)
now passes all 63 compiler/runtime cells, 20 worker cells and four diagnostic
profiles. It confirms unresolved typed-execution and ordinary-memory costs.
The rejected scalar-borrowing trial is followed by retained
[empty-array specialisation](roadmap/records/empty-array-member-specialisation.md)
and [packed named-value storage](roadmap/records/packed-named-value-storage.md).
The previous change packs record/variant headers, pointer arrays and owned names
into one allocation, preserving Value size and ownership. Ordinary-v9 compiler wall/CPU medians improve 8.22%/7.59%; typed-v10 improves 7.41%/7.35%. Peak RSS medians change -3.32% for v9 and -0.30% for v10. Typed compilation still takes 22.94% longer than current v9 in this series.
Full canonical validation passes in 1050 seconds after replacing a historical
allocation-count assumption with actual-site fault coverage. The earlier failed
run and both storage prototypes remain recorded. Performance acceptance and
integration are open; the owner's earlier rejection has not been superseded.
The PR remains draft, with hosted CI skipped and default v9 unchanged.

The [typed call change](roadmap/records/typed-call-cost.md#product-comparison)
passed full validation in 1,099 seconds and remains on the development branch.
Direct function lookup reduced typed compiler wall time by 3.04% and CPU
time by 2.90%. The initial v9 wall increase of 1.98% did not repeat in six
further pairs (-0.74%). Typed compilation took 15.64% longer than v9 in
the product comparison. Ordinary performance and acceptance remain open.
Reusing empty call storage avoided 8,982,124 allocations per typed build.
Neither timed pair showed faster typed execution, so we dropped that approach.

The [nominal handle change](roadmap/records/nominal-enum-handles.md) removes 99.25%
of enum searches in the measured compiler workload. Full validation passed
in 1,100 seconds. Typed compiler wall time fell 4.52% and CPU time fell 4.74%. The typed
wall median was 13.39% above v9 in this series. V9 wall medians changed
+0.40% initially and -0.22% in a separate recheck. Most v9 pairs slowed.
Ordinary performance and acceptance remain open.

The [new profile](roadmap/records/type-checking-after-enum-reuse.md) found that populated scalar sets
and maps with scalar keys and nominal values account for 46.64% of structural
value visits. This is a count, not a time share. The two experimental
handle shortcuts remain outside the product.

The [collection validation change](roadmap/records/type-checking-after-enum-reuse.md#rebuilt-product)
passed full validation in 1,100 seconds. Median time fell 27.50% and 42.86% in programs repeatedly passing
4,096-entry scalar sets and record maps respectively. Typed compiler
wall time fell 0.32% and v9 fell 0.04%. The typed median was 13.80% above
v9. Both ordinary saved workloads slowed by 0.01 seconds at the median.
Performance acceptance remains open.

The [whole-build investigation](roadmap/records/typed-instruction-attribution.md)
identified function entry and record construction as the largest sources
of extra instructions. An isolated native result-name filter removed
5.39–5.66 billion instructions per typed build.

The [native result and function-entry changes](roadmap/records/native-results-and-function-entry.md)
are retained for development after full validation in 1,105 seconds.
Typed compiler wall and CPU medians fell 1.26% and 1.63%.
The typed wall median was 12.03% above v9. Higher v9 compiler and typed
array memory peaks in the first series did not repeat at the same scale.
Memory and performance acceptance remain open.

The [identity and live type lookup trial](roadmap/records/type-identity-and-live-leaves.md)
reduced typed compiler instructions by about 4.15 billion, but default
v9 compilation slowed in all eight final pairs. The trial was removed.
The restored VM matches 746d5e58 byte for byte. Performance remains open.

The [schema layout comparison](roadmap/records/schema-code-layout.md)
found that moving code alone slowed v9 in five of six rounds but sped
it up in three of four rounds with fixed paths. Neither shortcut alone
showed a consistent timing benefit. All 86 compiler outputs matched.
The VM remains unchanged and performance acceptance stays open.

The [scalar record trial](roadmap/records/scalar-record-field-trial.md)
reduced typed instructions in eight of eight ordinary compiler pairs.
Timing gains varied and typed peak RSS rose in seven pairs. The trial
was rejected. Populated uniform nominal arrays accounted for 96.6%
of temporary handle allocations during record field resolution.

The [populated array trial](roadmap/records/populated-array-member-trial.md)
removed 690,244 temporary handle allocations per typed build, but only
three of eight typed comparisons finished faster. The trial was rejected.
The runtime is unchanged and performance acceptance remains open.

The [typed variant matching change](roadmap/records/typed-variant-matching.md)
avoids resolving a non-generic enum again when the subject holds
the expected canonical type. The integrated typed wall time improved
by a paired median of 0.105 s. V9 timings split evenly and its paired
median instruction count rose by 1.569 billion. Retain for development
and keep performance and memory acceptance open.

The [numeric variant index](roadmap/records/variant-index-matching.md)
replaces the name comparison after enum type validation. Typed compiler
wall time improved in five of six pairs, with a paired median saving of
0.315 s. The v9 control also improved. Performance acceptance remains open.

The [updated compiler profile](roadmap/records/compiler-profile-after-variant-matching.md) measured a 6.80% typed
wall time gap across six pairs. Direct calls remain the largest extra
instruction cost.

The [call storage trial](roadmap/records/typed-call-storage-trial.md) cut the paired median typed
instruction count by 3.700 billion. The corresponding wall saving was
0.025 seconds and CPU time rose by 0.040 seconds. Keep the current
allocator.

The [cycle profile](roadmap/records/typed-compiler-cycle-profile.md) measured a 7.04% typed wall
time gap. Arrays with a nominal leaf accounted for 2,273,615 of
3,391,470 dependency walks.

The [direct ordering trial](roadmap/records/nominal-array-order-trial.md) improved elapsed time
in four of twelve ordinary typed pairs. Both series had a paired
median slowdown of 0.025 seconds. Keep the general walker. Performance acceptance remains open.

The checkpoint narratives below are historical evidence. Their instructions to
start another optimisation, and descriptions of then-missing implementation, do
not override this summary or the
[current execution checkpoint](roadmap/records/typed-artifact-execution-contract.md#current-development-execution-checkpoint).
This record does not allocate concurrency or the HTML/crawler programme to a release.

### Provisional programme estimate

The 12 December status assessment estimates 87% engineering progress for the
current native-owned cooperative concurrency scope, using the unchanged
11 December weights. This is not accepted release completion or a time forecast.
Keep them stable in later reports unless evidence changes the scope or estimate.
Public source-level worker construction, multicore execution and the HTML/crawler
implementation are outside this denominator.

| Area | Weight | Estimated completion | Contribution |
| --- | --- | --- | --- |
| Scheduler, queues, cancellation and ownership | 30% | 100% | 30 points |
| Typed v10 execution and composite transport | 30% | 90% | 27 points |
| Application completion and real backend | 10% | 100% | 10 points |
| Performance analysis and acceptance | 20% | 65% | 13 points |
| Writer/seed transition and integration | 10% | 70% | 7 points |
| Total | 100% | | 87 points |

Typed source-map replay, both compiler fixed points and full local validation
move writer/integration from 50% to 70%, adding two points without changing the
weights. Hosted integration and owner performance disposition remain open. The
[development integration proposal](roadmap/records/concurrency-integration-disposition.md)
sets out the exact costs, responsible role, review triggers and approval sequence;
it is not an accepted performance exception.

Foundation implementation earns most of the credit; final programme acceptance
still depends on the gates below. The validated stored-parameter correction closes the
recorded phantom/recursive eligibility gap. The validated file backend completes
the selected application contract, moving that area from 60% to 100% and adding
four weighted points. Performance disposition and final writer/integration gates
remain open. The validated production writer/cache/manifest routes, refreshed v9
seed and production v10 fixed point move writer/seed integration from 20% to 50%,
adding three weighted points at that earlier checkpoint. Typed maps are now
validated; final integration remains unfinished. Stronger backend guarantees remain separate, unselected scope.

### What the performance evidence establishes

Keep these comparisons separate. They use different pinned candidates and answer
different questions; their improvements cannot be combined into one programme
speed-up.

| Question | Retained evidence | Remaining limitation |
| --- | --- | --- |
| Did remediation improve the initially slow typed compiler? | Schema-resolution sharing, compact value headers, call/handle reuse, verified dispatch and compiler indexing are retained; the checkpoints below link their checks and comparisons. | Earlier complete-system timings include compiler improvements. They do not establish that the new runtime itself has no overhead. |
| What does the new runtime cost ordinary programs? | The [final 63-cell assessment](roadmap/records/concurrency-final-performance-reassessment.md) runs the same final v9 compiler/source on historical and current runtimes. Uncached medians are 14.41s and 14.70s; peak RSS is 519.844 and 583.609 MiB. | Across longer builds, ordinary median wall overhead is 2.01–2.83% and RSS overhead 9.14–12.27%. Empty-cache wall ranges overlap. Memory and performance acceptance remain unresolved. |
| What does typed v10 add? | The final assessment executes the compiler in v10 versus v9 while emitting identical v9 outputs. Uncached medians are 18.40s and 557.844 MiB versus current-v9 14.70s and 583.609 MiB. | Longer builds add 25.17–26.12% wall and 22.12–22.69% instructions, with lower compiler peak RSS. Typed saved tree/array execution adds about 25% wall. Default promotion is held; counted simple-array contract construction is the next bounded target. |
| What does the cooperative byte pipeline cost? | The latest [48-cell READY-root series](../tests/VALIDATION_PROFILE.md#gi789-ready-root-trial-11-december-2026) records candidate native medians of 0.503s serial, 0.920s with one handler, 1.217s with two and 1.366s with four, for the same total work. | Queues and scheduling provide isolation and lifecycle behaviour absent from direct serial execution. This fixture shows their cost, not CPU scaling; all handlers share one native owner thread. Per-record latency remains unmeasured; the separate typed-order comparison below supplies composite-workload timings. |
| What does the representative typed order pipeline cost? | The [final fixed 20-cell series](roadmap/records/concurrency-final-performance-reassessment.md#worker-results-and-correctness) retains four warmups and four measured rounds per mode. Native wall medians are 10.825ms serial, 18.250ms W1, 18.511ms W2 and 20.193ms W4, with exact results and ownership accounting. | Worker medians are 1.69×, 1.71× and 1.87× serial for this short batch. Background load and included fixture-owner bookkeeping limit attribution. The separate [instrumented latency observation](../tests/VALIDATION_PROFILE.md#gi789-typed-order-latency-observation-12-december-2026) remains retained. Copy attribution and overall acceptance remain open. |
| Were the scheduler changes worth retaining? | Collection/settlement guards improve their fixed worker comparisons. The final READY-root change lowers one/two-handler medians by 3.35%/5.37%; every worker instruction pair is lower. | Serial and four-handler wall results remain mixed; four-handler RSS is higher in five of six pairs. Retention is not broader performance acceptance. |
| Is another scheduler optimisation justified now? | The [final six profiles](../tests/VALIDATION_PROFILE.md#gi789-final-scheduler-assessment-11-december-2026) and all 96 batch checks pass. Independent review supports stopping. | Merged profile addresses prevent isolating a material removable preparation cost. No extra state counter or automatic optimisation trial is selected. |

The [production-writer comparison](../tests/VALIDATION_PROFILE.md#gi789-production-writer-integration-12-december-2026)
measures this integration's incremental default-v9 cost on package-tool compilation:
four paired wall medians are 4.205s before and 4.195s after, with overlapping ranges;
median peak RSS rises 1.43%. This supports retaining the integration for that
workload, without settling the separate runtime or v10 performance decisions.

The [final assessment record](roadmap/records/concurrency-final-performance-reassessment.md)
retains full ranges, CPU/instructions, preparation failures, hashes and next actions.
These are matched comparisons within the new series, not evidence of improvement
over different earlier inputs. The estimate remains 87%; measurements do not
constitute performance acceptance.

The broad comparison has three repetitions per scenario and reports descriptive
ranges, not statistical confidence. Final warm-cache 40/40/40ms observations are too
close to timer resolution for a precise percentage claim. RSS is process high-water
memory, not retained live allocation. The separate typed-order series has four
measured repetitions per mode and does not alter those earlier comparisons.
No numerical acceptance threshold has been invented.

### Implemented foundation and open gates

Typed composite transport is implemented in the development checkpoint. Saved
v10 fixtures exercise records, variants, collections, generic calls and awaits,
nominal identity, snapshot ownership and typed endpoint checks. Source adapters
provide send/receive; the native host still creates and owns the service.
Do not turn older byte-only checkpoint limitations into new implementation tasks.

| Gate | Current state | Required next outcome |
| --- | --- | --- |
| Existing runtime correctness | The new supported State-poll regression checks same-time readiness, completion and cancellation. Normal/sanitizer suites, mutation sensitivity and canonical make check (1153.8s) pass; see its [validation record](../tests/VALIDATION_PROFILE.md#gi789-state-poll-readiness-regression-11-december-2026). | Real task networking is unavailable through the current owner API, not an omitted supported integration test. Any future network grant requires its own contract and acceptance. Future changes retain applicable focused and canonical validation. |
| Delivery boundary | The current service is native-owned and cooperative. Public source task/channel construction is explicitly unselected in the [composite contract](roadmap/records/composite-worker-payload-contract.md). | Keep subsequent composed acceptance within this existing boundary unless a separate scope decision changes it. A public constructor or multicore runtime needs an explicit scope/design decision; neither is silently added to this checklist. |
| Typed eligibility and lifetime | The [coverage reconciliation](roadmap/records/worker-composite-acceptance-reconciliation.md) maps existing cases and adds shared plain/refined aliases, large-backed source prefixes and State/array-held snapshots. Focused normal/sanitizer checks, independent review and canonical make check (1149.5s) pass. | The stored-parameter analysis now resolves the resource-phantom discrepancy and bounded recursive-generic cases. Normal and sanitizer checks pass; canonical make check passes in 1228 seconds. The selected backend is recorded below; programme acceptance remains open. |
| Application completion | The [bounded application fixture](roadmap/records/worker-application-completion-acceptance.md) retains eighteen controlled schedules and adds ten selected synchronous file-backend cases. Real exclusive creation, write/close/readback, acknowledgement, finalisation, conflicts and teardown pass normal/sanitizer checks; two isolated mutations are rejected. Canonical make check passes in 1173 seconds. | The selected contract establishes process-observed file completion and synchronous quiescence. Fsync durability, atomic batch publication, crash recovery and asynchronous host cancellation require separate backend contracts; no additional backend is selected for this delivery. |
| Representative worker acceptance | A fixed cooperative byte pipeline is measured. The new saved-v10 composite fixture checks exact output, full data/control paths, cancellation, unknown outcomes and drained ownership, including a retained Error-message snapshot. | The two-item ASCII fixture is correctness evidence, not a representative throughput workload. Capacity, pure/serial and fixed W1/W2/W4 owner preflights pass, including held-lease cancellation. The first fixed throughput/CPU/RSS comparison is recorded. The separate per-record observer now passes normal/sanitizer correlation checks and all twenty fixed cells. Keep admission/copy attribution unresolved until a matched control supports it; the selected file-backend cases now pass focused normal/sanitizer checks, with canonical make check passing in 1173 seconds. |
| Performance disposition | Ordinary-runtime memory/time, typed execution and worker costs remain open. | Present retained results and the agreed missing representative evidence for explicit owner disposition. The final-candidate reassessment is complete. The scalar-member trial is rejected; investigate counted simple-array construction before a merge recommendation; further optimisation remains open, with no invented passing threshold. |
| Writer/seed and integration | The isolated fixed point passes. The production driver now supports opt-in standalone/manifest emission and format-separated whole-artifact caching; focused launcher checks, both compiler fixed points and canonical make check (1158s) pass. Native typed disassembly passes focused normal/sanitizer checks and canonical make check (1207s). Typed source-map replay now passes both compiler fixed points, v9/v10 launcher checks and canonical make check (1157s); focused unmapped timing ranges overlap. | Perform applicable hosted integration validation and present retained performance evidence for owner disposition. Default promotion still requires explicit performance acceptance. |

### Recommended continuation

Retain the reviewed improvements and keep default v9. The polling/count gap is
covered through supported State waits; the earlier real-network label was too
broad because task-owner sessions cannot grant networking. The
[bounded application-completion fixture](roadmap/records/worker-application-completion-acceptance.md)
now implements typed response/output/acknowledgement records, reserved control
capacity, unknown outcomes and explicit shutdown barriers. Saved-v10 helper and
snapshot preflights pass under the fixed limits. The [validation record](../tests/VALIDATION_PROFILE.md#gi789-typed-application-completion-fixture-11-december-2026)
records passing focused normal/sanitizer, mutation and canonical checks. The
[acceptance reconciliation](roadmap/records/worker-composite-acceptance-reconciliation.md)
now records passing untimed saved-v10 capacity and pure/serial result checks for
256 nested-data inputs. The original 4096-work rejection is preserved; the
reviewed assessment cap is 16384, with no runtime-default change. All retained
result snapshots fit within 8 MiB and release to zero in that direct budget
preflight. Fixed cooperative W1/W2/W4 runs now pass exact output, operation/lease
accounting and held-lease cancellation under normal and supported sanitizer
checks. Their original four-wait-record resource rejection is preserved; a
reviewed assessment-only increase to eight passes. The first frozen throughput,
CPU and process-RSS series now completes all twenty cells with exact results.
Its 1.68–2.02× worker/serial median wall ratios include cooperative ownership and
coordination on one thread. The earlier recommendation to retain this
implementation without another optimisation search was not owner acceptance.
The owner is prepared to revisit performance. The final-candidate reassessment
covers worker costs and the separate ordinary-runtime and v10 compiler costs;
all remain unaccepted. The member-contract census is complete and its isolated
scalar-borrowing trial is rejected. The next bounded target is repeated simple-array
contract construction; neither rejected scalar trial is revived. The instrumented
per-record latency task is complete, with worker p95 medians of 0.231–0.247 ms.
The resource-phantom correction now passes focused normal/sanitizer checks and
adds bounded recursive-generic coverage; canonical make check passes in 1228 seconds.
The selected local-file sink now passes ten focused real-file schedules for
process-observed write/close/readback and synchronous quiescence; canonical
make check passes in 1173 seconds. This does not claim crash durability or asynchronous host
cancellation. The [isolated transition proof](../tests/VALIDATION_PROFILE.md#gi789-isolated-writer-transition-proof-12-december-2026) now establishes an old-seed/new-writer chain with three identical
v10 compiler artifacts, old-reader rejection and saved worker execution. The production driver now has a development opt-in for standalone and manifest
applications with format-separated whole-artifact caching. Five focused launcher
groups and artifact preflight pass; v9 seed refresh, production v10 fixed point
and canonical make check pass (1158 seconds). The seed refresh also exposed stale
watchdog phase names; indexed and typed checking now retain bounded observation
with deliberate-stall and mutation coverage. Native
v10 disassembly now covers verified source and saved artifacts without execution.
All 37 opcodes, constants and schema references have focused coverage; sanitizer
checks and canonical make check pass (1207 seconds). The conservative overall
estimate advances to 87% with validated typed mapping; final integration remains open.
The internal writer now captures bounded nearest-source origins with identical
v10 bytes and explicit epilogue attribution. The subsequent typed sidecar, exact
replay and public locate implementation now uses a distinct v10 profile and bounded
native inspection. Both compiler fixed points and v9/v10-hosted launcher checks
pass; canonical make check passes in 1157 seconds. The compiler watchdog now
charges anonymous interpolation lexing to its enclosing parser without renewing
the deadline. Focused before/after unmapped timings overlap; broader performance
disposition remains open. The earlier origin-capture checkpoint passed canonical
make check in 1199 seconds.
Next reassess the final candidate under the retained matched-workload protocol,
then recommend whether to optimise further or proceed to hosted integration.
Default-v10 promotion remains held.
A public owner API and multicore execution remain separate scope decisions, not implied prerequisites
for this existing service boundary.

Hosted integration and owner performance disposition remain required before
promotion. The delivery maintainer owns these engineering and
evidence actions; only the owner can accept the trade-offs or change release scope.
Passing a test or agreeing to continue is not acceptance of the remaining costs.
The wider HTML toolkit/crawler remains open; this record does not claim parser,
selector or crawler delivery. No website content changes are needed for this
unreleased internal transport change.

## Performance remediation history

GI#789 performance acceptance now has an explicit
[analysis and optimisation checklist](roadmap/records/typed-artifact-execution-contract.md#performance-analysis-and-optimisation-before-acceptance),
agreed on 10 December 2026. The
[initial audit and measurements](../tests/VALIDATION_PROFILE.md#gi789-compiler-and-vm-performance-investigation-10-december-2026)
are recorded: full compiler-source compilation has higher current-v9 time/RSS
than the pre-GI#789 VM, and v10 takes roughly twice current-v9 time. A diagnostic
profile identifies repeated schema resolution as the first optimisation target;
v9 memory growth needs separate attribution. Fixes, incremental-cache and broader
runtime measurements, composed concurrency and final remeasurement remain pending.
The owner has rejected these costs. The
[remediation delivery plan](roadmap/records/typed-artifact-execution-contract.md#performance-remediation-delivery-plan)
is the next priority; default-v10 promotion is held pending explicit performance
acceptance. The historical VM includes preceding ergonomics work, and identical
compiler/source inputs were used; the v9 RSS increase still needs causal attribution.

The [first remediation checkpoint](../tests/VALIDATION_PROFILE.md#gi789-schema-resolution-remediation-10-december-2026)
reduces repeated schema-resolution work. Paired v10 full-compiler median time
falls from 45.21s to 28.33s with identical output; focused normal/sanitizer checks
pass and independent review findings are addressed. A historical-VM padding
control raises median RSS from 461.70 to 576.91 MiB, supporting value layout and
allocation size as a major contributor. At that checkpoint the memory fix was not implemented;
the balanced-order v9 follow-up shows a 5.8% median slowdown requiring further
binary-layout investigation. This checkpoint is provisional. The remaining costs
and final acceptance stay open.

The [compact-header checkpoint](../tests/VALIDATION_PROFILE.md#gi789-compact-value-header-and-code-placement-investigation-10-december-2026)
reduces Value from 88 to 80 bytes on the measurement host, lowering full-compiler
median RSS by 62.22 MiB (10.7%) for v9 and 59.03 MiB (10.2%) for v10. Timing
ranges overlap; no speedup or parity is claimed. Separately linked v9 controls
show a 1.2% median difference rather than the earlier 5.8%, without proving its
cause. Remaining ordinary/typed execution costs and final acceptance stay open.
Matching v9/v10 profiles and broader workload comparisons are next; default-v10
promotion remains held.

The [cleanup and HTTP classification checkpoint](../tests/VALIDATION_PROFILE.md#gi789-empty-cleanup-calls-10-december-2026)
removes empty metadata cleanup calls, releases only resolved generic arguments
and rejects unrelated HTTP operation names before table lookup. Reviewed failure/
retry and exact-ID tests pass. Separate paired series show modest reductions:
cleanup v9/v10 wall medians improve 2.1%/1.5%; the HTTP follow-up v10 median
improves from 26.46 to 25.52s (3.6%). The latter also changes v9 timing despite
v9 skipping that runtime classifier, so code-placement/measurement uncertainty
remains explicit. All 27 compiler outputs are identical. Final v10 still takes
24.9% longer than v9 in the follow-up. Contract construction/allocation is the
next measured target; broader comparisons and final acceptance remain open.

The [live core-handle checkpoint](../tests/VALIDATION_PROFILE.md#gi789-live-core-handle-sharing-10-december-2026)
shares existing immutable core handles within each owner, with a charged
104-byte owner index on this host and no retained handle cache. Native, complete
typed-execution and focused sanitizer checks pass after independent review.
Paired v10 median time falls 25.58 to 24.61s (3.8%) and retired instructions
fall 3.9%; all 15 compiler outputs match. Ordinary-v9 median is 1.6% slower,
and RSS medians rise slightly within overlapping ranges. Those concerns remain
open. Final v10 is still 17.6% slower than v9 in this series.

The [cached-build and saved-workload follow-up](../tests/VALIDATION_PROFILE.md#gi789-cached-builds-and-saved-workloads-10-december-2026)
records 120 observations across three rotated series, including 750 hello
launches in 15 timed batches. All expected outputs and cache reference bytes
match. Against the preceding VM, typed retained-tree, cold-cache and edited-build
medians fall 8.1%, 5.4% and 8.5%; typed arrays show no improvement. Current typed
execution still takes 33.7% longer than v9 on repeated trees, 21.3% on arrays,
and 18.6%/18.0% on cold/edited builds. Warm builds take 0.04–0.07s, too close to
timer resolution for fine percentage comparisons. Ordinary-v9 time/RSS concerns
remain open. Performance acceptance, final full validation and default-v10
promotion remain held.

The [constructor scratch checkpoint](../tests/VALIDATION_PROFILE.md#gi789-constructor-operand-scratch-10-december-2026)
removes temporary heap operands for constructors of up to eight members and
shares their dispatch block. Reviewed boundary/ownership tests and 7,192 allocation
failures pass normally and under sanitizers. Final paired tree medians improve
1.1%/1.7% for v9/v10 and arrays improve 7.9%/3.3%. All 80 observations across the
initial, follow-up and final series retain correct outputs. Final compiler wall
medians are +0.1%/-1.2%, with instruction counts +0.5%/+0.1%; the earlier mixed
compiler results remain visible, so compiler speed is inconclusive. Ordinary-v9
concerns, performance acceptance and promotion remain held.

The [live call-contract checkpoint](../tests/VALIDATION_PROFILE.md#gi789-live-call-contract-sharing-10-december-2026)
shares immutable nongeneric environments only while callers retain them, with
charged owner-local weak slots. Reviewed quota, lifetime and failure/retry tests
pass; existing work limits and value checks remain intact. All 36 measured outputs
match. Typed tree median time improves 12.0%, with instructions down 12.1%; compiler
v10 time improves 1.2%, with instructions down 1.8%; arrays are unchanged. Ordinary
v9 medians worsen 1.4–2.4% with overlapping ranges, so that concern
remains open. A [separate balanced v9 follow-up](../tests/VALIDATION_PROFILE.md#gi789-controlled-v9-follow-up-10-december-2026)
checks all 48 measured outputs and six warm-ups: tree median improves 2.28%,
but arrays/compiler worsen 1.43%/1.10%. Pair directions are mixed and ranges
overlap; instruction medians change by less than 0.1%. This does not establish
no regression. A fresh typed compiler profile confirms residual call setup and
value/allocation work. The [lookup experiment and partial layout control](../tests/VALIDATION_PROFILE.md#gi789-typed-function-lookup-10-december-2026)
retain all 64 correct measured outputs. Name-based typed lookup is rejected:
compiler median time worsens 6.12%, with no demonstrated tree/array benefit.
The runtime returns to its preceding baseline; useful entry regression tests stay.
Partial-layout v9 array/compiler medians improve 1.43%/1.05%, so the preceding
slowdown does not repeat there, but causal attribution and final v9 acceptance
remain open. This led to the direct-call index work below.

The [verified direct-call index checkpoint](../tests/VALIDATION_PROFILE.md#gi789-verified-direct-call-indices-10-december-2026)
reuses the existing instruction field after verification, with bounds and exact
pointer checks before callee access. External entry and owner/value checks remain.
Reviewed cache/re-verification regressions and full native, sanitizer, fault and
typed execution checks pass. In 48 paired observations, typed compiler median
time improves 3.76% with instructions down 0.78%; typed trees improve 1.19%,
and typed arrays are unchanged. V9 compiler median time worsens 6.16% in that
matrix; a separate six-pair follow-up plus two warm-ups gives effectively
unchanged time (-0.26%), so the slowdown does not repeat there. Both series
remain visible and ordinary-v9 acceptance is still open. Retain the candidate
on the development branch and audit residual typed value-validation/metadata
work next. Performance acceptance, final full checks and promotion remain held.

The subsequent [schema fast-path experiment](../tests/VALIDATION_PROFILE.md#gi789-schema-fast-paths-10-december-2026)
was rejected. Three shortcuts reduced typed compiler instructions by 1.33%,
but a warmed 60-launch comparison (12 warm-ups, 48 measured observations)
showed ordinary-v9 compiler median wall time up 3.97%, slower in all four pairs.
Typed compiler wall time improved only 0.42%, with mixed paired results.
The runtime is restored to the preceding direct-call index checkpoint; exact
work-limit, resolution and allocation-order regression tests are retained.
The evidence does not establish a cause for the slowdown. Repeated generic
environment validation during call construction remains a candidate for audit,
not an implemented optimisation. Acceptance and promotion remain held.

The [call-environment validation experiment](../tests/VALIDATION_PROFILE.md#gi789-call-environment-validation-10-december-2026)
also failed to improve performance and was rejected. Its fixed warmed series
shows typed compiler median time up 0.90%, slower in all four pairs, with
instructions up 0.09%. The previous runtime is restored; maximum-arity, public
validation and allocation-rollback tests are retained. Normal/sanitizer and
complete typed-execution checks passed for the candidate. The next bounded
experiment is terminal equality: assembly confirms traversal-stack setup before
simple comparisons, but its cost and any benefit from separation are unmeasured.
Exact comparison and allocation behaviour must remain unchanged. Performance
acceptance and promotion remain held.

The [terminal equality investigation](../tests/VALIDATION_PROFILE.md#gi789-terminal-equality-10-december-2026)
tested two distinct implementations; both were rejected. The first slowed
compiler medians 7.81% (v9) and 5.90% (v10). The second variant inlined its
classifier but still worsened medians 5.74% and 4.54%, despite lower instruction
counts. Separate focused tests showed terminal gains but
continued deep-equality losses. The runtime is restored; endpoint, mixed-value
and exact traversal-growth regression tests are retained. Next, characterise
root kinds, terminal decisions, nested visits and depth/allocation frequencies
in the retained compiler workloads before another refactor. Diagnostic counts
will require byte parity and are not performance evidence. Acceptance remains open.

The [compiler equality census](../tests/VALIDATION_PROFILE.md#gi789-compiler-equality-census-10-december-2026)
now supplies that diagnostic evidence. Four runs per probe preserve exact compiler
bytes and base counts: 170,571,073 calls, 132,466,511 structural roots, at most nine
live traversal frames and no traversal-growth allocations. The record-name
refinement accounts for all eligible roots; declaration and module identity
labels contribute 99.79%. Repeats agree within each format; v9 and v10 use
different raw label spellings but have the same counts. Counts are main-thread
events, not timings or source-call attribution. The next bounded experiment is
a name-mismatch prefilter in the two signature-array lookups, retaining full
identity checks and last-match behaviour. No product change or speed-up is claimed
here; performance acceptance and promotion remain held.

The [signature lookup experiments](../tests/VALIDATION_PROFILE.md#gi789-signature-lookup-experiments-11-december-2026)
reject both rewrites. Name-prefilter compiler medians worsen 7.14% (v9) and
7.31% (v10); reverse indexing fails its separate v9 screen. Original compiler
source is restored, with 24 lookup regressions retained and all 4,057 focused
assertions passing. A subsequent entry/return observer identifies 61,101 body
lookups over 1,655-entry arrays, totalling 101,122,155 full-scan comparison
opportunities; emission lookup contributes 360,790. Both baseline formats agree
and preserve exact output bytes. Counts are not timings or proof of shared array
identity. Next, assess an immutable name-bucket index bound to the exact signature
set and shared through body contexts, preserving full identity and last-match
selection while measuring construction and retained memory. No optimisation is
retained from this checkpoint; acceptance and promotion remain held.

The [shared body-signature index](../tests/VALIDATION_PROFILE.md#gi789-shared-body-signature-index-11-december-2026)
is retained as a development improvement. One immutable index per complete checking
pass is shared through guards, bodies, effects and derived contexts; lookup keeps
full identity and last-match behaviour. All eight measured compiler pairs improve:
v9 medians fall 19.050 to 12.970s (31.92%), and v10 22.455 to 16.765s (25.34%).
All outputs are byte-identical. The v10/v9 median gap nevertheless grows from
3.405 to 3.795s (29.26% over indexed v9), and v10 peak RSS median rises 8.84 MiB
(1.71%, with overlapping ranges). These concerns remain open. Focused suites pass
4,071, 467 and 14 assertions; the saved v10 fixture passes 32. Candidate v9
self-compilation and the rebuilt typed writer preserve exact compiler bytes.
Next, attribute typed work in index construction and repeated lookup before
another rewrite. Final seed/full validation, broader performance acceptance and
default-v10 promotion remain held.

The subsequent [schema attribution census](../tests/VALIDATION_PROFILE.md#gi789-typed-schema-attribution-11-december-2026)
finds one index construction and 61,101 lookups, with no collection traversal
inside the lookup hook intervals. Two repeats per format agree exactly and all
four compiler outputs match the frozen baseline. The typed workload makes
126,017,375 schema-resolution calls and 31,106,671 successful handle allocations;
more than 99% of each occurs outside the selected construction/lookup intervals.
These are overlapping event counts, not elapsed-cost attribution. Four native
profiles retain exact outputs but fail their endpoint-coverage gate, so their
resolver/allocation call chains are exploratory evidence only. A second repeated
census identifies 3,324,410 allocations (10.69% of the total) within requests
that could reuse an already-retained call result. This selects a bounded reuse
trial; it does not predict speed-up. Performance acceptance remains open.

The [retained call-result trial](../tests/VALIDATION_PROFILE.md#gi789-retained-call-result-schemas-11-december-2026)
reuses an existing result handle without new persistent storage, preserving
ordinary resolution on misses and failed retains. Full normal native-unit and
native-fault suites pass, including 7,142 injected allocation failures; focused
sanitizer schema checks also pass. All 20 compiler outputs match exactly. In the
four paired rounds, v10 median wall time falls 16.635 to 16.520s (0.69%) and retired
instructions fall 1.00%; wall time improves in three pairs and rises in one.
V9 wall changes split evenly in direction, with medians 12.750 and 12.725s.
This is a small development improvement, not a general performance guarantee or
proof of no v9 regression. V10 median peak RSS falls 0.82% in this series, which
does not resolve the earlier memory concern. The typed median remains 29.82% above
v9. Next, quantify repeated resolution during record-member validation and call
construction before choosing another optimisation. Final seed/full validation,
wider performance acceptance and default-v10 promotion remain open.

The subsequent [resolver-origin census](../tests/VALIDATION_PROFILE.md#gi789-resolver-origin-attribution-11-december-2026)
finds 27,782,261 remaining handle allocations in the fixed typed compiler workload.
Record-field resolution accounts for 12,955,799; call-construction parameters and
results account for 7,435,062. Closed collection-root requests account for
16,838,227 allocations across all origins (60.61%), including their descendant
handles. Two diagnostic repeats agree exactly and preserve the frozen compiler
output. These counts motivate a bounded trial of weak sharing for closed compound
roots; they are neither live-hit counts nor predicted runtime savings. The trial
must preserve generic binding and weak-slot cleanup, keep per-handle storage
unchanged, and demonstrate useful reuse and whole-workload performance before
retention. Performance acceptance remains open.

The [closed-root sharing trial](../tests/VALIDATION_PROFILE.md#gi789-closed-compound-root-sharing-11-december-2026)
now demonstrates 13,917,409 live hits and 51.04% fewer schema-handle allocations
on the fixed typed compiler workload. Full normal and sanitizer native suites
pass. The first ordinary-link timing series improved v10 but slowed v9 and was
not retained as-is. A separate sharing-plus-schema-last comparison improves
v10 median wall time from 17.415 to 16.590s (4.74%), with all four pairs faster.
V9 medians are 13.420 and 13.280s, with mixed pair directions; its median peak
RSS rises 5.97 MiB (1.14%), which remains an unresolved memory observation.
This supports provisional development retention, not programme acceptance.
Typed execution remains 24.92% above v9 in this series. Next, attribute the
remaining typed execution cost and assess the memory observation; final
seed/full validation, broader performance acceptance and default-v10 promotion
remain open. No website or release-publication change is involved.

The [post-sharing investigation](../tests/VALIDATION_PROFILE.md#gi789-isolated-core-structural-check-11-december-2026)
retains four valid interior profiles and two identical work censuses. Scalar
roots account for 25,956,611 structural checks; only 5,749 eligible child visits
find a live weak slot. This favoured an isolated scalar trial over broader child
sharing. That trial is rejected: typed median wall time rises 4.32%, with three
of four pairs slower and effectively unchanged retired instructions. The
retained runtime is restored exactly; additional scalar regression tests remain.
Four separate v9 memory diagnostics observe no main-thread schema owners and
only small, mixed live-allocator differences at execution return and cleanup.
They neither explain nor erase the earlier RSS observation. No further runtime
trial is selected here. Representative workload, memory, worker and final
programme acceptance remain open; no default-v10 promotion is authorised.

The owner-directed [bounded representative assessment](../tests/VALIDATION_PROFILE.md#gi789-bounded-representative-assessment-11-december-2026)
now completes all 63 cells with exact outputs and expected cache traces. Both
ordinary runtime arms use the same current indexed v9 compiler; this isolates
runtime changes rather than comparing different compiler implementations.
Uncached medians are 13.29s historical, 13.83s current v9 and 17.04s current v10.
Across uncached, empty-cache and edited builds, current ordinary wall overhead is
3.5–4.1% and peak-RSS overhead 9.5–13.9%; v10 adds 23–27% wall time over current
v9 while using 3.9–6.0% less peak RSS. Tree/array typed costs remain visible too.
Unchanged cached builds measure 40/40/50ms, too coarse for a precise ratio claim.
Five existing worker correctness selections pass, but the current native task
owner is single-threaded/cooperative and source adapters expose send/receive,
not owner creation. Representative worker throughput, latency and scaling remain
unmeasured. Three repetitions per scenario provide descriptive evidence, not
statistical confidence or general acceptance. No runtime change or further
optimisation trial was made; performance acceptance and default promotion remain
explicit owner decisions.

The [cooperative byte pipeline assessment](../tests/VALIDATION_PROFILE.md#gi789-cooperative-byte-pipeline-assessment-11-december-2026)
now passes all 16 fixed runs and lifecycle/output checks. For the same 256-record
normalisation workload, median native time is 0.533s serial and 1.105/1.584/1.801s
with one/two/four cooperative handlers. The 2.07x/2.97x/3.38x ratios are a material
cost of this current pipeline, not a historical regression or multicore scaling
result. Peak RSS rises by 0.102–0.180 MiB in this fixture. Runtime code is unchanged.
The delivery maintainer owns the unresolved cost; the next bounded diagnostic
will distinguish resumption, task bookkeeping and host observation before any
fix is selected. Transport attribution, composite performance, per-record latency
and explicit acceptance remain open. Broad compiler micro-optimisation stays
stopped and default-v10 promotion remains held.

The [bounded execution-path attribution](../tests/VALIDATION_PROFILE.md#gi789-worker-execution-attribution-11-december-2026)
now passes all 25 separate fixed cells. Median native times are 0.538s direct,
0.640s resumable, 1.089s for a queue-free worker group, 1.103s full pipeline and
1.096s with read-only observation disabled. The no-queue group already exhibits
substantial extra work; observation removal has mixed pair directions. The next
target is repeated task/group bookkeeping around each instruction, beginning with
an invariant audit that preserves cancellation, failure and authority boundaries.
No runtime fix, additive cost allocation or transport attribution is claimed.
The earlier 16-cell series stays intact and is not pooled with these controls.

The [READY-root trial](../tests/VALIDATION_PROFILE.md#gi789-ready-root-trial-11-december-2026)
replaces only the worker group's preliminary registered-root scan with an exact
count. Normal and supported sanitizer native checks pass, as do all 48 fixed
observations. One/two-handler wall medians improve 3.35%/5.37%; two handlers improve
in all six pairs with separated ranges, and every worker instruction pair is
lower. Four-handler wall time and serial remain mixed; serial's median rises
0.44%, while four-handler RSS rises in five of six pairs. Independent review
supports retention. Canonical make check passes in 1227.4 seconds, including
unit, bootstrap, functional, release-smoke and quick-start checks. The
scheduler cursor, preparation and failure boundaries remain unchanged; broader
performance acceptance stays open.

The [post-guard attribution check](../tests/VALIDATION_PROFILE.md#gi789-post-guard-worker-attribution-11-december-2026)
passes all 60 fixed observations. Against the original runtime, the retained
guards reduce queue-free group and W1 pipeline medians by 11.19%/11.24%, with all
six matched pairs faster in each mode. This confirms the existing change, rather
than adding another optimisation. Current group/resume time remains 1.492 times;
pipeline/group is 1.015 times with mixed rounds and cannot be attributed to copies.
Direct execution is 1.43% slower by median, with mixed pairs; ordinary-runtime
parity and broader performance acceptance remain open. A source audit records
3,793,920 payload bytes copied across the fixed byte pipeline, not their duration.
An exact READY count remains an unmeasured candidate; no runtime change or further
timing trial is selected by this evidence-only checkpoint.

The [combined scheduling guards](../tests/VALIDATION_PROFILE.md#gi789-combined-scheduling-guards-11-december-2026)
now skip unchanged outcome collection and settlement scans while preserving all
pump preparation and instruction-level failure checks. All 72 fixed observations
pass. One/two/four-handler wall medians improve 9.87%/13.84%/17.47% against the
original runtime, with every matched worker pair faster. The serial control is
1.43% slower, with four of six pairs slower; that remains unresolved. Worker
instruction medians fall 11.58–26.52%, while small RSS differences have no assigned
cause. Independent review and normal/supported sanitizer native suites pass.
A stale expected package inventory caused the first full-check failure and has
been corrected. The four stale typed-worker registry test expectations are also corrected and
reviewed, with 764 focused compiler tests passing. Final canonical make check
passes in 1,184.3s, including unit, bootstrap, functional, release-smoke and
quick-start checks. Both guards are retained on the development branch; broader
concurrency performance acceptance remains open.

The opt-in v10 writer now compiles both the existing byte worker adapter and the
experimental `internal/worker/typed` adapter. `WorkerEndpoint[T]` carries the
queue's exact payload type through generic `send` and `receive` wrappers. The
native owner still creates the queue and its endpoints; there is no source
constructor. Nullary `WorkerEndpoint` retains its legacy Bytes meaning and v9
behaviour. Generic and non-generic async functions
and direct awaited calls retain checked parameter and result contracts. A caller may handle
an adapter Result and return another type. Direct native worker awaits now carry
their own checked Result schema in opcode 30, independently of the enclosing
function's return type. That schema resolves in the current generic environment
and remains retained across suspension. Typed named function references now also
support checked indirect calls and awaits. Captured anonymous functions retain
their values and checked generic environments through the same call boundary.
Generic named function references still require a non-generic source wrapper.
Routed HTTP callback support is described below. The composite native
operations and new typed opcodes reject in v9 bytecode.

Saved-artifact tests compile the real internal worker adapter, remove the source,
and exercise success, closed queues and denied send permission with a one-event
completion ring. Local records, variants and collections preserve exact endpoint
identity, including when unrelated generic fields widen. Endpoint payload types
remain invariant; raw and foreign endpoints reject, and endpoint-bearing snapshots
remain forbidden. Generic awaits carry bounded type arguments through nested calls
and real worker suspension; cancellation releases their hidden environments before
and after wake publication. Independent wire tests reject invalid type arity,
binder scope and async effects, including unreachable calls. Allocation sweeps and
destruction at every instruction yield cover generic async entry. Malformed endpoint
descriptors still reject. Composite source fixtures carry records containing arrays
and Option values through generic wrappers. Source checks reject endpoint widening,
including nested record widening, mismatched sends, independently chosen receive
types, incorrect endpoint arity and calls outside the designated native owner.
Isolated owner-adapter fixtures handle all four native operations inside Bool-returning
functions, including generic receives. Native tests cover invalid completions,
registration failure, cancellation, callback reentry and retained-schema cleanup.

Typed TCP awaits now carry explicit argument and result schemas for exchange,
bounded servers, streaming workers, continuous services and worker chunk reads.
Admission checks exact callback effects and payloads, invariant worker/context
agreement, and canonical limits, readiness and summary records. Pending operations
retain their resolved contracts; native completion stamps only the known freshly
constructed wrappers. Public Duration/TcpError adapters use the same path.

Routed HTTP state, connection and writer operations now use invariant retained
host contracts and checked native signatures. Registration and listening preserve
handler/context relationships; request handles retain execution ownership and
expire with the request. Native completions preserve canonical result identity,
and route handlers return through checked frames. Public package fixtures use
the resolved-project/package loader and saved execution after source removal. Effect
checking spans imported wrappers as in the ordinary loader.

Outbound HTTP exchange and stream operations also carry explicit argument and
result contracts. Legacy numeric stream handles preserve their existing API;
public HttpStream values retain a nullary host contract alongside invocation
ownership. Ordinary and async operations keep their existing effects and timeout
types. Fresh native Result wrappers preserve the canonical identity and Str error
payload; public adapters retain their existing domain errors. Pending exchange
and read operations retain their result contracts through completion and
cancellation. Stream-open failures release any newly registered resource before
returning. Public client and stream fixtures use local peers and saved execution
after source removal. Decimal guards now retain exact addition, subtraction,
multiplication, negation and comparisons with lazy Boolean evaluation.

Typed filesystem calls now carry explicit argument and result contracts for the
15 stateless ordinary/async operation pairs. Canonical HostError, FileMetadata,
FileKind and confined-read records are reconstructed from fresh native results;
public wrappers retain their FilesystemError conversion. Pending calls retain
result contracts through suspension and cancellation. Checked source emission
also accepts existing record parameter destructuring, including generic fields,
renamed bindings and closure captures. Neither change adds source syntax.

Console input/output and ordinary/isolated process execution now use the same
checked host bridge in ordinary and async forms. Console reads retain unaccepted
input until checked result publication; process results retain the canonical
legacy native record before public conversion to termination and error types.
Existing capability, cancellation and blocking-operation restrictions remain.

Modern SHA-256 contexts and gzip decoders now retain opaque type and invocation
identity through ordinary and async calls. Failed result publication closes a new
resource or invalidates a dispatched mutation whose acknowledgement was lost.
Closed aliases retain their type identity without regaining access to the resource.
The bounded one-shot SHA-256 hash uses the existing pure native path. Legacy
numeric digest/gzip handles remain unsupported by the typed writer.

Modern filesystem staging now carries DirectoryStage identity through all seven
ordinary and async operations. Filesystem workers keep raw results; the VM thread
constructs checked values and accepts a new stage only after stack publication.
Cancellation or failed publication cleans up an unaccepted stage. Publishing
retains its existing filesystem effects even if its acknowledgement is lost.
Type metadata is released on the VM thread before deferred filesystem cleanup;
escaped handles retain identity without reviving a consumed stage. Legacy numeric
staging handles remain outside the typed bridge.

Eleven invocation, time and environment operations now carry checked contracts:
ordinary and async sleep and clock reads, environment presence/value lookup,
command arguments and async host output. ClockError retains its canonical time
module identity; missing and empty environment values remain distinct. Delayed
sleep completion passes through checked publication, including cancellation and
metadata exhaustion, and existing invocation grants remain in force.

Checked Void completion now preserves the existing distinct runtime sentinel
and one-slot return convention. Empty and statement-only bodies return Void;
direct, indirect and inferred generic calls retain that result contract. Native
generic async completion is also checked. Actual Void data is rejected at member
and element boundaries, while callbacks, empty containers and empty variants
with inferred Void type arguments remain valid. Existing source restrictions
on explicit async Void declarations, explicit Void type arguments and bare
return remain unchanged.

The thirteen remaining native compiler helpers now have checked emission:
five pure lexical-path operations and eight ordinary file, path, output and
process-exit operations. File writes and printing complete with Void; process
exit preserves the existing terminal outcome without manufacturing a return value.
Nested bytecode invocation now carries checked Bytes and argument-array contracts.
Each child is decoded and verified independently as v9 or v10, owns its resources
and runtime until drained, and releases its result before its program is freed.
Ordinary invocation returns Void; child process exit remains terminal for the
whole CLI process. Resumable execution still rejects nested invocation.
Production compiler transition, final bootstrap, composed concurrency and
performance acceptance remain pending. The default writer remains v9.
The binder limit is now 2,048, with explicit count diagnostics. Dependency discovery
uses a bounded iterative worklist, and flat left-associated Boolean chains retain
the existing lazy branch layout without recursive lowering of each link. Schema
resolution now handles validated leaves without graph scratch and cleans up only
the successfully resolved prefix for compounds. Guard bases use the retained
index; visit-state clearing and structural schema limits remain unchanged. Live non-generic nominal handles now share a charged owner-local
weak index. The decoded-artifact retained schema/value allowance is
256 MiB, allocated on demand, while all value charges, caller-selected budgets and
worker snapshot limits remain in force.
The compiler-cache and package checksum callers now use checked SHA-256 contexts,
preserving chunking, lifecycle and diagnostic text. The generated intrinsic-cache
decoder also uses balanced dispatch for its 37 tags, removing another body-depth
obstacle without changing cache bytes. The opt-in writer emits the full production
compiler as a 1,683,621-byte v10 artifact accepted by the VM verifier. It passes an initial
check/compile/run smoke test and four selected functional cases. Compiling its own
source now succeeds under the normal runtime and produces a verified 1,601,911-byte
v9 artifact byte-identical to the ordinary candidate. Constructor-proven uniform
nominal array summaries avoid repeated element scans while preserving the
65,536-visit validation limit and snapshot quotas. A diagnostic run measured
160,001,070 bytes of retained charges and zero at teardown. The complete bootstrap
transition and broader acceptance remain pending; the default writer still emits v9.

Named non-generic function references carry a retained callable schema and artifact
identity. Calls check the target, effect, arguments and result through the typed
frame boundary; ordinary text and unstamped or foreign closures cannot grant call
authority. Callable values may be stored and passed through records, arrays and
generic helpers. Pure-to-ordinary conversion preserves identical parameter and
result slots. Callable-bearing schemas remain ineligible for queue snapshots, and
callables remain forbidden as collection keys. V9 callable behaviour is unchanged.

Captured anonymous functions use opcode 32. Their generated bodies receive captures
before explicit parameters, with at most 64 parameters in total. Creation checks
captured values against the generated body contracts and retains its resolved
generic environment. Nested and returned closures retain that environment after
the creating frame ends. Pure-to-ordinary conversion preserves captures and type
arguments without changing the original alias. Existing capture restrictions apply;
captured State cells retain their shared identity and fixed payload contract.

Typed Array.map and Array.reduce now lower to iterator loops and checked indirect
calls, matching the ordinary compiler architecture. Receiver, initial accumulator
for reduce, and callback expressions are evaluated once in source order, including
on empty arrays. Checked callback evidence drives element and accumulator
conversions; reduce retains its checked seed type. Generic and captured pure
callbacks use the existing frame and ownership rules. This adds no opcode or
native callback entry point; v9 remains the default output. Empty receivers need
a resolved element type; bare empty-literal receiver inference remains unsupported
in this checked-body profile.

Typed State uses schema tag 6 with one invariant payload type. Opcode 33 creates
a checked cell for the canonical synchronous or asynchronous State API. Its payload
schema must admit immutable snapshot data; empty containers cannot hide cell,
callable or endpoint payload types. Reads
and updates retain the existing reservation and callback-frame behaviour; updates
require an exact pure callback contract and validate the replacement before commit.
Failure or cancellation before commit preserves the prior payload and releases
reservations. Cancellation after commit leaves the replacement published.
The cell retains its schema owner independently of Program lifetime, and backend
operations enforce its payload contract even when reached through native code.
State-bearing schemas remain excluded from snapshots, including empty containers
and unused variants. Immutable read results may widen; cells and aliases may not.
The typed writer rejects hidden State widening through nominal fields and joins
without changing ordinary v9 compatibility. TCP callback support is described above;
Routed HTTP support is described above.

The typed profile now admits bounded Nat/Int literal-comparison guards, string
requirements, Array/Map/Set cardinality and direct record-field relationships.
Schema tag 7 and the GRD1 extension retain predicates and resolved base contracts
independently of Program lifetime. Guarded values keep their ordinary representation
and records retain their base nominal identity. Boundaries check the base before
the predicate, including State and snapshots. Conversions preserve underlying
State, endpoint and callable invariance. Record relationships support exact Nat,
Int, Dec and Rat comparisons without per-check allocation. Source conversions
still require proof; validate retains structured errors and written-conjunct order.
Guarded receivers, record construction and operations use explicit typed conversion
boundaries. Nat/Int arithmetic predicates now retain exact integer and rational intermediate
values, positive-literal division and remainder, and lazy Boolean evaluation.
Evaluation uses bounded scratch storage and shared work accounting without
allocating during admission. Decimal guards use exact coefficient/exponent
arithmetic in the same bounded workspace, preserving the original stored
representation, including scale and the negative-zero flag. Decimal constants
retain a 256-digit bound. Mixed decimal/integer operations, decimal division/remainder validation and standalone Rat guard bases
remain unsupported by the existing source contract; source proof and constructor
limitations are unchanged. Existing generic-constructor inference and conversions such as
Array[Small] to Array[Nat] remain limited by source identity checking. Default
emission and ordinary identity checking stay on their v9 path.

Native schema metadata now includes an endpoint descriptor (tag 4, target zero,
one payload argument). A trusted owner can bind it only to a live invocation and
a typed queue with the exact payload schema. The stamped endpoint retains budgeted
metadata independently of the service; that metadata proves type identity, not
live authority. Expired tokens cannot mint new endpoints. Endpoints remain forbidden
in snapshots. Legacy untyped execution rejects stamped endpoints before
registration. Native v10 execution now accepts typed worker send/receive awaits
with checked canonical Result completions. Admission copies or rejects the input
before suspension, and pending operations retain no original send input. The await
uses its explicit Result[Unit,Str] or Result[T,Str] contract. Legacy v10 opcode 22
retains its enclosing-function result rule; new worker awaits emit opcode 30.
The generic endpoint spelling is an internal v10 implementation contract; no public
generic channel or default artifact transition is introduced by this checkpoint.

Native owners can now dispatch a live typed received lease into an unstarted
worker group. Admission requires a single-parameter synchronous handler from that
group’s verified v10 Program and exact equality with the declared queue schema.
Generic handler entry takes explicit closed type arguments in the same artifact
universe. The checked frame retains its own environment; arguments are neither
inferred from data nor supplied as ordinary source values. Missing, extra, mismatched
and foreign type arguments reject without consuming a worker slot. This
rejects mismatched empty collections as well as foreign nominal types. The existing
execution path checks actual arguments and returns; handlers can call generic
helpers. Successful admission retains the payload without copying it again. Lease
release and expected completion remain explicit owner actions, and neither implies
sink acknowledgement. Broader typed compiler coverage remains pending; generic
named function references retain the source requirement for a non-generic wrapper.
The native completion boundary and both byte and composite internal source
contracts are implemented on the development branch.

The native worker service now accepts mixed byte and fixed-schema queues. Typed
transfers use the same bounded wait records, cross-group cancellation barrier and
task-bound invocation grants. Native Void completions report readiness; the owner
reads values through received/discarded leases. Legacy byte read completions and untyped endpoint
minting refuse typed queues before transfer. A drained service can be
destroyed while escaped typed values retain their accounting owner. Typed language
completions and internal source endpoints use the checked v10 path described above.

Native fixed-schema queues now use copied snapshots through the existing FIFO,
cancellation, close, abort and received/discarded lease lifecycle. Rejected sends
consume neither ticket sequence nor payload quota. Slot reclamation and payload
charges are independent: an escaped received field can keep quota occupied after
all message slots are free, and remains valid after queue destruction. Byte queues
retain their existing behaviour alongside the opt-in typed adapter.

The native snapshot boundary now copies data graphs under a closed schema and a
retained-allocation budget. Planning rejects unsupported values and cycles, checks
logical layouts and exact nominal identities, and reserves the complete payload
charge before copying. Shared nodes are copied once; every copied node retains
the reservation, so an escaped field keeps the whole message charge alive. Array
backing suffixes and collection caches are not copied, and snapshot maps/sets
cannot allocate lookup caches during reads. Bool and Unit receive owned copies.

Root/member validation and copy construction share one schema-work allowance.
Physical graph traversal reserves copy lookup work in advance. Fixed workspace
is reported separately from payload charges and remains with its accounting owner
until the final snapshot reference is released. Schema metadata retains its own
existing budget; nominal header quotas and snapshot quotas overlap conservatively.
The snapshot primitive does not reserve queue slots itself. Native fixed-schema
queues now check a free message slot before copying and publish without further
allocation. Native endpoint binding and typed async completion are implemented.
Broader typed eligibility, sink acknowledgement and final acceptance remain
outstanding.

Review and recheck found no remaining implementation issues after shared-work
accounting and copy-phase limit regressions were added. Focused snapshot and typed
saved-program tests, native module regressions, ASan/UBSan, 56 snapshot and 25 queue allocation
failures and 2659 existing native fault cases pass. Bytecode validation passed in
82 seconds with its historical 15-second advisory; policy and browser source-bundle
checks pass. Full bootstrap/integration and representative performance acceptance
remain batch-end work. This internal development API has no published website impact.

Typed saved programs can now construct Unit, empty Bytes and Paths through the
existing pure standard-library operations. Path text/native constructors rebuild
canonical Result[Path,PathError] values and admit only EmptyPath or PathContainsNul
errors. Native non-UTF-8 paths remain valid Path values and retain their bytes.
The current-path constructor returns the lexical path `.` without accessing the
filesystem. Duration factories now have saved-program coverage through module
imports, using their already-supported numeric helpers.

Independent review found no correctness issues. Focused typed execution, native
module regressions, allocation sweeps, ASan/UBSan checks, repository policy and
browser source-bundle checks pass. Bytecode validation took 58 seconds, with its
historical 15-second advisory. Constructor calls reuse native value allocation;
the two additional result adapters use existing budgeted variant construction
and add at most two bounded schema searches per program verification. V9 behaviour
is unchanged. Final bootstrap/full integration and transport performance acceptance
remain batch-end work; no website publication is required for this opt-in change.

The opt-in typed writer now accepts loader-resolved module graphs through
`compile_checked_typed_modules`. It checks signatures, bodies and effects across
all supplied modules, then emits every entry function and its reachable direct
dependencies. Namespace imports, selective imports, re-exports and imported
generic methods retain declaration identity. Saved nominal metadata preserves
standalone, toolchain and manifest package/version identities. Source-only entry
points remain available; this does not change default v9 compilation.

Review and recheck found no remaining findings after adding package-version and
unused-dependency cases and correcting stale status text. Focused typed execution,
allocation sweeps, sanitizer module probes, bytecode validation, repository policy
and browser source-bundle checks pass. Bytecode validation took 55 seconds, with
its historical 15-second advisory. This adds compile-time module checking and
bounded dependency selection; saved execution uses existing instructions and
schema contracts. Full bootstrap/integration and transport performance acceptance
remain batch-end work. There is no published website impact.

Six native result adapters now enable core Path text conversion, joining and
filename extraction and construction, and Duration division in typed saved execution. Verification
requires complete canonical Result/Option/error schemas; execution reconstructs
only fresh results from these selected helpers. Tests cover exact error variants,
foreign or structurally changed schemas, wrong scalar payloads, cached-index
validation, escaped result lifetime and allocation rollback across all branches.
No new opcode or general untyped-value adoption is introduced. Other native
helpers, callbacks and composite transport remain outside this checkpoint.

Independent review requested stronger identity and exact-error assertions; these
are implemented and rechecked with no remaining findings. Focused typed execution,
all-branch allocation sweeps, sanitizer/native regressions, repository policy and
browser source-bundle checks pass. Bytecode validation took 57 seconds with its
historical 15-second advisory. Verification performs at most six bounded schema
searches; typed native results add canonical shape checks and budgeted variant
construction. V9 bypasses this adapter. Full bootstrap/integration and transport
performance acceptance remain deferred to the coordinated batch. This opt-in
development change has no published website impact.

Six scalar native helpers now connect core byte slicing, Duration
add/subtract/scale/ratio and Path inspection to typed execution. Retained checked
argument contracts drive conversion and preserve operand order and early exits.
Native Option/Result helpers beyond the six adapters remain excluded. These Path operations inspect values only;
they do not access the filesystem.

Review suggested stronger direct-helper control-flow regressions; they now cover
early return, ordered arguments and nested loop cleanup with distinguishable
stack operands. Recheck found no remaining findings. Focused typed execution,
bytecode checks, allocation sweeps, sanitizer probes, native module regressions
and repository policy pass. The bytecode check took 57 seconds with its historical
15-second advisory. These helpers reuse existing native implementations; only
opt-in admission and checked source lowering change. Full bootstrap/integration
and transport performance acceptance remain batch-end work.

The opt-in writer now accepts explicit toolchain core source through
`compile_typed_source_with_core`. It checks core signatures, bodies and effects,
then follows direct declaration identities from project functions to retain only
reachable core functions. Core executable names use a separate prefix; recursive
and transitive calls retain their identities. Canonical `first()`, Option/Result
`value_or()`, string predicates, byte length and supported Duration projections
now execute from saved artifacts after both source inputs are removed. Core
nominal declarations retain toolchain identity, including PathError/DurationError
and ControlCharacterPosition. The original enum-only entry remains available for
standalone callers without a core-source input. Callbacks,
unsupported native helpers and broader transport acceptance remain pending.

Independent review and recheck found no remaining issues. Suggested boundary and
dependency-root regressions are now permanent tests. Focused typed execution,
bytecode validation, allocation sweeps, sanitizer execution and repository policy
checks pass. The bytecode check took 53 seconds with its historical 15-second
advisory. The explicit-core path adds compile-time checking and bounded dependency
selection; execution reuses existing direct calls and schema contracts. Unused
core bodies add no executable instructions. Default v9 compilation and the native
runtime are unchanged. Final bootstrap/full validation and transport performance
acceptance remain deferred to the settled coordinated batch. There is no website
change: this is an unmerged opt-in development API.

Callback-free compiler-owned core methods now execute through saved typed
artifacts: array updates/length, text operations, byte operations, numeric
projections/division and Duration/Instant operations join the map/set methods.
Canonical registry signatures drive operand conversions, including generic
receiver arguments and the checked concatenation join. A fixed 40-operation
native allowlist preserves checked nominal boundaries and excludes callbacks. The default compiler still emits v9;
remaining core methods and broader transport acceptance remain pending.

Independent review found a concatenation join issue; it is fixed, with no
remaining findings on re-review. Focused typed execution, bytecode checks,
allocation-failure sweeps and sanitizer runs for core methods, collection aliases
and native modules pass. The bytecode check took 55 seconds and emitted its
existing 15-second advisory. Full bootstrap/seed and integration validation
remain deferred until the coordinated batch settles. Existing native operation
costs are unchanged; the opt-in verifier scans a fixed allowlist and the writer
uses bounded signature lookup and the shared conversion engine. Composite
transport performance acceptance remains outstanding.

GI#789 now connects generic source compilation to saved v10 record execution on
`feature/typed-worker-transport`. The opt-in writer uses checked module signatures
and bodies, preserving declaration identity, inferred/explicit type arguments and
lexical local identities. Generic forwarding, contextual record construction,
nested stored types, direct calls and returns execute after source removal.
Inferred and explicit generic calls produce identical artifacts.

Compatible immutable record conversions now run through that same saved-artifact
path. Local annotations, call arguments, record fields and returns emit source/target
schema expressions. New target records preserve nested member identity while source
aliases and Nat representation remain unchanged. Verification rejects statically
incompatible relations, and runtime checks actual source values and substituted
relations. Tests cover phantom/stored fields, both lookup paths, rollback, quota,
closed budgets, shared work and stored-value depth. Independent review findings were
addressed and rechecked with no remaining findings.

The native VM carries hidden schema environments separately from source values.
Arguments require exact loaded-universe nominal identity; untyped lookalikes and
independently loaded same-spelled types reject. Typed children retain their schema
ownership after Program destruction. Independent wire vectors and compiled-source
artifacts exercise synchronous/resumable execution and allocation-failure cleanup.

Source-writer and native review are complete. The native review found that nominal
member comparisons reset the work allowance for each field; the corrected path
shares the allowance across all fields/payloads, with boundary and cleanup tests.
The correction was independently rechecked with no remaining findings.
This remains an unmerged development checkpoint, with focused
validation rather than the final seed/full-validation cycle.

Array/Map/Set runtime contracts and compatible conversions now preserve checked
record children, source aliases and numeric representation. Source array literals,
generic passage and indexing are supported. Collection storage is still ordinary
payload storage, not snapshot accounting; traversal and conversion share bounded
work and depth. The separate structural-only predicate keeps its earlier contract.
Independent read-only review found no actionable issues. Focused saved-artifact tests,
allocation sweeps, the native regression suite and collection sanitizer checks pass.
The default v9 path gains no collection traversal; opt-in conversion copies logical
contents within its work bound. Final transport performance measurements and the
seed/full-validation cycle remain batch-end acceptance. There is no website impact
because this development profile is not published or enabled by default.

Map/set source construction, insertion/replacement and lookup now use the canonical
compiler-owned method registry and seven approved pure native operations. Keys and
values convert to the receiver contract before use. The native calls retain child
identity without stamping values or invoking callbacks; all typed boundaries keep
their actual-value checks. Saved-source tests cover persistent aliases, duplicate
insertion, replacement, membership and extracted-value lifetime. Independent artifact
mutations check the native allowlist, arity, collection-kind and nominal-result gates.
Review found a collision between local function names and native CALL names. The
opt-in writer now explicitly rejects declarations using those seven native names;
regressions and independent recheck confirm the fix, with no remaining findings.
Focused artifact/native/sanitizer checks pass. Ordinary v9 execution is unchanged;
these operations reuse existing persistent storage and lookup costs. Final transport
performance and bootstrap acceptance remain pending, with no release or website change.

Declared generic enums now have checked construction, exact-identity matching and
recursive immutable payload conversion. Source matches work inside arguments,
arrays, match subjects and other arms, preserving branch destinations and payload
identity after Program teardown. Saved vectors reject invalid enum/variant indexes,
payload arities, branch targets and v9 use of the new opcodes. Native tests cover
empty variants, quota/closed-budget rejection, recursive conversion and depth rollback.
Independent review found no actionable issues. Focused bytecode, native regression
and sanitizer checks pass; malformed-input and allocation sweeps include the new
instructions. The default v9 path and installed toolchain are unchanged. Typed
variant construction/conversion retain the existing bounded-work and schema-header
accounting model; final transport performance, bootstrap and full validation remain
batch-end acceptance. No release or website change is included.

Canonical Option/Result now have checked constructors, widening and matching under
their toolchain core identity. The minimal declaration shapes are pinned against the
actual core library; their metadata counts towards the existing budgets. Returning
match arms use the enclosing result contract, including mixed and all-returning
matches. Conditional branches now preserve value joins and early returns, and
terminal children propagate through supported operand positions. Statement-only
and no-else branches discard unused values without requiring a result.
Saved fixtures exercise `<-` propagation and explicit `or` returns through
the same path. Native checks cover canonical metadata, aliases, separate loaded
universes and retained payload lifetime. Default v9 output is unchanged; opt-in
artifacts include the two bounded core declarations. Full transport performance and
bootstrap acceptance remain pending, with no release or website change.
Permanent cases cover Error-payload widening, nested branches and matches, both
conditional outcomes, generic results, no-else statements and returns with earlier
arguments still on the stack. Branch lowering adds bounded linear instruction
output and uses the existing VM conditional opcode; final performance acceptance
remains part of the coordinated batch. Independent review and focused typed,
bytecode and native checks pass, including allocation-failure sweeps and sanitizers.

Unary and binary operators now reuse the native arithmetic, comparison, equality
and range operations. Boolean AND/OR short-circuit, including operands that can
return or reassign locals. Checked local assignment retains the declared type
contract and converts before rebinding, including generic and nominal values.
The writer retains assignment evidence; that adds opt-in checking metadata.
Instruction work remains bounded, and default v9 output is unchanged. Final
performance, bootstrap and full acceptance remain pending. Independent review,
focused typed/native checks and sanitizer allocation sweeps pass. Malformed
operator tests cover decoder and verifier bounds, including untaken branches.

Ordinary while/for loops now use existing native jumps and iterators. Break and
continue resolve to the nearest body scope and discard only unfinished operands
above the loop-entry stack depth. Tests combine nested loops with pending outer
and inner calls, making cleanup errors observable. Native checks cover Bytes
iteration and nominal array element identity; saved mutation cases reject invalid
iterator targets and locals. Pending break metadata stays within the instruction
budget; loops without pending breaks avoid a byte-copy pass. Default v9 behaviour
and the published website remain unchanged. Independent review, focused typed
and native checks, allocation sweeps and sanitizers pass. Final batch acceptance
is pending.

Pattern-binding while loops now share checked match lowering. The successful arm
repeats the subject; mismatch handlers run once in the enclosing scope. Break and
return from the body skip those handlers. Statement-only matches now support Void
arms. Saved tests cover Option/Result and declared enums, handler scope, nested
pending operands, discarded arm values and exact nominal payload identity. This
uses the existing native opcodes and loop patch bounds. Default v9 behaviour and
the website are unchanged. The writer adds an internal mode-dispatch call per
body node; final batch performance and bootstrap acceptance remain pending.
Independent review and focused typed checks pass, including native probes,
allocation-failure sweeps and sanitizer runs.

Scalar interpolation now uses the existing native renderer. Parser-expanded
expressions preserve evaluation order, returns and scoped loop exits. Source tests
cover numeric/text/Boolean values, Unicode, embedded matches and calls; native
entry covers Unit. Literal parts have count, UTF-8 byte and encoded-size limits.
Typed decoding rejects NUL literal parts rather than truncating C-string tables;
length-bearing string values preserve their bytes. Independent mutations cover
invalid tables, text limits, UTF-8 and truncation. The new text validation is
linear in the part bytes and applies only to opt-in typed output/decoding. Default
v9 behaviour and website content remain unchanged. Final performance, bootstrap
and full acceptance remain pending. Independent review, focused typed/native
checks, allocation sweeps and sanitizers pass.

## Earlier runtime checkpoints (historical)

The following records preserve the scope and validation at earlier checkpoints.
Their then-open implementation gates are superseded by the current development
checkpoint at the top of this document. They are not the remaining-work list.

The restricted profile excludes async/indirect/unapproved native calls, unsupported core
methods, guarded types, mutable
conversions and worker binding. Ordinary compiler output
and the Panackelty bytecode decoder remain v9. The full data whitelist,
broader conversion support, snapshot/accounting integration, sink acknowledgement and final
bootstrap/full acceptance remain outstanding. No default writer, stable installation,
release or website publication has changed.

Earlier implementation checkpoints below record the foundation leading to this
profile; statements about unconnected execution describe those earlier checkpoints.

GI#789 production implementation is in progress on `feature/typed-worker-transport`.
The native schema ownership/closed-handle foundation now has focused tests for
binder validation, phantom identity, retained budgets, limits and allocation rollback.
An internal bounded schema-section reader now copies validated byte tables into
those owners, with truncation, malformed-input, quota and allocation-failure coverage.
It remains unmerged; the artifact envelope, compiler emission, typed execution and
queue admission are not connected. The coordinated batch still requires its final seed/full-validation
cycle; this checkpoint does not complete production typed transport.
Review corrections include browser bundle integration, isolated binder/duplicate
validation regressions and a reusable heap workspace replacing large stack arrays.
The section-reader checkpoint passed the native module suite, focused schema
ASan/UBSan and allocation-failure checks, documentation checks and browser bundling.
It adds no allocations on the v9 execution path; transient section-decoding allocations
are bounded separately from retained metadata. There is no released source feature
or website update at this checkpoint.
Section-reader review corrections distinguish truncated names from configured text
exhaustion. Regressions cover long-name truncation, NUL after a nonempty prefix,
distinct manifest identity fields and rejection before any scratch allocation when
table entries cannot fit in the input. Mutation checks confirm that each regression
detects its corresponding defect.
Function contracts now share the schema owner's allocation and quota, with scoped
parameter/result types, distinct generic binders and canonical function indexes.
A structural verifier matches ordinary arity and effect against executable functions.
This is not typed-entry verification: programs carrying schema metadata remain
explicitly non-executable until the runtime obligations are implemented. Contract
emission and call-frame integration remain outstanding. A separate bounded
function-contract section reader now validates both sections atomically into one
owner; its byte vectors and allocation-failure checks include malformed cross-section
references and cleanup after contract allocation. The executable artifact envelope
and compiler writer are not yet connected.
Combined-reader review regressions cover multiple contracts, pure/impure effects,
an executable index above 255, nonzero parameter slices, malformed-contract cleanup
and exact count limits before allocation. These are coverage improvements only.
Hidden call environments now retain exact generic arguments and resolve ordinary
parameter/result contracts atomically under the schema budget. They support sparse
function indexes and survive Program/host teardown. They describe expected types;
actual value validation and execution-frame integration remain unimplemented.
The common frame-entry path now also rejects schema-bearing programs, covering
native execution APIs that can bypass the verifier. Synchronous, resumable, pending,
async and closure entry tests confirm rejection and recovery to ordinary v9 execution.
Schema metadata now includes Array, Map, Set and Range. Generic collection arguments
retain their identity, key/value order, scope and depth limits through decoding and
call substitution. Nominal enum declarations now retain named variants and generic
payload contracts, including Option/Result and empty enums. The combined reader
validates all three metadata sections before publishing their owner. Stored-value/key
validation and transport admission remain pending. Record-field contracts now resolve
through the enclosing closed record's generic arguments, with recursive member
resolution, retained lifetimes and allocation/quota rollback coverage. This does
not yet validate stored field values. An internal scalar contract predicate now
checks existing VM value kinds against the twelve core schema types, allowing Nat
under Int without changing representation. Composite checks and call/return
integration remain pending. A bounded structural validator now checks core and
Array/Map/Set contents without allocation or representation changes. It rejects
unsupported nominal schemas before inspecting contents, including empty containers.
It grants no typed identity or execution permission. Record-field and variant-payload
input checks now resolve member contracts, enforce exact arity and share one work
limit across all members. Temporary schemas are released on success and failure.
Nominal stored members, guarded construction and runtime identity remain pending.
Review regressions now exercise sparse executable indexes, independently invalid
function indexes and binders, and structural mismatch diagnostics through the main
verifier with derived state cleared. These strengthen coverage without changing
runtime behaviour.

The [typed artifact execution contract](roadmap/records/typed-artifact-execution-contract.md)
now specifies the proposed compiler/verifier/runtime boundary and coordinated
implementation gates. Internal schema handles replace the experiment's forgeable
labels; actual values remain checked at construction, call, return and conversion.
This is a design proposal with native ownership and section-decoding foundations.
The complete versioned encoding, production behaviour and proposed v9/new-format
reader transition remain unimplemented.
Review requirements now explicitly exclude mutable State payload widening at typed
boundaries, preserve representation-sensitive numeric/key behaviour, cover every
typed invocation route and require an old-seed/new-writer bootstrap fixed point.

The [production schema verification proposal](roadmap/records/worker-schema-verification-boundary.md)
records the next GI#789 boundary: explicit artifact schemas and runtime nominal
identity, supported by v9 erasure and legal-widening regressions. The production
format, verifier-enforced construction/conversion and typed source delivery remain
unimplemented. A checked-body experiment now emits hidden generic arguments and
explicit phantom conversions into saved v9 code, exercising construction, generic
passage, equality and native admission after source removal. Its ordinary record
wrappers are forgeable; this is bounded prototype evidence, not production typing.

A native typed-view experiment now checks simultaneous phantom Nat/Int identities
over shared immutable storage, exact admission, copied-view identity, allocation
rollback and schema-budget retention after simulated Program teardown. This is a
fixed native fixture, not compiler-emitted generic construction or source transport.

The [historical composite payload experiment](../tests/experiments/worker_payload/README.md)
was an early descriptor/pin and v9-wrapper investigation. Its executable lowerer
and native model are retired. Current production tests cover snapshots, checked
schemas, typed conversions and saved worker execution.

The [composite worker payload proposal](roadmap/records/composite-worker-payload-contract.md)
defines the next transport boundary for GI#789. Snapshot accounting and concrete
queue schemas require a prototype before implementation; no generic source queue
API or release allocation is introduced.

The [source worker endpoint adapter](roadmap/records/source-worker-endpoints.md)
implements the internal byte-queue connection specified by the
[capability contract](roadmap/records/source-worker-capability-contract.md).
Focused checks, seed refresh and artifact checks pass; full local validation after review corrections passed in 907 seconds. It introduces
no public scheduler, release allocation or website change.
[PR #798](https://github.com/sproates/panackelty/pull/798) merged into `next`.
The coverage inventory follow-up explicitly records the native-owner wrapper as
unmeasured without changing the existing measured corpus.

[Context-bound worker admission](roadmap/records/contextual-worker-dispatch.md)
adds internal admission of compiler-produced async closures. Focused checks and
full local validation (942 seconds) pass. This is a GI#789 development checkpoint, with source
queue capabilities and sink integration still outstanding and no release allocation.

The [native invocation guards](roadmap/records/worker-invocation-authority.md) are a
GI#789 development slice, locally validated in 883 seconds. Integration takes effect
on [PR #795](https://github.com/sproates/panackelty/pull/795)'s merge into `next`,
with hosted results attached to that merge.
Source capability construction remains outstanding; the subsequent context-bound
admission checkpoint covers typed callbacks only. No release allocation is implied.

The [typed byte service](roadmap/records/typed-worker-service-implementation.md)
is a further GI#789 development slice, locally validated in 885 seconds.
Integration takes effect on [PR #794](https://github.com/sproates/panackelty/pull/794)'s
merge into `next`, with hosted results attached to the merge. It owns native queues and
enforces cancellation ordering, delivering typed byte results without exposing a
source task API or crawler. No release allocation is implied.

The [initial owned worker/queue implementation](roadmap/records/owned-worker-implementation.md)
is a development-only supporting slice for GI#789. It adds internal native
primitives, not a public task API or released crawler. Full local validation passed
in 880 seconds. [PR #791](https://github.com/sproates/panackelty/pull/791)
integrated the foundation into `next`; release allocation remains outstanding.
The subsequent native queue wake bridge passed full local validation in 876
seconds. Integration takes effect on [PR #793](https://github.com/sproates/panackelty/pull/793)'s
merge into `next`, with hosted results attached to that merge. It does not expose source queues, typed payload
delivery or a working crawler.

The [live status on the integration branch](https://github.com/sproates/panackelty/blob/next/docs/NEXT_RELEASE_STATUS.md) is authoritative.
Copies on other branches or release tags are snapshots, not current progress.

Updated: 16 December 2026. Next release: **v0.1.0-alpha.17 (planned)**. Integration branch: **next**.
Native release: **v0.1.0-alpha.16**, published and verified. The default installer and matching browser v0.4.2 are also published and verified. The complete rollout is finished: website publication and live verification passed.

The owner closed alpha.16 scope around completed work on 28 November. The
[release acceptance checklist](releases/ALPHA16_RELEASE_ACCEPTANCE.md) records the
completed delivery gates. Browser v0.4.2 subsequently added the reviewed anonymous-function, closure and
State playground examples (browser PR #20, website PR #82). The [implementation snapshot](history/alpha16/ALPHA16_IMPLEMENTATION_STATUS.md)
preserves detailed test and integration evidence.

## Completed baseline: alpha.16

| Work | State |
| --- | --- |
| VM optimisation batches | Accepted and integrated; bytecode remains v9. |
| Compiler optimisations and persistent incremental compilation | Accepted and integrated. |
| Ordinary/async stdlib redesign and documentation (RM#162, AS1–AS5) | Accepted, 100/100; website PR #77 published. |
| Anonymous functions, closures, State and combined examples (RM#162, CS1–CS4) | Accepted, 100/100; core PRs #701–#709 and website PR #80. |
| Exact-source native release validation and public packages | PR #710 merged after local validation (761 seconds) and all hosted gates passed, including one unchanged-source macOS retry. Release workflow 46098177472 succeeded. All eight public assets match GitHub digests and release provenance; both target package jobs and macOS public acceptance passed. |
| Default installer promotion and public-artifact acceptance | PR #711 merged as `2fa1da4` after every hosted gate passed, including Linux and macOS public installer acceptance. The public main installer is byte-identical to the tested script and defaults to alpha.16. |
| Matching browser playground package | Browser v0.4.1 is published after PRs #16–#19 and workflow 46106558913. Its public archive, asset digests, compiler seed and core manifest match the verified alpha.16 inputs. Runtime contracts and all three browser engines passed. |
| Website promotion and live verification | Website PR [#81](https://github.com/sproates/panackelty-website/pull/81) merged as `0ced1655`. Exact-head checks 46125684113 and publication 46126200959 passed. Live bytes/provenance, pages and alpha.16 playground execution are verified; the closure/State example returned `1`, `2`, `2`. The release is complete. |

## Decimal formatting implementation

The [agreed decimal-formatting contract](design/DECIMAL_FORMATTING_CONTRACT.md)
is implemented as one compiler, standard-library and VM batch. Full local
validation passed in 854 seconds; measured coverage passed with 114 files,
80 sessions and 123 executions. The owner authorised hosted acceptance and merge
on 4 December. Completion takes effect on the accepted merge of
[PR #786](https://github.com/sproates/panackelty/pull/786) into `next`; its check
results and merge record establish integration acceptance.
Release allocation remains unagreed. This is separate from the
accepted ER01–ER14 programme.

## Historical alpha.17 allocation, before the owner scope correction

The [current agreed scope](releases/ALPHA17_RELEASE_READINESS.md#agreed-purpose-and-scope)
supersedes the allocation below. Retain this section as decision history.

The [language ergonomics implementation register](roadmap/records/language-ergonomics-implementation.md)
records four merged language batches (PRs #780–#783) and the final complete-example
adoption batch in [PR #784](https://github.com/sproates/panackelty/pull/784).
PR #784 merged as `945989a1` after hosted acceptance, completing the
implementation programme at the provisional accepted total of 100/100. The examples use flatter Result handling,
Option defaults, contextual records, destructuring and interpolation while
preserving explicit cleanup and HTTP failure policies. Release allocation remains
unagreed; these changes are on the development line, not released alpha.16.

All unfinished alpha.16 work is explicitly allocated to **alpha.17**: GI#166
Typed HTTP exchanges; GI#167 Recursive file discovery; GI#168 Subprocess examples;
GI#169 Tiny build tool; GI#138/GI#310 Tested guides and examples; GI#170 Inference
and diagnostics assessment; remaining RM#157 Performance review; GI#435 Guard
alternatives; native-interface/compiler decoupling; coverage approach review;
continuing RM#162 Real-program fixes; and [RM#163: Install and run usability](roadmap/records/install-and-run-usability.md).
RM#163 is planned, with implementation not started: simplify installation, project
creation and running third-party programs, retaining locks and reproducibility.
The clean-install HTTP status service is its acceptance case. Completed RM#157/RM#162 batches remain
credited to alpha.16. GI#552 Full API reference and GI#553 Load profiling remain
candidates, not extra commitments.

Previous alpha.17 scope is now **alpha.18**, previous alpha.18 is **alpha.19**,
and previous alpha.19 is **alpha.20**. See the [allocation table](roadmap/records/next-release--agreed-scope-2026-10-06.md#release-boundary-agreed--28-november-2026).
**Stdlib test coverage improvement is complete**, the first accepted alpha.17 task.
All four slices are accepted: SCV1 baseline 15/15, SCV2 measurement 30/30,
SCV3 assertions 40/40 and SCV4 publication 15/15: **100/100 earned**.
All 69 stdlib modules are accounted for; 68 contain executable source.
The integrated report measures 907/1058 lines (85.7%), 290/316 functions (91.8%)
and 780/905 branch outcomes (86.2%), with no unavailable measurements.
These figures include measurement/attribution improvements as well as new tests;
success was behavioural, not a percentage target.

Core PR #721 merged as `c85039c`; [hosted collection 46209316883](https://github.com/sproates/panackelty/actions/runs/46209316883) passed with 78 sessions over 103 production sources. [Publication 46210239490](https://github.com/sproates/panackelty-coverage/actions/runs/46210239490) passed, including live-file verification. The public source provenance identifies that exact core commit.

Final local `make check` passed in 791 seconds, with source/bytecode, native
lifecycle/fault and unchanged-artifact evidence recorded in the
[completed plan](history/stdlib-coverage/STDLIB_COVERAGE_PLAN.md) and
[per-module comparison](history/stdlib-coverage/STDLIB_COVERAGE_RESULTS.md). Explicit subprocess
measurement exclusions remain visible; the broader coverage redesign has not
started. RM#163 remains planned; other alpha.17 allocations are unchanged.

Documentation housekeeping: current guides and reference are indexed in
[Documentation](README.md); completed delivery records and experiments are grouped
in the [archive](history/README.md). This changes navigation, not release scope.

## Selected engineering follow-up

Current state: GI#577 is complete. All 209 registry rows, 127 fixed signatures
and the specialised wrapper grants use shared declarations. The final cleanup
consolidated 39 permissions and eight argument-count tables. Full local and
Linux/macOS acceptance passed; the retained semantic boundary is documented.

The selected follow-up is [RM#174: Native-interface contracts](roadmap/records/native-contract-inventory.md)
(GI#577): **HTTP, staging, digest/gzip, general/bounded/confined filesystem and compatible host declarations accepted**.
The owner selected a trusted Panackelty declaration module with a C emitter on
29 November. PR #753 integrated the design and PR #754 the HTTP proof.

One hundred contracts share compiler queries and generated C registration:
nine HTTP-streaming, 21 directory-staging, 21 digest/gzip resource, 30 filesystem
and 19 compatible host operations. The earlier bounded filesystem batch covers ordinary/async chunk reads,
atomic writes and confined link reads. It passed full local validation in 834
seconds, 75 contract assertions, six unchanged artifacts and five unchanged
rejection diagnostics. The implementation PR records exact-commit integration
acceptance.
The confined filesystem batch covers ordinary/async root identity, confined reads
and directory-overlap checks. It passed full local validation in 827 seconds,
84 contract assertions, six unchanged artifacts and six unchanged rejection
diagnostics, including nominal lookalike rejection. Coverage integrity retains
107 files, 79 sessions and 122 executions without new exclusions. The implementation
PR records exact-commit integration acceptance.
Public interfaces, resource ownership, confinement, limits, errors and cleanup
semantics remain unchanged. Registry regeneration invalidates its object and VM
before rebuilding, with a future-timestamp extension regression. Freshness and
extension/mutation checks run locally and in the nightly compiler lane.

The digest/gzip batch passed full local validation in 826 seconds, with 67
contract assertions, seed fixed points, four unchanged ordinary/async artifacts
and five unchanged rejection diagnostics. Coverage integrity retains 107 files,
79 sessions and 122 executions without new exclusions. The implementation PR
records exact-commit cross-platform acceptance. The earlier HTTP and staging
acceptance evidence remains in the migration record.

The accepted batch adds 37 general filesystem and host operations, bringing the
inventory to 100. Owner lists and direct, array and optional result types
are implemented. Full local validation passed in 790 seconds, with 206 contract
assertions and reviewed coverage integrity. [PR #761](https://github.com/sproates/panackelty/pull/761) merged as `3f46b830ef7bc943750041508fd79f9b8669d8b0`.
[Hosted acceptance](https://github.com/sproates/panackelty/actions/runs/46329457907) passed all
17 validation jobs and the aggregate check. Check and bounded bytecode fuzzing
also passed for that commit. No acceptance remains for this batch; GI#577 stays
open for pure operations and the remaining specialised families. RM#163 remains
planned.

The accepted inventory is now 127 after 27 pure-value and legacy host operations.
Explicit purity metadata, direct Void and optional Path results preserve existing
behaviour. Full local validation passed in 874 seconds.

[PR #763](https://github.com/sproates/panackelty/pull/763) merged as
`1ff8bb27a17076c18d810f97c8fa6c46b4121198`.
[Integration acceptance](https://github.com/sproates/panackelty/actions/runs/46337196251)
passed all 17 Linux/macOS jobs and the aggregate check.
[Check](https://github.com/sproates/panackelty/actions/runs/46337193738) and
[bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46337193737)
also passed for that revision. No acceptance remains for this batch; GI#577 stays
open for compiler-owned, generic, State, closure and specialised networking work.

The accepted metadata baseline covers all 209 VM registry rows: 127 fixed
signatures and 82 specialised records, with original fields and order retained.
Specialised type and ownership checks remain explicit. Full local validation
passed in 884 seconds.

[PR #765](https://github.com/sproates/panackelty/pull/765) merged as
`f2279875996b9299c4dd6506515a6fc9816e60db`.
[Integration acceptance](https://github.com/sproates/panackelty/actions/runs/46472271430)
passed all 17 Linux/macOS jobs and the aggregate check.
[Check](https://github.com/sproates/panackelty/actions/runs/46472266588) and
[bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46472266242)
also passed for that revision. No acceptance remains for this batch. GI#577 stays
open for assessment of specialised type/ownership duplication and semantic
compiler rules.

## Completed engineering-assurance programme

[RM#164: Engineering assurance](roadmap/records/engineering-assurance-programme.md),
tracked by [GI#725](https://github.com/sproates/panackelty/issues/725), is accepted
at **100/100** across E1–E9. The original weights and scope are unchanged.
E7 delivered bounded fuzzing in PRs #749/#750; E8 delivered the intrinsic-contract
extraction in PR #751. Full local validation, bootstrap/parity evidence, Linux
sanitizers and integration checks passed. E9 reconciles issue states, repository
health and the archived acceptance record.

These engineering changes are integrated into next for alpha.17 development.
They do not publish a release or change website scope. Other release allocations
are unchanged; broader performance and inference work remains under its existing
issues. Native-interface scope is completed by the acceptance recorded below.

## Final native-contract cleanup accepted, 30 November 2026

The GI#577 closure assessment identifies 39 remaining specialised wrapper grants
and eight argument-count tables. These now use shared metadata, with toolchain
identity preserved and no changes to specialised type/callback/resource checks.
The [assessment](roadmap/records/native-contract-inventory.md) records the retained semantic boundary. Full local validation passed in 930 seconds, with 749 contract assertions and
3,991 module-binding assertions. Coverage retains 107 files, 79 sessions and 122
executions, with no new executable exclusions; all 88 integrity regressions pass.
Final hosted integration acceptance passed; GI#577 is complete.

[PR #767](https://github.com/sproates/panackelty/pull/767) merged as
`a27d9b4d9448a21a4394707b9902684aedc55af2`.
[Final integration acceptance](https://github.com/sproates/panackelty/actions/runs/46482879455)
passed all 17 Linux/macOS execution jobs and the aggregate gate.
[Check](https://github.com/sproates/panackelty/actions/runs/46482874238) and
[bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46482886913)
also passed for that revision. The compiler logs confirm the exact merged source,
749 contract assertions, extension execution and stale/dispatch mutation rejection.

The first matrix attempt timed out in the macOS source-mode CLI proof fixture
(120-second aggregate limit); compilation and saved-bytecode cases passed.
The focused local repeat and the unchanged-code hosted rerun passed. The precise
reason for the initial timeout remains unconfirmed; no timeout was relaxed.

GI#577 is complete for the assessed native-contract scope. All 209 VM registry
rows, 127 fixed signatures and specialised wrapper grants consume shared
declarations. Generic inference, callback/capture safety and runtime resource
checks remain deliberate semantic implementations, as documented in the closure
assessment. No acceptance remains. This does not publish alpha.17 or extend the
completed E1–E9 programme, which remains 100/100.

## Selected engineering quality follow-up

The owner selected [RM#175: Engineering quality follow-up](roadmap/records/engineering-quality-follow-up.md)
on 30 November: EQ1 deep equality (20), EQ2 verifier scaling (20), EQ3 nightly
source consistency (10), EQ4 body-checker modularity (30), EQ5 macOS launch
failure (20). EQ1/EQ2 are accepted after PR #771, full local validation (826s),
native sanitizer/allocation-failure checks and integration runs 46505446614 and
46505446798 at f317133. EQ4 is accepted after PR #772, full local validation
(842s), artifact/diagnostic parity, coverage audit and integration run 46508477394
at 728788f. **80/100 earned**. EQ3 is accepted after all nightly lanes passed at 143a427 and the matching
main correction merged in PR #776 with focused hosted checks passed. EQ5 has
improved diagnostics but no reproduced cause. This is separate from completed E1–E9 and GI#577. Existing
release allocations are unchanged; no release or website publication is included.

## API reference consistency

PR #769 completes the core HTTP client/server reference cleanup. The diagnostic
and compatibility client contracts are documented together, with complete Request
and ResponseWriter method entries. These describe the released alpha.16 APIs;
no executable examples, public contracts or release pins change. Focused source,
documentation and link checks passed. Website PR #89 already published the
matching corrections at `86ed3b7`, with deployed-byte and provenance checks passed.
No further website follow-up or separate issue remains for this cleanup.
