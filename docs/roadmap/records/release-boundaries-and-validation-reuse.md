[Roadmap index](../README.md) · [Performance programme](standing-performance-engineering--ongoing.md)

# Independent tool releases and validation reuse

**Current status, 24 December 2026:** the independent HTTP pilot is now a published,
accepted tool. HTTP server 0.1.0 installation, serving, updates, repair, rollback
and uninstall pass on Linux/macOS with the alpha.19 manager and retained alpha.18.
Installer defaults and website promotion are complete. Development reconciliation
is delivered on integration of the [release reconciliation](../../releases/ALPHA19_RELEASE_ACCEPTANCE.md#development-branch-reconciliation).
The dated checkpoints below preserve the path to delivery; their earlier HTTP
publication blockers are resolved. Generic validation/archive-reuse live acceptance
still needs an ordinary qualifying producer; no full run is started solely to
manufacture evidence. Matched startup measurements and wider GI#106 remain open.

23 December 2026. Delivery plan under GI#106 / RM#123. No release allocation is
made. The initial analysis was documentation only; the owner subsequently selected
the first implementation batch below, with focused checks and no full verification.

The aim is to let an application update reach users without releasing the
language again, and to stop rebuilding evidence already available for the same
release inputs. These are separate improvements. Independent applications alone
will not remove the long validation step from a language release.

## Measured release path

The [successful alpha.17 native release](https://github.com/sproates/panackelty/actions/runs/51101352685)
ran from 15:51:48 to 17:50:04 UTC on 22 December: **1h58m16s**. Job and step
timestamps below come from that run, not from an estimate or a new benchmark.

| Stage | Dependency | Observed elapsed time |
| --- | --- | --- |
| Signing prerequisites | Dispatch and exact source identity | 3s |
| Validate | Prerequisites | 97m28s, including 96m58s for `make check` |
| Linux archive | Validate | 17m11s, including 16m33s for `make package` |
| macOS archive | Validate, parallel with Linux | 18m33s, including 18m22s for `make package` |
| Signed macOS installer | Both archive jobs | 52s, including 38s signing, notarisation and verification |
| Publish complete asset set | Validate, archives and installer | 18s |

Queueing, runner setup and hand-offs account for the remaining elapsed time.
Parallel archive durations must not be added to calculate wall time. Signing was
not the bottleneck in this observation; future notarisation latency can vary.

The preceding [failed attempt](https://github.com/sproates/panackelty/actions/runs/51064924763)
took 1h58m20s. Its 94m22s complete check and Linux archive build succeeded before
the browser dependency bundle failed its source inventory. Nothing was published.
The successful retry followed a fix. Together the two workflows consumed
3h56m36s of elapsed run time, excluding the interval between them. A cheap bundle
inventory preflight now runs before complete validation; retain it.

Before either release attempt, the [promotion checks](https://github.com/sproates/panackelty/actions/runs/51022352545)
had already taken 1h02m12s (09:28:23 to 10:30:35 UTC). This is a different source
revision, not automatically reusable proof for the eventual release revision.
The [acceptance record](../../releases/ALPHA17_RELEASE_ACCEPTANCE.md) tracks the
source changes, browser release, installed-tool checks, website publication and
clean-Mac acceptance separately. The 1h58m16s figure is the native workflow, not
the complete release rollout or time spent by the owner.

## Dependency and delivery map

The current [release workflow](../../../.github/workflows/release.yml) runs
`make check` before both platform jobs run `make package`. In the
[Makefile](../../../Makefile), `package` depends on `native-check`, which depends
on `bootstrap-check` and `package-tool`. Packaging therefore carries validation
and compilation costs of its own; it is not merely archiving existing files.

| Component | Actual coupling | Proposed boundary |
| --- | --- | --- |
| Compiler, VM, bytecode verifier and required stdlib | Bootstrap seed, bytecode format, native operations and compiler/runtime contracts | One coordinated language/toolchain release initially |
| `panack` launcher, package manager and application runner | Manager bytecode, native runner, invocation leases, recovery records, management and toolchain protocols | Keep with the toolchain initially; separate only after a versioned compatibility contract and upgrade/recovery tests |
| HTTP server | Application source → `static_http` → `http` → released compiler/stdlib/VM; currently compiled and bundled by core packaging | First independent application release candidate, with a pinned released toolchain and complete dependency closure |
| Other command-line applications and examples | Their manifest, source, assets and locked dependencies → released toolchain | Independent application releases when the author elects to publish a supported tool; examples do not all need release pipelines |
| HTML library | Panackelty parser/query modules and stdlib; its manifest already has a package version and toolchain pin | Independently versioned source library candidate; test its public API on each declared toolchain |
| Crawl library | Public source facade → internal native crawl operations and typed workers, plus HTTP dependency | Source-only changes can release against a compatible existing runtime; native scheduler/contract changes require a toolchain release first |
| Compiler explanations | Direct imports from compiler checker, loader, emitter, source maps and other internal modules; native terminal helper | Keep aligned with the compiler until those interfaces are stable or compiler sources are explicitly bundled and tested |
| Browser runtime | Separate repository, native/stdlib dependency bundle and browser-specific build/acceptance | Already separately published; retain explicit compatibility and asset identity, do not rebuild for unrelated application changes |
| Website and guides | Documentation/build inputs, published release links and assets | Separate publication; release-facing instructions follow availability of their referenced artifacts |
| macOS installer | Exact native runtime archive, installer scripts and signing identity | Publish with a new toolchain, or as an installer-only revision using an unchanged verified archive; ordinary application updates need no new pkg |

Evidence for the less obvious boundaries includes
[compiler-explanation imports](../../../tools/explain/main.panack), its
[build rules](../../../tools/explain/build.mk), the
[crawl runtime facade](../../../packages/crawl/src/run.panack), and the
[HTML facade](../../../packages/html/src/html.panack).

Application publishing and installation already exist in alpha.17. Use that
[application model](../../guides/APPLICATIONS.md), including exact toolchain
selection, a dependency lock, archive inventory and installation checks. Do not
invent a second package manager or assume arbitrary newer runtimes are compatible.
Current repository-relative dependencies must be included in the published
archive or converted to supported immutable dependency references.

The bundled `http-server` name is reserved by the application manifest rules.
An independent HTTP release therefore needs an explicit dispatch/migration
decision before it can replace that command. Preserve `panack http-server` and
the existing compatibility launcher, define which installed version wins, and
test update, rollback and offline use. A differently named experimental package
can measure the pipeline first, but does not complete this user-facing migration.

Separate release versions and workflows do not require separate repositories.
Begin in the existing repository with component-specific inputs and artifacts.

## What time could this save?

| Change | Quantifiable opportunity | Remaining uncertainty |
| --- | --- | --- |
| Release a tool against an existing toolchain | Avoid the observed 1h58m16s native release workflow entirely | Replace it with application build/test/install time, which has not yet been measured |
| Reuse qualifying complete-validation evidence | Remove up to the observed 96m58s `make check` step from the publication path | Eligibility checks, missing platform evidence and changed inputs may require fresh work |
| Reuse validated platform archives | Avoid rebuilding the observed 16m33s Linux / 18m22s macOS package steps | Requires exact packaging inputs and retained, verified artifacts; these parallel savings are not additive |
| Remove application-specific tests from unrelated core changes | Potentially shorten core checks | No isolated timing establishes the saving yet; shared runtime coverage must remain |

With only the complete-check step removed, the successful native run's arithmetic
remainder is **21m18s**. That is a scenario, not a measured new workflow or a
promise: it retains the observed packaging and hand-off costs. Reusing archives
could reduce it further, but must not be counted twice with build reuse inside
validation. Work may move earlier into integration rather than disappear; report
both publication latency and total runner minutes.

For an independent tool, net saving against that native baseline is
`118m16s minus the new tool pipeline duration`. A 10-minute tool pipeline would
save 108m16s (about 92%); a 20-minute one would save 98m16s (about 83%). These are
illustrations, not measured targets met. The first pilot must supply the real
number, including source compilation during consumer installation. Neither
scenario claims that a compiler change needs only application tests.

## Delivery plan

1. **Record validation and artifact identities, then design promotion reuse.**
   Inventory each required check, its input files, platform, compiler/seed,
   dependency and runner/tool versions, options and resulting artifacts. Map every
   current assertion to a retained check. Prefer exact revision/artifact reuse;
   permit documentation-only differences only through a reviewed input allowlist.
   Missing, expired, mismatched or unverifiable evidence must run the applicable
   checks or stop publication. A workflow change invalidates its own prior proof.
   Deliver the evidence manifest and focused eligibility tests as one bounded PR.

2. **Pilot an independently published HTTP application.**
   Package against the published alpha.17 toolchain using existing application
   facilities. Include dependencies/assets and test Linux and macOS installation,
   serving behaviour, errors, update, rollback and offline installation. Measure
   build, checks, packaging and consumer preparation separately. Resolve reserved
   command ownership and the bundled-to-installed migration before making it the
   default. Deliver the pilot and migration proposal together; publish only after
   approval. Aim for a hosted pipeline under 15 minutes, then accept or revise that
   budget using evidence rather than weakening coverage.

3. **Promote validated native archives rather than rebuild them.**
   Use the qualified evidence from step 1 to assemble and verify the release asset
   set, sign/notarise the exact macOS artifact and publish. Preserve tag/source
   identity, checksums, provenance, permissions and failure-before-publication
   behaviour. Test mismatches, stale/missing artifacts and interrupted retries with
   fixtures, then perform one explicitly scheduled unpublished rehearsal. Report
   critical-path time and total runner work against the recorded baseline. The
   existing under-30-minute release-validation ambition remains an unproven target,
   not an acceptance claim made by this plan.

4. **Extend only where the pilot proves worthwhile.**
   Give useful applications their own versions and release notes. Prepare source
   library releases for HTML/crawl with explicit supported toolchains, keeping
   native changes in the core lane. Leave compiler explanations and the management
   stack coordinated until their compatibility work is justified. Do not split
   every example into a maintained product.

Start with steps 1 and 2 as two bounded implementation batches, followed by a
decision checkpoint using their measurements. They may progress independently;
step 3 depends on step 1. Do not start an open-ended optimisation programme while
the pilot is incomplete. Stop each batch at a reviewable PR and report remaining
unknowns rather than extending it with unrelated performance experiments.

## Validation and acceptance

The next selected HTTP batch has a concrete
[command ownership and migration design](independent-http-command-ownership.md).
It preserves the public command, keeps bundled operation by default and makes
official independent updates explicit. Authority, rollback, corruption, leases,
compatibility launchers and incompatible toolchain selection are covered.
The [first implementation](../../internals/INDEPENDENT_HTTP_TOOL.md) supplies the
managed ownership/lifecycle and migration paths with focused checks. Official
publication and the recorded remaining acceptance are pending; alpha.17 is unchanged.

### First implementation batch, 23 December 2026

The [eligibility checker](../../../tools/release-evidence/README.md) implements
the first receipt schema in Panackelty, with focused negative tests. Its initial
contract requires an exact commit/tree, matching environment identity and a
successful complete-check producer; it does not equate PR suites or smoke checks
with release validation. Trusted receipt capture/acquisition and canonical
environment encoding remain prerequisites to production reuse. No existing
release check is bypassed.

The [HTTP pilot](../../../tools/http-server/pilot/README.md) packages the existing
application with its dependency closure against published alpha.17. Local macOS
acceptance passes in 8 seconds using whole-second timing: build 1s, install 2s,
serving/error cases 1s, update build 1s, update 2s and rejection/rollback 1s.
This is one local observation with an already installed runtime, not hosted
pipeline or clean-download performance.

[Hosted run 51292474910](https://github.com/sproates/panackelty/actions/runs/51292474910)
passed both platforms at `f58344ea475a8202e73981a439697933c45e606c`, from
08:59:27 to 09:00:04 UTC on 23 December: **37 seconds overall**. Normal installation
suites were skipped by the explicit pilot selector; no core rebuild or full
verification ran. Both staging records report a clean source checkout. The server,
HTTP and static-HTTP source trees match the published alpha.17 source `03e7a020`.

| Phase | Ubuntu 22.04 x86_64 | macOS 15 arm64 |
| --- | --- | --- |
| Published runtime acquisition | 2s | 3s |
| Eligibility contracts | 2s | 3s |
| Application build | 2s | 3s |
| Offline installation | 3s | 2s |
| Serving, errors and shutdown | 1s | 3s |
| Update build | 3s | 2s |
| Update | 2s | 3s |
| Rejected update and rollback | 1s | 1s |
| Application lifecycle total | 12s | 14s |
| Complete hosted job | 21s | 32s |

These are whole-second observations from one run, with setup/artifact upload and
queueing included only in job/workflow totals. Hosted downloads do not predict
home-network performance. The 37-second workflow is an application pilot, not
equivalent coverage for a language release. Against the historical 1h58m16s native
workflow, the elapsed difference is 1h57m39s (about 99.5%), illustrating the cost
avoided when no language release is needed. Production application publication,
its provenance checks and reserved-name migration remain outside this measurement.

Self-review added negative cases for matching-but-invalid identities, field types,
UTF-8 and oversized inputs, and corrected indentation without changing policy
behaviour. [Final focused run 51293047737](https://github.com/sproates/panackelty/actions/runs/51293047737)
passed both platforms at `a5579f7fd5b590893194317a81639cd5d48b4717` in 54 seconds
overall. Both normal installation jobs remained skipped. Subsequent changes only
record this evidence and coverage; tool, fixture, script and workflow inputs are
unchanged. [PR #959](https://github.com/sproates/panackelty/pull/959) carries the
implementation and incorporates the planning-only PR #958. It merged into `next`
as `039127d7` after focused required checks. Full validation, core smoke and package
builds were not selected; production publication has not run.

This batch uses the distinct `http-server-pilot` command. The proposed ownership
migration requires a compatible manager release before independent updates can
replace the reserved bundled command. Public application publication and native
artifact promotion remain unimplemented. No website change is needed until a
supported application is available; the current public commands remain accurate.

### Trusted capture and acquisition, 23 December 2026

The follow-up supplies the [capture and retrieval adapters](../../../tools/release-evidence/README.md).
Manual release validation on `main` records a pristine source identity and a
canonical environment inventory, runs the unchanged `make check` command with
explicit settings in an isolated environment, and captures inputs only after
success. The existing browser-bundle preflight removes its generated output
before this pristine-checkout check. Snapshot-only mode records the intended
environment without running validation or issuing a capture.

Acquisition reads the exact GitHub run attempt, validation job and artifact through
the authenticated GitHub CLI. It checks repository/source/workflow identities,
ordered successful steps and runner labels, complete pagination, artifact lifetime
and digest, archive inventory, source/environment bindings and expiry, then
refreshes metadata. Successful validation may supply evidence after downstream
packaging fails; a cancelled run or failed validation cannot. Receipt `conclusion`
represents validation success, not unrelated later publication jobs.

Focused fixtures replace the GitHub network and actual full-validation/platform
inventory boundaries. Git identities, parsing, archives, hashes and eligibility
checks are real. They cover malformed data, wrong attempts/inputs, missing pages,
failed/skipped checks, expired or changed artifacts, wrong archive contents,
inventory corruption, network failures and producer isolation. Routing regressions
retain product validation for mixed compiler/runtime or HTTP implementation changes.

No full suite or real release is started for this delivery. Live positive acceptance
awaits the first real capture from an ordinary required release-validation job;
historical runs cannot be retroactively certified. Production reuse, artifact
promotion and HTTP command migration remain separate. Capture adds bounded
inventory/hash/serialization work; acquisition adds API and archive work. Fixture
timing is not an estimate of complete release savings. There is no website-facing
behaviour change or new release allocation.

[PR #960](https://github.com/sproates/panackelty/pull/960) carries this implementation.
Local eligibility, transport/capture, workflow/layout, routing, shell syntax and
documentation checks pass. Hosted integration uses the focused route introduced
by #959; the PR retains the exact-head results. No broader acceptance is inferred
from those checks. V1 metadata acquisition is bounded to complete lists of at most
100 jobs and 100 artifacts, with byte limits and refusal of incomplete responses.

PR #960 merged into `next` as `4887869f53ecedf1f665152d8e952b1d8f60759f`, with a tree
identical to checked head `5436f94314f9e2dd55d51089cc991ae4c39186ad`.
[Required workflow/routing checks](https://github.com/sproates/panackelty/actions/runs/51304793457),
[Linux/macOS release-tool checks](https://github.com/sproates/panackelty/actions/runs/51304793338)
and [action-pin checks](https://github.com/sproates/panackelty/actions/runs/51304793421)
all passed. Full validation, core smoke and package builds were not selected;
the post-merge push reused that evidence. No real release/capture was dispatched.
These results accept the implementation and its focused contracts, not live
positive receipt acceptance or production artifact promotion.

### Release retry integration, 23 December 2026

Manual release dispatch now accepts optional `validation_run` and
`validation_attempt` inputs. Both blank selects the unchanged complete-check
path. Supplying them selects authenticated acquisition from that exact producer,
using a fresh intended-environment snapshot. The published evidence reader is
installed outside the checkout without modifying PATH. The workflow grants only
read access to Actions metadata for this job.

Release identity and browser preflight run on every retry. Matching evidence
allows the complete-check step to be skipped; invalid or unavailable evidence
stops before packaging, without silently starting another lengthy check. Tag
releases always use fresh validation. Platform builds, signing, provenance,
asset verification and publication retain their existing dependencies.

A reuse audit has a distinct artifact name and cannot be consumed as a producer.
Reuse skips both the complete-check and producer-upload steps, so retries cannot
extend the original seven-day evidence lifetime. The final validation route gate
rejects unknown or missing decisions. Fixture acceptance exercises the real
selector, snapshot and acquisition path, including tags, partial/malformed inputs,
network failure, skipped producer validation and environment mismatch. Workflow
contracts check output propagation, conditional capture and publication gates.

This is an implementation slice, with live acceptance pending the next ordinary
required release-validation capture and an authorised retry. No full run or
release is started for its development. The historical opportunity is still up
to 96m58s removed from a matching retry; reader acquisition and receipt checking
add work, and no real release saving is yet measured. Archive promotion and
reserved HTTP command migration remain separate. No website change is needed
because published tool behaviour and installation commands are unchanged.

### Original native archive reuse, 23 December 2026

The next implementation slice adds independent Linux and macOS producer run/attempt
inputs to manual release dispatch. Blank pairs build afresh; explicit pairs require
authenticated acquisition of the original successful package job on the exact
source commit. A failed downstream job does not invalidate a successful package,
but skipped original builds cannot create a new producer. Existing complete
validation remains a separate prerequisite.

The policy checks original build, provenance, asset verification and retention
steps, plus the Linux browser-bundle build. Each package artifact now identifies
its target, run and attempt. The acquisition adapter verifies the service digest,
bounded exact ZIP inventory, per-file checksums and native source provenance, then
refreshes metadata. It retains the original environment provenance rather than
pretending that the consumer rebuilt the package. The original evidence expires
after seven days; copying an archive cannot renew it.

Fresh and reused archives are staged into an exact release-only asset directory.
The normal build directory contains other compiler outputs, which are excluded
from upload. Signing and publication download only current-attempt artifacts.
Partial recovery therefore uses a new manual dispatch with explicit original
producer inputs; the workflow does not implicitly mix prior successful jobs into
a GitHub failed-job rerun. Signing, notarisation, final asset checks and publication
retain their existing gates.

Focused fixtures cover both platforms, exact-byte preservation, metadata and source
mismatches, missing/skipped checks, expiry, archive corruption, extra entries,
network/write failures and existing-output preservation. Workflow-block fixtures
exercise staging among real build-directory clutter and early input rejection.
No full verification, real package build, signing or publication is needed for
this implementation slice. Live promotion acceptance remains pending an ordinary
real producer and the separately authorised unpublished rehearsal.

The historical native-build opportunity remains the parallel 16m33s Linux and
18m22s macOS steps, not their sum. Reader acquisition, downloads, verification and
re-uploading add work. Fixture timings do not establish a new release duration;
total runner work and critical-path time still need the live comparison. HTTP
command migration and public application publication remain separate. This is
internal release tooling, with no website-facing behaviour or release allocation.

### Unpublished rehearsal preparation and blocker, 23 December 2026

PR #963 merged the original native archive implementation into `next` as
`4d90daf3`, after focused checks on `c2500169`. The follow-through adds an explicit
`rehearsal` dispatch option. It requires validation, Linux and macOS producer
identities, disables complete validation and fresh native builds, and refuses any
fresh-work selection. The normal acquisition and signing gates still apply.
A separate read-only job verifies the complete current-attempt asset set and
records the outcome; the publication job is excluded. No tag or release is
created by a rehearsal.

The 23 December readiness check found that the latest real Release run remains
[alpha.17 run 51101352685](https://github.com/sproates/panackelty/actions/runs/51101352685)
at `03e7a020`, before these producer contracts. Its artifacts cannot be certified
retroactively. Focused CI and nightly outputs have different source/profile
identities and are not substitutes. The earlier handover's proposed live rehearsal
was therefore premature: both this explicit unpublished route and qualifying
producer evidence were still needed.

Implementation is checked with executable preflight/route/asset fixtures and
workflow contracts, without full validation, real signing or publication. Live
acceptance is blocked until normal release preparation promotes the implementation
to `main` and an ordinary required producer emits evidence for that exact revision.
The delivery maintainer owns the follow-up rehearsal before advancing `main` and
within the evidence's seven-day lifetime,
including critical-path and runner-time measurements. The owner's no-full-run
constraint remains in force; do not launch a broad producer solely to clear this
blocker. This change makes no new release allocation or website change.

The initial planning change used `make docs`, link checks and diff review only.
The implementation batch adds focused policy, workflow and application checks.
Neither changes release protections nor authorises production publication.

The [official HTTP publication integration](../../internals/HTTP_TOOL_PUBLICATION.md)
now separates application source assembly and Linux/macOS acceptance from language
release validation. It pins one source archive across jobs, verifies all uploaded
asset digests and refuses existing tags/releases. Manual dispatch defaults to an
unpublished rehearsal. The integration's focused fixtures use candidate tooling;
the live rehearsal passed on alpha.18 and HTTP 0.1.0 is now published. Stock
alpha.18 rejects GitHub's signed asset redirect. Alpha.19 corrects this, and
public consumer acceptance passed on Linux/macOS with retained alpha.18.
The [incident and public acceptance record](../../releases/HTTP_0_1_0_ACCEPTANCE.md)
distinguishes these outcomes from the earlier pilot.

For implementation, use focused workflow/selection tests and small fixture
artifacts while developing reuse. Preserve the full coverage obligation for new
language/runtime inputs, but fulfil it once with qualifying recorded evidence.
An application-only release must not trigger core rebuilds, compiler conformance
or macOS installer signing. Shared/native dependency changes must select the core
lane. Reuse must fail closed on deliberately altered inputs and artifacts.

Accept the first delivery only when a user can install, invoke, update and roll
back an independently versioned HTTP tool on a published toolchain, the retained
coverage mapping has no gaps, and actual workflow/installation timings are
recorded. Accept native promotion reuse separately after the unpublished rehearsal.
No user-visible command change, runtime compatibility range or publication is
authorised merely by accepting this document.
